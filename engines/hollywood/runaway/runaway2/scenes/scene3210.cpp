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

class Scene3210 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	bool readyForAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 7 || id == 8; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;

private:
	static void koalaResponse(RunawayEngine &vm, uint sound, uint row, uint line, bool first);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"KOALA", {555, 469}, {699, 370}, 301, 302, 0, 0, 1, 3, nullptr},
	{"TOYS", {555, 469}, {767, 519}, 303, 304, 0, 0, 1, 2, nullptr},
	{"POSTER", {555, 469}, {767, 519}, 305, 306, 0, 0, 1, 2, nullptr},
	{"POSTER", {555, 469}, {644, 390}, 307, 308, 0, 0, 1, 2, nullptr},
	{"POSTER", {555, 469}, {91, 502}, 309, 310, 0, 0, 1, 2, nullptr},
	{"VIDEO GAME CONSOLE", {555, 469}, {699, 370}, 311, 312, 0, 0, 1, 2, "TAKE THE VIDEO GAME CONSOLE"},
	{"DOOR", {543, 567}, {543, 599}, 313, 314, 0, -1, 4, 4, nullptr},
	{"DOOR", {543, 567}, {543, 599}, 313, 314, 0, -1, 4, 4, nullptr},
	{"STUFFED ANIMAL", {543, 567}, {699, 370}, 325, 326, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 1, 315, nullptr}, // Use Little Demon on Koala.
	{kAolani, 1, 320, "GIVE THE SICK PARROT TO KOALA AS A GIFT"}, // Give the sick parrot to Koala.
	{kTalc, 1, 322, nullptr}, // Use talcum powder on Koala.
	{kLittleDemon, 2, 323, "RELEASE LITTLE DEMON AMONG THE TOYS"} // Let Little Demon loose among the toys.
};

const Response kResponses[] = {
	{307, 7}, // Look at the middle poster.
	{309, 9}, // Look at the left poster.
	{322, 22}, // Use talcum powder on Koala.
	{323, 23} // Let Little Demon loose among the toys.
};

const Topic kTopics[] = {
	{0, 0, 0, 1, 2, false, true},
	{0, 1, 0, 3, 4, true, true},
	{0, 2, 0, 5, 6, false, true},
	{0, 3, 10, 7, 255, true, true},
	{0, 4, 0, 8, 9, true, true},
	{0, 5, 0, 10, 11, true, true},
	{0, 6, 0, 12, 13, false, true},
	{0, 7, 0, 14, 15, true, true},
	{0, 8, 255, 17, 255, true, false},
	{10, 0, 0, 18, 19, false, true},
	{10, 1, 0, 20, 21, true, true},
	{10, 2, 0, 22, 23, false, true},
	{10, 3, 0, 24, 25, false, true},
	{10, 4, 255, 17, 255, true, false}
};

void useConsole(RunawayEngine &vm) {
	if (!vm.flag(kAskedGPS)) {
		vm.say(12);
		return;
	}
	const byte attempt = vm.flag(kConsole);
	if (!attempt)
		vm.say(11, 1);
	const uint line = attempt < 2 ? 1 : attempt == 2 ? 3 : 5;
	vm.say(12, line);
	vm.animate(4, 109, 121);
	vm.animate(6, 132, 160);
	vm.setPosition(555, 469, 1);
	vm.say(12, line + 1);
	vm.setFlag(kConsole, attempt < 2 ? 2 : 3);
}

void useLittleDemon(RunawayEngine &vm) {
	if (!vm.flag(kConsole)) {
		vm.say(15);
		return;
	}
	if (vm.flag(kConsole) == 1) {
		vm.say(15, 4);
		vm.approach(555, 469, 1);
		vm.animate(4, 109, 120);
		vm.say(15, 5);
		vm.animate(6, 132, 160);
		vm.setPosition(555, 469, 1);
		vm.say(12, 2);
		vm.delay(160);
		vm.say(15, 6);
		vm.delay(160);
		vm.say(15, 7);
	} else {
		vm.say(15, 1);
		vm.approach(555, 469, 1);
	}
	vm.effect(230);
	vm.animate(6, 161, 259);
	vm.queueTake(kLittleDemon);
	vm.goTo(3056);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}
};

static const Scene3210 kKoalaScene;

const Room kScene3210 = {
	kKoala, 1024, 600, 8, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 0, 80, kKoalaScene
};

