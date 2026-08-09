// wxl-no-transparent-characters: keep world M2 character-style draws opaque at close camera range.
// Copyright (C) 2026 WarcraftXL
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "NoTransparentCharacters.hpp"

#include "game/Gx.hpp"
#include "wxl/EventScript.hpp"

namespace
{
    namespace ev = wxl::events;
    namespace gx = wxl::game::gx;

    // D3DRS_TEXTUREFACTOR - not in gx::rs; public D3D9 constant.
    constexpr unsigned kTextureFactor = 60;
    constexpr unsigned kOpaqueWhite = 0xFFFFFFFFu;

    class NoTransparentCharacters final : public wxl::ext::EventScript
    {
    public:
        NoTransparentCharacters()
        {
            on<&NoTransparentCharacters::OnM2Batch>(ev::Event::OnM2BatchDraw);
        }

    private:
        // OnM2BatchDraw fires after the native draw with buffers still bound, so a subscriber can
        // re-issue the batch. The close-camera fade is normal src-alpha blending; redrawing the same
        // batch opaque on top keeps the silhouette solid without touching UI character previews that
        // never leave that blend mode armed.
        void OnM2Batch(const ev::M2BatchDrawArgs& args)
        {
            gx::Device9 dev(args.device);
            if (!dev || args.primCount == 0)
                return;

            const unsigned alphaBlend = dev.GetRenderState(gx::rs::kAlphaBlend);
            if (alphaBlend == 0)
                return;

            const unsigned srcBlend = dev.GetRenderState(gx::rs::kSrcBlend);
            const unsigned destBlend = dev.GetRenderState(gx::rs::kDestBlend);
            if (srcBlend != gx::blend::kSrcAlpha || destBlend != gx::blend::kInvSrcAlpha)
                return;

            const unsigned textureFactor = dev.GetRenderState(kTextureFactor);

            dev.SetRenderState(kTextureFactor, kOpaqueWhite);
            dev.SetRenderState(gx::rs::kAlphaBlend, 0);
            dev.DrawIndexedPrimitive(args.primType, args.baseVertex, args.minIndex, args.numVerts,
                                     args.startIndex, args.primCount);

            dev.SetRenderState(kTextureFactor, textureFactor);
            dev.SetRenderState(gx::rs::kSrcBlend, srcBlend);
            dev.SetRenderState(gx::rs::kDestBlend, destBlend);
            dev.SetRenderState(gx::rs::kAlphaBlend, alphaBlend);
        }
    };
}

void InstallNoTransparentCharacters()
{
    static NoTransparentCharacters instance;
    (void)instance;
}
