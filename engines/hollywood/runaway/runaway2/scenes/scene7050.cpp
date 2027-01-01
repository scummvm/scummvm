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

class Scene7050 final : public RunawayScene {
public:
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	int speechPose(uint animation, uint frame) const override;
	void draw(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"ROOM", {160, 346}, {210, 335}, 301, 302, 0, 3, 4, 4, "GO INTO THE #"},
	{"BACK EXIT", {405, 289}, {370, 280}, 303, 304, 0, 0, 4, 4, "GO TO #"},
	{"STAIRS", {811, 351}, {795, 345}, 305, 306, 0, 3, 4, 4, "GO OUTSIDE"},
	{"STATUE", {622, 500}, {500, 435}, 307, 308, 1, -1, 1, 2, "MOVE #"},
	{"SYMBOL", {}, {375, 330}, 309, 310, 0, 0, 1, 2, "TOUCH #"},
	{"SYMBOLS", {}, {295, 330}, 311, 312, 0, 0, 1, 2, "TOUCH #"},
	{"SYMBOLS", {}, {900, 405}, 311, 312, 0, 0, 1, 2, "TOUCH #"},
};

const ItemAction kItems[] = {
	{kSunglasses, 4, 322, "PUT SUNGLASSES ON @"}, // Put the sunglasses on the statue.
	{kDuctTape, 4, 320, "TIE @ WITH #"}, // Tie up the statue with duct tape.
	{kWhip, 4, 321, "SPANK @"}, // Whip the statue.
	{kStenchazol, 2, 323, nullptr}, // Use Stenchazol at the back exit to distract the soldiers.
};

void backExit(RunawayEngine &vm) {
	if (vm.flag(kDroveOffSoldiers) == 2) {
		vm.say(4, 25);
		return;
	}
	const bool met = vm.flag(kMetSoldiers);
	vm.say(4, met ? 18 + vm.randomVariant(2) : 0);
	vm.approach(405, 289, 0xff, false);
	if (!met) {
		vm.say(4, 11);
		vm.effect(45);
		vm.say(4, 12);
		vm.reply(4, 1, 34);
		vm.effect(47);
		vm.reply(4, 2, 17);
		vm.say(4, 3);
		vm.reply(4, 4, 43);
		vm.reply(4, 5, 17);
		vm.say(4, 6);
		vm.reply(4, 7, 17);
		vm.say(4, 8);
		vm.effect(46);
		vm.reply(4, 9, 34);
		vm.setFlag(kMetSoldiers);
	} else {
		vm.delay(220);
		vm.effect(45);
		vm.effect(47);
		if (vm.randomVariant(2)) {
			vm.reply(4, 20, 34);
			vm.reply(4, 21, 17);
			vm.say(4, 8);
		} else {
			vm.reply(4, 22, 17);
			vm.reply(4, 23, 34);
			vm.say(4, 24);
		}
		vm.effect(46, true);
	}
	vm.approach(377, 350, 4);
	if (!met)
		vm.say(4, 10);
}

void distractSoldiers(RunawayEngine &vm) {
	if (!vm.flag(kNeedDistraction)) {
		vm.sayGlobal(25);
		return;
	}
	const bool tried = vm.flag(kDroveOffSoldiers);
	vm.say(23, tried && vm.flag(kOpenedStenchazol) ? 8 : 0);
	vm.approach(405, 289, 0xff, false);
	if (!vm.flag(kOpenedStenchazol)) {
		vm.say(23, 1);
		vm.say(23, 2);
		vm.approach(377, 350, 4);
		vm.say(23, 3);
		vm.setFlag(kDroveOffSoldiers);
		return;
	}
	vm.effect(45, true);
	if (!tried)
		vm.say(23, 1);
	vm.effect(49, true);
	vm.queueTake(kStenchazol);
	vm.effect(48, true);
	vm.effect(46, true);
	vm.approach(377, 350, 4);
	vm.say(23, 4);
	vm.reply(23, 5, 34);
	vm.reply(23, 6, 17);
	vm.say(23, 7);
	vm.setFlag(kDroveOffSoldiers, 2);
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kMask}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kMask}, {7, RoomGraphic::kMask},
	{8, RoomGraphic::kMask}, {9, RoomGraphic::kAnimation}
};

