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

#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

uint RunawayEngine::openDoorFrame() const {
	if (_room->id == kHallway)
		return _overlay == 11 ? 20 : 129;
	return 90;
}

// The keypad, wheel and door keep moving while Brian walks or talks.
// The last part of each bank contains separate frames for locking the door.
void RunawayEngine::updateYachtDoor(uint elapsed) {
	const bool hall = _room->id == kHallway;
	const bool lift = hall && _overlay == 11;
	const bool toHall = _room->id == kStairwell && _overlay == 5;
	const uint interval = lift ? 80 : 40;
	const uint ticks = (_roomAnimTick % interval + elapsed) / interval;
	const uint open = openDoorFrame();
	const uint wheel = hall ? 74 : 35;
	const uint lock = hall ? 130 : 91;
	const uint last = hall ? 163 : 125;
	const auto playDoor = [&](uint sound, byte volume) {
		if (hall)
			_audio.playAt(sound, 1453, 100, 435, volume);
		else if (_room->id == kStairwell)
			_audio.playAt(sound, toHall ? 275 : 718, 100, toHall ? 440 : 332, volume);
		else
			_audio.playAt(sound, 159, 100, 255, volume);
	};
	for (uint i = 0; i < ticks && _doorDirection; ++i) {
		if (_overlayFrame == (_doorDirection > 0 ? open : 0)) {
			_doorDirection = 0;
		} else if (lift) {
			if (_overlayFrame == 19 && _doorDirection < 0)
				_audio.playEffect(33);
			_overlayFrame += _doorDirection;
		} else if (_doorDirection > 0) {
			if (hall && !_overlayFrame)
				_audio.playEffect(30);
			if (!hall && _overlayFrame == 2)
				playDoor(toHall ? 50 : 51, 255);
			if (_overlayFrame == wheel)
				playDoor(54 + randomVariant(2), 102);
			if (hall && _overlayFrame == 40)
				_overlayFrame = wheel;
			else
				++_overlayFrame;
		} else if (_overlayFrame >= lock) {
			if (hall && _overlayFrame == lock)
				playDoor(50, 153);
			if (!hall && _overlayFrame == lock + 1)
				playDoor(toHall ? 50 : 51, 255);
			if (_overlayFrame == last) {
				_overlayFrame = hall ? 40 : 0;
				if (!hall)
					_doorDirection = 0;
			} else {
				++_overlayFrame;
			}
		} else if (_overlayFrame == wheel) {
			_overlayFrame = lock;
		} else {
			if (hall && _overlayFrame == 40)
				_audio.playEffect(30);
			if (_overlayFrame == (hall ? 128 : open))
				playDoor(54 + randomVariant(2), _room->id == kTank ? 128 : 102);
			if (_overlayFrame == wheel + (toHall ? 2 : 1))
				playDoor(52, hall ? 102 : 255);
			--_overlayFrame;
		}
	}
}

// The last prerequisite can come from any of four different rooms.
void RunawayEngine::checkDive(Item acquired) {
	if ((acquired == kHelmet || has(kHelmet)) && (acquired == kArticle || has(kArticle)) &&
			(acquired == kHose || has(kHose)) && (acquired == kNoItem || flag(kTankDrained))) {
		sayGlobal(302);
		fadeRoom(500, false);
		goTo(4170);
	} else if (acquired == kArticle) {
		say(29, 16);
		fadeRoom(500, false);
		goTo(4102);
	}
}

void RunawayEngine::tryYachtDoor(uint chunk, uint last) {
	// All three doors share Brian's running commentary.
	const byte attempt = flag(kForcedDoors);
	if (attempt < 3) {
		sayGlobal(303, attempt);
		animate(chunk, 0, last);
		sayGlobal(303, attempt == 2 ? 4 : 3);
		setFlag(kForcedDoors, attempt + 1);
	}
}

uint RunawayEngine::chapterFiveFrame(byte id) const {
	switch (id) {
	case kTies: if (flag(kUsedTies)) return 18; break;
	case kTubes: if (flag(kJoinedTubes)) return 19; break;
	case kSand: if (flag(kJugContents) == 2 || has(kHourglass) || has(kWatchFork)) return 20; break;
	case kJugs: if (flag(kJugContents)) return 20 + flag(kJugContents); break;
	}
	return id - 1;
}

const char *RunawayEngine::chapterFiveItem(byte id) const {
	static const char *const names[] = {
		"TELEPATHIC HELMET", "GLASS CASE KEY", "BROOM", "PIECE OF BROOM", "BAG OF PLASTIC TIES",
		"DIVING TUBE", "DIVING TUBES", "MAKESHIFT HOSE", "BAG OF SAND", "WINE JUGS", "HOURGLASS",
		"TRIDENT", "WATCH-FORK", "SKETCH PAD", "SCIENTIFIC ARTICLE", "ELECTRO-MAGNETS", "SAW", "MARKER PEN",
		"OVER HALF-FULL BAG OF PLASTIC TIES", "TWO DIVING TUBES ATTACHED USING PLASTIC TIE",
		"HALF-FULL BAG OF SAND", "EMPTY WINE JUGS", "EMPTY JUG AND JUG WITH SAND"
	};
	return id && id <= kMarker ? names[chapterFiveFrame(id)] : "";
}

