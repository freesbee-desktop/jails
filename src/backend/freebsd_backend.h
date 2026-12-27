#pragma once

#include "backend/jail_backend.h"

namespace freesbee::jails {

class FreeBsdBackend final : public JailBackend {
public:
    JailHostSnapshot query() override;
};

} // namespace freesbee::jails
