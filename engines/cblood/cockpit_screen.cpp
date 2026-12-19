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
#include "cblood/input.h"
#include "common/debug.h"
#include "common/system.h"

namespace CBlood {
bool CockpitScreen::open() {
	if (!_fromContact) _host.queueDraw(kRestore);
	_fromContact = false;
	_renderer.splitPalette = false;
	if (_hasReturned) _panel.pollGameClock();
	_hasReturned = true;
	_revealActive = _panel.revealFrame < 57;
	if (_panel.revealFrame <= 57) _host.queueDraw(kOorxx);
	_panel.updateButtons(0x21e);
	debug(1, "cblood: returned to cockpit");
	return !_host.shouldQuit();
}

void CockpitScreen::disintegrateAlien() {
	if (_state.disintegrateAlien()) {
		_sound.startSpeech(0x1d002);
		_host.queueDraw(kDisintegrPalette);
		_host.queueDraw(kUpcomChamberClear);
	}
	_panel.updateButtons(0x1c);
	debug(1, "cblood: alien disintegration completed");
}

void CockpitScreen::handleInput() {
	if (_revealActive) {
		_host.waitForDraw();
		if (_panel.revealFrame < 59) _host.queueDraw(kOorxx);
		else _revealActive = false;
	}

	_panel.updateButtons(0x21e);
	if (!(_panel.pointerButtonLatch & 2)) {
		_panel.pollGameClock();
		return;
	}
	_panel.pointerButtonLatch = 0;
	auto hit = [&](uint button, uint32 address) {
		if (!(_panel.buttonMask & button)) return false;
		byte bounds[4];
		_resources.readResource(address, bounds, sizeof(bounds));
		return hitControl(bounds, _panel.cursorX, _panel.cursorY);
	};
	if (hit(2, 0x187f6))
		disintegrateAlien();
	else if (hit(4, 0x187fe))
		_host.saveLoad();
	else if (hit(8, 0x18806))
		_host.showPlanet();
	else if (hit(0x10, 0x1880e))
		_host.requestMap();
	else if (hit(0x20, 0x18816))
		_host.requestHyperspace(false);
	else if (hit(0x200, 0x18836))
		_host.requestReactivation();
	else
		_panel.pollGameClock();
}

} // namespace CBlood
