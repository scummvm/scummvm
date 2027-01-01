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

class Scene2110 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool adjustWalkTarget(RunawayEngine &, Common::Point &) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void officeCloseup(RunawayEngine &vm, uint row, uint variant);
	static void takeCoffee(RunawayEngine &vm);
};

static const Scene2110 kOfficeScene;

const Room kScene2110 = {kOffice, 1280, 720, 10, "RESOURCE.B11", 0, 1, 0, kOfficeScene};

void Scene2110::enter(RunawayEngine &vm, uint) const {
	vm.enter(kOffice, Common::Point(), 0);
	if (!vm._state.flags[kSeenOffice]) {
		vm.playMovie("DATAVB22.000");
		vm._state.flags[kSeenOffice] = 1;
	}
}

void Scene2110::init(RunawayEngine &vm) const {
	vm._officeCoffee = vm._random.getRandomNumberRng(21, 49) * 1000;
	vm._officeTurn = vm._random.getRandomNumberRng(16, 74) * 1000;
	vm._officeSequence = vm._officeStep = vm._officePause = vm._officeIdle = 0;
}

void Scene2110::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (vm._animation >= 0)
		return;
	// The cup is off the desk from frame 56 until Bennett puts it back
	// at frame 75. He can only reach for it from the forward-facing pose.
	if (vm._npcFrame < 48)
		vm._officeCoffee -= MIN<uint>(vm._officeCoffee, RunawayEngine::kChapter2FrameTime);
	if (vm._npcFrame < 19 || (vm._npcFrame >= 26 && vm._npcFrame < 42) || vm._npcFrame >= 48)
		vm._officeTurn -= MIN<uint>(vm._officeTurn, RunawayEngine::kChapter2FrameTime);
	if (vm._npcFrame < 65 || vm._npcFrame > 81)
		vm._officeIdle += RunawayEngine::kChapter2FrameTime;
	if (!vm._busy && vm._officeIdle >= 46000) {
		vm._officeIdle = 0;
		vm._busy = true;
		officeCloseup(vm, 40, 0);
		vm._busy = false;
		return;
	}
	if (vm._officePause) {
		--vm._officePause;
		return;
	}

	// The two poses each have two patterns of small movements. Only
	// count steps while Bennett is at rest, between the gestures.
	if (vm._npcFrame == 0 || vm._npcFrame == 26) {
		const bool turned = vm._npcFrame == 26;
		if (!turned && !vm._officeCoffee) {
			vm._npcFrame = 48;
			vm._officeCoffee = vm._random.getRandomNumberRng(21, 49) * 1000;
		} else if (!vm._officeTurn) {
			vm._npcFrame = turned ? 42 : 19;
			vm._officeTurn = vm._random.getRandomNumberRng(16, 74) * 1000;
			vm._officeSequence = (turned ? 0 : 2) + vm._random.getRandomBit();
			vm._officeStep = 0;
		} else {
			static const byte lengths[] = {121, 63, 17, 18};
			if (++vm._officeStep >= lengths[vm._officeSequence]) {
				vm._officeSequence = (turned ? 2 : 0) + vm._random.getRandomBit();
				vm._officeStep = 0;
			}
			static const struct {
				byte sequence, step, frame;
			} gestures[] = {
				{0, 2, 1}, {0, 15, 16}, {0, 22, 16}, {0, 29, 16}, {0, 45, 1}, {0, 61, 16},
				{0, 68, 16}, {0, 81, 1}, {0, 94, 16}, {0, 101, 16}, {0, 108, 1},
				{1, 1, 1}, {1, 14, 1}, {1, 27, 16}, {1, 34, 16}, {1, 50, 1},
				{2, 1, 27}, {2, 2, 27}, {2, 3, 27}, {2, 4, 27}, {2, 5, 39}, {2, 10, 27},
				{2, 11, 27}, {2, 12, 39}, {2, 13, 27}, {2, 14, 27}, {2, 15, 27},
				{3, 1, 39}, {3, 2, 27}, {3, 3, 27}, {3, 6, 27}, {3, 7, 27}, {3, 10, 39},
				{3, 11, 27}, {3, 12, 27}, {3, 13, 27}, {3, 16, 27}, {3, 17, 27}
			};
			for (const auto &gesture : gestures) {
				if (vm._officeSequence == gesture.sequence && vm._officeStep == gesture.step) {
					vm._npcFrame = gesture.frame;
					break;
				}
			}
		}
		vm.animationSound(6, vm._npcFrame, false);
		return;
	}

	switch (vm._npcFrame) {
	case 14:
	case 17:
	case 46:
	case 81:
		vm._npcFrame = 0;
		break;
	case 38:
		vm._npcFrame = 26;
		break;
	case 40:
		if (!vm._random.getRandomNumber(24))
			vm._npcFrame = 26;
		break;
	case 64:
		vm._npcFrame = 65;
		vm._officePause = 3;
		break;
	case 65:
		vm._npcFrame = 68;
		break;
	default:
		++vm._npcFrame;
		break;
	}
	vm.animationSound(6, vm._npcFrame, false);
}

