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

#include "gk3/Engine/Sheep/API/SheepAPI_Assets.h"

#include "gk3/Engine/Assets/AssetManager.h"

namespace GK3 {

shpvoid AddPath(const Common::String &pathName) {
	// Search paths are SearchMan's job under ScummVM. No-op.
	return 0;
}
RegFunc1(AddPath, void, string, IMMEDIATE, DEV_FUNC);

shpvoid FullScanPaths() {
	// Scans and indexes assets on all search paths. Really only useful when dealing with loose files.
	// I don't think this needs to do anything in G-Engine. No-op?
	return 0;
}
RegFunc0(FullScanPaths, void, IMMEDIATE, DEV_FUNC);

shpvoid RescanPaths() {
	// Same as full scan paths, but dumps any existing indexes as well.
	// Again, don't think this needs to do anything in G-Engine. No-op.
	return 0;
}
RegFunc0(RescanPaths, void, IMMEDIATE, DEV_FUNC);

shpvoid Extract(const Common::String &fileSpec, const Common::String &outputPath) {
	// TODO: fileSpec should support regex if surrounded by { }.
	// TODO: fileSpec prefixed with @ indicates a "listing file" - what's a listing file? Perhaps a file that lists assets to extract?

	// An empty output path defaults to EXE directory.
	// If a path is provided, absolute or relative paths will work.
	gAssetManager->ExtractAsset(fileSpec, outputPath);
	return 0;
}
RegFunc2(Extract, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid NeedDiscResources(int discNum) {
	// In the original game, this would check that all the resources from disk 1/2/3 were loaded.
	// If not, it would show the prompt to "Please Insert CD X".
	// This isn't needed right now, but could be implemented for completeness if we really wanted.
	return 0;
}
RegFunc1(NeedDiscResources, void, int, IMMEDIATE, REL_FUNC);

void LinkSheepAPI_Assets() {
	AddPath_Register();
	FullScanPaths_Register();
	RescanPaths_Register();
	Extract_Register();
	NeedDiscResources_Register();
}

} // namespace GK3
