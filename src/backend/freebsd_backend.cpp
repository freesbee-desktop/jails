#include "backend/freebsd_backend.h"
#include "backend/demo_backend.h"
#include "jail_parsers.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>

#include <sys/types.h>
#include <sys/sysctl.h>

namespace freesbee::jails {

namespace {

constexpr qint64 kMaxCmdOutputBytes = 4LL * 1024LL * 1024LL;
constexpr qint64 kMaxConfigFileBytes = 64LL * 1024LL;

bool runReadOnlyCommand(const QString &absPath,
                        const QStringList &args,
                        QString *stdoutOut)
{
    const QFileInfo fi(absPath);
    if (!fi.exists() || !fi.isExecutable())
        return false;

    QProcess proc;
    proc.start(absPath, args);
    if (!proc.waitForStarted(3000))
        return false;
    if (!proc.waitForFinished(8000)) {
        proc.kill();
        proc.waitForFinished(1000);
        return false;
    }

    const QByteArray raw = proc.readAllStandardOutput().left(kMaxCmdOutputBytes);
    if (stdoutOut)
        *stdoutOut = QString::fromUtf8(raw);

    return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
}

QString readSysctlString(const char *name)
{
    size_t len = 0;
    if (::sysctlbyname(name, nullptr, &len, nullptr, 0) != 0 || len == 0 || len > 1024)
        return {};
    QByteArray buf(static_cast<int>(len), '\0');
    if (::sysctlbyname(name, buf.data(), &len, nullptr, 0) != 0)
        return {};
    return sanitizeText(QString::fromLocal8Bit(buf.constData()), 80);
}

bool readSysctlBool(const char *name)
{
    int val = 0;
    size_t len = sizeof(val);
    if (::sysctlbyname(name, &val, &len, nullptr, 0) != 0)
        return false;
    return val != 0;
}

QString readSmallFile(const QString &absPath)
{
    if (!isSafeConfigFilePath(absPath))
        return {};
    const QFileInfo fi(absPath);
    if (!fi.exists() || !fi.isFile() || fi.isSymLink() || !fi.isReadable())
        return {};
    QFile f(absPath);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.read(kMaxConfigFileBytes));
}

QSet<QString> readAutostartNames()
{
    QSet<QString> names;
    auto readList = [&](const QString &key) {
        QString out;
        if (runReadOnlyCommand(QStringLiteral("/usr/sbin/sysrc"), {QStringLiteral("-n"), key}, &out)) {
            for (const QString &tok : out.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts)) {
                const QString clean = sanitizeText(tok, 64);
                if (isValidJailName(clean))
                    names.insert(clean);
            }
        }
    };
    readList(QStringLiteral("jail_list"));
    readList(QStringLiteral("bastille_list"));
    return names;
}

void collectConfiguredJails(QVector<JailInfo> &configured, QStringList &detectedManagers)
{
    // 1. Base /etc/jail.conf and /etc/jail.conf.d/*.conf
    bool sawBase = false;
    const QString mainConf = readSmallFile(QStringLiteral("/etc/jail.conf"));
    if (!mainConf.isEmpty()) {
        const auto parsed = parseJailConf(mainConf, QStringLiteral("jail.conf"), QStringLiteral("/etc/jail.conf"));
        if (!parsed.isEmpty()) {
            configured.append(parsed);
            sawBase = true;
        }
    }

    QDir confDir(QStringLiteral("/etc/jail.conf.d"));
    if (confDir.exists()) {
        const QStringList files = confDir.entryList({QStringLiteral("*.conf")}, QDir::Files | QDir::Readable);
        for (const QString &file : files) {
            const QString full = confDir.filePath(file);
            const QString txt = readSmallFile(full);
            if (!txt.isEmpty()) {
                const auto parsed = parseJailConf(txt, QStringLiteral("jail.conf"), full);
                if (!parsed.isEmpty()) {
                    configured.append(parsed);
                    sawBase = true;
                }
            }
        }
    }
    if (sawBase)
        detectedManagers.append(QStringLiteral("jail.conf"));

    // 2. Bastille (/usr/local/bastille/jails/*/jail.conf)
    QDir bastilleDir(QStringLiteral("/usr/local/bastille/jails"));
    if (bastilleDir.exists()) {
        detectedManagers.append(QStringLiteral("Bastille"));
        const QStringList dirs = bastilleDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &d : dirs) {
            if (!isValidJailName(d))
                continue;
            const QString confPath = bastilleDir.filePath(d + QStringLiteral("/jail.conf"));
            const QString txt = readSmallFile(confPath);
            if (!txt.isEmpty()) {
                auto parsed = parseJailConf(txt, QStringLiteral("Bastille"), confPath);
                // Bastille writes an fstab for every jail: thin ones mount a
                // release from it, so the contents tell, not the file.
                const QString fstab = readSmallFile(bastilleDir.filePath(d + QStringLiteral("/fstab")));
                for (JailInfo &j : parsed)
                    j.jailType = isBastilleThinFstab(fstab) ? thinJailLabel() : thickJailLabel();
                configured.append(parsed);
            }
        }
    }

    // 3. AppJail (/usr/local/appjail/jails/*)
    QDir appjailDir(QStringLiteral("/usr/local/appjail/jails"));
    if (appjailDir.exists()) {
        detectedManagers.append(QStringLiteral("AppJail"));
        const QStringList dirs = appjailDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &d : dirs) {
            if (!isValidJailName(d))
                continue;
            JailInfo j;
            j.name = d;
            j.hostname = d;
            j.owner = QStringLiteral("AppJail");
            j.path = appjailDir.filePath(d + QStringLiteral("/jail"));
            j.jailType = standardJailLabel();
            configured.append(j);
        }
    }
}

} // namespace