void Scene2110::draw(RunawayEngine &vm) const {
	vm.drawAnimation(4, vm._animation == 9 ? 24 - vm._frame : vm._animation == 8 ? 24 : 0);
	if (vm._animation == 8) {
		vm.drawAnimation(8, vm._frame);
	} else if (vm._animation == 9) {
		vm.drawAnimation(9, vm._frame);
	} else if (vm._animation == 6) {
		vm.drawAnimation(6, vm._frame + (vm._frame == 92 && vm._speaking ? vm.mouthFrame() : 0));
	} else {
		vm.drawAnimation(6, vm._npcFrame);
		if (vm._animation == 5)
			vm.drawAnimation(vm._animation, vm._frame);
	}
}

byte Scene2110::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	if (spot == 3 && vm._npcFrame >= 56 && vm._npcFrame < 75)
		return 0;
	return spot;
}

uint Scene2110::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	return spot == 9 && vm._state.flags[kSeenBust] ? 15 : spot;
}

void Scene2110::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	const bool swapped = flags[kVacuumState] == 2;
	if (item) {
		if (spot == 3 && item == kVacuum) // Suck up Bennett's coffee with the vacuum.
			takeCoffee(vm);
		else if (spot == 3 && item == kTube) // Use the plastic tube on the coffee.
			vm.say(39, 0);
		else if (spot == 3 && item == kPill) // Put the pill in Bennett's coffee.
			vm.say(24, flags[kAskedMickey]);
		else if (spot == 2) {
			switch (item) {
			case kMachete: // Attack Bennett with the machete.
				vm.say(25, 0);
				break;
			case kShackles: // Shackle Bennett.
				vm.say(26, 0);
				break;
			case kIronBar: // Hit Bennett with the iron bar.
				vm.say(7, 2 * vm._random.getRandomBit());
				break;
			case kWeight: // Drop the scale weight on Bennett.
				vm.say(28, 0);
				break;
			case kKurganBody: // Explain the plan for Kurgan's body to Bennett.
				vm.say(36, 0);
				break;
			case kTube: // Strangle Bennett with the plastic tube.
				vm.inventoryLine(74, vm._random.getRandomBit());
				break;
			case kFunnel: // Offer Bennett the funnel.
				vm.inventoryLine(80, vm._random.getRandomBit());
				break;
			case kPhotocopy: // Show Bennett the photocopy.
				vm.inventoryLine(82, vm._random.getRandomBit());
				break;
			case kVacuum: // Use the vacuum on Bennett.
				vm.refuseVacuum();
				break;
			default: vm.speak(1022000); break;
			}
		} else if (item == kFlashlight) { // Light an office object with the flashlight.
			vm.inventoryLine(89, vm._random.getRandomBit());
		} else if (item == kVacuum) { // Vacuum another object in the office.
			vm.inventoryLine(83, 0);
		} else if (item == kFunnel) { // Use the funnel in the office.
			vm.inventoryLine(79, vm._random.getRandomBit());
		} else if (spot == 1) { // Throw an item into the air ducts.
			vm.inventoryLine(77, 2 + vm._random.getRandomBit());
		} else {
			vm.say(0, 90 + vm._random.getRandomNumber(4));
		}
		return;
	}
	auto tryObject = [&](Flag flag, uint row) {
		if (!flags[flag] || vm._random.getRandomBit())
			vm.say(row, 0);
		else
			vm.say(0, 90 + vm._random.getRandomNumber(4));
		flags[flag] = 1;
	};

	switch (spot) {
	case 1: // Return to the air ducts.
		if (look)
			vm.say(2, vm._random.getRandomBit());
		else
			vm.enter(kDucts, 3);
		break;
	case 2: // Observe, talk to or antagonize Bennett.
		if (look) {
			byte &seen = flags[kSeenOfficeBennett];
			if (swapped) {
				const uint roll = seen == 5 ? vm._random.getRandomNumber(5) : 0;
				vm.say(5, roll < 2 ? 5 : roll == 2 ? 0 : roll == 3 ? 3 : 4);
				seen = 5;
			} else if (seen < 4) {
				if (!seen)
					vm.say(5, 0);
				++seen;
				if (seen <= 2)
					officeCloseup(vm, 5, seen);
				else
					vm.say(5, seen);
			} else {
				const uint roll = vm._random.getRandomNumber(49);
				if (roll < 12) {
					vm.say(5, 0);
					if (vm._random.getRandomBit())
						officeCloseup(vm, 5, 1);
				} else if (roll < 25) {
					officeCloseup(vm, 5, 2);
				} else {
					vm.say(5, roll < 38 ? 3 : 4);
				}
			}
		} else if (verb == kTalk) {
			if (!swapped) {
				vm.say(6, vm._random.getRandomBit());
			} else {
				const uint roll = flags[kTalkedAfterSwap] ? vm._random.getRandomNumber(3) : 2;
				vm.say(6, MIN<uint>(roll, 2));
				flags[kTalkedAfterSwap] = 1;
			}
		} else {
			vm.say(7, flags[kBennettAction]);
			flags[kTriedBennett] = 1;
		}
		break;
	case 3: // Inspect or take Bennett's coffee.
		if (swapped) {
			if (look || !flags[kTriedEmptyCup] || !vm._random.getRandomNumber(3))
				vm.say(look ? 3 : 4, 3);
			else
				vm.say(0, 90 + vm._random.getRandomNumber(4));
			if (!look)
				flags[kTriedEmptyCup] = 1;
		} else if (look) {
			byte &seen = flags[kSeenCoffee];
			const uint variant = seen < 2 ? seen : vm._random.getRandomBit();
			vm.say(3, variant);
			if (variant && (seen < 2 || vm._random.getRandomBit()))
				vm.say(3, 2);
			if (seen < 2)
				++seen;
		} else {
			byte &tried = flags[kTriedCoffeeCup];
			if (!tried || (tried == 2 && vm._random.getRandomBit())) {
				vm.say(4, 0);
				if (!tried || vm._random.getRandomBit())
					officeCloseup(vm, 4, 1);
			} else {
				vm.say(4, 2);
			}
			if (tried < 2)
				++tried;
		}
		break;
	case 4: // Inspect or take the diplomas.
		if (!look) {
			tryObject(kTriedDiplomas, 9);
		} else if (swapped) {
			vm.say(8, flags[kSeenDiplomas] != 3 || vm._random.getRandomNumber(4) < 3 ? 3 : 2);
			flags[kSeenDiplomas] = 3;
		} else if (flags[kSeenDiplomas] < 2) {
			vm.say(8, flags[kSeenDiplomas]++);
		} else {
			const uint roll = vm._random.getRandomNumber(59);
			vm.say(8, roll < 18 ? 0 : roll < 35 ? 1 : 2);
		}
		break;
	case 5: // Inspect or open the filing cabinet.
		if (look) {
			const uint variant = swapped ? 3 + vm._random.getRandomBit() : (flags[kSeenFilingCabinet] && vm._random.getRandomBit());
			vm.say(10, variant);
			flags[kSeenFilingCabinet] = 1;
		} else if (swapped) {
			vm.speak(1014000 + 10 * vm._random.getRandomBit());
		} else {
			tryObject(kTriedCabinet, 11);
		}
		break;
	case 6: // Inspect, move or take the painting.
		if (look) {
			vm.repeatLine(kSeenOfficePainting, 14, 3);
		} else if (!flags[kPaintingAction]) {
			vm.say(15, 0);
			flags[kTriedPainting] = 1;
		} else if (vm._random.getRandomBit()) {
			vm.say(0, 90 + vm._random.getRandomNumber(4));
		} else {
			vm.speak(1024000);
		}
		break;
	case 7: // Inspect or sit in the patient's chair.
		if (look) {
			vm.say(16, vm._random.getRandomBit());
		} else {
			const uint roll = flags[kTriedCouch] ? vm._random.getRandomNumber(69) : 20;
			if (roll < 20)
				vm.speak(1024000);
			else if (roll < 45)
				vm.say(17, 0);
			else
				vm.say(0, 90 + vm._random.getRandomNumber(4));
			flags[kTriedCouch] = 1;
		}
		break;
	case 8: // Inspect or take the camera.
		if (!look) {
			tryObject(kTriedCamera, 19);
		} else if (!flags[kSeenCamera] || vm._random.getRandomBit()) {
			vm.say(18, 0);
			if (!flags[kSeenCamera] || vm._random.getRandomBit())
				vm.say(18, 1);
			flags[kSeenCamera] = 1;
		} else {
			vm.say(18, 2 + vm._random.getRandomBit());
		}
		break;
	case 9: // Inspect or take the bust of Poe.
		if (look) {
			byte &seen = flags[kSeenBust];
			const uint variant = seen < 3 ? seen : 1 + vm._random.getRandomBit();
			vm.say(20, variant);
			if (variant == 2 && (seen < 3 || vm._random.getRandomBit()))
				vm.say(20, 3);
			if (seen < 3)
				++seen;
		} else {
			tryObject(kTriedBust, 21);
		}
		break;
	}
}

