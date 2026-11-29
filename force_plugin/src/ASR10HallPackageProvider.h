// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "trollfx/es5510_factory_runtime.hpp"
#include <filesystem>

class ASR10HallPackageProvider final {
public:
    static ASR10HallPackageProvider& instance();
    const trollfx::es5510::ValidatedEffectPackage* hall_package() const noexcept;
    const std::filesystem::path& asset_root() const noexcept { return root_; }

private:
    ASR10HallPackageProvider();
    void load_hall_package();
    std::filesystem::path discover_asset_root() const;
    std::filesystem::path root_;
    trollfx::es5510::EffectRegistry registry_;
};
