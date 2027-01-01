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

#include "common/file.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

class Scene5030 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entrance) const override;
	void draw(RunawayEngine &vm) const override;
	bool speechPose(int animation, uint frame) const override { return animation == 9 && frame == 16; }
	float playerScale(const RunawayEngine &vm, Common::Point pos) const override;
	byte hotspotAt(const RunawayEngine &vm, Common::Point pos, int &right) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const override;
	void turnAround(RunawayEngine &vm, Common::Point) const override { turnInTent(vm); }
	void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const override;
	Verb defaultVerb(const RunawayEngine &, byte spot) const override { return spot == 1 ? kGo : kLook; }
	Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const override;
	uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const override;
	ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const override;
	ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const override;
	void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const override;

private:
	static void turnInTent(RunawayEngine &vm);
	static void useLaptop(RunawayEngine &vm, bool grenade);
	static void usePhone(RunawayEngine &vm);
};

static const Scene5030 kTentScene;

const Room kScene5030 = {kTent, 1280, 1440, 16, "RESOURCE.F03", 0, 1, 3, kTentScene};

void Scene5030::enter(RunawayEngine &vm, uint entrance) const {
	if (entrance == kChapterOpening) {
		vm.enter(kTent, Common::Point(530, 606), 4);
	} else {
		vm.enter(kTent, Common::Point(62, 606), 3);
		vm.walkTo(140, 606, 3);
	}
}

void Scene5030::draw(RunawayEngine &vm) const {
	if (!vm._camera.y) {
		const uint frame = vm._time / RunawayEngine::kFrameTime;
		vm.drawAnimation(6, frame % 76);
		vm.drawAnimation(7, frame % 76);
		vm.drawAnimation(8, frame % 100);
		vm.drawActor();
	} else {
		const uint frame = vm._animation == 12 ? vm._frame : 0;
		vm.drawAnimation(14, frame);
		if (vm._animation == 12) {
			vm.drawAnimation(12, vm._speaking && !vm._npc ? 18 + vm.mouthFrame() : frame);
			vm.drawAnimation(5, 0, true);
			vm.drawAnimation(13, frame);
			vm.drawAnimation(15, frame);
		} else {
			const bool behindDesk = vm._state.position.y < 1313;
			if (behindDesk)
				vm.drawActor();
			vm.drawAnimation(5, 0, true);
			vm.drawAnimation(13, 0);
			if (vm._animation != 9)
				vm.drawAnimation(10, 0);
			if (!behindDesk)
				vm.drawActor();
		}
	}
	vm.drawAnimation(4, 0, true);
}

