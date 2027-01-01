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

class Scene2010 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm, uint chunk) const override;
	void mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	int cameraX(const RunawayEngine &vm, int x) const override;
	void updateCamera(RunawayEngine &vm, bool initial) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 10 || spot == 16 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &vm, byte spot) const override;
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 7 : spot == 10 ? 2 : 1; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	int musicTrack(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void jumpFromPool(RunawayEngine &vm);
	static void poolAction(RunawayEngine &vm, byte spot, Verb verb, byte item);
};

static const Scene2010 kTreatmentScene;

const Room kScene2010 = {kTreatment, 1784, 1080, 31, "RESOURCE.B01", 0, 1, 3, kTreatmentScene};

uint Scene2010::backgroundChunk(const RunawayEngine &vm, uint chunk) const {
	return vm._state.flags[kPoolState] == 1 ? 28 : chunk;
}

void Scene2010::mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const {
	if (vm._state.flags[kPoolState] == 1) {
		mask = 4;
		routes = 6;
	}
}

void Scene2010::enter(RunawayEngine &vm, uint entrance) const {
	const bool first = entrance == kFirstTreatment;
	if (first) {
		vm.enter(kTreatment, Common::Point(535, 234), 4, false);
		vm.playMovie("DATAVB23.000");
		// Skipping the movie can bypass or interrupt the fade-in.
		if (vm._ambience[0].isPlaying())
			vm._ambience[0].setVolume(RunawayEngine::kTreatmentVolume);
		else
			vm.updateAmbience();
		vm.say(0, 11);
		vm.say(0, 12);
	} else {
		vm.enter(kTreatment, Common::Point(509, 246), 3);
		vm.setCameraX(86);
		vm.animate(14);
	}
}

int Scene2010::cameraX(const RunawayEngine &vm, int x) const {
	return vm._state.flags[kPoolState] == 1 ? vm._background.w - RunawayEngine::kWidth : RunawayScene::cameraX(vm, x);
}

void Scene2010::updateCamera(RunawayEngine &vm, bool) const {
	const int x = vm._state.position.x;
	// The close-up at the bottom of the pool has a fixed viewport.
	vm._camera.y = vm._state.flags[kPoolState] == 1 ? 360 : CLIP<int>(vm._state.position.y - 366, 0, 360);
	vm.setCameraX(x - RunawayEngine::kWidth / 2);
}

void Scene2010::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	if (flags[kPoolState] == 1) {
		if (vm.hasItem(kForceps))
			vm.drawAnimation(26, 0);
		if (vm.hasItem(kHose) || flags[kPoolDrawer] == 2)
			vm.drawAnimation(27, 0);
		if (vm._animation != 21)
			vm.drawAnimation(22, flags[kPoolDrawer] == 2 ? 205 : flags[kPoolDrawer] ? 87 : 0);
		if (vm._animation != 19 && !vm.hasItem(kIronBar))
			vm.drawAnimation(20, 38);
		if (vm._speaking && ((vm._animation == 23 && vm._frame == 5) || (vm._animation == 24 && vm._frame == 40)))
			vm.drawAnimation(vm._animation, vm._frame + vm.mouthFrame());
		else
			vm.drawActor();
		return;
	}

	vm.drawAnimation(8, vm.hasItem(kVacuum) ? 1 : 0);
	vm.drawAnimation(11, vm.hasItem(kBowl) ? 1 : 0);
	if (flags[kTakenShackles])
		vm.drawAnimation(25, 0);
	if (flags[kPoolState])
		vm.drawAnimation(29, 0);
	else if (vm._animation != 16)
		vm.drawAnimation(17, 27);
	vm.drawActor();
	if (vm.walkZone() <= 15)
		vm.drawAnimation(9, 0);
	vm.drawAnimation(7, 0, true);
}

float Scene2010::playerScale(const RunawayEngine &vm, Common::Point pos) const {
	float scale;
	if (vm._state.flags[kPoolState] == 1)
		scale = 0.32782f * pos.y - 0.00214f * pos.x + 137.88714f;
	else if (pos.x >= 1112 || pos.y > 586)
		scale = 0.31292f * pos.y + 0.16592f * pos.x - 47.87088f;
	else
		scale = 0.19137f * pos.y - 0.02971f * pos.x + 240.89152f;
	return CLIP(scale, 200.0f, 1000.0f) / 1000;
}

