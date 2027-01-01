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

class Scene1080 final : public RunawayScene {
public:
	uint maskHeight(uint) const override { return 900; }
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 6 || spot == 7 || spot == 9; }
	uint exitDirection(const RunawayEngine &, byte, bool, bool &) const override { return 4; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void closeTrapdoor(RunawayEngine &vm);
	static void readNotices(RunawayEngine &vm);
};

static const Scene1080 kChapelScene;

const Room kScene1080 = {kChapel, 1280, 720, 18, "RESOURCE.A08", 0, 1, 3, kChapelScene};

void Scene1080::enter(RunawayEngine &vm, uint) const {
	vm.enter(kChapel, Common::Point(737, 899), 0);
	vm.walkTo(674, 719, 0);
	if (!vm._state.flags[kVisitedChapel]) {
		vm.say(0, 0);
		vm._state.flags[kVisitedChapel] = 1;
	}
}

void Scene1080::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	// Gina and the trapdoor share a frame counter, but the glove has its own layer.
	uint mat = flags[kMatLifted] ? (flags[kTakenGlove] ? 6 : 5) : 4;
	uint frame = flags[kMatLifted] ? (flags[kTrapdoorOpen] ? 43 : 63) : 9;
	if (vm._animation == 7) {
		if (vm._frame <= 19)
			frame = CLIP<uint>(vm._frame, 9, 17);
		else if (vm._frame >= 33 && vm._frame <= 46)
			frame = MIN<uint>(vm._frame, 43);
		else if (vm._frame >= 56 && vm._frame <= 64)
			frame = MIN<uint>(vm._frame, 63);
	}
	vm.drawAnimation(mat, frame);
	if (flags[kTakenBox])
		vm.drawAnimation(11, 0);
	if (flags[kTakenBasket])
		vm.drawAnimation(15, 0);
	uint lattice = flags[kLatticeOpen] ? 71 : 0;
	if (vm._animation == 16 && ((vm._frame > 40 && vm._frame <= 70) || (vm._frame >= 72 && vm._frame < 95)))
		lattice = vm._frame;
	vm.drawAnimation(17, lattice);
	vm.drawActor();
}

bool Scene1080::speechPose(int animation, uint frame) const {
	return (animation == 10 && frame == 12) || (animation == 14 && (frame == 11 || frame == 35 || frame == 59));
}

float Scene1080::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = -0.00161f * pos.x + 0.824997f * pos.y + 130.26346f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene1080::adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 350, vm._state.flags[kTrapdoorOpen] ? 912 : 1005);
	return true;
}

byte Scene1080::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	// The tilted mat, both trapdoor positions and the glove share a mask.
	if (!flags[kMatLifted]) {
		if (spot == 3 || spot == 5)
			return 0;
		if (spot == 4 || spot == 6 || (spot >= 19 && spot <= 21))
			return 2;
	} else {
		if (spot == 2)
			return 0;
		if (spot == 21)
			return 3;
		if (spot == 19 || spot == 20)
			return flags[kTrapdoorOpen] ? 5 : 4;
		if (spot == 4 && flags[kTrapdoorOpen])
			return 0;
		if (spot == 5 && !flags[kTrapdoorOpen])
			return 3;
		if (spot == 6 && (!flags[kTrapdoorOpen] || flags[kTakenGlove]))
			return flags[kTrapdoorOpen] ? 0 : 4;
	}
	if (spot == 7 && flags[kTakenBox])
		return 0;
	if (!flags[kLatticeOpen]) {
		if (spot == 9 || spot == 10 || spot == 22)
			return 8;
		if (spot == 23 || spot == 24)
			return spot == 24 ? 13 : 0;
	} else {
		if (spot == 22 || (spot == 9 && flags[kTakenBasket]))
			return 0;
		if (spot == 23 || spot == 24)
			return 8;
	}
	return spot;
}

