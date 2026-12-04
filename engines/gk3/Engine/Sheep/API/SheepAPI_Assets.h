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

// Sheep SysFuncs related to manipulating game assets.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_ASSETS_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_ASSETS_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

// ASSET PATHS
namespace GK3 {

shpvoid AddPath(const Common::String &pathName); // DEV
shpvoid FullScanPaths();                         // DEV
shpvoid RescanPaths();                           // DEV

// ASSET EXTRACTION
shpvoid Extract(const Common::String &fileSpec, const Common::String &outputPath);
shpvoid ExtractResourceDir(const Common::String &outputFileName);

shpvoid SaveSprite(const Common::String &spriteName, const Common::String &fileName);                      // DEV
shpvoid SaveTexture(const Common::String &textureName, const Common::String &fileName);                    // DEV
shpvoid SaveTextureX(const Common::String &textureName, int surfaceIndex, const Common::String &fileName); // DEV

// ASSET LOADING/UNLOADING
shpvoid UnloadAll();           // DEV
shpvoid UnloadAllAnimations(); // DEV
shpvoid UnloadAllModels();     // DEV
shpvoid UnloadAllMovies();     // DEV
shpvoid UnloadAllScenes();     // DEV
shpvoid UnloadAllSounds();     // DEV
shpvoid UnloadAllSprites();    // DEV
shpvoid UnloadAllTextures();   // DEV

shpvoid UnloadAnimation(const Common::String &animName);  // DEV
shpvoid UnloadModel(const Common::String &modelName);     // DEV
shpvoid UnloadMovie(const Common::String &movieName);     // DEV
shpvoid UnloadScene(const Common::String &sceneName);     // DEV
shpvoid UnloadSound(const Common::String &soundName);     // DEV
shpvoid UnloadSprite(const Common::String &spriteName);   // DEV
shpvoid UnloadTexture(const Common::String &textureName); // DEV

// ASSET EDITING
shpvoid Edit(const Common::String &fileName);     // DEV
shpvoid Open(const Common::String &fileName);     // DEV
shpvoid OpenFile(const Common::String &fileName); // DEV

// MISC
shpvoid NeedDiscResources(int discNum);

} // namespace GK3

#endif
