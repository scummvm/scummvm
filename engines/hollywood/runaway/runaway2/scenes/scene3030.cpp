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

class Scene3030 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1 || id == 2; }
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	uint topicRow(const RunawayEngine &vm, const Topic &topic) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;

private:
	static void givePhoto(RunawayEngine &vm, Item photo);
	static void callLokelani(RunawayEngine &vm);
	static void advanceAolani(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BEACH", {5, 505}, {0, 400}, 301, 302, 0, 3, 4, 4, nullptr},
	{"BEACH", {1220, 540}, {1223, 550}, 303, 304, 0, 3, 4, 4, nullptr},
	{"LOKELANI", {803, 563}, {450, 450}, 305, 306, 0, 1, 1, 3, nullptr},
	{"AOLANI", {410, 560}, {330, 470}, 307, 308, 0, -1, 1, 3, nullptr},
	{"BOTTLES", {0, 0}, {650, 450}, 310, 311, 0, 0, 1, 2, nullptr},
	{"ASHTRAY", {874, 564}, {850, 530}, 312, 313, 0, 1, 1, 2, nullptr},
	{"SWORDFISH", {0, 0}, {1000, 450}, 314, 315, 0, 0, 1, 2, nullptr},
	{"CHALKBOARD", {979, 538}, {970, 450}, 316, 317, 0, 0, 1, 2, nullptr},
	{"AOLANI'S PERCH", {0, 0}, {330, 450}, 318, 319, 0, 0, 1, 2, nullptr},
	{"NAPKIN HOLDER", {0, 0}, {970, 450}, 320, 321, 0, 0, 1, 2, "TAKE A NAPKIN"}
};

const ItemAction kItems[] = {
	{kLittleDemon, 3, 325, "GIVE # TO @ AS A GIFT"}, // Give Lokelani Little Demon.
	{kMetalDetector, 3, 326, nullptr}, // Use the metal detector on Lokelani.
	{kChalkboard, 3, 324, "RETURN # TO @"}, // Return the chalkboard to Lokelani.
	{kPignonPhoto, 3, 328, "GIVE # TO @"}, // Show Lokelani the photo of Pignon.
	{kAolani, 3, 329, "GIVE # TO @"}, // Give Aolani to Lokelani.
	{kBeerBottle, 3, 330, "RETURN # TO @"}, // Return the beer bottle to Lokelani.
	{kSouvenir, 3, 345, "GIVE # TO @"}, // Give Lokelani the souvenir photo.
	{kToolBox, 3, 327, "GIVE # TO @"}, // Give Lokelani the toolbox.
	{kCoordinates, 3, 331, "GIVE # TO @"}, // Give Lokelani the coordinates.
	{kGPS, 3, 1, "GIVE # TO @"}, // Give Lokelani the GPS.
	{kDoctoredPhoto, 3, 1, "GIVE # TO @"}, // Show Lokelani the doctored photo.
	{kBeerBottle, 4, 335, "GIVE BEER TO @"}, // Give Aolani beer.
	{kLittleDemon, 5, 339, "RELEASE # AMONG THE @"}, // Release Little Demon among the bottles.
	{kAolani, 5, 340, nullptr}, // Use Aolani on the bottles.
	{kCigarHolder, 6, 341, "THROW THE # AT THE @ AGAIN"}, // Throw the cigar holder back into the ashtray.
	{kLittleDemon, 7, 342, "LIFT # ONTO THE BACK OF THE @"}, // Put Little Demon on the swordfish.
	{kSteelCable, 7, 343, "TIE # TO @"}, // Tie the steel cable to the swordfish.
	{kAolani, 7, 344, "PRICK # WITH THE @'S BEAK"}, // Prick Aolani with the swordfish's bill.
	{kRope, 7, 343, "TIE # TO @"}, // Tie the rope to the swordfish.
	{kLittleDemon, 9, 336, "PLACE # ON @"}, // Put Little Demon on Aolani's perch.
	{kAolani, 9, 337, "PLACE # ON ITS PERCH"}, // Return Aolani to the perch.
	{kCigarHolder, 9, 338, nullptr}, // Use the cigar holder with sap on the perch.
	{0, 3, 332, "GIVE # TO @"} // Offer Lokelani another item.
};

