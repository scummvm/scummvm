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

class Scene1030 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 6; }
	uint exitDirection(const RunawayEngine &, byte spot, bool, bool &) const override { return spot == 1 ? 3 : 4; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static bool talkAboutCable(RunawayEngine &vm);
	static bool talkAboutCrypt(RunawayEngine &vm);
	static void talkToAgatha(RunawayEngine &vm);
};

static const Scene1030 kCryptScene;

const Room kScene1030 = {kCrypt, 1280, 720, 13, "RESOURCE.A03", 0, 1, 3, kCryptScene};

void Scene1030::enter(RunawayEngine &vm, uint) const {
	byte *flags = vm._state.flags;
	if (vm._state.room == kBasement || vm._state.room == kAngel) {
		const bool stairs = vm._state.room == kBasement;
		vm.enter(kCrypt, stairs ? Common::Point(1028, 431) : Common::Point(721, 450), stairs ? 5 : 0);
		if (stairs)
			vm.animate(9);
		else
			vm.animate(7, 3, 0);
		if (stairs && flags[kAgathaLeft]) {
			vm.say(0, 1);
			flags[kAgathaLeft] = 0;
		}
		if (flags[kAngelFell] && !vm.hasItem(kBollard)) {
			vm.say(0, 10);
			vm.walkTo(650, 495, 5);
			vm.reachForItem(false);
			vm.take(kBollard, vm.lineId(0, 11));
			vm.reachForItem(true);
		}
		return;
	}
	vm.enter(kCrypt, Common::Point(650, 719), 0);
	if (flags[kMetAgatha] && !flags[kTalkedAgatha] && !flags[kAgathaOutside]) {
		vm.walkTo(477, 592, 7);
		talkToAgatha(vm);
	} else {
		vm.walkTo(668, 585, 0);
		if (!flags[kVisitedCrypt] && !flags[kMetAgatha]) {
			vm.say(0, 0);
			vm.say(0, 2);
			vm.say(0, 3);
			flags[kVisitedCrypt] = 1;
			vm.enter(kCryptExterior);
			return;
		}
	}
	flags[kVisitedCrypt] = 1;
}

void Scene1030::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	if (!vm._busy)
		vm.advanceAgatha();
}

void Scene1030::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	const bool agatha = flags[kMetAgatha] && !flags[kAgathaOutside];
	if (flags[kAngelFell])
		vm.drawAnimation(10, vm.hasItem(kBollard) ? 1 : 0);
	if (flags[kTakenTorch])
		vm.drawAnimation(6, 0);
	if (vm._animation == 11)
		vm.drawPlayer();
	else
		vm.drawActor();
	if (agatha)
		vm.drawAgatha();
	vm.drawAnimation(4, 0, true);
	vm.drawAnimation(5, 0, true);
}

float Scene1030::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < 451)
		scale = 2.89474f * pos.y - 697.63159f;
	else if (pos.y < 629)
		scale = 2.13483f * pos.y - 355.67416f;
	else
		scale = 1.875f * pos.y - 192.5f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene1030::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (flags[kMetAgatha] && !flags[kAgathaOutside]) {
		if (spot == 12 || spot == 13)
			return 4;
		if (spot == 7)
			return 0;
	} else {
		if (spot == 4)
			return 0;
		if (spot == 12 || spot == 13)
			return spot == 12 ? 7 : 8;
	}
	return spot;
}

uint Scene1030::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	if (vm._state.flags[kAskedCable] && spot == 11)
		return 12;
	return spot;
}