Verb Scene2110::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 2)
		return kTalk;
	return spot == 1 ? kGo : kLook;
}

Verb Scene2110::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (spot == 2)
		return verb == kTalk ? kLook : verb == kLook ? kUse : kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

void Scene2110::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (flags[kTriedPainting])
		flags[kPaintingAction] ^= 1;
	if (flags[kTriedBennett])
		flags[kBennettAction] = (flags[kBennettAction] + 1) % 4;
}

ActionCaption Scene2110::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse) {
		if (spot == 2)
			id = 22 + flags[kBennettAction];
		if (spot == 6)
			id = 20 + flags[kPaintingAction];
	}
	return ActionCaption(id, verb);
}

ItemCaption Scene2110::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	if (custom.empty()) {
		const uint room = roomNumber(kOffice);
		if (spot == 2)
			custom = vm._strings.caption(3, room, 2, 30);
		else if (item == kFlashlight || item == kVacuum)
			custom = vm._strings.caption(3, room, 30, item);
		else if (spot == 1)
			custom = vm._strings.caption(3, room, 1, 30);
	}
	return custom;
}

void Scene2110::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	if (chunk == 8 && frame == 74)
		vm._audio.play(vm.soundBank(), 177, Audio::Mixer::kSFXSoundType, vm._ambience[1], 190);
	static const AnimationCue cues[] = {
		{6, 54, 174}, {6, 75, 175},
		{6, 115, 0}, {6, 122, 185}, {6, 124, 0}, {6, 129, 0},
		{8, 1, 0}, {8, 2, 0}, {8, 9, 0}, {8, 10, 171},
		{8, 12, 0}, {8, 23, 0}, {8, 28, 0}, {8, 32, 0},
		{8, 36, 0}, {8, 74, 176}
	};
	if (vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame))
		return;
	if (chunk == 6 && (frame == 48 || frame == 69))
		vm.playEffect(171 + vm._random.getRandomBit());
}

