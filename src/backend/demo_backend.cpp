#include "backend/demo_backend.h"
#include "jail_parsers.h"

#include <QCoreApplication>

namespace freesbee::jails {

namespace {
constexpr quint64 MiB = 1024ULL * 1024ULL;
constexpr quint64 GiB = 1024ULL * MiB;
}

DemoBackend::DemoBackend(bool emptyState)
    : m_emptyState(emptyState)
{
}

JailHostSnapshot DemoBackend::query()
{
    JailHostSnapshot snap;
    snap.osRelease = QStringLiteral("FreeBSD 15.1-RELEASE");

    if (m_emptyState) {
        snap.managersSummary = QCoreApplication::translate("DemoBackend", "No jail manager detected");
        snap.rctlEnabled = false;
        snap.terminalAvailable = false;
        return snap;
    }

    snap.managersSummary = QCoreApplication::translate("DemoBackend", "%1 · rctl active").arg(QStringLiteral("Bastille + jail.conf"));
    snap.rctlEnabled = true;
    snap.terminalTool = QStringLiteral("doas");
    snap.terminalAvailable = true;

    JailInfo web;
    web.name = QStringLiteral("web-dev");
    web.jid = 4;
    web.running = true;
    web.owner = QStringLiteral("Bastille");
    web.jailType = thinJailLabel();
    web.hostname = QStringLiteral("web-dev.local");
    web.osRelease = QStringLiteral("15.1-RELEASE");
    web.path = QStringLiteral("/usr/local/bastille/jails/web-dev/root");
    web.zfsDataset = QStringLiteral("zroot/bastille/jails/web-dev");
    web.vnet = true;
    web.ip4 = QStringLiteral("10.10.0.12/24");
    web.interfaceName = QStringLiteral("bastille0 (epair0b)");
    web.startAtBoot = true;
    web.securelevel = 2;
    web.devfsRuleset = QStringLiteral("13");
    web.permissions = {QStringLiteral("allow.raw_sockets"), QStringLiteral("exec.clean")};
    web.rctlAvailable = true;
    web.cpuPercent = 1.8;
    web.memoryBytes = 284ULL * MiB;
    web.memoryLimitBytes = 0;
    web.memoryLimitKnown = true;
    web.statsAvailable = web.running;
    web.configPath = QStringLiteral("/usr/local/bastille/jails/web-dev/jail.conf");
    web.configPreview = QStringLiteral(
        "web-dev {\n"
        "  devfs_ruleset = 13;\n"
        "  enforce_statfs = 2;\n"
        "  exec.clean;\n"
        "  exec.consolelog = /var/log/bastille/web-dev_console.log;\n"
        "  exec.start = '/bin/sh /etc/rc';\n"
        "  exec.stop = '/bin/sh /etc/rc.shutdown';\n"
        "  host.hostname = web-dev.local;\n"
        "  mount.devfs;\n"
        "  mount.fstab = /usr/local/bastille/jails/web-dev/fstab;\n"
        "  path = /usr/local/bastille/jails/web-dev/root;\n"
        "  securelevel = 2;\n"
        "  vnet;\n"
        "  vnet.interface = e0b_web-dev;\n"
        "  allow.raw_sockets;\n"
        "}");
    web.processes = {
        {4102, QStringLiteral("www"), QStringLiteral("nginx: master process /usr/local/sbin/nginx"), 0.2, 28ULL * MiB},
        {4103, QStringLiteral("www"), QStringLiteral("nginx: worker process"), 1.1, 112ULL * MiB},
        {4188, QStringLiteral("node"), QStringLiteral("node /srv/app/server.js --port 3000"), 0.5, 138ULL * MiB},
        {3991, QStringLiteral("root"), QStringLiteral("/usr/sbin/syslogd -ss"), 0.0, 6ULL * MiB},
    };

    JailInfo pg;
    pg.name = QStringLiteral("postgres");
    pg.jid = 7;
    pg.running = true;
    pg.owner = QStringLiteral("Bastille");
    pg.jailType = thickJailLabel();
    pg.hostname = QStringLiteral("postgres.local");
    pg.osRelease = QStringLiteral("15.1-RELEASE");
    pg.path = QStringLiteral("/usr/local/bastille/jails/postgres/root");
    pg.zfsDataset = QStringLiteral("zroot/bastille/jails/postgres");
    pg.vnet = true;
    pg.ip4 = QStringLiteral("10.10.0.20/24");
    pg.interfaceName = QStringLiteral("bastille0 (epair1b)");
    pg.startAtBoot = true;
    pg.securelevel = 2;
    pg.devfsRuleset = QStringLiteral("13");
    pg.permissions = {QStringLiteral("allow.sysvipc"), QStringLiteral("exec.clean")};
    pg.rctlAvailable = true;
    pg.cpuPercent = 3.4;
    pg.memoryBytes = 612ULL * MiB;
    pg.memoryLimitBytes = 2ULL * GiB;
    pg.memoryLimitKnown = true;
    pg.statsAvailable = pg.running;
    pg.configPath = QStringLiteral("/usr/local/bastille/jails/postgres/jail.conf");
    pg.configPreview = QStringLiteral(
        "postgres {\n"
        "  devfs_ruleset = 13;\n"
        "  exec.clean;\n"
        "  host.hostname = postgres.local;\n"
        "  path = /usr/local/bastille/jails/postgres/root;\n"
        "  securelevel = 2;\n"
        "  vnet;\n"
        "  allow.sysvipc;\n"
        "}");
    pg.processes = {
        {5011, QStringLiteral("postgres"), QStringLiteral("/usr/local/bin/postgres -D /var/db/postgres/data17"), 2.9, 512ULL * MiB},
        {5015, QStringLiteral("postgres"), QStringLiteral("postgres: checkpointer"), 0.3, 64ULL * MiB},
        {5016, QStringLiteral("postgres"), QStringLiteral("postgres: walwriter"), 0.2, 36ULL * MiB},
    };

    JailInfo pkgBuild;
    pkgBuild.name = QStringLiteral("pkg-build");
    pkgBuild.jid = 9;
    pkgBuild.running = true;
    pkgBuild.owner = QStringLiteral("jail.conf");
    pkgBuild.jailType = standardJailLabel();
    pkgBuild.hostname = QStringLiteral("pkg-build.internal");
    pkgBuild.osRelease = QStringLiteral("15.1-RELEASE");
    pkgBuild.path = QStringLiteral("/jails/pkg-build");
    pkgBuild.zfsDataset = QStringLiteral("zroot/jails/pkg-build");
    pkgBuild.vnet = false;
    pkgBuild.ip4 = QStringLiteral("192.168.1.40");
    pkgBuild.interfaceName = QStringLiteral("em0");
    pkgBuild.startAtBoot = false;
    pkgBuild.securelevel = 2;
    pkgBuild.devfsRuleset = QStringLiteral("4");
    pkgBuild.permissions = {QStringLiteral("allow.chflags"), QStringLiteral("exec.clean")};
    pkgBuild.rctlAvailable = true;
    pkgBuild.cpuPercent = 0.4;
    pkgBuild.memoryBytes = 92ULL * MiB;
    pkgBuild.memoryLimitBytes = 0;
    pkgBuild.memoryLimitKnown = true;
    pkgBuild.statsAvailable = pkgBuild.running;
    pkgBuild.configPath = QStringLiteral("/etc/jail.conf.d/pkg-build.conf");
    pkgBuild.configPreview = QStringLiteral(
        "pkg-build {\n"
        "  host.hostname = pkg-build.internal;\n"
        "  interface = em0;\n"
        "  ip4.addr = 192.168.1.40;\n"
        "  path = /jails/pkg-build;\n"
        "  allow.chflags;\n"
        "  exec.clean;\n"
        "}");
    pkgBuild.processes = {
        {6120, QStringLiteral("root"), QStringLiteral("/usr/sbin/cron -s"), 0.1, 14ULL * MiB},
        {6124, QStringLiteral("root"), QStringLiteral("/usr/sbin/syslogd -ss"), 0.0, 6ULL * MiB},
    };

    JailInfo media;
    media.name = QStringLiteral("media-box");
    media.jid = -1;
    media.running = false;
    media.owner = QStringLiteral("Bastille");
    media.jailType = thinJailLabel();
    media.hostname = QStringLiteral("media-box.local");
    media.osRelease = QStringLiteral("15.0-RELEASE");
    media.path = QStringLiteral("/usr/local/bastille/jails/media-box/root");
    media.zfsDataset = QStringLiteral("zroot/bastille/jails/media-box");
    media.vnet = true;
    media.ip4 = QStringLiteral("10.10.0.35/24");
    media.interfaceName = QStringLiteral("bastille0");
    media.startAtBoot = false;
    media.securelevel = 2;
    media.devfsRuleset = QStringLiteral("13");
    media.permissions = {QStringLiteral("exec.clean")};
    media.rctlAvailable = false;
    media.configPath = QStringLiteral("/usr/local/bastille/jails/media-box/jail.conf");
    media.configPreview = QStringLiteral(
        "media-box {\n"
        "  devfs_ruleset = 13;\n"
        "  exec.clean;\n"
        "  host.hostname = media-box.local;\n"
        "  path = /usr/local/bastille/jails/media-box/root;\n"
        "  vnet;\n"
        "}");

    snap.jails = {web, pg, pkgBuild, media};
    return snap;
}

} // namespace freesbee::jails
