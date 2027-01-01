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

class Scene3120 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id == 1; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"BASEMENT EXIT", {315, 332}, {595, 300}, 301, 302, 0, 1, 4, 4, "LEAVE BASEMENT"},
	{"LAMP", {825, 285}, {888, 268}, 303, 304, 0, 1, 1, 2, "USE #"},
	{"CIRCUIT-BREAKER PANEL", {210, 336}, {210, 336}, 305, 306, 0, 0, 1, 2, "GET TO WORK ON THE CIRCUIT-BREAKER PANEL"},
	{"BIG BOTTLE", {0, 0}, {643, 345}, 307, 308, 0, 0, 1, 2, nullptr},
	{"ROOM UNDER STAIRS", {623, 290}, {618, 287}, 309, 310, -1, -1, 1, 4, "ENTER #"},
	{"GENERATOR", {811, 282}, {811, 282}, 311, 312, 0, 0, 1, 2, "TURN OFF GENERATOR"},
	{"BARRELS", {757, 274}, {757, 274}, 313, 314, 1, 0, 1, 2, nullptr},
	{"BOARDS", {305, 324}, {305, 324}, 315, 316, 0, 0, 1, 2, nullptr}
};

const ItemAction kItems[] = {
	{kLittleDemon, 3, 321, "LET LITTLE DEMON PLAY AROUND WITH THE CIRCUIT-BREAKER PANEL"}, // Let Little Demon play with the circuit breakers.
	{kAolani, 3, 320, "REVIVE AOLANI USING ELECTRIC SHOCK THERAPY"}, // Revive Aolani at the circuit breaker panel.
	{kToolBox, 3, 318, "FIX CIRCUIT-BREAKER PANEL"}, // Fix the circuit breaker panel with the toolbox.
	{kSteelCable, 4, 319, "USE HOOK AS A BOTTLE-OPENER"}, // Open the large bottle with the cable hook.
	{kBeerBottle, 4, 322, nullptr}, // Use the beer bottle on the large bottle.
	{kAolani, 6, 320, nullptr}, // Revive Aolani at the generator.
	{kToolBox, 6, 318, "FIX THE GENERATOR"}, // Fix the generator with the toolbox.
	{kCigarHolder, 7, 322, "USE THE CIGAR HOLDER WITH THE TANKS"}, // Fill the cigar holder from the fuel barrels.
	{0, 5, 317, "STORE # IN THE @"} // Store an item under the stairs.
};

const Response kResponses[] = {
	{318, 18}, // Try to repair the panel or generator.
	{319, 19}, // Open the large bottle with the cable hook.
	{320, 20} // Revive Aolani with an electric shock.
};

void searchStoreroom(RunawayEngine &vm) {
	vm.approach(623, 290, 7);
	if (!vm.flag(kSawStore)) {
		vm.say(9);
		vm.setFlag(kSawStore);
	}
	const byte searched = vm.flag(kTookDetector);
	if (searched < 2)
		vm.say(10, searched ? 4 : 0);
	vm.approach(524, 242, 0);
	if (!searched) {
		vm.effect(100);
		vm.delay(850);
		vm.say(10, 2);
		vm.receive(kMetalDetector, 10, 3);
		vm.approach(623, 290, 4);
		vm.say(10, 7);
		vm.changeFlag(kTookDetector);
	} else {
		vm.delay(700);
		vm.say(10, searched == 1 ? 5 : 5 + vm.randomVariant(2));
		vm.approach(623, 290, 4);
		vm.changeFlag(kTookDetector, 2);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {14, RoomGraphic::kAnimation},
	{16, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation}, {20, RoomGraphic::kAnimation},
	{22, RoomGraphic::kPatch}, {23, RoomGraphic::kPatch}, {24, RoomGraphic::kPatch}, {25, RoomGraphic::kPatch},
	{26, RoomGraphic::kPatch}, {27, RoomGraphic::kPatch}, {28, RoomGraphic::kPatch}, {29, RoomGraphic::kPatch},
	{30, RoomGraphic::kPatch}, {31, RoomGraphic::kPatch}, {32, RoomGraphic::kMask}, {33, RoomGraphic::kAnimation},
	{35, RoomGraphic::kAnimation}
};

static const Scene3120 kBasementScene;

const Room kScene3120 = {
	kBasement, 1024, 600, 37, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 60, kBasementScene
};

void Scene3120::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 3123) {
		vm._position = Common::Point(640, 284);
		vm._facing = 4;
		vm.say(0, 2);
		vm.approach(315, 332, 5);
		vm.say(0, 3);
		vm.animate(6, 0, 130);
		vm.goTo(3250);
		return;
	}
	if (entry == 3122) {
		vm._position = Common::Point(210, 336);
		vm._facing = 0;
		return;
	}
	vm._position = Common::Point(315, 332);
	vm._facing = 5;
	vm.animate(10, 0, 132);
	vm.setPosition(315, 332, 5);
	if (!vm.flag(kVisitedBasement)) {
		vm.delay(1000);
		vm.moveHead(RunawayHeadMovement::kUp, 1);
		vm.approach(315, 332, 3);
		vm.say(0);
		if (vm._restoredContent)
			vm.say(0, 1);
		vm.setFlag(kVisitedBasement);
	}
}

