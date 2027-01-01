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

class Scene6110 final : public RunawayScene {
public:
	uint backgroundChunk(const RunawayEngine &vm, uint chunk) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 6 : spot == 4 ? 3 : 0; }
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	int musicTrack(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void panToBennettRoof(RunawayEngine &vm, bool up);
};

static const Scene6110 kRooftopScene;

const Room kScene6110 = {kRooftop, 1380, 1200, 11, "RESOURCE.D11", 0, 1, 3, kRooftopScene};

uint Scene6110::backgroundChunk(const RunawayEngine &vm, uint chunk) const {
	return vm._state.flags[kChapter6Phase] >= 2 ? 8 : chunk;
}

void Scene6110::enter(RunawayEngine &vm, uint) const {
	byte *flags = vm._state.flags;
	vm.enter(kRooftop, Common::Point(0, 923), 2);
	vm.setCameraX(100);
	vm.animate(5, 0, 18);
	if (flags[kBullRoof] == 1) {
		flags[kBullRoof] = 2;
		vm.walkTo(490, 885, 3);
		vm.say(0, 10);
		vm._state.facing = 4;
		vm.say(0, 11);
	} else {
		vm.walkTo(203, 903, 3);
		if (!flags[kVisitedRoof])
			vm.say(0, 0);
	}
	flags[kVisitedRoof] = 1;
}

void Scene6110::draw(RunawayEngine &vm) const {
	if (vm._animation == 7) {
		vm.drawAnimation(7, vm._state.flags[kChapter6Phase] >= 2 ? 1 : 0);
		return;
	}
	vm.drawAnimation(5, vm._animation == 5 ? vm._frame : vm._animation == 10 ? 0 : 18);
	if (vm._animation != 5)
		vm.drawActor();
	vm.drawAnimation(4, (vm._time / RunawayEngine::kFrameTime) % 24);
	vm.drawAnimation(6, 0, true);
}

float Scene6110::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.x < 528)
		scale = -0.036364f * pos.x + 459.2f;
	else if (pos.x < 703)
		scale = -0.028571f * pos.x + 455.086f;
	else if (pos.x < 802)
		scale = -0.050505f * pos.x + 470.505f;
	else
		scale = -0.039526f * pos.x + 461.7f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene6110::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (vm._state.flags[kChapter6Phase] == 1) {
		if (spot >= 9)
			return 2;
		if (spot == 3 || spot == 4)
			return 0;
	} else {
		if (spot == 9)
			return 0;
		if (spot == 2 || spot == 10)
			return 3;
		if (spot == 11)
			return 4;
	}
	return spot;
}

uint Scene6110::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	return spot == 6 && vm._state.flags[kChapter6Phase] >= 2 ? 15 : spot;
}