uint Scene1080::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	if (spot == 7 && !vm._state.flags[kSeenBox])
		return 19;
	if (spot == 11 && vm._state.flags[kReadRegister])
		return 21;
	if (spot == 13 && vm._state.flags[kSeenMailbox])
		return 20;
	return spot;
}

void Scene1080::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kCryptKey && spot == 8 && !flags[kLatticeOpen]) { // Unlock the grating with the key.
			closeTrapdoor(vm);
			if (!flags[kTriedLatticeKey])
				vm.say(35, 0);
			vm.animate(16, 33, 70);
			if (!flags[kTriedLatticeKey])
				vm.say(35, 1);
			flags[kTriedLatticeKey] = flags[kTriedLatticeKey] ? 2 : 1;
			flags[kLatticeOpen] = 1;
		} else if (vm._restoredContent && item == kCarKey && (spot == 8 || spot == 13 || spot == 14 || spot == 15)) {
			// Try the car key on the grating, mailbox or doors.
			vm.inventoryLine(70, vm._random.getRandomBit() ? 10 : 0);
		} else if (item == kTorch && spot == 11) { // Read the tomb directory by flashlight.
			vm.walkTo(350, 644, 1);
			byte &read = flags[kReadRegister];
			if (read == 3 && vm._random.getRandomBit()) {
				vm.say(36, 3);
				return;
			}
			if (!read)
				vm.say(36, 0);
			vm.animate(10, 0, 12, 12);
			vm._animation = 10;
			vm._companion = 12;
			vm._frame = 12;
			if (!read)
				vm.say(36, 4);
			else
				vm.say(36, read == 1 ? 1 : 2);
			vm.animate(10, 12, 0, 12);
			if (!read)
				vm.say(36, 1);
			if (read < 3)
				++read;
		} else if (item == kManual && spot == 11) { // Find a Swedish translator for the manual in the directory.
			if (!flags[kReadRegister]) {
				vm.say(37, 0);
			} else if (!flags[kKnowsHolmgren]) {
				vm.say(37, 1);
				vm.walkTo(350, 644, 1);
				vm.playMovie("DATAVA03.000");
				flags[kKnowsHolmgren] = 1;
				vm.enter(kCemeteryPath, Common::Point(1315, 422), 1);
				vm.finishSpeech();
			} else {
				vm.refuse();
			}
		} else if (item == kCryptKey && spot == 11) { // Unlock the book with the key.
			vm.say(38, flags[kReadRegister] ? 1 : 0);
		} else if (item == kCryptKey && spot == 13) { // Unlock the alms box.
			vm.say(39, 0);
		} else if (item == kCryptKey && (spot == 14 || spot == 15)) { // Try the key in the chapel doors.
			vm.walkTo(634, 605, 0);
			if (!flags[kTriedKey])
				vm.say(40, 0);
			vm.animate(8, 0, 25);
			vm.say(40, flags[kTriedKey] ? 2 + vm._random.getRandomBit() : 1);
			flags[kTriedKey] = 1;
		} else if (item == kFile && (spot == 11 || spot == 13 || spot == 8)) {
			// File the book lock, mailbox lock or grating.
			vm.say(spot == 8 ? 48 : 41, 0);
		} else if (spot == 4 || spot == 5) { // Hide an item under the trapdoor.
			vm.say(42, 0);
		} else if (item == kTorch && spot == 18) { // Light the bulletin board with the flashlight.
			readNotices(vm);
		} else {
			vm.refuse();
		}
		return;
	}

	switch (spot) {
	case 1: // Return to the service cul-de-sac.
		if (look)
			vm.say(2, flags[kVisitedWorkshop] ? vm._random.getRandomBit() : 0);
		else {
			vm.walkTo(640, 899, 4);
			vm.enter(kGallery);
		}
		break;
	case 2: // Inspect or lift the doormat.
		vm.walkTo(879, 652, 1);
		if (look) {
			vm.say(3, vm._random.getRandomBit() * 2);
		} else {
			vm.say(4, 0);
			vm.animate(7, 0, 19);
			flags[kMatLifted] = 1;
			vm.say(4, 1);
		}
		break;
	case 3: // Inspect or replace the doormat.
		if (!look)
			vm.say(6, vm._restoredContent && vm._random.getRandomBit());
		else if (vm._random.getRandomNumber(2) == 0)
			vm.say(3, 1);
		else
			vm.say(5, vm._random.getRandomBit());
		break;
	case 4: // Inspect or open the trapdoor.
		vm.walkTo(879, 652, 1);
		if (look) {
			vm.say(7, flags[kOpenedTrapdoor] ? 1 + vm._random.getRandomNumber(2) : 0);
		} else {
			if (!flags[kOpenedTrapdoor] || vm._random.getRandomBit())
				vm.say(8, flags[kOpenedTrapdoor]);
			vm.animate(7, 21, 46);
			flags[kOpenedTrapdoor] = flags[kTrapdoorOpen] = 1;
		}
		break;
	case 5: // Inspect or close the trapdoor.
		vm.walkTo(879, 652, 1);
		if (look) {
			if (flags[kTakenGlove] && !flags[kSeenEmptyTrapdoor]) {
				vm.say(9, 1);
				flags[kSeenEmptyTrapdoor] = 1;
			} else if (vm._random.getRandomBit()) {
				vm.say(7, 2);
			} else {
				vm.say(9, flags[kTakenGlove] ? vm._random.getRandomBit() : 0);
			}
		} else {
			if (!flags[kClosedTrapdoor] || vm._random.getRandomBit())
				vm.say(10, 1);
			vm.animate(7, 48, 64);
			flags[kTrapdoorOpen] = 0;
			flags[kClosedTrapdoor] = 1;
		}
		break;
	case 6: // Inspect or take the glove.
		vm.walkTo(879, 652, 1);
		if (look) {
			vm.say(11, 0);
		} else {
			vm.reachForItem(false);
			flags[kTakenGlove] = 1;
			vm.take(kGlove, vm.lineId(12, 0));
			vm.reachForItem(true);
		}
		break;
	case 7: // Inspect or take the wooden box.
		vm.walkTo(879, 652, 1);
		if (look) {
			vm.say(13, flags[kSeenBox] ? 1 + vm._random.getRandomBit() : 0);
			flags[kSeenBox] = 1;
		} else if (!flags[kTrapdoorOpen]) {
			vm.repeatLine(kTriedBox, 14, 3);
		} else {
			vm.say(14, 3);
			vm.animate(7, 66, 76);
			flags[kTakenBox] = 1;
			vm.take(kWoodenBox, vm.lineId(14, 4));
		}
		break;
	case 8: // Inspect, open or close the grating.
		if (look) {
			if (flags[kLatticeOpen])
				vm.say(45, vm._random.getRandomBit());
			else if (flags[kTriedLatticeKey])
				vm.repeatLine(kSeenLattice, 43, 2, 1);
			else
				vm.say(43, 0);
			break;
		}
		closeTrapdoor(vm);
		if (flags[kLatticeOpen]) {
			if (!flags[kTriedClosingLattice])
				vm.say(46, 0);
			flags[kTriedClosingLattice] = 1;
			vm.animate(16, 72, 94);
			flags[kLatticeOpen] = 0;
		} else if (flags[kTriedLatticeKey]) {
			if (flags[kTriedLatticeKey] == 1)
				vm.say(44, 5);
			flags[kTriedLatticeKey] = 2;
			vm.animate(16, 33, 70);
			flags[kLatticeOpen] = 1;
		} else if (flags[kTriedLattice] == 2 && vm._random.getRandomBit()) {
			vm.say(44, 4);
		} else {
			const uint variant = flags[kTriedLattice] ? 2 : 0;
			vm.say(44, variant);
			vm.animate(16, 0, 31);
			vm.say(44, variant + 1);
			if (flags[kTriedLattice] < 2)
				++flags[kTriedLattice];
		}
		break;
	case 9: // Inspect or take the collection basket.
		if (look) {
			vm.say(15, 0);
		} else {
			vm.say(16, 0);
			closeTrapdoor(vm);
			vm.reachForItem(false);
			flags[kTakenBasket] = 1;
			vm.take(kBasket, vm.lineId(16, 1));
			vm.reachForItem(true);
		}
		break;
	case 10: // Inspect or pull the bell rope.
		if (look) {
			vm.say(17, flags[kRangBell]);
		} else if (flags[kRangBell]) {
			if (flags[kTriedBell] && vm._random.getRandomBit())
				vm.refuse();
			else
				vm.say(18, 10);
			flags[kTriedBell] = 1;
		} else {
			closeTrapdoor(vm);
			vm.animate(16, 96, 127);
			vm.playMovieRange("DATAVA07.000", 1, 415);
			flags[kRangBell] = 1;
			vm.enter(kGallery, kAfterBell);
		}
		break;
	case 11: // Inspect, take or read the tomb directory.
		if (look) {
			if (!flags[kReadRegister])
				vm.repeatLine(kSeenRegister, 19, 2);
			else
				vm.repeatLine(kSeenNames, 19, 2, flags[kKnowsHolmgren] ? 4 : 2);
		} else {
			vm.say(20, !flags[kReadRegister] ? vm._random.getRandomBit() : !flags[kKnowsHolmgren] ? 2 : 3 + vm._random.getRandomBit());
		}
		break;
	case 12: // Inspect or light the lamp.
		if (look) {
			vm.say(21, flags[kTriedLamp] ? 1 + vm._random.getRandomBit() : 0);
		} else if (flags[kTriedLamp] && vm._random.getRandomBit()) {
			vm.say(22, 2);
		} else {
			vm.walkTo(350, 644, 1);
			vm.say(22, flags[kTriedLamp] ? 3 : 0);
			vm.animate(10, 33, 58);
			vm.walkTo(350, 644, 4);
			vm.say(22, flags[kTriedLamp] ? 4 : 1);
			flags[kTriedLamp] = 1;
		}
		break;
	case 13: // Inspect the mailbox or steal the alms.
		if (look) {
			vm.say(23, flags[kSeenMailbox] ? 1 + vm._random.getRandomBit() : 0);
			flags[kSeenMailbox] = 1;
		} else {
			vm.say(24, vm._random.getRandomBit());
		}
		break;
	case 14: // Look through the keyhole or force the lock.
		if (!look) {
			vm.repeatLine(kTriedLock, 26, 3);
		} else if (flags[kSeenLock] && vm._random.getRandomBit()) {
			vm.say(25, 2 + vm._random.getRandomBit());
		} else {
			vm.walkTo(634, 605, 0);
			vm.animate(8, 27, 37);
			vm._animation = 8;
			vm._frame = 37;
			vm.say(25, flags[kSeenLock] ? vm._random.getRandomBit() : 0);
			vm.animate(8, 37, 27);
			flags[kSeenLock] = 1;
		}
		break;
	case 15: // Inspect or open the chapel doors.
		if (look) {
			vm.say(27, flags[kTriedDoor] ? vm._random.getRandomBit() : 0);
		} else if (flags[kTriedDoor] && vm._random.getRandomBit()) {
			vm.say(28, 3);
		} else {
			vm.walkTo(711, 595, 0);
			vm.animate(9);
			vm.say(28, flags[kTriedDoor] ? 2 : 1);
			flags[kTriedDoor] = 1;
		}
		break;
	case 16: // Inspect or climb up to the rose window.
		if (look)
			vm.repeatLine(kSeenRose, 29, 3);
		else {
			vm.say(30, flags[kTriedRose]);
			if (flags[kTriedRose] < 2)
				++flags[kTriedRose];
		}
		break;
	case 17: // Read the poster.
		vm.walkTo(361, 717, 5);
		if (!flags[kSeenPosterInChapel]) {
			vm.say(31, 1);
			vm.say(31, 2);
			flags[kSeenPosterInChapel] = 1;
		} else if (look) {
			vm.say(31, vm._random.getRandomNumber(3));
		}
		if (!look)
			vm.repeatLine(kTriedPoster, 32, 2);
		break;
	case 18: // Read the bulletin board, write a notice or take one.
		if (look && flags[kReadNotices])
			readNotices(vm);
		else if (look)
			vm.say(33, vm._random.getRandomBit());
		else if (!flags[kReadNotices])
			vm.repeatLine(kTriedNotices, 34, 2);
		else if (vm.lookingForSwede())
			vm.say(34, 2);
		else
			vm.say(34, vm._random.getRandomBit() ? 3 : 4);
		break;
	}
}

