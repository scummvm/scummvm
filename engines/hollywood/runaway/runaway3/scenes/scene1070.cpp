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

class Scene1070 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void updateCamera(RunawayEngine &vm, bool initial) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 15 && frame == 13; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 4 ? 6 : spot == 7 ? 0 : 1; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;
};

static const Scene1070 kGalleryScene;

const Room kScene1070 = {kGallery, 1624, 880, 22, "RESOURCE.A07", 0, 1, 3, kGalleryScene};

void Scene1070::enter(RunawayEngine &vm, uint entrance) const {
	const bool bell = entrance == kAfterBell;
	byte *flags = vm._state.flags;
	switch (vm._state.room) {
	case kChapel:
		vm.enter(kGallery, Common::Point(1333, 680), 5);
		vm.walkTo(1044, 749, 5);
		if (bell) {
			vm.playEffect(86);
			vm.animate(20);
			vm.say(0, 10);
		}
		break;
	case kWorkshop:
		vm.enter(kGallery, Common::Point(193, 704), 3);
		vm.walkTo(313, 723, 3);
		break;
	case kCrack:
		vm.enter(kGallery, Common::Point(320, 724), 7);
		break;
	default:
		vm.enter(kGallery, Common::Point(901, 633), 5);
		vm.animate(12);
		vm.walkTo(840, 658, 5);
		if (!flags[kVisitedGallery])
			vm.say(0, 0);
		break;
	}
	flags[kVisitedGallery] = 1;
}

void Scene1070::updateCamera(RunawayEngine &vm, bool) const {
	const int x = vm._state.position.x;
	vm.setCameraX(((x - 100) * 344 + 712) / 1424);
	vm._camera.y = CLIP(((vm._state.position.y - 70) * 160 + 362) / 725, 0, 160);
}

void Scene1070::draw(RunawayEngine &vm) const {
	const byte zone = vm.walkZone();
	if (vm._state.flags[kRangBell])
		vm.drawAnimation(18, 0);
	vm.drawAnimation(4, (vm._time / 60) % 48);
	if (vm._animation == 15)
		vm.drawAnimation(14, CLIP<int>(vm._frame, 6, 13));
	else if (zone != 5 || vm._animation == 7)
		vm.drawAnimation(7, vm._animation == 7 ? vm._frame : 0);

	if (vm._animation == 20) {
		vm.drawAnimation(20, vm._frame);
		vm.drawPlayer();
	} else if (vm._animation != 7) {
		vm.drawActor();
	}
	if (zone == 5 && vm._animation != 7 && vm._animation != 15)
		vm.drawAnimation(7, 0);
	if (zone == 1 || zone == 2 || zone == 6 || zone == 7)
		vm.drawAnimation(8, 0, true);
	if (vm._animation == 20)
		vm.drawAnimation(21, 0, true);
	vm.drawAnimation(9, 0, true);
	const int offset = (344 - vm._camera.x) / 2;
	vm.drawAnimation(5, 0, false, offset);
	vm.drawAnimation(6, 0, false, offset);
}

float Scene1070::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = -0.055559f * pos.x + 1.507713f * pos.y - 528.82846f;
	return CLIP(scale, 100.0f, 1000.0f) / 1000;
}

bool Scene1070::adjustWalkTarget(RunawayEngine &, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 386, 1238);
	return true;
}

byte Scene1070::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 3 && flags[kRangBell])
		return 4;
	if (spot == 8 && flags[kSearchedStorage])
		return 9;
	return spot;
}

uint Scene1070::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	if (spot == 4 && !vm._state.flags[kSeenCrack] && !vm._state.flags[kVisitedWorkshop])
		return 3;
	return spot;
}

