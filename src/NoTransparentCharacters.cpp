// wxl-no-transparent-characters: neutralize close-camera instance fade on the local player.
// Copyright (C) 2026 WarcraftXL
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

#include "NoTransparentCharacters.hpp"

#include "game/Unit.hpp"
#include "game/World.hpp"
#include "offsets/game/M2.hpp"
#include "wxl/EventScript.hpp"
#include "wxl/PluginApi.h"

namespace
{
    namespace ev = wxl::events;
    namespace m2off = wxl::offsets::game::m2;
    namespace unit = wxl::game::unit;
    namespace world = wxl::game::world;

    // ADT/WMO static doodads — never the player body tree.
    constexpr unsigned kOwnerFlagDoodad = 0x20u;
    // Squared camera distance (game units). Close-cam fade only matters inside this band.
    constexpr float kCloseCamDistSq = 64.0f; // 8 yd
    constexpr float kMinInstanceAlpha = 0.05f;
    constexpr float kOpaqueInstanceAlpha = 0.999f;

    using SetupMaterialFn = void(__fastcall*)(void* renderCtx, void* edx);
    SetupMaterialFn g_origSetupMaterial = nullptr;

    // Body M2Instance* for the active player (refreshed on OnUpdate).
    void* g_localRoot = nullptr;

    void* LocalPlayerBodyModel()
    {
        const unsigned long long guid = world::ActivePlayerGuid();
        if (!guid)
            return nullptr;
        void* player = world::ResolveObject(guid, world::kTypeMaskPlayer | world::kTypeMaskUnit);
        if (!player)
            return nullptr;
        return unit::Model(player);
    }

    bool InLocalPlayerTree(const m2off::M2Instance* inst)
    {
        if (!inst || !g_localRoot)
            return false;

        const m2off::M2Instance* cur = inst;
        for (int i = 0; i < 32 && cur; ++i)
        {
            if (cur == g_localRoot)
                return true;
            if (!cur->parent)
                return false;
            cur = reinterpret_cast<const m2off::M2Instance*>(static_cast<uintptr_t>(cur->parent));
        }
        return false;
    }

    // Strip instance-global fade from element alpha so SetupMaterial pushes full opacity for the
    // local player's close-cam fade only. Leaves blend mode, texture alpha, and color/weight tracks.
    void __fastcall HkSetupMaterial(void* renderCtx, void* edx)
    {
        if (renderCtx && g_localRoot)
        {
            auto* inst = *reinterpret_cast<m2off::M2Instance**>(
                static_cast<char*>(renderCtx) + m2off::kOffRenderCtxInstance);
            char* elem = *reinterpret_cast<char**>(
                static_cast<char*>(renderCtx) + m2off::kOffRenderCtxElement);

            if (inst && elem
                && (inst->ownerFlags & kOwnerFlagDoodad) == 0
                && inst->viewDistSq <= kCloseCamDistSq
                && InLocalPlayerTree(inst))
            {
                const float instA = inst->alphaBase * inst->alphaStage;
                if (instA > kMinInstanceAlpha && instA < kOpaqueInstanceAlpha)
                {
                    float* elementAlpha = reinterpret_cast<float*>(elem + m2off::kOffElementAlpha);
                    float restored = *elementAlpha / instA;
                    if (restored > 1.0f)
                        restored = 1.0f;
                    *elementAlpha = restored;
                }
            }
        }

        g_origSetupMaterial(renderCtx, edx);
    }

    class NoTransparentCharacters final : public wxl::ext::EventScript
    {
    public:
        NoTransparentCharacters()
        {
            on<&NoTransparentCharacters::OnUpdate>(ev::Event::OnUpdate);
            on<&NoTransparentCharacters::OnWorldLeave>(ev::Event::OnWorldLeave);
        }

    private:
        void OnUpdate(const ev::UpdateArgs&)
        {
            g_localRoot = LocalPlayerBodyModel();
        }

        void OnWorldLeave(const ev::WorldLeaveArgs&)
        {
            g_localRoot = nullptr;
        }
    };
}

bool InstallNoTransparentCharacters(const WXL_Api* api)
{
    if (!api || !api->HookAttachByName)
        return false;

    static NoTransparentCharacters instance;
    (void)instance;

    if (!api->HookAttachByName("M2.SetupMaterial",
                               reinterpret_cast<void*>(&HkSetupMaterial),
                               reinterpret_cast<void**>(&g_origSetupMaterial),
                               WXL_HOOK_DEFAULT_PRIORITY))
    {
        api->Log(WXL_LOG_ERROR, "wxl-no-transparent-characters",
                 "M2.SetupMaterial hook failed");
        return false;
    }

    api->Log(WXL_LOG_INFO, "wxl-no-transparent-characters",
             "close-camera fade neutralized via M2.SetupMaterial (local player tree only)");
    return true;
}
