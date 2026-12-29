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

const Room kScene1020 = {kCryptExterior, 1280, 1440, 21, "RESOURCE.A02", 0, 1, 3};

void RunawayEngine::panToRoof(bool up) {
	const uint32 start = _system->getMillis();
	while (running()) {
		const int distance = MIN<uint32>(kHeight, (_system->getMillis() - start) / 2);
		_camera.y = up ? kHeight - distance : distance;
		tick();
		if (distance == kHeight || poll(false))
			break;
	}
	_camera.y = up ? 0 : kHeight;
}

void RunawayEngine::enterExterior() {
	const bool grave = _state.room == kGrave;
	byte *flags = _state.flags;
	if (!flags[kMetAgatha]) {
		enter(kCryptExterior, grave ? Common::Point(1010, 1145) : Common::Point(120, 1105), grave ? 7 : 3);
		if (grave) {
			say(0, 40);
			walkTo(900, 1175);
		} else {
			walkTo(230, 1225, 1);
		}
		say(0, 20);
		_music.stop();
		_audio.play(soundBank(), 22, Audio::Mixer::kMusicSoundType, _musicCue, 100);
		walkTo(556, 1196, 7);
		say(0, 0, true);
		animate(16, 0, 28, -1, lineId(0, 1));
		say(0, 2, true);
		animate(16, 29);
		panToRoof(true);
		say(0, 3);
		say(0, 4, true);
		playMovie("DATAVA02.000");
		say(0, 9, true);
		say(0, 8, true);
		animate(17, 43);
		flags[kMetAgatha] = 1;
		panToRoof(false);
		walkTo(556, 1196, 4);
		say(0, 10);
		return;
	}
	if (grave) {
		enter(kCryptExterior, Common::Point(1010, 1145), 5);
		walkTo(985, 1160, 5);
	} else {
		enter(kCryptExterior, Common::Point(185, 1215), 3);
		walkTo(200, 1225, 3);
	}
	if (flags[kAgathaOutside] && !flags[kTalkedOutside]) {
		say(0, 30);
		walkTo(909, 1162, 1);
		talkOutside();
	}
}

void RunawayEngine::drawCryptExterior() {
	const byte *flags = _state.flags;
	const byte zone = walkZone();
	const bool behind = zone == 3 || zone == 4 || zone == 6 || zone == 7 || zone == 9 || zone == 10 || zone == 11;
	if (behind && _animation != 12 && _animation != 17)
		drawActor();
	if (_animation == 12 && _companion == 11)
		drawAnimation(11, _frame);
	else
		drawAnimation(13, flags[kAtlasPropped] ? 2 : 1);
	drawAnimation(15, (_time / 180) % 5);
	if (!flags[kMetAgatha]) {
		if (_animation == 17)
			drawAnimation(17, _frame);
		else
			drawAnimation(17, 25 + (_speaking && _npc ? mouthFrame() : 0));
	} else if (flags[kAgathaOutside]) {
		drawAnimation(19, (_time / 180) % 5);
		drawAgatha();
	}
	if (_animation == 12)
		drawAnimation(12, _frame);
	else if (!behind && _animation != 17)
		drawActor();
	drawAnimation(7, 0, true);
	drawAnimation(8, 0, true);
}

void RunawayEngine::talkOutside() {
	byte *flags = _state.flags;
	const uint greeting = flags[kTalkedOutside] ? 20 + _random.getRandomBit() : 0;
	say(90, greeting);
	turnAgatha(true);
	if (!flags[kTalkedOutside]) {
		say(91, 1, true);
		say(90, 2);
		say(91, 3, true);
		animate(18, 131, 134, -1, lineId(90, 4));
		_npcFrame = 135;
		say(91, 5, true);
		say(90, 6);
		say(91, 7, true);
		animate(18, 134, 131, -1, lineId(90, 8));
		_npcFrame = 112;
		say(91, 9, true);
		flags[kTalkedOutside] = 1;
	} else if (greeting == 20) {
		say(91, 20, true);
	}
	while (running()) {
		Common::Array<Choice> options;
		options.push_back({92, 0});
		options.push_back({92, flags[kAskedOutside] ? 4U : 3U});
		if (hasItem(kManual) && !flags[kTranslatedManual])
			options.push_back({92, manualQuestion(), true});
		options.push_back({92, 10});
		const int selected = choose(options);
		if (selected < 0) {
			sayGoodbyeToAgatha();
			break;
		}
		if (selected == 0) {
			byte &results = flags[kOutsideResults];
			say(93, results < 3 ? results : 1 + _random.getRandomBit(), true);
			const bool cancelled = results && !talkAboutGhosts();
			if (results < 3)
				++results;
			if (cancelled) {
				sayGoodbyeToAgatha();
				break;
			}
		} else if (options[selected].inventory) {
			askAboutManual(false);
			if (_state.room != kCryptExterior)
				return;
		} else {
			say(93, options[selected].variant, true);
			if (options[selected].variant == 10)
				break;
			flags[kAskedOutside] = 1;
		}
	}
	turnAgatha(false);
}