void Scene1070::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 3 && item == kCryptKey) { // Unlock the door with the crypt key.
			vm.say(29, flags[kTriedDoorKey] ? 1 + vm._random.getRandomBit() : 0);
			if (!flags[kTriedDoorKey])
				vm.say(29, 1);
			flags[kTriedDoorKey] = 1;
		} else if (spot == 5 && item == kCarKey) { // Open the hearse with the car key.
			vm.say(31, 0);
		} else if (spot == 6 && item == kWoodenBox) { // Fill the wooden box at the fountain.
			vm.say(21, 0);
		} else if (spot == 6 && item == kUrn) { // Fill the urn at the fountain.
			if (flags[kUrnState] != 1) {
				static const byte variants[] = {0, 3, 2, 1};
				vm.say(22, variants[flags[kUrnState]]);
				return;
			}
			vm.say(22, 3);
			vm.walkTo(466, 546, 1);
			vm.animate(17, 0, 32, 16);
			flags[kUrnState] = 2;
			vm.playMovie("DATAVA00.000", 197, vm.lineId(22, 4), 95, 144);
			vm.animate(17, 4, 0, 16);
		} else if (spot == 6 && item == kGlove) { // Fill or empty the glove at the fountain.
			if (flags[kGloveState]) {
				vm.say(23, 2);
				return;
			}
			vm.say(23, 0);
			vm.walkTo(466, 546, 1);
			vm.animate(17, 36, 65, 16);
			flags[kGloveState] = 1;
			vm.removeItem(kGlove);
			vm.take(kGlove, vm.lineId(23, 1));
			vm.animate(17, 4, 0, 16);
		} else if (spot == 6) { // Wet another item in the fountain.
			vm.say(24, 0);
		} else if (spot == 7) { // Strike the bell with an item.
			if (item == kGlove || item == kManual || item == kRibbon || item == kStrap || item == kOtherStrap) {
				// Ring the bell with a soft item.
				if (vm._random.getRandomNumber(4) < 3)
					vm.say(28, 0);
				else
					vm.say(27, 1);
			} else if (item == kCarKey || item == kPhoto || item == kSunglasses || item == kLongGrinder) {
				// Try the car key, photo, sunglasses or extended saw.
				vm.refuse();
			} else {
				const uint roll = vm._random.getRandomNumber(6);
				vm.say(27, roll < 2 ? 1 : roll < 4 ? 2 : 0);
			}
		} else if (spot == 3) { // Throw an item at the door.
			vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		} else if (spot == 1 || spot == 2 || spot == 4 || spot == 5 || spot == 8 || spot == 9) {
			// Leave an item by the stairs, hearse or an entrance.
			vm.speak(17000);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Look or go up the stairs.
		if (look)
			vm.repeatLine(kSeenGalleryStairs, 2, 2);
		else {
			vm.walkTo(901, 633, 1);
			vm.animate(13);
			vm.enter(kCemeteryPath);
		}
		break;
	case 2: // Look at or enter the chapel.
		if (look)
			vm.repeatLine(kSeenChapel, 4, 3);
		else {
			vm.walkTo(1333, 680, 1);
			vm.enter(kChapel);
		}
		break;
	case 3: // Inspect or open the door.
		vm.walkTo(320, 724, 7);
		if (look) {
			vm.enter(kCrack);
		} else if (flags[kTriedWorkshop] && vm._random.getRandomBit()) {
			vm.say(6, 3);
		} else {
			if (!flags[kTriedWorkshop])
				vm.say(6, 0);
			vm.animate(11, 0, -1, 10);
			vm.say(6, flags[kTriedWorkshop] ? 2 : 1);
			flags[kTriedWorkshop] = 1;
		}
		break;
	case 4: // Look into or enter the workshop.
		if (look) {
			vm.say(8, !flags[kVisitedWorkshop] ? (flags[kSeenCrack] ? 1 : 3) : flags[kLuanneLeft] ? 2 : 0);
		} else {
			vm.walkTo(193, 704, 7);
			vm.enter(kWorkshop);
		}
		break;
	case 5: // Inspect the hearse or search its trunk.
		if (look) {
			vm.say(9, 1 + vm._random.getRandomBit());
		} else if (flags[kTookHearseStrap] && vm._random.getRandomBit()) {
			vm.say(10, flags[kCheckedHearse] ? 7 : 5);
			flags[kCheckedHearse] = 1;
		} else {
			vm.walkTo(702, 591, 1);
			if (!flags[kTookHearseStrap])
				vm.say(9, 0);
			vm.animate(15, 0, 13);
			vm._animation = 15;
			vm._frame = 13;
			if (!flags[kTookHearseStrap]) {
				vm.say(10, 1);
				vm.say(10, flags[kAtlasPropped] ? 3 : 2);
				vm.animate(15, 32, 37);
				vm.take(kStrap, vm.lineId(10, 4));
				flags[kTookHearseStrap] = 1;
				vm.animate(15, 34, 32);
			} else {
				vm.say(10, 6);
				flags[kCheckedHearse] = 1;
			}
			vm.animate(15, 13, 0);
		}
		break;
	case 6: // Inspect the fountain or collect water.
		if (look)
			vm.say(11, vm._random.getRandomNumber(flags[kUrnState] >= 2 || flags[kGloveState] ? 2 : 1));
		else
			vm.repeatLine(kSeenFountain, 12, 3);
		break;
	case 7: // Inspect or ring the bell.
		if (look) {
			const uint variant = vm._random.getRandomNumber(2);
			vm.say(13, variant == 2 && flags[kRangBell] ? 3 : variant);
		} else {
			vm.say(14, (flags[kRangBell] ? 2 : 0) + vm._random.getRandomBit());
		}
		break;
	case 8: // Inspect or search the storage room.
	case 9: // Inspect or search the storage room again.
		if (look) {
			vm.say(15, flags[kSearchedStorage] ? vm._random.getRandomNumber(2) : 0);
		} else if (!flags[kSearchedStorage]) {
			vm.walkTo(839, 538, 3);
			vm.say(16, 1);
			vm.playEffect(80);
			vm.animate(7, 0, 15);
			vm.playEffect(81);
			vm._animation = 7;
			vm._frame = 15;
			vm.say(16, 2);
			vm.playEffect(82);
			vm.animate(7, 16, 72);
			vm._animation = 7;
			vm._frame = 72;
			vm.say(16, 3);
			vm.playEffect(83);
			vm.animate(7, 73);
			vm.playEffect(81);
			vm.walkTo(612, 568, 5);
			vm.say(16, 4);
			flags[kSearchedStorage] = 1;
		} else if (flags[kSearchedStorage] == 2 && vm._random.getRandomBit()) {
			vm.say(16, 8);
		} else {
			if (flags[kSearchedStorage] == 2)
				vm.say(16, 7);
			vm.walkTo(839, 538, 3);
			vm.say(16, 5);
			vm.walkTo(612, 568, 5);
			vm.say(16, 6);
			flags[kSearchedStorage] = 2;
		}
		break;
	}
}

