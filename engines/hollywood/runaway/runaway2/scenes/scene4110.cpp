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

class Scene4110 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 35; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void hearBanging(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ROOM", {607, 287}, {820, 280}, 301, 302, 0, 3, 4, 4, "LEAVE DECK"},
	{"RUTGER", {343, 300}, {230, 230}, 303, 304, 0, 1, 3, 3, nullptr},
	{"BROOM", {129, 413}, {92, 392}, 305, 306, 0, 0, 1, 2, nullptr},
	{"GARDENING SUPPLIES", {418, 300}, {482, 260}, 307, 308, 1, 1, 1, 2, nullptr},
	{"DECK", {806, 447}, {1030, 600}, 309, 310, 0, 1, 4, 4, nullptr},
	{"REFRIGERATOR", {200, 350}, {110, 337}, 311, 312, 1, 1, 1, 2, "OPEN #"},
	{"LIFE PRESERVER", {449, 289}, {472, 234}, 313, 314, 1, 0, 1, 2, nullptr},
	{"BONG", {}, {350, 245}, 315, 316, 0, 0, 1, 2, nullptr},
	{"HELMET", {248, 294}, {223, 273}, 317, 318, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kHelmet, 2, 321, "RETURN # TO @"}, // Return the helmet to Rutger.
	{kBroom, 2, 338, "GET IN BROOM FIGHT WITH RUTGER"}, // Challenge Rutger to a broom fight.
	{kTube, 2, 336, "GIVE # TO @"}, // Give Rutger one diving tube.
	{kTubes, 2, 336, "GIVE # TO @"}, // Give Rutger the diving tubes.
	{kHose, 2, 336, "GIVE # TO @"}, // Give Rutger the makeshift hose.
	{kSand, 2, 334, "RETURN # TO @"}, // Return the sand to Rutger.
	{kJugs, 2, 333, "GIVE # TO @"}, // Give Rutger the wine jugs.
	{0, 2, 337, "GIVE # TO @"}, // Give Rutger another item.
	{kSand, 4, 323, "PUT SAND INTO THE PLANTERS"}, // Put sand in the planters.
	{kBroom, 5, 325, "SWEEP THE DECK"}, // Sweep the deck.
	{kJugs, 6, 327, "PUT # IN THE REFRIGERATOR"}, // Put the wine jugs in the refrigerator.
	{0, 6, 328, "PUT # IN THE REFRIGERATOR"}, // Put another item in the refrigerator.
	{kTube, 8, 331, "LENGTHEN THE MOUTHPIECE OF THE BONG"}, // Extend the mouthpiece with one diving tube.
	{kTubes, 8, 331, "LENGTHEN THE MOUTHPIECE OF THE BONG"}, // Extend the mouthpiece with the diving tubes.
	{kHose, 8, 331, "LENGTHEN THE MOUTHPIECE OF THE BONG"}, // Extend the mouthpiece with the makeshift hose.
	{kJugs, 8, 332, "EMPTY # INTO THE @"}, // Empty the wine jugs into the bong.
	{kBroom, 9, 340, nullptr}, // Use the broom on the helmet.
	{kHose, 9, 340, nullptr}, // Use the makeshift hose on the helmet.
	{kTrident, 9, 340, nullptr} // Use the trident on the helmet.
};

const Response kResponses[] = {
	{321, 21}, // Return the helmet to Rutger.
	{323, 23}, // Put sand in the planters.
	{325, 25}, // Sweep the deck.
	{334, 34}, // Return the sand to Rutger.
	{336, 36}, // Give Rutger the diving tubes or hose.
	{338, 38} // Challenge Rutger to a broom fight.
};

