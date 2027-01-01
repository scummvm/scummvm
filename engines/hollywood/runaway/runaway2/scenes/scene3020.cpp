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

class Scene3020 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void escortToCamp(RunawayEngine &vm, bool firstVisit);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"HIGHWAY", {0, 590}, {0, 590}, 301, 302, 0, 0, 4, 4, "FOLLOW THE NORTHBOUND HIGHWAY"},
	{"HIGHWAY", {2163, 484}, {2163, 484}, 303, 304, 0, 0, 4, 4, "FOLLOW THE SOUTHBOUND HIGHWAY"},
	{"MILITARY CAMP", {0, 0}, {430, 180}, 305, 306, 0, -1, 1, 4, "GO TO CAMP"},
	{"LAKE", {0, 0}, {856, 155}, 307, 308, 0, 0, 1, 4, nullptr},
	{"BILLBOARD", {0, 0}, {406, 342}, 321, 322, 0, 0, 1, 2, nullptr},
	{"HUMMER", {0, 0}, {747, 313}, 309, 310, 0, 0, 1, 2, "HOP INTO HUMMER"},
	{"TANK", {0, 0}, {1032, 259}, 311, 312, 0, 0, 1, 2, "GET INTO TANK"},
	{"HUMMER", {0, 0}, {1278, 416}, 313, 314, 0, 0, 1, 2, "BORROW HUMMER"},
	{"MILITARY VEHICLES", {0, 0}, {1627, 300}, 315, 316, 0, 0, 1, 4, "APPROACH THE MILITARY VEHICLES"},
	{"SOLDIER", {1188, 432}, {1278, 416}, 317, 318, 0, 1, 3, 3, "SPEAK WITH SOLDIER"},
	{"POLE", {0, 0}, {340, 460}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {524, 423}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {734, 400}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {934, 394}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1532, 398}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1737, 422}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1886, 409}, 319, 320, 0, 0, 1, 2, nullptr},
	{"POLE", {0, 0}, {1990, 402}, 319, 320, 0, 0, 1, 2, nullptr}
};

const Response kResponses[] = {
	// Both fragments of the billboard refusal (327) are in take 0. Take 1 is missing.
	{322, 22}, // Take the billboard.
	{326, 26}, // Give the soldier the chalk.
	{327, 27}, // Write on the billboard with chalk.
	{329, 29}, // Use the metal detector on a motion detector.
	{330, 30}, // Use the metal detector on the soldier.
	{331, 31}, // Use the steel cable on a motion detector.
	{333, 33} // Use Aolani on the soldier.
};

const Topic kTopics[] = {
	{0, 0, 255, 0, 0, true, false},
	{0, 1, 0, 2, 2, false, true},
	{0, 2, 0, 3, 2, false, true},
	{0, 3, 0, 4, 2, false, true},
	{0, 4, 0, 5, 1, false, true},
	{0, 5, 0, 6, 1, false, true},
	{0, 6, 255, 7, 7, true, false}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation},
	{16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation}, {20, RoomGraphic::kAnimation},
	{22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation}, {26, RoomGraphic::kAnimation},
	{28, RoomGraphic::kAnimation}, {30, RoomGraphic::kAnimation}, {32, RoomGraphic::kAnimation},
	{34, RoomGraphic::kAnimation}, {36, RoomGraphic::kAnimation}, {38, RoomGraphic::kAnimation},
	{40, RoomGraphic::kAnimation}, {42, RoomGraphic::kAnimation}, {44, RoomGraphic::kAnimation},
	{46, RoomGraphic::kPatch}, {47, RoomGraphic::kMask}, {48, RoomGraphic::kPatch}, {49, RoomGraphic::kAnimation},
	{51, RoomGraphic::kAnimation}
};

static const Scene3020 kHighwayScene;

const Room kScene3020 = {
	kHighway, 2164, 600, 53, {100, 0, 1040, 0},
	kHotspots, ARRAYSIZE(kHotspots), nullptr, 0, kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kHighwayScene
};

void Scene3020::init(RunawayEngine &vm, bool) const {
	vm._npcFrame = vm._entry == 3020 ? 54 : 33;
	vm._trafficFrame[0] = vm._trafficFrame[1] = vm._turretFrame = 0;
	vm._feltonFrame = vm._entry == 3020 ? 54 : 53;
	vm._feltonPaused = false;
	vm._flagFrames[0] = 2;
	vm._flagFrames[1] = vm._flagFrames[2] = vm._gunFrames[0] = vm._gunFrames[1] = 0;
}

