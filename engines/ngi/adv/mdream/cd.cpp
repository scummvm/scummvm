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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "audio/mixer.h"
#include "backends/audiocd/audiocd.h"
#include "common/debug.h"
#include "common/str.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

// the commands of the build of 1999 do not ask for a notification, the status is polled instead
Common::String playCommand(int track) {
	const char *notify = czechRules() ? "" : " notify";

	if (track < 18)
		return Common::String::format("play cddream from %d to %d%s", track, track + 1, notify);

	return Common::String::format("play cddream from %d%s", track, notify);
}

} // End of anonymous namespace

// mciSendString "play cddream from N": the track plays once, from its file if there is one;
// the disc starts with a data track, so MCI track N is the audio track (file) N - 1
void Runtime::cdSend(const Common::String &command) {
	int track = 0;

	if (sscanf(command.c_str(), "play cddream from %d", &track) != 1)
		return;

	debug(1, "Runtime::cdSend: the track %d", track);

	// MCI track 1 is the data track
	if (track < 2)
		return;

	_vm->_system->getAudioCDManager()->play(track - 1, 1, 0, 0);
}

// mciSendString "stop cddream"
void Runtime::cdStop() {
	_vm->_system->getAudioCDManager()->stop();
}

// cd_queueTrack (410630, 4083D0): the build of 1999 also keeps the track and the step of the fade
void Runtime::cdQueueTrack(int track) {
	if (!_soundOn)
		return;

	_cdCommand = playCommand(track);

	if (czechRules()) {
		_cdCurrentTrack = track;
		_cdLastTrack = track;
		_cdFadeStepSize = static_cast<uint16>(_cdVolume) / 27;
	}

	_cdQueued = true;
}

// cd_playTrack (4106C0, 408490)
void Runtime::cdPlayTrack(int track, bool play) {
	if (!_soundOn)
		return;

	_cdCommand = playCommand(track);

	if (czechRules()) {
		_cdLastTrack = track;

		if (!play)
			return;

		_cdCurrentTrack = track;
	}

	cdSend(_cdCommand);
}

// cd_queueRandomTrack (419EA0)
void Runtime::cdQueueRandomTrack() {
	int pick;

	do
		pick = _vm->_rnd.getRandomNumber(32767) % 4;
	while (!pick);

	switch (pick) {
	case 1:
		cdQueueTrack(5);
		break;

	case 2:
		cdQueueTrack(8);
		break;

	case 3:
		cdQueueTrack(10);
		break;

	default:
		break;
	}
}

// cd_applyVolume (401740)
void Runtime::cdApplyVolume() {
	_vm->_system->getAudioCDManager()->setVolume(_cdVolume * Audio::Mixer::kMaxChannelVolume / 0xFFFF);
}

// cd_fadeStep (4015F0, 439800): the queued track starts when the volume is down, or at once
void Runtime::cdFadeStep(int mode) {
	if (!_cdQueued)
		return;

	int volume = _cdVolume;

	if (_cdVolume) {
		if (_cdFadeFlag) {
			cdSend(_cdCommand);
			_cdFadeFlag = false;
			_cdQueued = false;
		} else {
			const int step = czechRules() ? _cdFadeStepSize : 0x400;

			if (static_cast<uint16>(_cdVolume) <= static_cast<uint16>(step))
				volume = 0;
			else
				volume = _cdVolume - step;
		}
	} else if (mode) {
		if (mode == 1) {
			cdSend(_cdCommand);
			_cdQueued = false;
			volume = _cdVolumeNominal;
		}
	} else {
		cdStop();
		volume = _cdVolumeNominal;
		_cdQueued = false;
	}

	_cdVolume = volume;
	cdApplyVolume();
}

// app_windowProc (42EB60, 439DE0), MM_MCINOTIFY: the next command goes
void Runtime::cdNotify() {
	if (_cdCommand.contains("16") && _cdCommand.contains("17")) {
		if (_cdAlternate) {
			const bool even = _vm->_rnd.getRandomNumber(32767) % 2 == 0;
			const int offset = even ? -3 : 0;

			_cdCommand = playCommand(offset + 7);

			if (czechRules())
				_cdCurrentTrack = offset + 7;

			_cdAlternate = false;
		} else {
			_cdAlternate = true;
		}
	}

	cdSend(_cdCommand);

	if (czechRules())
		_cdCurrentTrack = _cdLastTrack;
}

// MM_MCINOTIFY: the track that played is over (it ended, or it was stopped), seen once a frame
void Runtime::cdPoll() {
	AudioCDManager *cd = _vm->_system->getAudioCDManager();

	cd->update();

	// the build of 1999 asks for the mode of the device instead (cdStatusPoll)
	if (czechRules())
		return;

	if (_cdWasPlaying && !cd->isPlaying())
		cdNotify();

	_cdWasPlaying = cd->isPlaying();
}

// app_updateFrame (439B90): the mode of the device is asked every 12th call, a stop notifies
void Runtime::cdStatusPoll() {
	if (!(_cdPollCounter % 12) && !_vm->_system->getAudioCDManager()->isPlaying())
		cdNotify();

	_cdPollCounter++;
}

} // End of namespace Mdream

} // End of namespace NGI
