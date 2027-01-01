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

class Scene2060 final : public RunawayScene {
public:
	bool loadExtraGraphics(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	bool readyForAnimation(RunawayEngine &vm) const override;
	void startAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 29; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	uint topicRow(const RunawayEngine &vm, const Topic &topic) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;

private:
	static void askJoshuaHowHeFeels(RunawayEngine &vm);
	static void drawShelterEnding(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {-200, 590}, {-100, 590}, 301, 302, 0, -1, 4, 4, "LEAVE THE SHELTER"},
	{"FIREPLACE", {0, 0}, {550, 430}, 303, 304, 0, 0, 1, 2, "STOKE THE FIRE"},
	{"OIL CAN", {551, 448}, {565, 430}, 305, 306, 0, 0, 1, 2, nullptr},
	{"HOCKEY STICK", {424, 452}, {424, 380}, 350, 351, 1, 1, 1, 2, nullptr},
	{"FIREWOOD", {863, 504}, {980, 500}, 309, 310, 0, 1, 1, 2, nullptr},
	{"KNIFE", {324, 474}, {325, 430}, 311, 312, 0, 1, 1, 2, nullptr},
	{"JOSHUA", {560, 463}, {635, 450}, 313, 314, 0, 0, 1, 3, nullptr},
	{"FRYING PAN", {0, 0}, {290, 430}, 315, 316, 0, 0, 1, 2, nullptr},
	{"BUCKET", {126, 485}, {110, 430}, 317, 318, 0, 0, 1, 2, nullptr},
	{"BOOKS", {863, 504}, {895, 480}, 319, 320, 0, 0, 1, 2, nullptr},
	{"CANTEEN", {0, 0}, {855, 490}, 321, 322, 0, 0, 1, 2, nullptr},
	{"BUNK BED", {0, 0}, {780, 435}, 323, 324, 0, 0, 1, 2, "USE #"},
	{"CANDLE", {0, 0}, {630, 430}, 325, 326, 0, 0, 1, 2, nullptr},
	{"CUP", {520, 450}, {520, 430}, 327, 328, 0, 0, 1, 2, nullptr},
	{"BOTTLE", {485, 452}, {485, 430}, 329, 330, 0, 0, 1, 2, nullptr},
	{"TABLE", {0, 0}, {415, 500}, 331, 332, 0, 0, 1, 2, "MOVE #"},
	{"KITCHEN CABINET", {242, 480}, {240, 430}, 333, 334, 0, -1, 1, 2, "TAKE BOTTLES FROM THE KITCHEN CABINET"},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TUNIC", {0, 0}, {895, 480}, 337, 338, 0, 0, 1, 2, nullptr},
	{"LEFTOVER SUSHI", {}, {415, 500}, 339, 340, 0, 0, 1, 2, "EAT THE LEFTOVER SUSHI"},
};

const ItemAction kItems[] = {
	{kPhone, 7, 344, "GIVE # TO @"}, // Give Joshua the cell phone.
	{kSalmon, 2, 343, "COOK # IN THE @"}, // Cook the salmon in the fireplace.
	{kSalmon, 7, 345, "GIVE # TO @"}, // Give Joshua the salmon.
	{kStick, 2, 341, "THROW # AT THE @"}, // Throw the hockey stick into the fire.
	{kStick, 7, 346, "HIT @ WITH #"}, // Hit Joshua with the hockey stick.
	{kAntlers, 7, 346, "HIT @ WITH #"}, // Hit Joshua with the antlers.
	{kOilCan, 2, 341, "THROW # AT THE @"}, // Throw the oil can into the fire.
	{kOilCan, 17, 348, "KEEP # IN THE @"}, // Put the oil can in the kitchen cabinet.
	{kFirewood, 2, 341, "THROW # AT THE @"}, // Throw the firewood into the fire.
	{kFirewood, 5, 200, nullptr}, // Put the firewood back.
	{kFirewood, 7, 346, "HIT @ WITH #"}, // Hit Joshua with the firewood.
	{kGasTank, 7, 346, "HIT @ WITH #"}, // Hit Joshua with the gas tank.
	{kWhistle, 7, 347, nullptr}, // Use the whistle on Joshua.
	{kChopsticks, 2, 341, "THROW # AT THE @"}, // Throw the chopsticks into the fire.
	{kBambooMat, 2, 341, "THROW # AT THE @"}, // Throw the bamboo mat into the fire.
	{kNoItem, 2, 342, "THROW # AT THE @"}, // Throw another item into the fireplace.
	{kNoItem, 17, 1, "KEEP # IN THE @"}, // Put another item in the kitchen cabinet.
};

const Response kResponses[] = {
	{304, 4}, // Stoke the fire.
	{305, 5}, // Look at the oil can.
	{311, 11}, // Look at the knife.
	{321, 22}, // Look at the canteen.
	{322, 23}, // Take the canteen.
	{325, 26}, // Look at the candle.
	{326, 27}, // Take the candle.
	{328, 29}, // Take the cup.
	{329, 75}, // Look at the bottle.
	{330, 31}, // Take the bottle.
	{331, 32}, // Look at the table.
	{332, 33}, // Move the table.
	{334, 35}, // Take bottles from the cabinet.
	{341, 40}, // Throw fuel on the fire.
	{344, 43}, // Give Joshua the cell phone.
	{346, 45}, // Try to hit Joshua.
	{347, 46}, // Use the whistle on Joshua.
	{348, 47}, // Put the oil can in the kitchen cabinet.
};

const Topic kTopics[] = {
	{0, 0, 0, 0, 0, true, true},
	{0, 1, 0, 1, 1, true, true},
	{0, 2, 0, 3, 3, true, true},
	{0, 3, 0, 5, 5, true, true},
	{0, 4, 11, 6, 6, true, true},
	{0, 5, 255, 7, 7, true, true},
	{11, 0, 11, 8, 8, true, true},
	{11, 1, 11, 10, 10, true, true},
	{11, 2, 11, 11, 11, true, true},
	{11, 3, 30, 13, 13, true, true},
	{11, 4, 21, 14, 14, true, true},
	{11, 5, 20, 17, 17, true, true},
	{11, 6, 255, 38, 38, false, true},
	{20, 0, 20, 19, 19, true, true},
	{20, 1, 20, 20, 20, true, true},
	{20, 2, 20, 21, 21, true, true},
	{20, 3, 255, 22, 22, true, true},
	{21, 0, 30, 24, 24, true, true},
	{21, 1, 21, 25, 25, true, true},
	{21, 2, 255, 26, 26, true, true},
	{30, 0, 30, 27, 27, true, true},
	{30, 1, 30, 28, 28, true, true},
	{30, 2, 40, 29, 29, true, true},
	{30, 3, 255, 30, 30, true, true},
	{40, 0, 40, 31, 31, true, true},
	{40, 1, 40, 32, 32, true, true},
	{40, 2, 255, 33, 33, true, true},
};

const Topic kDemoTopics[] = {
	{0, 0, 10, 60, 60, false, true},
	{0, 1, 10, 61, 61, false, true},
	{0, 2, 0, 62, 62, false, true},
	{0, 3, 0, 63, 63, false, true},
	{0, 4, 0, 64, 64, false, true},
	{0, 5, 0, 65, 65, false, true},
	{0, 6, 0, 66, 66, false, true},
	{0, 7, 0, 67, 67, false, true},
	{0, 8, 0, 25, 25, false, true},
	{0, 9, 255, 68, 68, true, false},
	{10, 0, 10, 71, 71, true, true},
	{10, 1, 10, 72, 72, true, true},
	{10, 2, 10, 73, 73, true, true},
	{10, 3, 255, 74, 74, true, false},
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kMask}, {7, RoomGraphic::kAnimation}, {9, RoomGraphic::kAnimation},
	{12, RoomGraphic::kPatch}, {13, RoomGraphic::kPatch}, {14, RoomGraphic::kPatch}
};

