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

class Scene3170 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const override { animationCues(vm, first, last); }
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	Combination itemAction(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
};

bool breakersOverloaded(byte switches) {
	static const byte load[] = {20, 5, 10, 0, 5, 5, 10};
	uint total = 0;
	for (uint i = 0; i < ARRAYSIZE(load); ++i) {
		if (switches & (1 << i))
			total += load[i];
	}
	return total > 30;
}

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"LEVER", {0, 0}, {0, 0}, 301, 302, -1, -1, 2, 2, nullptr}, // Toggle the bucking bronco breaker.
	{"LEVER", {0, 0}, {0, 0}, 303, 304, -1, -1, 2, 2, nullptr}, // Toggle the bar breaker.
	{"LEVER", {0, 0}, {0, 0}, 305, 306, -1, -1, 2, 2, nullptr}, // Toggle the restaurant breaker.
	{"LEVER", {0, 0}, {0, 0}, 307, 308, -1, -1, 2, 2, nullptr}, // Toggle the main breaker.
	{"LEVER", {0, 0}, {0, 0}, 309, 310, -1, -1, 2, 2, nullptr}, // Toggle the photo stand breaker.
	{"LEVER", {0, 0}, {0, 0}, 311, 312, -1, -1, 2, 2, nullptr}, // Toggle the house breaker.
	{"LEVER", {0, 0}, {0, 0}, 313, 314, -1, -1, 2, 2, nullptr}, // Toggle the shop breaker.
	{"PAIR OF METAL DOOHICKEYS", {0, 0}, {0, 0}, 315, 316, -1, -1, 1, 2, "TAKE COUPLE OF METAL DOOHICKEYS"},
	{"BASEMENT", {}, {}, 317, 317, -1, -1, 4, 4, "LEAVE"}
};

const Response kResponses[] = {
	{301, 1}, // Inspect the bronco breaker.
	{303, 3}, // Inspect the bar breaker.
	{305, 5}, // Inspect the restaurant breaker.
	{307, 7}, // Inspect the main breaker.
	{309, 9}, // Inspect the photo stand breaker.
	{311, 11} // Inspect the house breaker.
};

enum BreakerWarning {
	kBarWarning = 1,
	kKnifeWarning = 2
};

void moveBreaker(RunawayEngine &vm, uint index, byte switches) {
	if (switches & (1 << index))
		vm.animate(3 + 2 * index, 8, 0);
	else
		vm.animate(3 + 2 * index, 0, 8);
	vm.changeFlag(kBreakerSwitches, switches);
}

void barBlackout(RunawayEngine &vm) {
	if (vm.flag(kBreakerWarnings) & kBarWarning) {
		vm.reply(4, vm.flag(kLostAolani) ? 5 : 3 + vm.randomVariant(2), 24);
	} else {
		vm.reply(4, 0, 24);
		vm.say(4, 1);
		vm.reply(4, 2, 24);
	}
	vm.setFlag(kBreakerWarnings, vm.flag(kBreakerWarnings) | kBarWarning);
}

void knifeBlackout(RunawayEngine &vm, bool bar) {
	vm.reply(2, 1, 31);
	if (bar)
		vm.reply(8, 0, 24);
	vm.say(2, 2);
	vm.setFlag(kBreakerWarnings, vm.flag(kBreakerWarnings) | kKnifeWarning);
}

void toggleBreaker(RunawayEngine &vm, uint index) {
	const byte bit = 1 << index;
	const byte previous = vm.breakers();
	const byte switches = previous ^ bit;
	const bool riding = vm.flag(kKnifeRiding);
	const bool warned = vm.flag(kBreakerWarnings) & kKnifeWarning;
	const byte bronco = kMainPower | kBroncoPower;
	const bool cutsBronco = (previous & bronco) == bronco && (bit & bronco);
	if (cutsBronco && warned) {
		vm.say(2, 4);
		return;
	}
	if (cutsBronco && bit == kBroncoPower && vm.flag(kBroncoFixed) && !riding)
		vm.say(2);

	moveBreaker(vm, index, switches);
	if (cutsBronco && riding) {
		// Brian immediately undoes a deliberate interruption, but not an overload.
		if (bit == kMainPower)
			vm.setFlag(kBreakerWarnings, vm.flag(kBreakerWarnings) | kBarWarning);
		knifeBlackout(vm, bit == kMainPower && (previous & kBarPower));
		moveBreaker(vm, index, previous);
		vm.say(2, 3);
	} else if ((switches & kMainPower) && breakersOverloaded(switches)) {
		vm.setFlag(kTrippedBreakers);
		moveBreaker(vm, 3, switches & ~kMainPower);
		if (bit != kMainPower) {
			if (riding && (switches & kBroncoPower)) {
				if (!warned) {
					knifeBlackout(vm, switches & kBarPower);
				} else if (vm.restoredContentEnabled()) {
					vm.reply(8, 2, 31);
					if (switches & kBarPower)
						vm.reply(8, 0, 24);
				}
			} else {
				barBlackout(vm);
			}
			vm.setRoomTimer(60000);
		}
	} else if (bit == kMainPower && !(switches & kMainPower)) {
		barBlackout(vm);
	} else if (bit == kBarPower && !(switches & kBarPower) && (switches & kMainPower)) {
		barBlackout(vm);
		vm.setRoomTimer(60000);
	} else if ((switches & (kMainPower | kBarPower)) == (kMainPower | kBarPower)) {
		vm.setRoomTimer(0);
	}
}

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{3, RoomGraphic::kAnimation}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}
};

