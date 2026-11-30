// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "FactoryPackageProvider.h"
class ASR1044ReverbPackageProvider final {
public:
    static ASR1044ReverbPackageProvider& instance();
    const trollfx::es5510::ValidatedEffectPackage* reverb_package() const noexcept;
private:
    ASR1044ReverbPackageProvider();
    FactoryPackageProvider provider_;
};
