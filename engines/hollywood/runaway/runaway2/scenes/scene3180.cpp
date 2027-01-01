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

class Scene3180 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {181, 442}, {158, 422}, 301, 302, 0, 1, 4, 4, nullptr},
	{"WOODEN FIGURE", {644, 601}, {751, 532}, 303, 304, 0, 0, 1, 2, "SIT INSIDE THE FIGURE"},
	{"TURTLE SHELLS", {365, 450}, {343, 420}, 306, 307, 1, 1, 1, 2, nullptr},
	{"PILE OF STONE", {0, 0}, {169, 713}, 308, 309, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {287, 427}, 310, 318, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {425, 410}, 310, 318, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {37, 461}, 310, 311, 0, 0, 1, 2, nullptr},
	{"TIKI", {0, 0}, {77, 477}, 310, 311, 0, 0, 1, 2, nullptr},
	{"COOKING UTENSILS", {0, 0}, {532, 500}, 312, 313, 0, 0, 1, 2, "TAKE SOME KITCHEN ITEMS"},
	{"PRIMITIVE DRESSING TABLE", {455, 457}, {495, 428}, 314, 315, 1, -1, 1, 2, "TAKE SOMETHING FROM THE PRIMITIVE DRESSING TABLE"}
};

const ItemAction kItems[] = {
	{kAolani, 2, 316, "STICK AOLANI ONTO THE WOODEN FIGURE"}, // Put Aolani on the throne or give her to Kai.
	{kTurtleShell, 3, 320, "LEAVE THE TURTLE SHELL IN ITS PLACE"}, // Return the turtle shell.
	{kAolani, 4, 317, "LEAVE AOLANI ON THE PILE OF STONE"} // Leave Aolani on the ceremonial basin.
};

const Response kResponses[] = {
	{317, 16} // Leave Aolani on the ceremonial basin.
};

const Topic kTopics[] = {
	{0, 0, 0, 10, 11, true, true},
	{0, 1, 10, 13, 14, true, false},
	{0, 2, 255, 15, 0, false, false},
	{0, 3, 0, 17, 18, false, false},
	{0, 4, 0, 20, 18, false, true},
	{0, 5, 255, 21, 22, true, false},
	{10, 0, 10, 25, 26, true, false},
	{10, 1, 10, 27, 0, true, false},
	{10, 2, 0, 29, 255, true, false}
};

void wakeKai(RunawayEngine &vm) {
	if (!vm.flag(kMetFigure)) {
		vm.say(5);
		vm.approach(644, 601, 1);
		vm.say(80);
		vm.say(80, 1);
	}
	vm.say(80, 2);
	const bool alternate = vm.randomVariant(2);
	vm.reply(90, alternate ? 3 : 2, 33);
	vm.effect(147);
	if (alternate)
		vm.animate(17, 86, 123);
	else
		vm.animate(17, 0, 24);
	vm.reply(90, 4, 33);
	if (!vm.flag(kMetFigure))
		vm.changeFlag(kMetFigure);
	vm.converse();
}

} // End of anonymous namespace

static const Hotspot kKaiAtHut = {"KAI", {644, 601}, {751, 532}, 304, 305, 0, 1, 3, 3, "SPEAK WITH KAI"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kPatch}, {6, RoomGraphic::kAnimation},
	{8, RoomGraphic::kAnimation}, {10, RoomGraphic::kAnimation}, {12, RoomGraphic::kPatch},
	{13, RoomGraphic::kAnimation}, {15, RoomGraphic::kAnimation}, {17, RoomGraphic::kAnimation}
};

static const Scene3180 kRitualHutScene;

const Room kScene3180 = {
	kRitualHut, 1024, 900, 19, {0, 0, 0, 116},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kRitualHutScene
};