const Response kResponses[] = {
	{315, 15}, // Take the swordfish.
	{316, 16}, // Look at the chalkboard.
	{318, 18}, // Look at Aolani's perch.
	{324, 30}, // Return the chalkboard to Lokelani.
	{326, 26}, // Use the metal detector on Lokelani.
	{327, 24}, // Give Lokelani the toolbox.
	{329, 21}, // Give Aolani to Lokelani.
	{330, 27}, // Return the beer bottle to Lokelani.
	{331, 25}, // Give Lokelani the coordinates.
	{335, 20}, // Give Aolani beer.
	{336, 37}, // Put Little Demon on Aolani's perch.
	{337, 21}, // Return Aolani to the perch.
	{339, 36}, // Release Little Demon among the bottles.
	{340, 35}, // Use Aolani on the bottles.
	{342, 33}, // Put Little Demon on the swordfish.
	{344, 34} // Prick Aolani with the swordfish's bill.
};

const Topic kTopics[] = {
	{0, 0, 10, 13, 13, true, true},
	{0, 1, 11, 14, 14, true, true},
	{0, 1, 31, 18, 18, false, true},
	{0, 2, 12, 15, 15, false, true},
	{0, 3, 13, 16, 16, false, true},
	{0, 4, 0, 81, 81, false, true},
	{0, 5, 0, 19, 19, false, true},
	{0, 6, 15, 20, 20, false, true},
	{0, 7, 15, 26, 26, false, true},
	{0, 8, 14, 28, 28, false, true},
	{0, 9, 255, 29, 29, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 20, 32, 32, true, true},
	{10, 2, 21, 33, 33, true, true},
	{10, 3, 22, 34, 34, true, true},
	{10, 4, 0, 36, 36, true, false},
	{11, 0, 11, 37, 37, true, true},
	{11, 1, 11, 39, 39, true, true},
	{11, 2, 23, 40, 40, true, false},
	{12, 0, 12, 41, 41, true, true},
	{12, 1, 12, 42, 42, true, true},
	{13, 0, 13, 43, 43, true, true},
	{13, 1, 13, 44, 44, true, true},
	{14, 0, 255, 47, 47, true, false},
	{14, 1, 255, 48, 48, true, false},
	{14, 2, 255, 49, 49, true, false},
	{15, 0, 255, 3, 5, true, false},
	{15, 1, 255, 2, 5, true, false},
	{15, 2, 255, 5, 5, true, false},
	{15, 3, 255, 1, 5, true, false},
	{15, 4, 255, 4, 5, true, false},
	{15, 5, 24, 6, 6, true, false},
	{20, 0, 20, 50, 50, true, true},
	{20, 1, 20, 51, 51, true, true},
	{20, 2, 20, 52, 52, true, true},
	{21, 0, 21, 53, 53, true, true},
	{21, 1, 30, 55, 55, true, true},
	{21, 2, 10, 57, 57, true, false},
	{22, 0, 22, 59, 59, true, true},
	{22, 1, 22, 61, 61, true, true},
	{22, 2, 22, 62, 62, true, true},
	{22, 3, 10, 63, 63, true, false},
	{23, 0, 23, 64, 64, true, true},
	{23, 1, 31, 66, 66, true, true},
	{23, 2, 23, 67, 67, true, true},
	{23, 3, 0, 69, 69, true, false},
	{24, 0, 255, 8, 5, true, false},
	{24, 1, 255, 9, 5, true, false},
	{24, 2, 32, 12, 12, true, false},
	{24, 3, 255, 11, 5, true, false},
	{24, 4, 255, 7, 5, true, false},
	{24, 5, 255, 10, 5, true, false},
	{30, 0, 30, 70, 70, true, true},
	{30, 1, 30, 71, 71, true, true},
	{30, 2, 21, 72, 72, true, false},
	{31, 0, 31, 74, 74, true, true},
	{31, 1, 31, 75, 75, true, true},
	{31, 2, 31, 77, 77, false, true},
	{31, 3, 23, 80, 80, true, false},
	{32, 0, 255, 17, 5, true, false},
	{32, 1, 255, 15, 5, true, false},
	{32, 2, 255, 13, 5, true, false},
	{32, 3, 40, 18, 18, true, false},
	{32, 4, 255, 16, 5, true, false},
	{32, 5, 255, 14, 5, true, false},
	{40, 0, 255, 25, 5, true, false},
	{40, 1, 255, 27, 5, true, false},
	{40, 2, 255, 23, 5, true, false},
	{40, 3, 255, 24, 5, true, false},
	{40, 4, 255, 28, 28, true, false},
	{40, 5, 255, 26, 5, true, false}
};

enum AolaniDialogue {
	kMetAolani = 1,
	kHeardCheapskate = 2
};

