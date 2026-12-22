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
#include "cblood/debug.h"
#include "cblood/input.h"
#include "cblood/planar.h"
#include "cblood/planet_geophoto.h"
#include "cblood/screen_controller.h"
#include "common/debug.h"

namespace CBlood {

void GeophotoController::initData() {
	_resources.readResource(Atari::kScanColors, _scan.colors, sizeof(_scan.colors));
	_resources.readResource(Atari::kScanMasks, _scan.masks, sizeof(_scan.masks));
	_scan.colorStep = _resources.readU16(Atari::kScanColorStep);
}

bool GeophotoController::scanHit(uint32 address) const {
	byte bounds[4];
	_resources.readResource(address, bounds, sizeof(bounds));
	return hitControl(bounds, _panel.hand.x, _panel.hand.y);
}

void GeophotoController::showGeophotoPalette() {
	_renderer.setAlternatePalette(_scene.colors, 18, 144);
}

void GeophotoController::drawScanPass() {
	while (_scan.group < 20) {
		_scan.sample(_scene.terrain + Planet::Terrain::kHeader);
		_scan.draw(_renderer.screen, _scene.colors);
	}

	showGeophotoPalette();
	_scan.begin(_scene.data + Planet::kRotation);
}

void GeophotoController::startGeophoto() {
	_panel.revealFrame = 0;
	_panel.hand.maxY = 54;
	_host.waitForDraw();

	if (_host.shouldQuit())
		return;

	Planet::clearViewport(_renderer.screen);
	_panel.updateButtons(kScanButtons);
	_sound.startSpeech(Sound::kVisionPlanet);
	memset(_scan.bands, 0, sizeof(_scan.bands));

	if (_state.alienState & Alien::mask(Alien::kDynamicTerrain)) {
		_state.localSeed = READ_BE_UINT32(_scene.data + Planet::kSelection);
		for (int i = 31; i >= 0; --i) {
			uint16 value = Planet::nextRandom(_state.localSeed) & 127;
			if (value <= 56)
				_scan.bands[i] = ((int)value - 28) * Planar::kPitch;
		}
	}

	_scan.mode = 0;
	showGeophotoPalette();
	_scan.begin(_scene.data + Planet::kRotation);

	if (!_options.originalTiming())
		drawScanPass();

	_scanTime = _host.millis();
	_scanWork = 0;
	_scanRows = 0;
	_scanSampled = false;
	_scene.view = Planet::kScanning;
	debugC(1, kDebugNavigation, "cblood: Geophoto started, Vision Planet speech playing");
}

void GeophotoController::updateGeophoto(uint32 now) {
	// Mean strip costs measured in Hatari, with and without Timer-A speech.
	constexpr uint64 unit = (uint64)1 << 32;

	struct StripTiming {
		uint64 rate, sampleCost;

		constexpr StripTiming(uint32 cycles, uint32 sampleCycles)
			: rate(Atari::kClockHz * unit / ((uint64)cycles * 1000)),
			  sampleCost(unit * sampleCycles / cycles) {}
	};

	static constexpr StripTiming timing[2][2] = {
		{{393174, 79122}, {577611, 120153}},
		{{411773, 97171}, {604133, 144534}}
	};
	uint32 elapsed = now - _scanTime;

	// Scheduled frames may precede the last wall-clock update.
	if ((int32)elapsed < 0)
		return;

	_scanTime = now;
	const uint speech = _sound.isPlaying();
	_scanWork += elapsed * timing[_scan.mode != 0][speech].rate;

	if (!_options.originalTiming() && (_panel.hand.pressed & kHandLeft))
		_scanWork = unit;

	while (_scene.view == Planet::kScanning) {
		const uint64 sampleCost = timing[_scan.mode != 0][speech].sampleCost;
		if (_scanWork < sampleCost)
			return;

		if (!_scanSampled) {
			_scan.sample(_scene.terrain + Planet::Terrain::kHeader);
			_scanSampled = true;
		}

		const uint rows = _scanWork >= unit ? 124 : (uint)((_scanWork - sampleCost) * 124 / (unit - sampleCost));

		if (rows > _scanRows) {
			_scan.drawRows(_renderer.screen, _scanRows, rows);
			_scanRows = rows;
		}

		if (_scanWork < unit)
			return;

		_scan.finishStrip(_renderer.screen, _scene.colors);
		_scanWork -= unit;
		_scanRows = 0;
		_scanSampled = false;
		showGeophotoPalette();
		debugC(2, kDebugNavigation, "cblood: Geophoto mode=%u group=%u phase=%u",
				_scan.mode, _scan.group, _scene.data[Planet::kPhaseByte]);

		if (_panel.hand.pressed & kHandLeft) {
			_panel.hand.pressed &= ~kHandLeft;
			if (scanHit(Atari::kScanModeBounds)) {
				_scan.mode ^= 1;
				if (!_options.originalTiming()) {
					_scan.begin(_scene.data + Planet::kRotation);
					drawScanPass();
					return;
				}

				debugC(1, kDebugNavigation, "cblood: Geophoto mode=%u", _scan.mode);
			} else if (scanHit(Atari::kScanExitBounds)) {
				_scene.view = Planet::kInactive;
				_scene.action = Planet::kEndScan;
				return;
			} else {
				_panel.hand.pressed = 0;
			}

			_scan.begin(_scene.data + Planet::kRotation);
		} else if (_scan.group == 20) {
			debugC(1, kDebugNavigation, "cblood: Geophoto scan mode=%u", _scan.mode);
			_scan.begin(_scene.data + Planet::kRotation);
		}
	}
}

void GeophotoController::exitGeophoto() {
	_panel.updateButtons(kPlanetButtons);
	Planet::clearViewport(_renderer.screen);
	_renderer.setPlanetPalette(_scene.colors);
	Planet::projectPoints(_renderer.screen, _scene.depthPoints, _scene.depthState, _state.localSeed);
	Planet::initBuffer(_scene.packed, _renderer.screen);
	_panel.hand.maxY = kCockpitLimit;
	_scene.renderPoint = 0;
	_scene.pacer.reset(_host.millis());
	_scene.view = Planet::kRotating;
	debugC(1, kDebugNavigation, "cblood: Geophoto returned to Exterior Vision");
}

} // namespace CBlood
