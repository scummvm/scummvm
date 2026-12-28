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

#include "common/system.h"
#include "hollywood/runaway/runaway2/cutscene.h"

namespace Hollywood {
namespace Runaway2 {

void RunawayEngine::enterChapterThree(uint entry) {
	switch (_room->id) {
	case kColiseum: enterColiseum(entry); break;
	case kTemple: enterTemple(entry); break;
	case kHummers: case kOConnor: enterHummers(entry); break;
	case kStatueHead: enterStatueHead(entry); break;
	case kCrypt: enterCrypt(entry); break;
	case kBallRoom: enterBallRoom(entry); break;
	case kStatueMouth: enterStatueMouth(entry); break;
	case kOpening: enterOpening(entry); break;
	case kArrival: enterArrival(); break;
	case kMonitor: enterMonitor(); break;
	case kCove: enterCove(); break;
	case kEscape: enterEscape(); break;
	default: break;
	}
}

void RunawayEngine::drawChapterThree() {
	switch (_room->id) {
	case kColiseum: drawColiseum(); break;
	case kTemple: drawTemple(); break;
	case kHummers: case kOConnor: drawHummers(); break;
	case kStatueHead: drawStatueHead(); break;
	case kCrypt: drawCrypt(); break;
	case kBallRoom: drawBallRoom(); break;
	case kStatueMouth: drawStatueMouth(); break;
	case kOpening: drawOpening(); break;
	case kCove: drawCove(); break;
	case kArrival: drawArrival(); break;
	case kMonitor: drawMonitor(); break;
	case kEscape: drawEscape(); break;
	default: break;
	}
}

void RunawayEngine::updateChapterThree(uint elapsed) {
	if (_inventory)
		return;

	if (_room->id == kColiseum) {
		// Tarantula's lip-sync frames also update her eyes, independently of her idle animation.
		if ((_speechIndex >= 0 && _speechColor == 28) || (_backgroundLine >= 0 && _backgroundColor == 28)) {
			for (uint tick = _roomTime % 50; tick < elapsed; tick += 50)
				_npcBlink = !_npcBlink && !randomVariant(25);
		}
		// Tarantula walks at 60 ms per frame, the soldiers at 80 ms.
		for (uint tick = _roomTime % 60; tick < elapsed; tick += 60)
			advanceTarantula();
		for (uint tick = _roomTime % 100; tick < elapsed; tick += 100)
			advanceSpiders();
	} else if (_room->id == kTemple && _overlayFrame) {
		for (uint tick = _roomTime % 40; tick < elapsed; tick += 40) {
			if (++_overlayFrame > 45) {
				_overlayFrame = 0;
				break;
			}
		}
	}

	const bool second = _roomTime % 1000 < elapsed;
	if (second && _room->id == kColiseum) {
		if (!randomVariant(5))
			setFlag(kCallSoldier, !flag(kCallSoldier));
		if (!randomVariant(5))
			setFlag(kLookAtSpiders, !flag(kLookAtSpiders));
	}
	if (second && _room->id == kStatueHead && !randomVariant(5))
		setFlag(kClimbEarring, !flag(kClimbEarring));
	if (second && _room->id == kBallRoom && flag(kTriedSlot) && !randomVariant(3))
		_templeActions.slot = randomVariant(3);
	if (second && _room->id == kStatueMouth && !randomVariant(5))
		setFlag(kSawArm, !flag(kSawArm));

	if (_backgroundLine < 0 && second && _room->id == kStatueHead && flag(kRaisedCatwalk) &&
			!_animation && _commands.empty() && _speechIndex < 0 && !randomVariant(5)) {
		static const uint32 lines[] = {70400030, 70400070, 70400090, 70421000, 70421010, 70421020, 70421030, 70421040};
		startBackgroundDialogue(lines[randomVariant(ARRAYSIZE(lines))], 36);
	}
}

void RunawayEngine::advanceChapterThree() {
	const bool guards = _room->id == kCrypt || (_entry == 7010 && !flag(kSwappedSpider) && !_tarantulaReply);
	if (guards && _speechIndex < 0 && _backgroundLine < 0 && _commands.empty() && !_animation && !_dialogue && !randomVariant(100))
		talkBehindExit();
	switch (_room->id) {
	case kColiseum:
		advanceColiseum();
		break;
	case kHummers:
		advanceHummers();
		break;
	case kOConnor:
		advanceOConnor();
		break;
	case kTemple:
		advanceTemple();
		break;
	case kBallRoom:
		if (flag(kUsedBall)) {
			// The right portal stays open. The left one opens on the way back from the cove.
			++_npcFrame;
			if (_animation == 27 || _heldAnimation == 27) {
				if (_overlayFrame)
					--_overlayFrame;
			} else {
				_overlayFrame += _npcDirection;
				if (_overlayFrame == 77 || (_overlayFrame == 39 && _npcDirection < 0))
					_npcDirection = -_npcDirection;
			}
		}
		break;
	case kCove:
		advanceCove();
		break;
	case kArrival:
		_npcBlink = !_npcBlink && _animation != 10 && _animation != 12 && _overlayFrame != 152 && !randomVariant(25);
		break;
	case kMonitor:
		advanceMonitor();
		break;
	default: break;
	}
}

byte RunawayEngine::chapterThreeHotspot(byte id) const {
	switch (_room->id) {
	case kColiseum:
		if (id == 4 && _coliseumActors[0] >= 375)
			return 0;
		if (id == 2 || id == 5 || id == 14) {
			if (flag(kSwappedSpider))
				return id == 5 && !flag(kTookRadio) ? 5 : 0;
			if (_npcFrame < 221)
				return id == 14 ? 0 : 2;
			return _npcFrame >= 264 && _npcFrame < 351 && id == 14 ? 2 : 0;
		}
		break;
	case kTemple:
		if (id == 15)
			id = 5;
		if (id != 3 && id != 4 && (id >= 10) != (flag(kUpperPlatform) != 0))
			return 0;
		break;
	case kStatueHead:
		if (flag(kRaisedCatwalk) ? (id >= 4 && id <= 7) : id == 12)
			return 0;
		break;
	case kBallRoom:
		if (id == 7 || id == 8)
			return flag(kPlacedMarbles) ? (id == 7 ? 2 : 6) : 0;
		if ((id == 2 || id == 6) && flag(kPlacedMarbles))
			return 0;
		if ((id == 4 || id == 5) && !flag(kUsedBall))
			return 0;
		break;
	case kStatueMouth:
		if (id == 4 && flag(kTookWhip))
			return 0;
		break;
	default: break;
	}
	return hotspot(id) ? id : 0;
}

void RunawayEngine::walkToChapterThreeHotspot(byte id, uint action, int approach) {
	const Hotspot &spot = *hotspot(id);
	Common::Point lookAt = spot.lookAt;
	byte facing = runawayFacingTo(spot.approach, spot.lookAt);
	switch (_room->id) {
	case kTemple:
		walkToTempleHotspot(id, action, approach);
		return;
	case kHummers:
		if (action == 301) {
			// Brian refuses to go any farther along the path.
			if (_position.x < 1085)
				walk(Common::Point(1085, MAX<int>(421, _mouse.y - kRunawayViewportTop)), 0xff, true);
			else
				walk(_position, 4, true);
			return;
		}
		if (action == 303 && flag(kChallenged) && !flag(kErasedMemory))
			approach = 0;
		if (id == 4 || id == 5) {
			facing = 0;
			if (flag(kSearchedCrates))
				approach = 0;
		}
		break;
	case kCrypt:
		if ((action == 306 && !flag(kMetOConnor)) || (action == 307 && flag(kSawGod)) ||
				(action == 308 && flag(kSawGod) && flag(kTriedGod) < 3))
			approach = 0;
		break;
	case kBallRoom:
		if (id == 2 && flag(kCubeOpen))
			lookAt = Common::Point(615, 395);
		facing = 7;
		break;
	case kStatueMouth:
		if (action == 304 && flag(kVisitedGallery)) {
			approach = 1;
			facing = 1;
		}
		if ((action == 306 && (flag(kLiftedHat) || flag(kCaughtSpider))) ||
				(action == 307 && flag(kSawWhip)) || (action == 309 && flag(kSawLeatherBag)))
			approach = 0;
		if (id == 1 || id == 3 || id == 4)
			facing = 7;
		break;
	default:
		break;
	}

	if (approach == 3)
		walk(spot.approach, 0xff, true, false);
	else if (approach == 1)
		walk(spot.approach, facing, true);
	else
		walk(_position, approach < 0 ? 0xff : runawayFacingTo(_position, lookAt), true);
}

const char *RunawayEngine::chapterThreeItemCaption(byte id) const {
	if (_room->id == kTemple && id == 4 && _selected == kDuctTape) {
		if (flag(kCameraLoop))
			return "STRENGTHEN THE ATTACHMENT BETWEEN THE CAMERAS";
		if (flag(kPlannedLoop))
			return "ATTACH BOTH CAMERAS TO EACH OTHER WITH DUCT TAPE";
	}
	if (_room->id == kStatueMouth && id == 3 && _selected == kStrongBag && flag(kLiftedHat) && !flag(kCaughtSpider))
		return "PUT THE SPIDER UNDER THE HAT INTO THE BAG";
	return nullptr;
}

const char *RunawayEngine::chapterThreeCaption(byte id, bool use) const {
	switch (_room->id) {
	case kColiseum:
		if ((id == 3 || id == 4) && use)
			return flag(kCallSoldier) ? "CALL THE SOLDIER" : "SPEAK WITH THE SOLDIER";
		if (id == 6 && !use && flag(kLookAtSpiders))
			return "LOOK AT SPIDERS";
		if (id == 7 && flag(kSawCrate)) {
			if (!flag(kSwappedSpider))
				return use ? "GET GLOVES" : "LOOK AT GLOVES";
			return use ? "GET UNIFORM" : "LOOK AT UNIFORM";
		}
		if (id == 10 || id == 11)
			return use ? "PEEK THROUGH SLOT" : id == 10 ? "LOOK HIGHER UP" : "LOOK LOWER DOWN";
		if (id == 12 || id == 13)
			return use ? "RETURN TO THE GALLERY" : "LOOK TOWARDS THE GALLERY";
		break;
	case kTemple:
		if (!use)
			break;
		if (id == 3 && flag(kUpperPlatform))
			return "CLIMB DOWN #";
		if (id == 4 && flag(kCameraLoop))
			return "SEPARATE CAMERAS";
		if (id == 5 && flag(kOpenedBriefcase))
			return "CLOSE #";
		if (id == 7 && (flag(kUsedComputer) || flag(kTriedGlove)))
			return "READ SIMON'S FILES";
		if (id == 8 && flag(kTookBag))
			return _templeActions.table == 2 ? "GET BOTTLES OF PAINT" : "GET ANOTHER BAG";
		if (id == 9 && flag(kTookCamera))
			return _templeActions.boxes == 1 ? "GRAB PACKAGING MATERIAL" : "GET INSIDE OF A BOX";
		if (id == 10 && !flag(kTookTape))
			return "GET DUCT TAPE";
		break;
	case kHummers:
		if ((id == 4 || id == 5) && use && flag(kSearchedCrates))
			return _templeActions.crates ? "STACK BOXES" : "HIDE INSIDE OF A BOX";
		break;
	case kStatueHead:
		if (id == 3 && !use)
			return "LOOK DOWN";
		if ((id == 10 || id == 11) && use)
			return flag(kClimbEarring) ? "CLIMB TO THE EARRING" : "SWING ON THE EARRING";
		if (id == 7 && flag(kSawCrown))
			return use ? "CLIMB TO THE CROWN" : "LOOK AT CROWN";
		if ((id == 8 || id == 9) && flag(kSawEar))
			return use ? "CLIMB TO THE EAR-HORN" : "LOOK AT EAR-HORN";
		break;
	case kCrypt:
		if (id == 2 && use && flag(kMetSoldiers) && flag(kVisitedColiseum))
			return "GO TO THE TIKI TEMPLE";
		if (id == 4 && flag(kSawGod))
			return use ? "WORSHIP THE POULTRY GOD" : "LOOK AT POULTRY GOD";
		if ((id == 6 || id == 7) && use && _templeActions.symbols == 2)
			return "CALL THE ELEVATOR";
		break;
	case kBallRoom:
		if (id == 2 && use && flag(kCubeOpen) && flag(kPlacedMarbles))
			return "PUT HAND IN #";
		if (id == 3 && use && _templeActions.slot == 2)
			return "TOUCH SLOT";
		if ((id == 4 || id == 5) && has(kAmoebaChart))
			return id == 4 ? (use ? "PUT HAND IN POINT A" : "LOOK AT POINT A") : (use ? "PUT HAND IN POINT B" : "LOOK AT POINT B");
		break;
	case kStatueMouth:
		if (!use)
			break;
		if (id == 2 && flag(kVisitedGallery) && flag(kVisitedColiseum))
			return "GO TO THE TIKI TEMPLE";
		if (id == 3 && flag(kLiftedHat) && !flag(kCaughtSpider))
			return "TAKE THE TARANTULA OUT OF THE HAT";
		if (id == 5 && flag(kTookStenchazol))
			return "LOOK AROUND IN THE LEATHER BAG";
		if (id == 8 && flag(kSawArm))
			return "ARM WRESTLE WITH THE GUY HOLDING THE LARGE BALL";
		break;
	default: break;
	}
	return nullptr;
}

const char *RunawayEngine::chapterThreeItem(byte id) const {
	static const char *const names[] = {
		"", "CATALYZING GLOVE", "CARD", "NEURALIZER", "SUNGLASSES", "MARBLES", "ENVELOPE", "RING",
		"SOCKET CAM", "DUCT TAPE", "AMOEBA CHART", "WALKIE-TALKIE", "WHIP", "BOTTLE OF STENCHAZOL",
		"GLOVE", "ADELINA", "ULTRA-STRONG BAG", "PROBES"
	};
	if (id == kNeuralizer && flag(kExaminedNeuralizer))
		return "MARBLE CARRYING CASE";
	return id < ARRAYSIZE(names) ? names[id] : "";
}

uint RunawayEngine::chapterThreeFrame(byte id) const {
	if (id == kEnvelope && flag(kOpenedEnvelope))
		return 17;
	if (id == kStrongBag && flag(kSwappedSpider))
		return 18;
	if (id == kProbes && flag(kUnlockedPlatform))
		return 19;
	return id - 1;
}

void RunawayEngine::inspectChapterThree(Item item) {
	showItem(item);
	switch (item) {
	case kCatalyzingGlove:
		if (!flag(kTriedGlove))
			sayGlobal(200, randomVariant(2));
		else
			sayGlobal(200, randomVariant(5) ? 1 + randomVariant(2) : 0);
		break;
	case kCard:
		sayGlobal(201, flag(kUsedCard) ? randomVariant(2) : 0);
		break;
	case kNeuralizer:
		if (!flag(kErasedMemory))
			sayGlobal(202);
		else if (!flag(kPlacedMarbles))
			sayGlobal(202, 1);
		else if (!flag(kExaminedNeuralizer)) {
			sayGlobal(202, 2);
			setFlag(kExaminedNeuralizer);
		} else {
			sayGlobal(202, 3);
		}
		break;
	case kSunglasses:
		sayGlobal(203, !flag(kErasedMemory) ? 0 : has(kAmoebaChart) ? 2 : 1);
		break;
	case kEnvelope:
		if (!flag(kOpenedEnvelope)) {
			sayGlobal(205);
			hideItem(false);
			effect(145);
			delay(2000);
			changeFlag(kOpenedEnvelope);
			showItem(kRing, 3);
			sayGlobal(205, 1);
			hideItem(false);
			replyGlobal(205, 3, 12);
			delay(2000);
			replyGlobal(205, 4, 24);
			showItem(kEnvelope, 2);
			sayGlobal(205, 6);
			hideItem(false);
			movie(47);
			sayGlobal(205, 8);
			return;
		}
		sayGlobal(205, 9);
		break;
	case kRing: sayGlobal(206, flag(kOpenedBriefcase)); break;
	case kSocketCam: sayGlobal(207, randomVariant(2)); break;
	case kDuctTape: sayGlobal(208, flag(kCameraLoop) ? randomVariant(2) : 0); break;
	case kAmoebaChart: sayGlobal(209, !flag(kCoveVisits) && randomVariant(10) >= 7); break;
	case kWhip: sayGlobal(211, randomVariant(2)); break;
	case kStenchazol:
		sayGlobal(212, flag(kOpenedStenchazol) ? 1 + randomVariant(2) : flag(kDroveOffSoldiers) ? 3 : 0);
		break;
	case kWorkGlove: sayGlobal(213, randomVariant(2)); break;
	case kAdelina: sayGlobal(214, randomVariant(3)); break;
	case kStrongBag: sayGlobal(215, flag(kSwappedSpider) + randomVariant(2)); break;
	case kProbes:
		if (!flag(kUnlockedPlatform)) {
			sayGlobal(218, randomVariant(2));
		} else {
			sayGlobal(218, flag(kExaminedProbes) ? randomVariant(3) : 2);
			setFlag(kExaminedProbes);
		}
		break;
	default:
		sayGlobal(199 + item);
		break;
	}
	hideItem(false);
}

void RunawayEngine::combineChapterThree(Item first, Item second) {
	if ((first == kStenchazol && second == kProbes) || (first == kProbes && second == kStenchazol)) {
		if (flag(kOpenedStenchazol)) {
			sayGlobal(29);
			return;
		}
		showItem(kStenchazol);
		sayGlobal(216);
		if (!flag(kDroveOffSoldiers)) {
			delay(1000);
			sayGlobal(216, 1);
		}
		hideItem(false);
		effect(146);
		delay(1000);
		sayGlobal(216, 2);
		effect(147);
		delay(500);
		showItem(kStenchazol, 1);
		sayGlobal(216, 3);
		hideItem(false);
		setFlag(kOpenedStenchazol);
	} else {
		refuseItem();
	}
}

void RunawayEngine::beginChapterThreeDialogue() {
	if (_room->id == kOConnor) {
		const bool met = flag(kMetOConnor);
		enableQuestion(40, !flag(kChallenged));
		enableQuestion(41, flag(kErasedMemory));
		enableQuestion(42, met && !flag(kChallenged));
		enableQuestion(43, flag(kErasedMemory));
		enableQuestion(44, !flag(kChallenged) || flag(kErasedMemory));
		enableQuestion(45, flag(kChallenged) && !flag(kErasedMemory));
		enableQuestion(46, !flag(kChallenged) || flag(kErasedMemory));
	} else if (_room->id == kBallRoom) {
		// In addition to the cove, the glove offers two random destinations and one rescue attempt.
		static const byte places[] = {0, 2, 12, 13, 15, 23};
		const uint first = randomVariant(ARRAYSIZE(places));
		enableQuestion(places[first]);
		enableQuestion(places[(first + 1 + randomVariant(ARRAYSIZE(places) - 1)) % ARRAYSIZE(places)]);
		enableQuestion(flag(kVisitedColiseum) && randomVariant(2) ? 10 : 3);
	} else if (_room->id == kCove) {
		if (flag(kCoveVisits) >= 2)
			enableQuestion(flag(kAskedDemon) ? 58 : 56);
		enableQuestion(63, !flag(kGotProbes));
	}
}

void RunawayEngine::chooseChapterThreeTopic(const Topic &topic) {
	switch (_room->id) {
	case kOConnor: talkToOConnor(topic); break;
	case kBallRoom: chooseDestination(topic); break;
	case kCove: talkAtCove(topic); break;
	default: break;
	}
}

void RunawayEngine::chapterThreeCues(uint first, uint last) {
	static const FootstepCue steps[] = {
		{kArrival, 12, 7, 428, 0, {6, 16, 26, 36, 46, 56}},
		{kArrival, 12, 7, 480, 1000, {69, 77}},
		{kColiseum, 31, 1, 470, 0, {19, 26, 32, 38, 44}},
		{kColiseum, 35, 1, 470, 0, {9, 16, 23, 28, 34, 40, 46, 52, 58, 65}},
		{kTemple, 12, 1, 340, 0, {5, 11, 16, 21, 26, 31, 36, 42, 47, 53, 60}},
		{kTemple, 14, 1, 340, 0, {4, 9, 14, 19, 24, 29, 34, 39, 44, 50, 53}},
		{kTemple, 16, 12, 909, 0, {6, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66, 72, 78, 84, 90, 96}},
		{kTemple, 18, 12, 909, 0, {11, 17, 23, 30, 34, 40}},
		{kTemple, 18, 9, 909, 0, {52, 54}},
		{kTemple, 20, 12, 909, 0, {6, 12, 16}},
		{kTemple, 32, 12, 677, 0, {6, 12, 22, 37, 46, 55, 60, 65, 146, 159, 168, 180, 185, 197, 210, 216}},
		{kStatueHead, 5, 1, 463, 100, {7, 14, 24, 29, 41, 47}},
		{kStatueHead, 7, 1, 463, 800, {5, 10, 13}},
		{kStatueHead, 7, 12, 463, 100, {30, 33}},
		{kBallRoom, 15, 1, 739, 0, {155, 210}},
		{kStatueMouth, 15, 1, 329, 0, {17, 26, 36, 44, 48, 54}},
		{kStatueMouth, 23, 1, 329, 0, {7, 8, 17, 24, 32, 43, 44}},
		{kStatueMouth, 25, 1, 1250, 200, {10, 24, 40}},
		{kOpening, 4, 1, 512, 100, {7, 13, 22, 29, 38, 45, 52, 58}},
		{kOpening, 6, 1, 512, 100, {7, 12, 19, 27, 35, 43, 50}},
		{kOpening, 8, 1, 512, 100, {7, 14, 23}},
		{kOpening, 10, 1, 512, 100, {5, 14, 19, 25}},
		{kOpening, 12, 1, 512, 100, {44, 124, 128}},
		{kOpening, 16, 1, 512, 100, {9, 15, 26, 31}},
		{kEscape, 6, 1, 282, 0, {0, 10, 20, 30, 39, 146, 157, 167, 172}}
	};
	playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{kEscape, 6, 60, 142, 1}, {kArrival, 5, 45, 25, 1},
		{kTemple, 18, 44, 30, 1}, {kTemple, 24, 19, 40, 1},
		{kTemple, 32, 100, 36, 1}, {kTemple, 32, 121, 37, 1}, {kTemple, 32, 230, 39, 1},
		{kTemple, 38, 10, 33, 1}, {kTemple, 38, 18, 31, 1}, {kTemple, 38, 41, 32, 1},
		{kTemple, 38, 65, 33, 1}, {kTemple, 38, 79, 34, 1}, {kTemple, 38, 103, 38, 1},
		{kTemple, 46, 14, 58, 1},
		{kOConnor, 5, 38, 93, 1}, {kOConnor, 5, 87, 86, 1}, {kOConnor, 5, 100, 87, 1},
		{kBallRoom, 15, 156, 61, 1}, {kBallRoom, 15, 166, 61, 1}, {kBallRoom, 15, 182, 60, 1},
		{kBallRoom, 15, 186, 60, 1}, {kBallRoom, 15, 191, 60, 1},
		{kBallRoom, 17, 18, 57, 1}, {kBallRoom, 17, 32, 57, 1}, {kBallRoom, 17, 50, 57, 1},
		{kBallRoom, 21, 10, 62, 1}, {kBallRoom, 21, 44, 63, 1},
		{kBallRoom, 25, 20, 66, 1}, {kBallRoom, 25, 68, 67, 1}, {kBallRoom, 25, 83, 69, 1},
		{kBallRoom, 25, 95, 70, 1}, {kBallRoom, 25, 127, 66, 1},
		{kBallRoom, 27, 1, 65, 1}, {kBallRoom, 27, 33, 67, 1},
		{kBallRoom, 31, 2, 65, 1}, {kBallRoom, 31, 5, 67, 1},
		{kStatueMouth, 13, 9, 72, 1},
		{kCove, 7, 19, 66, 1}, {kCove, 7, 121, 66, 1}, {kCove, 17, 10, 71, 1},
		{kCove, 21, 124, 66, 1}, {kCove, 21, 154, 67, 1}
	};
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
	if (_room->id == kColiseum) {
		if (_animation == 31 && last >= 20)
			_camera.y = 271 - (last - 20) * 170 / 29;
		if (_animation == 19) {
			tarantulaFootsteps(first, last);
			if (last >= 46 && last <= 143)
				_camera.y = 101 + MIN<uint>(last - 46, 65) * 148 / 65;
		}
	}
	if (_room->id == kBallRoom && _animation == 27 && !first)
		_overlayFrame = 39;
	if (_room->id == kOConnor && _animation == 3)
		oConnorCues(first, last);
	if (_room->id == kTemple) {
		if (_animation == 14 && flag(kCubeOpen) && first <= 24 && last >= 24) {
			_overlayFrame = 1;
			_audio.playEffect(50);
		}
		if (_animation == 32) {
			if (first <= 109 && last >= 109)
				_overlay = 1;
			if (first <= 241 && last >= 241)
				_overlay = 2;
		}
	}
}

// Keep the last pose through dialogue, including transitions played backwards.
void RunawayEngine::finishChapterThreeAnimation() {
	switch (_room->id) {
	case kColiseum:
		if (_animation == 19 && (_animationLast == 264 || _animationLast == 219)) {
			_npcFrame = _animationLast == 264 ? 264 : 191;
			_npcDirection = _animationLast == 219 ? -1 : 1;
		} else if (_animation == 35) {
			if (_animationLast == 66 && !_reverseAnimation) {
				_overlayFrame = 116;
				_npcFrame = 67;
			} else {
				_overlayFrame = _animationLast;
			}
		} else if (_animation == 37) {
			_npcFrame = _animationLast == 78 ? 67 : 92;
		}
		break;
	case kOConnor:
		if (_animation == 3 && _animationLast == 124)
			_npcFrame = 124;
		break;
	case kArrival:
		if (_animation == 5)
			_npcFrame = _animationLast;
		else
			_overlayFrame = _animationLast;
		break;
	case kCove:
		if (_animation == 9) {
			_npcFrame = 128;
		} else if (_animation == 11) {
			_npcFrame = _animationLast == 35 ? 35 : 0;
			_npcDirection = 1;
		}
		break;
	case kEscape:
		if (_animation == 4)
			_npcFrame = _animationLast == 57 ? 10 : _animationLast;
		else
			_overlayFrame = _animationLast == 117 ? 106 : _animationLast;
		break;
	default:
		break;
	}
}

bool RunawayEngine::playChapterThreeMovie(uint number) {
#ifdef USE_BINK
	_audio.stopRoomSound();
	bool result;
	{
		Cutscene scene(*this);
		result = scene.chapterThreeMovie(number) || scene.skipped();
		if (number == 504)
			_gloveSound.stop();
	}
	_audio.roomSound();
	return result;
#else
	return false;
#endif
}

#ifdef USE_BINK

bool RunawayEngine::Cutscene::chapterThreeMovie(uint number) {
	_scene = _vm.speechRoom();
	_musicBank = "RESOURCE.M03";
	_effectsBank = "RESOURCE.S03";
	switch (number) {
	case 370: case 371: case 372: case 373: case 374: case 375: {
		if (number == 370 && !_vm.playTitle(_vm._graphics[14], false))
			return true;
		if (!openColonelMovie())
			return false;
		switch (number) {
		case 370: return closeUp(78, 1, 0) && play(1, _vm._npcHold);
		case 371: return closeUp(39, 12, 1);
		case 372:
			if (!play(39, 39))
				return false;
			say(32, 12);
			return closeUp(39, 33, 1) && play(40, 78) && closeUp(78, 34, 0);
		case 373:
			if (!closeUp(78, 42, 0))
				return false;
			wait(725);
			return closeUp(78, 43, 0);
		case 374: return closeUp(78, 50, 0);
		default: return play(79, 151) && closeUp(151, 53, 2);
		}
	}
	case 41: {
		Cue cues[3];
		uint count = 0;
		cues[count++] = {2, 4401, 12};
		if (_vm.restoredContentEnabled())
			cues[count++] = {482, 4408, 12}; // The display changes to CARD ACTIVATED.
		cues[count++] = {521, 4402, 12};
		return openMovie("G41.001") && play(1, 608, cues, count) &&
			openMovie("G41.002") && play(1, 240);
	}
	case 413: {
		const Cue cues[] = {{168, (uint16)(902 + _vm.randomVariant(2)), 12}};
		return openMovie("G41.003") && play(1, 240, cues, ARRAYSIZE(cues));
	}
	case 421: case 422:
		return openMovie(number == 421 ? "G42.001" : "G42.002") && play(1, 413);
	case 43: {
		static const Face faces[] = {{Common::Rect(690, 186, 948, 419), {}, 18}};
		_poses = faces;
		_scene = kHummers;
		music(15, 128);
		return openMovie("G43.001") && openFaces("G43.000", 64) && play(1, 197) && closeUp(197, 2006, 0);
	}
	case 44: {
		static const Cue cues[] = {{41, 9000, 29}, {131, 9001, 29}};
		return openMovie("G44.001") && play(1, 486, cues, ARRAYSIZE(cues));
	}
	case 451: {
		static const Cue cues[] = {{396, 4801, 12}};
		return openMovie("G45.001") && play(1, 429, cues, ARRAYSIZE(cues));
	}
	case 452: {
		const uint frame = _vm.flag(kVisitedHead) ? 2 : 1;
		if (!openMovie("G45.002") || !play(frame, frame))
			return false;
		const bool repeat = frame == 1 && _vm.flag(kTriedPlatform) && _vm.randomVariant(100) >= 30;
		say(2700 + (frame == 2 ? 2 : repeat));
		return !_skipped;
	}
	case 46: {
		static const Face faces[] = {
			{Common::Rect(474, 279, 494, 303), {}, 12},
			{Common::Rect(276, 277, 312, 309), Common::Rect(285, 266, 308, 274), 41}
		};
		_poses = faces;
		static const Cue start[] = {{146, 0, 41}, {718, 3, 41}};
		static const Cue end[] = {{1126, 12, 41}, {1126, 13, 12}};
		if (!openMovie("G46.001") || !openFaces("G46.000", 11) || !play(1, 1082, start, ARRAYSIZE(start)))
			return false;
		for (uint i = 4; i <= 11; ++i) {
			if (!closeUp(1082, i, i == 11 || i % 2 == 0 ? 1 : 0))
				return false;
		}
		return play(1093, 1478, end, ARRAYSIZE(end));
	}
	case 47: {
		_scene = 0;
		static const Cue cues[] = {{289, 2057, 24}};
		music(11, 128);
		return openMovie("G47.001") && play(1, 448, cues, ARRAYSIZE(cues));
	}
	case 481:
		return openMovie("G48.001") && play(1, 186);
	case 482: case 483:
		return openMovie(number == 482 ? "G48.002" : "G48.003") && play(1, 104);
	case 49: {
		static const Cue cues[] = {{26, 1102, 12}, {121, 1103, 12}};
		return openMovie("G49.001") && play(1, 151, cues, ARRAYSIZE(cues));
	}
	case 50:
		ambient(64, 64);
		if (!openMovie("G50.001") || !play(1, 101))
			return false;
		if (!_vm.flag(kUsedBall) && !_vm.has(kAmoebaChart))
			effect(68, 204);
		if (!_vm.flag(kUsedBall) && (!openMovie("G50.003") || !play(1, 66)))
			return false;
		if (_vm.has(kAmoebaChart)) {
			_vm._gloveMovie.reset(new Video::BinkDecoder());
			if (!_vm.openMovie(*_vm._gloveMovie, "DATAVG50.002") ||
					_vm._gloveMovie->getWidth() != _screen.w || _vm._gloveMovie->getHeight() != kRunawayViewportHeight)
				return false;
			_vm._gloveMovie->start();
			if (!_vm.flag(kUsedBall))
				_audio.play(_effectsBank, 68, Audio::Mixer::kSFXSoundType, _vm._gloveSound, 204, true);
			return true;
		}
		if (_vm.flag(kUsedBall) && (!openMovie("G50.002") || !play(1, 40)))
			return false;
		return openMovie("G50.004") && play(1, 43);
	case 504:
		_vm._gloveMovie.reset();
		_vm._gloveFrame = nullptr;
		return openMovie("G50.004") && play(1, 43);
	case 51: {
		_scene = 0;
		static const Cue cues[] = {{3, 2316, 28}};
		return openMovie("G51.001") && play(1, 248, cues, ARRAYSIZE(cues));
	}
	case 52:
		return openMovie("G52.001") && play(1, 248);
	case 53: {
		_scene = kOpening;
		static const Cue cues[] = {{161, 408, 28}};
		return openMovie("G53.001") && play(1, 279, cues, ARRAYSIZE(cues));
	}
	case 54: {
		_scene = 0;
		static const Cue cues[] = {{1, 2328, 36}, {118, 2351, 28}, {349, 2327, 28}};
		return openMovie("G54.001") && play(1, 355, cues, ARRAYSIZE(cues));
	}
	case 55: {
		static const Face faces[] = {
			{Common::Rect(390, 194, 436, 244), {}, 36},
			{Common::Rect(562, 193, 598, 250), {}, 28}
		};
		_poses = faces;
		static const Cue first[] = {{12, 5018, 36}, {13, 5019, 28}, {141, 5020, 12}, {336, 5025, 28}};
		static const Cue second[] = {{1, 5026, 12}};
		static const Cue last[] = {
			{186, 5027, 12}, {216, 5028, 29}, {384, 5029, 12}, {453, 5030, 12}, {731, 5031, 12},
			{887, 5035, 12}, {931, 5036, 29}, {985, 5037, 12}, {1057, 5038, 45}
		};
		if (!openMovie("G55A.001") || !openFaces("G55A.000", 10) ||
				!closeUp(1, 5015, 0) || !closeUp(1, 5016, 1) || !play(11, 11))
			return false;
		say(5017, 18);
		if (!play(12, 494, first, ARRAYSIZE(first)) || !openMovie("G55B.001") || !play(1, 40, second, ARRAYSIZE(second)))
			return false;
		static const Face escape[] = {{Common::Rect(390, 135, 606, 380), Common::Rect(397, 150, 594, 197), 12}};
		_poses = escape;
		return openMovie("G55C.001") && openFaces("G55C.000") && play(1, 1120, last, ARRAYSIZE(last)) &&
			closeUp(1120, 5039, 0) && play(1185, 1239);
	}
	default:
		return false;
	}
}

#endif

} // End of namespace Runaway2
} // End of namespace Hollywood