const Topic kTopics[] = {
	{0, 0, 255, 15, 255, true, true},
	{0, 1, 0, 16, 16, true, true},
	{0, 2, 10, 17, 17, false, true},
	{0, 3, 0, 18, 18, false, true},
	{0, 4, 11, 19, 19, true, true},
	{0, 5, 11, 20, 20, false, true},
	{0, 6, 20, 21, 21, false, true},
	{0, 7, 0, 22, 22, false, true},
	{0, 8, 255, 24, 24, true, false},
	{10, 0, 10, 30, 30, true, true},
	{10, 1, 10, 31, 31, true, true},
	{10, 2, 0, 32, 32, true, true},
	{10, 3, 0, 33, 33, true, false},
	{11, 0, 11, 40, 40, true, true},
	{11, 1, 11, 41, 41, true, true},
	{11, 2, 11, 42, 42, false, true},
	{11, 3, 11, 43, 43, false, true},
	{11, 4, 11, 44, 44, false, true},
	{11, 5, 0, 45, 45, true, false},
	{20, 0, 0, 50, 50, true, false},
	{20, 1, 0, 52, 50, true, false},
	{20, 2, 255, 53, 53, true, false},
	{30, 0, 255, 60, 60, true, false},
	{30, 1, 0, 61, 50, true, false},
	{30, 2, 0, 62, 50, true, false},
	{40, 0, 0, 63, 50, true, false},
	{40, 1, 0, 64, 50, true, false},
	{40, 2, 255, 65, 65, true, false},
	{90, 0, 90, 81, 81, true, true},
	{90, 1, 90, 82, 81, false, true},
	{90, 2, 90, 83, 83, true, true},
	{90, 3, 90, 84, 84, false, true},
	{90, 4, 255, 85, 85, true, false}
};

void crossDeck(RunawayEngine &vm) {
	static const int steps[] = {1500, 1300, 1200, 1100};
	for (int x : steps) {
		vm.delay(300);
		vm.footstep(5, x, 80);
	}
}

void slipOnDeck(RunawayEngine &vm) {
	vm.effect(122);
	vm.delay(1300);
	vm.effect(123);
	vm.reply(10, 1, 12);
	crossDeck(vm);
	vm.animate(9, 0, 22);
	vm.setPosition(806, 447, 7);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kPatch}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kPatch},
	{14, RoomGraphic::kPatch}, {15, RoomGraphic::kPatch}, {16, RoomGraphic::kAnimation}
};

static const Scene4110 kDeckScene;

const Room kScene4110 = {
	kDeck, 1024, 600, 18, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kDeckScene
};

void Scene4110::enter(RunawayEngine &vm, uint entry) const {
	vm._npcHold = 6 + vm.randomVariant(15);
	vm._position = Common::Point(343, 300);
	vm._facing = 6;
	switch (entry) {
	case 4111:
		vm._position = Common::Point(748, 282);
		if (vm.flag(kMetRutger)) {
			hearBanging(vm);
			vm.approach(450, 320, 6);
		} else {
			vm.approach(343, 300, 6);
			for (uint i = 0; i <= 5; ++i) {
				vm.say(80, i);
				vm.reply(90, i);
			}
			vm.fadeRoom(5000, false, true);
			vm.goTo(4060);
		}
		break;
	case 4112:
		vm._position = Common::Point(806, 447);
		vm._facing = 7;
		vm.animate(9, 0, 0);
		slipOnDeck(vm);
		vm.setFlag(kTriedDeckEdge);
		if (!vm.flag(kReturnedFromTank)) {
			vm.approach(806, 447, 4);
			vm.say(0);
			vm.reply(0, 1, 30);
			vm.approach(607, 287, 2);
			vm.setFlag(kReturnedFromTank);
			vm.goTo(4092);
		} else {
			hearBanging(vm);
		}
		break;
	case 4113: case 4114:
		vm._npcFrame = 89;
		vm._npcTalking = true;
		vm.fadeRoom(500, true);
		if (entry == 4113) {
			vm.say(80, 6);
			vm.reply(90, 6);
			vm.say(80, 7);
			vm.reply(90, 7);
			vm.setFlag(kMetRutger);
		}
		vm.converse();
		break;
	}
}

void Scene4110::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 1000 < elapsed && !vm.randomVariant(5))
		vm._yachtVerb = vm.randomVariant(3);
}

