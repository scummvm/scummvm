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

class Scene3100 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1 || id == 2; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BEACH", {0, 1175}, {-100, 1400}, 301, 302, 0, 3, 4, 4, "GO TOWARDS THE MIDDLE OF THE BEACH"},
	{"BEACH", {1023, 1160}, {1200, 1400}, 301, 303, 0, 3, 4, 4, "GO TOWARDS THE BEACH"},
	{"BUCKING BRONCO", {0, 0}, {435, 945}, 304, 305, 0, 0, 1, 2, "CLIMB ONTO THE BUCKING BRONCO"},
	{"TRAP DOOR", {169, 854}, {250, 855}, 306, 307, 0, 0, 1, 4, "ENTER THROUGH THE TRAP DOOR"},
	{"KNIFE", {0, 0}, {435, 945}, 309, 310, 0, 0, 1, 3, nullptr},
	{"BUTTER", {204, 1070}, {280, 1025}, 311, 312, 0, 1, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 3, 316, "PUT LITTLE DEMON ONTO THE BUCKING BRONCO"}, // Put Little Demon on the bronco.
	{kSteelCable, 3, 317, "TIE THE BUCKING BRONCO USING A STEEL CABLE"}, // Tie down the bronco with the steel cable.
	{kPhotoToken, 3, 318, nullptr}, // Try the photo token on the bronco.
	{kRope, 3, 317, "TIE THE BUCKING BRONCO USING A ROPE"}, // Tie down the bronco with the rope.
	{kToolBox, 3, 320, nullptr}, // Repair the bucking bronco with the toolbox.
	{kButter, 3, 321, "SPREAD BUTTER ON BUCKING BRONCO"}, // Grease the bronco with butter.
	{kLittleDemon, 4, 315, "USE LITTLE DEMON WITH THE TRAP DOOR"}, // Send Little Demon through the trapdoor to help Joshua.
	{kToolBox, 4, 314, nullptr}, // Use the toolbox on the trapdoor or give it to Joshua.
	{kButter, 4, 313, "SPREAD BUTTER ONTO THE TRAP DOOR"}, // Grease the trapdoor or give Joshua the butter.
	{kLittleDemon, 5, 323, "GIVE LITTLE DEMON TO KNIFE"}, // Give Knife Little Demon.
	{kCoordinates, 5, 328, "GIVE PAPER WITH COORDINATES TO KNIFE"} // Give Knife the coordinates.
};

const Response kResponses[] = {
	{301, 1}, // Look towards the beach.
	{316, 16}, // Put Little Demon on the bronco.
	{317, 17}, // Tie down the bronco with the cable or rope.
	{318, 18}, // Try the photo token on the bronco.
	{323, 23}, // Give Knife Little Demon.
	{328, 28} // Give Knife the coordinates.
};

void inspectTrapDoor(RunawayEngine &vm) {
	if (vm.flag(kBroncoFixed)) {
		vm.say(7, 10);
		return;
	}
	const bool broken = vm.flag(kAskedBronco);
	const byte inspected = vm.flag(kTrapInspection);
	if (!broken && inspected) {
		vm.say(7, 9);
		return;
	}
	vm.say(7, !broken ? 0 : inspected == 2 ? 7 : 5);
	vm.approach(169, 854, 3);
	if (!broken)
		vm.say(7, 1);
	vm.animate(12, 0, 61);
	vm.effect(61);
	vm.say(7, inspected == 2 ? 6 : 2);
	vm.animate(12, 62, 125);
	vm.say(7, !broken ? 3 : inspected == 2 ? 8 : 4);
	vm.setFlag(kTrapInspection, broken ? 2 : 1);
}

