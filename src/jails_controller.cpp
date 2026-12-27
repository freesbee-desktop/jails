#include "jails_controller.h"
#include "jail_parsers.h"

#include <QDesktopServices>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>

using namespace freesbee::jails;

JailsController::JailsController(std::unique_ptr<JailBackend> backend,
                                 bool startDark,
                                 const QString &initialTab,
                                 const QString &initialJail,
                                 QObject *parent)
    : QObject(parent)
    , m_backend(std::move(backend))
    , m_startDark(startDark)
    , m_initialTab(initialTab)
    , m_initialJail(initialJail)
{
    refresh();
}

// A reading under way finishes first (each command has its own timeout).
JailsController::~JailsController()
{
    if (m_worker)
        m_worker->wait();
}

QString JailsController::appVersion() const
{
    return QStringLiteral(JAILS_VERSION);
}

void JailsController::setFilterMode(const QString &mode)
{
    const QString norm = (mode == QStringLiteral("running") || mode == QStringLiteral("stopped"))
        ? mode
        : QStringLiteral("all");
    if (m_filterMode == norm)
        return;
    m_filterMode = norm;
    rebuildFiltered();
}

void JailsController::setSearchQuery(const QString &query)
{
    if (m_searchQuery == query)
        return;
    m_searchQuery = query;
    rebuildFiltered();
}

void JailsController::refresh()
{
    if (!m_backend || m_loading)
        return;

    // The demo answers at once and its screenshots need the data on the
    // first frame; the real reading runs many commands, so it gets a thread.
    if (m_backend->isDemo()) {
        apply(m_backend->query());
        return;
    }

    m_loading = true;
    emit loadingChanged();
    JailBackend *backend = m_backend.get();
    QPointer<JailsController> self(this);
    m_worker = QThread::create([backend, self]() {
        const JailHostSnapshot snapshot = backend->query();
        if (!self)
            return;
        QMetaObject::invokeMethod(self, [self, snapshot]() {
            if (self)
                self->apply(snapshot);
        }, Qt::QueuedConnection);
    });
    connect(m_worker, &QThread::finished, m_worker, &QObject::deleteLater);
    m_worker->start();
}

void JailsController::apply(const JailHostSnapshot &snapshot)
{
    m_snapshot = snapshot;
    m_runningCount = 0;
    m_stoppedCount = 0;
    for (const JailInfo &j : m_snapshot.jails) {
        if (j.running)
            ++m_runningCount;
        else
            ++m_stoppedCount;
    }

    if (!m_initialJail.isEmpty() && m_selectedJailName.isEmpty()) {
        for (const JailInfo &j : m_snapshot.jails) {
            if (j.name == m_initialJail) {
                m_selectedJailName = j.name;
                break;
            }
        }
    }

    emit snapshotChanged();
    rebuildFiltered();

    m_loaded = true;
    m_loading = false;
    emit loadingChanged();
}

void JailsController::selectJail(const QString &name)
{
    if (m_selectedJailName == name)
        return;
    m_selectedJailName = name;
    updateSelectionMap();
}

