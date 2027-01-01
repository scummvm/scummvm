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

#include "common/system.h"

namespace Hollywood {
namespace Runaway2 {

class Scene3090 final : public RunawayScene {
public:
	bool loadExtraGraphics(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"HUMMER", {520, 550}, {520, 550}, 301, 302, 0, 0, 1, 2, "BORROW THE #"},
	{"PALM TREE", {1290, 464}, {1300, 415}, 303, 304, -1, 0, 1, 2, "CLIMB UP THE #"},
	{"O'CONNOR", {564, 575}, {430, 550}, 305, 306, 0, 1, 1, 3, nullptr},
	{"BEACH", {1090, 395}, {200, 0}, 307, 309, 0, 3, 4, 4, nullptr},
	{"HIGHWAY", {1590, 680}, {1600, 700}, 308, 310, 0, 3, 4, 4, nullptr},
	{"BOOK", {370, 568}, {335, 560}, 311, 312, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kCigarHolder, 2, 315, nullptr}, // Collect palm sap in the cigar holder.
	{kLittleDemon, 3, 322, "GIVE # TO @"}, // Give O'Connor Little Demon.
	{kMetalDetector, 3, 321, nullptr}, // Use the metal detector on O'Connor.
	{kChalkboard, 3, 317, "GIVE # TO @"}, // Give O'Connor the chalkboard.
	{kAolani, 3, 319, "GIVE # TO @"}, // Give Aolani to O'Connor.
	{kBeerBottle, 3, 316, "GIVE # TO @"}, // Give O'Connor the beer bottle.
	{kRope, 3, 313, "GIVE # TO @"}, // Give O'Connor the rope.
	{kToolBox, 3, 320, "GIVE # TO @"}, // Give O'Connor the toolbox.
	{kChalk, 3, 317, "GIVE # TO @"}, // Give O'Connor the chalk.
	{kCoordinates, 3, 318, "GIVE # TO @"}, // Give O'Connor the coordinates.
	{kGPS, 3, 318, "GIVE # TO @"}, // Give O'Connor the GPS.
	{kPignonPhoto, 6, 314, "PUT # IN THE BOOK"}, // Put Pignon's photo in the manual.
	{kSouvenir, 6, 314, "PUT # IN THE BOOK"}, // Put the souvenir photo in the manual.
	{kDoctoredPhoto, 6, 314, "PUT # IN THE BOOK"} // Put the doctored photo in the manual.
};

const Response kResponses[] = {
	{307, 7}, // Look towards the beach.
	{316, 15}, // Give O'Connor the beer bottle.
	{317, 16}, // Offer O'Connor the chalkboard or chalk.
	{318, 17}, // Offer O'Connor the coordinates or GPS.
	{320, 19}, // Give O'Connor the toolbox.
	{321, 20}, // Use the metal detector on O'Connor.
	{322, 21} // Give O'Connor Little Demon.
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, true, true},
	{0, 1, 13, 11, 11, false, true},
	{0, 2, 11, 12, 12, true, true},
	{0, 3, 21, 13, 13, false, true},
	{0, 4, 12, 14, 14, false, true},
	{0, 5, 0, 15, 15, false, true},
	{0, 6, 0, 19, 16, false, true},
	{0, 7, 0, 21, 21, false, true},
	{0, 8, 0, 27, 27, false, true},
	{0, 9, 255, 28, 28, true, false},
	{10, 0, 10, 35, 35, true, true},
	{10, 1, 10, 36, 36, true, true},
	{11, 0, 11, 37, 37, true, true},
	{11, 1, 21, 38, 38, true, true},
	{12, 0, 255, 45, 45, true, true},
	{12, 1, 255, 46, 46, true, true},
	{12, 2, 255, 48, 48, true, true},
	{13, 0, 13, 55, 55, true, true},
	{13, 1, 13, 56, 56, true, true},
	{21, 0, 21, 60, 60, true, true},
	{21, 1, 21, 62, 62, true, true},
	{21, 2, 21, 63, 63, true, true},
	{21, 3, 21, 65, 65, false, true},
	{21, 4, 21, 68, 68, false, true},
	{21, 5, 0, 66, 66, true, false}
};

void climbPalm(RunawayEngine &vm) {
	vm.animate(7, 189, 216);
	vm.setPosition(564, 575, 1);
	vm.panTo(576, 0, 900);
	vm.animate(23, 0, 76);
	vm.changeFlag(kSoldierInTree);
	vm.panTo(52, 0, 900);
	vm.setRoomTimer(30000 + 1000 * vm.randomVariant(15));
}

void resumeReading(RunawayEngine &vm) {
	vm.animate(7, 175, 188);
	vm.animate(7, 140, 126);
}

void returnFromPalm(RunawayEngine &vm, bool usedHummer) {
	const Common::Point pos = usedHummer ? Common::Point(773, 462) : vm.position();
	vm.approach(pos.x, pos.y, runawayFacingTo(pos, kHotspots[2].lookAt));
	vm.moveHead(RunawayHeadMovement::kUp, 4);
	if (usedHummer)
		vm.say(2, 9);
	else
		vm.say(30, vm.randomVariant(3));
	vm.delay(1000);
	if (pos != kHotspots[3].approach)
		vm.say(30, 3 + vm.randomVariant(3));
	vm.approach(564, 575, 1);
	vm.panTo(52, 0, 900);
	vm.animate(7, 220, 335);
	vm.changeFlag(kSoldierInTree, 0);
	vm.setPosition(564, 575, 5);
	if (usedHummer) {
		vm.say(2, 10);
		vm.reply(2, 11, 18);
		vm.say(2, 12);
	} else {
		vm.reply(12, 7 + vm.randomVariant(3), 18);
		vm.say(12, 10 + vm.randomVariant(2));
		vm.reply(90, 28, 18);
	}
	resumeReading(vm);
}

void useHummer(RunawayEngine &vm) {
	if (vm.flag(kBrokeBoard)) {
		vm.say(2, 5 + vm.randomVariant(2));
	} else if (!vm.flag(kSoldierInTree)) {
		vm.say(2, vm.randomVariant(2));
	} else if (!vm.flag(kCableOnBoard)) {
		vm.say(2, 2);
	} else {
		vm.say(2, 3);
		vm.approach(520, 550, 7);
		vm.animate(15, 0, 36);
		vm.movie(28);
		vm.animate(17, 0, 37);
		vm.setPosition(520, 550, 3);
		vm.say(2, 4);
		vm.approach(773, 462, 5);
		vm.animate(19, 0, 52);
		vm.receive(kSteelCable, 2, 8);
		vm.changeFlag(kCableOnBoard, 0);
		vm.changeFlag(kBrokeBoard);
		returnFromPalm(vm, true);
	}
}

void speakToSoldier(RunawayEngine &vm) {
	vm.animate(7, 128, 164);
	if (!vm.flag(kMetBeachSoldier)) {
		for (uint i = 0; i < 4; ++i) {
			vm.say(80, i);
			vm.reply(90, i, 18);
		}
		vm.say(80, 4);
		vm.delay(1000);
		vm.setFlag(kMetBeachSoldier);
	}
	vm.say(80, 5);
	vm.reply(90, 5, 18);
	vm.converse();
}

} // End of anonymous namespace

