/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// A helper for easily accessing user preferences.
//
#ifndef GK3_GK3_GKPREFS_H
#define GK3_GK3_GKPREFS_H

#include "gk3/Engine/Persistence/SaveManager.h"

namespace GK3 {

namespace Prefs
{
    inline bool UseOriginalUIScalingLogic()
    {
        return gSaveManager.GetPrefs()->GetBool(PREFS_UI, PREFS_USE_ORIGINAL_UI_SCALING_LOGIC, true);
    }

    inline bool ScaleUIAtHighResolutions()
    {
        return gSaveManager.GetPrefs()->GetBool(PREFS_UI, PREFS_SCALE_UI_AT_HIGH_RESOLUTIONS, true);
    }

    inline int GetMinimumScaleUIHeight()
    {
        return gSaveManager.GetPrefs()->GetInt(PREFS_UI, PREFS_SCALE_UI_MINIMUM_HEIGHT, 1280);
    }

    inline bool UsePixelPerfectUIScaling()
    {
        return gSaveManager.GetPrefs()->GetBool(PREFS_UI, PREFS_PIXEL_PERFECT_UI_SCALING, true);
    }

    inline float GetUIScalingBias()
    {
        return gSaveManager.GetPrefs()->GetFloat(PREFS_UI, PREFS_UI_SCALING_BIAS, 0.0f);
    }
}

} // namespace GK3

#endif
