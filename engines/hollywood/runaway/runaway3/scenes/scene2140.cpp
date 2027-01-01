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

class Scene2140 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 2 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 6 : 2; }
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	int musicTrack(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void lookAtCable(RunawayEngine &vm);
};

static const Scene2140 kGrilleScene;

const Room kScene2140 = {kGrille, 1280, 720, 7, "RESOURCE.B14", 0, 1, 3, kGrilleScene};

void Scene2140::enter(RunawayEngine &vm, uint) const {
	vm.enter(kGrille, Common::Point(1111, 635), 5);
	vm.animate(4, 0, 12);
	if (!vm._state.flags[kBentBars]) {
		vm._state.flags[kBentBars] = 1;
		vm.walkTo(268, 500, 7);
		// Brian can see the grounds once the camera pulls back from the tower.
		vm.playNarratedMovie("DATAVB14.000", 121, 0, 0);
	}
}

void Scene2140::draw(RunawayEngine &vm) const {
	vm.drawActor();
	vm.drawAnimation(5, 0, true);
}

float Scene2140::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 2.1771f * pos.y + 0.019f * pos.x - 403.57f;
	return CLIP(scale, 160.0f, 1000.0f) / 1000;
}

void Scene2140::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (spot == 3 && item == kForceps) { // Ride the cable down with the forceps.
		if (flags[kRiggedCable])
			vm.say(8, 3);
		else if (!flags[kSeenCable])
			lookAtCable(vm);
		else
			vm.say(9, 1);
		vm.walkInView(vm._state.position, 4);
		vm.playMovie("DATAVB26.000");
		if (flags[kRiggedCable])
			return;
		flags[kRiggedCable] = 1;
		vm.checkKurgan();
		if (flags[kHospitalPhase] == kPlanningEscape)
			vm.say(9, 2);
	} else if (spot == 3 && item == kMachete) { // Cut the cable with the machete.
		vm.speak(1021000);
	} else if (item && spot <= 2 && item != kKey) { // Throw an item down the duct.
		vm.speak(vm._random.getRandomBit() ? 1017000 : 1011000 + 10 * vm._random.getRandomNumber(3));
	} else if (item) { // Try the key on a duct or another item on the cable.
		vm.refuse();
	} else if (spot == 1) { // Inspect or move the grating.
		if (look)
			vm.say(4, vm._random.getRandomBit());
		else if (vm._random.getRandomBit())
			vm.say(5, 0);
		else
			vm.speak(1012000 + 10 * vm._random.getRandomNumber(3));
	} else if (spot == 2) { // Look or climb down into the ducts.
		if (look) {
			vm.say(2, vm._random.getRandomBit());
		} else {
			vm.walkTo(1111, 635, 1);
			vm.animate(4, 14, 33);
			vm.enter(kKurgan, kFromLadder);
		}
	} else if (look) { // Inspect the cable.
		lookAtCable(vm);
	} else if (flags[kRiggedCable]) { // Try riding the cable again.
		vm.say(8, 3);
		// The Spanish release lacks the follow-up requested by the game.
		if (vm._audio.findLine(vm.lineId(8, 4)) >= 0)
			vm.say(8, 4);
	} else { // Try to slide down the cable unaided.
		const bool first = !flags[kSeenCable];
		if (first) {
			lookAtCable(vm);
			vm.walkInView(vm._state.position, 4);
		}
		vm.say(8, 0);
		vm.say(8, first ? 1 : 2);
	}
}

ItemCaption Scene2140::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	return custom.empty() ? vm._strings.caption(3, roomNumber(kGrille), spot, 30) : custom;
}

void Scene2140::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 18, Audio::Mixer::kSFXSoundType, vm._ambience[0], RunawayEngine::kTreatmentVolume, true);
}

int Scene2140::musicTrack(RunawayEngine &vm) const {
	return 28 + vm._random.getRandomBit();
}

void Scene2140::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{4, 1, 0}, {4, 7, 0}, {4, 12, 0}, {4, 20, 0},
		{4, 27, 0}, {4, 33, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene2140::lookAtCable(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (!flags[kSeenCable])
		vm.say(7, 0);
	vm.walkTo(1007, 253, 7);
	vm.animate(6);
	if (flags[kRiggedCable])
		vm.say(7, vm._random.getRandomNumber(3) ? 4 : 3);
	// Brian starts on frame 20. Hold the billboard at frame 120 until he finishes.
	vm.playMovie("DATAVB07.000", 1, vm.lineId(7, 1), 119, 119, 19);
	if (!flags[kRiggedCable])
		vm.say(7, flags[kSeenCable] ? 3 : 2);
	flags[kSeenCable] = 1;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
