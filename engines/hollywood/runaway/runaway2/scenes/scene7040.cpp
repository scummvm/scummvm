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

class Scene7040 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override { return 88; }
	bool canWalkInRoom(const RunawayEngine &vm) const override;
	void faceHotspot(RunawayEngine &vm, byte id) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"CONTROL PANEL", {690, 517}, {708, 506}, 301, 302, 0, 1, 1, 2, "LOWER PLATFORM"},
	{"MOUTH", {463, 517}, {463, 429}, 303, 304, 0, 1, 1, 2, "CLIMB UP TO THE MOUTH"},
	{"ROOM", {}, {512, 599}, 306, 307, 0, 0, 1, 4, "JUMP TO THE GROUND"},
	{"EYE", {}, {455, 429}, 308, 309, 0, 0, 1, 2, "CLIMB TO THE EYE"},
	{"EYE", {}, {570, 429}, 308, 309, 0, 0, 1, 2, "CLIMB TO THE EYE"},
	{"NOSE", {}, {507, 429}, 310, 311, 0, 0, 1, 2, "CLIMB TO THE NOSE"},
	{"UPPER HEAD", {}, {507, 429}, 312, 313, 0, 0, 1, 2, "CLIMB TO THE TOP OF THE HEAD"},
	{"EAR", {}, {230, 429}, 314, 315, 0, 0, 1, 2, "CLIMB TO THE EAR"},
	{"EAR", {}, {788, 429}, 314, 315, 0, 0, 1, 2, "CLIMB TO THE EAR"},
	{"EARRING", {}, {100, 429}, 316, 317, 0, 0, 1, 2, nullptr},
	{"EARRING", {}, {880, 429}, 321, 322, 0, 0, 1, 2, nullptr},
	{"MOTORIZED CATWALK", {}, {512, 535}, 318, 319, 0, 0, 4, 4, "GO DOWN TO THE CATWALK"},
};

const ItemAction kItems[] = {
	{kWhip, 10, 320, nullptr}, // Use the whip on the left earring.
	{kWhip, 11, 323, nullptr}, // Use the whip on the right earring.
};

} // End of anonymous namespace

static const Hotspot kLowerPlatform = {"CONTROL PANEL", {690, 517}, {708, 506}, 301, 302, 0, 1, 1, 4, "LOWER PLATFORM"};
static const Hotspot kEnterStatueMouth = {"MOUTH", {463, 517}, {463, 429}, 303, 305, 0, 1, 4, 4, "GO INTO THE MOUTH"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}
};

static const Scene7040 kStatueHeadScene;

const Room kScene7040 = {
	kStatueHead, 1024, 600, 11, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kStatueHeadScene
};

void Scene7040::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 7043) {
		vm.setPosition(505, 402, 5);
		const byte visits = vm.flag(kOverheardTarantula);
		switch (visits == 3 && vm.randomVariant(2) ? 1 + vm.randomVariant(2) : visits) {
		case 0:
			vm.reply(0, 1, 28);
			vm.reply(0, 2, 36);
			vm.reply(0, 3, 36);
			vm.say(0, 4);
			break;
		case 1:
			vm.reply(0, 5, 36);
			vm.reply(0, 6, 28);
			vm.reply(0, 7, 36);
			break;
		case 2:
			vm.reply(0, 8, 28);
			vm.reply(0, 9, 28);
			vm.reply(0, 10, 36);
			break;
		default:
			vm.say(0, 11);
			return;
		}
		if (visits < 3)
			vm.setFlag(kOverheardTarantula, visits + 1);
	} else if (entry == 7042) {
		vm.setPosition(463, 517, 5);
		vm.animate(7, 0, 39);
	} else {
		if (entry == 7040)
			vm.movie(421);
		vm.setPosition(690, 517, 1);
		if (!vm.flag(kVisitedHead))
			vm.say(0);
		vm.setFlag(kVisitedHead);
	}
}

