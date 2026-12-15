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
	if (id == kCigarHolder && (has(kChalk) || flag(kGaveChalk)))
		return "CHALK MOULD";
	if (id == kCigarHolder && flag(kChalkMould))
		return flag(kChalkMould) == 1 ? "CIGAR HOLDER WITH SAP" : "CIGAR HOLDER WITH TALCUM POWDER";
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
	if (item == kCigarHolder && flag(kChalkMould))
		variant = 2 + randomVariant(2);
	showItem(item);
	sayGlobal(150 + item, variant);
	hideItem(false);
}

void RunawayEngine::makeChalk() {
	sayGlobal(173, 2);
	sayGlobal(173, 3);
	changeFlag(kChalkMould, 0);
	showItem(kChalk);
	sayGlobal(173, 4);
	hideItem();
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
	else if (first == kCigarHolder && second == kTalc) {
		if (!flag(kKnowsChalk)) {
			sayGlobal(32, 1);
		} else if (has(kChalk) || flag(kGaveChalk) || flag(kChalkMould) == 2) {
			sayGlobal(173, 5);
			if (has(kChalk) || flag(kGaveChalk))
				sayGlobal(173, 6);
		} else {
			sayGlobal(173);
			sayGlobal(173, 1);
			if (flag(kChalkMould) == 1)
				makeChalk();
			else
				changeFlag(kChalkMould, 2);
		}
	} else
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
	case kBeachHummer: enterBeachHummer(); break;
	case kBronco: enterBronco(entry); break;
	case kPhotoStand: enterPhotoStand(entry); break;
	case kBasement: enterBasement(entry); break;
	case kMotorboat: enterMotorboat(); break;
	case kBasementDoors: enterBasementDoors(entry); break;
	case kBreakers: enterBreakers(); break;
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
	case kBeachHummer: drawBeachHummer(); break;
	case kBronco: drawBronco(); break;
	case kPhotoStand: drawPhotoStand(); break;
	case kBasement: drawBasement(); break;
	case kMotorboat: drawMotorboat(); break;
	case kBasementDoors: drawBasementDoors(); break;
	case kBreakers: drawBreakers(); break;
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
		if (id == 2 && flag(kJoshuaHelping))
			return 0;
		if ((id == 3 || id == 4) && flag(kTookCable))
			return 0;
		if (id == 4 && !flag(kTriedCable))
			return 3;
		if (id == 5)
			return 0;
		break;
	case kSurferCove:
		if (flag(kKnifeRiding) && id == 4)
			return 0;
		if (id == 9)
			return 5;
		if (id == 7 && flag(kTookTalc))
			return 1;
		if (id == 10 && flag(kTookRope))
			return 0;
		break;
	case kBeachHummer:
		if (id == 7)
			return flag(kSoldierInTree) ? 0 : 3;
		if ((id == 6 && !flag(kSoldierInTree)) || (id == 3 && flag(kSoldierInTree)))
			return 1;
		break;
	case kBronco:
		if (id == 5 || (id == 3 && flag(kKnifeRiding)))
			return flag(kKnifeRiding) ? 5 : 0;
		if (id == 6 && !flag(kDroppedButter))
			return 0;
		break;
	case kBreakers:
		if (id >= 1 && id <= 7 && !(breakers() & (1 << (id - 1))))
			return 0;
		if (id >= 10 && id <= 16)
			return breakers() & (1 << (id - 10)) ? 0 : id - 9;
		break;
	case kMotorboat:
		if (id == 5)
			return flag(kTookToolBox) ? 2 : 3;
		if (id == 3 && flag(kTookToolBox))
			return 0;
		break;
	case kBasementDoors: {
		static const byte closed[] = {0, 1, 2, 3, 4, 2, 6, 0, 1, 0, 1, 4, 1, 0, 0, 4, 4, 2, 0, 4};
		static const byte broken[] = {0, 1, 2, 3, 2, 2, 6, 0, 4, 0, 1, 4, 4, 4, 4, 2, 4, 2, 0, 2};
		static const byte open[] = {0, 1, 6, 3, 6, 6, 6, 0, 4, 2, 2, 2, 2, 2, 4, 2, 4, 2, 2, 6};
		if (id >= ARRAYSIZE(closed))
			return 0;
		if (flag(kCableOnBoard) && (id == 5 || id == 19))
			return 5;
		return flag(kBasementOpen) ? open[id] : flag(kBrokeBoard) ? broken[id] : closed[id];
	}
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
		enableQuestion(77, has(kPignonPhoto));
		// The name quiz uses some of the same question numbers on other pages.
		for (uint i = 0; i < _room->topicCount && _room->topics[i].page == 0; ++i) {
			switch (_room->topics[i].question) {
			case 14: _available[i] = !flag(kHeardMakeup) && !flag(kAskedCockatoo); break;
			case 15: _available[i] = flag(kSawPanel) && !has(kSouvenir) && !flag(kDemonOnStand); break;
			case 16: _available[i] = flag(kVisitedBronco) && !flag(kKnowsTrap); break;
			case 18: _available[i] = flag(kHeardMakeup) && !flag(kAskedCockatoo); break;
			case 19: _available[i] = flag(kSawBasement) && !flag(kBasementOpen); break;
			case 20: case 26:
				_available[i] = flag(kDemonOnStand) && !has(kBeerBottle) &&
					_room->topics[i].question == (flag(kTriedBeerQuiz) ? 26 : 20);
				break;
			case 28: _available[i] = flag(kAskedCockatoo); break;
			case 81: _available[i] = flag(kOutOfChalk) && !flag(kGaveChalk); break;
			default: break;
			}
		}
		enableQuestion(52, !flag(kAskedSurfers));
		break;
	case kMonkShack:
		if (page == 40) {
			enableQuestion(75, flag(kKnowsTrap) && !flag(kBroncoFixed));
			enableQuestion(89, flag(kKnowsTrap) && !flag(kBroncoFixed));
			enableQuestion(79, !flag(kProvedIdentity));
		}
		break;
	case kKnifeTalk:
		enableQuestion(19, flag(kAskedMotorboat) && !flag(kHeardBroncoTrick));
		enableQuestion(20, flag(kKnowsTrap));
		enableQuestion(32, flag(kVisitedBoat));
		break;
	case kBeachHummer:
		enableQuestion(10, !flag(kKnowsLumberjack) && !flag(kGaveRope));
		enableQuestion(11, flag(kKnowsLumberjack) && !flag(kGaveRope));
		enableQuestion(12, !flag(kAskedPignon));
		enableQuestion(13, flag(kAskedPignon));
		enableQuestion(14, flag(kGaveRope));
		if (flag(kOutOfChalk) && !has(kChalk) && !flag(kGaveChalk))
			enableQuestion(flag(kKnowsChalk) ? 19 : 15);
		if (has(kCoordinates) && !has(kGPS))
			enableQuestion(flag(kAskedGPS) ? 27 : 21);
		enableQuestion(60, !flag(kSawPignon));
		enableQuestion(65, flag(kSawPignon) == 1);
		enableQuestion(68, flag(kSawPignon) == 1);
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
	case kBeachHummer:
		talkToBeachSoldier(topic);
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
	case kBeachHummer:
		advanceBeachHummer();
		break;
	case kBronco:
		advanceBronco();
		break;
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
		if (!flag(kKnifeRiding) && ++_npcFrame == 412)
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
	if (_room->id == kColonel)
		return scene.colonelReply(number) || scene.skipped();
	const bool result = scene.chapterTwoMovie(number) || scene.skipped();
	if (number == 31)
		_audio.playMusic(13);
	return result;
#else
	return false;
#endif
}

