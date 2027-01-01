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

class Scene1100 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override;
	int cameraX(const RunawayEngine &, int) const override { return 0; }
	uint frameTime(const RunawayEngine &vm) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 || spot == 2 || spot == 3 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 4; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;

private:
	static void translateManual(RunawayEngine &vm);
	static void advanceRaven(RunawayEngine &vm);
};

static const Scene1100 kGraveScene;

const Room kScene1100 = {kGrave, 1380, 720, 18, "RESOURCE.A10", 0, 1, 3, kGraveScene};

void Scene1100::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kTranslateManual) {
		translateManual(vm);
		return;
	}
	const bool opening = entrance == kChapterOpening;
	if (vm._state.room == kCryptExterior) {
		vm.enter(kGrave, Common::Point(990, 375), 4);
		vm.walkTo(985, 395, 4);
	} else if (vm._state.room == kCemeteryPath) {
		vm.enter(kGrave, Common::Point(1379, 478), 5);
		vm.walkTo(1120, 478, 5);
	} else {
		vm._state.room = kGrave;
		vm._scene = this;
		const bool credits = opening && vm.playOpeningCredits();
		vm.enter(kGrave, Common::Point(906, 424), 5);
		if (!opening)
			return;
		const bool firstMovie = credits && vm.playMovie("DATAVA20.000");
		vm._audio.stopSpeech();
		vm._speaking = false;
		vm._subtitle.clear();
		if (!firstMovie) {
			// A skip can leave the cemetery loops in the middle of a fade.
			for (SoundChannel &channel : vm._ambience)
				channel.setVolume(RunawayEngine::kCemeteryVolume);
			return;
		}
		if (!vm.showChapterTitle(1) || !vm.waitMovie(3000) || !vm.fadeMovie(1280, false) || !vm.playMovie("DATAVA21.000"))
			return;
		vm.animate(17, 0, 18);
		vm._animation = 17;
		vm._frame = 19;
		for (uint i = 56; i <= 60; ++i)
			vm.say(60, i);
		vm.animate(17, 38, 58);
		vm._animation = 17;
		vm._frame = 59;
		vm.say(60, 61);
		vm.say(60, 62);
		vm.animate(17, 78);
		vm.say(0, 0);
	}
}

void Scene1100::init(RunawayEngine &vm) const {
	vm._ravenDelay = vm._random.getRandomNumberRng(16, 34) * 12;
}

uint Scene1100::frameTime(const RunawayEngine &vm) const {
	return vm._animation == 17 ? 80 : RunawayEngine::kFrameTime;
}

void Scene1100::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (!vm._busy || vm._animation == 14)
		advanceRaven(vm);
}

void Scene1100::draw(RunawayEngine &vm) const {
	if (vm._animation == 10 || vm._animation == 11) {
		vm.drawAnimation(vm._animation, 0);
		return;
	}
	if (vm._state.flags[kTookRibbon])
		vm.drawAnimation(12, 0);
	if (vm._state.flags[kRavenFrame])
		vm.drawAnimation(13, vm._state.flags[kRavenFrame]);
	vm.drawActor();
	if (vm._state.position.y < 438)
		vm.drawAnimation(5, 0, true);
	vm.drawAnimation(4, 0, true);
	vm.drawAnimation(9, 0, true);
}

bool Scene1100::speechPose(int animation, uint frame) const {
	return (animation == 17 && (frame == 19 || frame == 59)) || (animation == 6 && frame == 9);
}

float Scene1100::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 1.69082f * pos.y - 215.70049f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene1100::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 7)
		return flags[kRavenFrame] >= 55 && flags[kRavenFrame] <= 118 ? 7 : 6;
	if (spot == 8 || spot == 9) {
		if (flags[kRavenFrame] >= 130 && flags[kRavenFrame] <= 176)
			return 8;
		return spot == 9 ? 5 : 0;
	}
	return spot;
}

