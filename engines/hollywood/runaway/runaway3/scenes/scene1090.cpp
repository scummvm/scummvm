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

class Scene1090 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void init(RunawayEngine &vm) const override;
	void advance(RunawayEngine &vm, bool idle) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 16 && frame == 14; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	uint hotspotLabel(const RunawayEngine &vm, byte spot) const override;
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &vm, byte spot) const override;
	bool takeCursor(const RunawayEngine &, byte spot) const override { return spot == 4 || spot == 7; }
	uint exitDirection(const RunawayEngine &, byte, bool, bool &) const override { return 4; }
	void updateCommands(RunawayEngine &vm) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void resetLuanneDelay(RunawayEngine &vm);
	static void takeManual(RunawayEngine &vm);
	static void giveManual(RunawayEngine &vm);
	static void talkToLuanne(RunawayEngine &vm);
	static void lookAtFridge(RunawayEngine &vm);
};

static const Scene1090 kWorkshopScene;

const Room kScene1090 = {kWorkshop, 1280, 720, 20, "RESOURCE.A09", 0, 1, 3, kWorkshopScene};

void Scene1090::enter(RunawayEngine &vm, uint) const {
	byte *flags = vm._state.flags;
	vm.enter(kWorkshop, Common::Point(515, 719), 0);
	if (!flags[kVisitedWorkshop] && !flags[kLuanneLeft]) {
		flags[kVisitedWorkshop] = 1;
		vm.walkTo(442, 520, 1);
		vm.say(90, 0);
		vm.playMovie("DATAVA13.000");
		vm._npcFrame = 114;
		talkToLuanne(vm);
	} else {
		vm.walkTo(515, 565, 0);
	}
}

void Scene1090::init(RunawayEngine &vm) const {
	vm._stoveFrame = vm._state.flags[kStoveLit] ? 40 : 0;
	vm._luanneCold = vm._luanneShivered = false;
	resetLuanneDelay(vm);
}

void Scene1090::advance(RunawayEngine &vm, bool idle) const {
	RunawayScene::advance(vm, idle);
	const bool lit = vm._state.flags[kStoveLit];
	if (lit) {
		vm._stoveFrame = MIN<uint>(vm._stoveFrame + 1, 40);
	} else if (vm._stoveFrame) {
		vm._stoveFrame -= MIN<uint>(vm._stoveFrame, 2);
		if (!vm._stoveFrame)
			vm._luanneCold = true;
	}

	if (vm._state.flags[kLuanneLeft] || vm._npcFrame >= 104 || vm._animation == 14)
		return;
	const bool canSpeak = !vm._busy && vm._ambientLine < 0;
	// Luanne mutters to herself while working. Her remarks depend on which
	// part of the animation is playing when the timer expires.
	if (canSpeak && !vm._luanneCold && !vm._luanneShivered && (vm._npcFrame < 40 || (vm._npcFrame >= 47 && vm._npcFrame < 65))) {
		if (vm._luanneDelay > RunawayEngine::kFrameTime) {
			vm._luanneDelay -= RunawayEngine::kFrameTime;
		} else {
			if (!vm._npcFrame) {
				static const byte variants[] = {0, 1, 2, 3, 3, 4, 4, 5, 5, 5, 6, 6, 6, 7, 7, 7, 7};
				const uint roll = vm._random.getRandomNumber(19);
				if (roll < 3)
					vm.startAmbientSpeech(35, roll);
				else
					vm.startAmbientSpeech(36, variants[roll - 3]);
			} else if (vm._npcFrame >= 47 && vm._npcFrame <= 49) {
				vm.startAmbientSpeech(35, vm._random.getRandomNumber(2));
			} else {
				vm.startAmbientSpeech(36, vm._random.getRandomNumber(7));
			}
			resetLuanneDelay(vm);
		}
	}

	switch (vm._npcFrame) {
	case 0: {
		if (vm._busy)
			break;
		if (vm._luanneShivered && vm._random.getRandomNumber(2)) {
			vm._luanneShivered = false;
			vm._npcFrame = 86;
			break;
		}
		const uint roll = vm._random.getRandomNumber(99);
		if (vm._luanneCold || roll < (lit ? 5U : 20U)) {
			if (vm._ambientLine < 0) {
				vm._luanneCold = false;
				vm._npcFrame = 65;
			}
		} else if (roll < (lit ? 10U : 25U)) {
			vm._npcFrame = 86;
		} else if (roll < 40 && vm._ambientLine < 0) {
			vm._npcFrame = 40;
		} else if (roll < 70) {
			static const byte work[] = {1, 12, 26};
			vm._npcFrame = work[vm._random.getRandomNumber(2)];
		} else {
			vm._npcFrame = 51;
		}
		break;
	}
	case 10:
	case 24:
	case 38:
	case 49:
	case 63:
	case 102:
		vm._npcFrame = 0;
		break;
	case 43:
		if (vm._busy || vm._luanneCold || !vm._random.getRandomNumber(lit ? 49 : 9))
			vm._npcFrame = 47;
		break;
	case 74:
		vm.playEffect(108 + vm._random.getRandomBit());
		++vm._npcFrame;
		break;
	case 84:
		if (canSpeak)
			vm.startAmbientSpeech(34, 1 + vm._random.getRandomNumber(5));
		vm._luanneShivered = true;
		vm._luanneDelay = (vm._luanneDelay + 20000) / 2;
		vm._npcFrame = 0;
		break;
	default:
		++vm._npcFrame;
		break;
	}
}