#ifdef USE_BINK
bool RunawayEngine::Cutscene::chapterTwoMovie(uint number) {
	_scene = _vm.speechRoom();
	_musicBank = "RESOURCE.M02";
	_effectsBank = "RESOURCE.S02";
	switch (number) {
	case 28:
		return openMovie("C28.001") && play(1, 784);
	case 30:
		return openMovie("C30.001") && play(1, 335);
	case 31: {
		static const Face faces[] = {{Common::Rect(563, 80, 651, 154), Common::Rect(), 31}};
		_poses = faces;
		if (!openMovie("C31.001") || !openFaces("C31.000") || !closeUp(1, 11, 0))
			return false;
		say(12);
		if (!closeUp(1, 13, 0))
			return false;
		say(14);
		say(15, 24);
		return play(1, 166);
	}
	case 36:
		if (!openMovie("C36.001") || !play(1, 13))
			return false;
		if (_vm.flag(kSawPignon)) {
			say(9069, 18);
			say(8069);
		} else {
			say(8067);
			say(9067, 18);
		}
		return play(14, 16);
	case 320: {
		static const Cue cues[] = {{1, 2605, 12}, {45, 2606, 12}, {61, 2607, 12}, {184, 2608, 12},
			{218, 2609, 12}, {219, 2610, 12}, {326, 2611, 12}, {415, 2612, 12}};
		return openMovie("C32.001") && play(1, 434, cues, ARRAYSIZE(cues));
	}
	case 321: {
		static const Cue cues[] = {{437, 3001, 12}, {522, 3002, 12}, {597, 3003, 12}};
		return openMovie("C32.001") && play(437, 601, cues, ARRAYSIZE(cues));
	}
	case 290:
		return openMovie("C29.001") && play(1, 96);
	case 291:
		if (!openMovie("C29.001") || !play(97, 97))
			return false;
		say(3908);
		say(3909, 24);
		return play(98, 212);
	default:
		return false;
	}
}
#endif

