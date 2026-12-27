#include "backend/demo_backend.h"
#include "jail_parsers.h"

#include <QLocale>
#include <cstdio>
#include <cstdlib>

using namespace freesbee::jails;

namespace {

int g_failures = 0;

void expect(bool cond, const char *msg)
{
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    }
}

void testFreeBsdParsers()
{
    const QString jlsOut = QStringLiteral(
        "jid=4 name=web-dev host.hostname=web-dev.local path=/usr/local/bastille/jails/web-dev/root "
        "osrelease=15.1-RELEASE vnet=new ip4.addr=10.10.0.12 securelevel=2 devfs_ruleset=13 allow.raw_sockets=1\n"
        "jid=9 name=pkg-build host.hostname=pkg-build.internal path=/jails/pkg-build "
        "osrelease=15.1-RELEASE ip4.addr=192.168.1.40 allow.chflags=1\n");

    auto running = parseJlsOutput(jlsOut);
    expect(running.size() == 2, "parseJlsOutput parses 2 running jails");
    expect(running[0].name == QStringLiteral("web-dev") && running[0].jid == 4 && running[0].vnet
           && running[0].owner == QStringLiteral("Bastille"),
           "web-dev parsed with VNET and Bastille owner");
    expect(running[0].permissions.contains(QStringLiteral("allow.raw_sockets")), "allow.raw_sockets parsed");
    expect(running[1].name == QStringLiteral("pkg-build") && !running[1].vnet
           && running[1].owner == QStringLiteral("jail.conf"),
           "pkg-build parsed with shared IP and jail.conf owner");

    const QString confText = QStringLiteral(
        "# sample\n"
        "media-box {\n"
        "  host.hostname = media-box.local;\n"
        "  path = /usr/local/bastille/jails/media-box/root;\n"
        "  ip4.addr = 10.10.0.35/24;\n"
        "  vnet;\n"
        "  vnet.interface = e0b_media;\n"
        "  exec.clean;\n"
        "}\n");
    const auto configured = parseJailConf(confText, QStringLiteral("Bastille"),
                                          QStringLiteral("/usr/local/bastille/jails/media-box/jail.conf"));
    expect(configured.size() == 1 && configured[0].name == QStringLiteral("media-box")
           && !configured[0].running && configured[0].vnet && configured[0].ip4 == QStringLiteral("10.10.0.35/24"),
           "parseJailConf extracts stopped jail block");

    const QString zfsOut = QStringLiteral(
        "zroot\t/\n"
        "zroot/bastille/jails/web-dev\t/usr/local/bastille/jails/web-dev\n"
        "zroot/bastille/jails/media-box\t/usr/local/bastille/jails/media-box\n");
    const auto zfsMap = parseZfsMountMap(zfsOut);
    expect(zfsMap.value(QStringLiteral("/usr/local/bastille/jails/web-dev")) == QStringLiteral("zroot/bastille/jails/web-dev"),
           "parseZfsMountMap maps mountpoint to dataset");

    QSet<QString> autostart = {QStringLiteral("web-dev")};
    mergeAndEnrichJails(running, configured, zfsMap, autostart);
    expect(running.size() == 3, "mergeAndEnrichJails combines running + stopped");
    expect(running[0].running && running[1].running && !running[2].running, "running jails sorted before stopped");
    bool matchedWebDataset = false;
    for (const JailInfo &j : running) {
        if (j.name == QStringLiteral("web-dev"))
            matchedWebDataset = (j.zfsDataset == QStringLiteral("zroot/bastille/jails/web-dev") && j.startAtBoot);
    }
    expect(matchedWebDataset, "longest-prefix ZFS dataset and autostart applied");

    const QString psOut = QStringLiteral(
        " 4102 www   0.2  28672 nginx: master process /usr/local/sbin/nginx\n"
        " 4188 node  1.5 141312 node /srv/app/server.js\n");
    const auto procs = parsePsJailOutput(psOut);
    expect(procs.size() == 2 && procs[0].pid == 4102 && procs[1].user == QStringLiteral("node"),
           "parsePsJailOutput parses jail processes");

    double cpu = 0.0;
    quint64 mem = 0;
    const QString rctlOut = QStringLiteral("cputime=120\npcpu=2.4\nmemoryuse=297795584\n");
    expect(parseRctlUsage(rctlOut, &cpu, &mem) && cpu > 2.0 && mem == 297795584ULL,
           "parseRctlUsage parses pcpu and memoryuse");
}

void testDemoBackends()
{
    DemoBackend populated(false);
    const JailHostSnapshot s1 = populated.query();
    expect(s1.jails.size() == 4 && s1.rctlEnabled && s1.terminalAvailable, "DemoBackend populated");

    DemoBackend empty(true);
    const JailHostSnapshot s2 = empty.query();
    expect(s2.jails.isEmpty() && !s2.terminalAvailable, "DemoBackend empty state");
}

