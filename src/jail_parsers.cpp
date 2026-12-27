#include "jail_parsers.h"

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>

namespace freesbee::jails {

QString formatBytes(quint64 bytes)
{
    constexpr double KiB = 1024.0;
    constexpr double MiB = KiB * 1024.0;
    constexpr double GiB = MiB * 1024.0;
    constexpr double TiB = GiB * 1024.0;

    const double v = static_cast<double>(bytes);
    if (v >= TiB)
        return QLocale().toString(v / TiB, 'f', 2) + QStringLiteral(" TiB");
    if (v >= GiB)
        return QLocale().toString(v / GiB, 'f', v >= 100.0 * GiB ? 0 : 1) + QStringLiteral(" GiB");
    if (v >= MiB)
        return QLocale().toString(v / MiB, 'f', v >= 10.0 * MiB ? 0 : 1) + QStringLiteral(" MiB");
    if (v >= KiB)
        return QLocale().toString(v / KiB, 'f', 0) + QStringLiteral(" KiB");
    return QLocale().toString(bytes) + QStringLiteral(" B");
}

QString formatPercent(double percent)
{
    return QLocale().toString(percent, 'f', 1) + QLatin1Char('%');
}

QString thinJailLabel()
{
    return QCoreApplication::translate("JailParsers", "Thin (shared base)");
}

QString thickJailLabel()
{
    return QCoreApplication::translate("JailParsers", "Thick (full copy)");
}

QString standardJailLabel()
{
    return QCoreApplication::translate("JailParsers", "Standard");
}

bool isBastilleThinFstab(const QString &fstab)
{
    for (const QString &raw : fstab.split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        if (line.contains(QStringLiteral("/usr/local/bastille/releases/")))
            return true;
    }
    return false;
}

void applyProcessTotals(JailInfo &jail)
{
    double cpu = 0.0;
    quint64 memory = 0;
    for (const JailProcessInfo &p : jail.processes) {
        cpu += p.cpuPercent;
        memory += p.memoryBytes;
    }
    jail.cpuPercent = cpu;
    jail.memoryBytes = memory;
    jail.statsAvailable = jail.running && !jail.processes.isEmpty();
}

bool parseRctlMemoryLimit(const QString &output, quint64 *limitBytesOut)
{
    // e.g. "jail:web-dev:memoryuse:deny=2147483648"
    static const QRegularExpression re(QStringLiteral("^jail:[^:]+:memoryuse:deny=(\\d+)"));
    for (const QString &raw : output.split(QLatin1Char('\n'))) {
        const auto m = re.match(raw.trimmed());
        if (m.hasMatch()) {
            if (limitBytesOut)
                *limitBytesOut = m.captured(1).toULongLong();
            return true;
        }
    }
    return false;
}

QString sanitizeText(const QString &raw, int maxLength)
{
    QString out;
    out.reserve(qMin(raw.size(), maxLength));
    for (const QChar ch : raw) {
        if (out.size() >= maxLength)
            break;
        const ushort code = ch.unicode();
        if (code < 0x20 || code == 0x7F) {
            if (code == '\t' || code == '\n' || code == '\r')
                out.append(QLatin1Char(' '));
            continue;
        }
        if ((code >= 0x202A && code <= 0x202E) || (code >= 0x2066 && code <= 0x2069))
            continue;
        out.append(ch);
    }
    return out.trimmed();
}

QString sanitizeMultilineConfig(const QString &raw, int maxBytes)
{
    QString out;
    out.reserve(qMin(raw.size(), maxBytes));
    for (const QChar ch : raw) {
        if (out.size() >= maxBytes)
            break;
        const ushort code = ch.unicode();
        if (code == '\n' || code == '\t') {
            out.append(ch);
            continue;
        }
        if (code < 0x20 || code == 0x7F)
            continue;
        if ((code >= 0x202A && code <= 0x202E) || (code >= 0x2066 && code <= 0x2069))
            continue;
        out.append(ch);
    }
    return out.trimmed();
}

bool isValidJailName(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$"));
    if (!re.match(name).hasMatch())
        return false;
    if (name.contains(QStringLiteral("..")))
        return false;
    return true;
}

bool isSafeExternalUrl(const QString &url)
{
    if (url.isEmpty() || url.size() > 2048)
        return false;
    for (const QChar ch : url) {
        if (ch.unicode() <= 0x20 || ch.unicode() == 0x7F)
            return false;
    }
    const QUrl parsed(url, QUrl::StrictMode);
    if (!parsed.isValid() || parsed.scheme() != QStringLiteral("https"))
        return false;
    if (parsed.host().isEmpty() || !parsed.userInfo().isEmpty())
        return false;
    return true;
}

bool isSafeConfigFilePath(const QString &path)
{
    if (path.isEmpty() || path.size() > 512 || !path.startsWith(QLatin1Char('/')))
        return false;
    for (const QChar ch : path) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F)
            return false;
    }
    const QStringList segs = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &seg : segs) {
        if (seg == QStringLiteral(".") || seg == QStringLiteral(".."))
            return false;
    }
    static const QStringList kAllowedRoots = {
        QStringLiteral("/etc/jail.conf"),
        QStringLiteral("/etc/jail.conf.d/"),
        QStringLiteral("/usr/local/bastille/jails/"),
        QStringLiteral("/usr/local/appjail/jails/"),
        QStringLiteral("/usr/local/jails/"),
        QStringLiteral("/iocage/jails/"),
        QStringLiteral("/zroot/iocage/jails/"),
    };
    const QString clean = QDir::cleanPath(path);
    for (const QString &root : kAllowedRoots) {
        if (clean == root || clean.startsWith(root))
            return true;
    }
    return false;
}

