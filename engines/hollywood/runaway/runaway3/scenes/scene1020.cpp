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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene1020 final : public RunawayScene {
public:
	void mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const override;
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 6; }
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void startRoomSound(RunawayEngine &vm) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void panToRoof(RunawayEngine &vm, bool up);
	static void talkOutside(RunawayEngine &vm);
	static bool talkAboutGhosts(RunawayEngine &vm);
};

static const Scene1020 kCryptExteriorScene;

const Room kScene1020 = {kCryptExterior, 1280, 1440, 21, "RESOURCE.A02", 0, 1, 3, kCryptExteriorScene};

void Scene1020::mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const {
	if (vm._state.flags[kAgathaOutside]) {
		mask = 4;
		routes = 6;
	}
}

void Scene1020::enter(RunawayEngine &vm, uint) const {
	const bool grave = vm._state.room == kGrave;
	byte *flags = vm._state.flags;
	if (!flags[kMetAgatha]) {
		vm.enter(kCryptExterior, grave ? Common::Point(1010, 1145) : Common::Point(120, 1105), grave ? 7 : 3);
		if (grave) {
			vm.say(0, 40);
			vm.walkTo(900, 1175);
		} else {
			vm.walkTo(230, 1225, 1);
		}
		vm.say(0, 20);
		vm._music.stop();
		vm._audio.play(vm.soundBank(), 22, Audio::Mixer::kMusicSoundType, vm._musicCue, 100);
		vm.walkTo(556, 1196, 7);
		vm.say(0, 0, true);
		vm.animate(16, 0, 28, -1, vm.lineId(0, 1));
		vm.say(0, 2, true);
		vm.animate(16, 29);
		panToRoof(vm, true);
		vm.say(0, 3);
		vm.say(0, 4, true);
		vm.playMovie("DATAVA02.000");
		vm.say(0, 9, true);
		vm.say(0, 8, true);
		vm.animate(17, 43);
		flags[kMetAgatha] = 1;
		panToRoof(vm, false);
		vm.walkTo(556, 1196, 4);
		vm.say(0, 10);
		return;
	}
	if (grave) {
		vm.enter(kCryptExterior, Common::Point(1010, 1145), 5);
		vm.walkTo(985, 1160, 5);
	} else {
		vm.enter(kCryptExterior, Common::Point(185, 1215), 3);
		vm.walkTo(200, 1225, 3);
	}
	if (flags[kAgathaOutside] && !flags[kTalkedOutside]) {
		vm.say(0, 30);
		vm.walkTo(909, 1162, 1);
		talkOutside(vm);
	}
}

void Scene1020::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (!vm._busy)
		vm.advanceAgatha();
}

void Scene1020::draw(RunawayEngine &vm) const {
	// Agatha's turns run independently of Gina's pose.
	auto drawGina = [&vm]() {
		if (vm._animation == 18)
			vm.drawPlayer();
		else
			vm.drawActor();
	};
	const byte *flags = vm._state.flags;
	const byte zone = vm.walkZone();
	const bool behind = zone == 3 || zone == 4 || zone == 6 || zone == 7 || zone == 9 || zone == 10 || zone == 11;
	if (behind && vm._animation != 12 && vm._animation != 17)
		drawGina();
	if (vm._animation == 12 && vm._companion == 11)
		vm.drawAnimation(11, vm._frame);
	else
		vm.drawAnimation(13, flags[kAtlasPropped] ? 2 : 1);
	vm.drawAnimation(15, (vm._time / 180) % 5);
	if (!flags[kMetAgatha]) {
		if (vm._animation == 17)
			vm.drawAnimation(17, vm._frame);
		else
			vm.drawAnimation(17, 25 + (vm._speaking && vm._npc ? vm.mouthFrame() : 0));
	} else if (flags[kAgathaOutside]) {
		vm.drawAnimation(19, (vm._time / 180) % 5);
		vm.drawAgatha();
	}
	if (vm._animation == 12)
		vm.drawAnimation(12, vm._frame);
	else if (!behind && vm._animation != 17)
		drawGina();
	vm.drawAnimation(7, 0, true);
	vm.drawAnimation(8, 0, true);
}

