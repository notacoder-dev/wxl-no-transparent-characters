// wxl-no-transparent-characters: revert the client patch that enables the close-camera unit fade.
// Copyright (C) 2026 WarcraftXL
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

#pragma once

struct WXL_Api;

/// Restores the stock unit-alpha store, disabling the close-camera fade. Returns false if the
/// target site does not carry the expected instruction.
bool InstallNoTransparentCharacters(const WXL_Api* api);
