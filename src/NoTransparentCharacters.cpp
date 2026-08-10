// wxl-no-transparent-characters: revert the client patch that enables the close-camera unit fade.
// Copyright (C) 2026 WarcraftXL
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

#include "NoTransparentCharacters.hpp"

#include "wxl/PluginApi.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace
{
    constexpr const char* kTag = "wxl-no-transparent-characters";

    // Unit alpha store inside the per-frame alpha update at 0x00737390. The function ends with three
    // tails that all compute (requestedAlpha * 255) as a byte; this is the one on the path taken when
    // the owner checks above it fail. A stock 3.3.5a binary computes the byte there and throws it away,
    // leaving the unit's alpha byte at +0xCB untouched -- which is why an unpatched client never fades
    // your character as the camera closes in. This client ships with the store re-enabled, so that path
    // now commits the fade. Putting the six bytes back to nop restores the stock behaviour exactly,
    // without touching a single render state, so ghost / stealth / shadowmeld and every other
    // intentional transparency keep working through their own paths.
    constexpr uintptr_t kUnitAlphaStore = 0x00737441;
    constexpr size_t    kPatchSize = 6;

    // mov byte ptr [esi+0xCB], dl
    constexpr uint8_t kEnabled[kPatchSize] = { 0x88, 0x96, 0xCB, 0x00, 0x00, 0x00 };
    constexpr uint8_t kStock[kPatchSize] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };

    bool WriteCode(void* at, const void* bytes, size_t size)
    {
        DWORD prev = 0;
        if (!VirtualProtect(at, size, PAGE_EXECUTE_READWRITE, &prev))
            return false;

        std::memcpy(at, bytes, size);

        DWORD ignored = 0;
        VirtualProtect(at, size, prev, &ignored);
        FlushInstructionCache(GetCurrentProcess(), at, size);
        return true;
    }
}

bool InstallNoTransparentCharacters(const WXL_Api* api)
{
    if (!api)
        return false;

    auto* at = reinterpret_cast<uint8_t*>(kUnitAlphaStore);

    if (std::memcmp(at, kStock, kPatchSize) == 0)
    {
        api->Log(WXL_LOG_INFO, kTag, "unit alpha store already stock at %08X, nothing to do",
                 unsigned(kUnitAlphaStore));
        return true;
    }

    // Refuse to write over anything but the exact instruction this targets: on a client that patched
    // this site differently, blind nops would corrupt an unrelated instruction boundary.
    if (std::memcmp(at, kEnabled, kPatchSize) != 0)
    {
        api->Log(WXL_LOG_ERROR, kTag,
                 "unexpected bytes at %08X (%02X %02X %02X %02X %02X %02X); refusing to patch",
                 unsigned(kUnitAlphaStore), at[0], at[1], at[2], at[3], at[4], at[5]);
        return false;
    }

    if (!WriteCode(at, kStock, kPatchSize))
    {
        api->Log(WXL_LOG_ERROR, kTag, "VirtualProtect failed at %08X", unsigned(kUnitAlphaStore));
        return false;
    }

    api->Log(WXL_LOG_INFO, kTag, "close-camera unit fade disabled (%08X -> nop)",
             unsigned(kUnitAlphaStore));
    return true;
}