QString detectJailOwnerFromPath(const QString &path)
{
    const QString p = path.toLower();
    if (p.contains(QStringLiteral("/bastille/")))
        return QStringLiteral("Bastille");
    if (p.contains(QStringLiteral("/appjail/")))
        return QStringLiteral("AppJail");
    if (p.contains(QStringLiteral("/iocage/")))
        return QStringLiteral("iocage");
    return QStringLiteral("jail.conf");
}

namespace {

QHash<QString, QString> tokenizeJlsLine(const QString &line)
{
    QHash<QString, QString> kv;
    const int n = static_cast<int>(line.size());
    int i = 0;

    while (i < n) {
        while (i < n && line[i].isSpace())
            ++i;
        if (i >= n)
            break;

        const int keyStart = i;
        while (i < n && !line[i].isSpace() && line[i] != QLatin1Char('='))
            ++i;
        const QString key = line.mid(keyStart, i - keyStart);
        if (key.isEmpty()) {
            ++i;
            continue;
        }

        if (i < n && line[i] == QLatin1Char('=')) {
            ++i;
            QString val;
            if (i < n && (line[i] == QLatin1Char('"') || line[i] == QLatin1Char('\''))) {
                const QChar quote = line[i++];
                while (i < n && line[i] != quote) {
                    if (line[i] == QLatin1Char('\\') && i + 1 < n)
                        ++i;
                    val.append(line[i++]);
                }
                if (i < n && line[i] == quote)
                    ++i;
            } else {
                const int valStart = i;
                while (i < n && !line[i].isSpace())
                    ++i;
                val = line.mid(valStart, i - valStart);
            }
            kv.insert(key, val);
        } else {
            kv.insert(key, QStringLiteral("1"));
        }
    }
    return kv;
}

QString unquoteValue(const QString &raw)
{
    QString v = raw.trimmed();
    if (v.endsWith(QLatin1Char(';')))
        v.chop(1);
    v = v.trimmed();
    if (v.size() >= 2 && ((v.startsWith(QLatin1Char('"')) && v.endsWith(QLatin1Char('"')))
                          || (v.startsWith(QLatin1Char('\'')) && v.endsWith(QLatin1Char('\''))))) {
        v = v.mid(1, v.size() - 2);
    }
    return v;
}

} // namespace