void Scene3210::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(543, 567);
	vm._facing = 0;
	if (!vm.flag(kVisitedKoala))
		vm.say(0);
	vm.approach(555, 469, 1);
	if (!vm.flag(kVisitedKoala)) {
		vm.animate(4, 109, 120);
		vm.say(0, 1);
		koalaResponse(vm, 1, 0, 2, true);
		koalaResponse(vm, 0, 0, 3, false);
		vm.animate(4, 120, 109);
		vm.approach(555, 469, 4);
		vm.say(0, 4);
		if (!vm.flag(kConsole))
			vm.say(0, 5);
		vm.setFlag(kVisitedKoala);
	}
}

void Scene3210::advance(RunawayEngine &vm) const {
	if (vm._animation == 6)
		return;

	vm._npcBlink = !vm._npcBlink && (vm._npcFrame == 80 || vm._npcFrame == 87) && !vm.randomVariant(15);
	if (vm._npcFrame == 80 && vm._commandDelay)
		return;
	if (vm._npcFrame >= 80 && vm._npcFrame <= 97) {
		if (vm._npcFrame == 87) {
			if (!vm._npcBlink && !vm.randomVariant(50)) {
				vm._npcFrame = 88;
				vm._npcHold = vm._audio.playAt(112 + vm.randomVariant(3), 679, 0, 346, 153);
			}
		} else if (vm._npcFrame == 92) {
			if (!vm._npcHold)
				vm._npcFrame = 94;
		} else {
			vm._npcFrame = vm._npcFrame == 97 ? 87 : vm._npcFrame + 1;
		}
		vm._npcHold -= MIN<uint>(vm._npcHold, 80);
		return;
	}

	switch (vm._npcFrame) {
	case 0: case 32: {
		const uint pick = vm.randomVariant(10);
		vm._npcFrame = pick < 5 ? 1 : pick < 8 ? 33 : 43;
		break;
	}
	case 31: case 41: case 59: case 130:
		vm._npcFrame = vm.randomVariant(2) ? 32 : 0;
		break;
	default:
		++vm._npcFrame;
		if ((vm._npcFrame <= 31 && !vm.randomVariant(14)) || (vm._npcFrame >= 34 && vm._npcFrame <= 41 && !vm.randomVariant(16)))
			vm._audio.playAt(221 + vm.randomVariant(9), 679, 0, 346, 128);
		if (vm._npcFrame == 46)
			vm._audio.playEffect(115 + vm.randomVariant(3));
		break;
	}
}

void Scene3210::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (bank == 6 && frame >= 132) {
		vm.drawGraphic(6, frame);
		if (frame < 155 || frame >= 161)
			vm.drawGraphic(4, MIN<uint>(205, frame));
		else
			vm.drawBrian();
		return;
	}

	const uint koala = vm._animation == 6 ? frame : vm._npcFrame;
	vm.drawGraphic(6, koala);
	if (!vm._animation && vm._npcBlink)
		vm.drawGraphic(6, koala == 87 ? 260 : 261);
	if (bank == 4 || vm._npcTalking) {
		const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
		vm.drawGraphic(4, vm._animation == 4 ? frame : 121 + mouth);
	} else {
		vm.drawBrian();
	}
}

bool Scene3210::readyForAnimation(RunawayEngine &vm) const {
	const RunawayEngine::Command &cmd = vm._commands.front();
	if (cmd.value == 6) {
		if (cmd.x == 61 || cmd.x == 132 || cmd.x == 161)
			return vm._npcFrame == 0 || vm._npcFrame == 32;
		if (cmd.x == 86)
			return vm._npcFrame == 87;
	}
	return true;
}

uint Scene3210::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 6 && vm._animationLast < 132)
		return 80;
	return kAnimationFrameTime;
}

void Scene3210::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{6, 140, 118, 2}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

void Scene3210::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 4) {
		vm._npcTalking = vm._animationLast == 120;
		if (!vm._npcTalking && vm._npcFrame >= 80)
			vm._npcFrame = 122;
	} else if (vm._animation == 6) {
		vm._npcFrame = vm._animationLast == 160 ? 0 : vm._animationLast;
		if (vm._animationLast >= 132)
			vm._npcTalking = false;
	}
}

int Scene3210::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 375 + (p.y - 469) * 40 / 49;
}

Common::U32String Scene3210::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 6 && vm.flag(kConsole))
		return vm._strings.translate("GPS");
	if (id == 9 && vm.flag(kSawManatee))
		return vm._strings.translate("MANATEE");
	return RunawayScene::hotspotName(vm, id);
}

const char *Scene3210::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 6 && vm.flag(kConsole))
		return "TAKE GPS FROM KOALA";
	if (id == 7 || id == 8) {
		if (!use)
			return "LOOK AT THE ENTRANCE CURTAIN";
		return vm.flag(kConsole) > 1 ? "RUN FROM THE HUT" : "LEAVE THE HUT";
	}
	return nullptr;
}