static const Scene2060 kShelterScene;

const Room kScene2060 = {
	kShelter, 1024, 625, 26, {0, 25, 0, 25},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 303, 80, kShelterScene
};

const Room kDemoShelter = {
	kShelter, 1024, 625, 26, {0, 25, 0, 25},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kDemoTopics, ARRAYSIZE(kDemoTopics),
	kGraphics, ARRAYSIZE(kGraphics), 303, 80, kShelterScene
};

bool Scene2060::loadExtraGraphics(RunawayEngine &vm) const {
	if (!vm._graphics[15].load(vm._archive, 15, vm._demo ? RoomGraphic::kPatch : RoomGraphic::kPackedAnimation) ||
			(!vm._demo && !vm._graphics[11].load(vm._archive, 11, RoomGraphic::kPatch)))
		return false;
	if (vm._entry == 2062) {
		if (!vm._demo && !vm._graphics[20].load(vm._archive, 20, RoomGraphic::kAnimation))
			return false;
		const byte banks[] = {16, 18, 22, 24};
		for (uint chunk : banks) {
			if (!vm._graphics[chunk].load(vm._archive, chunk, RoomGraphic::kAnimation))
				return false;
		}
	}
	return true;
}

void Scene2060::enter(RunawayEngine &vm, uint entry) const {
	switch (entry) {
	case 2061:
		vm._position = Common::Point(560, 463);
		vm._facing = 1;
		if (!vm._demo) {
			vm.say(0);
			vm.approach(560, 485, 4);
			vm.say(0, 1);
			break;
		}
		vm.movie(2);
		vm.movie(0);
		vm._commands.push({RunawayEngine::kRoomSound, 0});
		vm.say(60, 0);
		vm.reply(60, 1);
		vm.approach(560, 485, 4);
		vm.say(60, 2);
		break;
	case 2060:
		vm._position = Common::Point(-200, 590);
		vm._facing = 1;
		vm._audio.playEffect(95);
		vm.approach(130, 560, 1);
		break;
	case 2063:
		vm._position = Common::Point(560, 463);
		vm._facing = 1;
		vm.say(70);
		vm.reply(70, 1);
		vm.say(70, 2);
		vm.reply(70, 3);
		vm.approach(560, 463, 4);
		vm.say(70, 4);
		vm.goTo(2062);
		break;
	case 2062:
		vm._position = Common::Point(560, 463);
		if (vm._demo) {
			vm.animate(16, 156, 156);
			vm.reply(71);
			vm.say(71, 1);
		} else {
			vm.animate(16, 0, 24, true);
			vm.reply(55, 0, 20);
			vm.animate(20, 0, 9);
			vm.animate(20, 10, 64, true);
			vm.reply(55, 1, 20);
			vm.animate(16, 72, 72);
			vm.say(55, 2);
			vm.animate(16, 48, 72, true);
			vm.reply(55, 3, 20);
			vm.animate(16, 83, 89);
			vm.animate(16, 90, 103, true);
			vm.say(55, 4);
			vm.animate(16, 104, 129, true);
			vm.reply(55, 5, 20);
			vm.animate(16, 130, 156, true);
			vm.say(55, 6);
		}
		vm.animate(16, 157, 193);
		vm.say(55, 7);
		vm.animate(18, 95, 139);
		vm.movie(24);
		vm.animate(22, 0, 0);
		vm.reply(vm._demo ? 71 : 90, vm._demo ? 2 : 50);
		vm.say(vm._demo ? 71 : 80, vm._demo ? 3 : 50);
		vm.animate(24, 14, 28);
		vm.animate(24, 29, 87, true);
		vm.reply(vm._demo ? 71 : 90, vm._demo ? 4 : 51);
		vm.animate(24, 88, 98, true);
		vm.say(80, 51);
		vm.movie(14);
		if (vm._demo) {
			vm.movie(1);
			vm.goTo(0);
		} else {
			vm.changeFlag(kAteSushi);
			vm.goTo(2074);
		}
		break;
	}
}