void testSecurityBoundaries()
{
    // 1. Strict jail name validation (prevents option/command injection and path traversal)
    expect(isValidJailName(QStringLiteral("web-dev")), "normal jail name allowed");
    expect(isValidJailName(QStringLiteral("db_01.prod")), "alnum/dot/underscore jail name allowed");
    expect(!isValidJailName(QStringLiteral("")), "empty jail name rejected");
    expect(!isValidJailName(QStringLiteral("-rf")), "leading hyphen rejected");
    expect(!isValidJailName(QStringLiteral("../etc")), "traversal jail name rejected");
    expect(!isValidJailName(QStringLiteral("web;rm -rf /")), "shell metacharacters rejected");
    expect(!isValidJailName(QStringLiteral("web\nid")), "newline rejected");
    expect(!isValidJailName(QString(100, QLatin1Char('a'))), "oversized jail name rejected");

    // 2. Config file path allowlist
    expect(isSafeConfigFilePath(QStringLiteral("/etc/jail.conf")), "/etc/jail.conf allowed");
    expect(isSafeConfigFilePath(QStringLiteral("/usr/local/bastille/jails/web/jail.conf")), "bastille jail.conf allowed");
    expect(!isSafeConfigFilePath(QStringLiteral("/etc/master.passwd")), "/etc/master.passwd rejected");
    expect(!isSafeConfigFilePath(QStringLiteral("/etc/jail.conf.d/../../etc/shadow")), "traversal config rejected");
    expect(!isSafeConfigFilePath(QStringLiteral("/etc/jail.conf\n")), "control char config rejected");

    // 3. External URL validation
    expect(isSafeExternalUrl(QStringLiteral("https://docs.freebsd.org/en/books/handbook/jails/")), "https handbook allowed");
    expect(!isSafeExternalUrl(QStringLiteral("http://docs.freebsd.org/")), "http rejected");
    expect(!isSafeExternalUrl(QStringLiteral("file:///etc/passwd")), "file:// rejected");
    expect(!isSafeExternalUrl(QStringLiteral("javascript:alert(1)")), "javascript: rejected");
    expect(!isSafeExternalUrl(QStringLiteral("https://user:pass@example.com/")), "userinfo rejected");

    // 4. Text & config sanitization (BiDi overrides/isolates & ANSI escapes)
    const QString dirty = QStringLiteral("jail\u202Eevil\u2066iso\u2069\x1B[31m\nfoo");
    const QString clean = sanitizeText(dirty, 32);
    expect(!clean.contains(QChar(0x202E)) && !clean.contains(QChar(0x2066)) && !clean.contains(QLatin1Char('\x1B')),
           "sanitizeText strips BiDi and ANSI escapes");
    const QString cleanConf = sanitizeMultilineConfig(QStringLiteral("web {\n  \u202Epath = /j;\x1B[0m\n}"));
    expect(cleanConf.contains(QLatin1Char('\n')) && !cleanConf.contains(QChar(0x202E)) && !cleanConf.contains(QLatin1Char('\x1B')),
           "sanitizeMultilineConfig preserves newlines while stripping control/BiDi");

    // 5. Malformed / hostile jls input resilience
    const auto badJls = parseJlsOutput(QStringLiteral("jid=abc name=bad\njid=5 name=../evil path=/tmp\n"));
    expect(badJls.isEmpty(), "hostile jls entries rejected");
}

} // namespace

// Usage without root, limits only when read, Bastille thin/thick by the
// fstab's contents, and numbers in the user's locale.
void testUsageAndLayout()
{
    JailInfo j;
    j.running = true;
    j.processes = {{10, QStringLiteral("root"), QStringLiteral("nginx"), 1.5, 8ULL * 1024 * 1024},
                   {11, QStringLiteral("www"), QStringLiteral("php"), 0.3, 24ULL * 1024 * 1024}};
    applyProcessTotals(j);
    expect(j.statsAvailable && qAbs(j.cpuPercent - 1.8) < 1e-9 && j.memoryBytes == 32ULL * 1024 * 1024,
           "applyProcessTotals sums the jail's processes");

    JailInfo stopped;
    applyProcessTotals(stopped);
    expect(!stopped.statsAvailable, "a stopped jail has no usage");

    quint64 limit = 0;
    expect(parseRctlMemoryLimit(QStringLiteral("jail:web:memoryuse:deny=2147483648\njail:web:maxproc:deny=200\n"), &limit)
               && limit == 2147483648ULL,
           "parseRctlMemoryLimit reads memoryuse");
    expect(!parseRctlMemoryLimit(QStringLiteral("jail:web:maxproc:deny=200\n"), &limit), "no memoryuse rule, no limit");

    expect(isBastilleThinFstab(QStringLiteral(
               "/usr/local/bastille/releases/15.1-RELEASE /usr/local/bastille/jails/web/root/.bastille nullfs ro 0 0\n")),
           "a release mount means a thin jail");
    expect(!isBastilleThinFstab(QString()) && !isBastilleThinFstab(QStringLiteral("# /usr/local/bastille/releases/x\n")),
           "an empty or commented fstab means a thick jail");

    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    expect(formatPercent(1.8) == QStringLiteral("1,8%"), "formatPercent in pt_BR");
    expect(formatBytes(4509715660ULL) == QStringLiteral("4,2 GiB"), "formatBytes in pt_BR");
    QLocale::setDefault(QLocale::c());
}

int main()
{
    QLocale::setDefault(QLocale::c());

    testUsageAndLayout();
    testFreeBsdParsers();
    testDemoBackends();
    testSecurityBoundaries();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d test(s) failed.\n", g_failures);
        return EXIT_FAILURE;
    }
    std::printf("All jails_core tests passed.\n");
    return EXIT_SUCCESS;
}