void Scene3020::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3020) {
		vm._position = Common::Point(0, 599);
		vm._facing = 1;
		vm.movie(51);
		vm.say(0);
		vm.effect(126);
		vm.startWalk(269, 512, 1);
		vm.reply(0, 2, 25);
		vm.waitForWalk();
		vm.say(0, 3);
		vm.reply(0, 4, 25);
		vm.animate(49, 0, 13);
		vm.animate(49, 14, 56, true);
		vm.say(0, 19);
		vm.say(0, 5);
		vm.panTo(360, 0, 1200);
		vm.reply(0, 6, 25);
		vm.say(0, 7);
		vm.reply(0, 8, 25);
		vm.animate(4, 55, 64);
		vm.reply(0, 1, 25);
		vm.panTo(100, 0, 1200);
		vm.animate(49, 67, 84);
		vm.approach(1188, 432, 1);
		vm.say(0, 9);
		vm.reply(0, 10, 25);
		escortToCamp(vm, true);
	} else if (entry == 3021) {
		vm._position = Common::Point(2163, 480);
		vm._facing = 5;
		vm.approach(1865, 460, 5);
	} else {
		vm.setFlag(kMetColonel);
		vm._position = Common::Point(1241, 422);
		vm._facing = 3;
		vm.approach(1323, 464, 3);
		if (!vm.flag(kSawHighway)) {
			vm.say(0, 16);
			vm.say(0, 17);
			vm.receive(kLittleDemon, 0, 18);
			if (vm._restoredContent)
				vm.say(0, 20);
			vm.changeFlag(kSawHighway);
		}
	}
}

void Scene3020::update(RunawayEngine &vm, uint elapsed) const {
	// The two vehicles, the turret and the line of poles run on a 40 ms clock.
	for (uint tick = (vm._roomTime - elapsed) / 40; tick < vm._roomTime / 40; ++tick) {
		if (tick & 1) {
			for (uint i = 0; i < ARRAYSIZE(vm._flagFrames); ++i) {
				if (vm._flagFrames[i] || !vm.randomVariant(i ? 100 : 20))
					vm._flagFrames[i] = (vm._flagFrames[i] + 1) % (i ? 36 : 123);
			}

			// Both guns track Brian, one frame per tick.
			const int x = vm._position.x;
			const int target[] = {
				x <= 300 ? 0 : x <= 740 ? (x - 300) / 23 + 1 : x < 1200 ? (x - 740) * 2 / 19 + 21 : 70,
				x <= 500 ? 0 : x <= 1300 ? (x - 500) / 23 : x < 1800 ? (x - 1300) / 14 + 35 : 70
			};
			for (uint i = 0; i < ARRAYSIZE(vm._gunFrames); ++i) {
				if (vm._gunFrames[i] != target[i])
					vm._gunFrames[i] += vm._gunFrames[i] < target[i] ? 1 : -1;
			}
		}
		for (uint i = 0; i < ARRAYSIZE(vm._trafficFrame); ++i) {
			uint &frame = vm._trafficFrame[i];
			if (!frame && vm.randomVariant(i ? 250 : 150))
				continue;
			vm._audio.updateTraffic(i, ++frame);
			if (frame == (i ? 654U : 356U))
				frame = 0;
		}

		if (vm._turretFrame % 40 || !vm.randomVariant(150)) {
			if (vm._turretFrame == 4 || vm._turretFrame == 44)
				vm._audio.playAt(vm._turretFrame == 4 ? 122 : 123, 1037, 100, 220, 255);
			vm._turretFrame = (vm._turretFrame + 1) % 80;
		}

		static const int poles[][3] = {
			{2061, 20, 353}, {2002, 40, 358}, {1904, 60, 357}, {1741, 80, 363}, {1539, 100, 346},
			{920, 100, 345}, {732, 80, 339}, {523, 60, 361}, {342, 40, 395}, {122, 20, 392}
		};
		const uint step = tick % 125;
		if (!(step & 1) && step / 2 < ARRAYSIZE(poles)) {
			const int *pos = poles[step / 2];
			vm._audio.playAt(120 + vm.randomVariant(2), pos[0], pos[1], pos[2], 102);
		}
	}
}