void Scene2060::advance(RunawayEngine &vm) const {
	if (vm._entry == 2062) {
		if (vm._endingCloseup)
			return;
		// Brian keeps eating through Archibald's lines. Archibald starts
		// walking away the next time Brian reaches frame 24.
		const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
		const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
		if (!vm._animation && bank == 16 && vm._heldFrame <= 36) {
			if (++vm._heldFrame > 36)
				vm._heldFrame = 17;
		} else if (bank == 20) {
			if (++vm._overlayFrame > 72)
				vm._overlayFrame = 48;
		} else if (!vm._animation && bank == 16 && vm._heldFrame <= 72 && vm._npcSpeaking) {
			if (++vm._heldFrame > 72)
				vm._heldFrame = 48;
		}
		const bool leaving = bank == 18 || (bank == 16 && !vm._animation && vm._heldFrame == 193);
		if (leaving && ++vm._overlayFrame > 212)
			vm._overlayFrame = 194;
		// Joshua finishes eating the fish before he runs out of the shelter.
		if (bank == 18 || (leaving && !vm._npcFrame))
			return;
		if (vm._npcFrame == 0) {
			const uint choice = vm.randomVariant(100);
			if (choice < 30 && !vm._demo && ((bank == 16 && frame <= 36) || (bank == 20 && frame < 64)))
				vm._npcFrame = 35;
			else if (choice < 80)
				vm._npcFrame = 1;
		} else if (vm._npcFrame == 17) {
			const uint choice = vm.randomVariant(100);
			if (leaving)
				vm._npcFrame = 26;
			else if (choice < 40)
				vm._npcFrame = 76;
			else if (choice < 90)
				vm._npcFrame = 26;
		} else if (vm._npcFrame == 59 || vm._npcFrame == 93 || vm._npcFrame == 30) {
			vm._npcFrame = vm._npcFrame == 30 ? 0 : 17;
		} else {
			++vm._npcFrame;
		}
		switch (vm._npcFrame) {
		case 2: case 6: case 10: case 14: case 78: case 82: case 88: case 92:
			vm._audio.playAt(121 + vm.randomVariant(4), 421, 558, 0, 128);
			break;
		case 4: case 8: case 12: case 16: case 80: case 84: case 86: case 90:
			vm._audio.playAt(121 + vm.randomVariant(4), 419, 558, 0, 128);
			break;
		default:
			break;
		}
		return;
	}
	switch (vm._npcFrame) {
	case 0: {
		if (vm._npcTalking) {
			vm._npcFrame = 55;
			break;
		}
		const uint choice = vm.randomVariant(100);
		vm._npcFrame = choice < 35 ? 1 : choice < 40 ? 21 : choice < 50 ? 35 : 0;
		break;
	}
	case 18: case 31: case 52: case 81:
		vm._npcFrame = 0;
		break;
	case 26:
		if (!vm.randomVariant(10))
			++vm._npcFrame;
		break;
	case 43:
		vm._npcFrame = vm.randomVariant(3) ? 39 : 47;
		vm._audio.playEffect(120);
		break;
	case 63:
		if (!vm._npcTalking)
			vm._npcFrame = 73;
		break;
	default:
		++vm._npcFrame;
		break;
	}
}