void Scene7040::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (vm._inventory || vm._roomTime % 1000 >= elapsed)
		return;
	if (!vm.randomVariant(5))
		vm.setFlag(kClimbEarring, !vm.flag(kClimbEarring));
	if (vm._backgroundLine < 0 && vm.flag(kRaisedCatwalk) &&
			!vm._animation && vm._commands.empty() && vm._speechIndex < 0 && !vm.randomVariant(5)) {
		static const uint32 lines[] = {70400030, 70400070, 70400090, 70421000, 70421010, 70421020, 70421030, 70421040};
		vm.startBackgroundDialogue(lines[vm.randomVariant(ARRAYSIZE(lines))], 36);
	}
}

void Scene7040::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (!light)
		return;
	params.light[0] = params.light[2] = 70;
	params.light[1] = 60;
	params.shadowStrength = 0;
}

void Scene7040::draw(RunawayEngine &vm) const {
	if (vm.flag(kRaisedCatwalk)) {
		const uint mouth = vm._speechIndex >= 0 && !vm._npcSpeaking ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
		vm.drawGraphic(9, vm._animation ? vm._animationFrame : vm._npcFrame + mouth);
	} else {
		vm.drawActor();
		vm.drawGraphic(4);
	}
}

void Scene7040::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{5, 1, 463, 100, {7, 14, 24, 29, 41, 47}},
		{7, 1, 463, 800, {5, 10, 13}},
		{7, 12, 463, 100, {30, 33}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

bool Scene7040::canWalkInRoom(const RunawayEngine &vm) const {
	return !vm.flag(kRaisedCatwalk);
}

void Scene7040::faceHotspot(RunawayEngine &vm, byte id) const {
	// Only Brian's head is visible when the catwalk is raised.
	const uint target = id == 8 || id == 10 ? 16 : id == 1 || id == 9 || id == 11 ? 35 : 0;
	if (target == vm._npcFrame)
		return;
	if (!vm._npcFrame || !target) {
		if (target == 16 || vm._npcFrame == 16)
			vm.animate(9, target ? 11 : 15, target ? 15 : 11);
		else
			vm.animate(9, target ? 51 : 46, target ? 46 : 51);
	} else {
		vm.animate(9, target == 35 ? 27 : 34, target == 35 ? 34 : 27);
	}
	vm._npcFrame = target;
}

const Hotspot *Scene7040::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm.flag(kReturnedFromHead) && !vm.flag(kRaisedCatwalk))
		return &kLowerPlatform;
	if (id == 2 && vm.flag(kEnteredMouth))
		return &kEnterStatueMouth;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene7040::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 7 && vm.flag(kSawCrown))
		return vm._strings.translate("CROWN");
	if ((id == 8 || id == 9) && vm.flag(kSawEar))
		return vm._strings.translate("EAR-HORN");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene7040::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (vm.flag(kRaisedCatwalk) ? (id >= 4 && id <= 7) : id == 12)
		return 0;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene7040::canSkipExit(const RunawayEngine &vm, byte id) const {
	return (id == 1 && !vm.flag(kRaisedCatwalk) && vm.flag(kReturnedFromHead)) || (id == 2 && vm.flag(kEnteredMouth));
}

const char *Scene7040::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 3 && !use)
		return "LOOK DOWN";
	if ((id == 10 || id == 11) && use)
		return vm.flag(kClimbEarring) ? "CLIMB TO THE EARRING" : "SWING ON THE EARRING";
	if (id == 7 && vm.flag(kSawCrown))
		return use ? "CLIMB TO THE CROWN" : "LOOK AT CROWN";
	if ((id == 8 || id == 9) && vm.flag(kSawEar))
		return use ? "CLIMB TO THE EAR-HORN" : "LOOK AT EAR-HORN";
	return nullptr;
}