void Scene3020::advance(RunawayEngine &vm) const {
	// Felton lowers his weapon after the first challenge and steps aside for Brian.
	if (vm._feltonFrame >= 71 && vm._npcFrame == 146) {
		if (vm._feltonFrame < 88)
			++vm._feltonFrame;
	} else if (vm._entry == 3020) {
		if (vm._feltonFrame == 71)
			vm._feltonFrame = 0;
		else if (vm._feltonFrame != 53 && (vm._feltonFrame != 54 || (vm._panDuration && vm._panEnd.x == 100)))
			++vm._feltonFrame;
	} else if (!vm.randomVariant(30)) {
		vm._feltonPaused = !vm._feltonPaused;
	} else if (!vm._feltonPaused) {
		vm._feltonFrame = (vm._feltonFrame + 1) % 54;
	}

	if (vm._animation == 4 || vm._entry == 3020 || vm._npcFrame > 52)
		return;
	if (vm._npcTalking) {
		if (vm._npcFrame)
			--vm._npcFrame;
		return;
	}

	// The sentry sometimes pauses midway through a turn, then continues or turns back.
	if (vm._npcFrame == 0 || vm._npcFrame == 33) {
		if (vm.randomVariant(30))
			return;
		vm._npcDirection = 1;
		vm._npcHold = !vm.randomVariant(4);
	} else if ((vm._npcFrame == 12 || vm._npcFrame == 43) && vm._npcHold) {
		if (vm.randomVariant(20))
			return;
		vm._npcDirection = vm.randomVariant(2) ? 1 : -1;
	}
	vm._npcFrame = (vm._npcFrame + vm._npcDirection) % 53;
}

void Scene3020::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (light <= 3)
		memset(params.light, 100 - 10 * light, 3);
}

void Scene3020::draw(RunawayEngine &vm) const {
	const uint tick = vm._roomTime / 60;
	vm.drawGraphic(38, vm._trafficFrame[0]);
	vm.drawGraphic(40, vm._trafficFrame[1]);
	vm.drawGraphic(26, vm._flagFrames[0]);
	vm.drawGraphic(28, vm._flagFrames[1]);
	vm.drawGraphic(32, vm._flagFrames[2]);
	vm.drawGraphic(44, tick);
	vm.drawGraphic(42, vm._turretFrame <= 40 ? vm._turretFrame : 80 - vm._turretFrame);
	vm.drawGraphic(34, vm._feltonFrame);
	vm.drawGraphic(30, vm._gunFrames[0]);
	vm.drawGraphic(36, vm._gunFrames[1]);
	const int step = vm._roomTime % 5000 / 40;
	for (int bank = 6; bank <= 24; bank += 2) {
		const int pole = step - (24 - bank) + 1;
		vm.drawGraphic(bank, pole >= 1 && pole <= 9 ? pole : 0);
	}
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	uint soldier = bank == 4 ? frame : vm._npcFrame;
	if (vm._npcSpeaking && vm._speechIndex >= 0 && vm._speechColor == 25 && soldier <= 64) {
		const uint mouth = vm._audio.mouth(vm._system->getMillis() - vm._speechStart);
		const uint pose = soldier == 64 ? 64 : soldier == 54 ? 54 : 0;
		soldier = mouth ? (pose == 64 ? 177 : pose == 54 ? 168 : 159) + mouth : pose;
	}
	vm.drawGraphic(4, soldier);
	if (soldier >= 125 && soldier < 147)
		vm.drawGraphic(46);
	if (bank == 49 || (bank == 4 && vm._position.x == 269)) {
		uint brian = bank == 49 ? frame : 56;
		if (brian == 56 && !vm._npcSpeaking && vm._speechIndex >= 0)
			brian += vm._audio.mouth(vm._system->getMillis() - vm._speechStart);
		vm.drawGraphic(49, brian);
	} else {
		vm.drawBrian();
	}
	vm.drawGraphic(47);
	vm.drawGraphic(48, 0, 50 - vm._camera.x / 2);
}

uint Scene3020::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 4)
		return 80;
	return kAnimationFrameTime;
}

void Scene3020::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{4, 1, 1188, 432, {70, 76, 82, 83, 89, 95, 100, 106, 114, 121, 128, 134, 137, 157}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

void Scene3020::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 4)
		vm._npcFrame = vm._animationLast;
}