void Scene2060::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {90, 63, 72}, {80, 56, 64}, {73, 51, 58}, {66, 46, 53}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
	else
		RunawayScene::setupActor(vm, params, light);
}

void Scene2060::draw(RunawayEngine &vm) const {
	const uint tick = vm._roomTime / 80;
	if (vm._demo || (!vm.flag(kAteSushi) && vm._entry != 2062))
		vm.drawGraphic(12);
	else
		vm.drawGraphic(11);
	if (vm.flag(kTookOil)) vm.drawGraphic(13);
	if (vm.flag(kTookKnife)) vm.drawGraphic(14);
	if (vm._demo ? vm.flag(kTookStick) : (vm._position.y >= 495 || vm._entry == 2062))
		vm.drawGraphic(15, vm.flag(kAteSushi));
	vm.drawGraphic(7, tick);
	if (vm._entry == 2062) {
		drawShelterEnding(vm);
		vm.drawGraphic(4);
		return;
	}
	if (!vm.flag(kAteSushi))
		vm.drawGraphic(9, vm._npcFrame == 63 && vm._npcSpeaking && vm._speechIndex >= 0 ?
				63 + vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : vm._npcFrame);
	vm.drawActor();
	if (vm._position.y < 495) {
		vm.drawGraphic(5);
		if (!vm._demo)
			vm.drawGraphic(15, vm.flag(kAteSushi));
	}
	vm.drawGraphic(4);
}

bool Scene2060::readyForAnimation(RunawayEngine &vm) const {
	const RunawayEngine::Command &cmd = vm._commands.front();
	if (vm._entry == 2062) {
		if (cmd.value == 20 && cmd.x == 0)
			return vm._heldFrame == 24;
		if (cmd.value == 18)
			return !vm._npcFrame;
	}
	return true;
}

void Scene2060::startAnimation(RunawayEngine &vm) const {
	if (vm._entry == 2062) {
		if (vm._animation == 22)
			vm._endingCloseup = true;
		else if (vm._animation == 20 && !vm._animationFrame)
			vm._overlayFrame = 24;
		else if (vm._animation == 16 && vm._animationFrame == 157)
			vm._overlayFrame = 193;
	}
}

uint Scene2060::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._entry == 2062 && vm._animation >= 16 && vm._animation <= 24)
		return 80;
	return kAnimationFrameTime;
}

