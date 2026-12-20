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

uint RunawayEngine::itemFrame(byte item) const {
	switch (item) {
	case kFlower: return 0;
	case kBox: return 6;
	case kMachete: return 18;
	case kElastics: return _state.flags[kMadeBraces] ? 66 : 60;
	case kClips: return 72;
	case kFunnel: return 204;
	case kKey: return 210;
	default: return 0;
	}
}

bool RunawayEngine::hasItem(byte item) const {
	for (byte id : _state.items)
		if (id == item)
			return true;
	return false;
}

void RunawayEngine::take(byte item, uint32 speech) {
	if (!hasItem(item))
		_state.items.push_back(item);
	_inventory = true;
	_spot = item;
	_audio.play("RESOURCE.S00", 1, Audio::Mixer::kSFXSoundType, _effect, 190);
	speak(speech);
	_inventory = false;
	_spot = 0;
}

void RunawayEngine::refuse() {
	const uint roll = _random.getRandomNumber(31);
	if (roll < 10)
		speak(1010000 + _random.getRandomBit() * 10);
	else if (roll < 20)
		speak(1013000 + _random.getRandomNumber(2) * 10);
	else if (roll < 25)
		speak(1012000 + _random.getRandomNumber(3) * 10);
	else if (roll < 28)
		speak(1015000 + _random.getRandomBit() * 10);
	else
		speak(1011000 + _random.getRandomNumber(3) * 10);
}

void RunawayEngine::radiatorAction(bool look) {
	const Flag flag = look ? kSeenRadiator : kTriedRadiator;
	if (!_state.flags[flag]) {
		speak(look ? 270000 : 271000);
		_state.flags[flag] = 1;
	} else if (look) {
		static const uint32 lines[] = {270000, 270020, 270030, 270040, 270050, 270060, 1004000};
		speak(lines[_random.getRandomNumber(ARRAYSIZE(lines) - 1)]);
	} else {
		const uint variant = _random.getRandomNumber(10);
		speak(271000 + 10 * (variant ? variant + 1 : 0));
	}
}

void RunawayEngine::combine(byte item) {
	if ((_held == kElastics && item == kClips) || (_held == kClips && item == kElastics)) {
		if (_state.flags[kMadeBraces]) {
			speak(226000);
		} else {
			_state.flags[kMadeBraces] = 1;
			_held = 0;
			showItem(kElastics, 1006000 + _random.getRandomNumber(1) * 10);
		}
	} else if (_held == kFunnel || item == kFunnel) {
		speak(244000);
	} else {
		refuse();
	}
}

void RunawayEngine::showItem(byte item, uint32 speech) {
	// DATAVB00 contains two consecutive 49-frame shots of each object.
	// The clips and elastics have separate shots after making the braces.
	uint first;
	switch (item) {
	case kFlower: first = 1; break;
	case kBox: first = 99; break;
	case kMachete: first = 197; break;
	case kElastics: first = _state.flags[kMadeBraces] ? 981 : 883; break;
	case kClips: first = _state.flags[kMadeBraces] ? 1177 : 1079; break;
	case kFunnel: first = 3167; break;
	case kKey: first = 3265; break;
	default: return;
	}
	playMovie("DATAVB00.000", first, speech);
}

void RunawayEngine::examine(byte item) {
	switch (item) {
	case kFlower: showItem(item, 200000 + 10 * _random.getRandomNumber(2)); break;
	case kBox: showItem(item, _state.flags[kOfferedBox] ? 201010 : 201000); break;
	case kMachete: showItem(item, 203100); break;
	case kClips: showItem(item, _state.flags[kMadeBraces] ? 208010 : 208000); break;
	case kElastics: showItem(item, _state.flags[kMadeBraces] ? 207020 : 207000 + 10 * _random.getRandomNumber(1)); break;
	case kFunnel: showItem(item, 229000 + 10 * _random.getRandomNumber(2)); break;
	default: break;
	}
}

void RunawayEngine::doAction(byte spot, Verb verb, byte item) {
	switch (_state.room) {
	case kCorridor: corridorAction(spot, verb, item); break;
	case kBedroom: bedroomAction(spot, verb, item); break;
	case kPhotos: photoAction(spot, verb, item); break;
	default: break;
	}
}

void RunawayEngine::finishDemo(uint row) {
	performAct(row);
	for (uint i = _state.items.size(); i > 0; --i) {
		if (_state.items[i - 1] == kBox || _state.items[i - 1] == kElastics)
			_state.items.remove_at(i - 1);
	}
	enter(kCorridor, Common::Point(798, 496), 5);
	take(kKey, lineId(0, 90));
	animate(8, 0, 47, 9);
	playCasinoSequence();
	playMovie("DATAVZ04.000");
	enter(kEnd, Common::Point(), 0);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
