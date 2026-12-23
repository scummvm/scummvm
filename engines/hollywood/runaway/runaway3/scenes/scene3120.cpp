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

const Room kScene3120 = {kSheriff, 1280, 720, 3, "RESOURCE.C12", 0, 0, 0};

void RunawayEngine::drawSheriff() {
	const uint mouth = _speaking ? mouthFrame() : 0;
	const uint bennett = _animation == 1 ? _frame : (_bennettLeaning ? 26 : 0) + (_npc ? 0 : mouth);
	const uint sheriff = _animation == 2 ? _frame + (_speaking ? mouth : 0) : (_npc && _speaking ? mouth : _npcFrame);
	drawAnimation(1, bennett);
	drawAnimation(2, sheriff);
}

void RunawayEngine::advanceSheriff() {
	if (_animation == 2 || (_speaking && _npc)) {
		_npcFrame = 0;
	} else if (_npcFrame) {
		if (++_npcFrame == 26)
			playEffect(45);
		if (_npcFrame > 32)
			_npcFrame = 0;
	} else if (!_random.getRandomNumber(24)) {
		_npcFrame = 19;
	}
}

void RunawayEngine::sheriffReply(uint row, uint variant) {
	// The sheriff leans across the desk for his more pointed replies.
	const bool lean = (row == 93 && (variant == 1 || variant == 31)) || (row == 95 && variant == 23);
	if (lean) {
		animate(2, 33, 38);
		_animation = 2;
		_frame = 39;
	}
	say(row, variant, true);
	if (lean)
		animate(2, 58, 72);
}

bool RunawayEngine::guessNickname() {
	const byte *flags = _state.flags;
	// Four guesses per attempt. The phone conversation replaces random
	// guesses with the names Gina has actually passed on to Bennett.
	byte guesses[] = {20, 21, 22, 23, 24, 25, 27, 28, 29};
	Common::Array<Choice> names;
	if (flags[kTriedHurricane])
		names.push_back(Choice(94, 0));
	if (flags[kTriedNickname])
		names.push_back(Choice(94, 1));
	if (flags[kReportedNickname])
		names.push_back(Choice(94, 10));
	uint remaining = ARRAYSIZE(guesses);
	while (names.size() < 4) {
		const uint pick = _random.getRandomNumber(remaining - 1);
		names.push_back(Choice(94, guesses[pick]));
		guesses[pick] = guesses[--remaining];
	}
	names.push_back(Choice(94, 40));
	while (running() && !names.empty()) {
		const int name = chooseTopic(names);
		if (name < 0 || name == 40)
			break;
		if (name == 10)
			return true;
		static const byte replies[] = {20, 22, 23, 24};
		sheriffReply(95, name < 2 ? name : replies[_random.getRandomNumber(ARRAYSIZE(replies) - 1)]);
	}
	return false;
}

void RunawayEngine::talkToSheriff() {
	const SceneId room = _state.room;
	const Common::Point position = _state.position;
	const Common::Point camera = _camera;
	const byte facing = _state.facing;
	enter(kSheriff, Common::Point(), 0);
	_bennettLeaning = false;
	byte *flags = _state.flags;
	if (flags[kSheriffVisits] < 3)
		++flags[kSheriffVisits];
	say(91, 20, true);
	if (flags[kSheriffVisits] < 3 || _random.getRandomBit())
		say(90, 20);
	if (flags[kSheriffVisits] == 1)
		say(91, 21, true);

	Common::Array<Choice> topics;
	topics.push_back(Choice(92, 0));
	topics.push_back(Choice(92, 10 + flags[kSheriffTopic]));
	topics.push_back(Choice(92, 20));
	topics.push_back(Choice(92, 30));
	topics.push_back(Choice(92, 40));
	bool retry = false;
	while (running() && !topics.empty()) {
		// Bennett changes pose before asking about Chapman's death.
		const int selected = topics.size() == 1 ? 0 : choose(topics, false, false);
		const int topic = selected < 0 ? -1 : topics[selected].variant;
		if (topic >= 10 && topic <= 13 && !_bennettLeaning) {
			animate(1, 19, 26);
			_bennettLeaning = true;
		}
		if (selected >= 0) {
			say(92, topic);
			topics.remove_at(selected);
		}
		if (topic < 0 || topic == 40) {
			if (flags[kSheriffFarewell] < 3) {
				++flags[kSheriffFarewell];
				animate(1, 59, 66);
				playMovie("DATAVC17.000");
			}
			break;
		}
		switch (topic) {
		case 0:
			sheriffReply(93, flags[kDeclinedCoffee] && _random.getRandomBit());
			flags[kDeclinedCoffee] = 1;
			break;
		case 10:
		case 11:
		case 12:
			say(93, topic, true);
			++flags[kSheriffTopic];
			topics.insert_at(0, Choice(92, topic + 1));
			break;
		case 13:
		case 14:
		case 15:
			if (topic == 13) {
				flags[kSheriffTopic] = 4;
				say(93, 13, true);
			} else if (topic == 14) {
				say(93, 14, true);
			} else {
				say(93, flags[kSheriffAttempts] && _random.getRandomBit() ? 16 : 15, true);
				flags[kSheriffAttempts] = 1;
			}
			if (guessNickname()) {
				flags[kGabboAtBridge] = 1;
				playMovie("DATAVC04.000");
				enterBathroom();
				return;
			}
			topics.insert_at(0, Choice(92, retry ? 15 : 14));
			retry = !retry;
			break;
		case 20: {
			byte &asked = flags[kAskedAboutEnvelope];
			say(93, 20 + (asked < 2 ? asked++ : _random.getRandomBit()), true);
			Common::Array<Choice> offers;
			for (uint i = 50; i <= 52; ++i)
				offers.push_back(Choice(94, i));
			while (running() && !offers.empty()) {
				const int offer = chooseTopic(offers);
				if (offer < 0 || offer == 52)
					break;
				say(95, offer, true);
			}
			break;
		}
		case 30: {
			byte &asked = flags[kAskedAboutFriend];
			sheriffReply(93, 30 + (asked < 2 ? asked++ : _random.getRandomBit()));
			break;
		}
		}
	}

	// Unlike a room entrance, switching back leaves Gina exactly where
	// she was, even if the player had scrolled away from her.
	enter(room, position, facing);
	_camera = camera;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