static const Scene3090 kBeachHummerScene;

const Room kScene3090 = {
	kBeachHummer, 1600, 700, 29, {0, 0, 576, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	nullptr, 0, 101, 80, kBeachHummerScene
};

bool Scene3090::loadExtraGraphics(RunawayEngine &vm) const {
	static const SceneGraphic professor[] = {
		{5, RoomGraphic::kAnimation}, {25, RoomGraphic::kAnimation}, {27, RoomGraphic::kAnimation}
	};

	static const SceneGraphic beachHummer[] = {
		{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
		{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
		{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation},
		{21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation}
	};

	if (vm._entry == 3092)
		return vm.loadBanks(professor, ARRAYSIZE(professor));
	return vm.loadBanks(beachHummer, ARRAYSIZE(beachHummer));
}

void Scene3090::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3092) {
		vm._position = Common::Point(450, 540);
		vm._facing = 7;
		vm.say(50);
		vm.reply(50, 1, 18);
		vm.animate(25, 10, 63, true);
		vm.say(50, 2);
		vm.animate(25, 64, 79, true);
		vm.reply(50, 6, 18);
		vm.reply(50, 3, 18);
		vm.animate(27, 10, 45, true);
		vm.say(50, 4);
		vm.animate(27, 46, 56);
		vm.movie(38);
		vm.goTo(7000);
		return;
	}
	vm._position = Common::Point(1090, 395);
	vm._facing = 4;
	if (vm.flag(kLostAolani) && !vm.flag(kRetrievedAolani)) {
		vm.approach(1080, 470, 4);
		vm.say(0, 1);
		vm.approach(370, 568, 1);
		vm.say(0, 2);
		vm.animate(7, 128, 164);
		vm.reply(0, 3, 18);
		vm.animate(11, 46, 0);
		vm.setPosition(370, 568, 1);
		vm.queueTake(kDoctoredPhoto);
		vm.animate(7, 374, 391);
		vm.panTo(576, 0, 3000);
		vm.animate(21, 5, 13);
		vm.animate(21, 14, 46, true);
		vm.say(0, 4);
		vm.say(0, 5);
		vm.receive(kAolani, 0, 6);
		vm.animate(21, 69, 90);
		vm.setPosition(1125, 483, 1);
		vm.approach(1125, 483, 5);
		vm.say(0, 7);
		vm.animate(7, 164, 164);
		vm.startWalk(564, 575, 7);
		vm.reply(0, 8, 18);
		vm.waitForWalk();
		vm.say(0, 9);
		for (uint i = 10; i <= 16; i += 2) {
			vm.reply(0, i, 18);
			if (i == 14)
				vm.effect(242);
			vm.say(0, i + 1);
		}
		resumeReading(vm);
		vm.approach(564, 599, 4);
		vm.say(0, 18);
		vm.changeFlag(kRetrievedAolani);
	} else if (vm.flag(kMetBeachSoldier)) {
		vm.approach(1083, 428, 4);
	} else {
		vm.approach(1080, 470, 5);
		vm.say(0);
		vm.approach(564, 575, 5);
		speakToSoldier(vm);
	}
}

void Scene3090::advance(RunawayEngine &vm) const {
	if (vm._entry == 3092)
		return;
	if (vm.flag(kSoldierInTree) && !vm._inventory && vm.canSaveGameStateCurrently()) {
		vm._roomTimer -= MIN<uint32>(80, vm._roomTimer);
		if (!vm._roomTimer)
			returnFromPalm(vm, false);
	}
	if (vm._animation == 7 || vm._npcFrame >= 128 || vm.flag(kSoldierInTree))
		return;

	// O'Connor reverses the two short gestures, but plays the page turns through.
	if (!vm._npcFrame) {
		const uint pick = vm.randomVariant(100);
		vm._npcFrame = pick < 25 ? 14 : pick < 40 ? 47 : pick < 50 ? 88 : pick < 60 ? 106 : 0;
		vm._npcDirection = 1;
		vm._npcHold = 0;
	} else if (vm._npcHold) {
		--vm._npcHold;
	} else if (vm._npcFrame == 105 || vm._npcFrame == 127 || (vm._npcDirection < 0 && (vm._npcFrame == 15 || vm._npcFrame == 47))) {
		vm._npcFrame = 0;
	} else {
		vm._npcFrame += vm._npcDirection;
		if (vm._npcFrame == 20 || vm._npcFrame == 53)
			vm._npcDirection = -1;
		if (vm._npcFrame == 53)
			vm._npcHold = 5 + vm.randomVariant(10);
		if (vm._npcFrame == 97 || vm._npcFrame == 118)
			vm._audio.playEffect(68 + vm.randomVariant(2));
	}
}

void Scene3090::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (vm._entry == 3092) {
		// O'Connor advances to frame 90 as Brian starts moving on frame 10.
		uint soldier = bank == 27 ? 80 + frame : bank == 25 ? frame : 0;
		if (!vm._animation && vm._npcSpeaking && (soldier == 0 || soldier == 79))
			soldier += mouth;
		vm.drawGraphic(5, soldier < 21);
		vm.drawGraphic(25, soldier);
		vm.drawGraphic(27, bank == 27 ? frame : !vm._npcSpeaking ? mouth : 0);
		return;
	}
	const bool away = vm.flag(kSoldierInTree) || bank == 23;
	if (vm.flag(kCableOnBoard) && bank == 17)
		vm.drawGraphic(19, 52);
	const uint pose = vm._animation == 7 ? frame : vm._npcFrame;
	vm.drawGraphic(5, away || (pose >= 143 && pose < 183) || (pose >= 189 && pose < 392) || pose >= 437);
	if (bank == 11 && vm.flag(kLostAolani)) {
		vm.drawGraphic(7, frame > 37 ? 164 : 373 - frame);
	} else if (vm._animation == 7) {
		vm.drawGraphic(7, frame);
	} else if (bank == 9) {
		vm.drawGraphic(7, frame < 468 ? frame : 468 + (vm._npcSpeaking ? mouth : 0));
	} else if (!away) {
		vm.drawGraphic(7, vm._npcFrame == 164 && vm._npcSpeaking ? 164 + mouth : vm._npcFrame);
	}
	if (bank == 23)
		vm.drawGraphic(23, frame);
	if (bank && bank != 7 && bank != 23)
		vm.drawGraphic(bank, bank == 21 && frame == 46 && !vm._npcSpeaking ? 46 + mouth : frame);
	else
		vm.drawBrian();
	if (vm.walkZone(vm._position) == 4)
		vm.drawGraphic(4);
}

