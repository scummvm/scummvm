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
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene2040 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	void startAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 20; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;

private:
	static void checkSushiIngredients(RunawayEngine &vm);
	static void beginHandover(RunawayEngine &vm);
	static void handOverItem(RunawayEngine &vm, Item item, uint frame);
	static void endHandover(RunawayEngine &vm);
	static void summonArchibald(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"LADDER", {541, 807}, {515, 780}, 301, 302, 0, 1, 4, 4, "GO UP TO THE CABIN"},
	{"PROFESSOR SIMON'S HOUSE", {1010, 850}, {1010, 850}, 303, 304, 0, 3, 4, 4, "GO TO PROFESSOR SIMON'S HOUSE"},
	{"FROZEN RIVER", {730, 894}, {520, 5000}, 305, 306, 0, 3, 4, 4, nullptr},
	{"AXE", {147, 681}, {70, 710}, 307, 308, 0, 0, 1, 2, nullptr},
	{"PART OF THE FOREST ARCHIBALD CAME FROM", {826, 781}, {735, 690}, 309, 310, 0, 0, 1, 4, nullptr},
};

const ItemAction kItems[] = {
	{kFirewood, 4, 312, "CUT # WITH @"}, // Split the firewood with the axe.
	{kWhistle, 5, 313, "CALL ARCHIBALD"}, // Call Archibald with the whistle.
	{kSalmon, 4, 314, "CUT # WITH @"}, // Cut the salmon with the axe.
	{kOilCan, 5, 315, "THROW OIL ON THE GROUND TO MAKE ARCHIBALD SLIP"}, // Pour oil on Archibald's path.
	{kNoItem, 4, 311, "CUT # WITH @"}, // Cut an item with the axe.
};

const Topic kTopics[] = {
	{0, 1, 10, 10, 10, false, true},
	{0, 2, 0, 11, 11, false, true},
	{0, 3, 0, 12, 12, true, true},
	{0, 4, 11, 13, 13, false, true},
	{0, 5, 30, 14, 14, false, true},
	{0, 6, 21, 15, 15, true, true},
	{0, 7, 0, 16, 16, false, true},
	{0, 8, 12, 17, 17, false, true},
	{0, 9, 255, 19, 19, true, false},
	{10, 0, 10, 20, 20, true, true},
	{10, 1, 10, 21, 21, true, true},
	{10, 2, 10, 22, 22, true, true},
	{10, 3, 10, 23, 23, true, true},
	{10, 4, 0, 24, 24, true, true},
	{11, 0, 11, 25, 25, true, true},
	{11, 1, 11, 26, 26, true, true},
	{11, 2, 20, 27, 27, true, true},
	{11, 3, 11, 29, 29, true, true},
	{12, 0, 12, 30, 30, true, true},
	{12, 1, 12, 31, 31, true, true},
	{12, 2, 255, 32, 32, true, true},
	{12, 3, 255, 33, 33, false, true},
	{20, 0, 20, 34, 34, true, true},
	{20, 1, 20, 35, 35, true, true},
	{20, 2, 30, 36, 36, true, true},
	{20, 3, 31, 37, 37, true, true},
	{21, 0, 21, 38, 38, false, true},
	{21, 1, 21, 39, 39, true, true},
	{21, 2, 21, 40, 40, true, true},
	{21, 3, 21, 41, 41, true, true},
	{21, 4, 21, 42, 42, true, true},
	{21, 5, 0, 43, 43, true, true},
	{30, 0, 30, 51, 51, false, true},
	{30, 1, 30, 52, 52, false, true},
	{30, 2, 30, 53, 53, false, true},
	{30, 3, 30, 54, 54, false, true},
	{30, 4, 20, 55, 55, true, true},
	{31, 0, 31, 57, 58, true, true},
	{31, 1, 31, 59, 59, true, true},
	{31, 2, 31, 60, 60, true, true},
	{31, 3, 0, 61, 61, true, true},
};

} // End of anonymous namespace