ActionCaption Scene1080::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (verb == kUse) {
		if (spot == 8)
			return ActionCaption(flags[kLatticeOpen] ? 22 : 32, verb);
		if (spot == 10 && flags[kRangBell])
			return ActionCaption(31, verb);
		if (spot == 11 && flags[kReadRegister])
			return ActionCaption(flags[kKnowsHolmgren] ? 27 : 26, verb);
		if (spot == 16)
			return ActionCaption(23 + flags[kTriedRose], verb);
		if (spot == 18)
			return ActionCaption(flags[kReadNotices] ? 30 : 28 + flags[kTriedNotices] % 2, verb);
	} else if (spot == 17)
		return ActionCaption(flags[kSeenPosterInChapel] ? 23 : 22, verb);
	else if (spot == 18 && flags[kReadNotices])
		return ActionCaption(30, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1080::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	uint target = spot;
	uint action = item;
	if (spot == 4 || spot == 5) {
		target = 19;
		action = 20;
	} else if (spot == 8 && item == kCryptKey) {
		target = 20;
	} else if (spot == 11 && item == kManual) {
		target = 20;
		if (flags[kReadRegister] && !flags[kKnowsHolmgren])
			action = 20;
	}
	return vm._strings.caption(3, roomNumber(kChapel), target, action);
}