void talkToJoshua(RunawayEngine &vm) {
	const bool tools = vm.flag(kGaveTools);
	const bool butter = vm.flag(kGaveButter);
	if (tools && butter) {
		if (vm.flag(kWaitingForPower)) {
			vm.say(8, 11);
			vm.reply(8, 12, 29);
			vm.say(8, 13);
		} else {
			vm.say(8, 9);
		}
		return;
	}
	vm.say(8);
	vm.reply(8, 1, 29);
	vm.say(8, 2);
	vm.animate(18, 0, 17);
	vm.reply(8, 3, 29);
	vm.say(8, tools || butter ? 10 : 4);
	if (!butter)
		vm.reply(8, 5, 29);
	if (!tools)
		vm.reply(8, 6, 29);
	vm.reply(8, 7 + vm.randomVariant(2), 29);
	vm.animate(18, 50, 70);
}

void useTools(RunawayEngine &vm) {
	if (!vm.flag(kAskedBronco))
		vm.sayGlobal(20, 3);
	else if (vm.flag(kTrapInspection) < 2)
		inspectTrapDoor(vm);
	else
		vm.say(20);
}

} // End of anonymous namespace

static const Hotspot kJoshuaAtBronco = {"JOSHUA", {169, 854}, {250, 855}, 306, 308, 0, 1, 1, 3, "SPEAK WITH JOSHUA"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kPatch}, {8, RoomGraphic::kPatch},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kPatch}, {12, RoomGraphic::kAnimation},
	{14, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation},
	{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation},
	{26, RoomGraphic::kAnimation}, {28, RoomGraphic::kAnimation}, {30, RoomGraphic::kAnimation},
	{32, RoomGraphic::kAnimation}, {34, RoomGraphic::kMask}, {35, RoomGraphic::kMask}
};

static const Scene3100 kBroncoScene;

const Room kScene3100 = {
	kBronco, 1024, 1364, 36, {0, 365, 0, 764},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kBroncoScene
};

void Scene3100::init(RunawayEngine &vm, bool) const {
	vm._npcFrame = vm.flag(kKnifeRiding) ? 1 : vm.flag(kBroncoFixed) ? 92 : 0;
}

void Scene3100::startRoomSound(RunawayEngine &vm) const {
	RunawayScene::startRoomSound(vm);
	if (vm.flag(kKnifeRiding) || vm.flag(kJoshuaHelping))
		vm._audio.playMusic(vm.flag(kKnifeRiding) ? 13 : 20);
}

void Scene3100::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3104) {
		vm._position = Common::Point(169, 854);
		vm._facing = 3;
		vm.setFlag(kJoshuaHelping);
		vm._audio.playMusic(20);
		vm.animate(26, 0, 0, true);
		vm.reply(0, 1, 29);
		vm.say(0, 2);
		vm.reply(0, 3, 29);
		vm.animate(26, 12, 82);
		vm.setPosition(169, 854, 3);
		vm.animate(18, 0, 17);
		for (uint i = 4; i <= 8; i += 2) {
			vm.say(0, i);
			vm.reply(0, i + 1, 29);
		}
		vm.animate(18, 50, 70);
		vm.approach(169, 854, 4);
		vm.say(0, 10);
		return;
	}
	if (entry == 3105) {
		vm._position = Common::Point(460, 823);
		vm._facing = 4;
		vm.say(0, 33);
		return;
	}
	if (entry == 3103) {
		vm._position = Common::Point(70, 958);
		vm._facing = 1;
		vm.setFlag(kKnifeRiding);
		vm._npcFrame = 66;
		vm.movie(31);
		vm.say(0, 17);
		vm.reply(0, 18, 31);
		vm.say(0, 19);
		vm.reply(0, 20, 31);
		vm.setPosition(70, 958, 4);
		vm.say(0, 21);
		return;
	}
	if (vm.flag(kJoshuaHelping) && vm.flag(kGaveButter) && vm.flag(kGaveTools)) {
		vm.setFlag(kWaitingForPower);
		if (vm.breakers() & kBroncoPower) {
			vm._position = Common::Point(0, 1175);
			vm._facing = 0;
			vm.setFlag(kJoshuaHelping, 0);
			vm.setFlag(kBroncoFixed);
			vm.effect(56, true);
			vm.startWalk(88, 973, 1);
			vm.animate(30, 0, 0, true);
			vm.reply(0, 22, 29);
			vm.waitForWalk();
			vm.say(0, 23);
			vm.reply(0, 24, 29);
			vm.say(0, 25);
			vm.reply(0, 26, 29);
			vm.animate(30, 10, 19);
			vm.startWalk(88, 973, 7);
			vm.animate(30, 20, 27);
			vm.animate(30, 28, 37, true);
			vm.say(0, 35);
			vm.waitForWalk();
			vm.reply(0, 36, 29);
			vm.say(0, 37);
			vm.reply(0, 38, 29);
			vm.approach(88, 973, 4);
			vm.say(0, 27);
			vm.approach(88, 973, 1);
			vm.say(0, 34);
			vm.animate(32, 0, 19);
			vm.animate(32, 20, 53, true);
			vm.say(0, 28);
			vm.say(0, 29);
			vm.reply(0, vm.flag(kLostAolani) ? 31 : 30, 24);
			vm.animate(32, 64, 79);
			vm.animate(32, 80, 105, true);
			vm.say(0, 32);
			vm.movie(30);
			vm.goTo(3032);
			return;
		}
	}
	if (entry == 3102) {
		vm._position = Common::Point(1023, 1160);
		vm._facing = 7;
		vm.approach(815, 1060, 7);
	} else {
		vm._position = Common::Point(0, 1175);
		vm._facing = 1;
		vm.approach(195, 1120, 1);
	}
	if (!vm.flag(kVisitedBronco)) {
		vm.say(0);
		vm.setFlag(kVisitedBronco);
	}
}