byte Scene2010::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 6 && vm.hasItem(kBowl))
		return 7;
	if (spot == 2 && vm._state.flags[kTakenShackles])
		return 4;
	if ((spot == 12 && vm.hasItem(kForceps)) || (spot == 13 && (vm.hasItem(kHose) || vm._state.flags[kPoolDrawer] == 2)))
		return 0;
	return spot;
}

void Scene2010::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item == kFlashlight && spot != 16) { // Shine the flashlight around the treatment room.
		vm.inventoryLine(89, vm._random.getRandomBit());
		return;
	}
	if (item && (spot == 1 || spot == 10 || spot == 11 || (spot == 16 && item != kHose))) {
		// Leave an item in the drawer, pool or bathtubs, or throw it out of the pool.
		if (vm._random.getRandomNumber(4))
			vm.inventoryLine(77, 2 + vm._random.getRandomNumber(3));
		else
			vm.speak(1017000);
		return;
	}
	if (flags[kPoolState] == 1) {
		poolAction(vm, spot, verb, item);
		return;
	}
	if (item) {
		if (spot == 7 && item == kBowl) // Put the bowl back on the pulley.
			vm.say(37, 0);
		else if (spot == 5 && item == kVacuum) // Return the vacuum to the medical cart.
			vm.say(38, 0);
		else if (spot == 3 || spot == 4) // Leave an item on an electric bed.
			vm.speak(1017000);
		else if (spot == 5) // Hide an item on the medical cart.
			vm.speak(1012000 + 10 * vm._random.getRandomNumber(3));
		else if (spot == 8) // Leave an item on the operating table.
			vm.say(36, 0);
		else
			vm.refuse();
		return;
	}

	switch (spot) {
	case 1: // Inspect the opening or return to the air ducts.
		if (look) {
			vm.say(2, flags[kSeenTreatmentVent] && vm._random.getRandomNumber(2) != 0);
			flags[kSeenTreatmentVent] = 1;
		} else {
			vm.walkTo(509, 246, 7);
			vm.animate(15);
			vm.enter(kDucts, 0);
		}
		break;
	case 2: // Inspect or take the shackles.
		if (look) {
			vm.say(45, 0);
		} else {
			vm.walkTo(843, 308, 7);
			vm.reachForItem(false);
			flags[kTakenShackles] = 1;
			vm.take(kShackles, vm.lineId(46, 0));
			vm.say(46, 1);
			vm.reachForItem(true);
		}
		break;
	case 3: // Inspect or lie on the electric bed.
	case 4: // Inspect or lie on the bed with the shackles.
		if (!look) {
			if (vm._random.getRandomNumber(4))
				vm.say(53, vm._random.getRandomBit());
			else
				vm.speak(1012000 + 10 * vm._random.getRandomNumber(3));
		} else if (spot == 4 && !flags[kTakenShackles]) { // Examine the bed before taking the shackles.
			vm.say(52, 0);
		} else if (!vm._restoredContent || flags[kSeenTable]) {
			vm.say(54, vm._random.getRandomNumber(2));
		} else {
			// The original increments the counter before testing it for zero.
			vm.say(54, 0);
			vm.say(54, 1);
			vm.say(54, 2);
			flags[kSeenTable] = 1;
		}
		break;
	case 5: // Search the medical cart for the vacuum.
		if (look) {
			if (!vm.hasItem(kVacuum)) {
				vm.say(18, 0);
			} else {
				static const byte variants[] = {1, 0, 2};
				byte &seen = flags[kSeenCart];
				const uint roll = vm._random.getRandomNumber(49);
				vm.say(18, seen < ARRAYSIZE(variants) ? variants[seen++] : roll < 25 ? 1 : roll < 35 ? 0 : 2);
			}
		} else if (vm.hasItem(kVacuum)) {
			vm.say(19, 2 + vm._random.getRandomBit());
		} else {
			vm.walkTo(848, 402, 1);
			vm.say(19, 0);
			vm.reachForItem(false);
			vm.take(kVacuum, vm.lineId(19, 1));
			vm.reachForItem(true);
		}
		break;
	case 6: // Inspect or take the bowl.
		if (look) {
			vm.say(24, 0);
		} else {
			vm.walkTo(467, 329, 5);
			vm.speak(1005000 + 10 * vm._random.getRandomNumber(2));
			vm.reachForItem(false);
			vm.take(kBowl, vm.lineId(25, 0));
			vm.reachForItem(true);
		}
		break;
	case 7: // Inspect or move the pulley.
		vm.say(look ? 7 : 8, look ? vm.hasItem(kBowl) : flags[kPoolState] && vm._random.getRandomBit());
		break;
	case 8: // Inspect the operating table, try surgery or climb onto it.
		if (look) {
			byte &seen = flags[kSeenTreatmentBed];
			const uint variant = seen < 3 ? seen + 1 : vm._random.getRandomNumber(3);
			if (variant == 1)
				vm.say(22, 0);
			vm.say(22, variant);
			if (seen < 3)
				++seen;
		} else if (flags[kTableAction]) {
			vm.speak(1010000 + 10 * vm._random.getRandomBit());
		} else {
			vm.say(23, 0);
			if (!flags[kTriedTreatmentTable])
				vm.say(23, 1);
			flags[kTriedTreatmentTable] = 1;
		}
		break;
	case 9: // Inspect or use the control panel.
		if (look)
			vm.say(20, vm._random.getRandomBit());
		else {
			vm.say(21, flags[kTriedControls] && vm._random.getRandomBit());
			flags[kTriedControls] = 1;
		}
		break;
	case 10: // Look or climb down into the swimming pool.
		if (look) {
			if (flags[kPoolState]) {
				vm.say(4, 1 + vm._random.getRandomBit());
			} else {
				if (!flags[kSeenPool]) {
					const byte zone = vm.walkZone();
					if (zone == 17 || zone == 18)
						vm.walkTo(1362, 774, 1);
					else if (zone == 20)
						vm.walkTo(1629, 449, 5);
					else
						vm.walkTo(1288, 521, 3);
				}
				vm.say(4, 0);
				flags[kSeenPool] = 1;
			}
		} else if (flags[kPoolState]) {
			vm.say(3, 1 + vm._random.getRandomBit());
		} else {
			vm.walkTo(1463, 813, 1);
			vm._camera.y = 360;
			vm.animate(16, 0, 47, 17);
			// Stay on the broken ladder while Brian calls out from below.
			vm.animate(16, 48, 48, 17, 1029030);
			flags[kPoolState] = 1;
			vm.enter(kTreatment, Common::Point(1212, 1043), 0);
			vm.animate(18, 0, -1, -1, vm.lineId(3, 0));
			vm.say(3, 10);
		}
		break;
	case 11: // Inspect or swim in the bathtubs.
		vm.repeatLine(look ? kSeenTubs : kTriedTubs, look ? 28 : 29, 2);
		break;
	}
}