void Scene1100::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 4 || spot == 5) {
			if (item == kPhone) { // Call Brian in his grave.
				vm.walkTo(652, 486, 1);
				vm.say(35, flags[kCalledBrian] ? 3 : 0);
				vm.animate(15, 0, 30);
				vm._animation = 15;
				vm._frame = 31;
				vm.say(35, 1, true);
				vm.animate(15, 35);
				vm.say(35, flags[kCalledBrian] ? 4 : 2);
				flags[kCalledBrian] = 1;
			} else if (item == kRibbon && spot == 4) // Put the ribbon back on the wreath.
				vm.say(18, 0);
			else if (item == kBasket) // Ask Brian for a donation.
				vm.speak(29100);
			else if (item == kBollard || item == kProp) // Strike the slab with the bollard or jack.
				vm.repeatLine(kHitSlab, 16, 4);
			else if (item == kStrap || item == kOtherStrap) // Attach a strap to the slab.
				vm.say(17, 0);
			else if (item == kCryptKey || item == kFile) // Try the key in the slab or file down its edges.
				vm.say(item == kCryptKey ? 20 : 21, 0);
			else
				vm.refuse();
		} else if (spot == 7 || spot == 8) {
			switch (item) {
			case kPhone: // Call the raven on the phone.
				vm.say(26, 0);
				break;
			case kFile: // File the raven's beak and claws.
				vm.say(27, 0);
				break;
			case kBasket: // Ask the raven for money.
				vm.say(30, 0);
				break;
			case kCryptKey: // Give the raven the key.
				vm.say(28, 0);
				break;
			case kRibbon: // Tie up the raven with the ribbon.
			case kStrap: // Tie up the raven with the first strap.
			case kOtherStrap: // Tie up the raven with the other strap.
				if (!flags[kTiedRaven] || vm._random.getRandomBit())
					vm.say(25, 0);
				else
					vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
				flags[kTiedRaven] = 1;
				break;
			case kBollard: // Skewer the raven with the bollard.
			case kProp: // Skewer the raven with the jack.
				vm.repeatLine(kHitRaven, 24, 2);
				break;
			case kGrinder: // Use the circular saw on the raven.
			case kLongGrinder: // Use the extended saw on the raven.
				vm.say(24, 0);
				break;
			case kUrn: // Offer the raven the urn.
			case kTorch: // Offer the raven the flashlight.
			case kManual: // Offer the raven the manual.
			case kWoodenBox: // Offer the raven the wooden box.
				vm.speak(17000);
				break;
			default:
				vm.refuse();
				break;
			}
		} else if (spot <= 3) { // Throw an item towards the crypt or path.
			if (item == kCryptKey && flags[kRavenFrame]) // Throw the key far away from the raven.
				vm.say(32, 0);
			else if (item == kCryptKey || vm._random.getRandomNumber(99) < 40)
				// Throw the key or another item towards an exit.
				vm.speak(17000);
			else
				vm.speak(10000 + vm._random.getRandomBit() * 10);
		} else {
			vm.refuse();
		}
		return;
	}
	switch (spot) {
	case 1: // Look or walk behind the crypt.
		if (look) {
			vm.say(2, !flags[kMetAgatha] ? 0 : flags[kAgathaOutside] ? 3 : 1 + vm._random.getRandomBit());
		} else {
			vm.walkTo(1136, 307, 3);
			if (!flags[kMetAgatha])
				vm.say(1, 0);
			vm.enter(kCryptExterior);
		}
		break;
	case 2: // Return to the main cemetery path.
		if (look)
			vm.say(4, flags[kSeenPath] ? vm._random.getRandomBit() : 0);
		else {
			vm.walkTo(1379, 478);
			vm.enter(kCemeteryPath);
		}
		break;
	case 3: // Look at or enter the crypt.
		if (look) {
			if (!flags[kVisitedCrypt])
				vm.say(6, 0);
			else if (flags[kMetAgatha] && !flags[kAgathaOutside])
				vm.say(6, 1);
			else
				vm.repeatLine(kSeenCryptFromGrave, 6, 2, 2);
		} else {
			if (!flags[kVisitedCrypt])
				vm.say(5, 0);
			vm.walkTo(1379, 478);
			vm.enter(kCrypt);
		}
		break;
	case 4: // Inspect the wreath or take its ribbon.
		vm.walkTo(904, 519, 7);
		if (look) {
			if (flags[kTookRibbon]) {
				vm.say(7, flags[kSeenBareWreath] ? 3 : 2);
				flags[kSeenBareWreath] = 1;
			} else {
				vm.say(7, flags[kSeenWreath] ? 0 : 1);
				flags[kSeenWreath] = 1;
			}
		} else if (flags[kTookRibbon]) {
			vm.say(8, 3 + vm._random.getRandomBit());
		} else {
			vm.say(8, 0);
			vm.animate(6, 0, 8);
			vm._animation = 6;
			vm._frame = 9;
			vm.say(8, 1);
			vm.animate(6, 28, 32);
			flags[kTookRibbon] = 1;
			vm.take(kRibbon, vm.lineId(8, 2));
			vm.animate(6, 33);
		}
		break;
	case 5: // Inspect or move the grave slab.
		vm.walkTo(652, 486, 1);
		if (look) {
			if (flags[kRavenFrame] >= 130 && flags[kRavenFrame] <= 176) {
				vm.say(9, 3);
				flags[kRavenFrame] = 221;
				vm.animate(14);
			}
			vm.animate(7, 0, 7);
			vm._animation = flags[kTookRibbon] ? 11 : 10;
			vm.repeatLine(kReadSlab, 9, 3);
			vm.animate(7, 30, 33);
		} else {
			vm.repeatLine(kTriedSlab, 10, 4);
		}
		break;
	case 6: // Search the graves or try to open them.
		if (look) {
			if (vm.lookingForSwede())
				vm.repeatLine(kSeenGraves, 11, 2);
			else
				vm.say(11, 2 + vm._random.getRandomNumber(5));
		} else if (!vm._cemeteryCommands.graves) {
			const uint roll = vm._random.getRandomNumber(58);
			if (roll < 20)
				vm.speak(13000 + vm._random.getRandomNumber(2) * 10);
			else if (roll < 45)
				vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
			else
				vm.say(12, 0);
		} else if (vm._cemeteryCommands.graves == 3 && !flags[kAgathaOutside]) {
			vm.speak(11010);
		} else {
			vm.say(12, vm._cemeteryCommands.graves);
		}
		break;
	case 7: // Look at, talk to or scare the raven by the graves.
	case 8: // Look at, talk to or scare the raven on the slab.
		vm.walkTo(652, 486, 1);
		if (look) {
			vm.repeatLine(kSeenRaven, 22, 3);
		} else if (verb == kTalk) {
			if (flags[kTalkRaven] < 2) {
				vm.say(33, flags[kTalkRaven]++);
			} else {
				const uint roll = vm._random.getRandomNumber(64);
				vm.say(33, roll < 25 ? 0 : roll < 50 ? 1 : 3);
			}
		} else {
			vm.repeatLine(kTriedRaven, 23, 4);
			flags[kRavenFrame] = spot == 7 ? 194 : 221;
			vm.animate(14);
		}
		break;
	}
}