void Scene2060::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{24, 5, -1, 0, {50, 57, 63, 69, 75, 87, 91, 94, 97}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	if (vm._demo)
		return;

	static const AnimationCue cues[] = {
		{16, 165, 3, 3}, {16, 169, 3, 3},
		{20, 10, 150, 1}, {20, 39, 151, 1}, {20, 46, 150, 1},
		{20, 51, 151, 1}, {20, 58, 150, 1}, {20, 60, 50, 1},
		{18, 106, 125, 4}, {18, 109, 125, 4}, {18, 112, 125, 4},
		{18, 116, 125, 4}, {18, 119, 125, 4}, {18, 122, 125, 4},
		{18, 124, 125, 4}, {24, 33, 152, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

bool Scene2060::turnToSpeak(RunawayEngine &vm) const {
	if (vm._entry == 2062 || vm.flag(kAteSushi))
		return true;
	vm._npcTalking = true;
	return vm._npcFrame == 63;
}

int Scene2060::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 320 + (p.y - 435) * 135 / 185;
}

void Scene2060::adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const {
	if (action == 302 && !vm.flag(kLeftShelter))
		walk.mode = 0;
	if (id == 5 && action == 200)
		walk.mode = -1;
}

byte Scene2060::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (!vm._demo) {
		if (id == 4) return 0;
		if (id == 24) return vm.flag(kAteSushi) ? 20 : 16;
		if (vm.flag(kAteSushi)) {
			if (id == 7) return 0;
			if (id == 22) return 2;
			if (id == 23) return 12;
		}
	}
	if (id == 3 && vm.flag(kTookOil)) return 0;
	if (id == 6 && vm.flag(kTookKnife)) return 0;
	if (id == 21) return vm.flag(kTookKnife) ? 17 : 6;
	if (id == 4 && vm.flag(kTookStick)) return 0;
	if (id == 24) return vm.flag(kTookStick) ? 2 : 4;
	if (id == 22 || id == 23) return 7;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene2060::canSkipExit(const RunawayEngine &vm, byte id) const {
	return id == 1 && vm.flag(kLeftShelter);
}

bool Scene2060::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the shelter door.
		vm.say(1, vm.flag(kLeftShelter) ? 1 : 0);
		break;
	case 302: // Leave the shelter.
		if (!vm.flag(kLeftShelter))
			vm.say(2);
		vm.setFlag(kLeftShelter);
		vm.approach(-200, 590, 0xff, false);
		vm.effect(94);
		vm.goTo(vm.isDemo() ? 2072 : 2073);
		break;
	case 303: // Look at the fireplace.
		vm.say(3, vm.randomVariant(3));
		break;
	case 306: // Take the oil can.
		vm.say(6);
		vm.approach(551, 448, 0);
		vm.reach(6, 4);
		vm.changeFlag(kTookOil);
		vm.showItem(kOilCan);
		vm.say(6, 1);
		vm.hideItem();
		break;
	case 309: // Look at the firewood.
		vm.say(9, vm.randomVariant(2));
		break;
	case 315: // Look at the frying pan.
	case 318: // Take the bucket.
	case 323: // Look at the bunk bed.
	case 333: // Look at the kitchen cabinet.
		vm.say(action - 299, vm.randomVariant(2));
		break;
	case 310: // Take some firewood.
		vm.say(10, vm.has(kFirewood) ? 2 : 0);
		if (!vm.has(kFirewood)) {
			vm.approach(863, 504, 1);
			vm.reach(4, 5);
			vm.showItem(kFirewood);
			vm.say(10, vm.has(kChopsticks) || vm.flag(kDeliveredSticks) ? 3 : 1);
			vm.hideItem();
		}
		break;
	case 312: // Take the knife.
		vm.say(12);
		vm.reach(5, 5);
		vm.changeFlag(kTookKnife);
		vm.showItem(kKnife);
		vm.say(12, 1);
		vm.hideItem();
		break;
	case 313: // Look at Joshua.
		if (vm.isDemo()) {
			const bool metWazowski = vm.flag(kMetWazowski);
			const uint roll = vm.randomVariant(100);
			if (roll < (metWazowski ? 33u : 50u))
				vm.say(13);
			else
				vm.say(61, metWazowski && roll >= 66);
		} else {
			const bool askedForSushi = vm.flag(kJoshuaTalks);
			const bool needsSalmon = vm.flag(kAskedSushiRecipe) && !vm.flag(kCaughtSalmon) && !vm.flag(kDeliveredSalmon);
			const bool extra = vm.restoredContentEnabled() && (!askedForSushi || needsSalmon);
			const uint variant = vm.randomVariant(extra ? 3 : 2);
			if (variant == 2)
				vm.say(61, askedForSushi);
			else
				vm.say(13, (askedForSushi ? 2 : 0) + variant);
		}
		break;
	case 314: // Talk to Joshua.
		if (vm.isDemo()) {
			askJoshuaHowHeFeels(vm);
		} else {
			vm.say(15, vm.flag(kMetJoshua) != 0);
			vm.approach(560, 463, 1);
			vm.converse();
		}
		break;
	case 316: // Take the frying pan.
		vm.say(17);
		vm.say(17, 1 + vm.randomVariant(2));
		break;
	case 317: // Look in the bucket.
		if (!vm.flag(kLookedBucket)) {
			vm.say(18);
			vm.approach(126, 485, vm.isDemo() ? 7 : 0);
			if (!vm.isDemo())
				vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(18, 1);
			vm.setFlag(kLookedBucket);
		} else {
			vm.say(18, 2);
		}
		break;
	case 319: // Look at the books.
	case 320: // Take the books.
		if (!vm.flag(kLookedBooks)) {
			vm.say(20);
			vm.approach(863, 504, 1);
			if (!vm.isDemo())
				vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(20, 1);
			vm.setFlag(kLookedBooks);
		} else if (action == 319) {
			vm.say(20, 2);
		}
		if (action == 320)
			vm.say(21);
		break;
	case 324: // Use the bunk bed.
		vm.say(25);
		vm.approach(vm.position().x, vm.position().y, 4);
		if (vm.isDemo())
			vm.say(76);
		else if (vm.restoredContentEnabled() && vm.flag(kAteSushi))
			vm.say(63);
		else if (vm.restoredContentEnabled() && vm.randomVariant(2))
			vm.say(vm.randomVariant(2) ? 63 : 76);
		else
			vm.say(25, 1);
		break;
	case 327: // Look at the cup.
		if (vm.position() != Common::Point(520, 450)) {
			vm.say(28);
			vm.approach(520, 450, 0);
		}
		vm.say(28, 1);
		break;
	case 329: // Look at the bottle.
	case 330: // Take the bottle.
		if (vm.isDemo())
			return false;
		if (!vm.flag(kSawCupboardBottle)) {
			vm.say(30);
			vm.approach(485, 452, 0);
			vm.setFlag(kSawCupboardBottle);
			vm.say(30, 1);
		} else if (action == 329) {
			vm.say(30, 1);
		}
		if (action == 330)
			vm.say(31);
		break;
	case 334: // Take bottles from the cabinet.
		if (vm.isDemo())
			return false;
		if (!vm.flag(kCheckedCupboard)) {
			vm.approach(242, 480, 0);
			vm.moveHead(RunawayHeadMovement::kUp, 1);
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.setFlag(kCheckedCupboard);
		}
		vm.say(35);
		break;
	case 337: // Look at the tunic.
		if (vm.randomVariant(2)) {
			vm.say(36);
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(36, 1);
		} else {
			vm.say(36, 2);
		}
		break;
	case 342: { // Throw another item into the fireplace.
		const uint choice = vm.randomVariant(5);
		vm.say(41, choice == 0 ? 0 : choice < 3 ? 1 : 2);
		break;
	}
	case 343: // Cook the salmon in the fireplace.
		vm.say(42);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(42, 1);
		break;
	case 345: // Give Joshua the salmon.
		vm.say(44, vm.flag(kJoshuaTalks) != 0);
		break;
	case 338: // Take the tunic.
	case 339: // Look at the leftover sushi.
	case 340: // Eat the leftover sushi.
		vm.say(action - 301, vm.randomVariant(2));
		break;
	case 350: // Look at the hockey stick.
		vm.say(64);
		vm.setFlag(kSawStick);
		break;
	case 351: // Take the hockey stick.
		if (!vm.flag(kSawStick))
			vm.say(64);
		vm.reach(5, 0);
		vm.changeFlag(kTookStick);
		vm.showItem(kStick);
		vm.say(65);
		vm.hideItem();
		break;
	default:
		return false;
	}
	return true;
}