static const Scene3170 kBreakersScene;

const Room kScene3170 = {
	kBreakers, 1024, 600, 17, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), nullptr, 0, kResponses, ARRAYSIZE(kResponses),
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), -1, 60, kBreakersScene
};

bool Scene3170::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene3170::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(512, 300);
	if (!vm.flag(kSeenBreakers)) {
		vm.setFlag(kBreakerSwitches, vm.breakers());
		vm.setFlag(kSeenBreakers);
		vm.say(0);
	}
}

void Scene3170::advance(RunawayEngine &vm) const {
	if (!vm._roomTimer || !vm.canSaveGameStateCurrently())
		return;

	// Lokelani calls every 15 seconds and Knife every 20 seconds during a blackout.
	const uint32 next = vm._roomTimer - MIN<uint32>(60, vm._roomTimer);
	const bool knife = vm.flag(kKnifeRiding) && !(vm.breakers() & kMainPower) && (vm.breakers() & kBroncoPower);
	if (knife && next % 20000 < 60)
		vm.reply(2, 5 + vm.randomVariant(2), 31);
	if ((!knife || (vm.breakers() & kBarPower)) && next % 15000 < 60)
		vm.reply(4, 6 + vm.randomVariant(3), 24);
	vm._roomTimer = next ? next : 60000;
}

void Scene3170::draw(RunawayEngine &vm) const {
	for (uint i = 0; i < 7; ++i) {
		const uint bank = 3 + 2 * i;
		vm.drawGraphic(bank, vm._animation == bank ? vm._animationFrame : (vm.breakers() & (1 << i)) ? 0 : 8);
	}
}

void Scene3170::animationCues(RunawayEngine &vm, uint first, uint last) const {
	if (vm._reverseAnimation) {
		if (first <= 7 && last >= 7)
			vm._audio.playEffect(98 + vm.randomVariant(2));
		if (!first)
			vm._audio.playEffect(90 + vm.randomVariant(2));
	} else if (vm._animation == 9 && breakersOverloaded(vm.breakers())) {
		if (first <= 8 && last >= 8)
			vm._audio.playEffect(95);
	} else {
		if (first <= 1 && last >= 1)
			vm._audio.playEffect(92 + vm.randomVariant(2));
		if (first <= 8 && last >= 8)
			vm._audio.playEffect(96 + vm.randomVariant(2));
	}
}

Common::U32String Scene3170::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 8 && vm.flag(kSawFuses))
		return vm._strings.translate("FUSES");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene3170::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id >= 1 && id <= 7 && !(vm.breakers() & (1 << (id - 1))))
		return 0;
	if (id >= 10 && id <= 16)
		return vm.breakers() & (1 << (id - 10)) ? 0 : id - 9;
	return RunawayScene::resolveHotspot(vm, id);
}

Combination Scene3170::itemAction(const RunawayEngine &vm, byte id) const {
	const Combination result = RunawayScene::itemAction(vm, id);
	if (result.action != 1 || result.caption)
		return result;

	if (id >= 1 && id <= 7) {
		if (vm._selected == kSteelCable)
			return {vm.restoredAction(318), nullptr};
		if (vm._selected == kToolBox)
			return {vm.restoredAction(319), "FIX CIRCUIT-BREAKER PANEL"};
	}
	return result;
}

const char *Scene3170::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (use && id >= 1 && id <= 7)
		return (vm.breakers() & (1 << (id - 1))) ? "LOWER LEVER" : "RAISE LEVER";
	if (use && id == 8 && vm.flag(kSawFuses))
		return "REMOVE FUSES";
	return nullptr;
}

bool Scene3170::performAction(RunawayEngine &vm, uint action) const {
	// Each lever has an odd action to inspect it and an even action to toggle it.
	if (action >= 302 && action <= 314 && !(action & 1)) {
		toggleBreaker(vm, (action - 302) / 2);
		return true;
	}
	switch (action) {
	case 313: // Inspect the shop breaker.
		vm.say(13);
		break;
	case 315: // Identify the fuses.
		vm.say(15, vm.flag(kSawFuses));
		vm.setFlag(kSawFuses);
		break;
	case 316: // Remove the fuses.
		vm.say(16, vm.randomVariant(2));
		break;
	case 317: // Return to the basement.
		if (!(vm.breakers() & kBarPower) || !(vm.breakers() & kMainPower))
			vm.say(17, vm.randomVariant(2));
		else if (vm.flag(kBroncoFixed) && !(vm.breakers() & kBroncoPower))
			vm.say(17, 2 + vm.randomVariant(2));
		else
			vm.goTo(3122);
		break;
	case 318: // Use the steel cable on the panel.
	case 319: // Repair the panel with the toolbox.
		if (vm.flag(kTrippedBreakers))
			vm.say(action - 300);
		else
			vm.sayGlobal(25);
		break;
	default: return false;
	}
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