bool Scene2010::takeCursor(const RunawayEngine &, byte spot) const {
	return spot == 2 || spot == 5 || spot == 6 || spot == 12 || spot == 13;
}

void Scene2010::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (flags[kTriedTreatmentTable])
		flags[kTableAction] ^= 1;
}

ActionCaption Scene2010::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse) {
		if (flags[kHospitalPhase] && (spot == 2 || spot == 6 || spot == 12 || spot == 13))
			return ActionCaption(spot, verb, 2);
		if (spot == 8)
			id = 25 + flags[kTableAction];
		if (spot == 15 || (spot >= 17 && spot <= 19))
			id = spot == 15 && flags[kSeenHole] && !vm.hasItem(kIronBar) ? 28 : 27;
	}
	return ActionCaption(id, verb);
}

ItemCaption Scene2010::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	if (item == kFlashlight && spot != 16)
		custom = vm._strings.caption(3, roomNumber(kTreatment), 30, 11);
	if (spot == 14 && item == kForceps && vm._state.flags[kTriedPoolDrawer])
		custom = vm._strings.caption(3, roomNumber(kTreatment), 14, 30);
	if (custom.empty()) {
		uint id = spot;
		if (spot == 3 || spot == 4)
			id = 30;
		else if (spot == 15 || (spot >= 17 && spot <= 19))
			id = spot == 15 && item == kForceps && vm._state.flags[kSeenHole] && !vm.hasItem(kIronBar) ? 28 : 29;
		if (spot != 14)
			custom = vm._strings.caption(3, roomNumber(kTreatment), id, 30);
	}
	return custom;
}