void Scene3180::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3182) {
		vm.setFlag(kKaiInHut);
		vm._position = Common::Point(416, 601);
		vm._facing = 3;
		vm.animate(15, 0, 0);
		vm.reply(0, 1, 33);
		vm.say(0, 2);
		vm.reply(0, 3, 33);
		vm.animate(15, 11, 67);
		vm.say(0, 4);
		vm.approach(519, 625, 3);
		vm.say(0, 5);
		vm.effect(147);
		vm.animate(17, 0, 24);
		vm.reply(0, 6, 33);
		vm.setPosition(519, 625, 1);
		for (uint i = 7; i <= 11; i += 2) {
			vm.say(0, i);
			vm.reply(0, i + 1, 33);
		}
		vm.animate(17, 123, 86);
		vm.setPosition(519, 625, 4);
		vm.say(0, 13);
		return;
	}

	vm._position = Common::Point(181, 442);
	vm._facing = 3;
	vm.animate(8, 1, 51);
	vm.setPosition(181, 442, 3);
	if (entry == 3181) {
		vm.approach(321, 567, 3);
		vm.say(18);
		vm.approach(644, 601, 1);
		vm.reply(18, 1, 33);
		for (uint i = 2; i <= 8; i += 2) {
			vm.say(18, i);
			vm.reply(18, i + 1, 33);
		}
		vm.animate(13, 1, 31);
		vm.queueTake(kSpellBook);
		vm.animate(17, 172, 172);
		vm.reply(18, 10, 33);
		vm.effect(146);
		vm.animate(17, 183, 253);
		vm.approach(185, 699, 5);
		vm.movie(39);
		vm.goTo(3035);
	} else if (!vm.flag(kVisitedHut)) {
		vm.say(0);
		vm.setFlag(kVisitedHut);
	}
}

void Scene3180::advance(RunawayEngine &vm) const {
	if (vm._animation == 17) {
		vm._npcBlink = false;
		return;
	}
	// Kai comes out of the figure while Brian approaches with the book.
	if (vm._entry == 3181 && vm._position.x > 525 && vm._npcFrame < 24) {
		if (!vm._npcFrame)
			vm._audio.playEffect(147);
		++vm._npcFrame;
		return;
	}
	vm._npcBlink = !vm._npcBlink && (vm._npcFrame == 24 || vm._npcFrame == 129 || vm._npcFrame == 172) && !vm.randomVariant(15);
	// While the player reads the choices, Kai can lean to either side.
	// He finishes the gesture once Brian asks the next question.
	if (vm._npcFrame >= 35 && vm._npcFrame <= 77) {
		if (vm._dialogue && (vm._npcFrame == 51 || vm._npcFrame == 74))
			return;
		if (vm._npcFrame == 53 || vm._npcFrame == 77)
			vm._npcFrame = 24;
		else
			++vm._npcFrame;
	} else if (vm._dialogue && vm._npcFrame == 24) {
		vm._npcHold += 80;
		if (vm._npcHold >= (11 + vm._topicIndices.size()) * 1000)
			vm._npcFrame = vm.randomVariant(2) ? 35 : 55;
	} else {
		vm._npcHold = 0;
	}
}

void Scene3180::adjustCamera(RunawayEngine &vm) const {
	vm._camera = Common::Point(0, CLIP<int>(vm._position.y - 464, 0, 176) * vm._room->cameraLimits.bottom / 176);
}

void Scene3180::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	if (vm.flag(kTookShell))
		vm.drawGraphic(5);
	const uint mouth = vm._npcSpeaking && vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	uint kai = vm._npcFrame;
	if (vm._animation == 17)
		kai = frame;
	else if (bank == 13)
		kai = 140 + frame;
	if (kai == 24 || kai == 129 || kai == 172) {
		vm.drawGraphic(17, kai + mouth);
		if (vm._npcBlink)
			vm.drawGraphic(17, kai + 9);
	} else {
		vm.drawGraphic(17, kai);
	}
	if (bank == 15)
		vm.drawGraphic(15, !frame ? mouth : frame);
	vm.drawGraphic(6, bank == 8 ? frame : bank == 10 ? 86 + frame : 0);
	if (bank == 8 || bank == 10 || bank == 13) {
		vm.drawGraphic(bank, frame);
		if (bank == 8)
			vm.drawGraphic(12);
	} else {
		vm.drawBrian();
	}
	vm.drawGraphic(4, 0, 0, 166 - vm._camera.y);
}

uint Scene3180::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 15 || vm._animation == 17)
		return 80;
	return kAnimationFrameTime;
}

