// wxl-no-transparent-characters: undo close-camera fade only; keep ghost/stealth/etc.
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

#include <cmath>

namespace
{
    namespace ev = wxl::events;
    namespace m2off = wxl::offsets::game::m2;
    namespace unit = wxl::game::unit;
    namespace world = wxl::game::world;

    constexpr unsigned kOwnerFlagDoodad = 0x20u;
    // Only adjust draws while this close to the camera.
    constexpr float kCloseCamDistSq = 64.0f; // 8 yd

    using SetupMaterialFn = void(__fastcall*)(void* renderCtx, void* edx);
    SetupMaterialFn g_origSetupMaterial = nullptr;

    void* g_localRoot = nullptr;
    // Intentional instance opacity (ghost / stealth / shadowmeld). Updated whenever we are
    // outside the close-cam band, or when opacity drops without the camera zooming in.
    float g_baselineInstAlpha = 1.0f;
    float g_lastDistSq = 1.0e9f;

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

    void RefreshBaseline(const m2off::M2Instance* body)
    {
        if (!body)
            return;

        const float a = body->alphaBase * body->alphaStage;
        const float d = body->viewDistSq;

        if (d >= kCloseCamDistSq)
        {
            // Outside the fix band: current opacity is the intentional baseline
            // (includes Shadowmeld / stealth / ghost at normal zoom).
            g_baselineInstAlpha = a;
        }
        else if (a + 0.02f < g_baselineInstAlpha && d + 2.0f >= g_lastDistSq)
        {
            // Inside the fix band: opacity fell but the camera is not zooming in
            // (Shadowmeld/stealth activated while already zoomed). Adopt it.
            g_baselineInstAlpha = a;
        }

        g_lastDistSq = d;
    }

    // Scale element alpha by (baseline / currentInstanceAlpha) so only the extra fade from
    // zooming in is removed. Ghost/stealth baked into the far-camera baseline is preserved.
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
                const float base = g_baselineInstAlpha;
                if (base > 1e-4f && instA > 1e-4f && instA < base * 0.999f)
                {
                    float* elementAlpha = reinterpret_cast<float*>(elem + m2off::kOffElementAlpha);
                    float restored = *elementAlpha * (base / instA);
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
            if (g_localRoot)
                RefreshBaseline(static_cast<const m2off::M2Instance*>(g_localRoot));
        }

        void OnWorldLeave(const ev::WorldLeaveArgs&)
        {
            g_localRoot = nullptr;
            g_baselineInstAlpha = 1.0f;
            g_lastDistSq = 1.0e9f;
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
             "close-cam fade only (preserves far-camera baseline opacity)");
    return true;
}
