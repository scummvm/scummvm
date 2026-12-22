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

void UpcomController::teleportUpcomAlien() {
	Dialogue::Flags flags = _state.scriptFlags();
	if (!flags.hasBytes(Dialogue::kPackedBytes))
		error("CBlood: missing UPCOM target state");

	const UpcomGate::AboardResult result = UpcomGate::teleportAboard(_panel.hand.pressed, _state.alienOffset,
			flags.target(), _state.carriedAlienOffset, flags.data(), flags.size(), _state.disintegrationCredit);

	if (result == UpcomGate::kAboardInvalid)
		error("CBlood: invalid UPCOM alien state");

	if (result == UpcomGate::kAboardNoClick)
		return;

	if (result == UpcomGate::kAboardRejected) {
		_panel.updateButtons(kPassengerButtons);
		return;
	}

	restoreContact(true);
	_state.alienOffset = Alien::kNone;
	_sound.startSpeech(Sound::kTeleportActivated);

	// Finish the button draw before staging the full alien in the screen buffer.
	if (!_options.originalTiming())
		_host.waitForDraw();

	for (uint i = 0; i < UpcomVisual::kPaletteColors; ++i)
		_renderer.palettes[Planar::kCockpit][i] = READ_BE_UINT16(_animationData + i * 2);

	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	WRITE_BE_UINT32(_animationData + UpcomVisual::kCommands, READ_BE_UINT32(_animationData + UpcomVisual::kAboard));

	if (!runAlienFrame())
		error("CBlood: invalid UPCOM teleport visual stream");

	sweepUpcomChamber();

	if (flags.test(Dialogue::kEndingTransfer)) {
		_stage = kReturning;
		beginTorkaEnding();
		return;
	}

	_panel.updateButtons(kPassengerButtons);
	_stage = kReturning;
	_host.requestCockpitFromContact();
}

bool UpcomController::restorePassenger() {
	const bool carried = (int16)_state.carriedAlienOffset >= 0;

	const Dialogue::Flags flags = _state.scriptFlags();
	if (!carried && !flags.target())
		return true;

	if (!carried) {
		beginTorkaEnding();
		return true;
	}

	_panel.hand.maxY = 60;

	if (!UpcomVisual::select(&_visualFile[0], _visualFile.size(), (int16)_state.carriedAlienOffset,
				_animationData, sizeof(_animationData), _animation) ||
			_animation.negative) {
		_panel.hand.maxY = kCockpitLimit;

		return false;
	}

	if (_options.originalPalette())
		applyUpcomPalettes();

	bool success = UpcomVisual::prepareCarried(
			_animationData, sizeof(_animationData), _animation, _renderer.palettes[Planar::kCockpit]) &&
			runAlienFrame();
	if (!_options.originalPalette()) {
		_renderer.splitPalette = false;
		_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	}

	_panel.hand.maxY = kCockpitLimit;
	return success;
}

void UpcomController::beginTorkaEnding() {
	_host.queueDraw(kUpcomChamberClear);
	_panel.hand.maxY = 40;
	_state.carriedAlienOffset = 0;
	_panel.updateButtons(kAllButtons);
	_state.carriedAlienOffset = Alien::kNone;
	if (!_state.scriptFlags().markEnding())
		error("CBlood: missing UPCOM target state");

	showTorkaEnding();
}

void UpcomController::showTorkaEnding() {
	byte tail[2];

	if (_visualFile.empty() ||
			!_resources.readResourceChecked(Atari::kBloodPBase + _visualFile.size(), tail, sizeof(tail)) ||
			!UpcomVisual::selectEnding(&_visualFile[0], _visualFile.size(), tail, sizeof(tail),
					_animationData, sizeof(_animationData), _animation) ||
			!UpcomVisual::initializeCommands(_animationData, sizeof(_animationData), _animation))
		error("CBlood: invalid ending visual resource");
	memcpy(_alternatePalette, _animation.palette, sizeof(_animation.palette));

	for (uint i = 0; i < UpcomVisual::kPaletteColors; ++i)
		_renderer.palettes[Planar::kCockpit][i] = _primaryPalette[i] = READ_BE_UINT16(_animationData + i * 2);

	_renderer.splitPalette = false;
	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);

	if (!runAlienFrame())
		error("CBlood: invalid ending visual stream");

	_panel.hand.maxY = kCockpitLimit;
	_state.handMotion.gate = 0;
	_state.bloodDeadline = 0;
	_state.forceHandTremor = 0xffff;
	_panel.clock.requestRefresh();
	_panel.clock.poll();

	if (!_options.resumeAfterEnding()) {
		_state.handMotion.refresh(0, _state.bloodDeadline, _state.forceHandTremor);
		_host.holdEnding();
		return;
	}

	for (int i = 0; i < 4 && !_host.shouldQuit(); ++i) {
		_panel.updateButtons(kEndingButtons);
		_panel.updateButtons(kNoButtons);
	}

	_state.bloodDeadline = 0xffff;
	_state.forceHandTremor = 0;
	debugC(1, kDebugUpcom, "cblood: Torka ending completed");
	_host.requestCockpitFromContact();
}

void UpcomController::restoreContact(bool refreshAlien) {
	if (refreshAlien) {
		const Dialogue::Flags flags = _state.scriptFlags();
		if (!flags.readContact(_state.alienOffset, _state.alienState))
			error("CBlood: invalid contact alien state");
	}

	_panel.revealFrame = _replyShowsOorxx ? CockpitPanel::kOorxxSettled : 0;
	_window.prepareReturn(_replyShowsOorxx);
	_replyShowsOorxx = false;
	_host.queueDraw(kFlightRestore);
	_renderer.splitPalette = false;
	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	_panel.updateButtons(kPassengerButtons);
	_panel.hand.maxY = kCockpitLimit;
	_panel.hand.pressed = 0;
}

void UpcomController::leaveContact(bool refreshAlien) {
	restoreContact(refreshAlien);
	_stage = kReturning;
	_host.requestCockpitFromContact();
}

} // namespace CBlood
