// SPDX-License-Identifier: GPL-3.0-only
#include "ASR1044ReverbPackageProvider.h"

namespace {
const FactoryEffectIdentity kReverbIdentity{
    2, "44KHZ REVERB", "12119e86d4d232ab7d7ab4278e9c9dbed9db19a6b6eb352bfb29441181da4486",
    60, 59, 44100.0, 1, {0x48, 2, 1, true}
};
}

ASR1044ReverbPackageProvider& ASR1044ReverbPackageProvider::instance() {
    static ASR1044ReverbPackageProvider provider;
    return provider;
}
ASR1044ReverbPackageProvider::ASR1044ReverbPackageProvider() : provider_(kReverbIdentity) {}
const trollfx::es5510::ValidatedEffectPackage*
ASR1044ReverbPackageProvider::reverb_package() const noexcept { return provider_.package(); }