void Scene4110::advance(RunawayEngine &vm) const {
	if (vm._npcFrame == 32 || vm._npcFrame == 77) {
		if (vm._npcTalking) {
			vm._npcFrame = 78;
		} else if (vm._npcFrame == 77) {
			vm._npcFrame = 0;
			vm._npcHold = 6 + vm.randomVariant(15);
		} else if (vm._npcHold) {
			--vm._npcHold;
			vm._npcFrame = 0;
		} else {
			vm._npcFrame = 33;
		}
	} else if (vm._npcFrame == 89) {
		if (!vm._npcTalking)
			vm._npcFrame = 111;
		else if (vm._dialogue && !vm.randomVariant(50))
			vm._npcFrame = 100;
	} else if (vm._npcFrame >= 100 && vm._npcFrame <= 110) {
		if (vm._npcFrame == 110 || !vm._dialogue)
			vm._npcDirection = -1;
		if (vm._npcFrame == 100 && vm._npcDirection < 0) {
			vm._npcDirection = 1;
			vm._npcFrame = 89;
		} else {
			vm._npcFrame += vm._npcDirection;
		}
	} else if (++vm._npcFrame == 127) {
		vm._npcFrame = 0;
		vm._npcHold = 6 + vm.randomVariant(15);
	}
}

void Scene4110::draw(RunawayEngine &vm) const {
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	const bool speaking = vm._npcSpeaking && vm._speechColor == 35 && vm._speechIndex >= 0;
	if (vm.flag(kTookBroom))
		vm.drawGraphic(14);
	if (vm.flag(kTookSand))
		vm.drawGraphic(15);
	if (vm.flag(kTookHelmet))
		vm.drawGraphic(13);
	vm.drawGraphic(11, speaking ? 89 + mouth : vm._npcFrame);
	if (!vm._animation && vm._heldAnimation == 16 && vm._heldFrame == 42 && !vm._npcSpeaking)
		vm.drawGraphic(16, 42 + mouth);
	else
		vm.drawActor();
	const byte zone = vm.walkZone(vm._position);
	if (zone == 4 || zone == 5)
		vm.drawGraphic(5);
	vm.drawGraphic(4);
}

void Scene4110::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{7, 5, 900, 80, {5, 11, 18}},
		{9, 5, 900, 80, {7, 12, 18, 21}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

bool Scene4110::turnToSpeak(RunawayEngine &vm) const {
	if (vm._commands.front().x == 35) {
		vm._npcTalking = true;
		return vm._npcFrame == 89;
	}
	return true;
}

int Scene4110::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, (int)(0.9583333f * p.y + 0.12878788f * p.x - 95.34091f));
}

Common::U32String Scene4110::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 9 && vm.flag(kSawHelmet)) {
		return vm._strings.translate("TELEPATHIC HELMET");
	}
	return RunawayScene::hotspotName(vm, id);
}

byte Scene4110::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 3 && vm.flag(kTookBroom)) return 0;
	if (id == 10) return vm.flag(kTookBroom) ? 6 : 3;
	if (id == 9 && vm.flag(kTookHelmet)) return 0;
	if (id == 11) return vm.flag(kTookHelmet) ? 2 : 9;
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene4110::actionCaption(const RunawayEngine &vm, byte id, bool use) const {

	if (use && id == 8 && vm._yachtVerb == 1)
		return "TAKE A DRAG FROM THE BONG";
	return nullptr;
}

