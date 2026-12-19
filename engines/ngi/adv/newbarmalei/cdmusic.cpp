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

#include "common/debug.h"
#include "common/textconsole.h"

#include "ngi/mcicd.h"
#include "ngi/adv/newbarmalei/cdmusic.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	// the disc starts with a data track: the audio tracks are the MCI tracks 2 and up
	kFirstAudioTrack = 2,
	kStepOfFade = 0x400
};

// "from N" and "to N" of a play command, -1 when the word is not there
int numberAfter(const Common::String &command, const char *word) {
	const uint at = command.find(word);

	if (at == Common::String::npos)
		return -1;

	return atoi(command.c_str() + at + strlen(word));
}

} // End of anonymous namespace

void CdMusic::init(bool enabled) {
	_enabled = enabled;
	_command.clear();
	_active = false;
	_firstAtOnce = true;
	_volume = _defaultVolume;
	_playing = false;
}

// mciSendString: the commands of the game are "play cddream [from N [to M]] notify", "stop cddream"
// and "close cddream"; a track plays from its file, the disc goes on with the next track
void CdMusic::send(const Common::String &command) {
	debug(1, "CdMusic::send: %s", command.c_str());

	if (command.hasPrefix("stop") || command.hasPrefix("close")) {
		mciCdStop();
		_playing = false;

		return;
	}

	if (!command.hasPrefix("play"))
		return;

	const int from = numberAfter(command, " from ");
	const int to = numberAfter(command, " to ");

	// the start of the disc is the first audio track
	startTrack(from <= 0 ? kFirstAudioTrack : from, to < 0 ? 0x7FFF : to - 1);
}

void CdMusic::startTrack(int track, int endTrack) {
	_mciTrack = track;
	_endTrack = endTrack;
	_playing = mciCdPlayTrack(track);
}

// mciSendString "stop cddream", "close cddream"
void CdMusic::shutdown() {
	if (!_enabled)
		return;

	send("stop cddream");
	send("close cddream");
}

// App_createWindowAndInit (462E70)
void CdMusic::start() {
	if (!_enabled)
		return;

	_command = "play cddream notify";
	send(_command);
}

// WndProc (461B20), MM_MCINOTIFY: the disc is played again from its start
void CdMusic::notify(int result) {
	if (result != 1 && result != 4)
		return;

	_command = "play cddream from 0 notify";
	send(_command);
}

void CdMusic::poll() {
	mciCdUpdate();

	if (!_playing || mciCdIsPlaying())
		return;

	// the track is over: the next one, or the end of the disc (MCI says "successful")
	if (_mciTrack < _endTrack && mciCdPlayTrack(_mciTrack + 1)) {
		_mciTrack++;

		return;
	}

	_playing = false;
	notify(1);
}

// cd_playTrack (477680)
void CdMusic::queueTrack(int track) {
	if (!_enabled)
		return;

	warning("STUB/untested: CdMusic::queueTrack, the original has no caller");

	if (track < 18)
		_command = Common::String::format("play cddream from %d to %d notify", track, track + 1);
	else
		_command = Common::String::format("play cddream from %d notify", track);

	_currentTrack = track;
	_lastTrack = track;
	_active = true;
}

// cd_playTrackNow (477710)
void CdMusic::playTrackNow(int track, bool now) {
	if (!_enabled)
		return;

	warning("STUB/untested: CdMusic::playTrackNow, the original has no caller");

	if (track < 18)
		_command = Common::String::format("play cddream from %d to %d notify", track, track + 1);
	else
		_command = Common::String::format("play cddream from %d notify", track);

	_lastTrack = track;

	if (now) {
		_currentTrack = track;
		send(_command);
	}
}

// audio_volumeTick (47C0B0)
void CdMusic::volumeTick(int mode) {
	if (!_active)
		return;

	if (_volume) {
		if (_firstAtOnce) {
			send(_command);
			_firstAtOnce = false;
			_active = false;
		} else if (_volume <= kStepOfFade) {
			_volume = 0;
		} else {
			_volume -= kStepOfFade;
		}
	} else if (mode != -1) {
		if (mode == 0) {
			send("stop cddream");
			_active = false;
			_volume = _defaultVolume;
		} else if (mode == 1) {
			send(_command);
			_active = false;
			_volume = _defaultVolume;
		}
	}

	applyVolume();
}

// audio_setVolumeFromDefault (47B7F0)
void CdMusic::resetVolume() {
	_volume = _defaultVolume;
}

// audio_applyVolume (47C260): the volume of the audio CD manager
void CdMusic::applyVolume() {
	mciCdSetVolume(_volume * 255 / 0xFFFF);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