Verb Scene1100::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (spot == 7 || spot == 8)
		return verb == kTalk ? kLook : verb == kLook ? kUse : kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene1100::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	turn = spot == 1;
	return spot == 1 ? 7 : spot == 2 ? 3 : 1;
}

void Scene1100::updateCommands(RunawayEngine &vm) const {
	RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	// These verbs and the ones at the gate stay fixed under the pointer.
	if (vm._spot != 5)
		actions.slab = vm._random.getRandomBit();
	if (vm._spot != 6) {
		static const byte variants[] = {0, 0, 1, 2, 3};
		actions.graves = variants[vm._random.getRandomNumber(ARRAYSIZE(variants) - 1)];
	}
}

ActionCaption Scene1100::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	const RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (spot == 2 && verb == kGo)
		return ActionCaption(flags[kSeenPath] ? 28 : 29, verb);
	if (spot == 5 && verb == kUse)
		return ActionCaption(actions.slab ? 20 : 27, verb);
	if (spot == 6 && verb == kLook && vm.lookingForSwede())
		return ActionCaption(21, verb);
	if (spot == 6 && verb == kUse)
		return ActionCaption(actions.graves ? 21 + actions.graves : 25, verb);
	if ((spot == 7 || spot == 8) && verb != kLook)
		return ActionCaption(verb == kUse ? 31 : 30, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1100::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	uint target = spot;
	uint action = item;
	if (spot <= 3)
		target = item == kCryptKey ? 9 : 8;
	else if ((spot == 7 || spot == 8) && (item == kUrn || item == kTorch || item == kManual || item == kWoodenBox))
		target = 10;
	else
		return RunawayScene::itemCaption(vm, spot, item);
	action = 20;
	return vm._strings.caption(3, roomNumber(kGrave), target, action);
}

void Scene1100::translateManual(RunawayEngine &vm) {
	vm.enter(kGrave, Common::Point(960, 431), 7);
	// The second half has separate shots with and without the wreath ribbon.
	if (vm._state.flags[kTookRibbon]) {
		vm.playMovieRange("DATAVA14.000", 1, 1172);
		vm.playMovieRange("DATAVA14.000", 1406, 1635);
	} else {
		vm.playMovieRange("DATAVA14.000", 1, 1405);
	}
	vm._state.flags[kTranslatedManual] = 1;
	vm.removeItem(kManual);
	vm.take(kManual, vm.lineId(50, 21));
	vm.animate(16);
}

void Scene1100::advanceRaven(RunawayEngine &vm) {
	// The bird lands on the headstone, hops onto the slab and can fly
	// away from either perch. The clickable area follows its position.
	byte &frame = vm._state.flags[kRavenFrame];
	if (!frame) {
		if (vm._ravenDelay)
			--vm._ravenDelay;
		else {
			frame = 7;
			vm._ravenDelay = vm._random.getRandomNumberRng(41, 59) * 12;
		}
		return;
	}
	if (vm._ravenDelay)
		--vm._ravenDelay;
	switch (frame) {
	case 55:
	case 130: {
		const bool slab = frame == 130;
		if (!vm._ravenDelay) {
			frame = slab ? 221 : 194;
		} else if (vm._random.getRandomNumber(19) == 0) {
			static const byte poses[][5] = {{56, 75, 93, 106, 113}, {131, 151, 163, 169, 169}};
			frame = poses[slab][vm._random.getRandomNumber(4)];
		}
		break;
	}
	case 73:
	case 91:
	case 104:
	case 111:
	case 192:
		frame = 55;
		break;
	case 149:
	case 161:
	case 167:
		frame = 130;
		break;
	case 211:
	case 237:
		frame = 0;
		vm._ravenDelay = vm._random.getRandomNumberRng(16, 34) * 12;
		break;
	default:
		++frame;
		break;
	}
	if (frame == 82 || frame == 87 || frame == 93 || frame == 101 || frame == 106 ||
			frame == 151 || frame == 157 || frame == 163 || frame == 223)
		vm.playEffect(36 + vm._random.getRandomBit());
	else if (frame == 25 || frame == 81 || frame == 169 || frame == 195)
		vm.playEffect(50);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