void Scene1090::draw(RunawayEngine &vm) const {
	const byte *flags = vm._state.flags;
	vm.drawAnimation(4, vm._animation == 5 ? vm._frame : flags[kGateOpen] ? 28 : 0);
	if (flags[kTookGrinder])
		vm.drawAnimation(6, 0);
	vm.drawAnimation(9, flags[kLuanneLeft]);

	if (!flags[kLuanneLeft]) {
		uint frame = vm._npcFrame;
		if (vm._animation == 14)
			frame = vm._frame;
		else if (vm._speaking && vm._npc && (vm._npcFrame == 154 || vm._npcFrame == 114))
			frame += vm.mouthFrame();
		vm.drawAnimation(15, MIN<uint>(frame, 113));
		vm.drawAnimation(14, frame);
	}

	if (vm._stoveFrame)
		vm.drawAnimation(8, vm._stoveFrame);
	vm.drawAnimation(7, vm._stoveFrame);
	if (vm._companion != 17)
		vm.drawAnimation(17, flags[kGloveState] == 2 ? 61 : 0);
	if (vm._animation == 14 && vm._frame >= 177)
		// Gina starts reaching for the manual ten frames after Luanne.
		vm.drawAnimation(18, vm._frame > 187 ? vm._frame - 187 : 0);
	else if (vm._animation == 14)
		vm.drawPlayer();
	else
		vm.drawActor();
	vm.drawAnimation(11, 0, true);
}