uint Scene3090::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 7 || vm._animation == 9 || vm._animation == 23 || vm._animation == 25 || vm._animation == 27)
		return 80;
	return kAnimationFrameTime;
}

void Scene3090::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{25, 1, 359, 322, {17, 21, 30, 35}},
		{27, 1, 359, 322, {25, 32, 38}},
		{27, 1, 450, 540, {17, 21, 26, 30}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{7, 143, 240, 1}, {7, 419, 77, 1}, {7, 435, 77, 1},
		{7, 500, 67, 1},
		{13, 25, 241, 1}, {15, 22, 65, 1},
		{17, 1, 66, 1}, {19, 12, 76, 1}, {21, 9, 72, 1},
		{23, 5, 74, 2}, {23, 6, 73, 1}, {23, 6, 74, 2},
		{23, 12, 43, 4}, {23, 17, 74, 2}, {23, 26, 74, 2},
		{23, 29, 43, 4}, {23, 34, 74, 2}, {23, 48, 73, 1},
		{23, 54, 43, 4}, {23, 59, 74, 2}, {23, 75, 73, 1},
		{25, 49, 77, 1}, {27, 16, 78, 1}, {27, 17, 77, 1},
		{27, 49, 43, 1}, {27, 50, 65, 1}, {27, 54, 79, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene3090::reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const {
	if (vm._animation == 11) {
		if (first <= 19 && last >= 19)
			vm._audio.playEffect(70);
		if (first <= 4 && last >= 4)
			vm._audio.playEffect(71);
	}
}

void Scene3090::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 7) {
		switch (vm._animationLast) {
		case 126: vm._npcFrame = 0; break;
		case 335: case 512: vm._npcFrame = 164; break;
		default: vm._npcFrame = vm._animationLast; break;
		}
	}
}