uint parrotRemark(RunawayEngine &vm, bool ambient) {
	// Brian's replies require an insult. Aolani can also imitate customers when idle.
	static const byte insults[] = {13, 14, 17, 18, 16};
	static const byte chatter[] = {0, 1, 2, 3, 4, 5, 6, 8, 10};
	const uint count = ARRAYSIZE(insults) - ((vm.flag(kAolaniDialogue) & kHeardCheapskate) ? 1 : 0);
	const uint choice = vm.randomVariant(count + (ambient && vm.restoredContentEnabled() ? ARRAYSIZE(chatter) : 0));
	return choice < count ? insults[choice] : chatter[choice - count];
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kPatch}, {11, RoomGraphic::kPatch}, {12, RoomGraphic::kAnimation},
	{14, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation},
	{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation},
	{26, RoomGraphic::kAnimation}, {28, RoomGraphic::kAnimation}
};

static const Scene3030 kBeachBarScene;

const Room kScene3030 = {
	kBeachBar, 1224, 600, 30, {100, 0, 100, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kBeachBarScene
};

void Scene3030::init(RunawayEngine &vm, bool) const {
	vm._npcFrame = vm._entry == 3033 ? 651 : vm._entry == 3032 || vm._entry == 3034 ? 190 : 0;
	vm._npcHold = vm.flag(kLostAolani) ? 0 : 1;
	vm._barPhoto = 0;
	vm._barLoops = 0;
}

void Scene3030::enter(RunawayEngine &vm, uint entry) const {
	vm.setFlag(kVisitedBeach);
	if (entry == 3033) {
		vm._position = Common::Point(534, 545);
		vm._facing = 7;
		vm.say(0);
		vm.animate(18, 581, 585);
		vm.animate(18, 586, 593, true);
		vm.reply(0, 1, 24);
		vm.animate(18, 594, 618, true);
		vm.reply(0, 2, 24);
		vm.reply(0, 3, 24);
		vm.reply(9, 7, 22);
		// Lokelani keeps walking away as Brian turns to the parrot.
		vm.animate(18, 629, 629, true);
		vm.say(0, 4);
		vm.animate(24, 1, 17, true);
		vm.say(0, 5);
		vm.reply(0, 6, 24);
		vm.reply(9, 15, 22);
		vm.delay(700);
		vm.say(0, 7);
		vm.delay(700);
		vm.animate(24, 27, 35);
		vm.say(0, 8);
		vm.animate(24, 36, 28);
		vm.animate(24, 60, 64);
		vm.animate(24, 65, 84, true);
		vm.say(0, 9);
		vm.animate(24, 85, 92, true);
		vm.say(0, 10);
		vm.animate(24, 93, 110, true);
		vm.say(0, 11);
		vm.movie(40);
		vm.changeFlag(kLostAolani);
		vm.setPosition(250, 540, 7);
		vm.say(0, 14);
		vm.say(0, 15);
		vm.goTo(3123);
		return;
	}
	if (entry == 3034) {
		vm._position = Common::Point(803, 563);
		vm._facing = 7;
		vm.say(0, 16);
		vm.reply(0, 17, 24);
		vm.say(0, 18);
		vm.reply(0, 19, 24);
		vm.animate(18, 557, 580);
		vm.animate(22, 0, 20);
		vm.movie(34);
		vm.give(kDoctoredPhoto);
		vm.setPosition(803, 563, 7);
		vm.say(0, 21);
		vm.animate(18, 297, 305);
		vm.animate(18, 306, 318, true);
		vm.reply(0, 22, 24);
		vm.continueAnimation(18, 652, 657);
		vm.reply(0, 23, 24);
		vm.animate(18, 668, 672);
		vm.reply(0, 24, 24);
		vm.animate(18, 683, 689);
		vm.reply(0, 25, 24);
		vm.reply(0, 26, 24);
		vm.say(0, 27);
		vm.animate(18, 690, 693);
		vm.reply(0, 28, 24);
		vm.animate(18, 692, 689);
		vm.say(0, 29);
		vm.say(0, 35);
		vm.say(0, 30);
		vm.animate(18, 690, 693);
		vm.reply(0, 31, 24);
		vm.animate(18, 692, 689);
		vm.reply(0, 32, 24);
		vm.setPosition(803, 563, 1);
		vm.say(0, 33);
		vm.setPosition(803, 563, 7);
		vm.say(0, 34);
		vm.approach(5, 505, 7);
		vm.goTo(3251);
		return;
	}
	if (entry == 3035) {
		vm._position = Common::Point(803, 563);
		vm._facing = 7;
		vm._npcHold = 3;
		vm.reply(50, 0, 22);
		vm.reply(50, 1, 24);
		vm.say(50, 2);
		vm.animate(26, 10, 30);
		vm.reply(50, 3, 24);
		vm.say(50, 4);
		vm.animate(26, 40, 156);
		vm.animate(26, 157, 165, true);
		vm.say(50, 5);
		vm.animate(26, 166, 225, true);
		vm.reply(50, 6, 24);
		vm.animate(26, 226, 238, true);
		vm.reply(50, 7, 24);
		vm.movie(35);
		vm.goTo(3092);
		return;
	}
	if (entry == 3032) {
		vm._position = Common::Point(9, 501);
		vm._facing = 1;
		vm.reply(0, vm.flag(kLostAolani) ? 40 : 41, 24);
		vm.delay(1000);
		vm.goTo(3105);
		return;
	}
	if (entry == 3031) {
		vm._position = Common::Point(1220, 540);
		vm._facing = 7;
		vm.approach(1040, 540, 7);
		return;
	}
	vm._position = Common::Point(5, 505);
	vm._facing = 1;
	if (vm.flag(kMetLokelani)) {
		vm.approach(260, 550, 1);
		return;
	}
	vm.approach(803, 563, 7);
	for (uint i = 0; i <= 11; ++i) {
		vm.say(80, i);
		if (!i)
			callLokelani(vm);
		if (i == 7)
			vm.reply(9, 12, 22);
		if (i == 8)
			vm.reply(9, 11, 22);
		else
			vm.reply(90, i, 24);
		if (i == 1 || i == 5)
			vm.reply(9, i == 1 ? 9 : 15, 22);
	}
	vm.changeFlag(kMetLokelani);
	vm.converse();
}

void Scene3030::advance(RunawayEngine &vm) const {
	advanceAolani(vm);
	if (vm._animation == 18)
		return;

	vm._npcBlink = !vm._npcBlink && !vm.randomVariant(25);
	if (vm._entry == 3033 && vm._npcFrame >= 629 && vm._npcFrame < 651) {
		++vm._npcFrame;
		if (vm._npcFrame == 640 || vm._npcFrame == 648)
			vm._audio.playFootstep(8, 428, 493);
	}
	if (vm._entry > 3031)
		return;
	if (vm._npcFrame < 83) {
		if (vm._npcFrame == 33 || vm._npcFrame == 82)
			vm._npcFrame = 0;
		else if (!vm._npcFrame && !vm.randomVariant(10))
			vm._npcFrame = 34;
		else
			++vm._npcFrame;
		if (vm._npcFrame == 8 && vm.randomVariant(10))
			vm._audio.playAt(171 + vm.randomVariant(2), 894, 0, 542, 76);
	} else if (vm._npcFrame == 190) {
		if (vm._dialogue || vm._speechIndex >= 0 || !vm._commands.empty() || vm._animation)
			return;
		if (!vm._roomTimer)
			vm._roomTimer = (8 + vm.randomVariant(5)) * 1000;
		vm._roomTimer -= MIN<uint32>(vm._roomTimer, 80);
		if (!vm._roomTimer) {
			vm._npcFrame = 201;
			vm._barLoops = vm.randomVariant(10);
		}
	} else if (vm._npcFrame >= 201 && vm._npcFrame <= 296) {
		if (vm._npcFrame == 289 && vm._barLoops && !vm._npcTalking && vm._commands.empty()) {
			--vm._barLoops;
			vm._npcFrame = 256;
		} else if (vm._npcFrame == 296) {
			vm._npcFrame = 190;
		} else {
			++vm._npcFrame;
		}
	}
}

void Scene3030::draw(RunawayEngine &vm) const {
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (vm.flag(kTookChalkboard))
		vm.drawGraphic(10);
	if (vm.has(kCigarHolder))
		vm.drawGraphic(11);
	vm.drawGraphic(6, vm._roomTime / 60);
	const bool speaking = vm._npcSpeaking && vm._speechColor == 24;
	if (vm._entry == 3035) {
		// Brian and Lokelani have paired full-body banks for the reunion.
		vm.drawGraphic(8, vm._npcHold);
		vm.drawGraphic(4, vm._roomTime / 40);
		const uint pose = bank == 26 ? frame : 0;
		const bool talking = !vm._animation && (pose == 0 || pose == 30);
		vm.drawGraphic(28, pose + (talking && speaking ? mouth : 0));
		if (talking && vm._npcBlink)
			vm.drawGraphic(28, pose + 9);
		vm.drawGraphic(26, pose + (talking && !vm._npcSpeaking ? mouth : 0));
		return;
	}
	if (vm._animation == 18) {
		vm.drawGraphic(18, frame);
	} else {
		// Each speaking pose has eight mouth frames followed by a blink overlay.
		switch (vm._npcFrame) {
		case 190: case 435: case 473: case 618: case 657: case 672: case 693:
			vm.drawGraphic(18, vm._npcFrame + (speaking ? mouth : 0));
			if (vm._npcBlink)
				vm.drawGraphic(18, vm._npcFrame + 9);
			break;
		default:
			vm.drawGraphic(18, vm._npcFrame);
			break;
		}
	}
	vm.drawGraphic(8, vm._npcHold);
	vm.drawGraphic(12, vm._entry <= 3031 && (vm._animation == 18 ? frame : vm._npcFrame) >= 190);
	vm.drawGraphic(14, vm._barPhoto);
	vm.drawGraphic(16, vm._npcFrame == 435 && vm._animation != 18 && !vm.has(kBeerBottle));
	vm.drawGraphic(4, vm._roomTime / 40);
	if (bank == 24 && !vm._animation && !vm._npcSpeaking && (frame == 17 || frame == 35))
		frame += mouth;
	if (bank == 20 || bank == 22 || bank == 24)
		vm.drawGraphic(bank, frame);
	else
		vm.drawBrian();
}

uint Scene3030::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 18 || vm._animation == 26)
		return 80;
	return kAnimationFrameTime;
}