float Scene1090::playerScale(const RunawayEngine &, Common::Point pos) const {
	const float scale = 1.41414f * pos.y + 176.9697f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

bool Scene1090::adjustWalkTarget(RunawayEngine &, Common::Point &target) const {
	target.x = CLIP<int>(target.x, 298, 794);
	return true;
}

byte Scene1090::resolveHotspot(const RunawayEngine &vm, byte spot, byte, Common::Point) const {
	const byte *flags = vm._state.flags;
	if (spot == 2 && flags[kLuanneLeft])
		return 0;
	if (spot == 5 || spot == 6 || spot == 7)
		return !flags[kGateOpen] ? 5 : spot == 5 ? 6 : 7;
	if (spot == 11 || spot == 12)
		return (spot == 12) == (bool)flags[kLuanneLeft] ? 11 : 0;
	return spot;
}

uint Scene1090::hotspotLabel(const RunawayEngine &vm, byte spot) const {
	if (vm._state.flags[kAskedCoffins]) {
		if (spot == 8)
			return 21;
		if (spot == 11)
			return 20;
	}
	return spot;
}

void Scene1090::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kManual && spot == 2) { // Show Luanne the assembly manual.
			vm.walkTo(442, 520, 1);
			if (!flags[kTranslatedManual]) {
				vm.say(31, 0);
				return;
			}
			vm.say(92, 6);
			vm.animate(14, 104, 113);
			vm._npcFrame = 114;
			vm.say(93, 6, true);
			giveManual(vm);
		} else if (spot == 2) { // Give Luanne another item.
			if (item == kPhone || item == kCarKey || item == kPhoto || item == kSunglasses) {
				// Offer Luanne a personal item.
				vm.say(33, 0);
			} else if (flags[kOfferedLuanneItem] < 2) {
				vm.say(32, flags[kOfferedLuanneItem]++);
			} else if (!vm._random.getRandomNumber(4)) {
				vm.speak(17000);
			} else {
				vm.say(32, vm._random.getRandomBit());
			}
		} else if (item == kGlove && spot == 3 && !flags[kGloveState]) { // Put the empty glove in the refrigerator.
			vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
		} else if (item == kGlove && spot == 3 && flags[kGloveState] == 1) { // Freeze the water-filled glove.
			if (!flags[kSeenFridge])
				lookAtFridge(vm);
			vm.walkTo(383, 528, 7);
			vm.say(7, 0);
			vm.animate(16, 0, 14);
			vm.animate(16, 33, 61, 17);
			vm.removeItem(kGlove);
			flags[kGloveState] = 2;
			vm.animate(16, 13, 0);
			vm.say(7, 1);
			vm.walkTo(383, 528, 1);
			vm.say(7, 2, true);
		} else if (item == kUrn && spot == 3) { // Use the urn to collect the frozen glove.
			if (flags[kGloveState] != 2) {
				vm.say(8, flags[kGloveState] < 2 ? 8 : 0);
				return;
			}
			if (!flags[kUrnState]) {
				vm.say(8, 1 + vm._random.getRandomBit());
				return;
			}
			vm.walkTo(383, 528, 7);
			vm.say(8, 3);
			vm.animate(16, 0, 14);
			vm._animation = 16;
			vm._frame = 14;
			vm.say(8, flags[kUrnState] == 2 ? 4 : 7);
			vm.animate(16, 63, 79, 17);
			if (flags[kUrnState] == 2) {
				vm.animate(16, 97, 101, 17);
				vm.animate(16, 102, 135, 17, vm.lineId(8, 5));
				vm.animate(16, 90, 95, 17);
			} else {
				vm.animate(16, 80, 95, 17);
			}
			flags[kGloveState] = flags[kUrnState] = 3;
			vm.playMovie("DATAVA00.000", 342, vm.lineId(8, 6), 48, 97);
			vm.animate(16, 36, 33, 17);
			vm.animate(16, 14, 0);
			vm.walkTo(383, 528, 3);
		} else if (item == kUrn && spot == 9) { // Heat the urn.
			if (flags[kUrnState] < 3)
				vm.speak(15000 + vm._random.getRandomBit() * 10);
			else
				vm.say(20, flags[kAgathaOutside] ? 1 : 0);
		} else if ((item == kCryptKey || item == kCarKey) && spot == 5) { // Try either key on the large door.
			vm.say(13, 0);
		} else if (spot == 3) { // Store another item in the refrigerator.
			if (vm._random.getRandomBit())
				vm.speak(17000);
			else
				vm.say(28, flags[kUrnState] == 3);
		} else if (spot == 4 || spot == 7) { // Leave an item among the tools.
			vm.say(item == kGrinder || item == kFile ? 26 : 27, 0);
		} else if (spot == 9) { // Heat another item.
			vm.say(29, vm._random.getRandomBit());
		} else if (spot == 10) { // Use an item on the anvil.
			if (vm._random.getRandomBit())
				vm.speak(11000 + vm._random.getRandomNumber(3) * 10);
			else
				vm.speak(13000 + vm._random.getRandomNumber(2) * 10);
		} else if (item == kManual && spot == 11) { // Follow the manual to assemble the coffins.
			vm.say(25, flags[kTranslatedManual]);
		} else {
			vm.refuse();
		}
		return;
	}

	switch (spot) {
	case 1: // Return to the service cul-de-sac.
		if (look)
			vm.say(2, vm._random.getRandomBit());
		else {
			vm.walkTo(640, 719, 4);
			vm.enter(kGallery);
		}
		break;
	case 2: // Look at or talk to Luanne.
		if (look)
			vm.say(3, vm._random.getRandomBit());
		else {
			vm.walkTo(442, 520, 1);
			talkToLuanne(vm);
		}
		break;
	case 3: // Open the refrigerator or retrieve the frozen glove.
		if (look)
			lookAtFridge(vm);
		else if (flags[kGloveState] == 2)
			vm.repeatLine(kTriedFridge, 6, 2, 3);
		else if (!flags[kSeenFridge]) {
			lookAtFridge(vm);
			vm.say(6, 0);
		} else
			vm.say(6, flags[kGloveState] == 3 ? 2 : vm._random.getRandomBit());
		break;
	case 4: // Search the tools for the file.
		vm.walkTo(904, 582, 3);
		if (flags[kTookFile]) {
			vm.repeatLine(look ? kCheckedTools : kTriedTools, look ? 9 : 10, 3, 2);
		} else if (look) {
			if (!flags[kSeenTools])
				vm.say(9, 0);
			vm.say(9, 1);
			flags[kSeenTools] = 1;
		} else {
			vm.say(flags[kSeenTools] ? 10 : 9, 0);
			if (flags[kLuanneLeft])
				vm.reachForItem(false);
			else
				vm.animate(13, 0, -1, 12);
			vm.take(kFile, vm.lineId(10, 1));
			if (flags[kLuanneLeft])
				vm.reachForItem(true);
			flags[kTookFile] = 1;
			vm.walkTo(740, 530, 5);
		}
		break;
	case 5: // Inspect or open the large door.
		vm.walkTo(390, 483, 7);
		if (look) {
			vm.say(11, flags[kLuanneLeft] ? 4 : !flags[kAskedGate] ? vm._random.getRandomBit() : flags[kAskedTools] ? 3 : 2);
		} else if (flags[kLuanneLeft]) {
			vm.say(12, 4);
			vm.animate(5);
			flags[kGateOpen] = 1;
		} else if (!flags[kAskedGate] && !flags[kTriedGate]) {
			vm.speak(5000);
			vm.animate(5, 0, 4);
			vm.say(12, 0, true);
			vm.animate(5, 4, 0);
			vm.say(12, 1);
			flags[kTriedGate] = 1;
		} else {
			vm.say(12, 2 + vm._random.getRandomBit());
		}
		break;
	case 6: // Inspect or close the large door.
		vm.say(look ? 11 : 50, look ? 4 : 0);
		break;
	case 7: // Search the tools for the circular saw.
		vm.walkTo(390, 483, 7);
		if (look || !flags[kSeenGrinder]) {
			if (flags[kTookGrinder]) {
				vm.say(14, vm._random.getRandomBit() ? 3 : 1);
			} else if (flags[kAskedTools]) {
				vm.say(14, 0);
			} else {
				vm.say(14, 1);
				vm.say(14, 2);
			}
			flags[kSeenGrinder] = 1;
		}
		if (!look && !flags[kTookGrinder]) {
			vm.reachForItem(false);
			flags[kTookGrinder] = 1;
			vm.take(kGrinder, vm.lineId(15, 0));
			vm.reachForItem(true);
		} else if (!look)
			vm.speak(18000);
		break;
	case 8: // Inspect or take the assembly manual.
		if (look)
			vm.say(16, flags[kLuanneLeft] ? 3 : flags[kGotManual] ? 2 : flags[kAskedCoffins]);
		else
			vm.say(17, flags[kLuanneLeft] ? 2 : flags[kGotManual]);
		break;
	case 9: // Inspect or switch the heater on or off.
		if (look)
			vm.repeatLine(flags[kStoveLit] ? kSeenStove : kSeenFire, 18, 2, flags[kStoveLit] ? 0 : 2);
		else {
			vm.walkTo(761, 546, 3);
			vm.animate(10, 0, 9);
			flags[kStoveLit] ^= 1;
			vm.animate(10, 10, 18);
		}
		break;
	case 10: // Inspect or use the anvil.
		if (look)
			vm.say(21, vm._random.getRandomBit());
		else if (flags[kTriedAnvil] == 2) {
			vm.speak(23000);
			flags[kTriedAnvil] = 0;
		} else
			vm.say(22, flags[kTriedAnvil]++);
		break;
	case 11: // Inspect the boxes or assemble the coffins.
		if (look)
			vm.say(23, flags[kLuanneLeft] ? 2 + vm._random.getRandomBit() : flags[kAskedCoffins]);
		else if (!flags[kAskedCoffins])
			vm.say(24, 0);
		else if (vm._cemeteryCommands.coffins)
			vm.say(24, flags[kLuanneLeft] || vm._random.getRandomBit() ? 3 : 0);
		else
			vm.say(24, 1 + vm._random.getRandomBit());
		break;
	}
}