bool Scene3020::turnToSpeak(RunawayEngine &vm) const {
	const uint color = vm._commands.front().x;
	if (color == 26) {
		vm._feltonFrame = 71;
	} else if (color == 25) {
		if (vm._entry == 3020)
			return !vm._walk.active() || vm._position.x > 110;
		if (vm._npcFrame <= 52) {
			vm._npcTalking = true;
			return !vm._npcFrame;
		}
	}
	return true;
}

int Scene3020::actorHeight(const RunawayEngine &, Common::Point p) const {
	return p.y > 432 ? 150 + (p.y - 433) * 60 / 143 : 149 + (p.y - 432) * 50 / 53;
}

Common::U32String Scene3020::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id >= 11 && id <= 18 && vm.flag(kSawPoles))
		return vm._strings.translate("MOTION DETECTOR");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene3020::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 19)
		return 11;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene3020::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && vm.flag(kUsedWestHighway)) || (id == 2 && vm.flag(kUsedEastHighway)) ||
			(id == 3 && vm.flag(kVisitedCamp));
}

Combination Scene3020::itemAction(const RunawayEngine &vm, byte id) const {
	const Combination result = RunawayScene::itemAction(vm, id);
	if (result.action != 1 || result.caption)
		return result;

	if (id == 3 || id == 4) {
		if (id == 3 && vm._selected == kLittleDemon)
			return {vm.restoredAction(332), nullptr};
		if (vm._selected >= kMetalDetector && vm._selected <= kTurtleShell && vm._selected != kAolani)
			return {vm.restoredAction(id == 3 ? 328 : 323), "THROW # AT @"};
	} else if (id == 5 && vm._selected == kChalk) {
		return {vm.restoredAction(327), nullptr};
	} else if (id == 10) {
		switch (vm._selected) {
		case kMetalDetector: return {vm.restoredAction(330), nullptr};
		case kPhotoToken: return {vm.restoredAction(324), "GIVE # TO SOLDIER"};
		case kBeerBottle: case kCigarHolder: return {1, "GIVE # TO SOLDIER"};
		case kBogusLeg: return {vm.restoredAction(325), nullptr};
		case kChalk: return {vm.restoredAction(326), vm._restoredContent ? "GIVE # TO SOLDIER" : nullptr};
		case kAolani: return {vm.restoredAction(333), nullptr};
		default: break;
		}
	} else if (id >= 11 && id <= 18 && vm.flag(kSawPoles)) {
		if (vm._selected == kMetalDetector)
			return {vm.restoredAction(329), nullptr};
		if (vm._selected == kSteelCable)
			return {vm.restoredAction(331), nullptr};
	}
	return result;
}

const char *Scene3020::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (!use && id == 1)
		return "LOOK AT THE NORTHBOUND HIGHWAY";
	if (!use && id == 2)
		return "LOOK AT THE SOUTHBOUND HIGHWAY";
	if (use && id == 3 && vm.flag(kQuestionedSoldier))
		return "ASK FOR PERMISSION TO ENTER CAMP";
	return nullptr;
}