bool Scene3210::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at Koala.
		vm.say(1, vm.flag(kConsole) > 1);
		break;
	case 302: { // Talk to Koala.
		const uint pick = vm.randomVariant(3);
		if (pick < 2)
			vm.say(2, pick);
		else if (vm.restoredContentEnabled())
			vm.say(80);
		vm.approach(555, 469, 1);
		vm.animate(4, 109, 120);
		vm.converse();
		break;
	}
	case 303: // Look at the toys.
		if (vm.randomVariant(2)) {
			vm.say(3);
		} else {
			vm.moveHead(RunawayHeadMovement::kDown, 1);
			vm.say(3, 1);
		}
		break;
	case 304: // Take a toy.
		if (vm.flag(kConsole) > 1)
			vm.say(4, 2);
		else if (!vm.flag(kSawToys)) {
			vm.say(4);
			vm.setFlag(kSawToys);
		} else
			vm.say(4, vm.randomVariant(2));
		break;
	case 305: // Look at the right poster.
		vm.say(5, vm.randomVariant(2));
		break;
	case 306: // Take the right poster.
	case 308: // Take the middle poster.
	case 310: // Take the left poster.
		if (vm.randomVariant(2))
			vm.sayGlobal(4);
		else
			vm.say(action - 300);
		break;
	case 311: // Identify Koala's GPS.
		if (!vm.flag(kAskedGPS)) {
			vm.say(11);
		} else if (!vm.flag(kConsole)) {
			vm.say(11, 1);
			vm.setFlag(kConsole);
		} else {
			vm.say(11, 2);
		}
		break;
	case 312: // Take the GPS from Koala.
		useConsole(vm);
		break;
	case 313: // Look at the entrance curtain.
		vm.say(13, vm.randomVariant(2));
		break;
	case 314: // Leave the hut.
		if (!vm.flag(kConsole) && !vm.flag(kLeavingKoala)) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(14);
			vm.setFlag(kLeavingKoala);
		} else if (vm.flag(kConsole) > 1 && vm.flag(kLeavingKoala) < 2) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(14, 1);
			vm.setFlag(kLeavingKoala, 2);
		}
		vm.approach(543, 567, 4, false);
		vm.goTo(3053);
		break;
	case 315: // Use Little Demon on Koala.
		useLittleDemon(vm);
		break;
	case 320: // Give the sick parrot to Koala.
		vm.say(20, vm.flag(kConsole) > 1);
		break;
	case 325: // Examine the stuffed manatee.
		vm.say(24, vm.flag(kSawManatee) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawManatee);
		break;
	case 326: // Take the stuffed manatee.
		if (vm.flag(kConsole) < 2)
			vm.say(vm.randomVariant(2) ? 12 : 6);
		else
			vm.say(4, vm.randomVariant(3));
		break;
	default: return false;
	}
	return true;
}

void Scene3210::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(1, vm.flag(kKnowsToken) && !vm.flag(kGotToken));
	vm.enableQuestion(5, vm.flag(kConsole));
	vm.enableQuestion(12, vm.flag(kConsole) > 1);
	vm.enableQuestion(18, vm.flag(kAskedHut));
	vm.enableQuestion(22, vm.flag(kLostAolani));
	vm.enableQuestion(24, vm.flag(kConsole));
}

void Scene3210::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(80, topic.question);
	if (topic.question == 17) {
		vm.animate(4, 120, 109);
		vm.setPosition(555, 469, 1);
		return;
	}
	if (topic.answer == 255)
		return;

	// Koala answers with the sounds of his game. Brian interprets them.
	uint sound = vm.randomVariant(4);
	switch (topic.question) {
	case 3: sound = 1; break;
	case 5: sound = 0; break;
	case 12: sound = 4; break;
	case 14: sound = 2 + vm.randomVariant(2); break;
	default: break;
	}
	koalaResponse(vm, sound, 80, topic.question == 14 ? 13 + sound : topic.answer, vm._npcFrame < 80 || vm._npcFrame >= 122);
}

void Scene3210::koalaResponse(RunawayEngine &vm, uint sound, uint row, uint line, bool first) {
	// Koala looks up from the console once, then turns back for each answer.
	if (first)
		vm.animate(6, 61, 70);
	else
		vm.animate(6, 86, 80);
	vm.animate(6, 71, 80, true);
	vm.effect(108 + sound, true);
	vm.animate(6, 80, 87, true);
	vm.say(row, line);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