float Scene1020::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = pos.y > 1050 ? 1.53846f * pos.y - 1275.38464f : 0.8f * pos.y - 500;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene1020::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 4 && !flags[kAgathaOutside])
		return 3;
	if (spot == 18)
		return flags[kAgathaOutside] ? 4 : 0;
	if (spot == 8 && !flags[kAtlasPropped])
		return 7;
	if (spot == 14)
		return flags[kAtlasPropped] ? 0 : 5;
	if (spot == 15)
		return flags[kAtlasPropped] ? 7 : 6;
	if (spot == 16 || spot == 17)
		return 7;
	if (spot == 6 && flags[kAtlasPropped])
		return 5;
	return spot;
}

uint Scene1020::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	if (vm._state.flags[kAskedMachine] && spot == 11)
		return 21;
	if (vm._state.flags[kAskedCable] && spot == 13)
		return 20;
	return spot;
}

void Scene1020::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kProp && (spot == 5 || spot == 7)) { // Prop up Atlas with the jack.
			if (!flags[kTriedStrap]) {
				vm.speak(19000 + 10 * vm._random.getRandomBit());
				return;
			}
			vm.speak(7000 + 10 * vm._random.getRandomBit());
			vm.walkTo(865, 1325, 7);
			vm.say(24, 0);
			vm.animate(12, 48, 183, 11);
			vm.removeItem(kProp);
			flags[kAtlasPropped] = 1;
			vm.take(kOtherStrap, vm.lineId(24, vm.hasItem(kStrap) ? 2 : 1));
		} else if (spot <= 3 || spot == 10) { // Throw an item towards a path, the crypt or the roof.
			if (!vm._random.getRandomNumber(2))
				vm.speak(17000);
			else
				vm.speak(10000 + vm._random.getRandomBit() * 10);
		} else if (item == kManual && spot == 4) // Ask Agatha about the manual.
			vm.askAboutManual(true);
		else if (item == kProp && (spot == 6 || spot == 8)) // Use the jack on the strap or the jack already in place.
			vm.say(28, 0);
		else if (item == kUrn && spot == 7) { // Offer Atlas the urn or cool the statue.
			if (flags[kUrnState] == 3)
				vm.inventoryLine(52, vm.hasRestoredLines(vm.lineId(52, 0, true)) ? vm._random.getRandomBit() : 1);
			else
				vm.speak(22000);
		} else if (item == kUrn && spot == 11) { // Cool the scanner with the urn.
			if (flags[kAgathaOutside] && vm._random.getRandomBit())
				vm.speak(10000 + vm._random.getRandomBit() * 10);
			else
				vm.say(29, flags[kAgathaOutside] ? 1 : 0);
		} else if (item == kUrn && spot == 13) { // Cool the cable with the frozen glove.
			if (flags[kAgathaOutside]) {
				vm.speak(14000 + vm._random.getRandomBit() * 10);
			} else {
				vm.inventoryLine(51, flags[kCooledOutsideCable] && !vm._random.getRandomNumber(3));
				flags[kCooledOutsideCable] = 1;
			}
		} else if (item == kBollard && (spot == 5 || spot == 7)) // Support the stone ball with the bollard.
			vm.say(33, flags[kAtlasPropped] ? 1 : 0);
		else if (item == kRibbon && spot == 5) // Tie the wreath ribbon to the ball.
			vm.say(32, 0);
		else if (item == kGlove && spot == 7) // Challenge Atlas with the glove.
			vm.say(34, 0);
		else if (item == kTorch && spot == 4) // Return Agatha's flashlight.
			vm.say(31, 0);
		else if (item == kStrap || item == kOtherStrap) {
			switch (spot) {
			case 4: // Tie up Agatha.
				vm.say(26, 0);
				break;
			case 5: // Replace the strap on the ball.
				vm.say(41, flags[kAtlasPropped] ? 1 : 0);
				break;
			case 6: // Tie the two straps together.
				vm.say(25, 0);
				break;
			case 7: // Tie the strap around Atlas.
				vm.say(27, 0);
				break;
			default: vm.refuse(); break;
			}
		} else
			vm.refuse();
		return;
	}
	switch (spot) {
	case 1: // Look or go back to the main path.
		if (look)
			vm.say(2, flags[kSeenPath] ? 1 : 0);
		else {
			vm.walkTo(91, 1044);
			vm.enter(kCemeteryPath);
		}
		break;
	case 2: // Look inside or enter the crypt.
		if (look)
			vm.say(4, flags[kAgathaOutside] ? 2 + vm._random.getRandomBit() : 0);
		else {
			vm.walkTo(227, 1054);
			vm.enter(kCrypt);
		}
		break;
	case 3: // Look or walk towards the esplanade.
		if (look)
			vm.say(39, vm._random.getRandomBit());
		else {
			vm.walkTo(965, 1050);
			vm.enter(kGrave);
		}
		break;
	case 4: // Look at or talk to Agatha.
		if (look)
			vm.say(5, vm._random.getRandomNumber(2));
		else {
			vm.walkTo(909, 1162, 1);
			talkOutside(vm);
		}
		break;
	case 5: // Inspect or take the stone ball.
		if (!look) {
			if (vm._random.getRandomBit())
				vm.speak(23000);
			else
				vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
		} else if (flags[kAtlasPropped]) {
			vm.say(7, 3 + vm.chapter1Variant(kSeenProppedBall, 1, vm._random.getRandomBit()));
		} else {
			vm.say(7, flags[kTriedStrap] ? 1 : 0);
			// In the original the question is tested only after the prop is in place.
			if (vm._restoredContent && flags[kTriedStrap])
				vm.say(7, 2);
		}
		break;
	case 6: // Inspect or untie the strap.
		if (look && flags[kTriedStrap]) {
			vm.say(9, 1 + vm._random.getRandomBit());
		} else if (!look && flags[kTriedStrap] && vm._random.getRandomBit()) {
			vm.say(10, 3);
		} else {
			vm.walkTo(865, 1325, 7);
			vm.animate(12, 0, 4);
			vm._animation = 12;
			vm._frame = 5;
			if (look || !flags[kSeenStrap])
				vm.say(9, 0);
			flags[kSeenStrap] = 1;
			if (!look) {
				vm.say(10, flags[kTriedStrap] ? 2 : 0);
				vm.animate(12, 21, 32);
				vm.animate(12, 33, 47, -1, 29010);
				vm._animation = 12;
				vm._frame = 5;
				vm.say(10, flags[kTriedStrap] ? 4 : 1);
				flags[kTriedStrap] = 1;
			}
			vm.animate(12, 4, 0);
		}
		break;
	case 7: // Examine, lift or move Atlas.
		if (!look) {
			const uint roll = vm._random.getRandomNumber(99);
			if (!flags[kTriedAtlas] || roll < 55)
				vm.say(12, flags[kTriedAtlas] && roll >= 25);
			else
				vm.speak(12000 + vm._random.getRandomNumber(3) * 10);
			flags[kTriedAtlas] = 1;
		} else if (!flags[kSeenAtlas]) {
			vm.walkTo(567, 1220, 3);
			vm.say(11, 0);
			vm.say(11, 1);
			flags[kSeenAtlas] = 1;
		} else {
			// Gina sees a different side of Atlas from each of the two foreground areas.
			const int x = vm._state.position.x;
			const int y = vm._state.position.y;
			if (x <= 695 && (y - 1169) * 695 >= x * 133) {
				const uint roll = vm._random.getRandomNumber(3);
				vm.say(11, roll < 2 ? 1 : roll == 2 ? 4 : 7);
			} else {
				const bool right = x >= 695 && (1302 - y) * 584 <= (x - 695) * 422;
				const uint roll = vm._random.getRandomNumber(69);
				vm.say(11, (right ? 5 : 2) + (roll < 25 ? 0 : roll < 50 ? 1 : 2));
			}
		}
		break;
	case 8: // Inspect or take the jack.
		vm.say(look ? 13 : 14, look ? vm._random.getRandomBit() : vm._random.getRandomNumber(2));
		break;
	case 9: // Inspect or take the ladder.
		vm.say(look ? 15 : 16, vm._random.getRandomBit());
		break;
	case 10: // Look up at the roof or climb onto it.
		if (look)
			panToRoof(vm, true);
		vm.say(look ? 17 : 18, vm._random.getRandomBit());
		if (look)
			panToRoof(vm, false);
		break;
	case 11: // Inspect, take or switch off the scanner.
		if (look) {
			if (flags[kAgathaOutside]) {
				vm.say(19, 3 + vm._random.getRandomNumber(vm._restoredContent ? 2 : 1));
			} else if (flags[kAskedMachine]) {
				vm.say(19, flags[kSeenNamedMachine] && !vm._random.getRandomNumber(3) ? 0 : 2);
				flags[kSeenNamedMachine] = 1;
			} else {
				vm.say(19, flags[kSeenMachine] && !vm._random.getRandomNumber(2));
			}
			flags[kSeenMachine] = 1;
		} else if (flags[kAgathaOutside]) {
			const uint roll = vm._random.getRandomNumber(99);
			vm.say(20, roll < 40 ? 2 : roll < 55 ? 3 : roll < 70 ? 4 : roll < 85 ? 5 : 0);
		} else if (flags[kAskedMachine]) {
			vm.say(20, flags[kMachineAction]);
		} else {
			if (!flags[kTriedMachine]) {
				vm.say(19, 1);
				vm.walkTo(907, 1141, 1);
				flags[kTriedMachine] = 1;
			}
			vm.say(20, 0);
		}
		break;
	case 12: // Inspect the tombstone.
		vm.walkTo(1208, 1266, 0);
		if (look) {
			vm.say(21, flags[kSeenGravestone] ? 1 + vm._random.getRandomBit() : 0);
			flags[kSeenGravestone] = 1;
		} else
			vm.say(22, 0);
		break;
	case 13: // Inspect, take or climb the cable.
		vm.cableAction(verb);
		break;
	}
}