void Scene2110::officeCloseup(RunawayEngine &vm, uint row, uint variant) {
	// Brian continues speaking over the cut to the office.
	const int index = vm._audio.findLine(vm.lineId(row, variant));
	vm._npc = false;
	vm._speaking = index >= 0 && vm._audio.playLine(index, vm._subtitle);
	vm._speechStart = vm._system->getMillis();
	const uint delay = row == 4 || row == 5 ? 1000 + 1000 * vm._random.getRandomBit() : 0;
	while (vm.running() && vm._speaking && vm._system->getMillis() - vm._speechStart < delay) {
		if (vm.poll(false)) {
			vm._audio.stopSpeech();
			vm._speaking = false;
			vm._subtitle.clear();
			return;
		}
		vm.tick();
	}
	vm.playMovieRange("DATAVB20.000", 186, 234);
	vm.finishSpeech();
}

void Scene2110::takeCoffee(RunawayEngine &vm) {
	byte &vacuum = vm._state.flags[kVacuumState];
	if (!vacuum) {
		vm.say(22, vm._random.getRandomBit());
		return;
	}
	if (vacuum == 2) {
		if (vm._random.getRandomBit())
			vm.say(22, 10);
		else
			vm.speak(1014000 + 10 * vm._random.getRandomBit());
		return;
	}

	vm.playEffect(181);
	vm.speak(1007000 + 10 * vm._random.getRandomBit());
	vm.say(22, 2);
	vm._npcFrame = vm._officePause = vm._officeSequence = vm._officeStep = 0;
	vm.playMovieRange("DATAVB20.000", 1, 82);
	vm.playEffect(184);
	vm.animate(5, 30, 45);
	vm.playMovieRange("DATAVB20.000", 531, 642);
	vm.animate(5, 56, 56);
	vm.animate(5, 61, 107);
	// The empty cup has its own reaction instead of the usual sip.
	vm.animate(6, 48, 65);
	vm.animate(6, 84, 91);
	vm.playEffect(183);
	vm._animation = 6;
	vm._frame = 92;
	vm.say(22, 50, true);
	vm.animate(6, 111, 120);
	vm.animate(6, 121, -1, -1, vm.lineId(22, 51));
	vm.playEffect(78);
	vm.playMovieRange("DATAVB20.000", 84, 185);
	vm.animate(8);
	vm.playMovieRange("DATAVB20.000", 235, 376);
	vm.playMovieRange("DATAVB20.000", 235, 530);
	// The two layers run in opposite directions as Brian closes the drawer.
	vm.animate(9, 0, 24);
	officeCloseup(vm, 22, 52);
	vm._officeCoffee = vm._random.getRandomNumberRng(21, 49) * 1000;
	vacuum = 2;
	vm.showKurgan(0);
	vm.checkKurgan();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
