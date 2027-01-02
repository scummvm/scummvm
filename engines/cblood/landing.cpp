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
#include "cblood/native_save.h"
#include "cblood/planar.h"
#include "cblood/screen_controller.h"
#include "cblood/upcom_gate.h"
#include "common/debug.h"

namespace CBlood {

void LandingController::update() {
	if (_stage == kTeleportSpeech) {
		if (_sound.isPlaying())
			return;

		_stage = kClosed;
		_panel.updateButtons(kNoButtons);
		beginContact();
		return;
	}

	if (_stage == kContactRejected) {
		if (_panel.hand.pressed & kHandLeft) {
			_panel.hand.pressed &= ~kHandLeft;
			_stage = kClosed;
			_upcom.leaveContact();
			debugC(1, kDebugFlight, "cblood: rejected contact returned");
		}

		return;
	}

	if (_stage == kContactLanding)
		handleLanding();
}

void LandingController::handleLanding() {
	if (!(_panel.hand.pressed & kHandLeft))
		return;

	const uint controls = (int16)_state.carriedAlienOffset >= 0 ? 2 : 1;
	for (uint i = 0; i < controls; ++i) {
		byte bounds[8];
		_resources.readResource(Atari::kLandingControls + i * sizeof(bounds), bounds, sizeof(bounds));
		if (!hitControl(bounds, _panel.hand.x, _panel.hand.y))
			continue;

		_panel.hand.pressed &= ~kHandLeft;
		_stage = kClosed;

		if (i == 0) {
			_upcom.leaveContact();
			debugC(1, kDebugFlight, "cblood: empty landing returned");
		} else {
			_panel.hand.pressed = 0;
			teleportAlienDown();
		}

		return;
	}

	_panel.hand.pressed = 0;
}

void LandingController::teleportAlienDown() {
	const Dialogue::Flags flags = _state.scriptFlags();
	if (!flags.hasBytes(Dialogue::kTransferBytes))
		error("CBlood: missing UPCOM state");

	bool transferred = false;

	if (!UpcomGate::teleportDown(_state.currentPlanet, _state.alienOffset, _state.carriedAlienOffset,
				_state.alienPlanets, sizeof(_state.alienPlanets), flags.data(), Dialogue::kTransferBytes, transferred))
		error("CBlood: invalid carried alien");

	if (transferred) {
		_sound.startSpeech(Sound::kTeleportActivated);
		_window.patchTeleport();
		_stage = kTeleportSpeech;
		debugC(1, kDebugFlight, "cblood: carried alien teleported to planet");
		return;
	}

	_panel.updateButtons(kNoButtons);
	beginContact();
}

void LandingController::beginContact() {
	_stage = kClosed;

	if ((int16)_flight.defenseProgress < 0) {
		_upcom.leaveContact(false);
		return;
	}

	_panel.hand.maxY = 100;

	if ((int16)_state.alienOffset >= 0 && !Alien::validOffset(_state.alienOffset))
		error("CBlood: invalid selected alien offset");

	const Dialogue::Flags flags = _state.scriptFlags();
	if (!flags.contains(Dialogue::kEndingTransfer))
		error("CBlood: missing UPCOM state");

	const UpcomGate::Result gate = UpcomGate::evaluate(_flight.defenseProgress, _state.alienOffset,
			_state.carriedAlienOffset, flags.data(), _state.alienState, _state.upcomRace);

	debugC(1, kDebugFlight, "cblood: OORXX contact gate=%d alien=%d race=%u", (int)gate, (int16)_state.alienOffset,
			_state.upcomRace);

	if (gate == UpcomGate::kLanding) {
		_panel.updateButtons((int16)_state.carriedAlienOffset >= 0 ? kTeleportButton : kNoButtons);
		_panel.hand.pressed = 0;
		_stage = kContactLanding;
		debugC(1, kDebugFlight, "cblood: empty landing controls ready");
		return;
	}

	if (gate == UpcomGate::kRejected) {
		_stage = kContactRejected;
		return;
	}

	_upcom.open(_flight.field);
}

} // namespace CBlood
