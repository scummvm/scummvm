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

class Scene4090 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 30; }
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ELEVATOR", {462, 356}, {380, 320}, 301, 302, 0, 1, 4, 4, "GO DOWN IN THE ELEVATOR"},
	{"DECK", {470, 506}, {470, 700}, 303, 304, 0, 0, 4, 4, "GO OUT ONTO THE DECK"},
	{"SUSHI", {752, 523}, {1015, 450}, 305, 306, 0, 1, 3, 3, nullptr},
	{"PLASMA TV", {}, {820, 225}, 307, 308, 0, 0, 1, 2, "TURN OFF SCREEN"},
	{"COMPUTER EQUIPMENT", {}, {650, 295}, 309, 310, 0, 0, 1, 2, "USE COMPUTER EQUIPMENT"},
	{"ANTENNA", {}, {650, 295}, 311, 312, 0, 0, 1, 2, nullptr},
	{"COMMAND POST", {}, {640, 125}, 313, 314, 0, 0, 1, 2, "TAKE CONTROL OF THE YACHT"}
};

const ItemAction kItems[] = {
	{kCaseKey, 3, 320, "RETURN KEY TO SUSHI"}, // Return the glass case key to Sushi.
	{kJugs, 3, 332, "GIVE # TO SUSHI"}, // Give Sushi the wine jugs.
	{kSketchPad, 3, 333, "GIVE # TO SUSHI"}, // Give Sushi the sketch pad.
	{kMarker, 3, 333, "GIVE # TO SUSHI"}, // Give Sushi the marker.
	{0, 3, 321, "GIVE # TO SUSHI"}, // Give Sushi another item.
	{kHelmet, 5, 325, "CONNECT TELEPATHIC HELMET TO COMPUTER EQUIPMENT"}, // Connect the helmet to the computer.
	{kMagnets, 5, 325, "CONNECT ELECTRO-MAGNETS TO COMPUTER EQUIPMENT"}, // Connect the magnets to the computer.
	{kHelmet, 6, 325, "CONNECT TELEPATHIC HELMET TO ANTENNA"}, // Connect the helmet to the antenna.
	{kMagnets, 6, 325, "CONNECT ELECTRO-MAGNETS TO ANTENNA"} // Connect the magnets to the antenna.
};

const Response kResponses[] = {
	{320, 20}, // Return the glass case key to Sushi.
	{325, 25}, // Connect the helmet or magnets to the computer or antenna.
	{333, 33} // Give Sushi the sketch pad or marker.
};

const Topic kTopics[] = {
	{0, 0, 10, 15, 15, true, true},
	{0, 1, 11, 16, 16, true, true},
	{0, 2, 11, 17, 17, false, true},
	{0, 3, 0, 18, 18, false, true},
	{0, 4, 12, 21, 21, true, true},
	{0, 5, 0, 22, 22, false, true},
	{0, 6, 0, 24, 24, false, true},
	{0, 7, 13, 30, 30, false, true},
	{0, 8, 255, 31, 31, true, false},
	{10, 0, 255, 35, 6, true, true},
	{10, 2, 10, 36, 36, true, true},
	{10, 4, 10, 37, 37, true, true},
	{10, 5, 0, 38, 38, true, false},
	{11, 0, 11, 40, 41, true, true},
	{11, 1, 11, 43, 43, true, true},
	{11, 2, 11, 46, 46, false, true},
	{11, 3, 11, 47, 47, true, true},
	{11, 4, 11, 48, 48, false, true},
	{11, 5, 0, 49, 49, true, false},
	{12, 0, 12, 55, 55, true, true},
	{12, 1, 12, 56, 56, false, true},
	{12, 2, 12, 57, 57, false, true},
	{12, 3, 0, 58, 58, true, false},
	{13, 0, 13, 60, 60, true, true},
	{13, 1, 13, 61, 61, true, true},
	{13, 2, 13, 62, 62, false, true},
	{13, 3, 0, 63, 63, true, false},
	{70, 0, 255, 70, 255, true, true},
	{70, 1, 70, 73, 73, true, true},
	{70, 2, 80, 75, 75, true, true},
	{70, 3, 70, 76, 76, true, true},
	{70, 4, 70, 77, 255, false, true},
	{70, 5, 81, 90, 90, true, true},
	{70, 6, 255, 78, 255, true, false},
	{80, 0, 80, 80, 80, true, true},
	{80, 1, 80, 81, 81, true, true},
	{80, 2, 80, 82, 82, true, true},
	{80, 3, 70, 84, 255, true, false},
	{81, 0, 81, 91, 91, true, true},
	{81, 1, 81, 93, 93, true, true},
	{81, 2, 81, 94, 94, false, true},
	{81, 3, 70, 95, 255, true, false}
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kPatch},
	{8, RoomGraphic::kAnimation}, {10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation},
	{14, RoomGraphic::kAnimation}, {16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation},
	{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation},
	{26, RoomGraphic::kMask}, {27, RoomGraphic::kPatch}, {28, RoomGraphic::kPatch}, {29, RoomGraphic::kAnimation},
	{31, RoomGraphic::kAnimation}
};