void Scene1030::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (spot == 4 && item == kTorch) // Return the flashlight to Agatha.
			vm.say(22, 0);
		else if (spot == 4 && item == kManual) // Ask Agatha about the manual.
			vm.askAboutManual(true);
		else if (spot == 4 && (item == kStrap || item == kOtherStrap || item == kGrinder || item == kLongGrinder))
			// Use a strap or circular saw on Agatha.
			vm.say(21, 0);
		else if (spot == 4) // Offer Agatha another item.
			vm.speak(vm._random.getRandomBit() ? 22010 : 17000);
		else if (vm._restoredContent && spot == 6 && item == kTorch) // Put the flashlight back with the tools.
			vm.say(73, 0);
		else if ((spot == 8 || spot == 9) && item == kTorch) // Shine the flashlight on a tomb.
			vm.say(26, 0);
		else if ((spot == 8 || spot == 9) && (item == kBollard || item == kProp)) {
			// Smash or pry open a tomb with the bollard or jack.
			if (flags[kTombAction])
				vm.say(27, 0);
			else
				vm.speak(21000);
		} else if ((spot == 8 || spot == 9) && (item == kBasket || item == kLongGrinder))
			// Use the basket or extended saw on a tomb.
			vm.say(28, 0);
		else if (spot == 11 && item == kUrn && flags[kUrnState] == 3) // Cool the cable with the frozen glove.
			vm.inventoryLine(51, vm._random.getRandomBit());
		else
			vm.refuse();
		return;
	}
	switch (spot) {
	case 1: // Look or go down the stairs.
		if (look)
			vm.say(2, flags[kVisitedBasement] ? 1 + vm._random.getRandomBit() : 0);
		else {
			vm.walkTo(1028, 431, 1);
			vm.animate(8);
			vm.enter(kBasement);
		}
		break;
	case 2: // Look at the door or leave the crypt.
		if (look)
			vm.say(4, vm._random.getRandomBit());
		else {
			vm.walkTo(650, 719, 4);
			vm.enter(kCemeteryPath);
		}
		break;
	case 3: // Look through the skylight into the basement.
		if (look) {
			vm.say(31, flags[kVisitedBasement] ? vm._random.getRandomBit() : 0);
		} else {
			vm.walkTo(721, 450, 0);
			vm.animate(7);
			vm.enter(kAngel);
			vm.animate(3, 0, 10);
			if (!flags[kSeenAngel]) {
				vm.say(0, flags[kVisitedBasement] ? 1 : 0);
				flags[kSeenAngel] = 1;
			}
		}
		break;
	case 4: // Look at or talk to Agatha.
		if (look)
			vm.repeatLine(kSeenAgatha, 5, 3);
		else {
			vm.walkTo(477, 592, 7);
			talkToAgatha(vm);
		}
		break;
	case 6: // Search Agatha's tools for the flashlight.
		if (look) {
			vm.say(9, flags[kTakenTorch] ? 1 : 0);
		} else if (flags[kTakenTorch]) {
			vm.say(10, 4);
		} else {
			vm.say(10, 0);
			if (flags[kMetAgatha] && !flags[kAgathaOutside]) {
				vm.walkTo(477, 592, 7);
				vm.say(10, 2);
				vm.turnAgatha(true);
				vm.say(10, 3, true);
				vm.turnAgatha(false);
			}
			vm.walkTo(392, 636, 7);
			vm.reachForItem(false);
			flags[kTakenTorch] = 1;
			vm.take(kTorch, vm.lineId(10, 1));
			vm.reachForItem(true);
		}
		break;
	case 7: // Read or tear off the inscription.
		vm.walkTo(333, 553, 0);
		if (!look)
			vm.say(14, 0);
		else if (!flags[kSeenInscription]) {
			vm.say(13, 0);
			flags[kSeenInscription] = 1;
		} else {
			vm.say(13, flags[kSeenInscription] == 1 ? 2 : 3 + vm._random.getRandomBit());
			flags[kSeenInscription] = 2;
		}
		break;
	case 8: // Inspect or open the tomb.
	case 9: // Inspect or open the other tomb.
		if (!look)
			vm.say(16, vm._random.getRandomNumber(2));
		else if (spot == 9 && vm._random.getRandomBit())
			vm.say(17, vm._random.getRandomBit());
		else
			vm.say(15, vm._random.getRandomNumber(2));
		break;
	case 11: // Inspect, grab or climb the cable.
		vm.cableAction(verb);
		break;
	}
}

Verb Scene1030::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 4)
		return kTalk;
	return spot == 1 || spot == 2 || spot == 3 ? kGo : kLook;
}

void Scene1030::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	flags[kTombAction] ^= 1;
}

ActionCaption Scene1030::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kUse && spot == 11) {
		const uint command = vm.cableCommand();
		return ActionCaption(command == 1 ? 12 : command == 2 ? 14 : 13, verb);
	}
	return ActionCaption(spot, verb);
}

ItemCaption Scene1030::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	const bool strap = item == kStrap || item == kOtherStrap;
	const bool grinder = item == kGrinder || item == kLongGrinder;
	uint target = spot;
	uint action = item;
	if (spot == 4 && item != kManual && item != kTorch)
		action = strap ? kStrap : grinder ? kGrinder : 20;
	if (spot == 8 || spot == 9) {
		if (item == kTorch)
			target = 8;
		else if (item == kProp || item == kBollard) {
			target = flags[kTombAction] ? 13 : 12;
			action = 20;
		}
	}
	return vm._strings.caption(3, roomNumber(kCrypt), target, action);
}

