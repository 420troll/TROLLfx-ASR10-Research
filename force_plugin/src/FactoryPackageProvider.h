// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "trollfx/es5510_factory_runtime.hpp"
#include <filesystem>
#include <string>

struct FactoryEffectIdentity {
    std::uint32_t slot;
    std::string name;
    std::string program_sha256;
    std::uint32_t active_program_words;
    std::uint32_t end_word;
    double factory_rate_hz;
    std::uint8_t variation;
    trollfx::es5510::RoutingDescriptor routing;
};

// Performs all file/hash/index work during construction on the non-audio path.
// The resulting validated descriptor is immutable for the provider lifetime.
class FactoryPackageProvider final {
public:
    explicit FactoryPackageProvider(const FactoryEffectIdentity& identity);
    const trollfx::es5510::ValidatedEffectPackage* package() const noexcept;
private:
    std::filesystem::path discover_asset_root() const;
    void load_package();
    FactoryEffectIdentity identity_;
    std::filesystem::path root_;
    trollfx::es5510::EffectRegistry registry_;
};