void Scene3100::advance(RunawayEngine &vm) const {
	if (vm.flag(kJoshuaHelping)) {
		const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
		const bool busy = bank == 14 || bank == 16 || bank == 18 || bank == 20 || bank == 22 || bank == 26;
		vm._audio.updateRepairs(vm.flag(kGaveTools), busy || (vm._npcSpeaking && vm._speechIndex >= 0 && vm._speechColor == 29));
	}
	if (!vm.flag(kKnifeRiding)) {
		if (vm._npcFrame >= 79 && vm._npcFrame < 92)
			++vm._npcFrame;
		return;
	}

	vm._npcFrame = vm._npcFrame % 78 + 1;
	static const byte creaks[] = {2, 8, 24, 33, 46, 70};
	for (uint i = 0; i < ARRAYSIZE(creaks); ++i) {
		if (vm._npcFrame == creaks[i])
			vm._audio.playEffect(30 + 2 * i + vm.randomVariant(2));
	}
	if ((vm._npcFrame == 10 || vm._npcFrame == 40 || vm._npcFrame == 65) && !vm.randomVariant(5))
		vm._audio.playEffect(42);
	if (vm._npcFrame == 9 || vm._npcFrame == 28 || vm._npcFrame == 40 || vm._npcFrame == 66)
		vm._audio.playEffect(52 + vm.randomVariant(2));
	if ((vm._npcFrame == 2 || vm._npcFrame == 20 || vm._npcFrame == 73) && !vm.randomVariant(5))
		vm._audio.playEffect(47);
	if ((vm._npcFrame == 14 || vm._npcFrame == 45 || vm._npcFrame == 70) && vm.randomVariant(2)) {
		uint sample;
		do {
			sample = 43 + vm.randomVariant(4);
		} while (sample == vm._npcHold);
		vm._npcHold = sample;
		vm._audio.playAt(sample, 461, 1285, 0, 204);
	}
	if (vm.randomVariant(100) < 3)
		vm._audio.playAt(49 + vm.randomVariant(3), 200 + vm.randomVariant(500), 1285, 0, 204);
	if (!vm.randomVariant(2000))
		vm._audio.playEffect(48);
}

void Scene3100::adjustCamera(RunawayEngine &vm) const {
	if (vm.flag(kKnifeRiding))
		vm._camera.y = CLIP<int>(vm._position.y - 580, vm._room->cameraLimits.top, vm._room->cameraLimits.bottom);
}