void Scene2060::beginDialogue(RunawayEngine &vm, uint variant) const {
	if (variant) {
		vm.enableQuestion(60, variant == 2);
		vm.enableQuestion(61, variant >= 3 && variant <= 5);
		vm.enableQuestion(62, variant == 2);
		vm.enableQuestion(63, variant == 2);
		vm.enableQuestion(64, variant == 3 && vm.flag(kMetWazowski));
		vm.enableQuestion(65, variant == 3);
		vm.enableQuestion(66, variant == 4);
		vm.enableQuestion(67, variant == 5);
		vm.enableQuestion(25, vm.flag(kMetJoshua) == 2 && vm.randomVariant(2));
		vm.setAnswer(68, variant == 2 ? 68 : variant == 3 ? 69 : 70);
		vm.setFlag(kMetJoshua, 2);
		return;
	}
	// Offer the demo conversation just before the regular farewell.
	if (!vm.flag(kMetJoshua))
		vm.setFlag(kMetJoshua);
	else if (vm._restoredContent)
		vm._topics.insert_at(5, Topic{0, 6, 0, 1, 255, true, true});
	vm.enableQuestion(13, vm.flag(kMetWazowski) && !vm.flag(kJoshuaTalks));
	vm.enableQuestion(14, vm.flag(kJoshuaTalks));
	vm.enableQuestion(17, vm.flag(kJoshuaTalks) == 2);
	vm.enableQuestion(38, !vm.flag(kMetWazowski));
}

