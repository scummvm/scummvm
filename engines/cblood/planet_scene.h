/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_PLANET_SCENE_H
#define CBLOOD_PLANET_SCENE_H

#include "cblood/destruction.h"
#include "cblood/planet.h"
#include "cblood/screen.h"

namespace CBlood {

class PlanetScene : private ScreenContext {
public:
	explicit PlanetScene(const ScreenContext &context) : ScreenContext(context) {}

	void initData();
	void generateSurface();
	void startRotation();
	void initDepthPoints();

	bool paletteFrame();
	void advancePalette();
	void advancePaletteTo(uint32 now);
	void waitForCycles(uint32 start, uint32 cycles, bool skippable = false);

	Planet::View view = Planet::kInactive;
	Planet::Action action = Planet::kNoAction;
	byte data[Planet::kStateBytes], colors[64];
	byte terrain[Planet::Terrain::kStorage] = {};
	byte packed[Planet::kPackedBytes] = {};
	byte depthPoints[Planet::Depth::kCapacity * Planet::Depth::kPointSize];
	byte depthState[Planet::Depth::kStateBytes];
	uint renderPoint = 0, frames = 0;
	Planet::RenderPacer pacer;

	PaletteRaster raster;
	uint32 paletteEpoch = 0, paletteFrames = 0;
	byte rasterColors[2048], rasterDelays[40];
	bool paletteActive = false;
};

} // namespace CBlood

#endif