static const Scene4090 kWheelhouseScene;

const Room kScene4090 = {
	kWheelhouse, 1540, 700, 33, {0, 0, 516, 100},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kWheelhouseScene
};

void Scene4090::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(752, 523);
	vm._facing = 1;
	if (entry >= 4093) {
		vm._npcFrame = 60;
		vm._npcTalking = true;
		vm.fadeRoom(500, true);
	}
	switch (entry) {
	case 4091:
		vm._position = Common::Point(462, 356);
		vm._facing = 3;
		vm.animate(14, 0, 76);
		vm.setPosition(462, 356, 3);
		if (!vm.flag(kMetSushi)) {
			vm.say(80);
			vm.approach(580, 404, 3);
			vm.animate(24, 24, 42);
			vm.animate(24, 43, 59, true);
			vm.say(80, 1);
			vm.animate(22, 60, 64);
			vm.animate(22, 65, 94, true);
			vm.reply(90, 1);
			vm.animate(22, 95, 95);
			vm.reply(90, 2);
			vm.say(80, 2);
			vm.reply(90, 3);
			vm.say(80, 3);
			vm.reply(90, 4);
			vm.animate(22, 106, 119);
			vm.say(80, 4);
			vm.reply(90, 5);
			vm.reply(90, 6);
			vm.fadeRoom(500, false);
			vm.goTo(4150);
		}
		break;
	case 4092:
		vm._position = Common::Point(470, 506);
		vm._facing = 0;
		vm.animate(16, 0, 21);
		vm.setPosition(470, 506, 0);
		if (vm.flag(kReturnedFromTank) && !vm.flag(kDeckDoor)) {
			vm.approach(470, 506, 1);
			vm.say(0, 25);
			vm.reply(0, 26);
			vm.say(0, 27);
			vm.reply(0, 28);
			vm.say(0, 29);
			vm.setFlag(kDeckDoor);
		}
		break;
	case 4093:
		if (!vm.flag(kMetSushi)) {
			vm.reply(90, 7);
			vm.say(80, 7);
			vm.reply(90, 8);
			vm.fadeRoom(500, false);
			vm.movie(21);
			vm.fadeRoom(500, true);
			for (uint i = 9; i <= 11; ++i) {
				vm.reply(90, i);
				vm.say(80, i);
			}
			vm.setFlag(kMetSushi);
		}
		vm.converse();
		break;
	case 4094: case 4095:
		for (uint i = 0; i <= (entry == 4094 ? 8U : 4U); ++i) {
			if (i & 1)
				vm.say(entry == 4094 ? 50 : 51, i);
			else
				vm.reply(entry == 4094 ? 50 : 51, i);
		}
		vm.fadeRoom(500, false);
		vm.goTo(entry == 4094 ? 4081 : 4082);
		break;
	case 4096:
		if (vm.flag(kCleaning)) {
			vm.say(0, 20);
			vm.reply(0, 21);
		} else {
			vm.say(0, 10);
			vm.reply(0, 11);
			vm.say(0, 12);
			vm.reply(0, 13);
			vm.say(0, 14);
			vm.setFlag(kCleaning);
		}
		break;
	case 4097:
		vm.reply(0, 35);
		vm.reply(0, 36);
		vm.say(0, 37);
		vm.reply(0, 38);
		vm.say(0, 39);
		vm.approach(467, 350, 2);
		vm.reply(0, 40);
		vm.say(0, 41);
		vm.fadeRoom(500, false);
		vm.goTo(4084);
		break;
	case 4098: case 4099:
		if (vm.flag(kNeedMagnets)) {
			vm.reply(0, 60);
			vm.say(0, 61);
			if (vm._restoredContent) {
				vm.reply(0, 62);
				vm.say(0, 63);
			}
		} else {
			vm.say(0, 45);
			vm.reply(0, 46);
			vm.say(0, 47);
			vm.reply(0, 48);
			vm.say(0, 49);
			vm.setFlag(kNeedMagnets);
		}
		break;
	}
}