static const Hotspot kTowerLadder = {"LADDER", {541, 807}, {515, 780}, 301, 302, 0, 1, 1, 4, "GO UP TO THE CABIN"};

// Brian holds the final pose of each exchange while Archibald takes the item.
static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kMask}, {7, RoomGraphic::kMask}, {8, RoomGraphic::kMask},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}, {19, RoomGraphic::kAnimation},
	{21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation}, {25, RoomGraphic::kAnimation},
	{27, RoomGraphic::kPackedAnimation}, {28, RoomGraphic::kPackedAnimation}, {29, RoomGraphic::kPackedAnimation},
	{30, RoomGraphic::kPackedAnimation}, {31, RoomGraphic::kPackedAnimation}
};

static const Scene2040 kTowerScene;

const Room kScene2040 = {
	kTower, 1044, 920, 33, {10, 10, 10, 310},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kTowerScene
};

void Scene2040::enter(RunawayEngine &vm, uint entry) const {
	vm.setFlag(kVisitedTower);
	switch (entry) {
	case 2040:
		vm._position = Common::Point(826, 781);
		vm._facing = 7;
		break;
	case 2041:
		vm._position = Common::Point(990, 860);
		vm._facing = 5;
		vm.approach(771, 853, 5);
		break;
	case 2042: case 2044:
		vm._position = Common::Point(541, 807);
		vm._facing = 3;
		if (entry == 2044) {
			vm._audio.playMusic(5, true);
			vm.animate(11, 0, 105, true);
			vm.reply(90, 1);
			vm.approach(826, 781, 7);
			for (uint i = 2; i <= 6; ++i) {
				vm.say(80, i);
				vm.reply(90, i);
			}
			vm.converse();
		} else {
			vm.animate(11, 0, 105);
		}
		break;
	case 2043:
		vm._position = Common::Point(730, 894);
		vm._facing = 7;
		vm.approach(568, 835, 7);
		break;
	}
}

void Scene2040::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (!vm._dialogue)
		return;
	vm._roomTimer -= MIN<uint32>(vm._roomTimer, elapsed);
	if (vm._roomTimer)
		return;

	const uint line = vm.randomVariant(2) ? 70 : 72;
	vm._dialogue = false;
	vm.animate(23, 51, 58);
	vm.animate(23, 59, 65, true);
	vm.say(80, line);
	vm.reply(90, line);
	vm.reply(90, line + 1);
	vm.animate(23, 76, 93);
	vm.converse(255);
	vm._roomTimer = (10 + vm.randomVariant(3)) * 1000;
}

void Scene2040::advance(RunawayEngine &vm) const {
	// Archibald calls up to Brian while he's still climbing down.
	if (vm._npcFrame >= 313) {
		if (vm._npcFrame == 313) {
			if (vm._speechIndex < 0 || !vm._npcSpeaking)
				vm._npcFrame = 322;
		} else if (++vm._npcFrame > 345) {
			vm._npcFrame = 0;
		}
		return;
	}
	// On the first goodbye Archibald keeps walking while Brian stops to speak.
	if (vm._npcFrame >= 255) {
		switch (vm._npcFrame) {
		case 268: case 280: case 288: case 296: case 303: case 310:
			vm.animationFootstep(3, 21, vm._npcFrame);
			break;
		case 293:
			vm._audio.playEffect(146);
			break;
		default:
			break;
		}
		if (++vm._npcFrame > 312)
			vm._npcFrame = 0;
	} else if (!vm._dialogue) {
		vm._npcFrame = 0;
	} else if (vm._npcFrame >= 71) {
		if (++vm._npcFrame > 114)
			vm._npcFrame = 0;
	} else if (!vm._npcHold) {
		vm._npcHold = 50 + vm.randomVariant(50);
		vm._npcFrame = 71;
	} else {
		--vm._npcHold;
		vm._npcFrame = vm.randomVariant(25) ? 0 : 69;
	}
}

void Scene2040::adjustCamera(RunawayEngine &vm) const {
	vm._camera.y = vm._room->cameraLimits.bottom;
}

