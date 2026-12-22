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

#include "cblood/debug.h"
#include "cblood/input.h"
#include "cblood/screen_controller.h"
#include "common/debug.h"
#include "common/system.h"

namespace CBlood {

bool CockpitScreen::open() {
	if (!_fromContact)
		_host.queueDraw(kRestore);

	_fromContact = false;
	_renderer.splitPalette = false;

	if (_hasReturned)
		_panel.clock.poll();

	_hasReturned = true;
	_revealActive = _panel.revealFrame < CockpitPanel::kOorxxFullyVisible;

	if (_panel.revealFrame <= CockpitPanel::kOorxxFullyVisible)
		_host.queueDraw(kOorxx);

	_panel.updateButtons(kCockpitButtons);
	debugC(1, kDebugScreens, "cblood: returned to cockpit");
	return !_host.shouldQuit();
}

void CockpitScreen::disintegrateAlien() {
	if (_state.disintegrateAlien()) {
		_sound.startSpeech(Sound::kDisintegrateActivated);
		_host.queueDraw(kDisintegrPalette);
		_host.queueDraw(kUpcomChamberClear);
	}

	_panel.updateButtons(kNavigationButtons);
	debugC(1, kDebugScreens, "cblood: alien disintegration completed");
}

void CockpitScreen::handleInput() {
	if (_revealActive) {
		_host.waitForDraw();
		if (_panel.revealFrame < CockpitPanel::kOorxxSettled)
			_host.queueDraw(kOorxx);
		else
			_revealActive = false;
	}

	_panel.updateButtons(kCockpitButtons);

	if (!(_panel.hand.pressed & kHandLeft)) {
		_panel.clock.poll();
		return;
	}

	_panel.hand.pressed = 0;

	if (_panel.hit(kDisintegrate))
		disintegrateAlien();
	else if (_panel.hit(kSaveLoad))
		_host.saveLoad();
	else if (_panel.hit(kVisionSpace))
		_host.showPlanet();
	else if (_panel.hit(kGalaxyMap))
		_host.requestMap();
	else if (_panel.hit(kReactivate))
		_host.requestReactivation();
	else
		_panel.clock.poll();
}

} // namespace CBlood