void Scene4090::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 4000 < elapsed)
		vm._yachtVerb = vm.randomVariant(2);
}

void Scene4090::advance(RunawayEngine &vm) const {
	// The plasma screen switches from radar to the cleaning sequence.
	const uint base = vm.flag(kCleaning) ? 72 : 0;
	if (vm._overlayFrame < base || vm._overlayFrame >= base + 71)
		vm._overlayFrame = base;
	else
		++vm._overlayFrame;
	switch (vm._overlayFrame) {
	case 1: case 35: case 73: case 108:
		vm._audio.playEffect(131);
		break;
	case 6: case 18: case 30: case 42: case 54: case 67:
	case 80: case 92: case 104: case 116: case 128: case 140:
		vm._audio.playEffect(130);
		break;
	case 141:
		vm._audio.playEffect(129);
		break;
	}

	if (vm._entry == 4091 && !vm.flag(kMetSushi)) {
		vm._npcFrame = (vm._npcFrame + 1) % 24;
		return;
	}

	// Sushi works at the computer and turns to face Brian before replying.
	if (!vm._npcFrame) {
		vm._npcDirection = 1;
		const uint choice = vm.randomVariant(100);
		if (vm._npcTalking)
			vm._npcFrame = 51;
		else if (choice < 20)
			vm._npcFrame = 1;
		else if (choice < 35)
			vm._npcFrame = 32;
		else if (choice < 45)
			vm._npcFrame = 128;
	} else if (vm._npcFrame == 60) {
		if (!vm._npcTalking) {
			vm._npcDirection = -1;
			--vm._npcFrame;
		}
	} else if (vm._npcDirection < 0) {
		if (vm._npcFrame == 57)
			vm._audio.playEffect(137);
		if (vm._npcFrame == 32 || vm._npcFrame == 51 || vm._npcFrame == 128)
			vm._npcFrame = 0;
		else
			--vm._npcFrame;
	} else if (vm._npcFrame == 31) {
		vm._npcFrame = 0;
	} else if (vm._npcFrame == 46) {
		vm._npcFrame = 35;
		vm._npcDirection = -1;
	} else if (vm._npcFrame == 142) {
		vm._npcDirection = -1;
	} else {
		if (vm._npcFrame == 38)
			vm._audio.playEffect(135);
		if (vm._npcFrame == 51)
			vm._audio.playEffect(136);
		++vm._npcFrame;
	}
}

