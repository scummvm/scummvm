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

class Scene2090 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 29; }

private:
	static void advanceLakeIdle(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"SHELTER", {}, {}, 301, 302, -1, -1, 4, 4, "RETURN TO #"},
	{"JOSHUA", {}, {}, 303, 304, 0, 0, 1, 3, "TALK WITH JOSHUA"},
	{"LAKE", {}, {}, 305, 306, 0, 0, 1, 2, "GO INTO THE LAKE"},
};

const ItemAction kItems[] = {
	{kStick, 2, 310, "THROW # AT JOSHUA"}, // Throw the hockey stick at Joshua.
	{kAntlers, 2, 311, "THROW # AT JOSHUA"}, // Throw the antlers at Joshua.
	{kPlasticTube, 3, 315, "EMPTY LAKE WITH PLASTIC TUBE"}, // Drain the lake with the plastic tube.
	{kNoItem, 2, 312, "THROW # AT JOSHUA"}, // Throw another item at Joshua.
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}
};

static const Scene2090 kLakeScene;

const Room kScene2090 = {
	kLake, 1044, 620, 14, {10, 10, 10, 10},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kLakeScene
};

void Scene2090::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(605, 590);
	vm._facing = 1;
	switch (entry) {
	case 2090:
		vm._npcFrame = 399;
		vm.animate(6, 6, 78);
		if (!vm.flag(kSeenLake))
			vm.say(0);
		vm.setFlag(kSeenLake);
		break;
	case 2091:
		vm.animate(10, 0, 56);
		vm.animate(10, 57, 135, true);
		vm.say(10);
		vm.animate(10, 136, 146, true);
		vm.say(10, 1);
		vm.movie(25);
		vm.goTo(2075);
		break;
	case 2092:
		vm.movie(25);
		vm.goTo(2014);
		break;
	}
}

void Scene2090::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 60 < elapsed)
		advanceLakeIdle(vm);
}

void Scene2090::advance(RunawayEngine &vm) const {
	// Joshua finishes his current motion before turning to answer Brian.
	const bool called = vm._npcTalking || (vm._heldAnimation == 6 && vm._heldFrame == 178) ||
			(vm._animation == 6 && vm._animationFrame >= 200 && vm._animationFrame <= 209);
	switch (vm._npcFrame) {
	case 34:
		vm._npcFrame = called ? 75 : 35;
		break;
	case 75:
		vm._npcFrame = !called && vm.randomVariant(2) ? 34 : 76;
		break;
	case 101: case 164: case 222: case 399: case 456: {
		static const uint starts[] = {0, 102, 165, 223};
		vm._npcFrame = called ? 400 : starts[vm.randomVariant(ARRAYSIZE(starts))];
		break;
	}
	case 249:
		vm._npcFrame = called ? 329 : 250;
		break;
	case 329:
		vm._npcFrame = !called && vm.randomVariant(2) ? 249 : 330;
		break;
	case 421:
		if (!called)
			vm._npcFrame = 433;
		break;
	default:
		++vm._npcFrame;
		break;
	}
	switch (vm._npcFrame) {
	case 238: case 246: case 254: case 262: case 270: case 278: case 286: case 294: case 302:
	case 312: case 318: case 327: case 334: case 342: case 350: case 359: case 366: case 374: case 380: case 389:
		vm._audio.playEffect(162 + vm.randomVariant(2));
		break;
	default:
		break;
	}
}

void Scene2090::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	vm.drawGraphic(4, vm._roomTime / 80);
	vm.drawGraphic(8, vm._npcFrame == 421 && vm._npcSpeaking && vm._speechIndex >= 0 ? 422 + mouth : vm._npcFrame);
	if (vm._entry == 2091)
		vm.drawGraphic(10, frame);
	else if (anim == 6 && (vm._animation || frame == 178))
		vm.drawGraphic(6, frame == 178 ? 178 + mouth : frame);
	else
		vm.drawGraphic(6, vm._overlayFrame ? vm._overlayFrame : 78);
}

void Scene2090::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{6, 15, 162, 2}, {6, 30, 162, 2}, {6, 45, 162, 2},
		{6, 60, 162, 2}, {6, 72, 162, 2}, {6, 222, 162, 2},
		{6, 232, 162, 2}, {6, 242, 162, 2}, {6, 256, 162, 2},
		{6, 270, 162, 2}, {6, 284, 162, 2},
		{10, 13, 162, 2}, {10, 28, 162, 2}, {10, 43, 162, 2},
		{10, 56, 162, 2}, {10, 67, 162, 2}, {10, 18, 156, 1},
		{10, 102, 161, 1}, {10, 135, 160, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

bool Scene2090::turnToSpeak(RunawayEngine &vm) const {
	vm._npcTalking = true;
	return vm._npcFrame == 421;
}

bool Scene2090::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look towards the shelter.
		vm.say(1);
		break;
	case 302: // Return to the shelter.
		vm.animate(6, 210, 292);
		vm.goTo(2072);
		break;
	case 303: // Look at Joshua.
		vm.say(2, vm.randomVariant(3));
		break;
	case 304: { // Talk to Joshua.
		const uint variant = vm.flag(kTalkedAtLake) ? 3 + vm.randomVariant(3) * 2 : 0;
		vm.animate(6, 164, 178);
		vm.say(3, variant);
		vm.animate(6, 200, 209);
		vm.reply(3, variant + 1);
		if (!vm.flag(kTalkedAtLake)) {
			vm.say(3, 2);
			vm.setFlag(kTalkedAtLake);
		}
		break;
	}
	case 305: // Look at the lake.
	case 306: // Go into the lake.
		vm.say(action - 301, vm.randomVariant(2));
		break;
	case 310: // Throw the hockey stick at Joshua.
		vm.say(6, vm.flag(kTriedLakeStick));
		vm.setFlag(kTriedLakeStick);
		break;
	case 311: // Throw the antlers at Joshua.
		vm.say(7, vm.flag(kTriedLakeAntlers) ? vm.randomVariant(2) : 0);
		vm.setFlag(kTriedLakeAntlers);
		break;
	case 312: // Throw another item at Joshua.
		vm.say(8, vm.randomVariant(3));
		break;
	case 315: // Drain the lake with the plastic tube.
		vm.say(9);
		break;
	default:
		return false;
	}
	return true;
}

void Scene2090::advanceLakeIdle(RunawayEngine &vm) {
	if (vm._entry == 2090 && !vm._animation && vm._speechIndex < 0 && vm._commands.empty()) {
		if (vm._overlayFrame == 122 || vm._overlayFrame == 163) {
			vm._overlayFrame = 0;
		} else if (vm._overlayFrame) {
			++vm._overlayFrame;
		} else {
			const uint choice = vm.randomVariant(300);
			if (choice < 2)
				vm._overlayFrame = choice == 0 ? 79 : 123;
		}
	} else {
		vm._overlayFrame = 0;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