float Scene5030::playerScale(const RunawayEngine &, Common::Point pos) const {
	float scale;
	if (pos.y < RunawayEngine::kHeight)
		scale = -0.16043f * pos.x + 3.72549f * pos.y - 1497.701f;
	else if (pos.y < 1376)
		scale = 1.03306f * pos.y - 421.488f;
	else
		scale = 1.6129f * pos.y - 1220.968f;
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

byte Scene5030::hotspotAt(const RunawayEngine &vm, Common::Point pos, int &right) const {
	if (pos.y >= (vm._camera.y ? RunawayEngine::kHeight + 105 : 105)) {
		const int edge = vm._camera.y ? 631 : 898;
		if (pos.x < edge) {
			right = MIN(right, edge - vm._camera.x);
			if (vm._camera.y)
				return RunawayEngine::kTurnAround;
		} else if (!vm._camera.y) {
			return RunawayEngine::kTurnAround;
		}
	}
	return 0;
}

byte Scene5030::resolveHotspot(const RunawayEngine &, byte spot, byte, Common::Point) const {
	if (spot == 8)
		return 0;
	return spot;
}

void Scene5030::performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {
	byte *flags = vm._state.flags;
	const bool look = verb == kLook;
	if (spot == 1) { // Look outside or leave the tent.
		if (item == kTrantonite || (item == kCoconut && flags[kCoconutState] >= 2)) {
			// Throw the trantonite or disguised coconut outside.
			vm.inventoryLine(50, 36);
		} else if (item) { // Throw another item out of the tent.
			const uint roll = vm._random.getRandomNumber(99);
			vm.inventoryLine(50, item == kCoconut ? 3 : roll < 33 ? 0 : roll < 66 ? 2 : 3);
		} else if (look) {
			vm.say(2, vm._random.getRandomBit());
		} else {
			if (!flags[kSeenTentExit]) {
				vm.say(1, 0);
				flags[kSeenTentExit] = 1;
			}
			vm.walkTo(62, 606, 7);
			vm.enter(kCamp);
		}
	} else if (spot >= 2 && spot <= 4) { // Interact with Gina, Tarantula or Brian.
		static const int x[] = {492, 457, 469};
		static const byte facing[] = {1, 7, 0};
		if (!item)
			vm.walkTo(x[spot - 2], 587, facing[spot - 2]);
		if (item == kGrenade) { // Throw the grenade at one of the captives.
			if (flags[kGrenadeUSB])
				vm.say(10, 1);
			else
				vm.say(10 + 4 * (spot - 2), 0);
		} else if (item == kBootGun || item == kBeltGun || item == kKnife || item == kArmyMachete) {
			// Use a gun, knife or machete on a captive.
			if (spot == 2 && flags[kTriedWeaponOnGina] && vm._random.getRandomBit())
				vm.inventoryLine(50, 10);
			else if (spot == 3 && vm._random.getRandomBit())
				vm.inventoryLine(50, 15);
			else
				vm.say(10 + 4 * (spot - 2), 0);
			if (spot == 2)
				flags[kTriedWeaponOnGina] = 1;
		} else if (item == kCoconut && flags[kCoconutState] < 2) { // Offer a captive the coconut.
			vm.say(13 + 4 * (spot - 2), 0);
		} else if (item == kTrantonite || item == kCoconut) { // Offer the trantonite or its imitation.
			vm.say(spot == 3 ? 16 : 12, 0);
		} else if (item == kGlue) { // Use glue on a captive.
			vm.say(22, 0);
		} else if (item) {
			vm.refuse();
		} else if (!look) { // Talk to Gina, Tarantula or Brian.
			static const Flag talked[] = {kTalkGina, kTalkTarantula, kTalkBrian};
			static const byte first[] = {25, 20, 30};
			static const byte second[] = {85, 60, 70};
			byte &seen = flags[talked[spot - 2]];
			const uint roll = seen ? vm._random.getRandomNumber(99) : 0;
			vm.say(2 * spot + 1, roll < first[spot - 2] ? 0 : roll < second[spot - 2] ? 1 : 2);
			seen = 1;
		} else if (spot == 4) { // Check on Brian as the plan progresses.
			const uint progress = flags[kOpenedCapsule] + flags[kAskedMission] + flags[kAskedGlue] +
				(vm.hasItem(kCoconut) || flags[kGaveCoconut]) + flags[kCoconutState] + flags[kGaveCoconut] +
				flags[kGrenadeUSB] + flags[kEvidence];
			const uint variant = progress ? (progress - 1) / 2 : 0;
			// DATAVD28 is missing from the Spanish release, but all five voice lines exist.
			if (Common::File::exists("DATAVD28.000"))
				vm.playMovie("DATAVD28.000", 1 + variant * 76, vm.lineId(8, variant), 75, 75);
			else
				vm.say(8, variant);
		} else if (spot == 2) { // Look at Gina.
			const uint roll = flags[kSeenGina] ? vm._random.getRandomNumber(99) : 0;
			vm.playMovie("DATAVD26.000", 0, vm.lineId(4, roll < 40 ? 0 : roll < 80 ? 1 : 2));
			flags[kSeenGina] = 1;
		} else { // Look at Tarantula.
			const uint roll = flags[kSeenTarantula] ? vm._random.getRandomNumber(99) : 0;
			// The remark about waking up is shared with Gina's close-up.
			vm.playMovie("DATAVD27.000", 0, roll < 20 ? vm.lineId(4, 2) : vm.lineId(6, roll >= 60));
			flags[kSeenTarantula] = 1;
		}
	} else if (spot == 5) { // Inspect or open the capsule.
		if (item == kGrenade) { // Fit the grenade into the capsule to make a USB device.
			if (!flags[kOpenedCapsule]) {
				vm.say(25, 0);
				return;
			}
			if (flags[kGrenadeUSB]) {
				vm.say(25, 4);
				return;
			}
			vm.say(25, 1);
			vm.walkTo(469, 587, 0);
			vm.playMovie("DATAVD23.000");
			flags[kGrenadeUSB] = 1;
			vm.playMovie("DATAVF00.000", 883, vm.lineId(25, 3));
		} else if (item == kTrantonite) { // Put the trantonite back in the capsule.
			vm.inventoryLine(50, 35);
		} else if (item) { // Put another item in the capsule.
			vm.inventoryLine(50, 25 + vm._random.getRandomBit());
		} else if (look || !flags[kOpenedCapsule]) { // Look inside the capsule or take the trantonite.
			vm.walkTo(469, 587, 0);
			if (!flags[kOpenedCapsule])
				vm.say(23, 0);
			vm.animate(11, 0, 7);
			if (!flags[kOpenedCapsule]) {
				vm.playMovie("DATAVD25.000", 1, vm.lineId(24, 0), 133, 133);
				vm.take(kTrantonite, vm.lineId(24, 1));
				flags[kOpenedCapsule] = 1;
			} else {
				vm.playMovie("DATAVD25.000", 134, vm.lineId(23, 1 + flags[kGrenadeUSB]), 92, 92);
			}
			vm.animate(11, 7, 0);
		} else {
			vm.inventoryLine(50, 20);
		}
	} else if (spot == 6) { // Inspect the telephone or make a call.
		if (item) { // Use an item on the telephone.
			vm.refuse();
		} else if (look) {
			vm.say(27, flags[kUsedPhone] && (!flags[kSeenPhone] || vm._random.getRandomBit()));
			flags[kSeenPhone] = flags[kUsedPhone];
		} else {
			usePhone(vm);
		}
	} else if (spot == 7) { // Use Kordsmeier's laptop.
		if (item == kGlue) { // Glue the laptop to the desk.
			vm.say(22, 0);
		} else if (item == kBeltGun || item == kBootGun) { // Shoot the laptop with either gun.
			if (vm._random.getRandomBit()) {
				vm.say(31, 0);
				if (vm._random.getRandomBit())
					vm.say(33, 0);
			} else {
				vm.say(33, 1);
			}
		} else if (item == kKnife || item == kArmyMachete) { // Slash the laptop with the knife or machete.
			if (vm._random.getRandomBit())
				vm.say(31, 0);
			else
				vm.inventoryLine(50, 30);
		} else if (vm._restoredContent && item == kTrantonite) { // Use the trantonite on the laptop.
			// Action 335 has a line and a laptop command, but no item binding.
			vm.say(35, 0);
		} else if (item && item != kGrenade) {
			vm.refuse();
		} else if (!item && look) { // Look at the laptop.
			vm.say(29, flags[kEvidence] ? 2 : flags[kUsedLaptop]);
		} else { // Search the laptop or connect the USB grenade.
			useLaptop(vm, item == kGrenade);
		}
	}
}

Verb Scene5030::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	if (verb == kLook && ((spot >= 2 && spot <= 4) || spot == 6))
		return kTalk;
	return RunawayScene::nextVerb(vm, spot, verb);
}