QVector<JailInfo> parseJlsOutput(const QString &output)
{
    QVector<JailInfo> out;
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;

        const QHash<QString, QString> kv = tokenizeJlsLine(line);
        const QString name = sanitizeText(kv.value(QStringLiteral("name")), 64);
        bool okJid = false;
        const int jid = kv.value(QStringLiteral("jid")).toInt(&okJid);
        if (!okJid || jid <= 0 || !isValidJailName(name))
            continue;

        JailInfo j;
        j.name = name;
        j.jid = jid;
        j.running = true;
        j.hostname = sanitizeText(kv.value(QStringLiteral("host.hostname")), 128);
        if (j.hostname.isEmpty())
            j.hostname = name;
        j.path = sanitizeText(kv.value(QStringLiteral("path")), 256);
        j.osRelease = sanitizeText(kv.value(QStringLiteral("osrelease")), 64);
        j.owner = detectJailOwnerFromPath(j.path);
        j.jailType = standardJailLabel();

        const QString vnetVal = kv.value(QStringLiteral("vnet"));
        j.vnet = (vnetVal == QStringLiteral("new") || vnetVal == QStringLiteral("1") || vnetVal == QStringLiteral("true"));

        const QString ip4 = sanitizeText(kv.value(QStringLiteral("ip4.addr")), 128);
        if (ip4 != QStringLiteral("-"))
            j.ip4 = ip4;
        const QString ip6 = sanitizeText(kv.value(QStringLiteral("ip6.addr")), 128);
        if (ip6 != QStringLiteral("-"))
            j.ip6 = ip6;

        bool okSec = false;
        const int sec = kv.value(QStringLiteral("securelevel")).toInt(&okSec);
        if (okSec)
            j.securelevel = sec;

        j.devfsRuleset = sanitizeText(kv.value(QStringLiteral("devfs_ruleset")), 32);

        static const QStringList kFlagKeys = {
            QStringLiteral("allow.raw_sockets"),
            QStringLiteral("allow.sysvipc"),
            QStringLiteral("allow.mount"),
            QStringLiteral("allow.mount.zfs"),
            QStringLiteral("allow.mlock"),
            QStringLiteral("allow.chflags"),
        };
        for (const QString &flag : kFlagKeys) {
            if (kv.value(flag) == QStringLiteral("1") || kv.value(flag) == QStringLiteral("true"))
                j.permissions.append(flag);
        }

        out.append(j);
    }
    return out;
}

