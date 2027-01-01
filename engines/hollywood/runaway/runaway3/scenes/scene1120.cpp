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

class Scene1120 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 4 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 6 : 2; }
	uint exitCaption(byte spot) const override { return spot == 1 || spot == 4 ? 1 : 0; }
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
};

static const Scene1120 kCrackScene;

const Room kScene1120 = {kCrack, 1280, 720, 3, "RESOURCE.A12", 0, 1, 0, kCrackScene};

void Scene1120::enter(RunawayEngine &vm, uint) const {
	vm.enter(kCrack, Common::Point(), 0);
}

uint Scene1120::hotspotLabel(const RunawayEngine &, byte spot) const {
	if (spot == 4)
		return 1;
	return spot;
}

void Scene1120::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	if (spot == 1 || spot == 4) { // Return to the service cul-de-sac.
		vm.enter(kGallery);
	} else if (item && spot == 2) { // Throw an item through the crack.
		vm.say(5, vm._random.getRandomBit());
	} else if (item) { // Use an item on the note.
		vm.refuse();
	} else if (verb != kLook) {
		if (spot == 2) // Reach through the crack.
			vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		else // Try to take the note.
			vm.speak(10000 + vm._random.getRandomBit() * 10);
	} else if (spot == 2) { // Look through the crack.
		const uint roll = vm._random.getRandomNumber(99);
		const uint variant = vm.chapter1Variant(kSeenCrack, 3, roll < 35 ? 0 : roll < 70 ? 1 : 2);
		vm.playMovie("DATAVA04.000", 53, vm.lineId(2, variant), 30, 61);
	} else { // Read the note.
		vm.playMovie("DATAVA04.000", 1, vm.lineId(4, flags[kReadNote] && vm._random.getRandomNumber(99) >= 40), 25, 51);
		flags[kReadNote] = 1;
	}
}

Verb Scene1120::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (spot == 1 || spot == 4)
		return kGo;
	return RunawayScene::nextVerb(vm, spot, verb);
}

ItemCaption Scene1120::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	uint action = item;
	if (spot == 2)
		action = 1;
	return vm._strings.caption(3, roomNumber(kCrack), spot, action);
}

void Scene1120::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 40, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 40, true);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
