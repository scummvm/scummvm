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
	showItem(item);
	uint variant = 0;
	switch (item) {
	case kLittleDemon:
		if (!flag(kGotToken))
			variant = randomVariant(2);
		else
			variant = flag(kGavePhoto) == 2 ? 4 : 2 + randomVariant(2);
		break;
	case kSteelCable:
		if (randomVariant(2))
			variant = flag(kBrokeBoard) ? 2 : 1;
		break;
	case kAolani:
		if (flag(kAskedHut) != 2)
			sayGlobal(157);
		variant = 1;
		break;
	case kCigarHolder:
		variant = flag(kChalkMould) ? 1 + flag(kChalkMould) : randomVariant(2);
		break;
	case kMetalDetector: case kBogusLeg: case kToolBox: case kButter: case kTalc:
		variant = randomVariant(2);
		break;
	default:
		break;
	}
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
	// Only the metal detector's reply depends on which item was selected first.
	if (first == kMetalDetector) {
		sayGlobal(174);
		return;
	}

	if (first > second)
		SWAP(first, second);

	if (first == kLittleDemon && (second == kRope || second == kSteelCable))
		sayGlobal(176);
	else if ((first == kChalkboard && second == kAolani) || (first == kLittleDemon && second == kChalkboard) ||
			((first == kLittleDemon || first == kAolani) && (second == kChalk || second == kCoordinates || second == kSpellBook)))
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
	} else if (first == kCoordinates && second == kGPS) {
		if (flag(kVisitedGraves)) {
			sayGlobal(32, 1);
		} else {
			// Brian enters the coordinates in the inventory. The middle part
			// plays twice, reversing between passes without repeating the ends.
			_commands.push({kPortraitPose, 2});
			sayGlobal(172);
			animate(kPortraitAnimation, 1, 9);
			_commands.push({kInventoryEffect, 20, 204});
			animate(kPortraitAnimation, 10, 29);
			animate(kPortraitAnimation, 28, 11);
			animate(kPortraitAnimation, 10, 43);
			animate(kPortraitAnimation, 0, 0);
			_commands.push({kPortraitPose, 0});
			sayGlobal(172, 1);
			_commands.push({kPortraitPose, 2});
			sayGlobal(172, 2);
			goTo(3161);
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
		setFlag(kBeachEvents, flag(kBeachEvents) & ~kTriedHydroplane);
		if (entry == 3161) {
			sayGlobal(172, 3);
			goTo(3200);
		} else if (flag(kAskedSurfers) && !flag(kVisitedSurfers)) {
			say(0);
			goTo(3051);
		}
		break;
	case kBeachHummer: enterBeachHummer(entry); break;
	case kBronco: enterBronco(entry); break;
	case kPhotoStand: enterPhotoStand(entry); break;
	case kBasement: enterBasement(entry); break;
	case kMotorboat: enterMotorboat(); break;
	case kBasementDoors: enterBasementDoors(entry); break;
	case kBreakers: enterBreakers(); break;
	case kRitualHut: enterRitualHut(entry); break;
	case kGraves: enterGraves(entry); break;
	case kKoala: enterKoala(); break;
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
	case kRitualHut: drawRitualHut(); break;
	case kGraves: drawGraves(); break;
	case kKoala: drawKoala(); break;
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
			return id; // The unlabelled area around Brian has its own click response.
		break;
	case kBeachBar:
		// Lokelani starts by the bottles again on each visit.
		if (id == 3 && _npcFrame >= 190)
			return 0;
		if (id == 9 && !flag(kLostAolani))
			return 4;
		if (id == 4 && flag(kLostAolani))
			return 0;
		if (id == 10 && !flag(kTookChalkboard))
			return 8;
		if (id == 8 && flag(kTookChalkboard))
			return 0;
		if (id == 11)
			return _npcFrame >= 190 ? 3 : 5;
		break;
	case kMonkShack:
		if (id == 6)
			return flag(kBroncoFixed) ? 2 : 0;
		if (id == 2 && (flag(kJoshuaHelping) || flag(kBroncoFixed)))
			return 0;
		if ((id == 3 || id == 4) && flag(kTookCable))
			return 0;
		if (id == 4 && !flag(kTriedCable))
			return 3;
		if (id == 5 && !flag(kBroncoFixed))
			return 0;
		break;
	case kSurferCove:
		if (flag(kKnifeRiding) && id == 4)
			return 0;
		if (id == 5 || id == 9)
			return flag(kKaiInHut) ? 9 : 5;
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
	case kGraves:
		if (id == 4 && !flag(kFoundGrave))
			return 3;
		break;
	case kIslandMap:
		if ((id == 3 && !flag(kVisitedSurfers)) || (id == 4 && !flag(kVisitedGraves)))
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
		// Once Brian knows about the hut its search replaces the order to free Gina.
		enableQuestion(0, !flag(kWroteOrders) && !flag(kAskedHut));
		enableQuestion(2, flag(kAskedHut) && !flag(kOrderedSearch));
		enableQuestion(4, flag(kMetColonel));
		enableQuestion(7, flag(kMetLokelani));
		break;
	case kBeachBar:
		enableQuestion(77, flag(kSawPignon) || has(kPignonPhoto));
		// The name quiz uses some of the same question numbers on other pages.
		for (Topic &topic : _topics) {
			if (topic.page != 0)
				break;
			switch (topic.question) {
			case 14: topic.available = !flag(kHeardMakeup) && !flag(kLostAolani); break;
			case 15: topic.available = flag(kSawPanel) && !has(kSouvenir) && !flag(kDemonOnStand); break;
			case 16: topic.available = flag(kVisitedBronco) && !flag(kKnowsTrap); break;
			case 18: topic.available = flag(kHeardMakeup) && !flag(kLostAolani); break;
			case 19: topic.available = flag(kSawBasement) && !flag(kBasementOpen); break;
			case 20: case 26:
				topic.available = flag(kDemonOnStand) && !has(kBeerBottle) &&
					topic.question == (flag(kTriedBeerQuiz) ? 26 : 20);
				break;
			case 28: topic.available = flag(kLostAolani); break;
			case 81: topic.available = flag(kOutOfChalk) && !flag(kGaveChalk); break;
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
		enableQuestion(18, !flag(kAskedHut) && flag(kAskedAboutKai));
		enableQuestion(19, flag(kAskedHut) && !flag(kVisitedGraves));
		enableQuestion(21, flag(kAskedHut) && !flag(kVisitedGraves));
		enableQuestion(22, flag(kVisitedGraves));
		enableQuestion(26, !flag(kKnifeRiding));
		break;
	case kRitualHut:
		enableQuestion(15, flag(kMetFigure));
		enableQuestion(17, flag(kHeardAboutBurial) && !flag(kAskedGrave));
		enableQuestion(20, flag(kAskedGrave) && !flag(kFoundGrave));
		break;
	case kKoala:
		enableQuestion(1, flag(kKnowsToken) && !flag(kGotToken));
		enableQuestion(5, flag(kConsole));
		enableQuestion(12, flag(kConsole) > 1);
		enableQuestion(18, flag(kAskedHut));
		enableQuestion(22, flag(kLostAolani));
		enableQuestion(24, flag(kConsole));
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
			// The original writes silently. The recorded dictation is unused.
			if (_restoredContent) {
				animate(10, 0, 26);
				animate(10, 27, 77, true);
				say(80, topic.answer + 1);
			} else {
				animate(10, 0, 77);
			}
			setPosition(831, 535, 1);
			changeFlag(topic.question == 2 ? kOrderedSearch : kWroteOrders);
		}
		break;
	case kRitualHut:
		talkToFigure(topic);
		break;
	case kKoala:
		talkToKoala(topic);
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
		if (topic.answer == 2 && !flag(kQuestionedSoldier))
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

const char *RunawayEngine::chapterTwoItemCaption(byte id) const {
	switch (_room->id) {
	case kBeachBar:
		if (id == 7 && (_selected == kRope || _selected == kSteelCable) && (flag(kBeachEvents) & kTriedSwordfish))
			return "MAKE @ COME DOWN BY USING #";
		break;
	case kMonkShack:
		if ((id == 3 || id == 4) && _selected == kButter && flag(kSawCable))
			return "GREASE END OF THE CABLE";
		break;
	case kBeachHummer:
		if (id == 2 && _selected == kCigarHolder && flag(kSawPalm))
			return "PUT SAP INTO THE CIGAR HOLDER";
		break;
	case kBronco:
		if (id == 3 && _selected == kToolBox && !flag(kBroncoFixed))
			return "FIX THE BUCKING BRONCO";
		if (id == 4 && flag(kJoshuaHelping)) {
			if (_selected == kButter)
				return "GIVE BUTTER TO JOSHUA";
			if (_selected == kToolBox)
				return "GIVE JOSHUA THE TOOLBOX";
			if (_selected == kLittleDemon)
				return "GIVE JOSHUA AN ASSISTANT";
		}
		break;
	case kPhotoStand:
		if (id == 6 && _selected == kLittleDemon) {
			if (flag(kGotToken))
				return "PUT # UNDER THE PLATFORM AGAIN";
			if (flag(kKnowsToken))
				return "RELEASE LITTLE DEMON UNDER THE PLATFORM";
		}
		if (id == 6 && _selected == kBeerBottle && flag(kDemonOnStand))
			return "GIVE LITTLE DEMON A TASTE OF HIS OWN MEDICINE";
		break;
	case kBasement:
		if (id == 7 && _selected == kCigarHolder && flag(kSawBarrels))
			return "FILL THE CIGAR HOLDER WITH FUEL";
		break;
	case kBasementDoors:
		if (id == 4 && _selected == kLittleDemon && !flag(kBrokeBoard))
			return "TRY MAKING LITTLE DEMON SOLVE OUR PROBLEMS";
		break;
	case kRitualHut:
		if (id == 2 && flag(kKaiInHut))
			return "GIVE # TO KAI";
		if (id == 2 && _selected == kAolani && flag(kSawFigure))
			return "STICK AOLANI ON THE MACABRE THRONE";
		if (id == 4 && _selected == kAolani && flag(kSawStones))
			return "LEAVE AOLANI ON THE CEREMONIAL BASIN";
		break;
	default:
		break;
	}
	return nullptr;
}

const char *RunawayEngine::chapterTwoCaption(byte id, bool use) const {
	switch (_room->id) {
	case kHighway:
		if (!use && id == 1)
			return "LOOK AT THE NORTHBOUND HIGHWAY";
		if (!use && id == 2)
			return "LOOK AT THE SOUTHBOUND HIGHWAY";
		if (use && id == 3 && flag(kQuestionedSoldier))
			return "ASK FOR PERMISSION TO ENTER CAMP";
		break;
	case kBeachBar:
		if (use && id == 6) {
			if (has(kCigarHolder))
				return "TAKE CIGAR BUTTS";
			if (flag(kSawAshtray))
				return "TAKE CIGAR HOLDER";
		}
		break;
	case kMonkShack:
		if (!use && id == 1)
			return "LOOK TOWARDS THE BEACH";
		if (id == 2 && flag(kMetMonk)) {
			if (flag(kIdentifiedMonk))
				return use ? "SPEAK WITH #" : "LOOK AT #";
			return use ? "SPEAK WITH THE MONK-LIKE GUY WE KNOW NOTHING ABOUT EXCEPT THAT HE ISN'T DEAF" :
					"LOOK AT THE MONK-LIKE GUY WE KNOW NOTHING ABOUT EXCEPT THAT HE ISN'T DEAF";
		}
		if (use && id == 4 && flag(kSawCable))
			return "UNTIE END OF CABLE";
		break;
	case kSurferCove:
		if (id == 6) {
			if (flag(kSawMotorboat))
				return use ? "GO TO THE MINIATURE DOCK" : "LOOK TOWARDS THE MINIATURE DOCK";
			return use ? "GO TO THE END OF THE COVE" : "LOOK TOWARDS THE END OF THE COVE";
		}
		if (use && id == 9 && flag(kTriedHammock))
			return "LIE DOWN FOR A SNOOZE";
		break;
	case kBeachHummer:
		if (!use && (id == 4 || id == 5))
			return "LOOK TOWARDS THE #";
		if (use && id == 6 && flag(kSawPignon) == 1)
			return "TAKE A PHOTO OF THE SCIENTIST";
		break;
	case kBronco:
		if (!use && (id == 1 || id == 2))
			return "LOOK AT THE BEACH";
		if (!use && id == 4 && !flag(kJoshuaHelping))
			return "LOOK AT THE TRAP DOOR";
		break;
	case kPhotoStand:
		if (!use && id == 2)
			return "LOOK TOWARDS THE END OF THE BEACH";
		if (!use && id == 3)
			return "LOOK TOWARDS THE BEACH";
		if (use && id == 5 && flag(kSawPhotographer))
			return "TAKE THE CAMERA FROM THE NATIVE PHOTOGRAPHER";
		if (id == 6 && flag(kKnowsToken))
			return use ? "LIFT PLATFORM" : "GO UNDER THE PLATFORM";
		if (id == 9)
			return use ? "REMOVE INSTRUCTIONS STICKER" : "READ INSTRUCTIONS";
		break;
	case kBasement:
		if (use && id == 2)
			return flag(kLampOn) ? "TURN OFF LAMP" : "TURN ON LAMP";
		break;
	case kMotorboat:
		if (!use && id == 1)
			return "LOOK TOWARDS THE COVE";
		if (id == 4) {
			if (flag(kSawOpenSea))
				return use ? "SET OFF INTO THE OPEN SEA" : "LOOK TOWARDS THE OPEN SEA";
			return use ? "LOOK TOWARDS THE GAP IN THE ROCK" : "LOOK AT THE GAP IN THE ROCK";
		}
		break;
	case kBasementDoors:
		if (id == 2 && flag(kBasementOpen))
			return use ? "CLOSE #" : "LOOK AT THE DOOR";
		if (!use && id == 2)
			return "LOOK AT THE DOORS";
		if (!use && id == 3)
			return "LOOK TOWARDS THE BEACH";
		if (!use && id == 4 && flag(kBrokeBoard))
			return "LOOK AT THE BROKEN BOARD";
		if (!use && id == 6)
			return "LOOK INSIDE THE BASEMENT";
		break;
	case kBeach:
		if (id == 11) {
			if (flag(kSawBeachCar))
				return use ? "GO AND SEE O'CONNOR" : "LOOK AT O'CONNOR";
			return use ? "GO AND SEE THE SOLDIER" : "LOOK AT THE SOLDIER";
		}
		break;
	case kBreakers:
		if (use && id >= 1 && id <= 7)
			return (breakers() & (1 << (id - 1))) ? "LOWER LEVER" : "RAISE LEVER";
		if (use && id == 8 && flag(kSawFuses))
			return "REMOVE FUSES";
		break;
	case kRitualHut:
		if (use && id == 2 && !flag(kKaiInHut) && flag(kSawFigure))
			return "SIT ON THE THRONE";
		if (use && id == 3 && flag(kTookShell))
			return "TAKE ANOTHER TURTLE SHELL";
		if (use && id == 10 && flag(kSawDressingTable))
			return "RANSACK THE SHRINE";
		break;
	case kMilitaryCamp:
		if (use && id == 4 && _campPhoneCaption)
			return "MAKE A TELEPHONE CALL";
		break;
	case kGraves:
		if (!use && (id == 8 || id == 9))
			return "LOOK TOWARDS THE JUNGLE";
		if (use && id == 5 && _graveActions.lever)
			return "MOVE THE LEVER ON THE TIKI";
		if (use && (id == 6 || id == 7)) {
			static const char *const verbs[] = {
				"MOVE THE HEAD", "KICK THE HEAD", "ROLL THE HEAD", "PLAY SOCCER WITH THE HEAD", "TAKE THE HEAD"
			};
			return verbs[_graveActions.heads[id - 6]];
		}
		break;
	case kKoala:
		if (use && id == 6 && flag(kConsole))
			return "TAKE GPS FROM KOALA";
		if (id == 7 || id == 8) {
			if (!use)
				return "LOOK AT THE ENTRANCE CURTAIN";
			return flag(kConsole) > 1 ? "RUN FROM THE HUT" : "LEAVE THE HUT";
		}
		break;
	default:
		break;
	}
	return nullptr;
}

bool RunawayEngine::turnToSpeakInChapterTwo() {
	const uint color = _commands.front().x;
	if (_room->id == kHighway) {
		if (color == 26) {
			_feltonFrame = 71;
		} else if (color == 25) {
			if (_entry == 3020)
				return !_walk.active() || _position.x > 110;
			if (_npcFrame <= 52) {
				_npcTalking = true;
				return !_npcFrame;
			}
		}
	} else if (_room->id == kKaiTalk && color == 33) {
		// Kai finishes turning to Brian even if the opening line was skipped.
		return _npcFrame >= 48;
	} else if (_room->id == kBeachBar && color == 24) {
		if (_npcFrame >= 201 && _npcFrame <= 296) {
			_npcTalking = true;
			return false;
		}
		if (_entry == 3033 && _npcFrame >= 629 && _npcFrame < 651)
			return false;
	} else if (_room->id == kRitualHut) {
		if (_entry == 3181 && _npcFrame < 24)
			return false;
		return _npcFrame < 35 || _npcFrame > 77;
	}
	return true;
}

bool RunawayEngine::readyForChapterTwoAnimation() const {
	const Command &cmd = _commands.front();
	if (_room->id == kKaiTalk && cmd.value == 5)
		return _npcFrame >= 48;
	if (_room->id == kMonkShack && cmd.value == 9) {
		// Finish the current idle cycle before nodding or lifting the board.
		if (cmd.x == 47 || cmd.x == 71 || cmd.x == 181)
			return _npcFrame < 9 || _npcFrame > 45;
		if (cmd.x == 345)
			return _npcFrame < 314 || _npcFrame >= 344;
	}
	if (_room->id == kKoala && cmd.value == 6) {
		if (cmd.x == 61 || cmd.x == 132 || cmd.x == 161)
			return _npcFrame == 0 || _npcFrame == 32;
		if (cmd.x == 86)
			return _npcFrame == 87;
	}
	return true;
}

// Keep the actor's resting pose independently of Brian's next walk or gesture.
void RunawayEngine::finishChapterTwoAnimation() {
	switch (_room->id) {
	case kSurferCove:
		if (_animation == 13 && _animationLast == 74)
			_overlayFrame = 156;
		break;
	case kKaiTalk:
		if (_animation == 5) {
			switch (_animationLast) {
			case 65: _npcFrame = 65; break;
			case 59: _npcFrame = 48; break;
			case 169: _npcFrame = 170; break;
			}
		}
		break;
	case kHighway:
		if (_animation == 4)
			_npcFrame = _animationLast;
		break;
	case kMonkShack:
		finishMonkAnimation();
		break;
	case kKoala:
		if (_animation == 4) {
			_npcTalking = _animationLast == 120;
			if (!_npcTalking && _npcFrame >= 80)
				_npcFrame = 122;
		} else if (_animation == 6) {
			_npcFrame = _animationLast == 160 ? 0 : _animationLast;
			if (_animationLast >= 132)
				_npcTalking = false;
		}
		break;
	case kMilitaryCamp:
		if (_animation == 6) {
			switch (_animationLast) {
			case 106: case 138: _npcFrame = 138; break;
			case 129: _npcFrame = 110; break;
			case 200: _npcFrame = 217; break;
			case 206: _npcFrame = 206; break;
			default: _npcFrame = 0; break;
			}
		}
		break;
	case kBeachBar:
		if (_animation == 18) {
			switch (_animationLast) {
			case 465: case 514: case 556: case 580: _npcFrame = 190; break;
			default: _npcFrame = _animationLast; break;
			}
			_npcBlink = false;
			_roomTimer = 0;
		}
		break;
	case kBeachHummer:
		if (_animation == 7) {
			switch (_animationLast) {
			case 126: _npcFrame = 0; break;
			case 335: case 512: _npcFrame = 164; break;
			default: _npcFrame = _animationLast; break;
			}
		}
		break;
	case kRitualHut:
		if (_animation == 17) {
			switch (_animationLast) {
			case 86: _npcFrame = 0; break;
			case 123: case 125: _npcFrame = 24; break;
			default: _npcFrame = _animationLast; break;
			}
		}
		break;
	default:
		break;
	}
}

void RunawayEngine::advanceChapterTwo() {
	switch (_room->id) {
	case kBeach:
		advanceBeach();
		break;
	case kBreakers:
		advanceBreakers();
		break;
	case kBeachHummer:
		advanceBeachHummer();
		break;
	case kRitualHut:
		advanceKai();
		break;
	case kBronco:
		advanceBronco();
		break;
	case kColonel:
		if (_animation == 5)
			_npcFrame = _animationLast;
		break;
	case kMilitaryCamp:
		// Time passes during ordinary remarks. The notebook choices and
		// writing sequence suspend the countdown until Brian is done.
		if (flag(kVisitedCamp) && !_dialogue && !_animation && _commands.empty()) {
			_roomTimer -= MIN<uint32>(60, _roomTimer);
			if (!_roomTimer && canSaveGameStateCurrently())
				leaveMilitaryCamp();
		}
		break;
	case kHighway:
		advanceSoldier();
		break;
	case kBeachBar:
		advanceAolani();
		advanceLokelani();
		break;
	case kMonkShack:
		if (_overlayFrame > 1 && ++_overlayFrame == _graphics[15].frameCount())
			_overlayFrame = 1;
		advanceMonk();
		break;
	case kSurferCove:
		if (!flag(kKnifeRiding) && ++_npcFrame == 412)
			_npcFrame = 1;
		if (_overlayFrame && ++_overlayFrame > 181)
			_overlayFrame = 0;
		break;
	case kKnifeTalk:
		_npcBlink = !_animation && !_npcBlink && !randomVariant(25);
		break;
	case kKaiTalk:
		if (_npcFrame < 48)
			++_npcFrame;
		else
			_npcBlink = !_npcBlink && _animation != 5 && !(_animation == 7 && _animationFrame >= 213) && !randomVariant(25);
		break;
	case kGraves:
		// The verbs on the three carvings change independently every four seconds.
		if (++_npcHold >= 67) {
			_npcHold = 0;
			_graveActions.lever = randomVariant(2);
			_graveActions.heads[0] = randomVariant(5);
			_graveActions.heads[1] = randomVariant(5);
		}
		break;
	case kKoala:
		advanceKoala();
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
	if (number == 35 || number == 38 || number == 39)
		_audio.stopRoomSound();
	const bool result = scene.chapterTwoMovie(number) || scene.skipped();
	if (number == 31 && scene.skipped())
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
		say(_vm.flag(kLostAolani) ? 16 : 15, 24);
		// Both tracks run during the movie. The second fades up when control returns to the room.
		_audio.playMusic(12);
		_audio.crossfadeMusic(13, 6000, 3000);
		return play(1, 166);
	}
	case 34:
		if (!openMovie("C34.001") || !play(1, 11))
			return false;
		say(20);
		return !_skipped;
	case 35: {
		static const Face faces[] = {
			{Common::Rect(393, 302, 689, 577), Common::Rect(415, 216, 585, 289), 12},
			{Common::Rect(771, 225, 791, 244), Common::Rect(), 12},
			{Common::Rect(369, 242, 387, 259), Common::Rect(369, 232, 379, 240), 24}
		};
		static const Cue hut[] = {
			{275, 5010, 12}, {321, 5013, 24}, {496, 5014, 24}, {496, 5015, 12}, {496, 5016, 24},
			{496, 5017, 12}, {496, 5018, 24}, {496, 5019, 12}, {496, 5000, 22}, {496, 5020, 12}, {496, 5021, 24}
		};
		static const Cue conscience[] = {
			{1151, 5030, 39}, {1197, 5031, 39}, {1355, 5032, 40}, {1451, 5033, 39},
			{1491, 5034, 40}, {1557, 5035, 39}, {1676, 5036, 40}
		};
		static const Cue haircut[] = {
			{1882, 5050, 24}, {1951, 5051, 12}, {2031, 5052, 24}, {2031, 5053, 12}, {2031, 5054, 24},
			{2031, 5055, 24}, {2031, 5056, 12}, {2031, 5057, 24}, {2031, 5058, 12}, {2031, 5059, 24},
			{2031, 5060, 24}, {2031, 5061, 24}, {2031, 5062, 12}
		};
		static const Cue disguise[] = {
			{2361, 5070, 24}, {2361, 5071, 12}, {2361, 5072, 24}, {2361, 5073, 12},
			{2361, 5074, 24}, {2361, 5075, 24}, {2361, 5076, 12}
		};
		static const Cue goodbye[] = {{2534, 5077, 24}};
		static const Cue kiss[] = {{2736, 5080, 12}, {2768, 5081, 24}};
		_poses = faces;
		if (!openMovie("C35.001") || !openFaces("C35.000") || !play(1, 948, hut, ARRAYSIZE(hut)))
			return false;
		waitLine();
		if (!play(949, 1780, conscience, ARRAYSIZE(conscience)))
			return false;
		waitLine();
		if (!closeUp(1780, 5037, 0))
			return false;
		say(5038, 24);
		if (!play(1846, 2329, haircut, ARRAYSIZE(haircut)))
			return false;
		waitLine();
		if (!play(2330, 2527, disguise, ARRAYSIZE(disguise)))
			return false;
		waitLine();
		if (!play(2528, 2666, goodbye, ARRAYSIZE(goodbye)))
			return false;
		waitLine();
		if (!closeUp(2666, 5078, 1) || !closeUp(2666, 5079, 2) || !play(2731, 2808, kiss, ARRAYSIZE(kiss)))
			return false;
		waitLine();
		return !_skipped;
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
	case 38:
		return openMovie("C38.001") && play(1, 119);
	case 39: {
		static const Face faces[] = {{Common::Rect(408, 146, 463, 185), Common::Rect(409, 134, 443, 145), 33}};
		static const Cue book[] = {{2, 1811, 33}};
		static const Cue spell[] = {{68, 1813, 33}, {103, 1814, 33}};
		static const Cue lemons[] = {{186, 1815, 33}};
		static const Cue knife[] = {{224, 1816, 33}};
		static const Cue revival[] = {{279, 1823, 22}, {338, 1817, 12}};
		static const Cue goodbye[] = {{351, 1821, 12}};
		// The separate shot of Kai's book loops for the duration of his lines.
		auto readBook = [this]() {
			if (!openMovie("C39.002"))
				return false;
			do {
				if (!play(1, 40))
					return false;
			} while (_vm._speechIndex >= 0);
			return openMovie("C39.001");
		};
		_poses = faces;
		if (!openMovie("C39.001") || !openFaces("C39.000", 11) || !play(1, 66, book, ARRAYSIZE(book)))
			return false;
		waitLine();
		startLine(1812, 33);
		if (!readBook() || !play(67, 148, spell, ARRAYSIZE(spell)) || !readBook() || !play(149, 212, lemons, ARRAYSIZE(lemons)))
			return false;
		waitLine();
		if (!play(223, 278, knife, ARRAYSIZE(knife)) || !readBook() || !play(279, 348, revival, ARRAYSIZE(revival)))
			return false;
		waitLine();
		if (!closeUp(348, 1818, 0))
			return false;
		say(1819);
		if (!closeUp(348, 1820, 0) || !play(349, 376, goodbye, ARRAYSIZE(goodbye)))
			return false;
		waitLine();
		say(1822, 33);
		return !_skipped;
	}
	case 40: {
		static const Cue cues[] = {{11, 12, 12}, {12, 13, 12}};
		if (!openMovie("C40.001") || !play(1, 226, cues, ARRAYSIZE(cues)))
			return false;
		waitLine();
		return !_skipped;
	}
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
	if (_room->id == kBreakers) {
		breakerCues(first, last);
		return;
	}
	if (_reverseAnimation) {
		if (_room->id == kRitualHut && _animation == 17 && first <= 100 && last >= 100)
			_audio.playEffect(147);
		// During the handoff the soldier moves forward as Brian's photo strip runs backwards.
		if (_room->id == kBeachHummer && _animation == 11) {
			if (first <= 19 && last >= 19)
				_audio.playEffect(70);
			if (first <= 4 && last >= 4)
				_audio.playEffect(71);
		}
		return;
	}

	static const FootstepCue steps[] = {
		{kHighway, 4, 1, 1188, 432, {70, 76, 82, 83, 89, 95, 100, 106, 114, 121, 128, 134, 137, 157}},
		{kMilitaryCamp, 6, 11, 650, 542, {156, 166, 172, 177, 184, 191}},
		{kKaiTalk, 5, 8, 890, 469, {93, 143, 148, 166}},
		{kSurferCove, 11, 8, 578, 427, {6}},
		{kSurferCove, 11, 4, 600, 427, {12, 20, 30, 38}},
		{kSurferCove, 13, 4, 600, 427, {28, 35, 41, 45}},
		{kSurferCove, 13, 8, 578, 427, {52, 58, 62}},
		{kMonkShack, 5, 8, 895, 523, {7, 12}},
		{kMonkShack, 5, 4, 814, 443, {18, 26, 33, 42, 53, 57}},
		{kMonkShack, 7, 4, 795, 424, {6, 13, 20}},
		{kMonkShack, 7, 8, 848, 470, {26, 32, 38}},
		{kMonkShack, 18, 8, 929, 540, {14, 15}},
		{kBronco, 26, 8, 287, 830, {52, 53}},
		{kBronco, 32, 8, 100, 973, {9, 15, 73, 80, 85}},
		{kBeachHummer, 25, 1, 359, 322, {17, 21, 30, 35}},
		{kBeachHummer, 27, 1, 359, 322, {25, 32, 38}},
		{kBeachHummer, 27, 1, 450, 540, {17, 21, 26, 30}},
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
		{kBasementDoors, 24, 1, 514, 506, {64, 188, 194}},
		{kRitualHut, 8, 10, 181, 442, {5, 12, 22, 27, 33}},
		{kRitualHut, 10, 10, 181, 442, {17, 23, 28}},
		{kRitualHut, 15, 10, 890, 469, {22, 29, 35, 42, 49, 57, 63}}
	};
	playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{kMilitaryCamp, 6, 42, 171, 2}, {kMilitaryCamp, 6, 60, 171, 2},
		{kMilitaryCamp, 6, 81, 170, 1}, {kMilitaryCamp, 6, 149, 173, 1},
		{kMilitaryCamp, 10, 27, 171, 2},
		{kMilitaryCamp, 12, 18, 179, 2}, {kMilitaryCamp, 12, 33, 180, 2}, {kMilitaryCamp, 12, 47, 171, 1},
		{kMilitaryCamp, 12, 85, 181, 2}, {kMilitaryCamp, 12, 111, 179, 2},
		{kBeachBar, 18, 108, 208, 2}, {kBeachBar, 18, 153, 185, 1}, {kBeachBar, 18, 158, 186, 1},
		{kBeachBar, 18, 160, 185, 1}, {kBeachBar, 18, 365, 211, 1}, {kBeachBar, 18, 400, 212, 1},
		{kBeachBar, 18, 418, 213, 1}, {kBeachBar, 18, 491, 187, 1}, {kBeachBar, 18, 574, 188, 1},
		{kBeachBar, 20, 19, 188, 1}, {kBeachBar, 22, 12, 187, 1}, {kBeachBar, 24, 79, 210, 1},
		{kKaiTalk, 5, 131, 220, 1},
		{kMonkShack, 9, 219, 135, 4}, {kMonkShack, 9, 222, 135, 4}, {kMonkShack, 9, 224, 135, 4},
		{kMonkShack, 9, 231, 135, 4}, {kMonkShack, 9, 233, 135, 4}, {kMonkShack, 9, 236, 135, 4},
		{kMonkShack, 9, 239, 135, 4}, {kMonkShack, 9, 241, 135, 4}, {kMonkShack, 9, 243, 135, 4},
		{kMonkShack, 9, 245, 135, 4}, {kMonkShack, 9, 288, 139, 1},
		{kMonkShack, 13, 28, 129, 1}, {kMonkShack, 13, 43, 130, 1}, {kMonkShack, 13, 52, 131, 1},
		{kMonkShack, 13, 66, 132, 1}, {kMonkShack, 13, 73, 133, 1}, {kMonkShack, 13, 85, 134, 1},
		{kMonkShack, 18, 33, 150, 3}, {kMonkShack, 18, 38, 150, 3},
		{kMonkShack, 18, 44, 150, 3}, {kMonkShack, 18, 49, 150, 3},
		{kMonkShack, 20, 6, 150, 3}, {kMonkShack, 20, 10, 150, 3}, {kMonkShack, 20, 16, 150, 3},
		{kMonkShack, 20, 24, 150, 3}, {kMonkShack, 20, 32, 150, 3}, {kMonkShack, 20, 40, 150, 3},
		{kSurferCove, 24, 75, 166, 1}, {kSurferCove, 24, 128, 167, 1},
		{kBeachHummer, 7, 143, 240, 1}, {kBeachHummer, 7, 419, 77, 1}, {kBeachHummer, 7, 435, 77, 1},
		{kBeachHummer, 7, 500, 67, 1},
		{kBeachHummer, 13, 25, 241, 1}, {kBeachHummer, 15, 22, 65, 1},
		{kBeachHummer, 17, 1, 66, 1}, {kBeachHummer, 19, 12, 76, 1}, {kBeachHummer, 21, 9, 72, 1},
		{kBeachHummer, 23, 5, 74, 2}, {kBeachHummer, 23, 6, 73, 1}, {kBeachHummer, 23, 6, 74, 2},
		{kBeachHummer, 23, 12, 43, 4}, {kBeachHummer, 23, 17, 74, 2}, {kBeachHummer, 23, 26, 74, 2},
		{kBeachHummer, 23, 29, 43, 4}, {kBeachHummer, 23, 34, 74, 2}, {kBeachHummer, 23, 48, 73, 1},
		{kBeachHummer, 23, 54, 43, 4}, {kBeachHummer, 23, 59, 74, 2}, {kBeachHummer, 23, 75, 73, 1},
		{kBeachHummer, 25, 49, 77, 1}, {kBeachHummer, 27, 16, 78, 1}, {kBeachHummer, 27, 17, 77, 1},
		{kBeachHummer, 27, 49, 43, 1}, {kBeachHummer, 27, 50, 65, 1}, {kBeachHummer, 27, 54, 79, 1},
		{kBronco, 12, 8, 57, 1}, {kBronco, 12, 19, 58, 1}, {kBronco, 12, 25, 59, 1},
		{kBronco, 12, 30, 60, 1}, {kBronco, 12, 80, 57, 1}, {kBronco, 12, 88, 58, 1},
		{kBronco, 12, 96, 59, 1}, {kBronco, 12, 101, 60, 1}, {kBronco, 26, 32, 58, 1},
		{kBronco, 16, 23, 190, 1}, {kBronco, 16, 23, 58, 1},
		{kBronco, 22, 54, 191, 1}, {kBronco, 22, 54, 193, 1},
		{kBronco, 26, 39, 57, 1}, {kBronco, 26, 51, 62, 1},
		{kBronco, 32, 94, 58, 1}, {kBronco, 32, 105, 59, 1},
		{kPhotoStand, 23, 10, 200, 1}, {kPhotoStand, 23, 34, 202, 1},
		{kPhotoStand, 23, 74, 207, 1}, {kPhotoStand, 23, 142, 203, 1},
		{kPhotoStand, 25, 18, 82, 1}, {kPhotoStand, 25, 110, 83, 1},
		{kPhotoStand, 29, 38, 213, 1}, {kPhotoStand, 31, 11, 246, 1},
		{kPhotoStand, 31, 42, 150, 3}, {kPhotoStand, 31, 54, 150, 3}, {kPhotoStand, 31, 64, 150, 3},
		{kPhotoStand, 31, 67, 83, 1}, {kPhotoStand, 31, 124, 250, 1},
		{kBasement, 16, 14, 101, 1}, {kBasement, 18, 14, 101, 1},
		{kBasementDoors, 5, 9, 102, 1}, {kBasementDoors, 5, 49, 103, 1}, {kBasementDoors, 22, 30, 105, 1},
		{kBasementDoors, 24, 84, 106, 1}, {kBasementDoors, 24, 192, 105, 1}, {kBasementDoors, 26, 12, 107, 1},
		{kRitualHut, 8, 13, 148, 1}, {kRitualHut, 8, 30, 149, 1},
		{kRitualHut, 10, 7, 148, 1}, {kRitualHut, 10, 30, 149, 1}, {kRitualHut, 15, 22, 142, 1},
		{kGraves, 15, 74, 166, 1}, {kGraves, 17, 74, 166, 1}, {kGraves, 19, 74, 167, 1},
		{kGraves, 21, 88, 145, 1}, {kKoala, 6, 140, 118, 2}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
	if (_room->id == kBeachBar) {
		if (_animation == 24 && first <= 83 && last >= 83)
			_npcHold = 166;
		if (_animation == 20 && first <= 19 && last >= 19)
			_barPhoto = 1;
		if (_animation == 18 && first <= 574 && last >= 574)
			_barPhoto = 2;
		if ((_animation == 18 && first <= 489 && last >= 489) || (_animation == 22 && first <= 11 && last >= 11))
			_barPhoto = 0;
	}
	if (_room->id == kMonkShack && _animation == 18 && first <= 8 && last >= 8)
		_audio.playEffect(flag(kSawCable) ? 155 : 157);
	if (_room->id == kBronco && _animation == 32) {
		if (first <= 84 && last >= 84)
			_npcFrame = 79;
		if (first <= 85 && last >= 85)
			_audio.crossfadeMusic(12, 2000, 0);
	}
	if (_room->id == kRitualHut && _animation == 17 && first == 125 && _animationLast == 129)
		_commandDelay = _audio.playAt(140 + randomVariant(4), 693, 0, 636, 255);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
