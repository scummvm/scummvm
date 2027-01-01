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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene6050 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	void beforeWalk(RunawayEngine &vm, const RunawayWalkMap &map, Common::Point target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	void changeView(RunawayEngine &vm) const override { turnInLaundry(vm); }
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 17 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	int musicTrack(RunawayEngine &) const override { return 10; }
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void showLaundryChute(RunawayEngine &vm, bool show);
	static void turnInLaundry(RunawayEngine &vm);
	static void rideFreightLift(RunawayEngine &vm, bool up);
	static void listenToGina(RunawayEngine &vm, uint row, uint variant);
	static void talkThroughChute(RunawayEngine &vm);
};

static const Scene6050 kLaundryScene;

const Room kScene6050 = {kLaundry, 1280, 1440, 29, "RESOURCE.D05", 0, 1, 3, kLaundryScene};

void Scene6050::enter(RunawayEngine &vm, uint entrance) const {
	const bool intro = entrance == kLaundryIntro;
	vm._state.flags[kFreightLiftUp] = !intro;
	if (!intro) {
		vm.enter(kLaundry, Common::Point(805, 280), 3);
		if (vm._state.flags[kBullLaundry] == 1) {
			vm.say(0, 70);
			vm._state.facing = 4;
			vm.say(0, 71);
			vm._state.flags[kBullLaundry] = 2;
			vm.enter(kAwning);
			return;
		}
		if (!vm._state.flags[kEnteredLaundry]) {
			vm.say(0, 60);
			vm._state.flags[kEnteredLaundry] = 1;
		}
		return;
	}

	vm.enter(kLaundry, Common::Point(333, 1203), 4);
	vm.playMovie("DATAVD11.000");
	showLaundryChute(vm, true);
	vm.say(0, 3);
	vm.animate(26, 43, 47, 27);
	vm.say(0, 4, true);
	vm.say(0, 5, true);
	vm.playMovieRange("DATAVD31.000", 1, 639);
	vm.say(0, 10);
	listenToGina(vm, 0, 11);
	vm.say(0, 12);
	showLaundryChute(vm, false);
	vm.walkTo(417, 1220, 4);
	for (uint i = 20; i <= 23; ++i)
		vm.say(0, i);
	vm._state.items.push_back(kPlan);
	vm.showPlan(true);
	vm.say(0, 40);
	vm.say(0, 41);
}

void Scene6050::init(RunawayEngine &vm) const {
	vm._washerAction = vm._random.getRandomBit();
}

void Scene6050::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	if (vm._background.h == RunawayEngine::kHeight) {
		uint frame = vm._animation == 26 ? vm._frame : vm._npc && vm._speaking ? 47 : 24;
		if (vm._speaking && !vm._npc && (frame == 24 || frame == 88))
			frame += vm.mouthFrame();
		vm.drawAnimation(26, frame);
		vm.drawAnimation(27, frame);
	} else if (flags[kUsingLaundryWindow]) {
		uint frame = vm._animation == 11 ? vm._frame : 8;
		if (vm._speaking && (frame == 8 || frame == 30))
			frame += vm.mouthFrame();
		vm.drawAnimation(11, frame);
		vm.drawAnimation(4, flags[kFoundScarf] ? 1 : 0);
	} else if (vm._camera.y) {
		vm.drawActor();
	} else {
		if (vm._animation == 12) {
			vm.drawAnimation(12, vm._frame);
		} else {
			vm.drawAnimation(12, flags[kFreightLiftUp] ? 52 : 0);
			if (flags[kLaundryUnlocked] && vm._animation != 16)
				vm.drawAnimation(17, 62);
			if (flags[kIronedSuit])
				vm.drawAnimation(18, 0);
			if (flags[kFoundScarf])
				vm.drawAnimation(19, 0);
			if (flags[kTakenFlyers])
				vm.drawAnimation(20, 0);
			vm.drawActor();
		}
		vm.drawAnimation(13, 0, true);
	}
}

