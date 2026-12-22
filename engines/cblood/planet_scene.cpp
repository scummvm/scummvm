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

#include "cblood/atari_timing.h"
#include "cblood/planet_scene.h"
#include "cblood/screen_controller.h"

namespace CBlood {

void PlanetScene::initData() {
	raster = {
		_resources.readU16(Atari::kRasterToggle),
		_resources.readU16(Atari::kRasterCountdown),
		_resources.readU16(Atari::kRasterStep),
		_resources.readU16(Atari::kRasterOffset)
	};
	_resources.readResource(Atari::kRasterColors, rasterColors, sizeof(rasterColors));

	_resources.readResource(Atari::kPlanetColors, colors, sizeof(colors));
	_resources.readResource(Atari::kDepthPoints, depthPoints, sizeof(depthPoints));
	_resources.readResource(Atari::kDepthState, depthState, sizeof(depthState));
}

void PlanetScene::generateSurface() {
	uint16 palette;
	Planet::terrain(terrain, data, _state.currentPlanet, _state.localSeed, palette, [this](int) {
		_host.pumpFrames();
	});

	byte paletteSource[Planet::kPaletteBytes];
	_resources.readResource(Atari::kSurfacePalettes, paletteSource, sizeof(paletteSource));
	Planet::palettes(colors, paletteSource, palette);
	_renderer.setPlanetPalette(colors);
	_renderer.splitPalette = true;
}

void PlanetScene::startRotation() {
	WRITE_BE_UINT16(data + Planet::kCurve, Planet::kFullRadius);
	Planet::curve(data + Planet::kCurve);
	_host.waitForDraw();
	renderPoint = frames = 0;
	pacer.reset(_host.millis());
	view = Planet::kRotating;
}

void PlanetScene::initDepthPoints() {
	WRITE_BE_UINT16(depthState + Planet::Depth::kLastPoint, Planet::initPoints(depthPoints, _state.localSeed));
}

bool PlanetScene::paletteFrame() {
	if (!paletteActive)
		return false;

	advancePalette();
	raster.fillRows(rasterDelays, rasterColors, _renderer.currentPalette, _renderer.rasterRows);
	_renderer.rasterActive = true;

	return true;
}

void PlanetScene::advancePalette() {
	if (paletteActive)
		advancePaletteTo(_host.millis());
}

void PlanetScene::advancePaletteTo(uint32 now) {
	if (!paletteActive)
		return;

	const uint32 elapsed = Atari::elapsedFrames(now - paletteEpoch);

	while (paletteFrames < elapsed) {
		raster.tick();
		++paletteFrames;
	}
}

void PlanetScene::waitForCycles(uint32 start, uint32 cycles, bool skippable) {
	const uint32 milliseconds = Atari::cycleMillis(cycles);

	while (!_host.shouldQuit() && !(skippable && _host.skipRequested()) && _host.millis() - start < milliseconds) {
		_host.pumpFrames();
		_host.delay(1);
	}
}

} // namespace CBlood