void Scene3030::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{18, 108, 208, 2}, {18, 153, 185, 1}, {18, 158, 186, 1},
		{18, 160, 185, 1}, {18, 365, 211, 1}, {18, 400, 212, 1},
		{18, 418, 213, 1}, {18, 491, 187, 1}, {18, 574, 188, 1},
		{20, 19, 188, 1}, {22, 12, 187, 1}, {24, 79, 210, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);

	if (vm._animation == 24 && first <= 83 && last >= 83)
		vm._npcHold = 166;
	if (vm._animation == 20 && first <= 19 && last >= 19)
		vm._barPhoto = 1;
	if (vm._animation == 18 && first <= 574 && last >= 574)
		vm._barPhoto = 2;
	if ((vm._animation == 18 && first <= 489 && last >= 489) || (vm._animation == 22 && first <= 11 && last >= 11))
		vm._barPhoto = 0;
}

void Scene3030::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 18) {
		switch (vm._animationLast) {
		case 465: case 514: case 556: case 580: vm._npcFrame = 190; break;
		default: vm._npcFrame = vm._animationLast; break;
		}
		vm._npcBlink = false;
		vm._roomTimer = 0;
	}
}

bool Scene3030::turnToSpeak(RunawayEngine &vm) const {
	const uint color = vm._commands.front().x;
	if (color == 24) {
		if (vm._npcFrame >= 201 && vm._npcFrame <= 296) {
			vm._npcTalking = true;
			return false;
		}
		if (vm._entry == 3033 && vm._npcFrame >= 629 && vm._npcFrame < 651)
			return false;
	}
	return true;
}

