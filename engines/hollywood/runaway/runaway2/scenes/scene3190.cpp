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

class Scene3190 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	uint topicRow(const RunawayEngine &vm, const Topic &topic) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void leaveMilitaryCamp(RunawayEngine &vm);
};

namespace {

enum CampEvent {
	kReturnedWithOrders = 1,
	kTriedLeavingPost = 2,
	kUsedNotebook = 4
};

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TANKS", {0, 0}, {383, 414}, 301, 302, 0, 0, 1, 2, nullptr},
	{"BOXES", {0, 0}, {1150, 440}, 303, 304, 0, 0, 1, 2, nullptr},
	{"HELMET", {0, 0}, {1150, 440}, 305, 306, 0, 0, 1, 2, nullptr},
	{"TELEPHONE", {0, 0}, {790, 480}, 307, 308, 0, 0, 1, 2, nullptr},
	{"MUG WITH PENS", {0, 0}, {920, 500}, 309, 310, 0, 0, 1, 2, nullptr},
	{"NOTEBOOK", {831, 535}, {864, 500}, 311, 312, 0, 0, 1, 2, "WRITE ON THE #"},
	{"THERMOS", {0, 0}, {1150, 440}, 313, 314, 0, 0, 1, 2, nullptr},
	{"SIGN", {0, 0}, {750, 410}, 315, 316, 0, 0, 1, 2, nullptr},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"TENT ENTRANCE", {375, 312}, {221, 352}, 319, 320, 0, 0, 1, 4, "ENTER THE TENT"},
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"REST OF THE CAMP", {0, 0}, {1366, 599}, 322, 323, 0, 0, 4, 4, "TAKE A STROLL THROUGH THE CAMP"}
};

const ItemAction kItems[] = {
	{kLittleDemon, 1, 326, "RELEASE # AMONG THE @"}, // Release Little Demon among the tanks.
	{kMetalDetector, 2, 327, nullptr}, // Search the boxes with the metal detector.
	{kButter, 4, 329, "STICK @ WITH #"}, // Smear butter on the telephone.
	{kTalc, 4, 330, "DUST # OVER THE @"}, // Dust the telephone with talcum powder.
	{kCoordinates, 6, 332, "RETURN # TO @"}, // Put the coordinates back in the notebook.
	{kAolani, 7, 333, "REVIVE # USING COFFEE"}, // Revive Aolani with coffee.
	{kLittleDemon, 10, 325, "RELEASE # IN THE COLONEL'S TENT"} // Release Little Demon in the colonel's tent.
};

const Response kResponses[] = {
	{326, 24}, // Release Little Demon among the tanks.
	{327, 25}, // Search the boxes with the metal detector.
	{329, 27} // Smear butter on the telephone.
};

const Topic kTopics[] = {
	{0, 0, 255, 0, 0, true, true},
	{0, 1, 255, 2, 2, false, true},
	{0, 2, 255, 4, 4, false, true},
	{0, 3, 255, 5, 5, true, true},
	{0, 4, 255, 6, 6, true, true},
	{0, 5, 255, 7, 7, false, true},
	{0, 6, 255, 8, 8, true, false}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}
};

static const Scene3190 kMilitaryCampScene;

