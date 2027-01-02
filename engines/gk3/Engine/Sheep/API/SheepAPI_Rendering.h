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

// Sheep SysFuncs related to rendering or capturing what's onscreen.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_RENDERING_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_RENDERING_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

shpvoid EnableIncrementalRendering();  // DEV
shpvoid DisableIncrementalRendering(); // DEV

float GetGamma();              // DEV
shpvoid SetGamma(float gamma); // DEV

shpvoid Enable2xLighting();
shpvoid Disable2xLighting();
float GetLight2xMax();
void SetLight2xMax(float max);

shpvoid SetRenderFlat();      // DEV
shpvoid SetRenderFull();      // DEV
shpvoid SetRenderShaded();    // DEV
shpvoid SetRenderWireframe(); // DEV

shpvoid SetShadowTypeBlobby(); // DEV
shpvoid SetShadowTypeModel();  // DEV
shpvoid SetShadowTypeNone();   // DEV

shpvoid SetSurfaceHigh();   // DEV
shpvoid SetSurfaceLow();    // DEV
shpvoid SetSurfaceNormal(); // DEV

shpvoid DrawFilledRect(int left, int top, int right, int bottom,
					   int red, int green, int blue); // DEV

shpvoid RefreshScreen(); // DEV

shpvoid Screenshot();
shpvoid ScreenshotX(const Common::String &filename); // DEV

// VIDEO
shpvoid PlayFullScreenMovie(const Common::String &movieName);                 // WAIT
shpvoid PlayFullScreenMovieX(const Common::String &movieName, int autoclose); // WAIT
shpvoid PlayMovie(const Common::String &movieName);                           // WAIT

} // namespace GK3

#endif