int Scene3030::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y < 553 ? 415 + (p.y - 510) * 40 / 43 : 455;
}

void Scene3030::adjustWalkTarget(const RunawayEngine &, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 125, 1111);
}

byte Scene3030::resolveHotspot(const RunawayEngine &vm, byte id) const {
	// Lokelani starts by the bottles again on each visit.
	if (id == 3 && vm._npcFrame >= 190)
		return 0;
	if (id == 9 && !vm.flag(kLostAolani))
		return 4;
	if (id == 4 && vm.flag(kLostAolani))
		return 0;
	if (id == 10 && !vm.flag(kTookChalkboard))
		return 8;
	if (id == 8 && vm.flag(kTookChalkboard))
		return 0;
	if (id == 11)
		return vm._npcFrame >= 190 ? 3 : 5;
	return RunawayScene::resolveHotspot(vm, id);
}

Combination Scene3030::itemAction(const RunawayEngine &vm, byte id) const {
	if (id == 9 && vm._selected == kCigarHolder && vm.flag(kChalkMould) != 1)
		return {1, nullptr};
	return RunawayScene::itemAction(vm, id);
}

const char *Scene3030::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 6) {
		if (vm.has(kCigarHolder))
			return "TAKE CIGAR BUTTS";
		if (vm.flag(kSawAshtray))
			return "TAKE CIGAR HOLDER";
	}
	return nullptr;
}

const char *Scene3030::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 7 && (vm._selected == kRope || vm._selected == kSteelCable) && (vm.flag(kBeachEvents) & kTriedSwordfish))
		return "MAKE @ COME DOWN BY USING #";
	return nullptr;
}