void Scene3120::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	static const byte levels[] = {100, 30, 40, 50, 45, 35, 25, 20, 35, 40};
	const byte zone = !vm.flag(kLampOn) && light >= 2 && light <= 5 ? 1 : light;
	if (zone < ARRAYSIZE(levels))
		memset(params.light, levels[zone], 3);
}

void Scene3120::draw(RunawayEngine &vm) const {
	const uint bank = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	static const byte switches[] = {kBroncoPower, kRestaurantPower, kPhotoPower, kHousePower, kShopPower};
	for (uint i = 0; i < ARRAYSIZE(switches); ++i)
		vm.drawGraphic(22 + i * 2 + ((vm.breakers() & switches[i]) != 0));
	const bool lamp = bank == 16 || bank == 18;
	if (lamp)
		vm.drawGraphic(bank, frame);
	else
		vm.drawGraphic(16, vm.flag(kLampOn) ? 30 : 0);
	const bool lit = lamp && frame >= 17 ? bank == 16 : vm.flag(kLampOn);
	vm.drawGraphic(lit ? 35 : 33, vm._roomTime / 60);
	if (lamp) {
		vm.drawGraphic(bank == 16 ? 14 : 20, MIN<uint>(29, frame));
	} else if (bank == 6 || bank == 10) {
		vm.drawGraphic(bank, frame);
		vm.drawGraphic(bank + 2, frame);
	} else {
		vm.drawBrian();
	}
	vm.drawGraphic(4);
	if (!bank || bank == RunawayEngine::kReachAnimation) {
		if (vm._position.y < 290 || (vm._position.y < 390 && vm._position.x < 670))
			vm.drawGraphic(5);
		if (vm.walkZone(vm._position) == 9)
			vm.drawGraphic(32);
	}
}

void Scene3120::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{10, 4, -1, 0, {7, 14, 18, 23, 27, 33, 38, 42, 47, 52, 59, 65, 72, 77, 81, 86, 91, 95}},
		{10, 4, -1, 0, {100, 106, 110, 115, 121}},
		{10, 9, 315, 332, {125}},
		{6, 9, 315, 332, {6}},
		{6, 4, -1, 0, {12, 18, 24, 30, 36, 42, 48, 54, 60, 66, 73, 79, 85, 92, 98, 104, 110, 117}},
		{6, 4, -1, 0, {122, 128}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	static const AnimationCue cues[] = {
		{16, 14, 101, 1}, {18, 14, 101, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene3120::actorHeight(const RunawayEngine &, Common::Point p) const {
	return MIN(400, 204 + (p.y - 332) * 98 / 117);
}

Common::U32String Scene3120::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 5 && vm.flag(kSawStore))
		return vm._strings.translate("SMALL DARK ROOM");
	return RunawayScene::hotspotName(vm, id);
}

const char *Scene3120::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id == 2)
		return vm.flag(kLampOn) ? "TURN OFF LAMP" : "TURN ON LAMP";
	return nullptr;
}