void Scene2040::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {60, 49, 64}, {66, 54, 70}, {73, 60, 78}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
	else
		RunawayScene::setupActor(vm, params, light);
}

void Scene2040::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool chopping = anim == 13;
	const bool waiting = anim == 23 && frame >= 51 && frame <= 93;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (!chopping && vm._position.y > 690)
		vm.drawGraphic(15, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 2 : 1);
	if (anim == 21 && frame != 60) {
		vm.drawGraphic(21, frame);
	} else if (anim == 25) {
		const uint elapsed = frame % 15;
		vm.drawGraphic(21, elapsed <= 5 ? 146 : 146 + elapsed - 5);
	} else if (anim == 23 && frame <= 50) {
		vm.drawGraphic(21, frame < 30 ? 115 + frame : 163 + frame - 45);
	} else if (waiting) {
		// The two actors turn together, then hold their speaking poses.
		if (frame <= 65)
			vm.drawGraphic(21, MIN<uint>(192, frame + 131) + (frame == 65 && vm._npcSpeaking ? mouth : 0));
		else
			vm.drawGraphic(21, frame <= 84 ? frame + 127 : 60);
	} else if (anim == 23 && frame >= 194) {
		vm.drawGraphic(21, frame <= 238 ? 146 : 147 + frame - 239);
	} else if (vm._npcFrame >= 255) {
		vm.drawGraphic(21, vm._npcFrame == 313 && vm._npcSpeaking ? 313 + mouth : vm._npcFrame);
	} else if (vm._npcTalking || anim == 21) {
		vm.drawGraphic(21, vm._dialogue && vm._npcFrame ? vm._npcFrame : 60 + (vm._npcSpeaking ? mouth : 0));
	}

	if (chopping)
		vm.drawGraphic(19, frame);
	if (anim == 21 && frame >= 145 && frame <= 181)
		vm.drawGraphic(23, frame <= 146 ? 29 : frame <= 162 ? 44 : 50);
	else if (anim == 21)
		vm.drawBrian();
	else if (anim == 25) {
		vm.drawGraphic(23, 30 + frame % 15);
		vm.drawGraphic(25, frame);
	} else if (waiting && frame == 65 && !vm._npcSpeaking) {
		vm.drawGraphic(23, 65 + mouth);
	} else {
		vm.drawActor();
	}
	if (!chopping && vm._position.y <= 690) {
		vm.drawGraphic(7);
		vm.drawGraphic(15, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 2 : 1);
	}
	if (vm._position.y <= 808) vm.drawGraphic(8);
	if (vm._position.y <= 758) vm.drawGraphic(5);
	vm.drawGraphic(4, 0, 30);
}

void Scene2040::startAnimation(RunawayEngine &vm) const {
	if (vm._animation == 11) {
		vm._camera.y = 10;
		if (vm._entry == 2044) {
			vm._npcTalking = true;
			vm._npcFrame = 313;
		}
	} else if (vm._animation == 21 && vm._animationFrame == 0) {
		vm.startFootprints(27, 80);
		if (vm.flag(kMetArchibald))
			vm._audio.playMusic(5, true);
	} else if (vm._animation == 21 && vm._animationFrame == 182) {
		vm._npcTalking = false;
		vm.startFootprints(vm.flag(kMetArchibald) ? 30 : 28, 80);
	} else if (vm._animation == 23 && vm._animationFrame == 51) {
		vm.startFootprints(29, 80, 1);
	} else if (vm._animation == 23 && vm._animationFrame == 94) {
		vm._npcFrame = 255;
	}
}

uint Scene2040::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 21 || vm._animation == 25 || (vm._animation == 23 && (vm._animationFrame < 51 || vm._animationFrame >= 94)))
		return 80;
	return kAnimationFrameTime;
}

