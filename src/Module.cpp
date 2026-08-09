// wxl-no-transparent-characters: extension entry points.
// Copyright (C) 2026 WarcraftXL
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

#include "NoTransparentCharacters.hpp"

#include "wxl/EventScript.hpp"
#include "wxl/PluginApi.h"

const WXL_PluginInfo* __cdecl WXL_Query(void)
{
    static const WXL_PluginInfo info = {
        sizeof(WXL_PluginInfo),
        WXL_API_VERSION,
        "wxl-no-transparent-characters",
        1,
        WXL_CLIENT_BUILD,
    };
    return &info;
}

int __cdecl WXL_Load(const WXL_Api* api)
{
    if (!api || api->apiVersion != WXL_API_VERSION)
        return 0;

    wxl::ext::EventScript::Bind(api);
    if (!InstallNoTransparentCharacters(api))
        return 0;
    return 1;
}
