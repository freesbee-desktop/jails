#pragma once

#include "backend/jail_backend.h"

namespace freesbee::jails {

class DemoBackend final : public JailBackend {
public:
    explicit DemoBackend(bool emptyState = false);
    JailHostSnapshot query() override;
    bool isDemo() const override { return true; }

private:
    bool m_emptyState = false;
};

} // namespace freesbee::jails