void Scene3100::draw(RunawayEngine &vm) const {
	// The sound of the final repair plays over black before Brian walks in.
	if (vm.flag(kBroncoFixed) && vm._commandDelay) {
		vm._screen.clear(0);
		return;
	}
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	const bool behindBull = vm._position.y < 895;
	vm.drawGraphic(vm.flag(kBroncoFixed) ? 8 : 7);
	if (!vm.flag(kDroppedButter))
		vm.drawGraphic(11);
	if (bank == 30)
		vm.drawGraphic(30, frame == 0 && vm._npcSpeaking ? mouth : frame);
	if (!bank || bank == 18 || bank == 30 || bank == RunawayEngine::kReachAnimation) {
		vm.drawBrian();
		if (behindBull)
			vm.drawGraphic(vm.flag(kBroncoFixed) ? 35 : 4);
	}
	vm.drawGraphic(9, bank == 26 && frame > 25 && frame < 52 ? frame - 25 : 0);
	uint prop = 0;
	if (bank == 12)
		vm.drawGraphic(bank, frame);
	else if (bank == 32)
		vm.drawGraphic(32, frame == 53 && !vm._npcSpeaking ? 53 + mouth : frame);
	else if (bank == 26) {
		vm.drawGraphic(26, !frame && !vm._npcSpeaking ? mouth : frame);
		vm.drawGraphic(28, !frame && vm._npcSpeaking ? mouth : MIN<uint>(55, frame));
		vm.drawGraphic(34);
	} else if (bank == 14 || bank == 16 || bank == 20 || bank == 22) {
		// Hold Joshua's speaking pose until his reply ends, then finish the handoff.
		const bool butter = bank == 14 || bank == 20;
		const uint brian = bank < 20 ? frame : butter ? 43 : 44;
		const uint joshua = bank >= 20 ? frame : brian < 18 ? brian : 18 + (vm._npcSpeaking ? mouth : 0);
		vm.drawGraphic(butter ? 14 : 16, brian);
		vm.drawGraphic(butter ? 20 : 22, joshua);
		if (brian >= (butter ? 26 : 30) && joshua < (butter ? 37 : 36))
			prop = butter ? 2 : 1;
		vm.drawGraphic(34);
	} else if (bank == 18) {
		vm.drawGraphic(18, !vm._animation && frame == 17 ? 18 + (vm._npcSpeaking ? mouth : 0) : frame);
	}
	vm.drawGraphic(5, vm._npcFrame);
	if (prop)
		vm.drawGraphic(24, prop);
}

void Scene3100::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{26, 8, 287, 830, {52, 53}},
		{32, 8, 100, 973, {9, 15, 73, 80, 85}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{12, 8, 57, 1}, {12, 19, 58, 1}, {12, 25, 59, 1},
		{12, 30, 60, 1}, {12, 80, 57, 1}, {12, 88, 58, 1},
		{12, 96, 59, 1}, {12, 101, 60, 1}, {26, 32, 58, 1},
		{16, 23, 190, 1}, {16, 23, 58, 1},
		{22, 54, 191, 1}, {22, 54, 193, 1},
		{26, 39, 57, 1}, {26, 51, 62, 1},
		{32, 94, 58, 1}, {32, 105, 59, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);

	if (vm._animation == 32) {
		if (first <= 84 && last >= 84)
			vm._npcFrame = 79;
		if (first <= 85 && last >= 85)
			vm._audio.crossfadeMusic(12, 2000, 0);
	}
}

int Scene3100::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.x > 494 && p.y > 885)
		return 242 + (p.y - 886) * 79 / 167;
	if (p.x > 339 && p.y < 887)
		return 242 + (p.y - 886) * 58 / 37;
	if (p.x < 341 && p.y < 894)
		return 205 + (p.y - 894) * 26 / 27;
	return MIN(455, 205 + (p.y - 895) * 4 / 7);
}

const Hotspot *Scene3100::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 4 && vm.flag(kJoshuaHelping))
		return &kJoshuaAtBronco;
	return RunawayScene::hotspot(vm, id);
}

byte Scene3100::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 5 || (id == 3 && vm.flag(kKnifeRiding)))
		return vm.flag(kKnifeRiding) ? 5 : 0;
	if (id == 6 && !vm.flag(kDroppedButter))
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene3100::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && (id == 1 || id == 2))
		return "LOOK AT THE BEACH";
	if (!use && id == 4 && !vm.flag(kJoshuaHelping))
		return "LOOK AT THE TRAP DOOR";
	return nullptr;
}