void Scene6110::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	const bool damaged = flags[kChapter6Phase] >= 2;
	if (item) {
		if (spot == 2 && item == kBlowtorch && flags[kStruckSign]) { // Unweld the damaged joint to reach Gina.
			vm.removeItem(kAlleyFunnel);
			vm.say(6, 0);
			vm.walkTo(846, 851, 3);
			vm.say(6, 1);
			vm.animate(9, 0, 19);
			vm.playMovie("DATAVD07.000");
			if (!vm.running())
				return;
			flags[kChapter6Phase] = 2;
			if (!vm.loadBackground(kScene6110, 8)) {
				vm.fail("Cannot load the damaged Golden Chicken sign");
				return;
			}
			vm._state.position = Common::Point(815, 810);
			vm._state.facing = 0;
			vm._walk.reset(vm._state.position);
			vm.say(6, 10);
			vm.walkTo(0, 923);
			vm.animate(5, 18, 0);
			vm._animation = 5;
			vm._frame = 0;
			vm.say(6, 13);
			vm.say(6, 11);
			vm.animate(10, 0, 11);
			vm.playMovie("DATAVD18.000");
			if (vm.running())
				vm.enter(kIroningRoom, 7013);
		} else if (item == kAlleyFunnel || item == kPlan || item == kTray) { // Use the funnel, plan or tray on the roof.
			vm.rejectChapter6Item(item);
		} else if (spot == 1) { // Put an item in the lift.
			vm.rejectPlacement(true);
		} else if (spot == 2 && item == kBlowtorch) { // Try the blowtorch before discovering the broken joint.
			vm.speak(1019000 + 10 * vm._random.getRandomBit());
		} else if (spot == 3 && item == kBlowtorch) { // Unweld the chicken's remaining foot.
			vm.say(13, 0);
		} else if (spot == 3 && item == kBriefcase) { // Use the briefcase as a crutch for the chicken.
			vm.say(15, 0);
		} else if ((spot == 2 || spot == 3) && item == kTrophy) { // Compare the trophy with the sign.
			vm.say(16, 0);
		} else if ((spot == 2 || spot == 3) && (item == kGasMask || item == kSuit)) {
			// Put the gas mask or suit on the chicken.
			vm.say(10, 0);
		} else if (spot == 4 && item == kBlowtorch) { // Finish welding the chicken's foot by the slide.
			vm.speak(1013020);
		} else if (spot == 5) { // Throw an item onto Bennett's terrace.
			if (item == kIronHook) // Use the hook to reach the terrace mid-jump.
				vm.say(23, 2);
			else
				vm.rejectThrow();
		} else if (spot >= 6) { // Put an item through a window.
			if (item == kIronHook) // Catch a window with the hook mid-jump.
				vm.say(32, 0);
			else
				vm.rejectPlacement(true);
		} else if (item == kSpray || item == kRubble || item == kBills || item == kTenMillion || item == kHammer || item == kIronHook) {
			// Use a tool on the sign or slide, or bribe the chicken.
			vm.rejectChapter6Item(item);
		} else if (spot == 4) { // Throw an item down the slide.
			if (vm._random.getRandomNumber(29) < 14)
				vm.speak(1017000);
			else
				vm.inventoryLine(60, 3);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Inspect the lift or ride down to the alley.
		if (look) {
			if (vm._random.getRandomBit())
				vm.say(2, 0);
			else
				vm.inventoryLine(40, 0);
		} else {
			vm.walkTo(0, 923, 6);
			vm.animate(5, 18, 0);
			vm.enter(kLadder);
		}
		break;
	case 2: // Inspect the Gold Chicken sign or pray to it.
	case 3: // Inspect the damaged sign or pray to the limping chicken.
		if (!look) {
			if (vm._random.getRandomNumber(9) < 6) {
				if (!flags[kAskedHunger]) {
					vm.say(4, 1);
					vm.say(5, 0);
				} else if (!damaged) {
					vm.say(4, 3);
				} else if (flags[kChapter6Phase] == 3) {
					vm.say(5, 4);
					vm.say(4, 2);
				} else {
					vm.say(5, !flags[kTakenBills] ? 1 : flags[kCaseContents] < 2 && !vm.hasItem(kTenMillion) ? 2 : 3);
				}
			} else {
				const uint variant = 5 + vm._random.getRandomBit();
				vm.say(5, variant);
				if (variant == 6)
					vm.say(5, 7);
			}
		} else if (!flags[kStruckSign]) {
			vm.say(4, 0);
			flags[kStruckSign] = 1;
			vm.playMovie("DATAVD16.000");
			vm.say(4, flags[kAskedHunger] ? 3 : 1);
			if (!flags[kAskedHunger])
				vm.say(4, 2);
		} else {
			const Common::Point camera = vm._camera;
			vm._camera = Common::Point();
			vm._animation = 7;
			if (damaged) {
				vm.say(11, vm._random.getRandomBit());
			} else {
				byte &seen = flags[kSeenBrokenJoint];
				vm.say(4, 4 + (seen < 2 ? seen : vm._random.getRandomBit()));
				if (seen < 2)
					++seen;
			}
			vm._animation = -1;
			vm._camera = camera;
		}
		break;
	case 4: // Inspect or climb the suicide slide.
		if (look) {
			vm.say(18, vm._random.getRandomBit());
		} else {
			if (!flags[kTriedSlide] || vm._random.getRandomNumber(9) < 4) {
				vm.say(19, 0);
				vm._state.facing = 4;
				vm.say(19, 1);
			} else {
				vm.say(19, 1 + vm._random.getRandomBit());
			}
			flags[kTriedSlide] = 1;
		}
		break;
	case 5: // Look or jump across to Bennett's terrace.
		vm._state.facing = 0;
		if (look) {
			panToBennettRoof(vm, true);
			if (!damaged && (!flags[kSeenBennettRoof] || vm._random.getRandomBit())) {
				vm.say(22, 0);
				vm.say(22, 1);
			} else {
				vm.say(22, damaged ? 2 + vm._random.getRandomBit() : 2);
			}
			flags[kSeenBennettRoof] = 1;
			panToBennettRoof(vm, false);
		} else {
			const uint roll = flags[kTriedBennettRoof] ? vm._random.getRandomNumber(64) : 0;
			vm.say(23, damaged || roll >= 40 ? 2 : roll >= 25 ? 1 : 0);
			flags[kTriedBennettRoof] = 1;
		}
		break;
	case 6: // Inspect, close or climb to Gina's window.
	case 7: // Inspect, close or climb to the middle window.
	case 8: // Inspect, close or climb to the left window.
		vm.walkTo(spot == 6 ? 815 : spot == 7 ? 590 : 365, spot == 6 ? 810 : spot == 7 ? 827 : 849, 0);
		if (look) {
			if (!damaged) {
				vm.say(26, vm._random.getRandomNumber(5));
			} else if (!vm._random.getRandomNumber(3)) {
				vm.say(28, 0);
			} else if (spot == 6) {
				// The original always picks variant zero for Gina's window.
				const bool knowsTrap = flags[kAskedGinaTrap] || flags[kCaseContents] == 3;
				vm.say(26, vm._restoredContent ? 6 + (knowsTrap && vm._random.getRandomBit()) : 0);
			} else {
				vm.say(26, vm._random.getRandomBit() ? vm._random.getRandomNumber(2) : 4 + vm._random.getRandomBit());
			}
		} else {
			byte &attempt = flags[spot == 6 ? kTriedGinaWindow : kTriedRoofWindow];
			if (attempt == 2 && vm._random.getRandomBit())
				vm.speak(1012000 + 10 * vm._random.getRandomNumber(3));
			else if (attempt == 2 && spot == 6)
				vm.say(27, 1 + vm._random.getRandomBit());
			else
				vm.say(27, attempt ? attempt : damaged && spot == 6 ? 0 : 3);
			if (attempt < 2)
				++attempt;
		}
		break;
	}
}

