#include "backend/linux_backend.h"
#include "backend/demo_backend.h"

#include <QCoreApplication>

namespace freesbee::jails {

JailHostSnapshot LinuxBackend::query()
{
    JailHostSnapshot snap;
    snap.osRelease = QStringLiteral("Linux (dev mode)");
    snap.managersSummary = QCoreApplication::translate("LinuxBackend", "FreeBSD jails unavailable on Linux");
    snap.rctlEnabled = false;
    snap.terminalAvailable = false;
    snap.linuxDevMode = true;
    return snap;
}

std::unique_ptr<JailBackend> createJailBackend(bool demoMode, bool demoEmpty)
{
    if (demoMode || demoEmpty)
        return std::make_unique<DemoBackend>(demoEmpty);
    return std::make_unique<LinuxBackend>();
}

} // namespace freesbee::jails
