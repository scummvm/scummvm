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

const Room kScene5030 = {kTent, 1280, 1440, 16, "RESOURCE.F03", 0, 1, 3};

void RunawayEngine::drawTent() {
	if (!_camera.y) {
		const uint frame = _time / kFrameTime;
		drawAnimation(6, frame % 76);
		drawAnimation(7, frame % 76);
		drawAnimation(8, frame % 100);
		drawActor();
	} else {
		const uint frame = _animation == 12 ? _frame : 0;
		drawAnimation(14, frame);
		if (_animation == 12) {
			drawAnimation(12, _speaking && !_npc ? 18 + mouthFrame() : frame);
			drawAnimation(5, 0, true);
			drawAnimation(13, frame);
			drawAnimation(15, frame);
		} else {
			const bool behindDesk = _state.position.y < 1313;
			if (behindDesk)
				drawActor();
			drawAnimation(5, 0, true);
			drawAnimation(13, 0);
			if (_animation != 9)
				drawAnimation(10, 0);
			if (!behindDesk)
				drawActor();
		}
	}
	drawAnimation(4, 0, true);
}

void RunawayEngine::turnInTent() {
	// Both views share a mask. Zones 2 and 4 join their walk paths.
	if (!_camera.y) {
		walkTo(997, 606, 2);
		_camera.y = kHeight;
		_state.position = Common::Point(631, 1401);
		_state.facing = 1;
		walkTo(822, 1377, 1);
	} else {
		walkTo(334, 1439, 5);
		_camera.y = 0;
		_state.position = Common::Point(862, 599);
		_state.facing = 6;
		walkTo(812, 606, 5);
	}
}