bool Scene3030::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look towards the beach on the left.
		vm.say(1, vm.randomVariant(2));
		break;
	case 302: // Leave the bar to the left.
		vm.goTo(3153);
		break;
	case 303: // Look towards the beach on the right.
		if (vm.flag(kJoshuaHelping))
			vm.say(3, 3);
		else
			vm.say(3, vm.flag(kIdentifiedMonk) ? 2 : vm.flag(kSawMonk));
		break;
	case 304: // Leave the bar to the right.
		vm.goTo(3158);
		break;
	case 305: { // Look at Lokelani.
		const uint pick = vm.randomVariant(100);
		if (vm.flag(kLostAolani)) {
			vm.say(5, pick < 50 ? 1 : 5);
		} else if (pick < 66) {
			vm.say(5, pick / 33);
		} else {
			const byte count = vm.flag(kMetLokelani);
			vm.say(5, count <= 3 ? 2 : count <= 6 ? 3 : 4);
			vm.setFlag(kMetLokelani, count < 7 ? count + 1 : 1);
		}
		break;
	}
	case 306: // Talk to Lokelani.
		vm.say(80, 12);
		callLokelani(vm);
		vm.reply(90, 12, 24);
		vm.converse();
		break;
	case 307: // Look at Aolani.
		vm.say(7, vm.randomVariant(2));
		break;
	case 308: { // Talk to Aolani.
		const bool met = vm.flag(kAolaniDialogue) & kMetAolani;
		if (!met)
			vm.say(8);
		vm.approach(410, 560, 7);
		vm.say(8, met ? 3 : 1);
		vm.reply(9, parrotRemark(vm, false), 22);
		if (!met)
			vm.say(8, 2);
		vm.setFlag(kAolaniDialogue, vm.flag(kAolaniDialogue) | kMetAolani);
		break;
	}
	case 310: // Look at the bottles.
		vm.say(10, vm.randomVariant(2));
		break;
	case 311: // Take a bottle.
		vm.say(11, vm.randomVariant(2));
		break;
	case 312: // Look in the ashtray.
		vm.say(12, vm.has(kCigarHolder));
		vm.setFlag(kSawAshtray);
		break;
	case 313: // Take the cigar holder or cigar butts.
		if (vm.has(kCigarHolder)) {
			vm.say(13, 2);
		} else {
			if (!vm.flag(kSawAshtray)) {
				vm.moveHead(RunawayHeadMovement::kDown, 1);
				vm.say(12);
			}
			vm.say(13);
			vm.reach(4, 0);
			vm.receive(kCigarHolder, 13, 1);
		}
		break;
	case 314: // Look at the swordfish.
		vm.say(14, vm.randomVariant(2));
		break;
	case 317: // Take the chalkboard.
		vm.say(17, vm.flag(kMetMonk) ? 0 : 4);
		vm.approach(979, 538, 7);
		vm.say(17, 1);
		vm.reply(17, 2, 24);
		vm.approach(979, 538, 0);
		vm.reach(5, 2);
		vm.changeFlag(kTookChalkboard);
		vm.receive(kChalkboard, 17, 3);
		break;
	case 319: // Take the perch.
		vm.say(19, vm.randomVariant(2));
		break;
	case 320: // Look at the napkin holder.
		vm.say(39, vm.randomVariant(2));
		break;
	case 321: // Take a napkin.
		vm.say(40, vm.randomVariant(2));
		break;
	case 325: // Give Lokelani Little Demon.
		vm.say(28, vm.flag(kLostAolani) ? 0 : 1);
		break;
	case 328: // Show Lokelani the photo of Pignon.
		givePhoto(vm, kPignonPhoto);
		break;
	case 345: // Give Lokelani the souvenir photo.
		givePhoto(vm, kSouvenir);
		break;
	case 332: // Offer Lokelani another item.
		vm.say(29, vm.randomVariant(2));
		break;
	case 338: // Use the cigar holder with sap on the perch.
		vm.getIdea();
		vm.say(38);
		vm.approach(vm.position().x, vm.position().y, runawayFacingTo(vm.position(), kHotspots[3].lookAt));
		vm.delay(800);
		vm.say(38, 1);
		break;
	case 341: // Throw the cigar holder back into the ashtray.
		vm.say(31);
		break;
	case 343: // Pull down the swordfish with the cable or rope.
		if (vm.flag(kBeachEvents) & kTriedSwordfish) {
			vm.say(32, 2);
			break;
		}
		vm.say(32);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(32, 1);
		vm.setFlag(kBeachEvents, vm.flag(kBeachEvents) | kTriedSwordfish);
		break;
	default: return false;
	}
	return true;
}