bool Scene7040::performAction(RunawayEngine &vm, uint action) const {
	const bool raised = vm.flag(kRaisedCatwalk);
	switch (action) {
	case 301: // Look at the control panel.
		vm.say(1, raised);
		break;
	case 302: // Lower the platform.
		if (raised) {
			const uint choice = vm.randomVariant(3);
			if (choice)
				vm.say(2, choice);
			else
				vm.sayGlobal(5);
		} else {
			if (!vm.flag(kReturnedFromHead))
				vm.say(2);
			vm.setFlag(kReturnedFromHead);
			if (!vm.skippingExit())
				vm.movie(422);
			vm.goTo(7023);
		}
		break;
	case 303: // Look at the statue's mouth.
		vm.say(3, vm.flag(kEnteredMouth) ? 1 + vm.randomVariant(2) : 0);
		break;
	case 304: // Climb up to the mouth.
	case 305: // Enter the mouth.
		if (!raised) {
			if (!vm.flag(kEnteredMouth))
				vm.say(4);
			vm.animate(5, 0, 48);
		}
		vm.goTo(7070);
		break;
	case 306: // Look down into the room.
	case 307: { // Jump to the ground.
		const Flag tried = action == 306 ? kSawHeadRoom : kTriedHeadRoom;
		if (raised && !vm.flag(tried)) {
			vm.say(action - 300, 2);
			vm.setFlag(tried);
		} else {
			vm.say(action - 300, vm.randomVariant(raised && action == 307 ? 3 : 2));
		}
		break;
	}
	case 308: // Look at an eye.
		vm.say(8, vm.randomVariant(2));
		break;
	case 309: { // Climb to an eye.
		const uint choice = vm.flag(kTriedEye) ? vm.randomVariant(3) : 1;
		if (choice)
			vm.say(9, choice - 1);
		else
			vm.sayGlobal(25);
		vm.setFlag(kTriedEye);
		break;
	}
	case 310: // Look at the nose.
	case 311: // Climb to the nose.
		if (!vm.flag(kSawNose)) {
			vm.say(10);
			vm.say(10, 1);
			vm.setFlag(kSawNose);
		} else if (action == 310) {
			vm.say(10, 2 * vm.randomVariant(2));
		} else {
			vm.say(11, vm.randomVariant(2));
		}
		break;
	case 312: // Look at the top of the head or the crown.
		vm.say(12, vm.flag(kSawCrown) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawCrown);
		break;
	case 313: // Climb to the top of the head or the crown.
		vm.say(13, vm.flag(kTriedCrown) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedCrown);
		break;
	case 314: // Look at an ear or ear-horn.
		vm.say(14, vm.flag(kSawEar) ? vm.randomVariant(3) : 0);
		vm.setFlag(kSawEar);
		break;
	case 315: // Climb to an ear or ear-horn.
		switch (vm.randomVariant(4)) {
		case 0: vm.say(15); break;
		case 1: vm.sayGlobal(25); break;
		case 2: vm.sayGlobal(14, vm.randomVariant(3)); break;
		case 3: vm.say(13); break;
		}
		break;
	case 316: // Look at the left earring.
	case 321: // Look at the right earring.
		vm.say(16, (action == 316 ? 2 : 0) + vm.randomVariant(2));
		break;
	case 317: // Swing on or climb to the left earring.
		vm.say(17, 2 + vm.flag(kClimbEarring));
		break;
	case 322: // Swing on or climb to the right earring.
		vm.say(17, vm.randomVariant(2));
		break;
	case 318: // Look at the motorized catwalk.
		vm.say(18);
		break;
	case 319: // Climb down to the catwalk.
		vm.say(17, 3);
		break;
	case 320: // Use the whip on the left earring.
		if (!raised) {
			vm.say(20);
		} else if (!vm.has(kWalkieTalkie)) {
			if (!vm.flag(kNeedRadio)) {
				vm.say(20, 1);
				vm.say(20, 2);
				vm.setFlag(kNeedRadio);
			} else {
				vm.say(20, 2 + vm.randomVariant(2));
			}
		} else {
			vm.say(20, vm.flag(kNeedRadio) ? 3 : 1);
			vm.say(20, 4);
			vm.goTo(7130);
		}
		break;
	case 323: // Use the whip on the right earring.
		vm.say(20);
		break;
	default:
		return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