float Scene6050::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y >= 1183)
		scale = 0.606838f * pos.y - 388.889f;
	else if (pos.y >= RunawayEngine::kHeight)
		scale = 1.490566f * pos.y - 1434.340f;
	else if (pos.y < 300)
		scale = (281 - pos.y) * 70.0f / 11 + 270;
	else
		scale = MIN(1000.0f, -0.193208f * pos.x + 1.809308f * pos.y - 326.939f);
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene6050::adjustWalkTarget(RunawayEngine &vm, Common::Point &) const {
	return !vm._state.flags[kUsingLaundryWindow];
}

void Scene6050::beforeWalk(RunawayEngine &vm, const RunawayWalkMap &, Common::Point target) const {
	if (!vm._camera.y && vm._animation < 0 && target.x >= 0 && target.x < RunawayEngine::kWidth &&
			target.y >= 0 && target.y < RunawayEngine::kHeight) {
		const bool up = vm._maps[vm._mask[target.y * RunawayEngine::kWidth + target.x]] == 2;
		if (up != (vm._state.flags[kFreightLiftUp] != 0))
			rideFreightLift(vm, up);
	}
}

byte Scene6050::resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const {
	if (vm._state.flags[kUsingLaundryWindow]) {
		if ((spot == 16 || spot == 20) && !vm._state.flags[kFoundScarf])
			return 16;
		if (spot == 17 || spot == 20)
			return 17;
		return spot == 15 ? 15 : 0;
	}
	if (zone == (vm._camera.y ? 7 : 6) || (!spot && pos.y - vm._camera.y >= RunawayEngine::kHeight - 38))
		return RunawayEngine::kTurnAround;
	if (spot == 18 || spot == 19)
		return spot == (vm._state.flags[kFreightLiftUp] ? 19 : 18) ? 5 : 0;
	if (spot == 7 && !vm._state.flags[kIronedSuit])
		return 0;
	if (spot >= 15)
		return 0;
	return spot;
}