void Scene3030::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(77, vm.flag(kSawPignon) || vm.has(kPignonPhoto));
	// The name quiz uses some of the same question numbers on other pages.
	for (Topic &topic : vm._topics) {
		if (topic.page != 0)
			break;
		switch (topic.question) {
		case 14: topic.available = !vm.flag(kHeardMakeup) && !vm.flag(kLostAolani); break;
		case 15: topic.available = vm.flag(kSawPanel) && !vm.has(kSouvenir) && !vm.flag(kDemonOnStand); break;
		case 16: topic.available = vm.flag(kVisitedBronco) && !vm.flag(kKnowsTrap); break;
		case 18: topic.available = vm.flag(kHeardMakeup) && !vm.flag(kLostAolani); break;
		case 19: topic.available = vm.flag(kSawBasement) && !vm.flag(kBasementOpen); break;
		case 20: case 26:
			topic.available = vm.flag(kDemonOnStand) && !vm.has(kBeerBottle) &&
				topic.question == (vm.flag(kTriedBeerQuiz) ? 26 : 20);
			break;
		case 28: topic.available = vm.flag(kLostAolani); break;
		case 81: topic.available = vm.flag(kOutOfChalk) && !vm.flag(kGaveChalk); break;
		default: break;
		}
	}
	vm.enableQuestion(52, !vm.flag(kAskedSurfers));
}

uint Scene3030::topicRow(const RunawayEngine &vm, const Topic &) const {
	return vm._page == 15 || vm._page == 24 || vm._page == 32 || vm._page == 40 ? 81 : 80;
}

void Scene3030::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	if (topic.page == 15 || topic.page == 24 || topic.page == 32 || topic.page == 40) {
		vm.say(81, topic.question);
		vm.reply(91, topic.answer, 24);
		if (topic.question == 18) {
			for (uint i = 19; i <= 21; ++i) {
				vm.say(81, i);
				vm.reply(91, i, 24);
			}
			for (uint i = 0; i < 3; ++i) {
				vm.say(81, 22);
				vm.reply(91, i == 2 ? 22 : 21, 24);
			}
		} else if (topic.question == 28) {
			vm.animate(18, 346, 435);
			vm.reply(91, 29, 24);
			vm.say(81, 29);
			vm.reach(5, 3);
			vm.receive(kBeerBottle, 81, 30);
			vm.delay(2000);
			vm.reply(91, 30, 24);
			vm.say(81, 31);
			vm.animate(18, 447, 465);
			vm.say(80, 29);
			vm.reply(90, 29, 24);
		}
		return;
	}
	vm.say(80, topic.question);
	vm.reply(90, topic.question == 77 && vm.flag(kAskedMakeover) ? 79 : topic.answer, 24);
	// Brian follows up on these answers only the first time he hears them.
	static const struct {
		byte question;
		Flag asked;
	} followUps[] = {
		{30, kAskedAboutMonk}, {53, kAskedAboutCharlie}, {55, kAskedAboutBrian},
		{57, kAskedAboutMikhail}, {67, kAskedAboutFilms}, {75, kAskedAboutSoftware}
	};
	for (const auto &followUp : followUps) {
		if (topic.question == followUp.question && !vm.flag(followUp.asked)) {
			vm.say(80, topic.question + 1);
			vm.reply(90, topic.question + 1, 24);
			vm.setFlag(followUp.asked);
		}
	}
	switch (topic.question) {
	case 16:
		vm.say(80, 17);
		vm.reply(90, 17, 24);
		vm.setFlag(kAskedBronco);
		break;
	case 19:
		vm.setFlag(kBeachEvents, vm.flag(kBeachEvents) | kAskedAboutAlarms);
		break;
	case 20:
		vm.setFlag(kTriedBeerQuiz);
		for (uint i = 21; i <= 25; ++i) {
			vm.say(80, i);
			vm.reply(90, i, 24);
		}
		break;
	case 26:
		vm.say(80, 27);
		vm.reply(90, 25, 24);
		break;
	case 34:
		vm.say(80, 35);
		vm.reply(90, 35, 24);
		for (uint i = 32; i <= 35; ++i) {
			vm.delay(500);
			vm.reply(91, i, 24);
		}
		break;
	case 77:
		if (!vm.flag(kAskedMakeover)) {
			vm.say(80, 78);
			vm.reply(90, 78, 24);
			vm.setFlag(kAskedMakeover);
		}
		break;
	case 59: case 64:
		vm.say(80, topic.question + 1);
		vm.reply(90, topic.question + 1, 24);
		break;
	case 37:
		vm.reply(9, 16, 22);
		vm.setFlag(kAolaniDialogue, vm.flag(kAolaniDialogue) | kHeardCheapskate);
		vm.reply(90, 38, 24);
		break;
	case 42:
		vm.setFlag(kKnowsToken);
		break;
	case 44:
		vm.setFlag(kHeardBroncoTrick);
		if (vm.flag(kAskedMotorboat) && !vm.flag(kKnowsTrap)) {
			vm.say(80, 45);
			vm.reply(90, 45, 24);
			vm.say(80, 46);
			vm.setFlag(kKnowsTrap);
			vm._page = 255;
		}
		break;
	case 50:
		vm.setFlag(kAskedAboutKai);
		break;
	case 52:
		vm.setFlag(kAskedSurfers);
		break;
	case 80:
		if (vm.flag(kHeardMakeup))
			vm._page = 0;
		vm.setFlag(kHeardMakeup);
		break;
	default:
		break;
	}
	if (vm._page == 20 && !vm._topics.empty()) {
		// Once the last of the three questions about the surfers is answered,
		// return to the conversation about the island.
		for (const Topic &choice : vm._topics) {
			if (choice.page == 20 && choice.available)
				return;
		}
		vm._page = 10;
	}
}