void Scene2010::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 4, Audio::Mixer::kSFXSoundType, vm._ambience[0], RunawayEngine::kTreatmentVolume, true);
}

int Scene2010::musicTrack(RunawayEngine &vm) const {
	return 200 + vm._random.getRandomBit();
}

void Scene2010::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{14, 1, 0}, {14, 6, 0}, {14, 10, 0},
		{15, 15, 0}, {15, 21, 0}, {15, 27, 0},
		{16, 6, 0}, {16, 14, 0}, {16, 21, 0}, {16, 27, 0},
		{16, 28, 150},
		{18, 35, 151},
		{19, 7, 153}, {19, 14, 154}, {19, 35, 0}, {19, 36, 155},
		{19, 46, 0}, {19, 48, 156}, {19, 64, 0}, {19, 76, 157},
		{19, 91, 0}, {19, 98, 0},
		{21, 43, 0}, {21, 46, 158}, {21, 58, 0}, {21, 61, 159},
		{21, 63, 161}, {21, 65, 0}, {21, 77, 162}, {21, 78, 160},
		{21, 85, 163}, {21, 88, 0}, {21, 101, 0}, {21, 122, 164},
		{21, 142, 165}, {21, 148, 0}, {21, 159, 0}, {21, 170, 0},
		{21, 178, 0}, {21, 185, 0}, {21, 192, 0},
		{23, 3, 0}, {23, 28, 0}, {23, 33, 0},
		{24, 18, 166}, {24, 71, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene2010::jumpFromPool(RunawayEngine &vm) {
	vm.walkTo(1134, 827, 5);
	vm.animate(23, 0, 5);
	vm._animation = 23;
	vm._frame = 5;
	vm.say(11, 4);
	vm.animate(23, 24, 34);
}

void Scene2010::poolAction(RunawayEngine &vm, byte spot, Verb verb, byte item) {
	byte *flags = vm._state.flags;
	byte &drawer = flags[kPoolDrawer];
	const bool look = verb == kLook;
	auto pullDrawer = [&]() {
		vm.walkTo(1273, 983, 1);
		vm.animate(21, 0, 6, 22);
		vm.animate(21, 7, 29, 22, 1029020);
	};
	if (item) {
		if (spot == 15 && item == kForceps && !vm.hasItem(kIronBar)) {
			// Pull the iron bar out of the hole with the forceps.
			vm.walkTo(1201, 847, 1);
			vm.say(51, flags[kTriedHole] ? 2 : 0);
			vm.animate(19, 24, 98, 20);
			vm.take(kIronBar, vm.lineId(51, 1));
		} else if (spot == 14 && item == kForceps) { // Pull the drawer with the forceps.
			if (drawer) {
				vm.say(12, 4);
			} else if (!flags[kTriedPoolDrawer]) {
				vm.say(12, 0);
				pullDrawer();
				vm.say(11, 1);
				vm.say(12, 1);
			} else {
				vm.say(12, 3);
			}
			flags[kTriedForceps] = 1;
		} else if (spot == 14 && item == kIronBar) { // Pry out the drawer with the iron bar.
			if (!drawer) {
				vm.walkTo(1273, 983, 1);
				vm.speak(1005000);
				vm.animate(21, 30, 95, 22);
				drawer = 1;
				vm.say(13, 0);
			} else {
				vm.say(13, 1);
			}
		} else if (spot == 14 && item == kHose) { // Tie the hose to the stretcher.
			if (!drawer) {
				vm.say(17, flags[kTriedPoolDrawer] || flags[kTriedForceps] ? 1 : 0);
				return;
			}
			vm.walkTo(1273, 983, 1);
			vm.removeItem(kHose);
			vm.say(17, 2);
			vm.animate(21, 96, 135, 22);
			// Both lines use the pose just before Brian starts pulling.
			vm._animation = 21;
			vm._companion = 22;
			vm._frame = 135;
			vm.say(17, 3);
			vm.say(11, 6);
			vm.animate(21, 136, 205, 22);
			drawer = 2;
			vm._state.position = Common::Point(814, 1078);
			jumpFromPool(vm);
			vm.playEffect(167);
			vm.animate(24, 12, 40, -1, 1029010);
			vm._animation = 24;
			vm._frame = 40;
			vm.say(11, 5);
			vm.animate(24, 59, 77);
			vm.fadeMovie(750, false);
			flags[kPoolState] = 2;
			vm.enter(kTreatment, Common::Point(1237, 726), 1);
			vm.setCameraX(364);
			vm.drawRoom();
			vm.fadeMovie(750, true);
		} else if (spot == 15 || (spot >= 17 && spot <= 19)) { // Put an item in a hole.
			vm.speak(1017000);
		} else if (spot == 16 && item == kHose) { // Throw the hose out of the pool.
			vm.say(43, 0);
		} else if (spot == 13 && (item == kIronBar || item == kForceps)) { // Remove the hose with the bar or forceps.
			vm.say(16, 0);
		} else {
			vm.refuse();
		}
		return;
	}

	switch (spot) {
	case 12: // Inspect or take the forceps.
	case 13: // Inspect or take the hose.
		if (spot == 13 && (look || !flags[kSeenHose])) {
			if (flags[kSeenHose])
				vm.speak(1004000);
			else
				vm.say(14, 0);
			flags[kSeenHose] = 1;
		}
		if (look) {
			if (spot == 12)
				vm.say(5, 0);
		} else {
			if (spot == 12)
				vm.walkTo(1087, 858, 7);
			else
				vm.walkTo(992, 967, 7);
			vm.reachForItem(false);
			if (spot == 12)
				vm.take(kForceps, 212000);
			else
				vm.take(kHose, vm.lineId(15, 0));
			vm.reachForItem(true);
		}
		break;
	case 14: // Inspect or pull the drawer.
		if (look) {
			vm.say(10, drawer ? 2 : (flags[kTriedPoolDrawer] || flags[kTriedForceps]));
		} else if (drawer) {
			vm.say(11, 3);
		} else {
			byte &tried = flags[kTriedPoolDrawer];
			const bool pull = !tried || (tried == 2 && vm._random.getRandomBit());
			if (pull)
				pullDrawer();
			vm.say(11, pull ? 1 : 2);
			if (tried < 2)
				++tried;
		}
		break;
	case 15: // Reach into the hole containing the iron bar.
		if (vm.hasItem(kIronBar)) {
			vm.say(look ? 49 : 50, 2);
		} else {
			vm.walkTo(1201, 847, 1);
			if (look || !flags[kSeenHole])
				vm.say(49, flags[kTriedHole]);
			flags[kSeenHole] = 1;
			if (!look) {
				if (flags[kTriedHole])
					vm.speak(1005000 + 10 * vm._random.getRandomNumber(2));
				vm.animate(19, 0, 23, 20);
				vm.say(50, flags[kTriedHole]);
				flags[kTriedHole] = 1;
			}
		}
		break;
	case 16: // Look or climb out of the pool.
		if (look) {
			vm.repeatLine(kSeenPoolExit, 41, 2);
		} else {
			byte &tried = flags[kTriedClimb];
			if (!tried)
				vm.say(40, 0);
			jumpFromPool(vm);
			// Without the drawer Brian falls back out of sight at the near edge.
			vm.animate(24, 0, 5, -1, 1029010);
			vm._state.position = Common::Point(814, 1078);
			vm.playEffect(152);
			vm.walkTo(1154, 906, 4);
			vm.say(40, tried < 3 ? (tried == 1 ? 1 : 2) : 1 + vm._random.getRandomBit());
			if (tried < 3)
				++tried;
		}
		break;
	case 17: // Inspect or reach into the second hole.
	case 18: // Inspect or reach into the third hole.
	case 19: // Inspect or reach into the fourth hole.
		vm.say(look ? 47 : 48, vm._random.getRandomBit());
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