void Scene6050::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		const bool tool = item == kHammer || item == kIronHook || item == kRubble;
		const bool money = item == kBills || item == kTenMillion;
		if (item == kPlan || item == kTray) { // Use the plan or tray in the laundry.
			vm.rejectChapter6Item(item);
		} else if (spot == 1 && item == kSilkScarf) { // Tie the scarf to the doors to get outside.
			vm.say(4, 0);
			vm.walkTo(805, 280, 7);
			vm.animate(16, 11, 41, 17);
			vm.removeItem(kSilkScarf);
			flags[kLaundryUnlocked] = 1;
			vm.enter(kAlley);
		} else if (spot == 1 && item == kBlowtorch) { // Cut through the exit with the blowtorch.
			if (flags[kTriedLaundryExit] && !flags[kLaundryUnlocked])
				vm.say(5, 0);
			else
				vm.inventoryLine(52, 1);
		} else if (spot == 1 && tool) { // Force the exit with a tool.
			vm.say(6, flags[kTriedLaundryExit] && !flags[kLaundryUnlocked] ? 1 : 0);
		} else if (spot == 2 && item == kSilkScarf) { // Put the scarf in a laundry cart.
			vm.say(9, 0);
		} else if (spot == 2 && item == kSuit) { // Return the suit to the cart.
			vm.speak(1017000);
		} else if (spot == 3 && item == kFlyers) { // Put the leaflets back in the cabinet.
			vm.say(14, vm.hasItem(kTenMillion) || flags[kCaseContents] >= 2 ? 1 : 0);
		} else if (spot == 4 && item == kBlowtorch && !flags[kLaundryUnlocked]) {
			// Melt the window bars with the blowtorch.
			vm.say(15, 0);
		} else if ((spot == 1 || spot == 5 || spot == 10) && (money || item == kSpray || item == kBlowtorch)) {
			// Paint, burn or offer money at a door or the lift.
			vm.rejectChapter6Item(item);
		} else if (spot == 5 && (item == kHammer || item == kRubble)) { // Hit the cargo lift with the hammer or rubble.
			vm.rejectChapter6Item(item);
		} else if (spot == 5) { // Leave an item in the cargo lift.
			vm.rejectPlacement(false);
		} else if (spot == 7) { // Iron an item.
			if (item == kBriefcase) // Iron the briefcase.
				vm.rejectChapter6Item(item);
			else if (item == kSilkScarf || item == kSuit) // Iron the scarf or suit.
				vm.say(item == kSilkScarf ? 28 : 29, 0);
			else if (item == kBlowtorch) // Try to burn the iron.
				vm.refuse();
			else
				vm.say(money || item == kFlyers || item == kScript ? 30 : 31, 0);
		} else if (spot == 8 && (item == kSilkScarf || item == kSuit || money)) { // Wash the scarf, suit or money.
			vm.say(item == kSilkScarf ? 34 : item == kSuit ? 35 : 36, item == kSuit && flags[kIronedSuit] ? 1 : 0);
		} else if (spot == 9 && item == kBriefcase && flags[kPaintedCase]) { // Dry the painted briefcase.
			vm.say(40, 0);
		} else if (spot == 8 || spot == 9) { // Wash or dry another item.
			vm.speak(1010000 + 10 * vm._random.getRandomBit());
		} else if (spot == 10 && tool) { // Force the inner door open.
			vm.say(44, 0);
			if (!flags[kTriedLaundryDoor])
				vm.say(43, 2);
			flags[kTriedLaundryDoor] = 1;
		} else if (spot == 11) { // Send an item to Gina through duct A.
			if (item == kSuit) // Send Gina the suit.
				vm.say(76, flags[kIronedSuit]);
			else
				vm.say(47, item == kGasMask && flags[kOpenedCans] ? 1 : 0);
		} else if (spot == 12 || (spot == 15 && item == kSpray)) { // Throw an item through duct B or spray the cockroach.
			vm.speak(1012000 + 10 * vm._random.getRandomNumber(3));
		} else if (spot == 15) { // Use an item on the cockroach.
			if (item == kBriefcase || money) // Offer the cockroach the briefcase or money.
				vm.rejectChapter6Item(item);
			else if (tool || item == kBlowtorch || item == kAlleyFunnel) // Prod the cockroach or wake it with the funnel.
				vm.say(item == kAlleyFunnel ? 57 : 59, 0);
			else
				vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
		} else if (spot == 16) { // Reach for the rag with an item.
			vm.say(62, 0);
		} else if (spot == 1 || spot == 4 || spot == 10 || spot == 17) {
			// Throw an item at a door, out of the window or onto the floor.
			vm.rejectThrow();
		} else {
			vm.rejectPlacement(true);
		}
		return;
	}

	switch (spot) {
	case 1: // Inspect the doors or leave the laundry.
		if (look) {
			vm.say(1, flags[kLaundryUnlocked] ? 2 : 0);
			if (flags[kTriedLaundryExit])
				vm.say(1, flags[kLaundryUnlocked] ? 3 : 1);
		} else if (!flags[kLaundryUnlocked]) {
			if (!flags[kTriedLaundryExit]) {
				vm.walkTo(805, 280, 7);
				vm.animate(16, 0, 10);
				vm.say(2, 0);
				vm.animate(16, 10, 0);
				flags[kTriedLaundryExit] = 1;
			}
			vm.say(2, 1);
		} else {
			vm.walkTo(805, 280, 7);
			vm.animate(16, 0, 10);
			vm.enter(kAlley);
		}
		break;
	case 2: // Search the laundry carts for a suit.
		if (flags[kTakenSuit]) {
			vm.say(look ? 7 : 8, look ? 2 : 3);
		} else {
			vm.walkTo(776, 510, 1);
			vm.animate(8, 1, 11);
			vm.say(look ? 7 : 8, 0);
			vm.animate(8, 11, 8);
			vm.say(look ? 7 : 8, 1);
			vm.animate(8, 16, 20);
			if (!look) {
				flags[kTakenSuit] = 1;
				vm.take(kSuit, vm.lineId(8, 2));
			}
		}
		break;
	case 3: // Search the cabinet for leaflets.
		if (look) {
			vm.say(12, flags[kTakenFlyers] ? vm._random.getRandomBit() : 0);
		} else if (flags[kTakenFlyers]) {
			vm.say(13, 2);
		} else {
			vm.walkTo(699, 507, 7);
			vm.say(13, 0);
			vm.reachForItem(false);
			flags[kTakenFlyers] = 1;
			vm.take(kFlyers, vm.lineId(13, 1));
			vm.reachForItem(true);
		}
		break;
	case 4: // Inspect or climb up to the small window.
		if (look) {
			vm.say(16, vm._random.getRandomBit());
		} else {
			vm.walkTo(499, 541, 7);
			vm.animate(7, 1, 26);
			flags[kUsingLaundryWindow] = 1;
			vm._camera.y = RunawayEngine::kHeight;
			vm.animate(11, 1, 8);
		}
		break;
	case 5: // Look at the cargo lift or ride it up or down.
		if (look) {
			if (!vm._random.getRandomNumber(3))
				vm.speak(1004000);
			else
				vm.say(19, vm._random.getRandomNumber(2));
		} else if (flags[kFreightLiftUp]) {
			vm.walkTo(782, 560, 7);
		} else {
			vm.walkTo(944, 272, 7);
		}
		break;
	case 6: // Empty the baskets or take a bag.
		if (!flags[kSeenBuckets] || (look && !vm._random.getRandomNumber(3))) {
			vm.walkTo(499, 541, 7);
			vm.animate(7, 28, 54);
			vm.say(23, 0);
			vm.animate(7, 37, 28);
			flags[kSeenBuckets] = 1;
			if (!look)
				vm.say(24, 0);
		} else if (look) {
			vm.say(23, vm._random.getRandomBit());
		} else if (vm._random.getRandomBit()) {
			vm.say(24, 1);
		} else {
			vm.speak(1011000);
		}
		break;
	case 7: // Inspect or use the iron.
		if (look) {
			const uint roll = flags[kSeenLaundryIron] ? vm._random.getRandomNumber(3) : 0;
			if (roll < 2) {
				vm.say(26, 0);
				if (!roll)
					vm.say(26, 1);
				flags[kSeenLaundryIron] = 1;
			} else {
				vm.say(26, 2);
			}
		} else {
			vm.say(27, flags[kTriedLaundryIron] ? vm._random.getRandomBit() : 0);
			flags[kTriedLaundryIron] = 1;
		}
		break;
	case 8: // Inspect or run the washing machines.
	case 9: // Inspect or start the dryers.
		vm.say((spot == 8 ? 32 : 38) + (look ? 0 : 1), look ? vm._random.getRandomBit() : 0);
		break;
	case 10: // Inspect or open the inner door.
		if (look) {
			vm.say(42, flags[kOpenedLaundryDoor] && (!flags[kSeenLaundryDoor] || vm._random.getRandomBit()) ? 1 : 0);
			flags[kSeenLaundryDoor] = flags[kOpenedLaundryDoor];
		} else if (!flags[kOpenedLaundryDoor] || !vm._random.getRandomNumber(3)) {
			vm.walkTo(887, 1183, 1);
			vm.animate(9, 0, 27);
			vm.say(flags[kOpenedLaundryDoor] ? 43 : 42, 0);
			flags[kOpenedLaundryDoor] = 1;
		} else {
			vm.say(43, 1);
			if (!flags[kTriedLaundryDoor])
				vm.say(43, 2);
			flags[kTriedLaundryDoor] = 1;
		}
		break;
	case 11: // Inspect duct A or speak to Gina through it.
		if (look) {
			vm.say(45, flags[kSeenLaundryChute] ? vm._random.getRandomBit() : 0);
			flags[kSeenLaundryChute] = 1;
		} else {
			vm.walkTo(333, 1203, 0);
			vm.animate(5);
			showLaundryChute(vm, true);
			vm.animate(26, 0, 24, 27);
			talkThroughChute(vm);
			if (vm.checkPlan())
				return;
			if (vm._background.h == RunawayEngine::kHeight) {
				showLaundryChute(vm, false);
				vm._state.facing = 4;
			}
		}
		break;
	case 12: // Inspect or climb up duct B.
		vm.say(look ? 49 : 50, vm._random.getRandomBit());
		break;
	case 13: // Inspect or search tank A.
	case 14: // Inspect or search tank B.
		if (look) {
			if (vm._random.getRandomNumber(9) < 4)
				vm.say(spot == 13 ? 51 : 53, spot == 13 ? 2 : 0);
			else
				vm.say(51, vm._random.getRandomBit());
		} else if (spot == 13 && !flags[kCheckedLaundryTankA]) {
			vm.say(52, 0);
			flags[kCheckedLaundryTankA] = 1;
		} else if (spot == 13 || flags[kCheckedLaundryTank] == 2) {
			vm.speak(1015000 + 10 * vm._random.getRandomBit());
		} else {
			vm.walkTo(606, 1170, 0);
			vm.animate(10, 1, 31);
			vm.say(54, flags[kCheckedLaundryTank] ? 1 : 0);
			vm.animate(10, 32, 45);
			if (!flags[kCheckedLaundryTank])
				flags[kCheckedLaundryTank] = vm._random.getRandomNumber(3) ? 2 : 1;
		}
		break;
	case 15: // Inspect or disturb the cockroach.
		vm.say(look ? 55 : 56, vm._random.getRandomBit());
		break;
	case 16: // Inspect the rag or take the silk scarf.
		vm.animate(11, 27, 30);
		if (look) {
			vm._animation = 11;
			vm._frame = 30;
			vm.say(60, 0);
			vm.animate(11, 30, 27);
		} else {
			vm.animate(11, 49, 55);
			flags[kFoundScarf] = 1;
			vm.take(kSilkScarf, vm.lineId(61, 0));
		}
		break;
	case 17: // Look or climb down from the window.
		if (look) {
			vm.say(63, 0);
		} else {
			vm.animate(11, 60, 65);
			flags[kUsingLaundryWindow] = 0;
			vm._camera.y = 0;
			vm.animate(7, 16, 1);
		}
		break;
	}
}