void Scene3030::givePhoto(RunawayEngine &vm, Item photo) {
	if (!vm.flag(kAskedMakeover)) {
		vm.sayGlobal(24);
		return;
	}
	vm.approach(803, 563, 7);
	vm.say(23, vm.flag(kGavePhoto) ? 3 : 0);
	callLokelani(vm);
	vm.animate(20, 0, 35);
	vm.setPosition(803, 563, 7);
	vm.queueTake(photo);
	if (!vm.flag(kGavePhoto)) {
		vm.animate(18, 466, 473);
		vm.reply(23, 1, 24);
		vm.animate(18, 485, 514);
		vm.say(23, 2);
		vm.reply(23, 30, 24);
		vm.changeFlag(kGavePhoto);
	} else {
		vm.say(23, 4);
		vm.reply(23, 5, 24);
		vm.animate(18, 466, 473);
		vm.reply(23, 6, 24);
		vm.animate(18, 485, 514);
		vm.say(23, 7);
		vm.reply(23, 8, 24);
		vm.say(23, 9);
		vm.changeFlag(kGavePhoto, 2);
		vm.goTo(3143);
	}
}

void Scene3030::callLokelani(RunawayEngine &vm) {
	if (vm._npcFrame < 83) {
		if (vm.randomVariant(2)) {
			vm.animate(18, 83, 190);
		} else {
			vm.animate(18, 83, 136);
			vm.animate(18, 515, 556);
		}
	}
}

void Scene3030::advanceAolani(RunawayEngine &vm) {
	// Frame 0 is the empty perch, which stays on the bar after Aolani flies away.
	if (!vm._npcHold)
		return;
	if (vm._npcHold >= 166) {
		if (vm._npcHold == 166)
			vm._audio.playAt(239, 350, 0, 193, 255);
		if (vm._npcHold < 177) {
			++vm._npcHold;
			if (vm._npcHold == 167 || vm._npcHold == 170)
				vm._audio.playAt(232 + vm.randomVariant(3), 350, 200, 193, 204);
		} else {
			vm._npcHold = 0;
		}
		return;
	}

	switch (vm._npcHold) {
	case 62: case 88: case 140: case 165: {
		static const byte starts[] = {1, 64, 89, 141, 141, 141};
		vm._npcHold = starts[vm.randomVariant(ARRAYSIZE(starts))];
		break;
	}
	default:
		++vm._npcHold;
		break;
	}
	switch (vm._npcHold) {
	case 8: case 26: case 32: case 43: case 109: case 119: case 129:
		vm._audio.playAt(232 + vm.randomVariant(3), 350, 200, 193, 204);
		break;
	case 110:
		vm._audio.playAt(239, 350, 200, 193, 76);
		break;
	default:
		break;
	}
	if ((vm._npcHold == 6 || vm._npcHold == 19 || vm._npcHold == 58 || vm._npcHold == 110) &&
			!vm._dialogue && vm._speechIndex < 0 && vm._commands.empty() && !vm.randomVariant(2))
		vm._audio.playAmbientLine(30309000 + parrotRemark(vm, true) * 10, 350, 200, 193);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