QVariantMap JailsController::buildJailMap(const JailInfo &j) const
{
    QVariantMap m;
    m.insert(QStringLiteral("name"), j.name);
    m.insert(QStringLiteral("jid"), j.jid);
    m.insert(QStringLiteral("jidText"), j.running && j.jid > 0 ? tr("JID %1").arg(j.jid) : tr("Stopped"));
    m.insert(QStringLiteral("running"), j.running);
    m.insert(QStringLiteral("owner"), j.owner.isEmpty() ? QStringLiteral("jail.conf") : j.owner);
    m.insert(QStringLiteral("isBastille"), j.owner == QStringLiteral("Bastille"));
    m.insert(QStringLiteral("jailType"), j.jailType.isEmpty() ? standardJailLabel() : j.jailType);
    m.insert(QStringLiteral("hostname"), j.hostname.isEmpty() ? j.name : j.hostname);
    m.insert(QStringLiteral("osRelease"), j.osRelease.isEmpty() ? QStringLiteral("—") : j.osRelease);
    m.insert(QStringLiteral("path"), j.path.isEmpty() ? QStringLiteral("—") : j.path);
    m.insert(QStringLiteral("zfsDataset"), j.zfsDataset);
    m.insert(QStringLiteral("hasZfsDataset"), !j.zfsDataset.isEmpty());
    m.insert(QStringLiteral("vnet"), j.vnet);

    const QString primaryIp = !j.ip4.isEmpty() ? j.ip4 : (!j.ip6.isEmpty() ? j.ip6 : QStringLiteral("—"));
    const QString shortIp = primaryIp.section(QLatin1Char('/'), 0, 0);
    m.insert(QStringLiteral("shortIp"), shortIp);
    m.insert(QStringLiteral("sidebarSubline"), j.vnet ? (shortIp + QStringLiteral(" · VNET")) : shortIp);

    QString netSub;
    if (j.vnet) {
        netSub = j.interfaceName.isEmpty()
            ? QStringLiteral("VNET")
            : QStringLiteral("VNET · %1").arg(j.interfaceName);
    } else {
        netSub = j.interfaceName.isEmpty()
            ? tr("Shared IP")
            : tr("Shared IP · %1").arg(j.interfaceName);
    }
    m.insert(QStringLiteral("networkSummary"), netSub);

    QStringList ipBits;
    ipBits << (j.vnet ? QStringLiteral("VNET") : tr("Shared IP"));
    if (!j.ip4.isEmpty())
        ipBits << (QStringLiteral("IPv4 ") + j.ip4);
    if (!j.ip6.isEmpty())
        ipBits << (QStringLiteral("IPv6 ") + j.ip6);
    if (!j.interfaceName.isEmpty())
        ipBits << tr("Interface %1").arg(j.interfaceName);
    m.insert(QStringLiteral("ipStackDetail"), ipBits.join(QStringLiteral("  ·  ")));

    m.insert(QStringLiteral("startAtBoot"), j.startAtBoot);
    m.insert(QStringLiteral("managerBootText"),
             tr("%1  ·  Start at boot: %2")
                 .arg(j.owner.isEmpty() ? QStringLiteral("jail.conf") : j.owner,
                      j.startAtBoot ? tr("Enabled") : tr("Disabled")));

    QStringList secBits;
    if (j.securelevel >= 0)
        secBits << QStringLiteral("securelevel = %1").arg(j.securelevel);
    if (!j.devfsRuleset.isEmpty())
        secBits << QStringLiteral("devfs_ruleset = %1").arg(j.devfsRuleset);
    m.insert(QStringLiteral("securityDetail"),
             secBits.isEmpty() ? tr("Default kernel isolation") : secBits.join(QStringLiteral("  ·  ")));
    m.insert(QStringLiteral("permissionsDetail"),
             j.permissions.isEmpty() ? tr("Default restrictions") : j.permissions.join(QStringLiteral("  ·  ")));

    // CPU & Memory: rctl when readable (root), else the sum of the jail's
    // processes from ps; the card titles say which.
    const bool hasStats = j.running && j.statsAvailable;
    m.insert(QStringLiteral("rctlAvailable"), hasStats);
    m.insert(QStringLiteral("statsSource"), j.rctlAvailable ? QStringLiteral("rctl") : QStringLiteral("ps"));
    m.insert(QStringLiteral("cpuText"), hasStats ? formatPercent(j.cpuPercent) : QStringLiteral("—"));
    const int pcount = static_cast<int>(j.processes.size());
    m.insert(QStringLiteral("processCount"), pcount);
    m.insert(QStringLiteral("cpuSubtext"),
             !j.running ? tr("Jail stopped")
                        : (pcount == 1 ? tr("1 process") : tr("%1 processes").arg(pcount)));

    m.insert(QStringLiteral("memoryText"), hasStats ? formatBytes(j.memoryBytes) : QStringLiteral("—"));
    // A limit is shown only once rctl has actually been read.
    QString memorySubtext;
    if (!j.running)
        memorySubtext = tr("Jail stopped");
    else if (j.memoryLimitKnown)
        memorySubtext = j.memoryLimitBytes > 0 ? tr("Limit %1").arg(formatBytes(j.memoryLimitBytes)) : tr("No limit set");
    else
        memorySubtext = tr("Sum of its processes");
    m.insert(QStringLiteral("memorySubtext"), memorySubtext);

    m.insert(QStringLiteral("configPath"), j.configPath);
    m.insert(QStringLiteral("configPreview"), j.configPreview);
    m.insert(QStringLiteral("hasConfigPreview"), !j.configPreview.isEmpty());

    QVariantList procs;
    for (const JailProcessInfo &p : j.processes) {
        QVariantMap pm;
        pm.insert(QStringLiteral("pid"), QString::number(p.pid));
        pm.insert(QStringLiteral("user"), p.user);
        pm.insert(QStringLiteral("command"), p.command);
        pm.insert(QStringLiteral("cpuText"), formatPercent(p.cpuPercent));
        pm.insert(QStringLiteral("memoryText"), formatBytes(p.memoryBytes));
        procs.append(pm);
    }
    m.insert(QStringLiteral("processes"), procs);
    return m;
}