void RunawayEngine::tentAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (spot == 1) {
		if (item == kTrantonite || (item == kCoconut && flags[kCoconutState] >= 2)) {
			inventoryLine(50, 36);
		} else if (item) {
			const uint roll = _random.getRandomNumber(99);
			inventoryLine(50, item == kCoconut ? 3 : roll < 33 ? 0 : roll < 66 ? 2 : 3);
		} else if (look) {
			say(2, _random.getRandomBit());
		} else {
			if (!flags[kSeenTentExit]) {
				say(1, 0);
				flags[kSeenTentExit] = 1;
			}
			walkTo(62, 606, 7);
			enterCamp();
		}
	} else if (spot >= 2 && spot <= 4) {
		static const int x[] = {492, 457, 469};
		static const byte facing[] = {1, 7, 0};
		if (!item)
			walkTo(x[spot - 2], 587, facing[spot - 2]);
		if (item == kGrenade) {
			if (flags[kGrenadeUSB])
				say(10, 1);
			else
				say(10 + 4 * (spot - 2), 0);
		} else if (item == kBootGun || item == kBeltGun || item == kKnife || item == kArmyMachete) {
			if (spot == 2 && flags[kTriedWeaponOnGina] && _random.getRandomBit())
				inventoryLine(50, 10);
			else if (spot == 3 && _random.getRandomBit())
				inventoryLine(50, 15);
			else
				say(10 + 4 * (spot - 2), 0);
			if (spot == 2)
				flags[kTriedWeaponOnGina] = 1;
		} else if (item == kCoconut && flags[kCoconutState] < 2) {
			say(13 + 4 * (spot - 2), 0);
		} else if (item == kTrantonite || item == kCoconut) {
			say(spot == 3 ? 16 : 12, 0);
		} else if (item == kGlue) {
			say(22, 0);
		} else if (item) {
			refuse();
		} else if (!look) {
			static const Flag talked[] = {kTalkGina, kTalkTarantula, kTalkBrian};
			static const byte first[] = {25, 20, 30};
			static const byte second[] = {85, 60, 70};
			byte &seen = flags[talked[spot - 2]];
			const uint roll = seen ? _random.getRandomNumber(99) : 0;
			say(2 * spot + 1, roll < first[spot - 2] ? 0 : roll < second[spot - 2] ? 1 : 2);
			seen = 1;
		} else if (spot == 4) {
			const uint progress = flags[kOpenedCapsule] + flags[kAskedMission] + flags[kAskedGlue] +
				(hasItem(kCoconut) || flags[kGaveCoconut]) + flags[kCoconutState] + flags[kGaveCoconut] +
				flags[kGrenadeUSB] + flags[kEvidence];
			const uint variant = progress ? (progress - 1) / 2 : 0;
			// DATAVD28 is missing from the Spanish release, but all five voice lines exist.
			if (Common::File::exists("DATAVD28.000"))
				playMovie("DATAVD28.000", 1 + variant * 76, lineId(8, variant), 75, 75);
			else
				say(8, variant);
		} else if (spot == 2) {
			const uint roll = flags[kSeenGina] ? _random.getRandomNumber(99) : 0;
			playMovie("DATAVD26.000", 0, lineId(4, roll < 40 ? 0 : roll < 80 ? 1 : 2));
			flags[kSeenGina] = 1;
		} else {
			const uint roll = flags[kSeenTarantula] ? _random.getRandomNumber(99) : 0;
			// The remark about waking up is shared with Gina's close-up.
			playMovie("DATAVD27.000", 0, roll < 20 ? lineId(4, 2) : lineId(6, roll >= 60));
			flags[kSeenTarantula] = 1;
		}
	} else if (spot == 5) {
		if (item == kGrenade) {
			if (!flags[kOpenedCapsule]) {
				say(25, 0);
				return;
			}
			if (flags[kGrenadeUSB]) {
				say(25, 4);
				return;
			}
			say(25, 1);
			walkTo(469, 587, 0);
			playMovie("DATAVD23.000");
			flags[kGrenadeUSB] = 1;
			playMovie("DATAVF00.000", 883, lineId(25, 3));
		} else if (item == kTrantonite) {
			inventoryLine(50, 35);
		} else if (item) {
			inventoryLine(50, 25 + _random.getRandomBit());
		} else if (look || !flags[kOpenedCapsule]) {
			walkTo(469, 587, 0);
			if (!flags[kOpenedCapsule])
				say(23, 0);
			animate(11, 0, 7);
			if (!flags[kOpenedCapsule]) {
				playMovie("DATAVD25.000", 1, lineId(24, 0), 133, 133);
				take(kTrantonite, lineId(24, 1));
				flags[kOpenedCapsule] = 1;
			} else {
				playMovie("DATAVD25.000", 134, lineId(23, 1 + flags[kGrenadeUSB]), 92, 92);
			}
			animate(11, 7, 0);
		} else {
			inventoryLine(50, 20);
		}
	} else if (spot == 6) {
		if (item) {
			refuse();
		} else if (look) {
			say(27, flags[kUsedPhone] && (!flags[kSeenPhone] || _random.getRandomBit()));
			flags[kSeenPhone] = flags[kUsedPhone];
		} else {
			usePhone();
		}
	} else if (spot == 7) {
		if (item == kGlue) {
			say(22, 0);
		} else if (item == kBeltGun || item == kBootGun) {
			if (_random.getRandomBit()) {
				say(31, 0);
				if (_random.getRandomBit())
					say(33, 0);
			} else {
				say(33, 1);
			}
		} else if (item == kKnife || item == kArmyMachete) {
			if (_random.getRandomBit())
				say(31, 0);
			else
				inventoryLine(50, 30);
		} else if (_restoredContent && item == kTrantonite) {
			// Action 335 has a line and a laptop command, but no item binding.
			say(35, 0);
		} else if (item && item != kGrenade) {
			refuse();
		} else if (!item && look) {
			say(29, flags[kEvidence] ? 2 : flags[kUsedLaptop]);
		} else {
			useLaptop(item == kGrenade);
		}
	}
}