void Scene3180::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{8, 10, 181, 442, {5, 12, 22, 27, 33}},
		{10, 10, 181, 442, {17, 23, 28}},
		{15, 10, 890, 469, {22, 29, 35, 42, 49, 57, 63}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{8, 13, 148, 1}, {8, 30, 149, 1},
		{10, 7, 148, 1}, {10, 30, 149, 1}, {15, 22, 142, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);

	if (vm._animation == 17 && first == 125 && vm._animationLast == 129)
		vm._commandDelay = vm._audio.playAt(140 + vm.randomVariant(4), 693, 0, 636, 255);
}

void Scene3180::reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const {
	if (vm._animation == 17 && first <= 100 && last >= 100)
		vm._audio.playEffect(147);
	// During the handoff the soldier moves forward as Brian's photo strip runs backwards.
}

void Scene3180::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 17) {
		switch (vm._animationLast) {
		case 86: vm._npcFrame = 0; break;
		case 123: case 125: vm._npcFrame = 24; break;
		default: vm._npcFrame = vm._animationLast; break;
		}
	}
}

bool Scene3180::turnToSpeak(RunawayEngine &vm) const {
	if (vm._entry == 3181 && vm._npcFrame < 24)
		return false;
	return vm._npcFrame < 35 || vm._npcFrame > 77;
}

int Scene3180::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 230 + (p.y - 434) * 14 / 53 - (p.x - 850) * 3 / 500;
}

const Hotspot *Scene3180::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm.flag(kKaiInHut))
		return &kKaiAtHut;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene3180::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm.flag(kSawFigure) && !vm.flag(kKaiInHut))
		return vm._strings.translate("MACABRE THRONE");
	if (id == 4 && vm.flag(kSawStones))
		return vm._strings.translate("CEREMONIAL BASIN");
	if (id == 10 && vm.flag(kSawDressingTable))
		return vm._strings.translate("SHRINE");
	return RunawayScene::hotspotName(vm, id);
}

const char *Scene3180::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 2 && !vm.flag(kKaiInHut) && vm.flag(kSawFigure))
		return "SIT ON THE THRONE";
	if (use && id == 3 && vm.flag(kTookShell))
		return "TAKE ANOTHER TURTLE SHELL";
	if (use && id == 10 && vm.flag(kSawDressingTable))
		return "RANSACK THE SHRINE";
	return nullptr;
}

const char *Scene3180::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm.flag(kKaiInHut))
		return "GIVE # TO KAI";
	if (id == 2 && vm._selected == kAolani && vm.flag(kSawFigure))
		return "STICK AOLANI ON THE MACABRE THRONE";
	if (id == 4 && vm._selected == kAolani && vm.flag(kSawStones))
		return "LEAVE AOLANI ON THE CEREMONIAL BASIN";
	return nullptr;
}

