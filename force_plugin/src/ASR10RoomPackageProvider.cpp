// SPDX-License-Identifier: GPL-3.0-only
#include "ASR10RoomPackageProvider.h"

namespace {
const FactoryEffectIdentity kRoomIdentity{
    3, "ROOM REVERB", "e9b5a1e019417679aef17c31754e09812640c94156fb5c0aeb4e3e4286416d43",
    89, 88, 29761.895, 1, {0x48, 2, 1, true}
};
}

ASR10RoomPackageProvider& ASR10RoomPackageProvider::instance() {
    static ASR10RoomPackageProvider provider;
    return provider;
}
ASR10RoomPackageProvider::ASR10RoomPackageProvider() : provider_(kRoomIdentity) {}
const trollfx::es5510::ValidatedEffectPackage*
ASR10RoomPackageProvider::room_package() const noexcept { return provider_.package(); }