static const Scene7050 kCryptScene;

const Room kScene7050 = {
	kCrypt, 1024, 600, 11, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kCryptScene
};

void Scene7050::init(RunawayEngine &vm, bool) const {
	vm._templeActions.symbols = vm.flag(kReadSymbols) ? vm.randomVariant(3) : 0;
}

void Scene7050::enter(RunawayEngine &vm, uint entry) const {
	if (entry == 7050) {
		vm.setPosition(750, 398, 5);
		return;
	}
	if (entry == 7051) {
		vm._position = Common::Point(811, 351);
		vm._facing = 5;
		vm.approach(735, 415, 5);
	} else {
		vm._position = Common::Point(160, 346);
		vm._facing = 3;
		if (!vm.flag(kVisitedCrypt)) {
			vm.approach(290, 375, 3);
			vm.reply(0, 0, 34);
			vm.say(0, 1);
			vm.approach(370, 320, 0);
			static const byte colors[] = {34, 17, 43, 34, 17, 43, 34};
			for (uint i = 0; i < ARRAYSIZE(colors); ++i)
				vm.reply(0, i + 2, colors[i]);
			vm.delay(2000);
			vm.reply(0, 9, 17);
			vm.approach(370, 320, 4);
			vm.say(0, 11);
			vm.setFlag(kVisitedCrypt);
			return;
		}
		vm.approach(340, 385, 3);
		if (vm.flag(kVisitedColiseum) && vm.flag(kVisitedCrypt) < 2) {
			vm.startBackgroundDialogue(70500200, 34, 7, 17);
			vm.setFlag(kVisitedCrypt, 2);
			return;
		}
	}
	if (vm.flag(kDroveOffSoldiers) == 2 && vm.flag(kVisitedCrypt) < 3) {
		vm.delay(500);
		if (entry == 7051)
			vm.approach(735, 415, 7);
		else
			vm.approach(340, 385, 0);
		vm.say(0, 10);
		vm.setFlag(kVisitedCrypt, 3);
	}
}

void Scene7050::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][4] = {
		{100, 100, 100, 100}, {80, 75, 75, 100}, {75, 70, 70, 80}, {65, 61, 61, 55},
		{55, 51, 51, 50}
	};
	if (light < ARRAYSIZE(lights)) {
		memcpy(params.light, lights[light], 3);
		params.shadowStrength = lights[light][3];
	}
}

int Scene7050::speechPose(uint animation, uint frame) const {
	if (animation == 9 && frame == 15)
		return frame;
	return -1;
}

void Scene7050::draw(RunawayEngine &vm) const {
	vm.drawActor();
	const byte zone = vm.walkZone(vm._position);
	if (zone == 10)
		vm.drawGraphic(7);
	else if (zone == 7)
		vm.drawGraphic(6);
	else if (zone == 1)
		vm.drawGraphic(8);
	if (vm._position.y < 450)
		vm.drawGraphic(5);
	vm.drawGraphic(4);
}

int Scene7050::actorHeight(const RunawayEngine &, Common::Point p) const {
	if (p.x > 750 && p.y < 398)
		return 165 + (p.y - 351) * 48 / 47;
	if (p.y < 361)
		return 72 + (p.y - 305) * 83 / 56;
	if (p.y < 387)
		return 155 + (p.y - 361) * 45 / 26;
	return 200 + (p.y - 387) * 255 / 213;
}

void Scene7050::adjustApproach(const RunawayEngine &vm, byte, uint action, HotspotApproach &walk) const {
	if ((action == 306 && !vm.flag(kMetOConnor)) || (action == 307 && vm.flag(kSawGod)) ||
			(action == 308 && vm.flag(kSawGod) && vm.flag(kTriedGod) < 3))
		walk.mode = 0;
}