bool Scene3180::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the door.
		vm.say(1, vm.randomVariant(2));
		break;
	case 302: // Leave the ritual hut.
		vm.animate(10, 1, 38);
		vm.goTo(3201);
		break;
	case 303: // Inspect the wooden throne.
		if (!vm.flag(kSawFigure)) {
			vm.say(3);
			vm.setFlag(kSawFigure);
		}
		vm.say(3, vm.flag(kKaiInHut) ? 3 : 1 + vm.randomVariant(2));
		break;
	case 304: // Sit on the throne or look at Kai.
		if (!vm.flag(kSawFigure)) {
			vm.say(3);
			vm.setFlag(kSawFigure);
		}
		vm.say(4, vm.flag(kKaiInHut) ? 2 : vm.flag(kTriedFigure) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedFigure);
		break;
	case 305: // Talk to Kai.
		wakeKai(vm);
		break;
	case 306: // Look at the turtle shells.
		vm.say(6, vm.flag(kSawShells) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawShells);
		break;
	case 307: // Take a turtle shell.
		if (vm.flag(kTookShell)) {
			vm.say(7, 2);
		} else {
			if (!vm.flag(kSawShells))
				vm.say(6);
			vm.say(7);
			vm.reach(4, 0);
			vm.changeFlag(kTookShell);
			vm.receive(kTurtleShell, 7, 1);
		}
		break;
	case 308: // Examine the ceremonial basin.
		vm.say(8, vm.flag(kSawStones) ? vm.randomVariant(2) : 0);
		vm.setFlag(kSawStones);
		break;
	case 309: // Take a stone.
		if (vm.randomVariant(2))
			vm.sayGlobal(6, vm.randomVariant(2));
		else
			vm.sayGlobal(7);
		break;
	case 310: // Look at a tiki.
		vm.say(10, vm.randomVariant(4));
		break;
	case 311: // Take one of the two leftmost tikis.
	case 318: { // Take one of the tikis by the shells.
		const uint pick = vm.randomVariant(4);
		if (pick == 3)
			vm.sayGlobal(14, action == 311 ? vm.randomVariant(3) : 0);
		else
			vm.say(11, pick ? pick + 1 : (action == 318 ? 1 : 0));
		break;
	}
	case 312: // Look at the cooking utensils.
	case 313: // Take the cooking utensils.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 314: { // Inspect the shrine.
		const byte looks = vm.flag(kSawDressingTable);
		vm.say(14, looks < 2 ? looks : 1 + vm.randomVariant(2));
		if (looks < 2)
			vm.setFlag(kSawDressingTable, looks + 1);
		break;
	}
	case 315: // Search the shrine.
		if (!vm.flag(kSawDressingTable)) {
			vm.say(14);
			vm.setFlag(kSawDressingTable);
		}
		vm.approach(455, 457, 1);
		vm.say(15, vm.flag(kUsedDressingTable) ? vm.randomVariant(2) : 0);
		vm.setFlag(kUsedDressingTable);
		break;
	case 316: // Put Aolani on the throne or give her to Kai.
		vm.say(16, vm.flag(kKaiInHut));
		break;
	case 320: // Return the turtle shell.
		vm.sayGlobal(21, vm.randomVariant(2));
		break;
	default: return false;
	}
	return true;
}

void Scene3180::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(15, vm.flag(kMetFigure));
	vm.enableQuestion(17, vm.flag(kHeardAboutBurial) && !vm.flag(kAskedGrave));
	vm.enableQuestion(20, vm.flag(kAskedGrave) && !vm.flag(kFoundGrave));
}

void Scene3180::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	auto gesture = [&vm](uint line, uint followUp) {
		vm.animate(17, 125, 129);
		if (line)
			vm.reply(90, line, 33);
		if (followUp)
			vm.reply(90, followUp, 33);
		vm.animate(17, 129, 125);
	};
	vm.say(80, topic.question);
	switch (topic.question) {
	case 10:
		vm.reply(90, 10, 33);
		gesture(11, 12);
		break;
	case 13:
		if (!vm.flag(kAskedBook))
			vm.reply(90, 13, 33);
		gesture(14, 0);
		vm.setFlag(kAskedBook);
		break;
	case 15:
		vm.reply(90, 15, 33);
		vm.say(80, 16);
		vm.animate(17, 123, 86);
		break;
	case 17:
		vm.reply(90, 17, 33);
		gesture(18, 0);
		vm.reply(90, 19, 33);
		vm.setFlag(kAskedGrave);
		vm.enableQuestion(17, false);
		vm.enableQuestion(20, !vm.flag(kFoundGrave));
		break;
	case 20:
		vm.reply(90, 20, 33);
		gesture(18, 0);
		break;
	case 21: {
		const bool wave = vm.flag(kMetFigure) < 2 || vm.randomVariant(2);
		vm.reply(90, vm._restoredContent && !wave ? topic.answer : 21, 33);
		if (wave)
			gesture(0, 0);
		vm.setFlag(kMetFigure, 2);
		vm.animate(17, 123, 86);
		break;
	}
	case 25:
		vm.reply(90, 25, 33);
		gesture(26, 0);
		vm.setFlag(kAskedGrimarium);
		break;
	case 27:
		vm.reply(90, 27, 33);
		if (!vm.flag(kHeardAboutBurial)) {
			vm.say(80, 28);
			vm.reply(90, 28, 33);
			vm.setFlag(kHeardAboutBurial);
			vm.enableQuestion(17);
		}
		break;
	default:
		break;
	}
}

void Scene3180::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(21);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