const char *Scene3120::itemCaption(const RunawayEngine &vm, byte id) const {
	if (id == 7 && vm._selected == kCigarHolder && vm.flag(kSawBarrels))
		return "FILL THE CIGAR HOLDER WITH FUEL";
	return nullptr;
}

bool Scene3120::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the basement exit.
		vm.moveHead(RunawayHeadMovement::kUp, 2);
		vm.say(1);
		break;
	case 302: // Leave the basement.
		if (!vm.skippingExit())
			vm.say(2, vm.randomVariant(3));
		vm.animate(6, 0, 130);
		vm.goTo(3142);
		break;
	case 303: // Look at the lamp.
		vm.say(3, !vm.flag(kLampOn));
		break;
	case 304: { // Switch the lamp on or off.
		const bool turnOn = !vm.flag(kLampOn);
		const bool firstUse = turnOn && !vm.flag(kUsedBasementLamp);
		if (firstUse)
			vm.say(4);
		if (turnOn)
			vm.animate(16, 0, 29);
		else
			vm.animate(18, 0, 33);
		vm.changeFlag(kLampOn, turnOn);
		vm.setPosition(825, 285, 1);
		if (firstUse) {
			vm.say(4, 1);
			vm.setFlag(kUsedBasementLamp);
		}
		break;
	}
	case 305: // Look at the circuit breaker panel.
	case 306: // Operate the circuit breakers.
		vm.approach(210, 336, 0);
		if (action == 305 || !vm.flag(kSawBreaker))
			vm.say(5, vm.flag(kSawBreaker));
		vm.setFlag(kSawBreaker);
		if (action == 306)
			vm.goTo(3170);
		break;
	case 307: // Look at the large bottle.
		vm.say(7, vm.randomVariant(2));
		break;
	case 308: // Take the large bottle.
		if (!vm.flag(kTriedBigBottle)) {
			vm.say(7);
			vm.say(8);
			vm.say(8, 1);
			vm.setFlag(kTriedBigBottle);
		} else {
			vm.say(8, 2);
			vm.say(8, 3);
		}
		break;
	case 309: // Look at the room under the stairs.
		vm.approach(623, 290, 7);
		vm.say(9, vm.flag(kSawStore));
		vm.setFlag(kSawStore);
		break;
	case 310: // Enter the room under the stairs.
		searchStoreroom(vm);
		break;
	case 311: // Look at the generator.
		vm.say(11);
		vm.say(11, 1);
		break;
	case 312: // Turn off the generator.
		vm.say(12, vm.randomVariant(2));
		break;
	case 313: // Inspect the barrels.
	case 314: // Take a barrel.
		if (action == 314)
			vm.approach(757, 274, 0);
		if (action == 313 || !vm.flag(kSawBarrels))
			vm.say(13, vm.flag(kSawBarrels) ? vm.randomVariant(2) : action == 314);
		vm.setFlag(kSawBarrels);
		if (action == 314)
			vm.say(14);
		break;
	case 315: // Look at the boards.
		vm.say(15, vm.flag(kSawBoards));
		vm.setFlag(kSawBoards);
		break;
	case 316: // Take the boards.
		if (!vm.flag(kTriedBoards)) {
			vm.say(16);
			vm.approach(305, 324, 0);
			vm.reach(4, 0, 200);
			vm.say(16, 1);
			vm.setFlag(kTriedBoards);
		} else {
			vm.say(16, 1 + vm.randomVariant(2));
		}
		break;
	case 317: // Store an item under the stairs.
		vm.say(17);
		break;
	case 321: // Let Little Demon play with the circuit breakers.
		vm.sayGlobal(150, 1);
		break;
	case 322: // Use the beer bottle on the large bottle or collect fuel in the cigar holder.
		vm.sayGlobal(25);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