Verb Scene1090::defaultVerb(const RunawayEngine &, byte spot) const {
	if (spot == 2)
		return kTalk;
	return spot == 1 ? kGo : kLook;
}

void Scene1090::updateCommands(RunawayEngine &vm) const {
	byte *flags = vm._state.flags;
	RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (flags[kAskedCoffins])
		actions.coffins = vm._random.getRandomBit();
}

ActionCaption Scene1090::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	const RunawayEngine::CemeteryCommands &actions = vm._cemeteryCommands;
	if (verb == kUse && spot == 9)
		return ActionCaption(flags[kStoveLit] ? 22 : 21, verb);
	if (verb == kUse && spot == 3)
		return ActionCaption(flags[kGloveState] == 2 ? 20 : 25, verb);
	if (spot == 11 && flags[kAskedCoffins])
		return ActionCaption(verb == kLook ? 26 : 23 + actions.coffins, verb);
	return ActionCaption(spot, verb);
}

ItemCaption Scene1090::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	const byte *flags = vm._state.flags;
	uint target = spot;
	uint action = item;
	if (spot == 2)
		target = 20;
	else if (spot == 3 && item == kUrn)
		target = flags[kGloveState] == 2 ? 16 : 15;
	else if (spot == 3 && item != kGlove)
		target = 18;
	else if (spot == 4 || spot == 7)
		target = 17;
	else if (spot == 9 && item != kGlove)
		target = 19;
	else if (spot == 10)
		target = 21;
	else
		return RunawayScene::itemCaption(vm, spot, item);
	action = 20;
	return vm._strings.caption(3, roomNumber(kWorkshop), target, action);
}