int Scene3090::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y < 490 ? 335 + (p.y - 490) * 96 / 65 : 335 + (p.y - 490) * 3 / 10;
}

Common::U32String Scene3090::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 6 && vm.flag(kReadManual))
		return vm._strings.translate("WEAPONRY MANUAL");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene3090::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 7)
		return vm.flag(kSoldierInTree) ? 0 : 3;
	if ((id == 6 && !vm.flag(kSoldierInTree)) || (id == 3 && vm.flag(kSoldierInTree)))
		return 1;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene3090::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 4 || id == 5) && !vm.flag(kSoldierInTree);
}

const char *Scene3090::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && (id == 4 || id == 5))
		return "LOOK TOWARDS THE #";
	if (use && id == 6 && vm.flag(kSawPignon) == 1)
		return "TAKE A PHOTO OF THE SCIENTIST";
	return nullptr;
}

const char *Scene3090::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm._selected == kCigarHolder && vm.flag(kSawPalm))
		return "PUT SAP INTO THE CIGAR HOLDER";
	return nullptr;
}

bool Scene3090::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the Hummer.
		vm.say(1, vm.flag(kBrokeBoard) ? 2 : vm.randomVariant(2));
		break;
	case 302: // Borrow the Hummer.
		useHummer(vm);
		break;
	case 303: // Inspect the palm tree.
	case 304: // Climb the palm tree.
		if (!vm.flag(kSawPalm)) {
			vm.approach(1290, 464, 0);
			vm.say(3);
			vm.setFlag(kSawPalm);
		} else if (action == 303) {
			vm.say(3, vm.randomVariant(3));
		}
		if (action == 304)
			vm.say(4, vm.randomVariant(vm.flag(kGaveRope) ? 3 : 2));
		break;
	case 305: // Look at O'Connor.
		vm.say(5, vm.randomVariant(3));
		break;
	case 306: // Talk to O'Connor.
		speakToSoldier(vm);
		break;
	case 308: // Look towards the highway.
		vm.say(8, vm.randomVariant(2));
		break;
	case 309: // Return to the beach.
	case 310: // Go to the highway.
		if (vm.flag(kSoldierInTree))
			returnFromPalm(vm, false);
		if (action == 309)
			vm.approach(1090, 395, 0);
		else
			vm.approach(1590, 680, 3);
		vm.goTo(action == 309 ? 3159 : 3160);
		break;
	case 311: // Read the weaponry manual.
		// Brian swaps the photo while O'Connor is distracted by Aolani.
		if (!vm.flag(kReadManual))
			vm.say(10);
		else if (vm.restoredContentEnabled() && vm.flag(kRetrievedAolani))
			vm.say(10, 4);
		else if (vm.flag(kSawPignon))
			vm.say(10, vm.flag(kSawPignon) + vm.randomVariant(2));
		else
			vm.say(10, 2);
		vm.setFlag(kReadManual);
		break;
	case 312: // Take the manual or Pignon's photo.
		if (vm.flag(kSawPignon) == 1) {
			vm.say(11, 3);
			vm.approach(370, 568, 0);
			vm.say(11, 4);
			vm.animate(11, 0, 27);
			vm.receive(kPignonPhoto, 11, 5);
			vm.animate(11, 28, 46);
			vm.say(11, 6);
			vm.changeFlag(kSawPignon, 2);
		} else {
			vm.say(11, vm.randomVariant(2));
		}
		break;
	case 313: // Give O'Connor the rope.
		if (!vm.flag(kKnowsLumberjack)) {
			vm.say(12);
			break;
		}
		vm.say(12, 1);
		vm.approach(564, 575, 5);
		vm.say(12, 2);
		vm.animate(7, 128, 164);
		vm.animate(9, 437, 467);
		vm.animate(9, 468, 478, true);
		vm.reply(12, 3, 18);
		vm.animate(7, 479, 512);
		vm.setPosition(564, 575, 4);
		vm.say(12, 4);
		vm.setPosition(564, 575, 7);
		vm.say(12, 5);
		vm.reply(12, 6, 18);
		vm.queueTake(kRope);
		vm.changeFlag(kGaveRope);
		climbPalm(vm);
		break;
	case 314: // Put a photo in the manual.
		vm.say(13, vm.has(kDoctoredPhoto) ? 2 : vm.randomVariant(2));
		break;
	case 315: // Collect palm sap in the cigar holder.
		if (!vm.flag(kSawPalm)) {
			vm.sayGlobal(25);
		} else if (!vm.flag(kKnowsChalk)) {
			vm.sayGlobal(32, 1);
		} else if (vm.flag(kChalkMould) == 1 || vm.has(kChalk) || vm.flag(kGaveChalk)) {
			vm.sayGlobal(173, 5);
		} else {
			vm.say(14);
			vm.approach(1290, 464, 0);
			vm.animate(13, 0, 62);
			if (vm.flag(kChalkMould) == 2) {
				vm.say(14, 2);
				vm.makeChalk();
			} else {
				vm.changeFlag(kChalkMould, 1);
				vm.say(14, 1);
			}
		}
		break;
	case 319: // Give Aolani to O'Connor.
		vm.say(18, vm.flag(kAskedHut) == 2);
		break;
	default: return false;
	}
	return true;
}

