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
#include "cblood/screen_controller.h"
#include "common/debug.h"

namespace CBlood {

bool PlanetScreen::scanHit(uint32 address) const {
	const uint x = ((_panel.cursorX + 4) >> 1) & 255;
	const uint y = _panel.cursorY & 255;
	return x >= _resources.readU8(address) && x <= _resources.readU8(address + 1) &&
		y >= _resources.readU8(address + 2) && y <= _resources.readU8(address + 3);
}

void PlanetScreen::showGeophotoPalette() {
	byte palette[64] = {};
	memcpy(palette + 32, _planetColors, 32);
	_renderer.setPlanetPalette(palette);
}

void PlanetScreen::drawScanPass() {
	while (_scan.group < 20) {
		_scan.sample(_terrain + 4);
		_scan.draw(_renderer.screen, _planetColors);
	}
	showGeophotoPalette();
	_scan.begin(_planetState + 30);
}

void PlanetScreen::startGeophoto() {
	_panel.revealFrame = 0;
	_panel.cursorYClamp = 54;
	_host.waitForDraw();
	if (_host.shouldQuit()) return;
	memset(_renderer.screen + 18 * 160, 0, 128 * 160);
	_panel.updateButtons(0x108);
	_sound.startSpeech(0x1d00e);
	memset(_scan.bands, 0, sizeof(_scan.bands));
	if (_state.alienState & 0x10) {
		_state.localSeed = READ_BE_UINT32(_planetState + 24);
		for (int i = 31; i >= 0; --i) {
			uint16 value = Planet::nextRandom(_state.localSeed) & 127;
			if (value <= 56) _scan.bands[i] = (int(value) - 28) * 160;
		}
	}
	_scan.mode = 0;
	showGeophotoPalette();
	_scan.begin(_planetState + 30);
	if (!_atariDrawTiming) drawScanPass();
	_scanTime = _host.millis();
	_scanWork = 0;
	_scanRows = 0;
	_scanSampled = false;
	_scanActive = true;
	debug(1, "cblood: Geophoto started, Vision Planet speech playing");
}

void PlanetScreen::updateGeophoto(uint32 now) {
	// Mean strip costs measured in Hatari, with and without Timer-A speech.
	static const uint32 cycles[2][2] = {{393174, 577611}, {411773, 604133}};
	static const uint32 sampleCycles[2][2] = {{79122, 120153}, {97171, 144534}};
	const uint64 unit = uint64(1) << 32;
	uint32 elapsed = now - _scanTime;
	// Scheduled frames may precede the last wall-clock update.
	if (int32(elapsed) < 0) return;
	_scanTime = now;
	const uint speech = _sound.isPlaying();
	const uint64 rate = uint64(8021247) * unit / (uint64(cycles[_scan.mode != 0][speech]) * 1000);
	_scanWork += uint64(elapsed) * rate;
	if (!_atariDrawTiming && (_panel.pointerButtonLatch & 2)) _scanWork = unit;
	while (_scanActive) {
		const uint64 sampleCost = unit * sampleCycles[_scan.mode != 0][speech] / cycles[_scan.mode != 0][speech];
		if (_scanWork < sampleCost) return;
		if (!_scanSampled) {
			_scan.sample(_terrain + 4);
			_scanSampled = true;
		}
		const uint rows = _scanWork >= unit ? 124 : uint((_scanWork - sampleCost) * 124 / (unit - sampleCost));
		if (rows > _scanRows) {
			_scan.drawRows(_renderer.screen, _scanRows, rows);
			_scanRows = rows;
		}
		if (_scanWork < unit) return;
		_scan.finishStrip(_renderer.screen, _planetColors);
		_scanWork -= unit;
		_scanRows = 0;
		_scanSampled = false;
		showGeophotoPalette();
		debug(2, "cblood: Geophoto mode=%u group=%u phase=%u", _scan.mode, _scan.group, _planetState[31]);
		if (_panel.pointerButtonLatch & 2) {
			_panel.pointerButtonLatch &= ~2;
			if (scanHit(0x1b4de)) {
				_scan.mode ^= 1;
				if (!_atariDrawTiming) {
					_scan.begin(_planetState + 30);
					drawScanPass();
					return;
				}
				debug(1, "cblood: Geophoto mode=%u", _scan.mode);
			} else if (scanHit(0x1b4e6)) {
				_scanActive = false;
				_scanExit = true;
				return;
			} else {
				_panel.pointerButtonLatch = 0;
			}
			_scan.begin(_planetState + 30);
		} else if (_scan.group == 20) {
			debug(1, "cblood: Geophoto scan mode=%u", _scan.mode);
			_scan.begin(_planetState + 30);
		}
	}
}

void PlanetScreen::exitGeophoto() {
	_panel.updateButtons(0x1c0);
	memset(_renderer.screen + 18 * 160, 0, 128 * 160);
	_renderer.setPlanetPalette(_planetColors);
	Planet::projectPoints(_renderer.screen, _depthPoints, _depthState, _state.localSeed);
	Planet::initBuffer(_packedPlanet, _renderer.screen);
	_panel.cursorYClamp = 109;
	_renderPoint = 0;
	_planetPacer.reset(_host.millis());
	_planetActive = true;
	debug(1, "cblood: Geophoto returned to Exterior Vision");
}

} // namespace CBlood