const char *Scene3100::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 3 && vm._selected == kToolBox && !vm.flag(kBroncoFixed))
		return "FIX THE BUCKING BRONCO";
	if (id == 4 && vm.flag(kJoshuaHelping)) {
		if (vm._selected == kButter)
			return "GIVE BUTTER TO JOSHUA";
		if (vm._selected == kToolBox)
			return "GIVE JOSHUA THE TOOLBOX";
		if (vm._selected == kLittleDemon)
			return "GIVE JOSHUA AN ASSISTANT";
	}
	return nullptr;
}

bool Scene3100::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 302: // Go to the middle of the beach.
	case 303: // Return to the beach.
		if (action == 302)
			vm.approach(0, 1175, 5);
		else
			vm.approach(1023, 1160, 3);
		vm.goTo(action == 302 ? 3154 : 3155);
		break;
	case 304: // Look at the bucking bronco.
		vm.say(4, vm.flag(kSawBronco) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBronco);
		break;
	case 305: // Ride the bucking bronco.
		vm.say(5, vm.flag(kBroncoFixed) ? 3 : vm.flag(kAskedBronco) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 306: // Look at the trapdoor or Joshua.
		vm.say(6, (vm.flag(kJoshuaHelping) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 307: // Go through the trapdoor.
		inspectTrapDoor(vm);
		break;
	case 308: // Talk to Joshua at the trapdoor.
		talkToJoshua(vm);
		break;
	case 309: // Look at Knife.
		vm.say(9, vm.randomVariant(vm.restoredContentEnabled() ? 3 : 2));
		break;
	case 310: // Talk to Knife.
		vm.say(10, vm.randomVariant(2));
		break;
	case 311: // Look at the butter.
		vm.say(11);
		vm.setFlag(kSawButter);
		break;
	case 312: // Take the butter.
		if (!vm.flag(kSawButter))
			vm.say(11);
		if (vm.flag(kJoshuaHelping)) {
			vm.say(12);
			vm.reply(12, 1, 29);
		}
		vm.say(12, 2);
		vm.reach(4, 2);
		vm.changeFlag(kDroppedButter, 0);
		vm.receive(kButter, 12, 3);
		break;
	case 313: // Grease the trapdoor or give Joshua the butter.
		if (!vm.flag(kJoshuaHelping)) {
			vm.sayGlobal(32, 1);
		} else if (vm.flag(kGaveButter)) {
			vm.say(13, 5);
		} else {
			vm.approach(169, 854, 3);
			vm.say(13);
			vm.animate(14, 0, 23);
			vm.animate(14, 24, 43, true);
			vm.reply(13, 1, 29);
			vm.animate(20, 29, 55);
			vm.setPosition(169, 854, 3);
			vm.reply(13, 2, 29);
			vm.say(13, 3);
			vm.reply(13, 4, 29);
			vm.queueTake(kButter);
			vm.changeFlag(kGaveButter);
			vm.changeFlag(kDroppedButter);
		}
		break;
	case 314: // Use the toolbox on the trapdoor or give it to Joshua.
		if (!vm.flag(kJoshuaHelping)) {
			useTools(vm);
			break;
		}
		vm.approach(169, 854, 3);
		vm.say(14);
		vm.animate(16, 0, 17);
		vm.animate(16, 18, 44, true);
		vm.reply(14, 1, 29);
		vm.animate(22, 28, 55);
		vm.setPosition(169, 854, 3);
		vm.effect(192);
		vm.reply(14, 2, 29);
		vm.queueTake(kToolBox);
		vm.changeFlag(kGaveTools);
		break;
	case 315: // Send Little Demon through the trapdoor to help Joshua.
		vm.say(15);
		break;
	case 320: // Repair the bucking bronco with the toolbox.
		useTools(vm);
		break;
	case 321: // Grease the bronco with butter.
		vm.say(21);
		vm.say(21, 1);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