Verb Scene6110::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && (spot == 4 || spot == 5))
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

ActionCaption Scene6110::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse) {
		if (spot == 2 || spot == 3)
			id = 20;
		if (spot == 6) {
			id = flags[kChapter6Phase] >= 2 ? 25 : 24;
			if (flags[kTriedGinaWindow])
				id = 25 + flags[kTriedGinaWindow];
		}
		if (spot == 7 || spot == 8)
			id = 21 + flags[kTriedRoofWindow];
	}
	return ActionCaption(id, verb);
}

ItemCaption Scene6110::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const uint room = roomNumber(kRooftop);
	const Common::U32String custom = vm._strings.caption(3, room, spot, item);
	if (!custom.empty())
		return custom;

	if (item == kAlleyFunnel || item == kPlan || item == kTray)
		return Common::U32String();
	if (spot >= 6)
		return vm._strings.caption(3, room, 20, item == kIronHook ? 27 : 28);
	if (spot == 5)
		return vm._strings.caption(3, room, 20, item == kIronHook ? 36 : 35);
	if (spot == 1 || (spot == 4 && item != kSpray && item != kRubble))
		return vm._strings.caption(3, room, spot, 20);
	switch (item) {
	case kGasMask: // Put the gas mask on the chicken.
	case kSuit: // Put the suit on the chicken.
		return vm._strings.caption(3, room, 20, 26);
	case kSpray: // Paint the target silver.
		return vm._strings.caption(3, room, 20, 30);
	case kRubble: // Smash the target with the rubble.
		return vm._strings.caption(3, room, 20, 31);
	case kBills: // Bribe the chicken with the bills.
	case kTenMillion: // Bribe the chicken with ten million dollars.
		return vm._strings.caption(3, room, 20, 32);
	case kHammer: // Hit the chicken with the hammer.
		return vm._strings.caption(3, room, 20, 33);
	case kIronHook: // Prick the chicken with the hook.
		return vm._strings.caption(3, room, 20, 34);
	default: break;
	}
	return Common::U32String();
}

void Scene6110::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 0, Audio::Mixer::kSFXSoundType, vm._ambience[0], 128, true);
	vm._audio.play(vm.soundBank(), 1, Audio::Mixer::kSFXSoundType, vm._ambience[1], 128, true);
}

int Scene6110::musicTrack(RunawayEngine &vm) const {
	return 11 + vm._random.getRandomBit();
}

void Scene6110::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse && chunk == 5) {
		if (frame == 18 || frame == 16 || frame == 12)
			vm.playEffect(frame == 18 ? 67 : frame == 16 ? 68 : 69);
	}
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{5, 14, 70}, {9, 15, 0}, {9, 19, 0},
		{10, 1, 0}, {10, 5, 0}, {10, 8, 71}, {10, 11, 72}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene6110::panToBennettRoof(RunawayEngine &vm, bool up) {
	const int bottom = kScene6110.height - RunawayEngine::kHeight;
	const int target = up ? 0 : bottom;
	uint32 start = vm._system->getMillis();
	while (vm.running() && vm._camera.y != target) {
		const uint32 now = vm._system->getMillis();
		while (now - start >= 10 && vm._camera.y != target) {
			// The upward pan slows down over the last 150 pixels.
			if (up) {
				static const int thresholds[] = {11, 31, 61, 101, 150};
				int step = 1;
				for (int y : thresholds) {
					if (vm._camera.y >= y)
						++step;
				}
				vm._camera.y -= step;
			} else {
				vm._camera.y = MIN<int>(vm._camera.y + 8, bottom);
			}
			start += 10;
		}
		if (vm.poll(false))
			break;
		vm.tick();
	}
	vm._camera.y = target;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
