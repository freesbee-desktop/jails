#pragma once

#include "jail_types.h"
#include <memory>

namespace freesbee::jails {

class JailBackend {
public:
    virtual ~JailBackend() = default;
    virtual JailHostSnapshot query() = 0;
    virtual bool isDemo() const { return false; }
};

std::unique_ptr<JailBackend> createJailBackend(bool demoMode, bool demoEmpty);

} // namespace freesbee::jails