JailHostSnapshot FreeBsdBackend::query()
{
    JailHostSnapshot snap;
    const QString osType = readSysctlString("kern.ostype");
    const QString osRel = readSysctlString("kern.osrelease");
    snap.osRelease = (osType + QLatin1Char(' ') + osRel).trimmed();
    if (snap.osRelease.isEmpty())
        snap.osRelease = QStringLiteral("FreeBSD");

    snap.rctlEnabled = readSysctlBool("kern.racct.enable");

    if (QFileInfo(QStringLiteral("/usr/local/bin/doas")).isExecutable() && QFileInfo::exists(QStringLiteral("/usr/local/etc/doas.conf"))) {
        snap.terminalTool = QStringLiteral("doas");
        snap.terminalAvailable = true;
    } else if (QFileInfo(QStringLiteral("/usr/local/bin/sudo")).isExecutable()) {
        snap.terminalTool = QStringLiteral("sudo");
        snap.terminalAvailable = true;
    }

    // 1. Running jails via jls -n
    QString jlsOut;
    QVector<JailInfo> jails;
    if (runReadOnlyCommand(QStringLiteral("/usr/sbin/jls"), {QStringLiteral("-n")}, &jlsOut))
        jails = parseJlsOutput(jlsOut);

    // 2. Configured/stopped jails
    QVector<JailInfo> configured;
    QStringList managers;
    collectConfiguredJails(configured, managers);

    // 3. ZFS mount map for dataset linking
    QHash<QString, QString> zfsMounts;
    QString zfsOut;
    if (runReadOnlyCommand(QStringLiteral("/sbin/zfs"),
                           {QStringLiteral("list"), QStringLiteral("-Hp"), QStringLiteral("-o"),
                            QStringLiteral("name,mountpoint")},
                           &zfsOut)) {
        zfsMounts = parseZfsMountMap(zfsOut);
    }

    // 4. Autostart list
    const QSet<QString> autostart = readAutostartNames();

    mergeAndEnrichJails(jails, configured, zfsMounts, autostart);

    // 5. Per-jail processes & optional rctl usage for running jails
    bool rctlRefused = false;
    for (JailInfo &j : jails) {
        if (!j.running || j.jid <= 0)
            continue;

        QString psOut;
        if (runReadOnlyCommand(QStringLiteral("/bin/ps"),
                               {QStringLiteral("-J"), QString::number(j.jid),
                                QStringLiteral("-o"), QStringLiteral("pid=,user=,pcpu=,rss=,args=")},
                               &psOut)) {
            j.processes = parsePsJailOutput(psOut);
        }

        // rctl's usage and rules need root: as a user they fail, and the
        // sum of the jail's processes stands in. Once rctl says no, it is
        // not asked again for the other jails.
        if (snap.rctlEnabled && !rctlRefused && isValidJailName(j.name)) {
            QString rctlOut;
            if (runReadOnlyCommand(QStringLiteral("/usr/bin/rctl"),
                                   {QStringLiteral("-u"), QStringLiteral("jail:") + j.name},
                                   &rctlOut)) {
                j.rctlAvailable = parseRctlUsage(rctlOut, &j.cpuPercent, &j.memoryBytes);
                QString limitsOut;
                if (runReadOnlyCommand(QStringLiteral("/usr/bin/rctl"),
                                       {QStringLiteral("-l"), QStringLiteral("jail:") + j.name},
                                       &limitsOut)) {
                    j.memoryLimitKnown = true; // read: no memoryuse rule means no limit
                    parseRctlMemoryLimit(limitsOut, &j.memoryLimitBytes);
                }
            } else {
                rctlRefused = true;
            }
        }
        if (j.rctlAvailable)
            j.statsAvailable = true;
        else
            applyProcessTotals(j);
    }

    if (managers.isEmpty()) {
        snap.managersSummary = snap.rctlEnabled
            ? QCoreApplication::translate("FreeBsdBackend", "Base jails · rctl active")
            : QCoreApplication::translate("FreeBsdBackend", "No jail manager detected");
    } else {
        const QString base = managers.join(QStringLiteral(" + "));
        snap.managersSummary = snap.rctlEnabled
            ? QCoreApplication::translate("FreeBsdBackend", "%1 · rctl active").arg(base)
            : base;
    }

    snap.jails = jails;
    return snap;
}

std::unique_ptr<JailBackend> createJailBackend(bool demoMode, bool demoEmpty)
{
    if (demoMode || demoEmpty)
        return std::make_unique<DemoBackend>(demoEmpty);
    return std::make_unique<FreeBsdBackend>();
}

} // namespace freesbee::jails