void RunawayEngine::useLaptop(bool grenade) {
	byte *flags = _state.flags;
	if (grenade && !flags[kGrenadeUSB]) {
		say(31, 0);
		return;
	}
	if (flags[kEvidence] || (!grenade && flags[kUsedLaptop])) {
		say(grenade ? 31 : 30, flags[kEvidence] ? 3 : 2);
		return;
	}
	say(grenade ? 31 : 30, grenade ? 1 : 0);
	walkTo(942, 1255, 3);
	animate(12, 0, 18);
	animate(12, 37, 56);
	animate(12, 58, 62);
	animate(12, 63, 84);
	if (!grenade)
		animate(12, 63, 84);
	animate(12, 62, 58);
	if (grenade) {
		animate(12, 86, 122);
		playMovie("DATAVD24.000");
		_state.facing = 4;
		say(31, 2);
		flags[kEvidence] = 1;
	} else {
		_animation = 12;
		_frame = 58;
		say(30, 1);
		_animation = -1;
		animate(12, 56, 37);
		animate(12, 18, 0);
		flags[kUsedLaptop] = 1;
	}
}

void RunawayEngine::usePhone() {
	byte *flags = _state.flags;
	walkTo(822, 1377, 1);
	animate(9, 0, 16, 10);
	_animation = 9;
	_companion = 10;
	_frame = 16;

	auto connectCall = [&]() {
		_audio.play(soundBank(), 33, Audio::Mixer::kSFXSoundType, _effect, 230, true);
		const uint32 start = _system->getMillis();
		const uint delay = 3000 + _random.getRandomNumber(2999);
		while (running() && _system->getMillis() - start < delay && !poll(false))
			tick();
		_effect.stop();
	};

	// Calling Chapman ends the memory only after both objectives are met.
	if (flags[kGaveCoconut] && flags[kEvidence]) {
		say(92, 0);
		say(93, 0, true);
		connectCall();
		say(93, 1, true);
		say(99, 50);
		say(99, 51);
		for (SoundChannel &channel : _ambience)
			channel.stop();
		playMovie("DATAVD04.000");
		_animation = _companion = -1;
		finishSession();
		return;
	}

	if (!flags[kUsedPhone]) {
		for (uint i = 0; i < 3; ++i) {
			say(90, i);
			say(91, i, true);
		}
		flags[kUsedPhone] = 1;
	} else {
		say(91, _random.getRandomBit() ? 2 : 10, true);
	}
	Common::Array<Choice> options = {{92, 0}, {92, 10}, {92, 20u + flags[kPhoneTopic]}, {92, 30}};
	int answer = choose(options);
	if (answer == 2) {
		say(93, 20 + flags[kPhoneTopic], true);
		flags[kPhoneTopic] = (flags[kPhoneTopic] + 1) % 3;
		options.remove_at(2);
		answer = choose(options);
	}
	if (answer == 0) {
		say(93, 0, true);
		connectCall();
		say(93, 1, true);
		Common::Array<Choice> questions = {{94, 0}, {94, 2}, {94, 3}, {94, 6}};
		while (running() && questions.size() > 1) {
			const int selected = choose(questions);
			if (selected < 0 || questions[selected].variant >= 5)
				break;
			const uint topic = questions[selected].variant;
			questions.remove_at(selected);
			if (topic == 0) {
				say(95, 0, true);
				say(95, 1, true);
			} else if (topic == 2) {
				say(95, 2, true);
			} else {
				if (!flags[kAskedChapman])
					say(95, 3, true);
				flags[kAskedChapman] = 1;
				say(95, 4, true);
				if (_restoredContent)
					questions.back().variant = 5;
			}
		}
		if (questions.size() == 1)
			say(94, questions[0].variant);
	} else if (answer == 1) {
		say(93, 13, true);
		connectCall();
		for (uint i = flags[kAskedPresident]; i <= 2; ++i)
			say(93, 10 + i, true);
		if (flags[kAskedPresident] < 2)
			++flags[kAskedPresident];
		Common::Array<Choice> callers;
		while (callers.size() < 3) {
			const uint caller = 20 + _random.getRandomNumber(5);
			bool found = false;
			for (const Choice &choice : callers)
				found |= choice.variant == caller;
			if (!found)
				callers.push_back({94, caller});
		}
		const int selected = choose(callers);
		if (selected >= 0)
			say(95, callers[selected].variant, true);
	}
	animate(9, 16, 0, 10);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