QVector<JailInfo> parseJailConf(const QString &content,
                                const QString &ownerHint,
                                const QString &configPath)
{
    QVector<JailInfo> out;
    static const QRegularExpression blockStartRe(QStringLiteral("^([A-Za-z0-9][A-Za-z0-9._-]{0,63})\\s*\\{\\s*$"));
    static const QRegularExpression kvRe(QStringLiteral("^([A-Za-z0-9._-]+)\\s*\\+?=(.+)$"));

    JailInfo current;
    bool inBlock = false;
    QStringList blockLines;

    auto flush = [&]() {
        if (inBlock && isValidJailName(current.name)) {
            if (current.owner.isEmpty())
                current.owner = ownerHint.isEmpty() ? detectJailOwnerFromPath(current.path) : ownerHint;
            if (current.hostname.isEmpty())
                current.hostname = current.name;
            current.configPath = configPath;
            current.configPreview = sanitizeMultilineConfig(blockLines.join(QLatin1Char('\n')));
            out.append(current);
        }
        current = JailInfo{};
        inBlock = false;
        blockLines.clear();
    };

    for (const QString &rawLine : content.split(QLatin1Char('\n'))) {
        QString line = rawLine;
        const qsizetype hash = line.indexOf(QLatin1Char('#'));
        if (hash >= 0)
            line = line.left(hash);
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty())
            continue;

        if (!inBlock) {
            const auto m = blockStartRe.match(trimmed);
            if (m.hasMatch()) {
                current = JailInfo{};
                current.name = sanitizeText(m.captured(1), 64);
                current.owner = ownerHint;
                current.running = false;
                current.jid = -1;
                inBlock = true;
                blockLines.clear();
                blockLines.append(rawLine);
            }
            continue;
        }

        blockLines.append(rawLine);
        if (trimmed == QStringLiteral("}")) {
            flush();
            continue;
        }

        if (trimmed == QStringLiteral("vnet;") || trimmed == QStringLiteral("vnet")) {
            current.vnet = true;
            continue;
        }
        if (trimmed == QStringLiteral("exec.clean;") || trimmed == QStringLiteral("exec.clean")) {
            if (!current.permissions.contains(QStringLiteral("exec.clean")))
                current.permissions.append(QStringLiteral("exec.clean"));
            continue;
        }
        if (trimmed.startsWith(QStringLiteral("allow.")) && !trimmed.contains(QLatin1Char('='))) {
            const QString flag = sanitizeText(unquoteValue(trimmed), 48);
            if (!flag.isEmpty() && !current.permissions.contains(flag))
                current.permissions.append(flag);
            continue;
        }

        const auto km = kvRe.match(trimmed);
        if (!km.hasMatch())
            continue;

        const QString key = km.captured(1).trimmed();
        const QString val = sanitizeText(unquoteValue(km.captured(2)), 256);

        if (key == QStringLiteral("path")) {
            current.path = val;
            if (current.owner.isEmpty())
                current.owner = detectJailOwnerFromPath(val);
        } else if (key == QStringLiteral("host.hostname")) {
            current.hostname = val;
        } else if (key == QStringLiteral("ip4.addr")) {
            current.ip4 = val;
        } else if (key == QStringLiteral("ip6.addr")) {
            current.ip6 = val;
        } else if (key == QStringLiteral("interface") || key == QStringLiteral("vnet.interface")) {
            current.interfaceName = val;
            if (key == QStringLiteral("vnet.interface"))
                current.vnet = true;
        } else if (key == QStringLiteral("vnet")) {
            current.vnet = (val == QStringLiteral("new") || val == QStringLiteral("1") || val == QStringLiteral("true"));
        } else if (key == QStringLiteral("securelevel")) {
            bool ok = false;
            const int sec = val.toInt(&ok);
            if (ok)
                current.securelevel = sec;
        } else if (key == QStringLiteral("devfs_ruleset")) {
            current.devfsRuleset = val;
        } else if (key.startsWith(QStringLiteral("allow.")) && (val == QStringLiteral("1") || val == QStringLiteral("true"))) {
            if (!current.permissions.contains(key))
                current.permissions.append(key);
        }
    }
    flush();
    return out;
}

QVector<JailProcessInfo> parsePsJailOutput(const QString &output)
{
    // Expected: ps -J <jid> -o pid=,user=,pcpu=,rss=,args=
    QVector<JailProcessInfo> out;
    static const QRegularExpression rowRe(QStringLiteral("^\\s*(\\d+)\\s+(\\S+)\\s+([0-9.]+)\\s+(\\d+)\\s+(.+)$"));
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const auto m = rowRe.match(rawLine);
        if (!m.hasMatch())
            continue;
        JailProcessInfo p;
        p.pid = m.captured(1).toInt();
        p.user = sanitizeText(m.captured(2), 32);
        p.cpuPercent = m.captured(3).toDouble();
        p.memoryBytes = m.captured(4).toULongLong() * 1024ULL; // ps rss is in KiB
        p.command = sanitizeText(m.captured(5), 200);
        if (p.pid > 0)
            out.append(p);
    }
    return out;
}