Verb Scene6050::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && (spot == 1 || spot == 4 || spot == 5 || spot == 12))
		return kGo;
	if (verb == kLook && spot == 11)
		return kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene6050::exitDirection(const RunawayEngine &vm, byte spot, bool, bool &) const {
	return spot == 17 || (spot == 5 && vm._state.flags[kFreightLiftUp]) ? 4 : 0;
}

ActionCaption Scene6050::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint action = verb;
	uint id = spot;
	if (verb == kGo && spot == 5)
		id = vm._state.flags[kFreightLiftUp] ? 20 : 21;
	if (verb == kUse && spot == 6)
		id = vm._state.flags[kSeenBuckets] ? 23 : 22;
	if (verb == kUse && spot == 8)
		id = 24 + vm._washerAction;
	if (verb == kTalk && spot == 11)
		id = vm._state.flags[kTalkedToGina] ? 27 : 26;
	if (verb == kUse && spot == 14)
		id = flags[kCheckedLaundryTank] == 1 ? 29 : 28;
	if (spot == 12 && verb == kGo)
		action = kUse;
	return ActionCaption(id, action);
}

ItemCaption Scene6050::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kLaundry);
	if (spot == 4 && item == kBlowtorch && vm._state.flags[kLaundryUnlocked])
		return vm._strings.caption(3, room, 4, 20);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	const bool money = item == kBills || item == kTenMillion;
	const bool tool = item == kIronHook || item == kRubble || item == kHammer;
	if ((spot >= 7 && spot <= 9) || spot == 11 || spot == 12 || spot >= 16)
		return vm._strings.caption(3, room, spot, 20);
	if (item == kTray)
		return Common::U32String();
	if (item == kPlan)
		return vm._strings.caption(3, room, 20, kPlan);
	if (spot == 1 || spot == 5 || spot == 10 || spot == 15) {
		if (money)
			return vm._strings.caption(3, room, 22, 20);
		if (item == kSpray)
			return vm._strings.caption(3, room, 22, kSpray);
		if (spot == 15) {
			if (item == kBriefcase)
				return vm._strings.caption(3, room, 24, 20);
			if (tool || item == kBlowtorch)
				return vm._strings.caption(3, room, 15, 20);
			return Common::U32String();
		}
		if (spot == 10 && (tool || item == kBlowtorch))
			return vm._strings.caption(3, room, 10, 20);
		if (item == kBlowtorch)
			return vm._strings.caption(3, room, 20, kBlowtorch);
		return vm._strings.caption(3, room, spot == 5 ? 5 : 23, 20);
	}
	if (spot == 4)
		return vm._strings.caption(3, room, 4, 20);
	return vm._strings.caption(3, room, 24, 20);
}