uint Scene5030::exitDirection(const RunawayEngine &vm, byte spot, bool, bool &turn) const {
	if (spot == RunawayEngine::kTurnAround) {
		turn = true;
		return vm._camera.y ? 6 : 2;
	}
	return 6;
}

ActionCaption Scene5030::actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const {
	const byte *flags = vm._state.flags;
	uint id = spot;
	if (verb == kUse && spot == 7)
		id = flags[kUsedLaptop] || flags[kEvidence] ? 11 : 10;
	return ActionCaption(id, verb);
}

ItemCaption Scene5030::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	Common::U32String custom = RunawayScene::itemCaption(vm, spot, item).pattern;
	const uint room = roomNumber(kTent);
	if (spot == 1 || (spot == 5 && custom.empty())) {
		custom = vm._strings.caption(3, room, spot, 10);
	} else if (item == kGrenade && vm._state.flags[kGrenadeUSB]) {
		custom = vm._strings.caption(3, room, 11, 5);
	} else if (item == kGrenade && spot != 5 && spot != 7) {
		custom = vm._strings.caption(3, room, 10, 5);
	} else if (spot >= 2 && spot <= 4) {
		if (item == kGlue)
			return ItemCaption(vm._strings.caption(3, room, 12, 12), true);
		if (item == kTrantonite || item == kCoconut)
			custom = vm._strings.caption(3, room, 11, 11);
		else if (item != kCigar)
			custom = vm._strings.caption(3, room, 10, 10);
	}
	return custom;
}