void Scene1090::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (reverse) {
		if (chunk == 16) {
			if (frame == 34)
				vm.playEffect(102);
			if (frame == 3 || !frame)
				vm.playFootstep();
		}
		return;
	}

	static const AnimationCue cues[] = {
		{5, 7, 111}, {10, 3, 0}, {10, 10, 100}, {10, 18, 0},
		{13, 13, 0}, {13, 24, 107}, {13, 30, 0},
		{16, 12, 0}, {16, 38, 101}, {16, 57, 102},
		{16, 67, 101}, {16, 79, 103}, {16, 84, 104}, {16, 113, 106}
	};
	if (vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame))
		return;
	if (chunk == 14 && frame == 137)
		vm.playEffect(108 + vm._random.getRandomBit());
}

void Scene1090::resetLuanneDelay(RunawayEngine &vm) {
	// The original varies the interval by up to four seconds either side of twenty.
	const int offset = vm._random.getRandomNumber(4);
	vm._luanneDelay = (20 + (vm._random.getRandomBit() ? offset : -offset)) * 1000;
}

void Scene1090::takeManual(RunawayEngine &vm) {
	vm.animate(14, 177, 198);
	vm._npcFrame = 114;
	vm.take(kManual, vm.lineId(93, 4));
	vm.say(93, 5, true);
	vm._state.flags[kGotManual] = 1;
}

