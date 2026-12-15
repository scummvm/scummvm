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

#include "hollywood/runaway/runaway2/cutscene.h"

namespace Hollywood {
namespace Runaway2 {

const char *RunawayEngine::chapterTwoItem(byte id) const {
	static const char *const names[] = {
		"",
		"LITTLE DEMON",
		"METAL DETECTOR",
		"STEEL CABLE",
		"PHOTO STAND TOKEN",
		"CHALKBOARD",
		"PHOTOGRAPH OF PIGNON",
		"AOLANI",
		"BEER BOTTLE",
		"ROPE",
		"HAWAIIAN PHOTO SOUVENIR",
		"BOGUS LEG",
		"TOOL BOX",
		"BUTTER",
		"CIGAR HOLDER",
		"CHALK",
		"PAPER WITH COORDINATES",
		"GPS",
		"TALCUM POWDER",
		"BOOK OF SPELLS",
		"TURTLE SHELL",
		"DOCTORED PHOTO",
	};
	return id < ARRAYSIZE(names) ? names[id] : "";
}

void RunawayEngine::inspectChapterTwo(Item item) {
	uint variant = 0;
	switch (item) {
	case kLittleDemon: case kMetalDetector: case kBogusLeg: case kToolBox:
	case kButter: case kCigarHolder: case kTalc:
		variant = randomVariant(2);
		break;
	default:
		break;
	}
	showItem(item);
	sayGlobal(150 + item, variant);
	hideItem(false);
}

void RunawayEngine::combineChapterTwo(Item first, Item second) {
	if (first > second)
		SWAP(first, second);
	if (first == kMetalDetector || second == kMetalDetector)
		sayGlobal(174);
	else if (first == kLittleDemon && (second == kRope || second == kSteelCable))
		sayGlobal(176);
	else if ((first == kLittleDemon || first == kAolani) &&
			(second == kChalkboard || second == kChalk || second == kCoordinates || second == kSpellBook))
		sayGlobal(175);
	else if (first == kCigarHolder && second == kTalc)
		sayGlobal(32, 1);
	else
		refuseItem();
}

void RunawayEngine::enterChapterTwo(uint entry) {
	_roomTimer = 0;
	switch (_room->id) {
	case kColonel: enterColonel(); break;
	case kHighway: enterHighway(entry); break;
	case kMilitaryCamp: enterMilitaryCamp(entry); break;
	case kBeach: enterBeach(entry); break;
	case kIslandMap:
		_position = Common::Point(512, 300);
		if (flag(kAskedSurfers) && !flag(kVisitedSurfers)) {
			say(0);
			goTo(3051);
		}
		break;
	case kBeachBar: enterBeachBar(entry); break;
	case kMonkShack: enterMonkShack(); break;
	case kSurferCove: case kKnifeTalk: case kKaiTalk:
		enterSurferCove(entry);
		break;
	default:
		break;
	}
}

void RunawayEngine::drawChapterTwo() {
	switch (_room->id) {
	case kColonel: drawColonel(); break;
	case kHighway: drawHighway(); break;
	case kMilitaryCamp: drawMilitaryCamp(); break;
	case kBeach: drawBeach(); break;
	case kIslandMap: drawIslandMap(); break;
	case kBeachBar: drawBeachBar(); break;
	case kMonkShack: drawMonkShack(); break;
	case kSurferCove: case kKnifeTalk: case kKaiTalk:
		drawSurferCove();
		break;
	default:
		break;
	}
}

byte RunawayEngine::chapterTwoHotspot(byte id) const {
	switch (_room->id) {
	case kHighway:
		if (id == 19)
			return 11;
		break;
	case kMilitaryCamp:
		if (id == 11)
			return 0;
		break;
	case kBeachBar:
		if (id == 3 && flag(kMetLokelani))
			return 0;
		if (id == 9 && !flag(kBorrowedAolani))
			return 4;
		if (id == 4 && flag(kBorrowedAolani))
			return 0;
		if (id == 10 && !flag(kTookChalkboard))
			return 8;
		if (id == 8 && flag(kTookChalkboard))
			return 0;
		if (id == 11)
			return flag(kMetLokelani) ? 3 : 5;
		break;
	case kMonkShack:
		if ((id == 3 || id == 4) && flag(kTookCable))
			return 0;
		if (id == 4 && !flag(kTriedCable))
			return 3;
		if (id == 5)
			return 0;
		break;
	case kSurferCove:
		if (id == 9)
			return 5;
		if (id == 7 && flag(kTookTalc))
			return 1;
		if (id == 10 && flag(kTookRope))
			return 0;
		break;
	case kIslandMap:
		if (id == 4 || (id == 3 && !flag(kAskedSurfers) && !flag(kVisitedSurfers)))
			return 0;
		break;
	default:
		break;
	}
	return hotspot(id) ? id : 0;
}

void RunawayEngine::beginChapterTwoDialogue(uint page) {
	switch (_room->id) {
	case kColonel:
		enableQuestion(15, flag(kAskedGina) < 2);
		enableQuestion(17, flag(kAskedGina) == 2);
		enableQuestion(19, flag(kMetLokelani));
		enableQuestion(21, has(kPignonPhoto));
		enableQuestion(23, !flag(kMetColonel));
		enableQuestion(27, flag(kMetColonel));
		break;
	case kHighway:
		enableQuestion(2 + randomVariant(3));
		if (!randomVariant(10))
			enableQuestion(5 + randomVariant(2));
		break;
	case kMilitaryCamp:
		enableQuestion(0, !flag(kWroteOrders));
		enableQuestion(2, flag(kAskedHut));
		enableQuestion(4, flag(kMetColonel));
		enableQuestion(7, flag(kMetLokelani));
		break;
	case kBeachBar:
		enableQuestion(81, flag(kOutOfChalk) && !flag(kGaveChalk));
		enableQuestion(19, flag(kSawBasement));
		enableQuestion(28, flag(kAskedCockatoo));
		enableQuestion(77, has(kPignonPhoto));
		// The name quiz uses some of the same question numbers on other pages.
		for (uint i = 0; i < _room->topicCount && _room->topics[i].page == 0; ++i) {
			if (_room->topics[i].question == 14)
				_available[i] = !flag(kHeardMakeup) && !flag(kAskedCockatoo);
			if (_room->topics[i].question == 18)
				_available[i] = flag(kHeardMakeup) && !flag(kAskedCockatoo);
		}
		enableQuestion(52, !flag(kAskedSurfers));
		break;
	case kMonkShack:
		if (page == 40)
			enableQuestion(75, !flag(kIdentifiedMonk));
		break;
	case kKnifeTalk:
		enableQuestion(19, flag(kAskedMotorboat));
		enableQuestion(32, flag(kSawMotorboat));
		break;
	case kKaiTalk:
		enableQuestion(16, !flag(kAskedKai));
		enableQuestion(17, flag(kAskedKai));
		enableQuestion(18, flag(kAskedAboutKai));
		enableQuestion(21, flag(kAskedHut));
		break;
	default:
		break;
	}
}

void RunawayEngine::chooseChapterTwoTopic(const Topic &topic) {
	_page = topic.next;
	switch (_room->id) {
	case kColonel:
		talkToColonel(topic);
		break;
	case kMilitaryCamp:
		say(80, topic.answer);
		if (topic.question == 0 || topic.question == 2) {
			approach(831, 535, 1);
			animate(10, 0, 27);
			say(80, topic.answer + 1);
			animate(10, 28, 77);
			setPosition(831, 535, 1);
			changeFlag(kWroteOrders);
		}
		break;
	case kHighway:
		if (topic.question == 5 || topic.question == 6) {
			// Brian thinks better of insulting the soldier.
			say(80, 7);
			reply(90, 7, 25);
			_page = 255;
			break;
		}
		say(80, topic.question);
		reply(90, topic.answer, 25);
		if (topic.answer == 2)
			setFlag(kQuestionedSoldier);
		if (!topic.question)
			escortToCamp(false);
		break;
	case kBeachBar:
		talkToLokelani(topic);
		break;
	case kMonkShack:
		talkToMonk(topic);
		break;
	case kKnifeTalk: case kKaiTalk:
		talkToSurfers(topic);
		break;
	default:
		break;
	}
	if (_page != 255)
		converse(255);
}

void RunawayEngine::advanceChapterTwo() {
	switch (_room->id) {
	case kColonel:
		if (_animation == 5)
			_npcFrame = _animationLast;
		break;
	case kMilitaryCamp:
		if (!_inventory && canSaveGameStateCurrently()) {
			_roomTimer -= MIN<uint32>(60, _roomTimer);
			if (!_roomTimer)
				leaveMilitaryCamp();
		}
		break;
	case kHighway:
		if (_animation == 4 && _animationLast == 64)
			_npcFrame = 64;
		else if (_entry != 3020 && !_dialogue && _commands.empty() && _speechIndex < 0)
			_npcFrame = (_npcFrame + 1) % 53;
		break;
	case kBeachBar:
		if (_animation == 18)
			_npcFrame = 190;
		else if (_npcFrame < 83)
			_npcFrame = (_npcFrame + 1) % 83;
		break;
	case kMonkShack:
		if (_npcFrame >= 44)
			_npcFrame = 9;
		else
			++_npcFrame;
		break;
	case kSurferCove:
		if (++_npcFrame == 412)
			_npcFrame = 1;
		break;
	default:
		break;
	}
}

bool RunawayEngine::playChapterTwoMovie(uint number) {
#ifdef USE_BINK
	Cutscene scene(*this);
	if (_room->id == kHighway) {
		if (!playTitle(_graphics[number], false)) {
			_commands.clear();
			return shouldQuit() || loadRoom(3191);
		}
		_audio.roomSound();
		return true;
	}
	return scene.colonelReply(number) || scene.skipped();
#else
	return false;
#endif
}

void RunawayEngine::chapterTwoCues(uint first, uint last) {
	static const FootstepCue steps[] = {
		{kHighway, 4, 1, 1188, 432, {70, 76, 82, 83, 89, 95, 100, 106, 114, 121, 128, 134, 137, 157}},
		{kMilitaryCamp, 6, 11, 650, 542, {156, 166, 172, 177, 184, 191}},
		{kMonkShack, 5, 8, 895, 523, {7, 12}},
		{kMonkShack, 5, 4, 814, 443, {18, 26, 33, 42, 53, 57}},
		{kMonkShack, 7, 4, 795, 424, {6, 13, 20}},
		{kMonkShack, 7, 8, 848, 470, {26, 32, 38}},
		{kMonkShack, 18, 8, 929, 540, {14, 15}}
	};
	playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{kMilitaryCamp, 6, 42, 171, 2}, {kMilitaryCamp, 6, 60, 171, 2},
		{kMilitaryCamp, 6, 81, 170, 1}, {kMilitaryCamp, 6, 149, 173, 1},
		{kMonkShack, 9, 288, 139, 1},
		{kMonkShack, 13, 28, 129, 1}, {kMonkShack, 13, 43, 130, 1}, {kMonkShack, 13, 52, 131, 1},
		{kMonkShack, 13, 66, 132, 1}, {kMonkShack, 13, 73, 133, 1}, {kMonkShack, 13, 85, 134, 1},
		{kMonkShack, 18, 33, 150, 3}, {kMonkShack, 18, 38, 150, 3},
		{kMonkShack, 18, 44, 150, 3}, {kMonkShack, 18, 49, 150, 3},
		{kMonkShack, 20, 6, 150, 3}, {kMonkShack, 20, 10, 150, 3}, {kMonkShack, 20, 16, 150, 3},
		{kMonkShack, 20, 24, 150, 3}, {kMonkShack, 20, 32, 150, 3}, {kMonkShack, 20, 40, 150, 3},
		{kSurferCove, 24, 75, 166, 1}, {kSurferCove, 24, 128, 167, 1}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
	if (_room->id == kMonkShack && _animation == 18 && first <= 8 && last >= 8)
		_audio.playEffect(flag(kSawCable) ? 155 : 157);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
