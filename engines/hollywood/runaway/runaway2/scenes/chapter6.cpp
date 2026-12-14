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

void RunawayEngine::enterChapterSix(uint entry) {
	switch (_room->id) {
	case kCabin: enterCabin(entry); break;
	case kBalcony: enterBalcony(entry); break;
	case kPassage: enterPassage(entry); break;
	case kOffice: enterOffice(); break;
	case kTreasure: enterTreasure(); break;
	case kGlobe:
		_position = Common::Point(512, 400);
		setFlag(kGlobeStep, 0);
		break;
	default: break;
	}
}

void RunawayEngine::drawChapterSix() {
	switch (_room->id) {
	case kCabin: drawCabin(); break;
	case kBalcony: drawBalcony(); break;
	case kPassage: drawPassage(); break;
	case kOffice: drawOffice(); break;
	case kTreasure: drawTreasure(); break;
	case kGlobe: drawGlobe(); break;
	default: break;
	}
}

byte RunawayEngine::chapterSixHotspot(byte id) const {
	switch (_room->id) {
	case kCabin:
		if (!flag(kFree) && (id == 7 || id == 16 || id == 22))
			return 0;
		if (id == 19 || id == 23)
			return (flag(kFree) ? id == 23 : id == 19) ? 19 : 0;
		if ((id == 4 && flag(kTookGrog)) || (id == 5 && flag(kTookWeight)) ||
				(id == 6 && flag(kTookOpener)) || (id == 18 && flag(kRemovedNail)))
			return 0;
		if (id == 20 && !flag(kLoadedDragon))
			return 11;
		break;
	case kBalcony:
		if (id == 5 && flag(kPiratesGone)) return 4;
		if (id == 11) return flag(kSill) == 2 ? 8 : 2;
		if (id == 12) return !flag(kSill) && flag(kSawWindow) ? 8 : 0;
		break;
	case kPassage:
		if (id == 5 || id == 12)
			return flag(kTrap) == 1 && _npcFrame ? 5 : id == 5 ? 4 : 0;
		if (id == 11 && !flag(kWeightInPassage)) return 0;
		break;
	case kTreasure:
		if (!flag(kGallery) && (id == 1 || (id >= 6 && id <= 11))) return 0;
		if (id == 12 || id == 13) return flag(kLootedHold) ? id - 8 : 2;
		if (id == 2 && flag(kLootedHold)) return 0;
		if (id == 3 && !flag(kLootedHold)) return 2;
		if (id == 3 && flag(kGallery)) return 0;
		if (id == 3 && has(kFunnel)) return 0;
		break;
	default: break;
	}
	return hotspot(id) ? id : 0;
}

const char *RunawayEngine::chapterSixCaption(byte id, bool use) const {
	switch (_room->id) {
	case kCabin:
		if (id == 7 && use && flag(kDrawersOpen)) return "CLOSE #";
		if (id == 11 && !use && flag(kDoorOpen)) return "CLOSE THE DOOR";
		break;
	case kPassage:
		if (id == 4 && use && !flag(kVisitedHold)) return "OPEN THE DOOR";
		break;
	case kTreasure:
		if ((id == 4 || id == 5) && use && !flag(kGallery)) return "GO UP THE STAIRS";
		break;
	case kGlobe:
		if (flag(kFedParrot) == 5)
			return id == 1 ? "SPIN GLOBE TO THE EAST" : id == 2 ? "SPIN GLOBE TO THE WEST" : "GIVE UP";
		return "#";
	default: break;
	}
	return nullptr;
}

const char *RunawayEngine::chapterSixItem(byte id) const {
	static const char *const names[] = {
		"", "BOTTLE O' GROG", "SUNFLOWER SEEDS", "NAIL", "PAPERWEIGHT", "LETTER-OPENER",
		"CERTIFICATE FOR PIRATES OF LOW MORAL STANDING", "BOARD FROM WINDOW SILL", "GOLDEN IDOL",
		"DEMON DOG", "SEVEN-TAILED DRAGON'S TONGUE", "VOUCHER FOR HUGE TREASURE", "FUNNEL", "BAR OF SOAP"
	};
	if (id == kNail && flag(kTwoNails))
		return "PAIR OF NAILS";
	return id < ARRAYSIZE(names) ? names[id] : "";
}

uint RunawayEngine::chapterSixFrame(byte id) const {
	if (id == kGrog && !flag(kFullGrog)) return 13;
	if (id == kSeeds && flag(kFiveSeeds)) return 14;
	if (id == kNail && flag(kTwoNails)) return 15;
	if (id == kCertificate && flag(kSignedCertificate)) return 16;
	if (id == kDemonDog && flag(kCleanDog)) return 17;
	return id - 1;
}

void RunawayEngine::receive(Item item, uint row, uint variant, uint pose) {
	showItem(item, pose);
	say(row, variant);
	hideItem();
}