Verb Scene1020::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 4)
		return kTalk;
	return spot == 1 || spot == 2 || spot == 3 ? kGo : kLook;
}

uint Scene1020::exitDirection(const RunawayEngine &, byte spot, bool, bool &turn) const {
	turn = spot != 1;
	return spot == 3 ? 9 : 7;
}

void Scene1020::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	if (flags[kSeenAtlas])
		flags[kBallAction] = vm._random.getRandomBit();
	flags[kAtlasAction] = vm._random.getRandomNumber(2);
	flags[kMachineAction] = flags[kAgathaOutside] || vm._random.getRandomBit();
	flags[kOutsideCableAction] = flags[kAskedCable] && vm._random.getRandomNumber(2) != 0;
}

ActionCaption Scene1020::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	if (verb == kUse && spot == 5 && flags[kSeenAtlas])
		return ActionCaption(20 + flags[kBallAction], verb);
	if (verb == kUse && spot == 6)
		return ActionCaption(29, verb);
	if (verb == kUse && spot == 7)
		return ActionCaption(22 + flags[kAtlasAction], verb);
	if (spot == 11) {
		if (verb == kUse)
			return ActionCaption((flags[kAskedMachine] ? 30 : 25) + flags[kMachineAction], verb);
		if (flags[kAskedMachine])
			return ActionCaption(34, verb);
	}
	if (verb == kUse && spot == 13)
		return ActionCaption(flags[kAskedCable] ? (flags[kOutsideCableAction] ? 32 : 33) : 28, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1020::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	const bool strap = item == kStrap || item == kOtherStrap;
	uint target = spot;
	uint action = item;
	if (spot <= 3 || spot == 10) {
		target = 14;
		action = 20;
	} else if (strap && spot == 5 && flags[kAtlasPropped]) {
		target = 15;
		action = 20;
	} else if (item == kUrn && flags[kUrnState] == 3 && (spot == 7 || spot == 11 || spot == 13)) {
		const bool named = flags[kAgathaOutside] || flags[kAskedMachine];
		if (spot == 7)
			target = 16;
		else if (spot == 11)
			target = named ? 19 : 18;
		else
			target = named ? 20 : 17;
		action = 20;
	}
	return vm._strings.caption(3, roomNumber(kCryptExterior), target, action);
}

