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

namespace {

bool scriptedScene(RunawayEngine &, uint) {
	return false;
}

} // End of anonymous namespace

const Room kScene4060 = {
	kFlashback, 1024, 600, 17, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

const Room kScene4150 = {
	kInterview, 1024, 600, 8, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

const Room kScene4160 = {
	kDive, 1024, 600, 22, {}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

const Room kScene4170 = {
	kLaunch, 1560, 600, 22, {0, 0, 536, 0}, nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0, scriptedScene
};

void RunawayEngine::enterChapterFive(uint entry) {
	switch (_room->id) {
	case kSeaLock: enterSeaLock(entry); break;
	case kWheelhouse: enterWheelhouse(entry); break;
	case kWorkshop: enterWorkshop(entry); break;
	case kDeck: enterDeck(entry); break;
	case kHallway: enterHallway(entry); break;
	case kStairwell: enterStairwell(entry); break;
	case kTank: enterTank(entry); break;
	case kFlashback:
		_position = Common::Point(512, 400);
		movie(56);
		animate(12, 0, 19, true);
		reply(70, 0, 29);
		animate(12, 20, 52, true);
		say(80);
		animate(6, 0, 36, true);
		reply(70, 1, 29);
		animate(4, 0, 25);
		say(80, 2);
		for (uint i = 3; i <= 7; ++i) {
			reply(90, i, 35);
			if (i == 6) {
				animate(6, 65, 85);
				reply(70, 6, 29);
			}
			say(80, i);
		}
		reply(90, 8, 35);
		reply(70, 8, 29);
		reply(90, 9, 35);
		say(80, 9);
		reply(90, 10, 35);
		goTo(flag(kMetRutger) ? 4114 : 4113);
		break;
	case kInterview:
		_position = Common::Point(512, 400);
		movie(33);
		goTo(4093);
		break;
	case kDive:
		_position = Common::Point(512, 400);
		movie(entry);
		switch (entry) {
		case 4161: goTo(4095); break;
		case 4162: case 4163: goTo(4096); break;
		case 4164: goTo(4097); break;
		case 4165: goTo(4098); break;
		case 4166: goTo(4099); break;
		case 4167: goTo(5000); break;
		}
		break;
	case kLaunch:
		_position = Common::Point(552, 400);
		background(15);
		reply(50, 0, 48);
		say(50, 1);
		animate(16, 10, 27);
		effect(92);
		animate(16, 28, 84, true);
		reply(50, 2, 48);
		reply(50, 3, 48);
		background(19);
		say(51);
		animate(18, 0, 9);
		animate(18, 10, 45, true);
		reply(51, 1, 48);
		animate(18, 46, 64, true);
		reply(51, 2, 48);
		effect(99);
		say(51, 3);
		setPosition(512, 400, 4);
		background(20);
		say(57);
		reply(57, 1, 48);
		animate(21, 11, 47);
		say(57, 2);
		background(0);
		setPosition(1002, 471, 5);
		reply(52, 0, 48);
		say(52, 1);
		animate(8, 0, 5);
		effect(88);
		animate(8, 6, 9);
		say(52, 2);
		animate(8, 35, 42);
		setPosition(1002, 471, 1);
		reply(52, 3, 30);
		reply(52, 4, 48);
		background(9);
		animate(14, 0, 100);
		movie(57);
		setFlag(kSawToolbox);
		goTo(4094);
		break;
	default: break;
	}
}

void RunawayEngine::chapterFiveCues(uint first, uint last) {
	static const AnimationCue cues[] = {
		{kSeaLock, 21, 178, 153, 1}, {kSeaLock, 21, 196, 154, 1}, {kSeaLock, 21, 201, 24, 4},
		{kSeaLock, 21, 207, 24, 4}, {kSeaLock, 21, 213, 24, 4}, {kSeaLock, 25, 57, 152, 1},
		{kSeaLock, 43, 40, 105, 1}, {kSeaLock, 43, 42, 105, 1}, {kSeaLock, 43, 89, 107, 1},
		{kSeaLock, 43, 90, 106, 1}, {kSeaLock, 43, 153, 109, 1}, {kSeaLock, 43, 165, 108, 1},
		{kSeaLock, 45, 8, 157, 2}, {kSeaLock, 45, 18, 157, 2}, {kSeaLock, 45, 25, 157, 2},
		{kSeaLock, 45, 33, 157, 2}, {kSeaLock, 45, 42, 157, 2}, {kSeaLock, 45, 52, 157, 2},
		{kSeaLock, 45, 70, 157, 2}, {kSeaLock, 45, 78, 157, 2}, {kSeaLock, 45, 86, 157, 2},
		{kWheelhouse, 12, 6, 36, 4}, {kWheelhouse, 12, 12, 36, 4}, {kWheelhouse, 12, 18, 36, 4},
		{kWheelhouse, 12, 24, 36, 4}, {kWheelhouse, 12, 29, 36, 4}, {kWheelhouse, 12, 33, 133, 1},
		{kWheelhouse, 12, 56, 134, 1}, {kWheelhouse, 12, 74, 132, 1},
		{kWheelhouse, 14, 2, 132, 1}, {kWheelhouse, 14, 6, 134, 1}, {kWheelhouse, 14, 10, 133, 1},
		{kWheelhouse, 14, 66, 36, 4}, {kWheelhouse, 14, 72, 36, 4}, {kWheelhouse, 14, 76, 36, 4},
		{kHallway, 24, 2, 36, 4}, {kHallway, 24, 15, 36, 4}, {kHallway, 24, 32, 36, 4},
		{kHallway, 24, 54, 140, 1}, {kHallway, 24, 68, 144, 1}, {kHallway, 24, 112, 141, 1},
		{kHallway, 24, 135, 142, 1}, {kHallway, 24, 142, 36, 4}, {kHallway, 24, 149, 36, 4},
		{kHallway, 24, 165, 143, 1}, {kHallway, 24, 186, 36, 4}, {kHallway, 24, 285, 36, 4},
		{kTank, 21, 8, 4, 4}, {kTank, 21, 14, 4, 4}, {kTank, 21, 21, 4, 4}, {kTank, 21, 27, 4, 4},
		{kTank, 21, 34, 4, 4}, {kTank, 21, 39, 4, 4}, {kTank, 21, 46, 4, 4}, {kTank, 21, 52, 4, 4},
		{kTank, 21, 57, 4, 4}, {kTank, 21, 61, 4, 4}, {kTank, 26, 5, 4, 4}, {kTank, 26, 15, 83, 1},
		{kTank, 26, 52, 87, 1}, {kTank, 28, 26, 4, 4}, {kTank, 28, 34, 83, 1}, {kTank, 28, 68, 4, 4},
		{kTank, 28, 73, 84, 1}, {kTank, 28, 83, 85, 1}, {kTank, 28, 89, 4, 4}, {kTank, 28, 93, 4, 4},
		{kTank, 29, 6, 88, 1}, {kTank, 29, 37, 89, 1},
		{kTank, 30, 7, 112, 1}, {kTank, 30, 17, 113, 1}, {kTank, 30, 26, 114, 1},
		{kTank, 31, 4, 4, 4}, {kTank, 31, 11, 4, 4}, {kTank, 31, 16, 4, 4}, {kTank, 31, 22, 4, 4},
		{kTank, 31, 28, 4, 4}, {kTank, 31, 34, 4, 4}, {kTank, 31, 43, 4, 4}, {kTank, 31, 48, 4, 4},
		{kTank, 31, 56, 4, 4}, {kTank, 31, 62, 4, 4}, {kTank, 31, 68, 4, 4}, {kTank, 31, 74, 4, 4},
		{kTank, 31, 79, 4, 4}, {kTank, 31, 85, 4, 4}, {kTank, 31, 92, 4, 4},
		{kTank, 32, 1, 4, 4}, {kTank, 32, 8, 4, 4}, {kTank, 32, 15, 4, 4}, {kTank, 32, 18, 4, 4},
		{kTank, 33, 7, 4, 4}, {kTank, 33, 14, 4, 4}, {kTank, 33, 20, 4, 4}, {kTank, 33, 27, 4, 4},
		{kTank, 33, 33, 4, 4}, {kTank, 33, 39, 4, 4}, {kTank, 33, 46, 4, 4},
		{kTank, 47, 13, 4, 4}, {kTank, 47, 19, 4, 4}, {kTank, 47, 25, 94, 1},
		{kTank, 48, 50, 82, 1}, {kTank, 48, 72, 80, 1}, {kTank, 48, 89, 81, 1},
		{kTank, 48, 126, 81, 1}, {kTank, 48, 142, 80, 1}, {kTank, 48, 156, 82, 1}, {kTank, 49, 6, 91, 1}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void RunawayEngine::drawChapterFive() {
	const uint tick = _roomTime / 100;
	const uint anim = _animation ? _animation : _heldAnimation;
	const uint frame = _animation ? _animationFrame : _heldFrame;
	const uint mouth = _speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0;
	switch (_room->id) {
	case kSeaLock: drawSeaLock(); break;
	case kWheelhouse: drawWheelhouse(); break;
	case kWorkshop: drawWorkshop(); break;
	case kDeck: drawDeck(); break;
	case kHallway: drawHallway(); break;
	case kStairwell: drawStairwell(); break;
	case kTank: drawTank(); break;
	case kFlashback:
		if (anim != 12) {
			drawGraphic(6, _animation == 6 ? frame : _npcSpeaking && _speechColor == 29 ? 85 + mouth : 64);
			drawGraphic(8, _npcSpeaking && _speechColor == 35 ? 50 + mouth : tick % 37);
			if (anim == 4 || (anim == 6 && frame >= 65))
				drawGraphic(4, _animation == 4 ? frame : 26 + (_npcSpeaking ? 0 : mouth));
		}
		drawGraphic(10, tick);
		drawGraphic(14);
		if (anim == 12)
			drawGraphic(12, frame);
		drawGraphic(15);
		drawGraphic(16);
		break;
	case kLaunch:
		drawGraphic(_backgroundChunk == 9 ? 12 : 6, tick);
		if (_backgroundChunk == 15) {
			drawGraphic(17, anim == 16 ? frame : _npcSpeaking ? mouth : 0);
			drawGraphic(16, anim == 16 ? frame : _npcSpeaking ? 0 : mouth);
		} else if (_backgroundChunk == 19) {
			drawGraphic(18, anim == 18 ? frame : 0);
		} else if (_backgroundChunk == 9) {
			drawGraphic(13);
			drawGraphic(14, frame);
		} else {
			drawGraphic(7, _npcSpeaking ? mouth : 0);
			drawActor();
		}
		drawGraphic(_backgroundChunk == 9 ? 10 : 4, 0, -_camera.x);
		drawGraphic(_backgroundChunk == 9 ? 11 : 5, 0, 536 - _camera.x);
		break;
	default: break;
	}
}

uint RunawayEngine::backgroundChunk() const {
	if (_room->id == kTreasure && flag(kLootedHold))
		return 12;
	if (_room->id != kTank)
		return 0;
	if (flag(kNeedMagnets))
		return flag(kHatchesOpen) ? 42 : 41;
	if (flag(kHatchesOpen))
		return 38;
	if (flag(kCleaning))
		return 40;
	return flag(kTankDrained) ? 39 : 0;
}

// The last prerequisite can come from any of four different rooms.
void RunawayEngine::checkDive(Item acquired) {
	if ((acquired == kHelmet || has(kHelmet)) && (acquired == kArticle || has(kArticle)) &&
			(acquired == kHose || has(kHose)) && (acquired == kNoItem || flag(kTankDrained))) {
		sayGlobal(302);
		goTo(4170);
	} else if (acquired == kArticle) {
		say(29, 16);
		goTo(4102);
	}
}

byte RunawayEngine::chapterFiveHotspot(byte id) const {
	switch (_room->id) {
	case kSeaLock:
		if (id == 15 && !flag(kCleaning)) return 5;
		if (id == 16) return flag(kGotArticle) ? 10 : 8;
		if (id == 17) return flag(kGotArticle) ? 3 : 9;
		if ((id == 8 || id == 9) && flag(kGotArticle)) return 0;
		break;
	case kWorkshop:
		if (!flag(kMetRutger) && id != 1 && id != 5) return 0;
		if (id == 8) return flag(kMagnetRequest) ? 2 : 7;
		if (id == 9 && !flag(kMagnetRequest)) return flag(kTookPad) ? 0 : 4;
		if (id == 4 && (flag(kTookPad) || flag(kMagnetRequest))) return 0;
		if (id == 10 && flag(kMagnetRequest) != 2) return 0;
		if (id == 6 || id == 9 || id == 10) return flag(kMagnetRequest) && !flag(kTookMagnets) ? 6 : 0;
		if (id == 7 && flag(kCleaning)) return 0;
		break;
	case kDeck:
		if (id == 3 && flag(kTookBroom)) return 0;
		if (id == 10) return flag(kTookBroom) ? 6 : 3;
		if (id == 9 && flag(kTookHelmet)) return 0;
		if (id == 11) return flag(kTookHelmet) ? 2 : 9;
		break;
	case kStairwell:
		if (id == 10 && flag(kCamilleAway)) return 0;
		if (id == 11) return flag(kCamilleAway) ? 5 : 10;
		break;
	case kTank:
		if (id == 13 && !flag(kBlockedDoor)) return 1;
		if (id == 15) return flag(kNeedMagnets) ? 0 : 11;
		if (id == 11 && flag(kNeedMagnets)) return 4;
		if (id == 5 && !flag(kSawToolbox)) return 0;
		break;
	default: break;
	}
	return hotspot(id) ? id : 0;
}

const char *RunawayEngine::chapterFiveCaption(byte id, bool use) const {
	if (!use)
		return nullptr;
	if (_room->id == kTank) {
		if (id == 10 && !flag(kUpperWalkway)) return "GO UP STAIRS";
		if (id == 5) return "SEARCH TOOL BOX";
	}
	if (_room->id == kWorkshop && id == 5 && flag(kSawStatue) && !flag(kTookTrident))
		return "TAKE TRIDENT";
	if (_room->id == kWorkshop && id == 3 && flag(kTookMarker))
		return "GET #";
	return nullptr;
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
	case kCaseKey: variant = flag(kSawHose); break;
	case kTies: variant = flag(kUsedTies); break;
	case kTubes: variant = flag(kJoinedTubes); break;
	case kSand: variant = flag(kJugContents) == 2 ? 2 : randomVariant(2); break;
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
	} else if (a == kSketchPad && b == kMarker) {
		sayGlobal(336);
	} else if (first == kTies) {
		sayGlobal(second == kHourglass || second == kWatchFork ? 333 : 334);
	} else if (first == kSand) {
		sayGlobal(4);
	} else {
		refuseItem();
	}
}

void RunawayEngine::beginYachtDialogue() {
	switch (_room->id) {
	case kWheelhouse:
		enableQuestion(16, !flag(kAskedDean));
		enableQuestion(17, flag(kAskedDean));
		enableQuestion(18, flag(kSawCase) && !has(kCaseKey));
		enableQuestion(21, flag(kTookHelmet) || !flag(kAskedRutger) || randomVariant(2));
		enableQuestion(22, flag(kTriedPassword) && !flag(kPassword));
		enableQuestion(24, has(kCaseKey));
		enableQuestion(30, has(kCaseKey) && flag(kSawCommandPost));
		enableQuestion(43, !flag(kMetDean));
		enableQuestion(46, flag(kMetDean));
		enableQuestion(47, !flag(kMetDean));
		enableQuestion(48, flag(kMetDean));
		enableQuestion(56, flag(kDivePlan) && !flag(kTookHelmet));
		enableQuestion(57, flag(kTookHelmet));
		enableQuestion(62, flag(kAskedCrewSize));
		enableQuestion(77, flag(kNeedMagnets));
		enableQuestion(94, flag(kAskedDivas));
		break;
	case kDeck:
		enableQuestion(randomVariant(2) ? 17 : 18);
		enableQuestion(19, !flag(kAskedHelmet) && !flag(kTookHelmet));
		enableQuestion(20, flag(kAskedHelmet) && !flag(kTookHelmet));
		enableQuestion(41, !flag(kAskedBet));
		enableQuestion(42, flag(kAskedBet));
		if (flag(kDivePlan) && !flag(kTookHelmet)) {
			enableQuestion(flag(kRequestedHelmet) ? 44 : 43);
			enableQuestion((flag(kFirstReply) && !flag(kFirstMessage)) ||
				(flag(kSecondReply) && !flag(kSecondMessage)) ? 22 : 21);
			enableQuestion(83, false);
			enableQuestion(84);
		}
		enableQuestion(81, !flag(kCalledNames));
		enableQuestion(82, flag(kCalledNames));
		break;
	case kWorkshop:
		enableQuestion(10, !flag(kTookHelmet));
		enableQuestion(12, !flag(kDivePlan));
		enableQuestion(16, flag(kDivePlan));
		enableQuestion(31, flag(kAskedHelmet));
		if (flag(kDivePlan) && !flag(kTookHelmet))
			enableQuestion((flag(kFirstReply) && !flag(kFirstMessage)) ||
				(flag(kSecondReply) && !flag(kSecondMessage)) ? 17 : 18);
		break;
	case kStairwell:
		enableQuestion(18, flag(kDivePlan) && !flag(kAskedPaper));
		enableQuestion(22, flag(kAskedPaper) && !flag(kAskedLunch));
		enableQuestion(23, flag(kJugContents));
		break;
	case kSeaLock:
		enableQuestion(flag(kAskedGrassick) ? 25 : 17);
		enableQuestion(flag(kDeanGreeting) ? 22 : 20);
		enableQuestion(flag(kAskedArticle) ? 24 : 23, flag(kAskedPaper));
		enableQuestion(flag(kAskedLunch) ? 52 : 51);
		enableQuestion(27, flag(kDeanGreeting) == 2);
		break;
	default: break;
	}
}

void RunawayEngine::chooseYachtTopic(const Topic &topic) {
	_page = topic.next;
	uint answer = topic.answer;
	// Each successful trip between the two friends changes the next set of replies.
	if (_room->id == kDeck && topic.question == 21)
		_page = flag(kSecondMessage) ? 40 : flag(kFirstMessage) ? 30 : 20;
	if (_room->id == kDeck && topic.question == 22 && flag(kSecondReply))
		answer = 23;
	if (_room->id == kWorkshop && topic.question == 17 && flag(kSecondReply))
		_page = 30;
	if (_room->id == kWorkshop && topic.question == 18)
		answer = flag(kSecondMessage) ? 20 : flag(kFirstMessage) ? 19 : 18;
	if (_room->id == kWheelhouse && topic.question == 40 && flag(kMetDean))
		answer = 255;
	say(80, topic.question);
	if (answer != 255)
		reply(90, answer);
	switch (_room->id) {
	case kDeck: talkToRutger(topic); break;
	case kWorkshop: talkToSaturn(topic); break;
	case kWheelhouse: talkToSushi(topic); break;
	case kStairwell: talkToCamille(topic); break;
	case kSeaLock: talkToDean(topic); break;
	default: break;
	}
	if (_page != 255)
		converse(255);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