const Room kScene3190 = {
	kMilitaryCamp, 1468, 700, 14, {0, 0, 344, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 0, 60, kMilitaryCampScene
};

void Scene3190::enter(RunawayEngine &vm, uint entry) const {
	// Leslie reports each order on the visit after Brian writes it.
	if (vm.flag(kWroteOrders) == 1)
		vm.setFlag(kWroteOrders, 2);
	if (vm.flag(kOrderedSearch) == 1)
		vm.setFlag(kOrderedSearch, 2);
	vm._roomTimer = (25 + vm.randomVariant(10)) * 1000;
	vm._campPhoneCaption = vm.randomVariant(2);
	vm.setFlag(kVisitedCamp, entry == 3191);
	vm._position = Common::Point(790, 555);
	vm._facing = 1;
	if (entry == 3191)
		return;

	vm._position = Common::Point(1467, 699);
	vm._facing = 7;
	if (!vm.flag(kMetColonel)) {
		vm.animate(6, 38, 76, true);
		vm.reply(0, 0, 26);
		vm.effect(174 + vm.randomVariant(5));
		vm.delay(1000);
		vm.reply(0, 1, 37);
		vm.animate(6, 201, 206);
		vm.reply(0, 2, 37);
		vm.effect(174 + vm.randomVariant(5));
		vm.delay(1000);
		vm.animate(6, 205, 201);
		vm.reply(0, 3, 37);
		vm.startWalk(790, 555, 1);
		vm.effect(174 + vm.randomVariant(5));
		vm.delay(1000);
		vm.animate(6, 11, 20);
		vm.reply(0, 5, 37);
		vm.effect(174 + vm.randomVariant(5));
		vm.animate(6, 38, 76);
		vm.reply(0, 6, 37);
		vm.effect(174 + vm.randomVariant(5));
		vm.animate(6, 38, 76);
		vm.waitForWalk();
		vm.animate(6, 77, 106);
		vm.reply(0, 7, 37);
		vm.say(0, 8);
		vm.reply(0, 9, 37);
		vm.animate(6, 149, 200);
		vm.reply(0, 10, 37);
		vm.reply(0, 11, 36);
		vm.reply(0, 12, 37);
		vm.reply(0, 13, 36);
		vm.reply(0, 14, 37);
		vm.reply(0, 15, 36);
		vm.reply(0, 16, 36);
	} else {
		// On later visits Leslie can already be away from the telephone.
		if (vm.randomVariant(100) < 70) {
			vm.animate(6, 38, 76, true);
			vm.reply(0, 22, 26);
			vm.animate(6, 201, 206);
			vm.reply(0, 23 + vm.randomVariant(2), 37);
			const uint voice = vm.randomVariant(5);
			vm.effect(174 + voice);
			vm.delay(1000);
			vm.animate(6, 205, 201);
			vm.reply(0, 3, 37);
			vm.startWalk(790, 555, 1);
			vm.delay(500);
			const uint gesture = vm.randomVariant(100);
			if (gesture < 30) {
				vm.animate(6, 11, 20);
			} else if (gesture < 60) {
				vm.animate(6, 21, 37);
			} else {
				vm.effect(174 + (voice + 1 + vm.randomVariant(4)) % 5);
				vm.delay(1000);
				vm.reply(0, gesture < 80 ? 4 : 5, 37);
			}
			const uint answer = vm.randomVariant(100);
			vm.reply(0, answer < 35 ? 6 : answer < 70 ? 25 : 26, 37);
			vm.animate(6, 38, 76);
			vm.waitForWalk();
			vm.animate(6, 77, 106);
		} else {
			vm._npcFrame = 110;
			vm.reply(0, 22, 26);
			vm.delay(500);
			vm.startWalk(790, 555, 1);
			vm.animate(6, 111, 129);
			vm.waitForWalk();
			vm.animate(6, 130, 138);
		}
		vm.reply(0, 27 + vm.randomVariant(3), 37);
		vm.reply(0, 30, 37);
		vm.animate(6, 149, 200);
		vm.reply(0, 31, 37);
		vm.reply(0, 32 + vm.randomVariant(4), 36);
		vm.reply(0, 36, 37);
		vm.reply(0, 37, 36);
	}
	vm.changeFlag(kVisitedCamp);
}

void Scene3190::advance(RunawayEngine &vm) const {
	// Time passes during ordinary remarks. The notebook choices and
	// writing sequence suspend the countdown until Brian is done.
	if (vm.flag(kVisitedCamp) && !vm._dialogue && !vm._animation && vm._commands.empty()) {
		vm._roomTimer -= MIN<uint32>(60, vm._roomTimer);
		if (!vm._roomTimer && vm.canSaveGameStateCurrently())
			leaveMilitaryCamp(vm);
	}
}

void Scene3190::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {96, 100, 100}, {76, 80, 80}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
}