void Scene1020::startRoomSound(RunawayEngine &vm) const {
	vm._audio.play(vm.soundBank(), 70, Audio::Mixer::kSFXSoundType, vm._ambientVoice, 75, true);
}

void Scene1020::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{12, 55, 0}, {12, 64, 72}, {12, 71, 73},
		{12, 79, 74}, {12, 92, 74}, {12, 112, 75},
		{12, 117, 77}, {12, 157, 76}, {12, 162, 78},
		{12, 179, 79}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene1020::panToRoof(RunawayEngine &vm, bool up) {
	const uint32 start = vm._system->getMillis();
	while (vm.running()) {
		const int distance = MIN<uint32>(RunawayEngine::kHeight, (vm._system->getMillis() - start) / 2);
		vm._camera.y = up ? RunawayEngine::kHeight - distance : distance;
		vm.tick();
		if (distance == RunawayEngine::kHeight || vm.poll(false))
			break;
	}
	vm._camera.y = up ? 0 : RunawayEngine::kHeight;
}

void Scene1020::talkOutside(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	const uint greeting = flags[kTalkedOutside] ? 20 + vm._random.getRandomBit() : 0;
	vm.say(90, greeting);
	vm.turnAgatha(true);
	if (!flags[kTalkedOutside]) {
		vm.say(91, 1, true);
		vm.say(90, 2);
		vm.say(91, 3, true);
		vm.animate(18, 131, 134, -1, vm.lineId(90, 4));
		vm._npcFrame = 135;
		vm.say(91, 5, true);
		vm.say(90, 6);
		vm.say(91, 7, true);
		vm.animate(18, 134, 131, -1, vm.lineId(90, 8));
		vm._npcFrame = 112;
		vm.say(91, 9, true);
		flags[kTalkedOutside] = 1;
	} else if (greeting == 20) {
		vm.say(91, 20, true);
	}
	while (vm.running()) {
		Common::Array<Choice> options;
		options.push_back({92, 0});
		options.push_back({92, flags[kAskedOutside] ? 4U : 3U});
		if (vm.hasItem(kManual) && !flags[kTranslatedManual])
			options.push_back({92, vm.manualQuestion(), true});
		options.push_back({92, 10});
		const int selected = vm.choose(options);
		if (selected < 0) {
			vm.sayGoodbyeToAgatha();
			break;
		}
		if (selected == 0) {
			byte &results = flags[kOutsideResults];
			vm.say(93, results < 3 ? results : 1 + vm._random.getRandomBit(), true);
			const bool cancelled = results && !talkAboutGhosts(vm);
			if (results < 3)
				++results;
			if (cancelled) {
				vm.sayGoodbyeToAgatha();
				break;
			}
		} else if (options[selected].inventory) {
			vm.askAboutManual(false);
			if (vm._state.room != kCryptExterior)
				return;
		} else {
			vm.say(93, options[selected].variant, true);
			if (options[selected].variant == 10)
				break;
			flags[kAskedOutside] = 1;
		}
	}
	vm.turnAgatha(false);
}

bool Scene1020::talkAboutGhosts(RunawayEngine &vm) {
	while (vm.running()) {
		Common::Array<Choice> options;
		for (uint variant : {0, 1, 4, 6})
			options.push_back({94, variant});
		const int choice = vm.choose(options);
		if (choice < 0 || choice == 3)
			return choice >= 0;
		vm.say(95, options[choice].variant, true);
		if (choice == 2) {
			vm.say(94, 5);
			vm.say(95, 5, true);
			vm.say(94, 6);
			continue;
		}
		if (choice != 1)
			continue;
		vm.say(94, 2);
		vm.say(95, 2, true);
		vm.say(94, 3);
		vm.say(95, 3, true);
		// Agatha can keep this conversation going until Gina cancels.
		for (uint round = 0; vm.running(); ++round) {
			const uint variant = round % 4 * 10;
			options.clear();
			for (uint i = 0; i < 3; ++i)
				options.push_back({96, variant + i});
			if (round >= 3)
				options.push_back({96, 40 + round % 4});
			if (vm.choose(options) < 0)
				return false;
			vm.say(97, variant, true);
		}
	}
	return false;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