void Scene2040::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{21, 3, -1, 0, {8, 14, 22, 29, 35, 41, 47, 184, 190, 221, 229, 234, 241, 248}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	if (vm._animation == 23 && first <= 56 && last >= 56) {
		vm.startFootprints(31, 60);
	}

	static const AnimationCue cues[] = {
		{9, 8, 60, 1}, {11, 0, 61, 1},
		{13, 21, 68, 1}, {13, 85, 69, 1}, {13, 126, 70, 1},
		{13, 149, 71, 1}, {13, 194, 72, 1}, {13, 222, 73, 1},
		{13, 275, 74, 1},
		{17, 28, 79, 1}, {17, 53, 145, 1},
		{23, 4, 76, 1}, {23, 46, 78, 1},
		{25, 8, 77, 1}, {25, 23, 77, 1}, {25, 38, 77, 1},
		{25, 53, 77, 1}, {25, 68, 77, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

bool Scene2040::turnToSpeak(RunawayEngine &vm) const {
	return vm._npcFrame < 322;
}

int Scene2040::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 260 + (p.y - 779) * 40 / 84;
}

void Scene2040::adjustApproach(const RunawayEngine &, byte id, uint action, HotspotApproach &walk) const {
	if (id == 4 && action != 307 && action != 308)
		walk.mode = -1;
}

const Hotspot *Scene2040::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 1 && !vm.flag(kEnteredTower))
		return &kTowerLadder;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene2040::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm.flag(kMetArchibald) == 2)
		return vm._strings.translate("PART OF THE FOREST ARCHIBALD COMES FROM");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene2040::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 5 && !vm.flag(kMetArchibald)) return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene2040::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && vm.flag(kEnteredTower)) || id == 2 || id == 3;
}

const char *Scene2040::actionCaption(const RunawayEngine &, byte id, bool use) const {
	if (!use && id == 2)
		return "LOOK TOWARDS PROFESSOR SIMON'S HOUSE";
	return nullptr;
}

bool Scene2040::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the ladder.
		vm.say(1, !vm.flag(kLookedLadder) ? 0 : vm.flag(kEnteredTower) ? 2 : 1);
		vm.setFlag(kLookedLadder);
		break;
	case 302: // Climb the ladder to the cabin.
		if (!vm.flag(kEnteredTower)) {
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.say(2);
		}
		vm.animate(9, 0, vm.flag(kEnteredTower) ? 119 : 111);
		if (!vm.flag(kEnteredTower))
			vm.effect(67, true);
		vm.goTo(2051);
		break;
	case 303: // Look towards Professor Simon's house.
	case 305: // Look at the frozen river.
		vm.say(action == 303 ? 3 : 4, vm.randomVariant(2));
		break;
	case 304: // Return to Professor Simon's house.
		vm.goTo(2011);
		break;
	case 306: // Go to the frozen river.
		vm.goTo(2031);
		break;
	case 307: // Look at the axe.
		vm.say(5, (vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 2 : 0) + vm.randomVariant(2));
		break;
	case 308: // Take the axe.
		vm.say(6, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 309: // Look where Archibald came from.
	case 310: // Follow Archibald into the forest.
		vm.say(action - 302, vm.randomVariant(2));
		break;
	case 311: // Cut an item with the axe.
		vm.say(9, vm.randomVariant(3));
		break;
	case 312: // Split the firewood with the axe.
		if (!vm.flag(kAskedSushiRecipe)) {
			vm.say(10, vm.randomVariant(2));
		} else if (vm.has(kChopsticks) || vm.flag(kDeliveredSticks)) {
			vm.say(10, 4 + vm.randomVariant(2));
		} else {
			vm.say(10, 2);
			vm.approach(147, 681, 5);
			vm.say(10, 3);
			vm.queueTake(kFirewood);
			vm.animate(13, 0, 252);
			vm.receive(kChopsticks, 10, 6);
			vm.animate(13, 262, 304);
			vm.setPosition(147, 681, 4);
			vm.say(10, 7);
		}
		break;
	case 313: // Call Archibald with the whistle.
		summonArchibald(vm);
		break;
	case 314: // Cut the salmon with the axe.
		vm.say(12, vm.flag(kAskedSushiRecipe) ? 2 : vm.randomVariant(2));
		break;
	case 315: // Pour oil on Archibald's path.
		vm.say(13, vm.randomVariant(2));
		break;
	default:
		return false;
	}
	return true;
}