bool Scene3020::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look north along the highway.
		vm.say(1, vm.flag(kVisitedBeach));
		break;
	case 302: // Follow the highway north.
		if (!vm.flag(kVisitedBeach)) {
			vm.say(2, 1);
		} else {
			if (!vm.flag(kUsedWestHighway)) {
				vm.say(2);
				vm.setFlag(kUsedWestHighway);
			}
			vm.approach(0, 590, 5);
			vm.goTo(3160);
		}
		break;
	case 303: // Look south along the highway.
		vm.say(3, vm.flag(kVisitedBeach));
		break;
	case 304: // Follow the highway south.
		if (!vm.flag(kUsedEastHighway)) {
			vm.say(4);
			vm.setFlag(kUsedEastHighway);
		}
		vm.approach(2163, 484, 1);
		vm.goTo(vm.flag(kVisitedBeach) ? 3160 : 3150);
		break;
	case 305: // Look at the military camp.
		vm.say(5, vm.randomVariant(2));
		break;
	case 306: // Approach the camp or ask permission to enter.
		if (vm.skippingExit()) {
			vm.say(6, 4);
			vm.goTo(3190);
		} else if (!vm.flag(kQuestionedSoldier)) {
			vm.say(6, vm.randomVariant(2));
		} else if (vm.flag(kQuestionedSoldier) == 1) {
			vm.say(6, 2);
			vm.approach(1188, 432, 1);
			vm.say(6, 3);
			vm.changeFlag(kQuestionedSoldier, 2);
			vm.converse();
		} else {
			vm.approach(1188, 432, 1);
			vm.converse();
		}
		break;
	case 307: // Look at the lake.
		vm.say(7, vm.randomVariant(2));
		break;
	case 308: // Go to the lake.
		vm.say(8, vm.randomVariant(2));
		break;
	case 309: // Look at the first Hummer.
		vm.say(9, vm.randomVariant(2));
		break;
	case 310: // Get into the first Hummer.
		vm.say(10, vm.randomVariant(2));
		break;
	case 311: // Look at the tank.
		vm.say(11, vm.randomVariant(2));
		break;
	case 312: // Get into the tank.
		vm.say(12, vm.randomVariant(2));
		break;
	case 313: // Look at the second Hummer.
		vm.say(13, vm.randomVariant(2));
		break;
	case 314: // Borrow the second Hummer.
		vm.say(14, vm.randomVariant(2));
		break;
	case 315: // Look at the military vehicles.
		vm.say(15, vm.randomVariant(2));
		break;
	case 316: // Approach the military vehicles.
		vm.say(16);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(16, 1);
		vm.say(16, 2);
		break;
	case 317: // Look at the soldier.
		vm.say(17, vm.randomVariant(2));
		break;
	case 318: // Talk to the soldier.
		if (vm.restoredContentEnabled()) {
			vm.say(18);
			vm.reply(18, 1, 25);
		}
		vm.converse();
		break;
	case 319: // Inspect a pole for motion detectors.
		vm.say(19, vm.flag(kSawPoles) ? 1 + vm.randomVariant(4) : 0);
		vm.setFlag(kSawPoles);
		break;
	case 320: // Take a pole or motion detector.
		if (!vm.flag(kSawPoles)) {
			vm.say(19);
			vm.setFlag(kSawPoles);
		}
		vm.say(20, vm.randomVariant(5));
		break;
	case 321: // Read the billboard.
		vm.say(21, vm.randomVariant(2));
		break;
	case 323: // Throw an item into the lake.
		vm.say(23, vm.randomVariant(3));
		break;
	case 324: // Give the photo token to the soldier.
		vm.say(24, vm.randomVariant(2));
		break;
	case 325: // Use the bogus leg on the soldier.
		vm.say(25);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(25, 1);
		break;
	case 328: // Throw an item at the camp.
		vm.say(28, vm.randomVariant(2));
		break;
	case 332: { // Send Little Demon into the camp.
		const uint variant = vm.randomVariant(3);
		// Both releases number the first half of this reply 30231010 instead of 30232010.
		if (variant == 1)
			vm.say(31, 1);
		vm.say(32, variant);
		break;
	}
	default: return false;
	}
	return true;
}

void Scene3020::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(2 + vm.randomVariant(3));
	if (!vm.randomVariant(10))
		vm.enableQuestion(5 + vm.randomVariant(2));
}

void Scene3020::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	if (topic.question == 5 || topic.question == 6) {
		// Brian thinks better of insulting the soldier.
		vm.say(80, 7);
		vm.reply(90, 7, 25);
		vm._page = 255;
		return;
	}
	vm.say(80, topic.question);
	vm.reply(90, topic.answer, 25);
	if (topic.answer == 2 && !vm.flag(kQuestionedSoldier))
		vm.setFlag(kQuestionedSoldier);
	if (!topic.question)
		escortToCamp(vm, false);
}

void Scene3020::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(7);
}

void Scene3020::escortToCamp(RunawayEngine &vm, bool firstVisit) {
	vm.approach(1188, 432, 0);
	if (firstVisit) {
		vm.animate(4, 65, 69);
		vm.animate(4, 70, 146, true);
	} else {
		vm.animate(4, 147, 149);
		vm.animate(4, 150, 159, true);
	}
	vm.reply(0, 11, 25);
	if (firstVisit) {
		vm.reply(0, 12, 25);
	} else {
		vm.continueAnimation(4, 73, 146);
		vm.reply(90, 1, 25);
	}
	vm.delay(3000);
	vm.reply(0, 13, 25);
	vm.startWalk(1125, 384, 7);
	vm.reply(0, 15, 26);
	vm.waitForWalk();
	vm.goTo(3190);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
