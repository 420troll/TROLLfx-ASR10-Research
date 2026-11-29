// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "trollfx/es5510_factory_runtime.hpp"
#include <filesystem>
class ASR1044ReverbPackageProvider final {
public:
    static ASR1044ReverbPackageProvider& instance();
    const trollfx::es5510::ValidatedEffectPackage* reverb_package() const noexcept;
private:
    ASR1044ReverbPackageProvider();
    void load_reverb_package();
    std::filesystem::path discover_asset_root() const;
    std::filesystem::path root_;
    trollfx::es5510::EffectRegistry registry_;
};