bool parseRctlUsage(const QString &output, double *cpuPercentOut, quint64 *memoryBytesOut)
{
    bool foundAny = false;
    double cpu = 0.0;
    quint64 mem = 0;

    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.startsWith(QStringLiteral("pcpu="))) {
            bool ok = false;
            const double v = line.mid(5).toDouble(&ok);
            if (ok) {
                cpu = v;
                foundAny = true;
            }
        } else if (line.startsWith(QStringLiteral("memoryuse="))) {
            bool ok = false;
            const quint64 v = line.mid(10).toULongLong(&ok);
            if (ok) {
                mem = v;
                foundAny = true;
            }
        }
    }

    if (cpuPercentOut)
        *cpuPercentOut = cpu;
    if (memoryBytesOut)
        *memoryBytesOut = mem;
    return foundAny;
}

QHash<QString, QString> parseZfsMountMap(const QString &output)
{
    QHash<QString, QString> mountToDataset;
    for (const QString &rawLine : output.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() < 2)
            continue;
        const QString ds = sanitizeText(cols[0], 160);
        const QString mp = sanitizeText(cols[1], 256);
        if (!ds.isEmpty() && mp.startsWith(QLatin1Char('/')))
            mountToDataset.insert(QDir::cleanPath(mp), ds);
    }
    return mountToDataset;
}

void mergeAndEnrichJails(QVector<JailInfo> &runningJails,
                         const QVector<JailInfo> &configuredJails,
                         const QHash<QString, QString> &zfsMounts,
                         const QSet<QString> &autostartNames)
{
    QHash<QString, int> byName;
    for (int i = 0; i < runningJails.size(); ++i)
        byName.insert(runningJails[i].name, i);

    for (const JailInfo &cfg : configuredJails) {
        auto it = byName.constFind(cfg.name);
        if (it != byName.constEnd()) {
            JailInfo &dst = runningJails[*it];
            if (!cfg.owner.isEmpty() && (dst.owner.isEmpty() || dst.owner == QStringLiteral("jail.conf")))
                dst.owner = cfg.owner;
            if (dst.ip4.isEmpty() && !cfg.ip4.isEmpty())
                dst.ip4 = cfg.ip4;
            if (dst.ip6.isEmpty() && !cfg.ip6.isEmpty())
                dst.ip6 = cfg.ip6;
            if (dst.interfaceName.isEmpty() && !cfg.interfaceName.isEmpty())
                dst.interfaceName = cfg.interfaceName;
            if (dst.path.isEmpty() && !cfg.path.isEmpty())
                dst.path = cfg.path;
            if (!cfg.vnet) {
                // Keep running state
            } else {
                dst.vnet = true;
            }
            if (dst.configPath.isEmpty())
                dst.configPath = cfg.configPath;
            if (dst.configPreview.isEmpty())
                dst.configPreview = cfg.configPreview;
            for (const QString &perm : cfg.permissions) {
                if (!dst.permissions.contains(perm))
                    dst.permissions.append(perm);
            }
        } else {
            byName.insert(cfg.name, runningJails.size());
            runningJails.append(cfg);
        }
    }

    // Match ZFS dataset by longest mountpoint prefix, and apply autostart flag.
    for (JailInfo &j : runningJails) {
        j.startAtBoot = autostartNames.contains(j.name);
        if (j.jailType.isEmpty())
            j.jailType = standardJailLabel();

        if (j.zfsDataset.isEmpty() && !j.path.isEmpty() && !zfsMounts.isEmpty()) {
            const QString cleanPath = QDir::cleanPath(j.path);
            QString bestMount;
            QString bestDataset;
            for (auto it = zfsMounts.constBegin(); it != zfsMounts.constEnd(); ++it) {
                const QString &mp = it.key();
                if (cleanPath == mp || cleanPath.startsWith(mp + QLatin1Char('/'))) {
                    if (mp.size() > bestMount.size()) {
                        bestMount = mp;
                        bestDataset = it.value();
                    }
                }
            }
            if (!bestDataset.isEmpty())
                j.zfsDataset = bestDataset;
        }
    }

    std::sort(runningJails.begin(), runningJails.end(), [](const JailInfo &a, const JailInfo &b) {
        if (a.running != b.running)
            return a.running > b.running;
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
}

} // namespace freesbee::jails