Common::U32String Scene7050::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 4 && vm.flag(kSawGod)) {
		return vm._strings.translate("POULTRY GOD");
	}
	return RunawayScene::hotspotName(vm, id);
}

bool Scene7050::canSkipExit(const RunawayEngine &vm, byte id) const {
	return id == 1 || (id == 3 && vm.flag(kMetOConnor));
}

Combination Scene7050::itemAction(const RunawayEngine &vm, byte id) const {
	if (id == 2 && vm._selected == kStenchazol && vm.flag(kNeedDistraction))
		return {323, "LEAVE # AS CLOSE AS POSSIBLE TO THE TIKI TEMPLE"};
	return RunawayScene::itemAction(vm, id);
}

const char *Scene7050::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 2 && use && vm.flag(kMetSoldiers) && vm.flag(kVisitedColiseum))
		return "GO TO THE TIKI TEMPLE";
	if (id == 4 && vm.flag(kSawGod))
		return use ? "WORSHIP THE POULTRY GOD" : "LOOK AT POULTRY GOD";
	if ((id == 6 || id == 7) && use && vm._templeActions.symbols == 2)
		return "CALL THE ELEVATOR";
	return nullptr;
}

bool Scene7050::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look into the room.
	case 305: // Look at the stairs.
	case 321: // Whip the statue.
	case 322: // Put the sunglasses on the statue.
		vm.say(action - 300);
		break;
	case 302: // Enter the room.
		vm.goTo(7021);
		break;
	case 303: // Look at the back exit.
		vm.say(3, !vm.flag(kMetSoldiers) ? 0 : vm.flag(kVisitedColiseum) ? 1 + vm.randomVariant(2) : 1);
		break;
	case 304: // Take the back exit.
		backExit(vm);
		break;
	case 306: // Go outside.
		if (!vm.flag(kMetOConnor)) {
			vm.say(6);
			vm.approach(811, 351, 0xff, false);
		}
		vm.goTo(7031);
		break;
	case 307: // Look at the statue of the poultry god.
		vm.say(7, vm.flag(kSawGod) ? 1 + vm.randomVariant(2) : 0);
		vm.setFlag(kSawGod);
		break;
	case 308: // Move the statue or worship the poultry god.
		if (!vm.flag(kSawGod)) {
			vm.approach(622, 500, 7);
			vm.say(8);
			vm.say(7);
			vm.setFlag(kSawGod);
		} else if (vm.flag(kTriedGod) < 3) {
			vm.say(8, 1 + vm.randomVariant(3));
			vm.setFlag(kTriedGod, vm.flag(kTriedGod) + 1);
		} else {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(8, 4);
			vm.approach(622, 500, 7);
			vm.animate(9, 0, 15);
			vm.say(8, 5 + vm.randomVariant(3));
			vm.animate(9, 25, 40);
			vm.approach(622, 500, 4);
			if (vm.randomVariant(100) < 66)
				vm.say(8, 8 + vm.randomVariant(2));
			else
				vm.sayGlobal(27);
			vm.setFlag(kTriedGod, 0);
		}
		break;
	case 310: { // Touch the symbol.
		const uint choice = vm.randomVariant(100);
		if (choice < 66)
			vm.say(10, choice < 33 ? 0 : 1);
		else
			vm.sayGlobal(6, vm.randomVariant(2));
		break;
	}
	case 309: // Look at the symbol.
	case 311: // Look at the group of symbols.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 312: { // Touch the symbols or call the elevator.
		const uint variant = vm.templeActions().symbols;
		vm.say(12, variant);
		if (variant == 2) {
			vm.approach(vm.position().x, vm.position().y, 4);
			vm.say(12, 3);
		}
		vm.setFlag(kReadSymbols);
		vm.templeActions().symbols = vm.randomVariant(3);
		break;
	}
	case 320: // Tie up the statue with duct tape.
		vm.say(20);
		vm.approach(vm.position().x, vm.position().y, 4);
		vm.say(20, 1);
		break;
	case 323: // Use Stenchazol at the back exit to distract the soldiers.
		distractSoldiers(vm);
		break;
	default:
		return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
