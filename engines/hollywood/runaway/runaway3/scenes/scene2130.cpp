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

class Scene2130 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 4 ? kGo : kLook; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 6 : 2; }
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;
};

static const Scene2130 kBarsScene;

const Room kScene2130 = {kBars, 1280, 720, 6, "RESOURCE.B13", 0, 1, 0, kBarsScene};

void Scene2130::enter(RunawayEngine &vm, uint) const {
	vm.enter(kBars, Common::Point(), 0);
}

void Scene2130::draw(RunawayEngine &vm) const {
	const uint frame = vm._animation == 4 ? vm._frame : 12 + (vm._speaking && !vm._npc ? vm.mouthFrame() : 0);
	vm.drawAnimation(4, frame);
	if (vm._animation == 4 && vm._frame >= 82 && vm._frame <= 119)
		vm.drawAnimation(5, vm._frame);
	else if (vm._state.flags[kAttachedShackles])
		vm.drawAnimation(5, 119);
}

byte Scene2130::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 3 && !vm._state.flags[kAttachedShackles])
		return 0;
	if (spot == 6)
		return vm._state.flags[kAttachedShackles] ? 3 : 2;
	return spot;
}

void Scene2130::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 2 && item == kShackles) { // Fasten the shackles around the bars.
			vm.say(5, 0);
			vm.animate(4, 82, 119);
			flags[kAttachedShackles] = 1;
			vm.removeItem(kShackles);
			vm.speak(1006000);
		} else if (spot == 3 && item == kIronBar) { // Slip the iron bar through the shackles.
			vm.say(8, 0);
			vm.playMovie("DATAVB21.000");
			vm.enter(kGrille);
		} else if (spot == 2 || spot == 3) {
			switch (item) {
			case kMachete: // Cut the bars or shackles with the machete.
				vm.say(9, 0);
				break;
			case kForceps: // Pry the bars or shackles apart with the forceps.
				vm.say(10, 0);
				break;
			case kWeight: // Use the scale weight on the bars or shackles.
				vm.say(11, 1);
				break;
			case kIronBar: // Bend the bars with the iron bar.
				vm.say(12, 0);
				break;
			default: vm.speak(1012000 + 10 * vm._random.getRandomNumber(3)); break;
			}
		} else if (spot == 5 && (item == kKey || item == kForceps || item == kIronBar || item == kMachete)) {
			// Try the key, forceps, iron bar or machete on the lock.
			vm.say(19, 0);
		} else if (spot == 5) { // Try another item on the lock.
			vm.speak(1012000 + 10 * vm._random.getRandomNumber(3));
		} else if (spot == 4) { // Throw an item onto the roof.
			vm.speak(1017000);
		} else if (spot == 1) { // Throw an item down the shaft.
			vm.say(13, 0);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Look or climb back down the shaft.
		if (look) {
			vm.say(2, vm._random.getRandomBit());
		} else {
			vm.animate(4, 221, 232);
			vm.enter(kKurgan, kFromLadder);
		}
		break;
	case 2: // Inspect or bend the bars.
		if (!look)
			vm.animate(4, 191, 219);
		vm.say(look ? 3 : 4, vm._random.getRandomBit());
		break;
	case 3: // Inspect or pull the attached shackles.
		vm.say(look ? 6 : 7, look ? vm._random.getRandomBit() : 0);
		break;
	case 4: // Look out or try to reach the roof.
		vm.say(look ? 15 : 14, vm._random.getRandomBit());
		break;
	case 5: // Inspect or open the lock.
		if (look)
			vm.say(17, flags[kSeenBarLock] ? 2 : 0);
		vm.animate(4, 43, 80);
		if (!flags[kSeenBarLock])
			vm.say(17, 1);
		else if (!look)
			vm.say(18, 0);
		flags[kSeenBarLock] = 1;
		break;
	}
}

ItemCaption Scene2130::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	return custom.empty() ? vm._strings.caption(3, roomNumber(kBars), spot, 30) : custom;
}

void Scene2130::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 2, Audio::Mixer::kSFXSoundType, vm._ambience[0], 95, true);
	vm._audio.play(vm.soundBank(), 3, Audio::Mixer::kSFXSoundType, vm._ambience[1], 110, true);
}

void Scene2130::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{4, 100, 140}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
