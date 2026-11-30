// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "FactoryPackageProvider.h"
class ASR10RoomPackageProvider final {
public:
    static ASR10RoomPackageProvider& instance();
    const trollfx::es5510::ValidatedEffectPackage* room_package() const noexcept;
private:
    ASR10RoomPackageProvider();
    FactoryPackageProvider provider_;
};