uint Scene2060::topicRow(const RunawayEngine &, const Topic &topic) const {
	return topic.answer == 255 ? 62 : 80;
}

void Scene2060::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	if (topic.answer == 255) {
		askJoshuaHowHeFeels(vm);
		return;
	}
	vm.say(80, topic.question);
	vm.reply(90, vm.chapterFourAnswer(topic));
	switch (topic.question) {
	case 14:
		vm.say(80, 15);
		vm.reply(90, 15);
		vm.say(80, 16);
		vm.reply(90, 16);
		break;
	case 17:
		vm.say(80, 18);
		vm.reply(90, 18);
		break;
	case 22:
		vm.say(80, 23);
		vm.reply(90, 23);
		break;
	case 33:
		vm.say(80, 34);
		vm.reply(90, 34);
		vm.say(80, 35);
		vm.reply(90, 35);
		if (vm.flag(kJoshuaTalks) < 2)
			vm.setFlag(kJoshuaTalks, vm.flag(kJoshuaTalks) + 1);
		vm.say(80, vm.flag(kJoshuaTalks) == 1 ? 36 : 37);
		break;
	default:
		break;
	}
	vm._page = topic.next;
	if (vm._page != 255)
		vm.converse(255);
}

void Scene2060::askJoshuaHowHeFeels(RunawayEngine &vm) {
	// Meeting Joshua in the regular conversation only sets kMetJoshua to 1.
	const bool repeat = vm.flag(kMetJoshua) == 2;
	const uint variant = repeat ? 2 + vm.randomVariant(4) : 2;
	if (!repeat)
		vm.say(62);
	vm.say(62, 1);
	vm.reply(62, variant);
	vm.converse(variant);
}

void Scene2060::drawShelterEnding(RunawayEngine &vm) {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (!vm._endingCloseup) {
		vm.drawGraphic(18, bank == 18 ? frame : vm._npcFrame);
		if (!vm._demo && bank == 16 && frame <= 36)
			vm.drawGraphic(20);
		if (bank == 16) {
			if (!vm._animation && frame == 72 && !vm._npcSpeaking && vm._speechIndex >= 0)
				vm.drawGraphic(16, 73 + vm._audio.mouth(vm._system->getMillis() - vm._speechStart));
			else if (!vm._animation && frame == 193)
				vm.drawGraphic(16, vm._overlayFrame);
			else
				vm.drawGraphic(16, frame);
		} else if (bank == 20) {
			vm.drawGraphic(16, MAX<uint>(24, vm._overlayFrame));
			vm.drawGraphic(20, frame);
		} else {
			vm.drawGraphic(16, vm._overlayFrame);
		}
	} else {
		const byte mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
		vm.drawGraphic(24, bank == 24 ? frame : vm._npcSpeaking ? 3 + mouth : 3);
		vm.drawGraphic(22, bank == 24 ? frame - 8 : !vm._npcSpeaking ? mouth : 0);
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
