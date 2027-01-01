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

namespace Hollywood {
namespace Runaway2 {

class Scene7080 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id >= 1 && id <= 4; }
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"GALLERY", {}, {512, 599}, 301, 302, 0, 0, 4, 4, "RETURN TO THE STATUE'S MOUTH"},
	{"GALLERY", {}, {512, 599}, 301, 302, 0, 0, 4, 4, "RETURN TO THE STATUE'S MOUTH"},
	{"OPENING", {}, {512, 0}, 303, 304, 0, 0, 4, 4, "LOOK THROUGH THE OPENING"},
	{"OPENING", {}, {512, 0}, 303, 304, 0, 0, 4, 4, "LOOK THROUGH THE OPENING"},
};

const ItemAction kItems[] = {
	{kAdelina, 3, 306, "THROW ADELINA THROUGH THE SLOT"}, // Throw Adelina through the opening.
	{kAdelina, 4, 306, "THROW ADELINA THROUGH THE SLOT"}, // Throw Adelina through the opening.
	{kNoItem, 3, 305, "THROW # THROUGH THE OPENING"}, // Throw another item through the opening.
	{kCatalyzingGlove, 4, 1, nullptr}, // Throw the catalyzing glove through the opening.
	{kMarbles, 4, 1, "THROW # THROUGH THE OPENING"}, // Throw the marbles through the opening.
	{kSocketCam, 4, 1, "THROW # THROUGH THE OPENING"}, // Throw the socket cam through the opening.
	{kWorkGlove, 4, 1, "THROW # THROUGH THE OPENING"}, // Throw the work glove through the opening.
	{kNoItem, 4, 305, "THROW # THROUGH THE OPENING"}, // Throw another item through the opening.
};

void lookThroughOpening(RunawayEngine &vm) {
	if (!vm.skippingExit()) {
		vm.animate(16, 1, 17);
		vm.delay(180);
	}
}

void swapSpider(RunawayEngine &vm) {
	vm.sayGlobal(230, 3);
	vm.animate(14, 1, 49);
	vm.sayGlobal(231);
	vm.delay(4000);
	vm.replyGlobal(231, 1, 34);
	vm.queueTake(kAdelina);
	vm.animate(14, 50, 112, true);
	vm.replyGlobal(231, 2, 28);
	vm.replyGlobal(231, 3, 28);
	vm.replyGlobal(231, 4, 17);
	vm.replyGlobal(231, 5, 28);
	vm.sayGlobal(231, 7);
	vm.animate(14, 112, 137);
	vm.animate(8, 15, 30);
	vm.movie(51);
	vm.animate(10, 0, 27);
	vm.setPosition(470, 485, 4);
	vm.give(kStrongBag);
	vm.changeFlag(kSwappedSpider);
	vm.changeFlag(kRaisedCatwalk);
	vm.showItem(kWorkGlove);
	vm.sayGlobal(231, 8);
	vm.hideItem();
	vm.sayGlobal(230, 4);
	vm.approach(470, 485, 0);
	vm.sayGlobal(230, 5);
	lookThroughOpening(vm);
	vm.goTo(7012);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kAnimation}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation},
	{16, RoomGraphic::kAnimation}
};

static const Scene7080 kOpeningScene;

const Room kScene7080 = {
	kOpening, 1024, 600, 18, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 202, 80, kOpeningScene
};

void Scene7080::enter(RunawayEngine &vm, uint entry) const {
	vm.setPosition(470, 485, 0);
	if (entry >= 7081 && entry <= 7084) {
		vm.animate(16, 17, 31);
		if (entry != 7083)
			vm.approach(470, 485, 4);
	}
	switch (entry) {
	case 7080:
		if (!vm.flag(kVisitedOpening)) {
			vm.animate(4, 0, 0);
			vm.say(0);
		}
		vm.animate(4, 1, 65);
		vm.setPosition(470, 485, 0);
		if (!vm.flag(kVisitedOpening)) {
			vm.reply(0, 1, 36);
			vm.say(0, 2);
			lookThroughOpening(vm);
			vm.setFlag(kVisitedOpening);
			vm.goTo(7011);
		}
		break;
	case 7082:
		vm.animate(12, 1, 1);
		vm.animate(12, 1, 15);
		vm.say(4, 25);
		vm.animate(12, 15, 53);
		for (uint i = 0; i < 4; ++i)
			vm.animate(12, 54, 74);
		vm.animate(12, 54, 88);
		vm.say(4, 26);
		vm.animate(12, 99, 104);
		vm.say(4, 27);
		vm.animate(12, 115, 130);
		vm.setPosition(470, 485, 4);
		vm.say(4, 28);
		vm.reply(4, 29, 36);
		vm.startWalk(470, 485, 0);
		vm.reply(4, 30, 28);
		vm.waitForWalk();
		lookThroughOpening(vm);
		vm.goTo(7010);
		break;
	case 7083:
		swapSpider(vm);
		break;
	case 7084:
		vm.sayGlobal(232, 9);
		break;
	case 7085:
		vm.animate(8, 9, 9);
		vm.say(8);
		vm.animate(8, 10, 30);
		vm.movie(52);
		vm.animate(10, 0, 27);
		vm.setPosition(470, 485, 4);
		vm.receive(kWalkieTalkie, 8, 1);
		vm.setFlag(kTookRadio);
		break;
	}
}

void Scene7080::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	if (!light)
		return;
	params.light[0] = params.light[2] = 30;
	params.light[1] = 20;
}

int Scene7080::speechPose(uint animation, uint frame) const {
	if ((animation == 12 && (frame == 15 || frame == 88 || frame == 104)) ||
			(animation == 14 && frame == 49))
		return frame;
	return -1;
}

void Scene7080::draw(RunawayEngine &vm) const {
	vm.drawActor();
}

void Scene7080::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{4, 1, 512, 100, {7, 13, 22, 29, 38, 45, 52, 58}},
		{6, 1, 512, 100, {7, 12, 19, 27, 35, 43, 50}},
		{8, 1, 512, 100, {7, 14, 23}},
		{10, 1, 512, 100, {5, 14, 19, 25}},
		{12, 1, 512, 100, {44, 124, 128}},
		{16, 1, 512, 100, {9, 15, 26, 31}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

bool Scene7080::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look down the gallery.
		vm.say(1);
		break;
	case 302: // Return to the statue's mouth.
		vm.animate(6, 1, 51);
		vm.goTo(7071);
		break;
	case 303: // Look at the opening.
		if (vm.flag(kVisitedColiseum))
			vm.say(3, 1 + vm.randomVariant(2));
		else
			vm.say(3, vm.flag(kSawOpening) ? 2 * vm.randomVariant(2) : 0);
		vm.setFlag(kSawOpening);
		break;
	case 304: // Look through the opening.
		lookThroughOpening(vm);
		vm.goTo(7010);
		break;
	case 306: // Throw Adelina through the opening.
		if (!vm.flag(kSawCrate)) {
			vm.sayGlobal(230);
		} else if (vm.flag(kDroveOffSoldiers) == 2) {
			swapSpider(vm);
		} else {
			vm.sayGlobal(230, vm.flag(kNeedDistraction) ? 2 : 1);
			vm.setFlag(kNeedDistraction);
		}
		break;
	default:
		return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