void RunawayEngine::inspectChapterSix(Item item) {
	uint variant = randomVariant(2);
	switch (item) {
	case kGrog:
		if (flag(kFullGrog)) variant = 2;
		break;
	case kSeeds:
		if (flag(kFiveSeeds)) variant = 2;
		break;
	case kNail:
		if (flag(kTwoNails)) variant += 2;
		break;
	case kPaperweight:
		if (!flag(kFree)) variant = 2;
		else if (!flag(kGuardGone)) variant = 0;
		break;
	case kLetterOpener: variant = flag(kFree) ? randomVariant(3) : 0; break;
	case kCertificate:
		if (flag(kSignedCertificate)) variant = 2;
		break;
	case kBoard: variant = randomVariant(3); break;
	case kDemonDog:
		if (flag(kCleanDog)) variant += 2;
		break;
	case kDragonTongue:
		if (!flag(kGuardGone)) variant = 0;
		break;
	default: break;
	}
	showItem(item);
	sayGlobal(349 + item, variant);
	hideItem(false);
}

void RunawayEngine::combineChapterSix(Item first, Item second) {
	const Item a = MIN(first, second), b = MAX(first, second);
	if (a == kDemonDog && b == kSoap)
		sayGlobal(370, flag(kCleanDog));
	else if (b == kDemonDog && (a == kPaperweight || a == kNail || a == kLetterOpener || a == kBoard))
		sayGlobal(368, randomVariant(2));
	else if (a == kPaperweight || b == kPaperweight || a == kBoard || b == kBoard)
		sayGlobal(363, randomVariant(3));
	else if (a == kGrog && (b == kCertificate || b == kVoucher))
		sayGlobal(365, randomVariant(2));
	else if (a == kLetterOpener || b == kLetterOpener)
		sayGlobal(randomVariant(2) ? 2 : 25);
	else if (a == kDragonTongue || b == kDragonTongue)
		sayGlobal(20, randomVariant(4));
	else if (a == kDemonDog || b == kDemonDog)
		sayGlobal(10);
	else
		sayGlobal(1, randomVariant(3));
}

void RunawayEngine::enableQuestion(uint question, bool enabled) {
	for (uint i = 0; i < _room->topicCount; ++i) {
		if (_room->topics[i].question == question)
			_available[i] = enabled;
	}
}

void RunawayEngine::beginPirateDialogue(uint variant) {
	if (variant == 255)
		return;
	_page = variant;
	_available.resize(_room->topicCount);
	for (uint i = 0; i < _room->topicCount; ++i)
		_available[i] = _room->topics[i].available;
	switch (_room->id) {
	case kCabin:
		enableQuestion(10, !flag(kFree));
		enableQuestion(flag(kAskedCamille) ? 12 : 11);
		enableQuestion(15, flag(kAskedParrot));
		enableQuestion(16, flag(kCamilleStory));
		if (flag(kSawBalcony)) {
			enableQuestion(flag(kAskedShip) && !randomVariant(4) ? 21 : 18);
			enableQuestion(!flag(kAskedParrot) || !randomVariant(4) ? 72 : 73);
		} else {
			enableQuestion(73);
		}
		if (flag(kAskedParrot) && randomVariant(4))
			enableQuestion(74);
		if (flag(kFree) || flag(kAskedParrot)) {
			const byte prompts = flag(kParrotPrompts);
			enableQuestion(!prompts ? 2 : prompts == 2 && randomVariant(2) ? 3 : 4);
		}
		break;
	case kPassage:
		for (int n = 0; n < 5; ) {
			const uint i = randomVariant(8);
			if (!_available[i]) {
				_available[i] = true;
				++n;
			}
		}
		break;
	case kOffice:
		_crossedPirates = _crossingTime = 0;
		enableQuestion(20, !flag(kAskedDuties));
		enableQuestion(21, flag(kAskedDuties));
		enableQuestion(22, flag(kAskedDuties) && !flag(kSignedCertificate));
		enableQuestion(26, flag(kHeardRules) && !flag(kPassedQuiz));
		enableQuestion(28, flag(kHeardRules) && !flag(kPassedQuiz));
		enableQuestion(35, !flag(kHeardRules));
		enableQuestion(36, flag(kPassedThirdQuestion) && !flag(kPassedQuiz));
		enableQuestion(49, !flag(kSignedCertificate));
		enableQuestion(50, flag(kAskedTests) && !flag(kSignedCertificate));
		break;
	default: break;
	}
}

void RunawayEngine::choosePirateTopic(const Topic &topic) {
	if (_room->id == kCabin)
		talkInCabin(topic);
	else if (_room->id == kPassage) {
		say(80, topic.question);
		if (topic.slot != 9) {
			const uint response = randomVariant(3);
			if (response < 2)
				reply(90, response);
			else
				reply(0, 7);
		}
		setFlag(kGuardReply, topic.slot != 9);
		animate(9, 40, 55);
		goTo(5012);
	} else {
		talkToHound(topic);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
