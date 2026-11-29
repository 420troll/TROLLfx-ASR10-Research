// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "trollfx/es5510_factory_runtime.hpp"
#include <filesystem>
class ASR10RoomPackageProvider final {
public:
    static ASR10RoomPackageProvider& instance();
    const trollfx::es5510::ValidatedEffectPackage* room_package() const noexcept;
private:
    ASR10RoomPackageProvider();
    void load_room_package();
    std::filesystem::path discover_asset_root() const;
    std::filesystem::path root_;
    trollfx::es5510::EffectRegistry registry_;
};