void Scene2040::beginDialogue(RunawayEngine &vm, uint) const {
	vm._npcTalking = true;
	vm._npcHold = 50 + vm.randomVariant(50);
	vm._roomTimer = (10 + vm.randomVariant(5)) * 1000;
	const bool ready = vm.flag(kDeliveredSalmon) && vm.flag(kDeliveredLeaf) && vm.flag(kDeliveredSticks) && vm.flag(kDeliveredMat);
	vm.enableQuestion(10, !vm.flag(kAgreedPrice) || !vm.flag(kAskedSushiRecipe));
	vm.enableQuestion(11, !vm.flag(kAgreedPrice) || !vm.flag(kAskedSushiRecipe));
	vm.enableQuestion(13, !vm.flag(kAgreedPrice) || !vm.flag(kAskedSushiRecipe));
	vm.enableQuestion(14, vm.flag(kAskedSushiRecipe) && !ready);
	vm.enableQuestion(16, vm.flag(kAgreedPrice));
	vm.enableQuestion(17, ready);
	vm.enableQuestion(38, vm.flag(kMetArchibald));
	vm.enableQuestion(51, !vm.flag(kDeliveredLeaf));
	vm.enableQuestion(52, !vm.flag(kDeliveredMat));
	vm.enableQuestion(53, !vm.flag(kDeliveredSticks));
	vm.enableQuestion(54, !vm.flag(kDeliveredSalmon));
	if (vm.flag(kAgreedPrice))
		vm.setAnswer(55, 56, 0);
}

void Scene2040::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	if (topic.question == 57)
		vm.say(80, 58);
	vm.reply(90, topic.answer);
	switch (topic.question) {
	case 17:
		vm.say(80, 18);
		break;
	case 27:
		vm.say(80, 28);
		vm.reply(90, 28);
		break;
	case 35: case 36:
		vm.setFlag(kAskedSushiRecipe);
		break;
	case 61:
		vm.setFlag(kAgreedPrice);
		break;
	case 32:
		vm.say(80, 33);
		vm.reply(90, 33);
		for (uint i = 44; i <= 49; ++i) {
			vm.say(80, i);
			vm.reply(90, i);
		}
		vm.say(80, 67);
		beginHandover(vm);
		handOverItem(vm, kPhone, 45);
		endHandover(vm);
		vm.setFlag(kOrderedSushi);
		break;
	default:
		break;
	}
	vm._page = topic.next;
	if (vm._page != 255) {
		vm.converse(255);
		return;
	}
	vm.animate(21, 182, 192);
	if (!vm.flag(kMetArchibald)) {
		vm.animate(23, 94, 99);
		vm.animate(23, 100, 124, true);
		vm.say(80, 62);
		vm.animate(23, 125, 159, true);
		vm.reply(90, 62);
		vm.animate(23, 160, 193, true);
		vm.say(80, 63);
		vm.receive(kWhistle, 80, 64);
		vm.changeFlag(kMetArchibald);
	} else {
		vm.animate(21, 212, 254);
	}
	checkSushiIngredients(vm);
	if (vm.flag(kOrderedSushi)) {
		vm.say(80, 50);
		vm.goTo(2062);
	} else {
		if (vm.flag(kDeliveredSalmon) && vm.flag(kDeliveredLeaf) && vm.flag(kDeliveredSticks) && vm.flag(kDeliveredMat)) {
			vm.approach(826, 781, 4);
			vm.say(80, 68);
		}
		vm._commands.push({RunawayEngine::kRoomSound, 0});
	}
}

