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

#include "hollywood/runaway/runaway1/presentation.h"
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

void RunawayEngine::chapterSixCues(uint first, uint last) {
	// Hound keeps signing as each shot fades to black. Brian's interjections
	// play in the dark until the next shot starts.
	if (_room->id == kOffice && _animation == 4) {
		if (!_roomFadeIn && (first == 255 || first == 291))
			startRoomFade(500, true);
		if (first <= 271 && last >= 271)
			startRoomFade(1500, false);
	}

	static const FootstepCue steps[] = {
		{kBalcony, 40, 5, 512, 0, {20, 44, 290, 291}},
		{kPassage, 27, 5, 600, 150, {75}},
		{kPassage, 15, 5, 100, 150, {6, 12, 18, 24, 27}},
		{kPassage, 15, 5, 400, 150, {42, 50, 57, 63, 67}},
		{kTreasure, 5, 14, -1, 0, {5, 10, 15}},
		{kTreasure, 6, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68}},
		{kTreasure, 8, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68, 72}},
		{kTreasure, 9, 14, -1, 0, {5, 10, 15}},
		{kTreasure, 11, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68}},
		{kTreasure, 14, 14, -1, 0, {5, 9, 13, 17, 21, 25, 29, 32, 36, 41, 45, 49, 53, 57, 61, 65, 68}},
		{kTreasure, 15, 14, -1, 0, {5, 9, 13}}
	};
	playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{kCabin, 18, 13, 37, 1}, {kCabin, 18, 45, 38, 1},
		{kCabin, 22, 49, 128, 1}, {kCabin, 23, 38, 34, 3},
		{kCabin, 24, 2, 31, 1}, {kCabin, 24, 11, 32, 1}, {kCabin, 24, 18, 33, 1},
		{kCabin, 28, 280, 60, 1}, {kCabin, 30, 161, 61, 1},
		{kCabin, 33, 10, 132, 1}, {kCabin, 33, 36, 133, 1},
		{kCabin, 34, 15, 130, 1}, {kCabin, 34, 98, 131, 1},
		{kBalcony, 30, 41, 141, 3}, {kBalcony, 30, 50, 141, 3},
		{kBalcony, 30, 69, 141, 3}, {kBalcony, 30, 79, 141, 3},
		{kBalcony, 32, 28, 144, 3}, {kBalcony, 32, 40, 144, 3}, {kBalcony, 32, 71, 147, 1},
		{kBalcony, 34, 20, 140, 1}, {kBalcony, 34, 47, 141, 3},
		{kBalcony, 34, 61, 141, 3}, {kBalcony, 34, 76, 141, 3},
		{kBalcony, 36, 24, 144, 3}, {kBalcony, 36, 35, 147, 1},
		{kBalcony, 40, 90, 93, 1}, {kBalcony, 40, 143, 93, 1}, {kBalcony, 40, 163, 95, 1},
		{kPassage, 12, 0, 70, 1}, {kPassage, 39, 20, 70, 1},
		{kPassage, 25, 16, 129, 1}, {kPassage, 25, 36, 121, 1}, {kPassage, 25, 38, 123, 1},
		{kPassage, 25, 41, 121, 1}, {kPassage, 25, 46, 121, 1}, {kPassage, 25, 49, 127, 1},
		{kOffice, 4, 100, 93, 1}, {kOffice, 4, 122, 94, 1}, {kOffice, 4, 125, 95, 1},
		{kOffice, 4, 142, 94, 1}, {kOffice, 4, 321, 91, 1}, {kOffice, 4, 342, 90, 1},
		{kOffice, 4, 363, 92, 1}, {kOffice, 8, 5, 161, 1}, {kOffice, 8, 61, 162, 1},
		{kOffice, 8, 69, 92, 1}, {kOffice, 11, 14, 96, 1}, {kOffice, 11, 95, 92, 1}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void RunawayEngine::drawChapterSix() {
	if (!_roomFadeIn && !_roomFadeDuration) {
		_screen.fillRect(Common::Rect(0, kRunawayViewportTop, _screen.w, kRunawayViewportTop + kRunawayViewportHeight), 0);
		return;
	}
	switch (_room->id) {
	case kCabin: drawCabin(); break;
	case kBalcony: drawBalcony(); break;
	case kPassage:
		drawPassage();
		if (!_smallPassageMask.empty())
			expandPassage();
		break;
	case kOffice: drawOffice(); break;
	case kTreasure: drawTreasure(); break;
	case kGlobe: drawGlobe(); break;
	default: break;
	}
	if (_roomFadeDuration)
		dimRunawayViewport(_screen, _roomFadeIn ? _roomFadeDuration - _commandDelay : _commandDelay, _roomFadeDuration);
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
			return flag(kTrap) == 1 && _npcHold ? 5 : id == 5 ? 4 : 0;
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

// The original rotates the captions on a timer. The dress, bottle and
// notice board use the displayed choice to select Brian's reply.
void RunawayEngine::updatePirateVerbs(uint elapsed) {
	const uint interval = _room->id == kBalcony || _room->id == kPassage ? 3000 : 1000;
	if (_roomTime % interval >= elapsed)
		return;

	switch (_room->id) {
	case kCabin:
		if (!flag(kFree))
			break;
		if (!randomVariant(5))
			_pirateActions.chess = (_pirateActions.chess + 1) % 4;
		if (flag(kMetCamille) && !randomVariant(5))
			_pirateActions.camille = (_pirateActions.camille + 1) % 3;
		if (!randomVariant(5))
			_pirateActions.shackles = randomVariant(2);
		break;
	case kBalcony:
		if (flag(kTriedJump))
			_pirateActions.jump = randomVariant(3);
		_pirateActions.bottle = randomVariant(4);
		break;
	case kPassage:
		_pirateActions.dress = randomVariant(3);
		_pirateActions.cask = flag(kSawCask) ? randomVariant(flag(kSoapyWater) ? 4 : 3) : 0;
		break;
	case kOffice:
		if (!randomVariant(5))
			_pirateActions.notice = randomVariant(4);
		break;
	case kTreasure:
		if (!randomVariant(5))
			_treasureName = randomVariant(8);
		break;
	default: break;
	}
}

const char *RunawayEngine::chapterSixItemCaption(byte id) const {
	switch (_room->id) {
	case kCabin:
		if (_selected == kLetterOpener) {
			if (id == 15 && flag(kFree)) return "STAB LADY CAMILLE IN THE NECK";
			if (id == 18 && flag(kFoundNail)) return "REMOVE NAIL USING THE MULTI-PURPOSE LETTER-OPENER";
			if (id == 19 && flag(kFree)) return "STAB THE SHACKLES";
		}
		break;
	case kBalcony:
		if (id == 5 && _selected == kGrog && !flag(kFullGrog)) {
			static const char *const verbs[] = {
				"MAKE A TOAST", "FILL HANGING BOTTLE USING THE EMPTY BOTTLE",
				"THROW ONE BOTTLE AT THE OTHER, TO SEE WHAT HAPPENS", "SWITCH BOTTLES"
			};
			return verbs[_pirateActions.bottle];
		}
		break;
	case kPassage:
		if (id == 7 && _selected == kDemonDog && flag(kSawCask))
			return flag(kSoapyWater) ? "PLACE DEMON DOG INTO SOAPY WATER" : "LEAVE DEMON DOG TO SOAK";
		break;
	case kOffice:
		if (_selected == kGrog && id == 9 && flag(kFullGrog))
			return _offerGrog ? "INVITE @ TO SOME GROG" : "GIVE # TO @";
		break;
	default: break;
	}
	return nullptr;
}

const char *RunawayEngine::chapterSixCaption(byte id, bool use) const {
	switch (_room->id) {
	case kCabin:
		if (id == 1 && !use) return flag(kSawBalcony) ? "LOOK AT THE BALCONY" : "LOOK AT THE DOOR";
		if (id == 1 && use && flag(kSawBalcony)) return "GO OUT ONTO THE BALCONY";
		if (id == 7 && flag(kDrawersOpen)) return use ? "CLOSE THE CABINET" : "RUMMAGE THROUGH THE DRAWERS";
		if (id == 7 && !use) return "LOOK AT THE CABINET";
		if (id == 8 && use && flag(kFree)) {
			static const char *const verbs[] = {
				"TAKE THE CHESS BOARD TABLE", "STEAL A CHESS PIECE",
				"PLAY CHESS", "MOVE WHITE PIECES AND CHECKMATE IN THREE MOVES"
			};
			return verbs[_pirateActions.chess];
		}
		if (id == 11 && !use && flag(kDoorOpen)) return "CLOSE THE DOOR";
		if (id == 15 && !use && flag(kMetCamille) && _pirateActions.camille == 2)
			return "ADMIRE MADEMOISELLE CAMILLE'S SKILL WITH THE QUILL AND INKWELL";
		if (id == 19 && use && flag(kFree))
			return _pirateActions.shackles ? "GET SHACKLES" : "SHACKLE UP AGAIN";
		if (id == 22 && use && flag(kSawVase)) return "SPIT COURTEOUSLY INTO THE MING\xc2\xa9 SPITTOON";
		break;
	case kBalcony:
		if (!use) {
			switch (id) {
			case 1: return "LOOK AT THE CABIN";
			case 2: case 3: return "LOOK AT THE WINDOW";
			case 4: return "LOOK AT THE PIRATES";
			case 5: return "LOOK AT THE HANGING BOTTLE";
			case 6: return "LOOK AT THE DINGHY";
			case 8: return "LOOK AT WINDOW SILL";
			default: break;
			}
		}
		if (id == 9 || id == 10) {
			if (!use) return id == 9 ? "LOOK PORT" : "LOOK STARBOARD";
			if (_pirateActions.jump == 1) return "PERFORM MORTAL DOUBLE PIKE WITH INVERTED TRIPLE CORKSCREW";
			if (_pirateActions.jump == 2) return "FEED 160 POUNDS OF PRIME ENGLISH MEAT TO THE SHARKS";
		}
		break;
	case kPassage:
		if (id == 4 && use && !flag(kVisitedHold)) return "OPEN THE DOOR";
		if (id == 7 && use) {
			static const char *const verbs[] = {
				"SEARCH THROUGH CASK", "TAKE A FEARLESS SWIM WITH SHARKS",
				"CLEAN UP LIKE A GOOD LITTLE BOY", "GET THE BAR OF SOAP BACK"
			};
			return verbs[_pirateActions.cask];
		}
		if (id == 9 && use && _pirateActions.dress)
			return _pirateActions.dress == 1 ? "UNDRESS THE MANNEQUIN" : "DRESS UP AS A DAMSEL";
		break;
	case kOffice:
		if (id == 3 && use && _pirateActions.notice)
			return _pirateActions.notice == 1 ? "CORRECT SPELLING AND GRAMMAR MISTAKES ON ADVERTISEMENTS" : "WRITE AN ADVERTISEMENT";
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
	uint row = 349 + item;
	uint variant = randomVariant(2);
	switch (item) {
	case kGrog:
		if (flag(kFullGrog))
			variant = 2;
		else if (flag(kPiratesGone))
			variant = 1;
		else if (variant)
			row = 19;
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
	case kBoard: variant = variant ? 1 : 2 * randomVariant(2); break;
	case kDemonDog:
		if (flag(kCleanDog)) variant += 2;
		break;
	case kDragonTongue:
		if (!flag(kGuardGone)) variant = 0;
		break;
	default: break;
	}
	showItem(item);
	sayGlobal(row, variant);
	hideItem(false);
}

RunawayEngine::Combination RunawayEngine::chapterSixCombination(Item first, Item second) const {
	// Keep the original action numbers together with the cursor text for each pair.
	const Item a = MIN(first, second), b = MAX(first, second);
	if (a == kDemonDog && b == kSoap)
		return {70, first == kDemonDog && _strings.language() == Common::EN_ANY ? "UNLEASH RAGE ON DEMON DOG" : "LATHER UP DEMON DOG"};
	if (b == kDemonDog && (a == kPaperweight || a == kNail || a == kLetterOpener || a == kBoard))
		return {68, "UNLEASH RAGE ON DEMON DOG"};
	if (a == kDemonDog || b == kDemonDog)
		return {second == kDragonTongue ? 67u : 69u, first == kDemonDog ? "GIVE @ TO #" : "GIVE # TO @"};
	if (a == kPaperweight && b == kBoard)
		return {71, "USE # WITH @"};
	if (a == kGrog && (b == kSeeds || b == kNail || b == kCertificate || b == kVoucher))
		return {b == kSeeds || b == kNail ? 64u : 65u, first == kGrog ? "PUT @ IN #" : "PUT # IN @"};

	// The soap has replies for these tools, but uses the default verb.
	if (a == kPaperweight || b == kPaperweight || a == kBoard || b == kBoard) {
		const bool toolFirst = first == kPaperweight || first == kBoard;
		return {63, b == kSoap ? "USE # WITH @" : toolFirst ? "SMASH @ WITH #" : "SMASH # WITH @"};
	}
	if (a == kLetterOpener || b == kLetterOpener)
		return {66, b == kSoap ? "USE # WITH @" : first == kLetterOpener ? "STAB @ WITH #" : "STAB # WITH @"};
	if (a == kDragonTongue || b == kDragonTongue)
		return {67, b == kSoap ? "USE # WITH @" : first == kDragonTongue ? "TIE @ WITH #" : "TIE # WITH @"};
	return {1, "USE # WITH @"};
}

void RunawayEngine::chapterSixItemResponse(uint action) {
	switch (action) {
	case 1:
		refuseItem();
		break;
	case 63:
		sayGlobal(363, randomVariant(2) ? 0 : 1 + randomVariant(2));
		break;
	case 64: case 67:
		if (action == 64 || randomVariant(2)) {
			sayGlobal(20);
			sayGlobal(20, 1 + randomVariant(3));
		} else {
			sayGlobal(14, randomVariant(3));
		}
		break;
	case 65:
		if (randomVariant(2))
			sayGlobal(365, randomVariant(2));
		else
			sayGlobal(14, randomVariant(3));
		break;
	case 66:
		sayGlobal(randomVariant(2) ? 2 : 25);
		break;
	case 68:
		sayGlobal(368, randomVariant(2));
		break;
	case 69:
		if (randomVariant(2))
			sayGlobal(10);
		else
			sayGlobal(14, randomVariant(3));
		break;
	case 70:
		sayGlobal(370, flag(kCleanDog));
		break;
	case 71:
		sayGlobal(2);
		break;
	}
}

void RunawayEngine::beginPirateDialogue() {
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
	case kPassage: {
		const uint count = _restoredContent && has(kPaperweight) ? 9 : 8;
		for (int n = 0; n < 5; ) {
			const uint i = randomVariant(count);
			if (!_topics[i].available) {
				_topics[i].available = true;
				++n;
			}
		}
		break;
	}
	case kOffice:
		_crossedPirates = _crossingTime = 0;
		// Only the introductory conversation starts with Brian choosing a pirate name.
		_askAboutSong = _restoredContent && _page == 0;
		enableQuestion(20, !flag(kAskedDuties));
		enableQuestion(21, flag(kAskedDuties));
		enableQuestion(22, flag(kAskedDuties) && !flag(kSignedCertificate));
		enableQuestion(26, flag(kHeardRules) && !flag(kPassedQuiz));
		enableQuestion(28, flag(kHeardRules) && !flag(kPassedQuiz));
		enableQuestion(35, !flag(kHeardRules));
		enableQuestion(36, flag(kPassedThirdQuestion) && !flag(kPassedQuiz));
		enableQuestion(49, !flag(kSignedCertificate));
		enableQuestion(50, flag(kAskedTests) && !flag(kSignedCertificate));
		if (flag(kAskedDuties) && flag(kAskedTests) && !flag(kSignedCertificate)) {
			setAnswer(22, 25);
			setAnswer(49, 25);
		}
		if (flag(kStartedPirateQuiz)) {
			setAnswer(28, 29);
			setAnswer(76, 29);
		}
		if (flag(kAskedGrogRules) && randomVariant(2))
			setAnswer(46, 47);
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
			const uint retort = randomVariant(3);
			if (retort < 2)
				say(80, 10 + retort);
			else
				say(0, 8);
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