void Scene3190::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	uint soldier = bank == 10 || bank == 12 ? 218 : 217;
	if (vm._animation == 6) {
		soldier = frame;
	} else if (!vm.flag(kVisitedCamp) && vm._npcFrame != 217) {
		soldier = vm._npcFrame;
		if (vm._npcSpeaking && vm._speechIndex >= 0 && vm._speechColor == 37)
			soldier += vm._audio.mouth(vm._system->getMillis() - vm._speechStart);
	}
	vm.drawGraphic(6, soldier);
	if (bank == 10 || bank == 12)
		vm.drawGraphic(bank, frame);
	else
		vm.drawBrian();
	vm.drawGraphic(4);
	if (vm._position.y < 385)
		vm.drawGraphic(5);
}

uint Scene3190::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 6)
		return 80;
	return kAnimationFrameTime;
}

void Scene3190::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{6, 11, 650, 542, {156, 166, 172, 177, 184, 191}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{6, 42, 171, 2}, {6, 60, 171, 2},
		{6, 81, 170, 1}, {6, 149, 173, 1},
		{10, 27, 171, 2},
		{12, 18, 179, 2}, {12, 33, 180, 2}, {12, 47, 171, 1},
		{12, 85, 181, 2}, {12, 111, 179, 2}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene3190::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 6) {
		switch (vm._animationLast) {
		case 106: case 138: vm._npcFrame = 138; break;
		case 129: vm._npcFrame = 110; break;
		case 200: vm._npcFrame = 217; break;
		case 206: vm._npcFrame = 206; break;
		default: vm._npcFrame = 0; break;
		}
	}
}

int Scene3190::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, p.y > 438 ? 350 + (p.x - 228) * 15 / 146 : 350 + (p.y - 439) * 6 / 11);
}

byte Scene3190::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 11)
		return id; // The unlabelled area around Brian has its own click response.
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene3190::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 4 && vm._campPhoneCaption)
		return "MAKE A TELEPHONE CALL";
	return nullptr;
}

bool Scene3190::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the tanks.
		vm.say(1, vm.flag(kSawBarrels) ? vm.randomVariant(2) : 0);
		break;
	case 302: // Take a tank.
		vm.say(2);
		break;
	case 303: // Look at the boxes.
		vm.say(3, vm.randomVariant(2));
		break;
	case 304: // Take a box.
		vm.say(4, vm.randomVariant(2));
		break;
	case 305: // Look at the helmet.
		vm.say(5, vm.randomVariant(2));
		break;
	case 306: // Take the helmet.
		if (vm.randomVariant(2))
			vm.say(6, vm.restoredContentEnabled() ? vm.randomVariant(2) : 0);
		else
			vm.say(4);
		break;
	case 307: // Look at the telephone.
		vm.say(7, vm.randomVariant(2));
		break;
	case 308: // Pick up the telephone or make a call.
		vm.say(8, vm.randomVariant(2));
		break;
	case 309: // Look at the mug of pens.
		vm.say(9, vm.randomVariant(2));
		break;
	case 310: // Take the mug of pens.
		vm.say(10);
		break;
	case 311: // Look at the notebook.
		if (vm.flag(kWroteOrders) || vm.flag(kOrderedSearch))
			vm.say(11, 1 + vm.randomVariant(2));
		else
			vm.say(11, vm.flag(kReadNotebook));
		vm.setFlag(kReadNotebook);
		break;
	case 312: // Write in the notebook.
		if (vm.flag(kOrderedSearch)) {
			vm.say(12, 2);
			break;
		}
		vm.say(12, (vm.flag(kCampEvents) & kUsedNotebook) != 0);
		vm.setFlag(kCampEvents, vm.flag(kCampEvents) | kUsedNotebook);
		vm.converse();
		break;
	case 313: // Look at the thermos.
		vm.say(13, vm.randomVariant(2));
		break;
	case 314: // Take the thermos.
		vm.say(14);
		break;
	case 315: // Read the sign.
		vm.say(15, vm.randomVariant(2));
		break;
	case 316: // Take the sign.
		vm.say(16);
		break;
	case 319: // Look at the tent entrance.
		vm.say(17, vm.flag(kMetColonel) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 320: // Enter the tent.
		vm.say(18, vm.randomVariant(2));
		break;
	case 321: // Try to leave the post.
		if (!(vm.flag(kCampEvents) & kTriedLeavingPost)) {
			vm.say(21);
			vm.say(21, 1);
			vm.setFlag(kCampEvents, vm.flag(kCampEvents) | kTriedLeavingPost);
		} else if (vm.randomVariant(100) < 80) {
			vm.say(21, vm.randomVariant(4));
		} else {
			vm.sayGlobal(14, vm.randomVariant(3));
		}
		break;
	case 322: // Look around the camp.
		vm.say(19);
		vm.approach(vm.position().x, vm.position().y, 5);
		vm.say(19, 1);
		vm.approach(vm.position().x, vm.position().y, 3);
		vm.say(19, 2);
		vm.say(19, 3);
		break;
	case 323: // Walk around the camp.
		vm.say(20, vm.randomVariant(2));
		break;
	case 325: // Release Little Demon in the colonel's tent.
		vm.say(21, 1);
		break;
	case 330: // Dust the telephone with talcum powder.
		vm.say(28);
		vm.say(28, 1);
		break;
	case 332: // Put the coordinates back in the notebook.
		if (vm.randomVariant(2))
			vm.sayGlobal(11, 3);
		else
			vm.sayGlobal(31);
		break;
	case 333: // Revive Aolani with coffee.
		if (vm.flag(kAskedHut))
			vm.say(31);
		else
			vm.sayGlobal(2);
		break;
	default: return false;
	}
	return true;
}

