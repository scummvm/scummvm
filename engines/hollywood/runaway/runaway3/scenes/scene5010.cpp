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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene5010 = {kSession, 1280, 720, 7, "RESOURCE.F01", 0, 1, 3};

void RunawayEngine::advanceSession() {
	if (_animation == 6)
		return;

	// Bennett can change posture while listening or waiting for a question.
	if (_npcFrame == 0) {
		if (_speaking && !_npc && _random.getRandomBit()) {
			const uint roll = _random.getRandomNumber(99);
			_npcFrame = roll < 50 ? 1 : (roll < 80 ? 106 : 122);
		} else if (!_choices.empty() && _random.getRandomNumber(4) == 0) {
			_npcFrame = _random.getRandomNumber(9) < 7 ? 122 : 69;
			_npcReverse = false;
		}
	} else if (_npcFrame == 75) {
		const bool listening = _speaking && !_npc;
		if ((listening || !_choices.empty()) && _random.getRandomNumber(99) < (listening ? 40U : 10U)) {
			_npcReverse = _random.getRandomNumber(9) >= (listening ? 4U : 5U);
			_npcFrame = _npcReverse ? 74 : 94;
		}
	} else if (_npcFrame == 49 || _npcFrame == 121 || _npcFrame == 138) {
		_npcFrame = 0;
	} else if (_npcFrame == 102) {
		_npcFrame = 75;
	} else if (_npcReverse && _npcFrame >= 69 && _npcFrame <= 74) {
		_npcFrame = _npcFrame == 69 ? 0 : _npcFrame - 1;
	} else {
		++_npcFrame;
	}
}

void RunawayEngine::setSessionPosture(bool leaning) {
	// Finish the listening gesture before switching to a speaking pose.
	while (running() && _npcFrame != 0 && _npcFrame != 75 && !poll(false))
		tick();
	if (leaning && _npcFrame != 75)
		animate(6, 69, 74);
	else if (!leaning && _npcFrame == 75)
		animate(6, 74, 69);
	_npcFrame = leaning ? 75 : 0;
}

void RunawayEngine::drawSession() {
	// Brian's first idle pose has synchronized body and head tracks.
	const uint body = (_time / kFrameTime) % 50;
	uint head = _playerFrame ? _playerFrame : body;
	if (_speaking && !_npc)
		head = (_playerFrame ? _playerFrame : 50) + mouthFrame();
	drawAnimation(4, body);
	drawAnimation(5, _animation == 5 ? _frame : head);
	const bool leaning = _npcFrame >= 75 && _npcFrame <= 102;
	const uint bennett = _speaking && _npc ? (leaning ? 75 : 50) + mouthFrame() : _npcFrame;
	drawAnimation(6, _animation == 6 ? _frame : bennett);
}

int RunawayEngine::sessionChoice(const Common::Array<Choice> &options, bool &interrupted) {
	const int answer = choose(options, true, false);
	if (!running())
		return -1;

	// Cancelling a question prompts Bennett to insist on continuing.
	if (answer < 0) {
		setSessionPosture(true);
		say(9, 10, true);
		if (!interrupted || _random.getRandomNumber(3) == 0)
			say(9, 11, true);
		interrupted = true;
	} else {
		const Choice &question = options[answer];
		const bool leaning = _npcFrame >= 69 && _npcFrame <= 102 && (_npcFrame >= 75 || !_npcReverse);
		setSessionPosture(leaning && question.row != 7 && question.row != 8);
		say(question.row, question.variant, true);
	}
	return answer;
}