void RunawayEngine::sayGoodbyeToAgatha() {
	const uint variant = _random.getRandomBit();
	say(98, variant);
	say(99, variant, true);
}

bool RunawayEngine::talkAboutGhosts() {
	while (running()) {
		Common::Array<Choice> options;
		for (uint variant : {0, 1, 4, 6})
			options.push_back({94, variant});
		const int choice = choose(options);
		if (choice < 0 || choice == 3)
			return choice >= 0;
		say(95, options[choice].variant, true);
		if (choice == 2) {
			say(94, 5);
			say(95, 5, true);
			say(94, 6);
			continue;
		}
		if (choice != 1)
			continue;
		say(94, 2);
		say(95, 2, true);
		say(94, 3);
		say(95, 3, true);
		// Agatha can keep this conversation going until Gina cancels.
		for (uint round = 0; running(); ++round) {
			const uint variant = round % 4 * 10;
			options.clear();
			for (uint i = 0; i < 3; ++i)
				options.push_back({96, variant + i});
			if (round >= 3)
				options.push_back({96, 40 + round % 4});
			if (choose(options) < 0)
				return false;
			say(97, variant, true);
		}
	}
	return false;
}

void RunawayEngine::cryptExteriorAction(byte spot, Verb verb, byte item) {
	byte *flags = _state.flags;
	const bool look = verb == kLook;
	if (item) {
		if (item == kProp && (spot == 5 || spot == 7)) {
			if (!flags[kTriedStrap]) {
				speak(19000 + 10 * _random.getRandomBit());
				return;
			}
			speak(7000 + 10 * _random.getRandomBit());
			walkTo(865, 1325, 7);
			say(24, 0);
			animate(12, 48, 183, 11);
			removeItem(kProp);
			flags[kAtlasPropped] = 1;
			take(kOtherStrap, lineId(24, hasItem(kStrap) ? 2 : 1));
		} else if (spot <= 3 || spot == 10) {
			if (!_random.getRandomNumber(2))
				speak(17000);
			else
				speak(10000 + _random.getRandomBit() * 10);
		} else if (item == kManual && spot == 4)
			askAboutManual(true);
		else if (item == kProp && (spot == 6 || spot == 8))
			say(28, 0);
		else if (item == kUrn && spot == 7) {
			if (flags[kUrnState] == 3)
				inventoryLine(52, hasRestoredLines(lineId(52, 0, true)) ? _random.getRandomBit() : 1);
			else
				speak(22000);
		} else if (item == kUrn && spot == 11) {
			if (flags[kAgathaOutside] && _random.getRandomBit())
				speak(10000 + _random.getRandomBit() * 10);
			else
				say(29, flags[kAgathaOutside] ? 1 : 0);
		} else if (item == kUrn && spot == 13) {
			if (flags[kAgathaOutside]) {
				speak(14000 + _random.getRandomBit() * 10);
			} else {
				inventoryLine(51, flags[kCooledOutsideCable] && !_random.getRandomNumber(3));
				flags[kCooledOutsideCable] = 1;
			}
		} else if (item == kBollard && (spot == 5 || spot == 7))
			say(33, flags[kAtlasPropped] ? 1 : 0);
		else if (item == kRibbon && spot == 5)
			say(32, 0);
		else if (item == kGlove && spot == 7)
			say(34, 0);
		else if (item == kTorch && spot == 4)
			say(31, 0);
		else if (item == kStrap || item == kOtherStrap) {
			switch (spot) {
			case 4: say(26, 0); break;
			case 5: say(41, flags[kAtlasPropped] ? 1 : 0); break;
			case 6: say(25, 0); break;
			case 7: say(27, 0); break;
			default: refuse(); break;
			}
		} else
			refuse();
		return;
	}
	switch (spot) {
	case 1:
		if (look)
			say(2, flags[kSeenPath] ? 1 : 0);
		else {
			walkTo(91, 1044);
			enterPath();
		}
		break;
	case 2:
		if (look)
			say(4, flags[kAgathaOutside] ? 2 + _random.getRandomBit() : 0);
		else {
			walkTo(227, 1054);
			enterCrypt();
		}
		break;
	case 3:
		if (look)
			say(39, _random.getRandomBit());
		else {
			walkTo(965, 1050);
			enterGrave(false);
		}
		break;
	case 4:
		if (look)
			say(5, _random.getRandomNumber(2));
		else {
			walkTo(909, 1162, 1);
			talkOutside();
		}
		break;
	case 5:
		if (!look) {
			if (_random.getRandomBit())
				speak(23000);
			else
				speak(12000 + _random.getRandomNumber(3) * 10);
		} else if (flags[kAtlasPropped]) {
			say(7, 3 + chapter1Variant(kSeenProppedBall, 1, _random.getRandomBit()));
		} else {
			say(7, flags[kTriedStrap] ? 1 : 0);
			// In the original the question is tested only after the prop is in place.
			if (_restoredContent && flags[kTriedStrap])
				say(7, 2);
		}
		break;
	case 6:
		if (look && flags[kTriedStrap]) {
			say(9, 1 + _random.getRandomBit());
		} else if (!look && flags[kTriedStrap] && _random.getRandomBit()) {
			say(10, 3);
		} else {
			walkTo(865, 1325, 7);
			animate(12, 0, 4);
			_animation = 12;
			_frame = 5;
			if (look || !flags[kSeenStrap])
				say(9, 0);
			flags[kSeenStrap] = 1;
			if (!look) {
				say(10, flags[kTriedStrap] ? 2 : 0);
				animate(12, 21, 32);
				animate(12, 33, 47, -1, 29010);
				_animation = 12;
				_frame = 5;
				say(10, flags[kTriedStrap] ? 4 : 1);
				flags[kTriedStrap] = 1;
			}
			animate(12, 4, 0);
		}
		break;
	case 7:
		if (!look) {
			const uint roll = _random.getRandomNumber(99);
			if (!flags[kTriedAtlas] || roll < 55)
				say(12, flags[kTriedAtlas] && roll >= 25);
			else
				speak(12000 + _random.getRandomNumber(3) * 10);
			flags[kTriedAtlas] = 1;
		} else if (!flags[kSeenAtlas]) {
			walkTo(567, 1220, 3);
			say(11, 0);
			say(11, 1);
			flags[kSeenAtlas] = 1;
		} else {
			// Gina sees a different side of Atlas from each of the two foreground areas.
			const int x = _state.position.x;
			const int y = _state.position.y;
			if (x <= 695 && (y - 1169) * 695 >= x * 133) {
				const uint roll = _random.getRandomNumber(3);
				say(11, roll < 2 ? 1 : roll == 2 ? 4 : 7);
			} else {
				const bool right = x >= 695 && (1302 - y) * 584 <= (x - 695) * 422;
				const uint roll = _random.getRandomNumber(69);
				say(11, (right ? 5 : 2) + (roll < 25 ? 0 : roll < 50 ? 1 : 2));
			}
		}
		break;
	case 8:
		say(look ? 13 : 14, look ? _random.getRandomBit() : _random.getRandomNumber(2));
		break;
	case 9:
		say(look ? 15 : 16, _random.getRandomBit());
		break;
	case 10:
		if (look)
			panToRoof(true);
		say(look ? 17 : 18, _random.getRandomBit());
		if (look)
			panToRoof(false);
		break;
	case 11:
		if (look) {
			if (flags[kAgathaOutside]) {
				say(19, 3 + _random.getRandomNumber(_restoredContent ? 2 : 1));
			} else if (flags[kAskedMachine]) {
				say(19, flags[kSeenNamedMachine] && !_random.getRandomNumber(3) ? 0 : 2);
				flags[kSeenNamedMachine] = 1;
			} else {
				say(19, flags[kSeenMachine] && !_random.getRandomNumber(2));
			}
			flags[kSeenMachine] = 1;
		} else if (flags[kAgathaOutside]) {
			const uint roll = _random.getRandomNumber(99);
			say(20, roll < 40 ? 2 : roll < 55 ? 3 : roll < 70 ? 4 : roll < 85 ? 5 : 0);
		} else if (flags[kAskedMachine]) {
			say(20, flags[kMachineAction]);
		} else {
			if (!flags[kTriedMachine]) {
				say(19, 1);
				walkTo(907, 1141, 1);
				flags[kTriedMachine] = 1;
			}
			say(20, 0);
		}
		break;
	case 12:
		walkTo(1208, 1266, 0);
		if (look) {
			say(21, flags[kSeenGravestone] ? 1 + _random.getRandomBit() : 0);
			flags[kSeenGravestone] = 1;
		} else
			say(22, 0);
		break;
	case 13:
		cableAction(verb);
		break;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