void Scene1090::giveManual(RunawayEngine &vm) {
	vm.animate(19, 0, 9);
	vm.removeItem(kManual);
	vm._state.flags[kLuanneLeft] = 1;
	vm.stopRoomAudio();
	vm.playMovie("DATAVA08.000");
	vm.enter(kWorkshop, Common::Point(515, 719), 0);
	vm.walkTo(515, 565, 0);
	vm.say(0, 0);
}

void Scene1090::talkToLuanne(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	if (flags[kTalkedLuanne]) {
		const uint greeting = flags[kAskedErnie] && vm._random.getRandomBit() ? 10 : 11;
		vm.say(90, greeting);
		vm.animate(14, 104, 113);
		vm._npcFrame = 114;
		vm.say(91, greeting, true);
	}
	flags[kTalkedLuanne] = 1;

	Common::Array<Choice> topics;
	topics.push_back({92, flags[kAskedCoffins] ? 2U : 0U});
	if (flags[kAskedInstructions])
		topics.push_back({92, !flags[kGotManual] ? 3U : flags[kTranslatedManual] ? 6U : 22U});
	topics.push_back({92, flags[kAskedErnie] ? 21U : 20U});
	topics.push_back({92, flags[kAskedGate] ? 26U : 24U});
	topics.push_back({92, 30});

	// Luanne rests her hands on her hips during follow-up questions.
	auto changePose = [&](bool handsOnHips) {
		if (handsOnHips && vm._npcFrame == 114) {
			vm.animate(14, 148, 153);
			vm._npcFrame = 154;
		} else if (!handsOnHips && vm._npcFrame == 154) {
			vm.animate(14, 153, 148);
			vm._npcFrame = 114;
		}
	};
	auto gesture = [&]() {
		vm.animate(14, 133, 146);
		vm._npcFrame = 114;
	};
	bool cancelled = false;
	while (vm.running() && !topics.empty()) {
		const int topic = vm.chooseTopic(topics);
		if (topic < 0) {
			cancelled = true;
			break;
		}
		if (topic == 30) {
			const bool first = !flags[kLuanneGoodbye] || (flags[kLuanneGoodbye] == 2 && !vm._random.getRandomNumber(3));
			vm.say(93, first ? 31 : 33, true);
			if (first)
				vm.say(93, 32, true);
			if (flags[kLuanneGoodbye] < 2)
				++flags[kLuanneGoodbye];
			break;
		}
		if (topic == 22) {
			vm.say(93, 22 + flags[kAskedJob], true);
			flags[kAskedJob] = 1;
		} else {
			vm.say(93, topic, true);
		}
		if (topic == 3) {
			takeManual(vm);
			continue;
		}
		if (topic == 6) {
			giveManual(vm);
			return;
		}

		Common::Array<Choice> options;
		if (topic == 0 || topic == 2) {
			if (!topic) {
				gesture();
				vm.say(93, 1, true);
				flags[kAskedCoffins] = 1;
			}
			for (uint variant : {0, 4, 10, 12})
				options.push_back({94, variant});
		} else if (topic == 20 || topic == 21) {
			flags[kAskedErnie] = 1;
			for (uint variant : {20, 22, 23, 24, 26})
				options.push_back({94, variant});
		} else if (topic == 24 || topic == 26) {
			if (topic == 24 && flags[kStoveLit])
				vm.say(93, 25, true);
			flags[kAskedGate] = 1;
			options.push_back({94, 30});
			options.push_back({94, 32U + (flags[kAskedGateTopic] < 3 ? flags[kAskedGateTopic] : vm._random.getRandomNumber(2))});
			options.push_back({94, 35});
		} else {
			if (!flags[kAskedCareer] || vm._random.getRandomBit())
				options.push_back({94, 40});
			for (uint variant : {43, 44, 50, 51})
				options.push_back({94, variant});
		}

		changePose(true);
		while (vm.running() && !options.empty()) {
			const int question = vm.chooseTopic(options);
			if (question < 0) {
				cancelled = true;
				break;
			}
			if (question == 3) {
				vm.say(93, 3, true);
				takeManual(vm);
				break;
			}
			if (question == 35)
				break;
			if (question == 50)
				vm.say(93, 22, true);
			else if (question != 0 && question != 44)
				vm.say(95, question == 51 ? 52 : question, true);
			switch (question) {
			case 0:
				if (flags[kAskedToLeave]) {
					vm.say(95, 2, true);
				} else {
					vm.say(95, 0, true);
					vm.say(95, 1, true);
				}
				flags[kAskedToLeave] ^= 1;
				vm.say(94, 3);
				break;
			case 4:
				vm.say(95, 5 + vm._random.getRandomBit(), true);
				break;
			case 10:
				gesture();
				vm.say(95, 11, true);
				changePose(true);
				flags[kAskedInstructions] = 1;
				if (!flags[kGotManual]) {
					// The same question can already be in the main menu.
					for (uint i = 0; i < topics.size(); ++i) {
						if (topics[i].variant == 3) {
							topics.remove_at(i);
							break;
						}
					}
					options.insert_at(options.size() - 1, Choice(92, 3));
				}
				break;
			case 20:
				vm.say(95, 21, true);
				break;
			case 24:
				gesture();
				vm.say(95, 25, true);
				changePose(true);
				break;
			case 30:
				flags[kAskedTools] = 1;
				vm.say(94, 31);
				vm.say(95, 31, true);
				break;
			case 32:
			case 33:
			case 34:
				if (flags[kAskedGateTopic] < 3)
					++flags[kAskedGateTopic];
				break;
			case 40:
				vm.say(94, 41);
				vm.say(95, 41, true);
				vm.say(94, 42);
				flags[kAskedCareer] = 1;
				break;
			case 43:
				gesture();
				vm.say(95, 55, true);
				changePose(true);
				break;
			case 44:
				if (flags[kAskedErnie]) {
					vm.say(95, 46, true);
				} else {
					vm.say(95, 44, true);
					vm.say(95, 45, true);
				}
				break;
			}
			if (question == 12 || question == 26 || question == 51)
				break;
		}
		changePose(false);
		if (cancelled)
			break;
	}
	if (cancelled) {
		const uint farewell = vm._random.getRandomBit() * 2;
		vm.say(98, farewell);
		const bool polite = vm.hasRestoredLines(vm.lineId(99, 1)) && !vm._random.getRandomNumber(2);
		vm.say(99, polite ? 1 : farewell, true);
	}
	vm.animate(14, 113, 104);
	vm._npcFrame = 0;
}

void Scene1090::lookAtFridge(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	vm.walkTo(383, 528, 7);
	if (!flags[kSeenFridge] || flags[kGloveState] == 2) {
		vm.animate(16, 0, 14);
		vm._animation = 16;
		vm._frame = 14;
		vm.say(5, flags[kSeenFridge] ? 5 : 0);
		vm.animate(16, 14, 0);
		if (!flags[kSeenFridge]) {
			vm.say(5, 1, true);
			vm.walkTo(383, 528, 1);
			vm.say(5, 2);
			vm.say(5, 3, true);
			vm.say(5, 4, true);
			flags[kSeenFridge] = 1;
		}
	} else {
		vm.say(5, flags[kGloveState] < 2 ? 8 : 6 + vm._random.getRandomBit());
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