bool Scene4110::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look into the room.
	case 303: // Look at Rutger.
	case 313: // Look at the life preserver.
	case 314: // Take the life preserver.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302: // Leave the deck.
		vm.approach(740, 284, 2);
		vm.goTo(4092);
		break;
	case 304: // Talk to Rutger.
		if (vm.flag(kCleaning)) {
			vm.say(4);
			vm.reply(4, 1);
			vm.say(4, 2);
			vm.reply(4, 3);
			vm.say(4, 4);
		} else {
			vm.say(80, 8);
			vm.reply(90, 7);
			vm.converse();
		}
		break;
	case 305: // Look at the broom.
		if (!vm.flag(kSawBroom))
			vm.approach(129, 413, 7);
		vm.say(5, vm.restoredContentEnabled() && vm.flag(kSawBroom) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBroom);
		break;
	case 306: // Take the broom.
		vm.say(6);
		vm.approach(129, 413, 7);
		vm.reach(5, 5);
		vm.changeFlag(kTookBroom);
		vm.receive(kBroom, 6, 1);
		break;
	case 307: // Look at the gardening supplies.
	case 308: // Take the gardening supplies.
		if (vm.flag(kTookSand)) {
			vm.say(action - 300, action == 307 ? 8 : vm.randomVariant(2));
			break;
		}
		vm.say(7);
		vm.reply(7, 1);
		vm.say(7, 2);
		vm.reply(7, 3);
		vm.say(7, 4);
		vm.reply(7, 5);
		vm.say(7, 6);
		vm.approach(418, 300, 1);
		vm.reach(4, 0);
		vm.changeFlag(kTookSand);
		vm.receive(kSand, 7, 7);
		break;
	case 309: // Look at the deck.
		if (vm.flag(kReturnedFromTank) && !vm.flag(kNeedMagnets))
			vm.say(9, 3);
		else if (vm.flag(kHatchesOpen))
			vm.say(9, 2);
		else
			vm.say(9, vm.flag(kTriedDeckEdge) ? vm.randomVariant(2) : 0);
		break;
	case 310: // Walk onto the deck.
		if (vm.flag(kMagnetRequest) == 2) {
			if (vm.flag(kHatchesOpen) && !vm.flag(kCheckedDeckHatch)) {
				vm.say(10, 6);
				vm.animate(7, 0, 19);
				vm.reply(10, 1, 12);
				vm.setFlag(kCheckedDeckHatch);
				vm.goTo(4141);
			} else {
				vm.say(10, 3);
			}
		} else if (vm.flag(kTriedDeckEdge) && vm.randomVariant(4)) {
			vm.say(10, 3);
		} else {
			vm.say(10, vm.flag(kTriedDeckEdge) ? 4 : 0);
			vm.animate(7, 0, 19);
			if (!vm.flag(kTriedDeckEdge))
				crossDeck(vm);
			slipOnDeck(vm);
			vm.approach(806, 447, 4);
			vm.say(10, vm.flag(kTriedDeckEdge) ? 5 : 2);
			vm.setFlag(kTriedDeckEdge);
		}
		break;
	case 311: // Look at the refrigerator.
	case 312: // Open the refrigerator.
		if (!vm.flag(kSawFridge)) {
			vm.moveHead(RunawayHeadMovement::kDown, 2);
			vm.say(11);
			vm.setFlag(kSawFridge);
			if (action == 312)
				vm.delay(1000);
		} else if (action == 311) {
			if (vm.randomVariant(2))
				vm.say(11);
			else
				vm.sayGlobal(19, 1);
		}
		if (action == 312)
			vm.say(12);
		break;
	case 315: // Look at the bong.
		vm.say(15, vm.flag(kSawBong) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawBong);
		break;
	case 316: // Take the bong or have a drag.
		vm.say(16, vm.yachtVerb());
		break;
	case 317: // Look at the telepathic helmet.
		vm.say(17, vm.flag(kDivePlan) != 0);
		vm.setFlag(kSawHelmet);
		break;
	case 318: // Take the helmet.
		if (!vm.flag(kTriedHelmet)) {
			if (!vm.flag(kSawHelmet))
				vm.say(17, vm.flag(kDivePlan) != 0);
			vm.say(18);
			vm.reply(18, 1);
			vm.say(18, 2);
			vm.reply(18, 3);
			vm.setFlag(kTriedHelmet);
		} else {
			vm.say(18, 4 + vm.randomVariant(2));
		}
		break;
	case 327: // Put the wine jugs in the refrigerator.
		if (vm.flag(kJugContents))
			vm.sayGlobal(2);
		else
			vm.say(27);
		break;
	case 332: // Empty the wine jugs into the bong.
		vm.sayGlobal(vm.flag(kJugContents) ? 2 : 301);
		break;
	case 333: // Give Rutger the wine jugs.
		vm.sayGlobal(vm.flag(kJugContents) ? 10 : 300);
		break;
	case 328: { // Put another item in the refrigerator.
		const uint pick = vm.randomVariant(4);
		if (pick < 2)
			vm.sayGlobal(28);
		else if (pick == 2)
			vm.sayGlobal(1, vm.randomVariant(3));
		else
			vm.sayGlobal(32, vm.randomVariant(2));
		break;
	}
	case 331: // Extend the mouthpiece of the bong.
		vm.say(28);
		break;
	case 337: // Give Rutger another item.
		vm.sayGlobal(10);
		break;
	case 340: // Use the broom, hose or trident on the helmet.
		if (vm.flag(kTriedHelmet))
			vm.say(40);
		else
			vm.sayGlobal(26);
		break;
	default: return false;
	}
	return true;
}