void Scene6050::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (chunk == 12 && frame == (reverse ? 51 : 1))
		vm.playEffect(81);
	if (chunk == 16 && frame == 4 && reverse)
		vm.playEffect(82);
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{5, 9, 80}, {5, 16, 0}, {5, 40, 0}, {5, 41, 0},
		{6, 4, 0}, {6, 5, 0}, {7, 10, 0}, {7, 17, 0},
		{7, 30, 0}, {7, 37, 0}, {8, 5, 0}, {9, 6, 35},
		{9, 9, 35}, {9, 20, 53}, {10, 9, 80}, {10, 40, 0},
		{14, 3, 0}, {14, 8, 0}, {14, 14, 0}, {14, 17, 0},
		{15, 6, 0}, {15, 12, 0}, {15, 16, 0},
		{16, 5, 55}, {16, 18, 83}, {16, 30, 55}, {16, 31, 84},
		{22, 1, 86}, {22, 5, 87}, {22, 13, 86}, {22, 23, 88},
		{24, 1, 85},
		{26, 18, 0}, {26, 60, 89}, {26, 70, 0}, {26, 71, 90},
		{26, 75, 0}, {26, 132, 0}, {26, 138, 80}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6050::showLaundryChute(RunawayEngine &vm, bool show) {
	if (!vm.running())
		return;
	if (!show)
		vm.animate(26, 121, 139, 27);
	Room room = kScene6050;
	if (show)
		room.height = RunawayEngine::kHeight;
	if (!vm.loadBackground(room, show ? 28 : room.backgroundChunk)) {
		vm.fail("Cannot load the Runaway 3 laundry chute");
		return;
	}
	vm._camera.y = show ? 0 : RunawayEngine::kHeight;
	if (!show)
		vm.animate(6, 0, 8);
}