void Scene5030::animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {
	if (chunk == 9 && frame == 15)
		vm.playEffect(reverse ? 31 : 30);
	if (((chunk == 11 && reverse && frame == 1) ||
			(chunk == 12 && !reverse && frame == 3) || (chunk == 9 && frame == (reverse ? 0U : 5U))))
		vm.playFootstep();
	if (reverse) {
		if (chunk == 9 && frame == 7)
			vm.playEffect(32);
		if (chunk == 12 && (frame == 10 || frame == 39))
			vm.playEffect(frame == 10 ? 35 : 37);
		return;
	}

	static const AnimationCue cues[] = {
		{12, 11, 34}, {12, 38, 36}, {12, 99, 38}, {12, 115, 39}
	};
	vm.playAnimationCue(cues, ARRAYSIZE(cues), chunk, frame);
}

void Scene5030::turnInTent(RunawayEngine &vm) {
	// Both views share a mask. Zones 2 and 4 join their walk paths.
	if (!vm._camera.y) {
		vm.walkTo(997, 606, 2);
		vm._camera.y = RunawayEngine::kHeight;
		vm._state.position = Common::Point(631, 1401);
		vm._state.facing = 1;
		vm.walkTo(822, 1377, 1);
	} else {
		vm.walkTo(334, 1439, 5);
		vm._camera.y = 0;
		vm._state.position = Common::Point(862, 599);
		vm._state.facing = 6;
		vm.walkTo(812, 606, 5);
	}
}

void Scene5030::useLaptop(RunawayEngine &vm, bool grenade) {
	byte *flags = vm._state.flags;
	if (grenade && !flags[kGrenadeUSB]) {
		vm.say(31, 0);
		return;
	}
	if (flags[kEvidence] || (!grenade && flags[kUsedLaptop])) {
		vm.say(grenade ? 31 : 30, flags[kEvidence] ? 3 : 2);
		return;
	}
	vm.say(grenade ? 31 : 30, grenade ? 1 : 0);
	vm.walkTo(942, 1255, 3);
	vm.animate(12, 0, 18);
	vm.animate(12, 37, 56);
	vm.animate(12, 58, 62);
	vm.animate(12, 63, 84);
	if (!grenade)
		vm.animate(12, 63, 84);
	vm.animate(12, 62, 58);
	if (grenade) {
		vm.animate(12, 86, 122);
		vm.playMovie("DATAVD24.000");
		vm._state.facing = 4;
		vm.say(31, 2);
		flags[kEvidence] = 1;
	} else {
		vm._animation = 12;
		vm._frame = 58;
		vm.say(30, 1);
		vm._animation = -1;
		vm.animate(12, 56, 37);
		vm.animate(12, 18, 0);
		flags[kUsedLaptop] = 1;
	}
}

