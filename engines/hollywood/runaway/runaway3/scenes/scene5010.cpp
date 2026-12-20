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

void RunawayEngine::drawSession() {
	// Brian's body and head have separate tracks. Bennett's talking
	// frames are part of his seated animation.
	drawAnimation(4, (_time / kFrameTime) % 50);
	drawAnimation(5, 50 + (_speaking && !_npc ? mouthFrame() : 0));
	drawAnimation(6, _speaking && _npc ? 50 + mouthFrame() : 0);
}

void RunawayEngine::startSession() {
	_state.items.clear();
	enter(kSession, Common::Point(), 0);
	playMovie("DATAVD03.000");
	say(0, 0, true);
	say(0, 1, true);
	say(0, 2);
	say(0, 3, true);
	recallEvents();
	say(10, 0);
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
		const int answer = choose(options, true);
		if (answer < 0)
			continue;
		const uint row = options[answer].row;
		asked[row] = true;
		say(row, 10);
		if (row == 11) {
			say(row, 11);
		} else {
			const Common::String movie = Common::String::format("DATAVD%u.000", row + 48);
			playMovie(movie.c_str());
			if (row == 13 || row == 14)
				say(row, row == 13 ? 14 : 12);
		}
	}
	for (uint i = 0; i <= 8; ++i)
		say(17, i, i < 2);

	enter(kTent, Common::Point(530, 606), 4);
	for (byte item : {kArmyMachete, kGrenade, kKnife, kBeltGun, kBootGun})
		_state.items.push_back(item);
	say(0, 0);
	say(0, 1);
}

void RunawayEngine::recallEvents() {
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
		const int answer = choose(options, true);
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
			say(9, 0, true);
			say(9, 1, true);
			break;
		}
	}
	for (uint i = 2; i <= 6; ++i)
		say(9, i, i != 4 && i != 6);
	playMovie("DATAVD13.000");
}

void RunawayEngine::finishSession() {
	_state.items.clear();
	enter(kSession, Common::Point(), 0);
	playMusicCue(5);
	for (uint i = 0; i <= 6; ++i)
		say(20, i, true);
	playMovie("DATAVD32.000");
	enterIroningRoom();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