void Scene3090::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(10, !vm.flag(kKnowsLumberjack) && !vm.flag(kGaveRope));
	vm.enableQuestion(11, vm.flag(kKnowsLumberjack) && !vm.flag(kGaveRope));
	vm.enableQuestion(12, !vm.flag(kAskedPignon));
	vm.enableQuestion(13, vm.flag(kAskedPignon));
	vm.enableQuestion(14, vm.flag(kGaveRope));
	if (vm.flag(kOutOfChalk) && !vm.has(kChalk) && !vm.flag(kGaveChalk))
		vm.enableQuestion(vm.flag(kKnowsChalk) ? 19 : 15);
	if (vm.has(kCoordinates) && !vm.has(kGPS))
		vm.enableQuestion(vm.flag(kAskedGPS) ? 27 : 21);
	vm.enableQuestion(60, !vm.flag(kSawPignon));
	vm.enableQuestion(65, vm.flag(kSawPignon) == 1);
	vm.enableQuestion(68, vm.flag(kSawPignon) == 1);
}

void Scene3090::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	vm.reply(90, topic.question == 19 ? 19 + vm.randomVariant(2) : topic.answer, 18);
	switch (topic.question) {
	case 15:
		vm.reply(90, 16, 18);
		vm.say(80, 17);
		vm.reply(90, 17, 18);
		vm.say(80, 18);
		vm.setFlag(kKnowsChalk);
		break;
	case 21:
		for (uint i = 22; i <= 26; ++i) {
			vm.say(80, i);
			vm.reply(90, i, 18);
		}
		vm.setFlag(kAskedGPS);
		break;
	case 28: resumeReading(vm); break;
	case 36:
		vm.setFlag(kKnowsLumberjack);
		vm.enableQuestion(11);
		break;
	case 38:
		vm.setFlag(kAskedPignon);
		vm.enableQuestion(13);
		break;
	case 45: case 46: case 48:
		if (topic.question == 46)
			vm.say(80, 47);
		climbPalm(vm);
		break;
	case 56: case 63:
		vm.say(80, topic.question + 1);
		vm.reply(90, topic.question + 1, 18);
		break;
	case 60: case 68:
		vm.animate(7, 175, 188);
		vm.animate(7, 392, 420);
		vm.movie(36);
		vm.animate(7, 427, 436);
		vm.animate(7, 405, 392);
		vm.animate(7, 141, 164);
		if (topic.question == 60) {
			vm.say(80, 61);
			vm.reply(90, 61, 18);
			vm.changeFlag(kSawPignon);
			vm.enableQuestion(65);
			vm.enableQuestion(68);
		}
		break;
	default:
		break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