void Scene4110::beginDialogue(RunawayEngine &vm, uint) const {
	vm.setFlag(kRutgerGoodbye, vm.flag(kMetRutger) && vm.randomVariant(10) < 6);
	vm.enableQuestion(vm.randomVariant(2) ? 17 : 18);
	vm.enableQuestion(19, !vm.flag(kAskedHelmet) && !vm.flag(kTookHelmet));
	vm.enableQuestion(20, vm.flag(kAskedHelmet) && !vm.flag(kTookHelmet));
	vm.enableQuestion(41, !vm.flag(kAskedBet));
	vm.enableQuestion(42, vm.flag(kAskedBet));
	if (vm.flag(kDivePlan) && !vm.flag(kTookHelmet)) {
		vm.enableQuestion(vm.flag(kRequestedHelmet) ? 44 : 43);
		vm.enableQuestion((vm.flag(kFirstReply) && !vm.flag(kFirstMessage)) ||
			(vm.flag(kSecondReply) && !vm.flag(kSecondMessage)) ? 22 : 21);
		vm.enableQuestion(83, false);
		vm.enableQuestion(84);
	}
	vm.enableQuestion(81, !vm.flag(kCalledNames));
	vm.enableQuestion(82, vm.flag(kCalledNames));
}

void Scene4110::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	switch (topic.question) {
	case 15:
		vm.reply(90, 5);
		vm.fadeRoom(5000, false, true);
		vm.goTo(4060);
		return;
	case 19: vm.setFlag(kAskedHelmet); break;
	case 41: vm.setFlag(kAskedBet); break;
	case 43: vm.setFlag(kRequestedHelmet); break;
	case 50: case 52: case 61: case 62: case 63: case 64: vm.say(80, 51); break;
	case 53: case 60:
		vm.say(80, 54);
		vm.approach(345, 350, 4);
		vm.say(80, 55);
		vm.setFlag(topic.question == 53 ? kFirstReply : kSecondReply);
		break;
	case 65:
		vm.say(80, 66);
		vm.reply(90, 66);
		vm.say(80, 67);
		vm.reply(90, 67);
		vm.say(80, 68);
		vm.approach(248, 294, 7);
		vm.reach(4, 0);
		vm.changeFlag(kTookHelmet);
		vm.receive(kHelmet, 80, 69);
		vm.checkDive(kHelmet);
		break;
	case 81: vm.setFlag(kCalledNames); break;
	case 82: if (!vm.flag(kTookHelmet)) vm.reply(90, 82); break;
	case 85: vm.setFlag(kRutgerFollowUp); break;
	}
	if (vm._page == 255 && topic.page != 90 && topic.question != 65 && !vm.flag(kRutgerGoodbye)) {
		vm.approach(450, 320, 6);
		vm.say(80, 80);
		vm.approach(343, 300, 6);
		vm.converse(90);
	}
}

void Scene4110::cancelDialogue(RunawayEngine &vm) const {
	if (vm._page != 90) {
		vm.say(80, 24);
		vm.reply(90, 25);
		return;
	}
	vm.farewell(85);
}

void Scene4110::hearBanging(RunawayEngine &vm) {
	if (!vm.flag(kDeckDoor) || vm.flag(kHeardBanging))
		return;

	vm.setFlag(kHeardBanging);
	if (!vm._restoredContent)
		vm.effect(120);
	vm.approach(343, 300, 6);
	if (vm._restoredContent) {
		// The unfinished question about TV signals is in the wheelhouse speech bank.
		vm._commands.push({RunawayEngine::kSay, 40960000});
		vm._commands.push({RunawayEngine::kReply, 40960010, 35});
		vm._commands.push({RunawayEngine::kSay, 40960020});
		vm.effect(120);
	}
	vm.say(60);
	vm.reply(60, 1);
	vm.reply(60, 2);
	vm.say(60, 3);
	vm.reply(60, 4);
	vm.say(60, 5);
	vm.reply(60, 6);
	vm.approach(189, 367, 1);
	vm.animate(16, 0, 42);
	vm.say(60, 7);
	vm.delay(2000);
	vm.reply(60, 8, 29);
	vm.effect(121);
	vm.animate(16, 52, 71);
	vm.setPosition(189, 367, 1);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