void Scene1080::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse) {
		if ((chunk == 10 && frame == 11) || (chunk == 14 && frame == 1))
			vm.playEffect(99);
		if (chunk == 8 && frame == 27)
			vm.playFootstep();
		return;
	}

	static const AnimationCue cues[] = {
		{7, 5, 0}, {7, 12, 95}, {7, 18, 0}, {7, 35, 93},
		{7, 43, 94}, {7, 60, 91}, {7, 71, 0},
		{8, 11, 97}, {8, 17, 98}, {8, 31, 0},
		{10, 12, 99}, {14, 8, 99}, {16, 10, 96},
		{16, 45, 90}, {16, 83, 92}, {16, 105, 61}, {16, 116, 62}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene1080::closeTrapdoor(RunawayEngine &vm) {
	if (vm._state.flags[kTrapdoorOpen]) {
		vm.walkTo(879, 652, 1);
		vm.animate(7, 48, 64);
		vm._state.flags[kTrapdoorOpen] = 0;
	}
	vm.walkTo(970, 665, 1);
}

void Scene1080::readNotices(RunawayEngine &vm) {
	vm.walkTo(368, 697, 7);
	byte &seen = vm._state.flags[kReadNotices];
	if (seen == 0xff)
		seen = 0;
	uint notice;
	do {
		notice = vm._random.getRandomNumber(7);
	} while (seen & (1 << notice));
	seen |= 1 << notice;

	// Each group of notices has a different aim for the torch.
	static const byte poses[] = {35, 11, 59, 11, 59, 11, 35, 35};
	const uint pose = poses[notice];
	vm.animate(14, 0, 6, 13);
	vm.animate(14, pose - 4, pose, 13);
	vm._animation = 14;
	vm._companion = 13;
	vm._frame = pose;
	vm.say(47, notice);
	vm.animate(14, pose, pose - 4, 13);
	vm.animate(14, 6, 0, 13);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