void RunawayEngine::inspectChapterFive(Item item) {
	static const uint16 rows[] = {0, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 322, 316, 317, 317, 319, 320, 321};
	uint variant = 0;
	switch (item) {
	case kCaseKey: variant = flag(kSawHose) && randomVariant(2); break;
	case kTies: variant = flag(kUsedTies) && randomVariant(2); break;
	case kTubes: variant = flag(kJoinedTubes); break;
	case kSand: variant = (flag(kJugContents) == 2 ? 1 : 0) + randomVariant(2); break;
	case kSketchPad: variant = flag(kGotArticle) && randomVariant(2); break;
	case kJugs: variant = flag(kJugContents) ? 1 + flag(kJugContents) : randomVariant(2); break;
	case kArticle: variant = 2; break;
	case kHose: case kMarker: case kTrident: case kSaw: variant = randomVariant(2); break;
	default: break;
	}
	showItem(item);
	sayGlobal(rows[item], variant);
	hideItem(false);
}

void RunawayEngine::combineChapterFive(Item first, Item second) {
	const Item a = MIN(first, second), b = MAX(first, second);
	if (a == kTies && b == kTubes) {
		if (flag(kJoinedTubes)) {
			sayGlobal(330, 2);
			return;
		}
		sayGlobal(330);
		changeFlag(kJoinedTubes);
		showItem(kTubes);
		sayGlobal(330, 1);
		hideItem(false);
	} else if (a == kSand && b == kJugs) {
		if (flag(kJugContents) != 1) {
			sayGlobal(flag(kJugContents) ? 331 : 301, flag(kJugContents) ? 2 : 0);
			return;
		}
		sayGlobal(331);
		changeFlag(kJugContents, 2);
		showItem(kJugs);
		sayGlobal(331, 1);
		hideItem(false);
	} else if (a == kTies && b == kJugs) {
		sayGlobal(332, flag(kJugContents));
		if (flag(kJugContents) == 2) {
			queueTake(kJugs);
			showItem(kHourglass);
			sayGlobal(332, 3);
			hideItem(false);
		}
	} else if (a == kHourglass && b == kTrident) {
		sayGlobal(335);
		queueTake(kHourglass);
		queueTake(kTrident);
		showItem(kWatchFork);
		sayGlobal(335, 1);
		hideItem(false);
	} else if (a == kTies && (b == kHourglass || b == kWatchFork)) {
		sayGlobal(333);
	} else if (first == kTies) {
		sayGlobal(334);
	} else if (first == kSand) {
		if (randomVariant(2))
			sayGlobal(4);
		else
			sayGlobal(32, randomVariant(2));
	} else if (first == kTrident) {
		if (second == kWatchFork)
			refuseItem();
		else
			sayGlobal(randomVariant(2) ? 2 : 25);
	} else if (first == kMarker && second == kSketchPad && !flag(kGotArticle)) {
		sayGlobal(336);
	} else if (first == kMarker || first == kSaw) {
		if (randomVariant(2))
			sayGlobal(first == kSaw ? 2 : 26);
		else
			sayGlobal(14, randomVariant(3));
	} else {
		refuseItem();
	}
}

void RunawayEngine::chooseYachtTopic(const Topic &topic, bool cancelled) {
	_page = topic.next;
	uint answer = topic.answer;
	// Each successful trip between the two friends changes the next set of replies.
	if (_room->id == kDeck && topic.question == 21)
		_page = flag(kSecondMessage) ? 40 : flag(kFirstMessage) ? 30 : 20;
	if (_room->id == kDeck && topic.question == 22 && flag(kSecondReply))
		answer = 23;
	if (_room->id == kDeck && topic.question == 24 && flag(kRutgerGoodbye))
		answer = 25;
	if (_room->id == kDeck && topic.question == 85 && flag(kRutgerFollowUp) && randomVariant(10) < 7)
		answer = 86;
	if (_room->id == kWorkshop && topic.question == 17 && flag(kSecondReply))
		_page = 30;
	if (_room->id == kWorkshop && topic.question == 18)
		answer = flag(kSecondMessage) ? 20 : flag(kFirstMessage) ? 19 : 18;
	if (_room->id == kWheelhouse && topic.question == 40 && flag(kMetDean))
		answer = 255;
	if (_room->id == kSeaLock && topic.question == 29 && !cancelled) {
		if (flag(kSaidByeToDean) && randomVariant(5))
			answer = 30 + randomVariant(2);
		setFlag(kSaidByeToDean);
	}
	say(80, topic.question);
	if (answer != 255)
		reply(90, answer);
	_room->scene.chooseTopic(*this, topic);
	if (_page != 255)
		converse(255);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