void Scene4090::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	vm.drawGraphic(29, vm._overlayFrame);
	vm.drawGraphic(31, vm._roomTime / 80);
	uint lift = 60;
	if (anim == 14)
		lift = frame < 36 ? MIN(26U, frame) : MIN(60U, frame);
	else if (anim == 12 && frame >= 31)
		lift += frame - 30;
	vm.drawGraphic(8, lift);
	const bool speaking = vm._npcSpeaking && vm._speechIndex >= 0;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (!vm.flag(kMetSushi) && vm._entry == 4091) {
		if (anim == 22) {
			vm.drawGraphic(22, frame + (!speaking && !vm._animation ? mouth : 0));
			vm.drawGraphic(24, frame + (speaking && !vm._animation ? mouth : 0));
		} else {
			vm.drawGraphic(24, anim == 24 ? frame : vm._npcFrame);
			if (anim == 24)
				vm.drawBrian();
			else
				vm.drawActor();
		}
	} else if (anim == 18) {
		vm.drawGraphic(18, frame);
		vm.drawBrian();
	} else {
		vm.drawGraphic(18, anim == 20 ? MIN(123U, 103 + frame) : speaking ? 60 + mouth : vm._npcFrame);
		vm.drawActor();
	}
	if (anim && vm.walkZone(vm._position) == 4)
		vm.drawGraphic(6);
	if (!vm.flag(kMetSushi)) {
		vm.drawGraphic(26);
		vm.drawGraphic(27);
	}
	vm.drawGraphic(4, 0, 120 - vm._camera.x / 2);
}

uint Scene4090::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 18 || vm._animation == 20 || vm._animation == 22 || vm._animation == 24)
		return 80;
	return kAnimationFrameTime;
}

void Scene4090::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{12, 10, 552, 100, {6, 12, 18, 24, 29}},
		{14, 10, 552, 100, {66, 72, 76}},
		{22, 10, 662, 100, {66, 70, 88, 93}},
		{24, 10, 662, 100, {29, 43}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{12, 33, 133, 1},
		{12, 56, 134, 1}, {12, 74, 132, 1},
		{14, 2, 132, 1}, {14, 6, 134, 1}, {14, 10, 133, 1},
		{24, 44, 139, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

bool Scene4090::turnToSpeak(RunawayEngine &vm) const {
	if ((vm._entry != 4091 || vm.flag(kMetSushi))) {
		vm._npcTalking = true;
		return vm._npcFrame == 60;
	}
	return true;
}

int Scene4090::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(455, (int)(1.1147541f * p.y - 0.08852459f * p.x - 69.983604f));
}

bool Scene4090::canSkipExit(const RunawayEngine &vm, byte id) const {
	return id == 1 || (id == 2 && vm.flag(kMetRutger));
}

const char *Scene4090::actionCaption(const RunawayEngine &vm, byte id, bool use) const {

	if (use && id == 5 && vm._yachtVerb)
		return "DISMANTLE COMPUTER EQUIPMENT";
	return nullptr;
}

bool Scene4090::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the elevator.
	case 305: // Look at Sushi.
	case 309: // Look at the computer equipment.
	case 311: // Look at the antenna.
	case 312: // Take the antenna.
	case 314: // Take control of the yacht.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 302: // Go down in the elevator.
		vm.animate(10, 0, 14);
		vm.animate(12, 0, 83);
		vm.goTo(4121);
		break;
	case 303: // Look out onto the deck.
	case 304: // Go out onto the deck.
		if (action == 303 && vm.flag(kMetRutger)) {
			vm.say(3, 1);
		} else {
			vm.approach(470, 506, 5);
			if (!vm.flag(kMetRutger))
				vm.say(3);
			vm.animate(16, 21, 0);
			vm.goTo(4111);
		}
		break;
	case 306: // Talk to Sushi.
		vm.say(80, 12);
		vm.reply(90, 12);
		vm.converse(vm.flag(kCleaning) ? 70 : 0);
		break;
	case 307: // Look at the plasma TV.
	case 308: // Turn off the screen.
		vm.say(action - 300, vm.flag(kCleaning));
		break;
	case 310: // Use or dismantle the computer equipment.
		vm.say(10, vm.yachtVerb());
		break;
	case 313: // Look at the command post.
		vm.say(13, vm.randomVariant(2));
		vm.setFlag(kSawCommandPost);
		break;
	case 321: // Give Sushi another item.
	case 332: // Give Sushi the wine jugs.
		if (action == 332 && !vm.flag(kJugContents))
			vm.sayGlobal(300);
		else if (vm.randomVariant(2))
			vm.say(21);
		else
			vm.sayGlobal(24);
		break;
	default: return false;
	}
	return true;
}