void Scene2040::checkSushiIngredients(RunawayEngine &vm) {
	if (!vm.flag(kAskedSushiRecipe) || vm.flag(kCheckedIngredients))
		return;
	vm.setFlag(kCheckedIngredients);
	const bool salmon = vm.has(kSalmon) && !vm.flag(kDeliveredSalmon);
	const bool mat = vm.has(kBambooMat) && !vm.flag(kDeliveredMat);
	const bool leaf = vm.has(kLeaf) && !vm.flag(kDeliveredLeaf);
	if (!salmon && !mat && !leaf)
		return;
	vm.approach(785, 800, 4);
	vm.say(11, 6);
	if (salmon) {
		vm.say(11, 13);
		if (!mat && !leaf)
			return;
		vm.approach(785, 840, 4);
	}
	vm.say(11, 7);
	if (mat) {
		vm.showItem(kBambooMat);
		vm.say(11, 8);
		if (leaf) {
			vm.say(11, 12);
			vm.hideItem(false);
			vm.say(11, 9);
		}
	}
	if (leaf) {
		vm.showItem(kLeaf);
		vm.say(11, 10);
	}
	vm.say(11, mat && leaf ? 11 : 12);
	vm.hideItem();
}

void Scene2040::beginHandover(RunawayEngine &vm) {
	vm.animate(23, 0, 29);
	vm.animate(21, 145, 146);
}

void Scene2040::handOverItem(RunawayEngine &vm, Item item, uint frame) {
	vm.animate(25, frame, frame + 14);
	vm.animate(21, 156, 162);
	vm.queueTake(item);
}

void Scene2040::endHandover(RunawayEngine &vm) {
	vm.animate(23, 45, 50);
	vm.animate(21, 169, 181);
	vm.animate(21, 60, 60);
}

void Scene2040::summonArchibald(RunawayEngine &vm) {
	if (vm.flag(kAteSushi)) {
		vm.say(11, 4 + vm.randomVariant(2));
		return;
	}
	static const struct Ingredient {
		Item item;
		Flag delivered;
		byte frame;
	} ingredients[] = {
		{kSalmon, kDeliveredSalmon, 30}, {kLeaf, kDeliveredLeaf, 60},
		{kChopsticks, kDeliveredSticks, 15}, {kBambooMat, kDeliveredMat, 0}
	};
	uint count = 0, bringing = 0;
	for (const Ingredient &ingredient : ingredients) {
		if (vm.flag(ingredient.delivered))
			++count;
		else if (vm.flag(kAskedSushiRecipe) && vm.has(ingredient.item))
			++bringing;
	}
	vm.say(11, (bringing ? 2 : 0) + vm.randomVariant(2));
	vm.approach(826, 781, 7);
	if (vm.flag(kMetArchibald) < 2) {
		vm.animate(17, 0, 43);
		vm.delay(600);
		vm.animate(17, 44, 52);
		vm.animate(17, 85, 90);
		vm.animate(17, 73, 84);
		vm.setFlag(kMetArchibald, 2);
	} else {
		vm.animate(17, 0, 10);
		vm.animate(17, 53, 64);
		vm.delay(600);
		vm.animate(17, 65, 84);
	}
	vm.animate(21, 0, 60);
	if (bringing) {
		const bool complete = count + bringing == ARRAYSIZE(ingredients);
		vm.say(80, !complete ? 7 : vm.flag(kAgreedPrice) ? 8 : 65);
		beginHandover(vm);
		for (const Ingredient &ingredient : ingredients) {
			if (!vm.has(ingredient.item) || vm.flag(ingredient.delivered))
				continue;
			handOverItem(vm, ingredient.item, ingredient.frame);
			vm.setFlag(ingredient.delivered);
		}
		if (complete && vm.flag(kAgreedPrice))
			vm.animate(23, 194, 254);
		endHandover(vm);
		vm.reply(90, 8);
		if (complete && !vm.flag(kAgreedPrice)) {
			vm.reply(90, 65);
			vm.say(80, 66);
			vm.reply(90, 66);
			vm.say(80, 67);
			beginHandover(vm);
			vm.animate(23, 194, 254);
			endHandover(vm);
		}
	}
	vm.say(80, 9);
	vm.converse();
}

} // End of namespace Runaway2
} // End of namespace Hollywood