void Scene5030::usePhone(RunawayEngine &vm) {
	byte *flags = vm._state.flags;
	vm.walkTo(822, 1377, 1);
	vm.animate(9, 0, 16, 10);
	vm._animation = 9;
	vm._companion = 10;
	vm._frame = 16;

	auto connectCall = [&]() {
		vm._audio.play(vm.soundBank(), 33, Audio::Mixer::kSFXSoundType, vm._effect, 230, true);
		const uint32 start = vm._system->getMillis();
		const uint delay = 3000 + vm._random.getRandomNumber(2999);
		while (vm.running() && vm._system->getMillis() - start < delay && !vm.poll(false))
			vm.tick();
		vm._effect.stop();
	};

	// Calling Chapman ends the memory only after both objectives are met.
	if (flags[kGaveCoconut] && flags[kEvidence]) {
		vm.say(92, 0);
		vm.say(93, 0, true);
		connectCall();
		vm.say(93, 1, true);
		vm.say(99, 50);
		vm.say(99, 51);
		for (SoundChannel &channel : vm._ambience)
			channel.stop();
		vm.playMovie("DATAVD04.000");
		vm._animation = vm._companion = -1;
		vm.enter(kSession, kFinishSession);
		return;
	}

	if (!flags[kUsedPhone]) {
		for (uint i = 0; i < 3; ++i) {
			vm.say(90, i);
			vm.say(91, i, true);
		}
		flags[kUsedPhone] = 1;
	} else {
		vm.say(91, vm._random.getRandomBit() ? 2 : 10, true);
	}
	Common::Array<Choice> options = {{92, 0}, {92, 10}, {92, 20u + flags[kPhoneTopic]}, {92, 30}};
	int answer = vm.choose(options);
	if (answer == 2) {
		vm.say(93, 20 + flags[kPhoneTopic], true);
		flags[kPhoneTopic] = (flags[kPhoneTopic] + 1) % 3;
		options.remove_at(2);
		answer = vm.choose(options);
	}
	if (answer == 0) {
		vm.say(93, 0, true);
		connectCall();
		vm.say(93, 1, true);
		Common::Array<Choice> questions = {{94, 0}, {94, 2}, {94, 3}, {94, 6}};
		while (vm.running() && questions.size() > 1) {
			const int selected = vm.choose(questions);
			if (selected < 0 || questions[selected].variant >= 5)
				break;
			const uint topic = questions[selected].variant;
			questions.remove_at(selected);
			if (topic == 0) {
				vm.say(95, 0, true);
				vm.say(95, 1, true);
			} else if (topic == 2) {
				vm.say(95, 2, true);
			} else {
				if (!flags[kAskedChapman])
					vm.say(95, 3, true);
				flags[kAskedChapman] = 1;
				vm.say(95, 4, true);
				if (vm._restoredContent)
					questions.back().variant = 5;
			}
		}
		if (questions.size() == 1)
			vm.say(94, questions[0].variant);
	} else if (answer == 1) {
		vm.say(93, 13, true);
		connectCall();
		for (uint i = flags[kAskedPresident]; i <= 2; ++i)
			vm.say(93, 10 + i, true);
		if (flags[kAskedPresident] < 2)
			++flags[kAskedPresident];
		Common::Array<Choice> callers;
		while (callers.size() < 3) {
			const uint caller = 20 + vm._random.getRandomNumber(5);
			bool found = false;
			for (const Choice &choice : callers)
				found |= choice.variant == caller;
			if (!found)
				callers.push_back({94, caller});
		}
		const int selected = vm.choose(callers);
		if (selected >= 0)
			vm.say(95, callers[selected].variant, true);
	}
	vm.animate(9, 16, 0, 10);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