void Scene6050::turnInLaundry(RunawayEngine &vm) {
	if (vm._state.flags[kUsingLaundryWindow])
		return;
	const bool toChutes = !vm._camera.y;
	if (toChutes && vm._state.flags[kFreightLiftUp])
		rideFreightLift(vm, false);
	vm.walkInView(toChutes ? Common::Point(421, 639) : Common::Point(487, 1252), 4);
	vm._camera.y = toChutes ? RunawayEngine::kHeight : 0;
	vm._state.position = toChutes ? Common::Point(487, 1252) : Common::Point(421, 639);
	vm._state.facing = 0;
	vm._walk.reset(vm._state.position);
	vm._hotspotForceRedraw = true;
}

void Scene6050::rideFreightLift(RunawayEngine &vm, bool up) {
	const Common::Point bottom(1180, 572);
	const Common::Point top(944, 272);
	// The platform is in zone 2 upstairs and zone 10 at floor level.
	const RunawayWalkMap map(vm._background.w, vm._background.h, vm._mask, vm._maps, &vm._routes, RunawayWalkMap::kSequelZones);
	vm.walkSegment(map, up ? bottom : top, up ? 7 : 3, 0);
	if (up)
		vm.animate(15);
	vm.animate(12, up ? 0 : 52, up ? 52 : 0);
	vm._state.flags[kFreightLiftUp] = up;
	if (!up)
		vm.animate(14);
	vm._state.position = up ? top : bottom;
	vm._state.facing = up ? 7 : 3;
	vm._walk.reset(vm._state.position);
	vm._hotspotForceRedraw = true;
}

void Scene6050::listenToGina(RunawayEngine &vm, uint row, uint variant) {
	// Brian raises the can to his ear, then brings it back to his mouth.
	vm.animate(26, 43, 47, 27);
	vm.say(row, variant, true);
	vm.animate(26, 46, 43, 27);
}