void Scene3190::beginDialogue(RunawayEngine &vm, uint) const {
	// Once Brian knows about the hut its search replaces the order to free Gina.
	vm.enableQuestion(0, !vm.flag(kWroteOrders) && !vm.flag(kAskedHut));
	vm.enableQuestion(2, vm.flag(kAskedHut) && !vm.flag(kOrderedSearch));
	vm.enableQuestion(4, vm.flag(kMetColonel));
	vm.enableQuestion(7, vm.flag(kMetLokelani));
}

uint Scene3190::topicRow(const RunawayEngine &, const Topic &topic) const {
	return topic.question != 8 ? 90 : 80;
}

void Scene3190::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.answer);
	if (topic.question == 0 || topic.question == 2) {
		vm.approach(831, 535, 1);
		// The original writes silently. The recorded dictation is unused.
		if (vm._restoredContent) {
			vm.animate(10, 0, 26);
			vm.animate(10, 27, 77, true);
			vm.say(80, topic.answer + 1);
		} else {
			vm.animate(10, 0, 77);
		}
		vm.setPosition(831, 535, 1);
		vm.changeFlag(topic.question == 2 ? kOrderedSearch : kWroteOrders);
	}
}

void Scene3190::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(8);
}

void Scene3190::leaveMilitaryCamp(RunawayEngine &vm) {
	vm.approach(vm._position.x, vm._position.y, 7);
	if (!vm.flag(kMetColonel)) {
		vm.reply(0, 17, 37);
		vm.reply(0, 18, 37);
		vm.reply(0, 19, 36);
		vm.reply(0, 20, 37);
		vm.reply(0, 21, 36);
	} else {
		if (vm.flag(kWroteOrders) == 2 && !(vm.flag(kCampEvents) & kReturnedWithOrders)) {
			vm.reply(0, 38, 37);
			vm.reply(0, 39, 36);
			vm.changeFlag(kCampEvents, vm.flag(kCampEvents) | kReturnedWithOrders);
		}
		if (vm.flag(kOrderedSearch) == 2 && !vm.has(kCoordinates)) {
			vm.reply(0, 40, 37);
			vm.approach(vm._position.x, vm._position.y, 4);
			vm.say(0, 41);
			vm.startWalk(831, 535, 1);
			vm.reply(0, 42, 36);
			vm.waitForWalk();
			vm.animate(12, 0, 101);
			vm.receive(kCoordinates, 0, 45);
			vm.animate(12, 102, 127);
			vm.setPosition(831, 535, 1);
		}
	}
	vm.reply(0, 43, 36);
	vm.reply(0, 44, 37);
	vm.say(0, 46);
	vm.approach(375, 312, 0xff, false);
	vm.goTo(3010);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