void Scene4090::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(16, !vm.flag(kAskedDean));
	vm.enableQuestion(17, vm.flag(kAskedDean));
	vm.enableQuestion(18, vm.flag(kSawCase) && !vm.has(kCaseKey));
	vm.enableQuestion(21, vm.flag(kTookHelmet) || !vm.flag(kAskedRutger) || vm.randomVariant(2));
	vm.enableQuestion(22, vm.flag(kTriedPassword) && !vm.flag(kPassword));
	if (vm.has(kCaseKey) && vm.randomVariant(2)) {
		vm.enableQuestion(24);
		vm.setAnswer(24, 24 + vm.randomVariant(3));
	}
	vm.enableQuestion(30, vm.has(kCaseKey) && vm.flag(kSawCommandPost) && vm.randomVariant(2));
	vm.enableQuestion(43, !vm.flag(kMetDean));
	vm.enableQuestion(46, vm.flag(kMetDean));
	vm.enableQuestion(47, !vm.flag(kMetDean));
	vm.enableQuestion(48, vm.flag(kMetDean));
	vm.enableQuestion(56, vm.flag(kDivePlan) && !vm.flag(kTookHelmet));
	vm.enableQuestion(57, vm.flag(kTookHelmet));
	vm.enableQuestion(62, vm.flag(kAskedCrewSize));
	vm.enableQuestion(77, vm.flag(kNeedMagnets));
	vm.enableQuestion(94, vm.flag(kAskedDivas));
}

void Scene4090::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	switch (topic.question) {
	case 16: vm.setFlag(kAskedDean); break;
	case 18:
		vm.animate(18, 71, 102);
		vm.animate(20, 0, 21);
		vm.setPosition(752, 523, 1);
		vm.receive(kCaseKey, 80, 19);
		vm.say(80, 20);
		break;
	case 21: vm.setFlag(kAskedRutger); break;
	case 22:
		vm.say(80, 23);
		vm.reply(90, 23);
		vm.setFlag(kPassword);
		break;
	case 24:
		if (!vm.flag(kAskedJoshua) || !vm.randomVariant(4)) {
			vm.reply(90, 27);
			vm.say(80, 28);
			vm.reply(90, 28);
			vm.setFlag(kAskedJoshua);
		}
		break;
	case 30: vm.setFlag(kAskedCrewSize); break;
	case 31:
		if (!vm.flag(kSaidByeToSushi)) {
			vm.reply(90, 32);
			vm.setFlag(kSaidByeToSushi);
		}
		if (vm._entry == 4093) {
			vm.approach(415, 492, 4);
			vm.say(80, 32);
		}
		break;
	case 35:
		vm.fadeRoom(1000, false);
		vm.goTo(4150);
		break;
	case 36:
		vm.fadeRoom(1000, false);
		vm.movie(21);
		vm.fadeRoom(500, true);
		break;
	case 40:
		if (vm.flag(kMetDean)) {
			vm.say(80, 41);
			vm.reply(90, vm.flag(kAskedSushiAboutShow) && vm.randomVariant(4) ? 42 : 41);
		}
		vm.setFlag(kAskedSushiAboutShow);
		break;
	case 43:
		vm.reply(90, vm.flag(kAskedFriends) && vm.randomVariant(4) ? 45 : 44);
		vm.setFlag(kAskedFriends);
		break;
	case 49:
		if (!vm.flag(kMetDean))
			vm.reply(90, 50);
		break;
	case 70:
		if (vm._restoredContent && vm.flag(kNeedMagnets)) {
			vm.reply(90, 71);
			vm.say(80, 72);
		}
		vm.reply(90, 70);
		vm.fadeRoom(1000, false);
		vm.goTo(vm.flag(kNeedMagnets) ? 4084 : 4083);
		break;
	case 73:
		vm.say(80, 74);
		vm.reply(90, 74);
		break;
	case 82: vm.say(80, 83); break;
	case 90: vm.setFlag(kAskedDivas); break;
	case 91:
		vm.reply(90, 92);
		vm.say(80, 92);
		break;
	}
}

void Scene4090::cancelDialogue(RunawayEngine &vm) const {
	if (vm.flag(kCleaning)) {
		vm.say(80, 31);
		return;
	}
	vm.farewell(31);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