void Scene6050::talkThroughChute(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	flags[kTalkedToGina] = 1;
	vm.say(90, 0);
	listenToGina(vm, 91, 0);
	while (vm.running()) {
		Common::Array<Choice> options;
		if (flags[kTakenSuit])
			options.push_back({92, flags[kIronedSuit] ? 7U : 2U});
		else
			options.push_back({92, flags[kAskedGinaSuit] ? 1U : 0U});
		if (!flags[kTakenBills])
			options.push_back({92, 15});
		else if (!vm.hasItem(kTenMillion) && flags[kCaseContents] < 2)
			options.push_back({92, 18});
		else
			options.push_back({92, flags[kOpenedCans] ? 32U : 30U});
		options.push_back({92, 40});
		options.push_back({92, flags[kExaminedIronHook] && !flags[kAskedGinaMovie] ? 41U : 43U});
		options.push_back({92, 50});
		const int answer = vm.choose(options);
		if (answer < 0) {
			vm.say(92, 50);
			listenToGina(vm, 93, 50);
			break;
		}
		const uint topic = options[answer].variant;
		if (topic != 7 && topic != 41)
			listenToGina(vm, 93, topic);
		switch (topic) {
		case 0:
			flags[kAskedGinaSuit] = 1;
			break;
		case 2:
			vm.say(92, 3);
			vm.say(92, 4);
			vm.animate(26, 43, 47, 27);
			vm.waitMovie(3000);
			vm.animate(26, 46, 43, 27);
			vm.say(92, 5);
			vm.waitMovie(500);
			vm.say(92, 6);
			vm.animate(26, 43, 47, 27);
			vm.playEffect(91);
			vm.waitMovie(5000);
			vm.animate(26, 51, 88, 27);
			vm._animation = 26;
			vm._frame = 88;
			vm.say(92, 10);
			vm.animate(26, 106, 115, 27);
			// Gina sends the suit down on the line outside the window.
			if (!vm.loadBackground(kScene6050, 0)) {
				vm.fail("Cannot return to the Runaway 3 laundry");
				return;
			}
			vm.removeItem(kSuit);
			vm.animate(22, 0, 40, 23, vm._restoredContent ? vm.lineId(0, 50) : 0);
			flags[kIronedSuit] = 1;
			vm._animation = 22;
			vm._companion = 23;
			vm._frame = 40;
			vm.take(kSuit, vm.lineId(0, 51));
			if (!flags[kPaintedCase])
				vm.say(0, 52);
			else if (flags[kCaseContents] < 3 || !flags[kGotScript])
				vm.say(0, 53);
			vm.animate(24, 0, 8, 25);
			vm._state.position = Common::Point(679, 511);
			vm._state.facing = 7;
			vm._walk.reset(vm._state.position);
			return;
		case 7:
			vm.say(92, 8);
			break;
		case 15:
		case 18:
			vm.say(92, topic + 1);
			listenToGina(vm, 93, topic + 1);
			vm.say(92, topic + 2);
			break;
		case 30:
			vm.say(92, 31);
			break;
		case 32:
			if (!flags[kAskedGinaTrap]) {
				vm.say(92, 33);
				listenToGina(vm, 93, 34);
				flags[kAskedGinaTrap] = 1;
			}
			vm.say(92, 34);
			break;
		case 40:
			while (vm.running()) {
				Common::Array<Choice> memories;
				for (uint i = 0; i <= 4; ++i)
					memories.push_back({94, i});
				memories.push_back({94, 6});
				const int memory = vm.choose(memories);
				if (memory < 0 || memory == 5)
					break;
				listenToGina(vm, 95, memory);
				if (memory == 0)
					vm.playMovieRange("DATAVD31.000", 1, 642);
				else if (memory == 4)
					vm.say(94, 5);
			}
			break;
		case 41:
			vm.animate(26, 43, 47, 27);
			vm.say(93, 41, true);
			vm.say(93, 42, true);
			vm.animate(26, 46, 43, 27);
			flags[kAskedGinaMovie] = 1;
			break;
		case 50:
			return;
		}
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