Verb Scene1070::defaultVerb(const RunawayEngine &, byte spot) const {
	return spot == 1 || spot == 2 || spot == 4 || spot == 8 ? kGo : kLook;
}

Verb Scene1070::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && (spot == 7 || spot == 9))
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

ActionCaption Scene1070::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (spot == 5 && verb == kUse && flags[kTookHearseStrap])
		return ActionCaption(9, verb);
	if (spot == 4 && hotspotLabel(vm, spot) == 4 && verb == kLook)
		return ActionCaption(20, verb);
	if (spot == 4 && hotspotLabel(vm, spot) == 3 && verb == kGo)
		return ActionCaption(21, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1070::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	uint target = spot;
	uint action = item;
	if ((spot == 3 && item == kCryptKey) || (spot == 5 && item == kCarKey))
		return RunawayScene::itemCaption(vm, spot, item);
	if (spot == 6) {
		if (item == kGlove && flags[kGloveState])
			target = 10;
		else if (item == kUrn && flags[kUrnState] == 2)
			target = 9;
		else if (item == kUrn)
			target = 15;
		else if (item == kGlove || item == kWoodenBox)
			return RunawayScene::itemCaption(vm, spot, item);
		else
			target = 11;
	} else if (spot == 7) {
		if (item == kCarKey || item == kPhoto || item == kSunglasses || item == kLongGrinder)
			return RunawayScene::itemCaption(vm, spot, item);
		target = 13;
	} else if (spot == 3) {
		target = 16;
	} else if (spot == 4 && flags[kRangBell] && !flags[kVisitedWorkshop] && !flags[kSeenCrack]) {
		target = 14;
	} else {
		target = 12;
	}
	action = 20;
	return vm._strings.caption(3, roomNumber(kGallery), target, action);
}

void Scene1070::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 40, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 75, true);
}

void Scene1070::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse) {
		if (chunk == 15 && frame == 6)
			vm.playEffect(81);
		return;
	}

	if (chunk == 7 && frame == 3)
		vm._audio.play(vm.soundBank(), 84, Audio::Mixer::kSFXSoundType, vm._footstep, 204);
	static const AnimationCue cues[] = {
		{11, 6, 85}, {11, 11, 85}, {11, 17, 85},
		{12, 7, 0}, {12, 12, 0}, {12, 18, 0}, {12, 22, 0},
		{13, 5, 0}, {13, 11, 0}, {13, 16, 0},
		{15, 5, 80}, {17, 12, 87}, {17, 46, 88}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
