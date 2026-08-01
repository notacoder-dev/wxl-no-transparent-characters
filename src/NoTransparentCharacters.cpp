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

#include <d3d9.h>

#include "events/Event.hpp"
#include "events/EventScript.hpp"
#include "game/gx/Gx.hpp"

namespace wxl::scripts::notransparent
{
    namespace ev = wxl::events;
    namespace gx = wxl::game::gx;

    class NoTransparentCharacters final : public ev::EventScript
    {
    public:
        NoTransparentCharacters()
        {
            on<&NoTransparentCharacters::OnM2Batch>(ev::Event::OnM2BatchDraw);
        }

    private:
        struct SavedRenderState
        {
            bool active = false;
            unsigned alphaBlend = 0;
            unsigned srcBlend = 0;
            unsigned destBlend = 0;
            unsigned textureFactor = 0;
        };

        void OnM2Batch(const ev::M2BatchDrawArgs& args)
        {
            gx::Device9 dev(args.device);
            if (!dev)
                return;

            if (args.phase == 1)
            {
                Restore(dev);
                return;
            }

            if (args.uiModelPass || args.primCount == 0)
                return;

            const unsigned alphaBlend = dev.GetRenderState(D3DRS_ALPHABLENDENABLE);
            if (alphaBlend == 0)
                return;

            const unsigned srcBlend = dev.GetRenderState(D3DRS_SRCBLEND);
            const unsigned destBlend = dev.GetRenderState(D3DRS_DESTBLEND);
            if (srcBlend != D3DBLEND_SRCALPHA || destBlend != D3DBLEND_INVSRCALPHA)
                return;

            saved_.active = true;
            saved_.alphaBlend = alphaBlend;
            saved_.srcBlend = srcBlend;
            saved_.destBlend = destBlend;
            saved_.textureFactor = dev.GetRenderState(D3DRS_TEXTUREFACTOR);

            // The close-camera fade arrives as normal src-alpha blending on world M2 batches.
            // Making only this native draw opaque keeps UI character previews and additive effects alone.
            dev.SetRenderState(D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB(255, 255, 255, 255));
            dev.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        }

        void Restore(gx::Device9 dev)
        {
            if (!saved_.active)
                return;

            dev.SetRenderState(D3DRS_TEXTUREFACTOR, saved_.textureFactor);
            dev.SetRenderState(D3DRS_SRCBLEND, saved_.srcBlend);
            dev.SetRenderState(D3DRS_DESTBLEND, saved_.destBlend);
            dev.SetRenderState(D3DRS_ALPHABLENDENABLE, saved_.alphaBlend);
            saved_.active = false;
        }

        SavedRenderState saved_;
    };

    NoTransparentCharacters g_noTransparentCharacters;
}