void Scene1030::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse)
		return;

	static const AnimationCue cues[] = {
		{8, 6, 0}, {8, 12, 0}, {8, 17, 0},
		{9, 2, 0}, {9, 10, 0}, {9, 16, 0}, {9, 21, 0}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

bool Scene1030::talkAboutCable(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	flags[kAskedCable] = 1;
	vm.say(93, 2, true);
	while (vm.running()) {
		Common::Array<Choice> options;
		if (!flags[kAskedGhost])
			options.push_back({94, 20});
		if (!flags[kAskedMachine])
			options.push_back({94, 21});
		if (!flags[kAskedSpirits])
			options.push_back({94, 23});
		options.push_back({94, 24});
		const int choice = vm.choose(options);
		if (choice < 0 || options[choice].variant == 24)
			return choice >= 0;
		const uint question = options[choice].variant;
		vm.say(95, question, true);
		if (question == 20)
			flags[kAskedGhost] = 1;
		else if (question == 21)
			flags[kAskedMachine] = 1;
		else
			flags[kAskedSpirits] = 1;
	}
	return false;
}

bool Scene1030::talkAboutCrypt(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	vm.say(93, flags[kAskedAgatha] ? 1 : 0, true);
	flags[kAskedAgatha] = 1;
	while (vm.running()) {
		Common::Array<Choice> options;
		if (!flags[kAskedHistory])
			options.push_back({94, 0});
		options.push_back({94, flags[kAskedBrothers] ? 5U : 3U});
		if (flags[kAskedBrothers])
			options.push_back({94, 10});
		options.push_back({94, 15});
		options.push_back({94, 16});
		const int selected = vm.choose(options);
		if (selected < 0)
			return false;
		switch (options[selected].variant) {
		case 0:
			vm.say(95, 0, true);
			vm.say(95, 1, true);
			vm.say(94, 2);
			vm.say(95, 2, true);
			flags[kAskedHistory] = 1;
			break;
		case 3:
		case 5: {
			if (!flags[kAskedBrothers])
				vm.say(95, 3, true);
			vm.say(95, 4, true);
			flags[kAskedBrothers] = 1;
			// Gina can interrupt the story of the Kilgore brothers at each pause.
			static const Choice questions[][2] = {
				{{96, 0}, {96, 2}}, {{96, 10}, {90, 13}}, {{96, 20}, {96, 21}}, {{96, 25}, {96, 26}},
				{{96, 30}, {96, 31}}, {{96, 35}, {96, 36}}, {{96, 40}, {96, 41}}, {{90, 45}, {96, 46}}
			};
			static const Choice answers[] = {
				{97, 0}, {97, 11}, {97, 20}, {97, 25}, {97, 30}, {91, 35}, {97, 40}, {97, 45}
			};
			for (uint i = 0; i < ARRAYSIZE(questions) && vm.running(); ++i) {
				Common::Array<Choice> replies;
				replies.push_back(questions[i][0]);
				replies.push_back(questions[i][1]);
				const int choice = vm.choose(replies);
				if (choice < 0)
					return false;
				if (choice == 1) {
					if (i == 7) {
						vm.say(97, 46, true);
						vm.say(96, 47);
					}
					break;
				}
				vm.say(answers[i].row, answers[i].variant, true);
				if (i == 0) {
					vm.say(97, 1, true);
					flags[kHeardHistory] = 1;
				} else if (i == 1) {
					vm.playMusicCue(141);
					vm.say(97, 12, true);
				} else if (i == 2) {
					flags[kHeardMurder] = 1;
				} else if (i == 3) {
					vm.playMusicCue(145);
				}
			}
			break;
		}
		case 10:
			vm.say(95, 10, true);
			vm.say(95, 11, true);
			break;
		case 15:
			vm.say(95, 15, true);
			break;
		default:
			return true;
		}
	}
	return false;
}

void Scene1030::talkToAgatha(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	const uint greeting = flags[kTalkedAgatha] ? 10 + vm._random.getRandomBit() : 0;
	vm.say(90, greeting);
	vm.turnAgatha(true);
	vm.say(91, greeting, true);
	if (!flags[kTalkedAgatha]) {
		vm.animate(11, 193, 197, -1, vm.lineId(90, 1));
		vm._npcFrame = 198;
		vm.say(91, 1, true);
		vm.animate(11, 197, 193, -1, vm.lineId(90, 2));
		vm._npcFrame = 174;
		vm.say(91, 2, true);
	}
	while (vm.running()) {
		Common::Array<Choice> options;
		options.push_back({92, 0});
		options.push_back({92, 2});
		if (flags[kTalkedAgatha])
			options.push_back({92, flags[kAskedResults] ? 5U : 3U});
		if (vm.hasItem(kManual) && !flags[kTranslatedManual])
			options.push_back({92, vm.manualQuestion(), true});
		options.push_back({92, 35});
		const int selected = vm.choose(options);
		if (selected < 0) {
			vm.sayGoodbyeToAgatha();
			break;
		}
		if (selected < 2) {
			const bool back = selected == 0 ? talkAboutCrypt(vm) : talkAboutCable(vm);
			if (!back) {
				vm.sayGoodbyeToAgatha();
				break;
			}
		} else if (options[selected].inventory) {
			vm.askAboutManual(false);
		} else if (options[selected].variant != 35) {
			if (!flags[kAskedResults]) {
				vm.say(93, 3, true);
				vm.say(92, 4);
				vm.say(93, 4, true);
				flags[kAskedResults] = 1;
			} else {
				const uint response = flags[kAskedResults] == 1 ? 5 : 5 + vm._random.getRandomNumber(3);
				vm.say(93, response, true);
				if (response == 8) {
					vm.say(92, 15);
					vm.say(93, 15, true);
				}
				flags[kAskedResults] = 2;
			}
		} else {
			vm.say(93, 35, true);
			break;
		}
	}
	flags[kTalkedAgatha] = 1;
	vm.turnAgatha(false);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
