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

class Scene2050 final : public RunawayScene {
public:
	uint maskHeight(uint) const override { return 820; }
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 2 ? 6 : 0; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;
};

static const Scene2050 kIncineratorScene;

const Room kScene2050 = {kIncinerator, 1280, 720, 20, "RESOURCE.B05", 0, 1, 3, kIncineratorScene};

void Scene2050::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kFromDucts) {
		vm.enter(kIncinerator, Common::Point(1260, 760), 7);
		vm.animate(12);
		vm.walkTo(918, 638, 7);
	} else {
		vm.enter(kIncinerator, Common::Point(447, 625), 3);
		vm.walkTo(455, 634, 3);
	}
}

void Scene2050::draw(RunawayEngine &vm) const {
	vm.drawAnimation(8, (vm._time / RunawayEngine::kChapter2FrameTime) % 94);
	vm.drawAnimation(9, (vm._time / RunawayEngine::kChapter2FrameTime) % 94);
	if (vm._animation == 14)
		vm.drawAnimation(14, vm._frame + (vm._speaking && vm._frame == 67 ? vm.mouthFrame() : 0));
	else if (vm._animation >= 0 || vm._state.position.y)
		vm.drawActor();
	vm.drawAnimation(4, 0, true);
}

float Scene2050::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = -0.09893f * pos.x + 0.63116f * pos.y - 32.146f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

uint Scene2050::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	return spot == 2 ? 10 + vm._state.flags[kSeenMorgueDoor] : spot;
}

void Scene2050::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 1) { // Put an item in the duct entrance.
			const uint roll = vm._random.getRandomNumber(3);
			if (roll < 3)
				vm.inventoryLine(77, 2 + roll);
			else
				vm.speak(1017000);
		} else if (spot == 4 && item == kBowl && !flags[kBowlState]) { // Put the empty bowl in the incinerator.
			vm.speak(1019000 + 10 * vm._random.getRandomBit());
		} else if (spot == 4 && item == kBowl && flags[kBowlState] == 2) { // Reheat the bowl after waxing Kurgan.
			vm.speak(1014000 + 10 * vm._random.getRandomBit());
		} else if (spot == 4 && item == kBowl) { // Melt the candle wax and apply it to Kurgan.
			vm.say(9, 0);
			vm.walkTo(907, 570, 7);
			vm.say(9, 1);
			vm.animate(18, 0, 24, 19);
			vm.animate(18, 59, 164, 19);
			vm.enter(kKurgan, Common::Point(573, 745), 0);
			vm.animate(13, 45, 54);
			flags[kBowlState] = 2;
			vm.showKurgan(3);
			vm.animate(13, 55, 75);
			vm._state.facing = 4;
			vm.say(0, 0);
			vm.checkKurgan();
		} else if (spot == 4 && item == kForceps) { // Retrieve the bowl with the forceps.
			// The unused reply refers to removing the bowl of melted wax.
			if (vm._restoredContent && flags[kBowlState] == 1)
				vm.say(21, 0);
			else
				vm.speak(1011000 + 10 * vm._random.getRandomNumber(3));
		} else if (vm._restoredContent && spot == 4) { // Put another item in the incinerator.
			vm.say(15, 0);
		} else if (vm._restoredContent && spot == 6) { // Send an item on the cargo lift.
			vm.say(17, 0);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Inspect or enter the main air duct.
		if (look) {
			vm.say(2, 0);
		} else {
			vm.walkTo(1260, 760, 3);
			vm.animate(13);
			vm.enter(kDucts, 2);
		}
		break;
	case 2: // Inspect or enter Kurgan's private mortuary.
		if (look) {
			vm.say(3, flags[kSeenMorgueDoor]);
			flags[kSeenMorgueDoor] ^= 1;
		} else {
			vm.walkTo(451, 629, 7);
			vm.enter(kKurgan);
		}
		break;
	case 4: // Inspect the incinerator or open its door.
		if (!look) {
			vm.walkTo(907, 570, 7);
			vm.animate(18, 0, 24, 19);
			vm.animate(18, 25, 56, 19, vm.lineId(6, 0));
		} else if (flags[kBowlState] == 2) {
			vm.say(5, 2);
		} else {
			vm.repeatLine(kSeenIncinerator, 5, 2);
		}
		break;
	case 5: // Inspect or try the door.
		vm.say(look ? 10 : 11, vm._random.getRandomNumber(2));
		break;
	case 6: // Inspect or use the cargo lift.
		if (look) {
			byte &seen = flags[kSeenFreightLift];
			const uint roll = vm._random.getRandomNumber(99);
			const uint first = seen < 2 ? 2 * seen : roll < 60 ? 0 : 2;
			vm.say(12, first);
			if (seen < 2 || (roll >= 40 && roll < 60) || roll >= 90)
				vm.say(12, first + 1);
			if (seen < 2)
				++seen;
		} else {
			vm.say(13, vm._random.getRandomBit());
		}
		break;
	default:
		vm.refuse();
		break;
	}
}

ActionCaption Scene2050::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (spot == 2)
		id = 10 + flags[kSeenMorgueDoor];
	return ActionCaption(id, verb);
}

ItemCaption Scene2050::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	if (spot == 1)
		custom = vm._strings.caption(3, roomNumber(kIncinerator), 1, 27);
	return custom;
}

void Scene2050::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 2, Audio::Mixer::kSFXSoundType, vm._ambience[0], 95, true);
}

void Scene2050::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{14, 5, 0}, {14, 11, 0}, {14, 30, 0},
		{14, 41, 0}, {14, 100, 0}, {14, 107, 0},
		{14, 114, 0}, {14, 120, 0}, {14, 127, 0},
		{14, 133, 0}, {14, 138, 0}, {14, 145, 0},
		{14, 151, 0}, {15, 1, 0}, {15, 5, 0},
		{15, 8, 0}, {15, 11, 0}, {16, 1, 0}, {16, 5, 0},
		{18, 8, 145}, {18, 49, 146}, {18, 69, 0}, {18, 70, 148},
		{18, 74, 0}, {18, 80, 146}, {18, 87, 147}, {18, 134, 145},
		{18, 147, 0}, {18, 163, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