void RunawayEngine::chapterTwoCues(uint first, uint last) {
	static const FootstepCue steps[] = {
		{kHighway, 4, 1, 1188, 432, {70, 76, 82, 83, 89, 95, 100, 106, 114, 121, 128, 134, 137, 157}},
		{kMilitaryCamp, 6, 11, 650, 542, {156, 166, 172, 177, 184, 191}},
		{kMonkShack, 5, 8, 895, 523, {7, 12}},
		{kMonkShack, 5, 4, 814, 443, {18, 26, 33, 42, 53, 57}},
		{kMonkShack, 7, 4, 795, 424, {6, 13, 20}},
		{kMonkShack, 7, 8, 848, 470, {26, 32, 38}},
		{kMonkShack, 18, 8, 929, 540, {14, 15}},
		{kPhotoStand, 4, 4, 1068, 403, {8, 17}},
		{kPhotoStand, 6, 4, 1068, 403, {6, 13}},
		{kPhotoStand, 6, 1, 1068, 403, {20, 26}},
		{kPhotoStand, 19, 4, 1068, 403, {2, 7, 11, 17, 23}},
		{kBasement, 10, 4, -1, 0, {7, 14, 18, 23, 27, 33, 38, 42, 47, 52, 59, 65, 72, 77, 81, 86, 91, 95}},
		{kBasement, 10, 4, -1, 0, {100, 106, 110, 115, 121}},
		{kBasement, 10, 9, 315, 332, {125}},
		{kBasement, 6, 9, 315, 332, {6}},
		{kBasement, 6, 4, -1, 0, {12, 18, 24, 30, 36, 42, 48, 54, 60, 66, 73, 79, 85, 92, 98, 104, 110, 117}},
		{kBasement, 6, 4, -1, 0, {122, 128}},
		{kMotorboat, 6, 1, 870, 530, {12, 17, 22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 73, 77, 82}},
		{kMotorboat, 8, 1, 870, 530, {14, 20, 27, 33, 37, 43, 48, 52, 57, 63, 67, 72, 77, 82, 87}},
		{kBasementDoors, 5, 1, 231, 435, {21, 63}},
		{kBasementDoors, 15, 4, 514, 506, {10}},
		{kBasementDoors, 15, 1, 514, 506, {20, 25, 29}},
		{kBasementDoors, 17, 1, 514, 506, {7}},
		{kBasementDoors, 17, 4, 514, 506, {16, 25}},
		{kBasementDoors, 24, 1, 514, 506, {64, 188, 194}}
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
		{kSurferCove, 24, 75, 166, 1}, {kSurferCove, 24, 128, 167, 1},
		{kBeachHummer, 7, 143, 240, 1}, {kBeachHummer, 7, 500, 67, 1},
		{kBeachHummer, 13, 25, 241, 1}, {kBeachHummer, 15, 22, 65, 1},
		{kBeachHummer, 17, 1, 66, 1}, {kBeachHummer, 19, 12, 76, 1},
		{kBeachHummer, 23, 12, 43, 4}, {kBeachHummer, 23, 29, 43, 4}, {kBeachHummer, 23, 54, 43, 4},
		{kBronco, 12, 8, 57, 1}, {kBronco, 12, 19, 58, 1}, {kBronco, 12, 25, 59, 1},
		{kBronco, 12, 30, 60, 1}, {kBronco, 12, 80, 57, 1}, {kBronco, 12, 88, 58, 1},
		{kBronco, 12, 96, 59, 1}, {kBronco, 12, 101, 60, 1}, {kBronco, 26, 32, 58, 1},
		{kBronco, 16, 22, 190, 1}, {kBronco, 22, 54, 191, 1},
		{kBronco, 26, 39, 57, 1}, {kBronco, 26, 51, 62, 1},
		{kPhotoStand, 23, 10, 200, 1}, {kPhotoStand, 23, 34, 202, 1},
		{kPhotoStand, 23, 74, 207, 1}, {kPhotoStand, 23, 142, 203, 1},
		{kPhotoStand, 25, 18, 82, 1}, {kPhotoStand, 25, 110, 83, 1},
		{kPhotoStand, 29, 38, 213, 1}, {kPhotoStand, 31, 11, 82, 1}, {kPhotoStand, 31, 68, 83, 1},
		{kBasement, 16, 14, 101, 1}, {kBasement, 18, 14, 101, 1},
		{kBasementDoors, 5, 9, 102, 1}, {kBasementDoors, 5, 49, 103, 1}, {kBasementDoors, 22, 30, 105, 1},
		{kBasementDoors, 24, 84, 106, 1}, {kBasementDoors, 24, 192, 105, 1}, {kBasementDoors, 26, 12, 107, 1}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
	if (_room->id == kMonkShack && _animation == 18 && first <= 8 && last >= 8)
		_audio.playEffect(flag(kSawCable) ? 155 : 157);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