void RunawayEngine::startSession() {
	_state.items.clear();
	enter(kSession, Common::Point(), 0);
	playMovie("DATAVD03.000");
	say(0, 0, true);
	say(0, 1, true);
	say(0, 2);
	setSessionPosture(false);
	say(0, 3, true);
	bool interrupted = false;
	recallEvents(interrupted);
	_playerFrame = 92;
	_npcFrame = 0;
	say(10, 0);
	setSessionPosture(false);
	say(10, 1, true);
	say(10, 2, true);

	// The second interview converges once Brian has explained both
	// what happened to the Trantorians and what became of the stone.
	bool asked[17] = {};
	while (running() && !(asked[15] && asked[16])) {
		Common::Array<Choice> options;
		for (uint row = 11; row <= 16; ++row) {
			if ((row <= 12 && asked[13]) || ((row == 13 || row == 14) && !asked[12]) ||
					(row >= 15 && !(asked[13] && asked[14])))
				continue;
			options.push_back({row, (uint)asked[row]});
		}
		const int answer = sessionChoice(options, interrupted);
		if (answer < 0)
			continue;
		const uint row = options[answer].row;
		asked[row] = true;
		say(row, 10);
		if (row == 11) {
			say(row, 11);
		} else {
			// The movie starts with Alpha's warning, skipping how Brian got the stone back.
			if (_restoredContent && row == 16)
				say(16, 11);
			const Common::String movie = Common::String::format("DATAVD%u.000", row + 48);
			playMovie(movie.c_str());
			if (row == 13 && _playerFrame == 92) {
				animate(5, 91, 90);
				_playerFrame = 71;
			}
			if (row == 13 || row == 14)
				say(row, row == 13 ? 14 : 12);
		}
	}
	setSessionPosture(false);
	say(17, 0, true);
	say(17, 1, true);
	animate(5, 90, 91);
	_playerFrame = 92;
	say(17, 2);
	say(17, 3);
	animate(5, 111, 112);
	_playerFrame = 0;
	for (uint i = 4; i <= 6; ++i)
		say(17, i);
	animate(5, 69, 70);
	_playerFrame = 71;
	say(17, 7);
	say(17, 8);
	_playerFrame = 0;

	enter(kTent, Common::Point(530, 606), 4);
	for (byte item : {kArmyMachete, kGrenade, kKnife, kBeltGun, kBootGun})
		_state.items.push_back(item);
	say(0, 0);
	say(0, 1);
}

void RunawayEngine::recallEvents(bool &interrupted) {
	bool asked[7] = {};
	uint song = 0;
	while (running()) {
		Common::Array<Choice> options;
		for (uint row = 1; row <= 6; ++row) {
			if ((row <= 2 && asked[row] && asked[3]) || (row == 3 && (asked[4] || asked[5])) ||
					((row == 4 || row == 5) && !asked[3]) || (row == 6 && !(asked[4] && asked[5])))
				continue;
			options.push_back({row, (uint)asked[row]});
		}
		if ((asked[1] || asked[2]) && (asked[4] || asked[5]))
			options.push_back({7, song});
		options.push_back({8, 0});
		const int answer = sessionChoice(options, interrupted);
		if (answer < 0)
			continue;
		const uint row = options[answer].row;
		if (row == 8) {
			say(8, 1);
			break;
		}
		if (row == 7) {
			say(7, song == 8 ? 3 + _random.getRandomBit() * 2 : song + 1);
			if (song < 8)
				song += 2;
			continue;
		}
		asked[row] = true;
		say(row, 10);
		const Common::String movie = Common::String::format("DATAVD%u.000", row + 49);
		playMovie(movie.c_str());
		if (asked[1] && asked[2] && asked[3] && asked[4] && asked[5] && asked[6]) {
			setSessionPosture(false);
			say(9, 0, true);
			say(9, 1, true);
			break;
		}
	}
	setSessionPosture(false);
	say(9, 2, true);
	say(9, 3, true);
	animate(5, 69, 70);
	_playerFrame = 71;
	say(9, 4);
	setSessionPosture(false);
	say(9, 5, true);
	say(9, 6);
	// The next movie opens with Brian following one of the turtles into the lake.
	if (_restoredContent)
		say(0, 6);
	playMovie("DATAVD13.000");
}

void RunawayEngine::finishSession() {
	_state.items.clear();
	enter(kSession, Common::Point(), 0);
	// Two loops under Bennett's narration, with the accents timed to his gestures.
	_audio.play(soundBank(), 5, Audio::Mixer::kMusicSoundType, _music, 153, true);
	_audio.play(soundBank(), 6, Audio::Mixer::kMusicSoundType, _musicCue, 179, true);
	_playerFrame = 92;
	_npcFrame = 75;
	say(20, 0, true);
	for (uint i = 1; i <= 6; ++i) {
		if (i == 3)
			_audio.play(soundBank(), 7, Audio::Mixer::kMusicSoundType, _ambience[0], 204);
		else if (i == 5)
			_audio.play(soundBank(), 8, Audio::Mixer::kMusicSoundType, _ambience[1], 204);
		else if (i == 6)
			_audio.play(soundBank(), 9, Audio::Mixer::kMusicSoundType, _ambience[0], 204);
		if (i == 1 || i == 2 || i == 5)
			animate(6, 94, 102);
		else
			animate(6, 139, 187);
		say(20, i, true);
	}
	_playerFrame = 0;
	playMovie("DATAVD32.000");
	stopRoomAudio();
	enterIroningRoom();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