void JailsController::rebuildFiltered()
{
    m_filteredJails.clear();
    const QString q = m_searchQuery.trimmed().toLower();

    bool selectedStillVisible = false;
    QString firstVisibleName;

    for (const JailInfo &j : m_snapshot.jails) {
        if (m_filterMode == QStringLiteral("running") && !j.running)
            continue;
        if (m_filterMode == QStringLiteral("stopped") && j.running)
            continue;
        if (!q.isEmpty()) {
            const bool match = j.name.toLower().contains(q)
                || j.owner.toLower().contains(q)
                || j.ip4.toLower().contains(q)
                || j.osRelease.toLower().contains(q)
                || j.zfsDataset.toLower().contains(q);
            if (!match)
                continue;
        }
        if (firstVisibleName.isEmpty())
            firstVisibleName = j.name;
        if (j.name == m_selectedJailName)
            selectedStillVisible = true;
        m_filteredJails.append(buildJailMap(j));
    }

    if (!selectedStillVisible)
        m_selectedJailName = firstVisibleName;

    emit filterChanged();
    updateSelectionMap();
}

void JailsController::updateSelectionMap()
{
    m_selectedJailMap.clear();
    for (const JailInfo &j : m_snapshot.jails) {
        if (j.name == m_selectedJailName) {
            m_selectedJailMap = buildJailMap(j);
            break;
        }
    }
    emit selectionChanged();
}

void JailsController::openTerminal(const QString &jailName)
{
    if (!isValidJailName(jailName))
        return;

    bool foundRunning = false;
    for (const JailInfo &j : m_snapshot.jails) {
        if (j.name == jailName && j.running) {
            foundRunning = true;
            break;
        }
    }
    if (!foundRunning) {
        setStatus(tr("Start the jail before opening a terminal inside it."));
        return;
    }

    if (demoMode()) {
        setStatus(tr("Demo mode: would run freesbee-terminal with %1 jexec %2 /bin/sh.")
                      .arg(m_snapshot.terminalTool.isEmpty() ? QStringLiteral("doas") : m_snapshot.terminalTool,
                           jailName));
        return;
    }

    if (!m_snapshot.terminalAvailable || m_snapshot.terminalTool.isEmpty()) {
        setStatus(tr("Configure doas or sudo to allow jexec, then reopen Jails."));
        return;
    }

    const QString toolAbs = (m_snapshot.terminalTool == QStringLiteral("doas"))
        ? QStringLiteral("/usr/local/bin/doas")
        : QStringLiteral("/usr/local/bin/sudo");
    if (!QFileInfo(toolAbs).isExecutable()) {
        setStatus(tr("Privilege tool not found: %1").arg(toolAbs));
        return;
    }

    const QString term = QStandardPaths::findExecutable(QStringLiteral("freesbee-terminal"));
    if (term.isEmpty()) {
        setStatus(tr("freesbee-terminal is not installed."));
        return;
    }

    const QStringList args = {
        QStringLiteral("-e"),
        toolAbs,
        QStringLiteral("/usr/sbin/jexec"),
        jailName,
        QStringLiteral("/bin/sh"),
    };
    if (!QProcess::startDetached(term, args))
        setStatus(tr("Could not launch freesbee-terminal for %1.").arg(jailName));
}

void JailsController::openInDisks(const QString &zfsDataset)
{
    const QString cleanDs = sanitizeText(zfsDataset, 128);
    if (cleanDs.isEmpty())
        return;

    if (demoMode()) {
        setStatus(tr("Demo mode: would open dataset %1 in Disks.").arg(cleanDs));
        return;
    }

    const QString disksBin = QStandardPaths::findExecutable(QStringLiteral("freesbee-disks"));
    if (disksBin.isEmpty()) {
        setStatus(tr("freesbee-disks is not installed."));
        return;
    }

    if (!QProcess::startDetached(disksBin, {QStringLiteral("--page"), QStringLiteral("datasets")}))
        setStatus(tr("Could not launch Disks."));
}

void JailsController::openExternalUrl(const QString &url)
{
    if (!isSafeExternalUrl(url))
        return;
    QDesktopServices::openUrl(QUrl(url, QUrl::StrictMode));
}

void JailsController::clearStatusMessage()
{
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    emit statusMessageChanged();
}

void JailsController::setStatus(const QString &msg)
{
    m_statusMessage = msg;
    emit statusMessageChanged();
}
