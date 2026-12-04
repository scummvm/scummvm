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

namespace GK3 {

// ASSET PATHS
shpvoid AddPath(const std::string &pathName); // DEV
shpvoid FullScanPaths();                      // DEV
shpvoid RescanPaths();                        // DEV

// ASSET EXTRACTION
shpvoid Extract(const std::string &fileSpec, const std::string &outputPath);
shpvoid ExtractResourceDir(const std::string &outputFileName);

shpvoid SaveSprite(const std::string &spriteName, const std::string &fileName);                      // DEV
shpvoid SaveTexture(const std::string &textureName, const std::string &fileName);                    // DEV
shpvoid SaveTextureX(const std::string &textureName, int surfaceIndex, const std::string &fileName); // DEV

// ASSET LOADING/UNLOADING
shpvoid UnloadAll();           // DEV
shpvoid UnloadAllAnimations(); // DEV
shpvoid UnloadAllModels();     // DEV
shpvoid UnloadAllMovies();     // DEV
shpvoid UnloadAllScenes();     // DEV
shpvoid UnloadAllSounds();     // DEV
shpvoid UnloadAllSprites();    // DEV
shpvoid UnloadAllTextures();   // DEV

shpvoid UnloadAnimation(const std::string &animName);  // DEV
shpvoid UnloadModel(const std::string &modelName);     // DEV
shpvoid UnloadMovie(const std::string &movieName);     // DEV
shpvoid UnloadScene(const std::string &sceneName);     // DEV
shpvoid UnloadSound(const std::string &soundName);     // DEV
shpvoid UnloadSprite(const std::string &spriteName);   // DEV
shpvoid UnloadTexture(const std::string &textureName); // DEV

// ASSET EDITING
shpvoid Edit(const std::string &fileName);     // DEV
shpvoid Open(const std::string &fileName);     // DEV
shpvoid OpenFile(const std::string &fileName); // DEV

// MISC
shpvoid NeedDiscResources(int discNum);

} // namespace GK3

#endif
