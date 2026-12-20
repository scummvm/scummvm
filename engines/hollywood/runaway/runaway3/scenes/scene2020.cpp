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

const Room kScene2020 = {kCorridor, 2048, 720, 50, "RESOURCE.B02", 0, 1, 3};

void RunawayEngine::advanceErnie() {
	if (_state.flags[kChuckState] == 2)
		return;

	// Ernie alternates between playing Elvis Braining and looking up at Brian.
	if (!_busy && _ernieDelay)
		--_ernieDelay;
	switch (_npcFrame) {
	case 0:
		if (_busy)
			return;
		if (!_ernieDelay) {
			_npcFrame = 63;
			_ernieDelay = _random.getRandomNumberRng(36, 74) * 3;
			break;
		}
		if (_random.getRandomNumber(9))
			return;
		_npcFrame = _random.getRandomBit() ? 32 : 1;
		break;
	case 6: {
		const uint roll = _random.getRandomNumber(99);
		_npcFrame = _busy || roll < 60 ? 0 : roll < 75 ? 8 : roll < 90 ? 43 : 127;
		break;
	}
	case 30:
	case 62:
	case 100:
	case 144:
		_npcFrame = 0;
		break;
	case 32:
		if (_npcReverse) {
			_npcReverse = false;
			_npcFrame = 0;
		} else {
			++_npcFrame;
		}
		break;
	case 37:
		if (!_busy && _random.getRandomNumber(5))
			return;
		_npcReverse = true;
		--_npcFrame;
		break;
	case 163:
		if (_npcReverse) {
			_npcFrame = 0;
			_npcReverse = false;
		} else {
			++_npcFrame;
		}
		break;
	case 170:
		return;
	case 208:
		_npcFrame = 170;
		break;
	default:
		if (_npcReverse)
			--_npcFrame;
		else
			++_npcFrame;
	}
	if (_npcFrame == 6)
		playEffect(76);
	else if (_npcFrame == 8 || _npcFrame == 43)
		playEffect(74);
	else if (_npcFrame == 127)
		playEffect(75);

	int variant = -1;
	if (_npcFrame == 12)
		variant = 1;
	else if (_npcFrame == 32)
		variant = 5;
	else if (_npcFrame == 46)
		variant = _random.getRandomBit();
	else if (_npcFrame == 128)
		variant = 2 + _random.getRandomBit();
	if (variant >= 0 && !_busy && _quickleLine < 0) {
		const int index = _audio.findLine(lineId(57, variant));
		if (index >= 0)
			_audio.play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _ambientVoice, 190);
	}
}

void RunawayEngine::turnErnie(bool facingBrian) {
	const uint target = facingBrian ? 170 : 0;
	if (_npcFrame == target)
		return;
	_npcFrame = facingBrian ? 163 : 169;
	_npcReverse = !facingBrian;
	while (running() && _npcFrame != target && !poll(false))
		tick();
	_npcFrame = target;
	_npcReverse = false;
}

void RunawayEngine::drawCorridor() {
	if (_companion != 5 && _companion != 7)
		drawAnimation(5, 0);
	if (_companion != 9)
		drawAnimation(9, 0);
	drawAnimation(19, 0);
	drawAnimation(48, _quickleLine >= 0 ? 1 : 0);
	const byte chuck = _state.flags[kChuckState];
	if (chuck) {
		if (_companion != 47)
			drawAnimation(47, 37);
		if (chuck == 1)
			drawAnimation(38, (_time / kFrameTime) % 26);
		else {
			drawAnimation(25, 1);
			drawAnimation(42, 0);
		}
	}
	uint frame = _npcFrame;
	if (_speaking && _npc && _state.position.x > 1300 && frame < 189)
		frame = (frame == 170 ? 170 : 145) + mouthFrame();
	if (chuck != 2)
		drawAnimation(12, frame);
	drawActor();
}

void RunawayEngine::faceCorridorSpot(byte spot) {
	// Brian must approach the middle of the hall to see objects at the
	// far end. Otherwise he just turns to look at the selected object.
	const bool left = spot == 3 || spot == 16 || spot == 10;
	const Common::Point pos = _state.position;
	if (left && pos.x >= 1335) {
		walkTo(1280, 612, 7);
		return;
	}
	if (!left && _maps[_mask[pos.y * _background.w + pos.x]] == 1) {
		walkTo(1280, 592, 1);
		return;
	}
	Common::Point target;
	switch (spot) {
	case 3:
	case 16: target = Common::Point(590, 475); break;
	case 5: target = Common::Point(1485, 500); break;
	case 10: target = Common::Point(1120, 520); break;
	case 11: target = Common::Point(1365, 520); break;
	case 12: target = Common::Point(1648, 470); break;
	default: return;
	}
	walkInView(pos, runawayFacingTo(pos, target));
}

void RunawayEngine::corridorAction(byte spot, Verb verb, byte item) {
	const bool look = verb == kLook;
	byte *flags = _state.flags;
	if (item) {
		if (item == kWeight && spot == 8) {
			damageRadiator();
		} else if (item == kMarker && spot == 10) {
			if (flags[kChuckState] == 1) {
				walkTo(1081, 546, 1);
				say(25, 10);
				enter(kPhotos, Common::Point(), 0);
				_held = kMarker;
			} else {
				say(25, flags[kChuckState] ? 30 : 0);
			}
		} else if (spot == 5) {
			switch (item) {
			case kFunnel: speak(280000 + 10 * _random.getRandomBit()); break;
			case kMachete: speak(274100); break;
			case kElastics: speak(274200); break;
			default: speak(1022000); break;
			}
		} else if (spot <= 4 || (spot >= 14 && spot <= 16)) {
			speak(_random.getRandomBit() ? 1017000 : 1010000 + 10 * _random.getRandomBit());
		} else if (item == kFunnel) {
			speak(279000 + 10 * _random.getRandomBit());
		} else {
			refuse();
		}
		return;
	}
	switch (spot) {
	case 1:
		if (look) {
			const uint roll = _random.getRandomNumber(3);
			say(2, !flags[kSeenRoom303] || roll == 0 ? 0 : roll == 3 ? 2 : 1);
			flags[kSeenRoom303] = 1;
		} else {
			talkToGabbo();
		}
		break;
	case 2:
		if (look) {
			say(4, _random.getRandomNumber(1));
			break;
		}
		walkTo(324, 520, 7);
		animate(4, 0, 22, 5);
		if (!flags[kEnteredBedroom]) {
			flags[kEnteredBedroom] = 1;
			enter(kBedroom, Common::Point(523, 535), 7);
			playMovie("DATAVB04.000");
			animate(12);
			take(kFlower, lineId(90, 4));
			say(90, 5);
			say(91, 5, true);
		} else {
			enter(kBedroom, Common::Point(727, 1262), 4);
			if (!flags[kCasinoUnlocked]) {
				static const byte poses[] = {10, 20, 81, 91, 116, 120, 118};
				_npcFrame = poses[_random.getRandomNumber(ARRAYSIZE(poses) - 1)];
			}
			animate(8);
		}
		break;
	case 3:
	case 16:
		if (_demo || look) {
			faceCorridorSpot(spot);
			say(6, 0);
		} else {
			walkTo(690, 454, 7);
			enterRecreation(spot == 16);
		}
		break;
	case 4: {
		if (!look)
			walkTo(798, 496, 1);
		if (!look && flags[kCasinoUnlocked]) {
			animate(8, 0, 47, 9);
			enter(kCasino, Common::Point(199, 581), 3);
			animate(12);
			break;
		}
		const Flag flag = look ? kSeenCasino : kTriedCasino;
		if (_demo) {
			say(look ? 8 : 7, flags[flag] && _random.getRandomBit() ? 2 : 10);
		} else if (look) {
			walkTo(798, 496, 1);
			animate(40);
			playMovie("DATAVB13.000");
			say(8, flags[flag] ? 1 + _random.getRandomNumber(2) : 0);
		} else {
			say(7, flags[flag] ? 1 + _random.getRandomBit() : 0);
		}
		flags[flag] = 1;
		break;
	}
	case 5:
		if (look) {
			faceCorridorSpot(spot);
			say(9, 1 + _random.getRandomNumber(2));
		} else {
			talkToErnie();
		}
		break;
	case 6:
		if (look)
			say(13, _random.getRandomBit());
		else
			talkToChuck();
		break;
	case 7:
		if (look) {
			say(26, flags[kSeenTools]);
			flags[kSeenTools] = 1;
		} else {
			takeTools();
		}
		break;
	case 9:
		if (look)
			say(17, _random.getRandomNumber(2));
		else
			talkToQuickle();
		break;
	case 8:
		if (look) {
			speak(270000);
		} else {
			if (flags[kTriedLeftRadiator])
				say(21, 1);
			say(21, 0);
			flags[kTriedLeftRadiator] = 1;
		}
		break;
	case 11:
		faceCorridorSpot(spot);
		radiatorAction(look);
		break;
	case 10:
		if (look) {
			walkTo(1081, 546, 1);
			enter(kPhotos, Common::Point(), 0);
			if (!flags[kSeenPhotos]) {
				flags[kSeenPhotos] = 1;
				say(0, 0);
			}
		} else {
			faceCorridorSpot(spot);
			say(24, 2 + _random.getRandomNumber(1));
		}
		break;
	case 12:
		faceCorridorSpot(spot);
		say(look ? 28 : 29, look ? 2 + _random.getRandomNumber(1) : _random.getRandomNumber(2));
		break;
	case 13:
		if (look) {
			say(30, flags[kSeenKeypad] && _random.getRandomBit() ? 1 + _random.getRandomBit() : 0);
			flags[kSeenKeypad] = 1;
		} else {
			walkTo(1727, 469, 0);
			if (!flags[kTriedKeypad])
				say(31, 0);
			animate(45);
			say(31, 1 + _random.getRandomNumber(2), true);
			flags[kTriedKeypad] = 1;
		}
		break;
	case 14:
		if (!flags[kSeenRoom301]) {
			say(32, 0);
			say(32, 1);
			flags[kSeenRoom301] = 1;
			if (!look) {
				walkInView(_state.position, 4);
				say(33, 0);
			}
		} else if (look) {
			say(32, 2 * _random.getRandomBit());
		} else {
			say(33, 1 + _random.getRandomBit());
		}
		break;
	case 15:
		if (!flags[kSeenRoom302]) {
			say(look ? 34 : 35, 0);
			say(34, 1);
			flags[kSeenRoom302] = 1;
		} else if (look) {
			const uint roll = _random.getRandomNumber(54);
			say(34, roll < 25 ? 0 : roll < 44 ? 1 : 2);
		} else {
			const uint roll = _random.getRandomNumber(9);
			if (roll < 3)
				say(33, 1);
			else
				say(35, roll < 7 ? 2 : 3);
		}
		break;
	case 17:
		say(look ? 17 : 18, look ? 10 + _random.getRandomNumber(1) : 10);
		break;
	default:
		refuse();
	}
}

void RunawayEngine::talkToQuickle() {
	if (_quickleLine >= 0) {
		say(19, 0);
		return;
	}
	walkTo(459, 488, 7);
	const bool first = !_state.flags[kMetQuickle];
	if (first) {
		say(90, 0);
		say(91, 0, true);
		_state.flags[kMetQuickle] = 1;
		const int choice = choose({{90, 1}, {92, 0}, {92, 1}});
		if (choice < 0)
			return;
		if (choice == 2) {
			say(93, 1, true);
			return;
		}
		if (choice == 1)
			_quickleLine = _audio.findLine(lineId(93, 0));
	} else {
		say(90, 1 + _random.getRandomNumber(2));
	}
	if (_quickleLine < 0) {
		Common::Array<Choice> topics = {{94, 0}, {94, 1}, {94, 2}, {94, 3}};
		if (!first) {
			static const byte subjects[] = {10, 11, 12, 13, 20, 21, 22, 25, 26, 27, 35, 36};
			for (uint i = 0; i < topics.size(); ++i)
				topics[i].variant = subjects[3 * i + _random.getRandomNumber(2)];
		}
		topics.push_back({94, 37});
		const int choice = choose(topics);
		if (choice < 0 || topics[choice].variant == 37)
			return;
		_quickleLine = _audio.findLine(lineId(95, topics[choice].variant));
	}
	if (_quickleLine >= 0)
		advanceQuickle(0);
}

void RunawayEngine::advanceQuickle(uint elapsed) {
	// Brian can walk and use the inventory while Quickle is shouting.
	if (_quickleTime > elapsed) {
		_quickleTime -= elapsed;
		return;
	}
	if (_quickleTime) {
		const uint32 line = _audio.lineId(_quickleLine) / 10;
		if (_audio.lineId(++_quickleLine) / 10 != line) {
			_quickleLine = -1;
			_quickleTime = 0;
			_quickleText.clear();
			return;
		}
	}
	_audio.readLine(_quickleLine, _quickleText);
	_quickleTime = _audio.play("DATAAA.000", _quickleLine, Audio::Mixer::kSpeechSoundType, _ambientVoice, 190);
	if (!_quickleTime)
		_quickleTime = MAX<uint32>(1100, _quickleText.size() * 50);
}

void RunawayEngine::damageRadiator() {
	byte *flags = _state.flags;
	if (flags[kChuckState]) {
		say(22, 70);
		return;
	}
	const bool shouting = _quickleLine >= 0;
	walkTo(248, 543, 7);
	if (!flags[kCasinoHatch]) {
		say(22, flags[kTriedWeight]);
		flags[kTriedWeight] = 1;
		return;
	}
	if (_quickleLine < 0) {
		if (shouting) {
			say(22, 10 + _random.getRandomBit());
		} else if (!flags[kTriedUnmaskedHit]) {
			say(22, 2);
			animate(22, 65, 43);
			playEffect(47 + _random.getRandomBit());
			animate(22, 43, 65, -1, lineId(22, 3));
			say(22, 4, true);
			say(22, 5);
			flags[kTriedUnmaskedHit] = 1;
		} else {
			say(22, 6);
		}
		return;
	}

	animate(22);
	_ambientVoice.stop();
	_quickleLine = -1;
	_quickleText.clear();
	say(22, 30);
	say(22, 31);
	say(22, 32, true);
	walkTo(798, 496, 1);
	animate(23, 0, 69, 24);
	flags[kChuckState] = 1;
	watchRepairs();
}

void RunawayEngine::talkToChuck() {
	walkTo(353, 527, 5);
	const uint variant = _state.flags[kTalkedToChuck] ? 2 : 0;
	say(14, variant);
	say(14, variant + 1, true);
	_state.flags[kTalkedToChuck] = 1;
}

void RunawayEngine::markPortrait() {
	enter(kCorridor, Common::Point(1081, 547), 1);
	removeItem(kMarker);
	animate(43, 0, 45);
	_animation = 43;
	_frame = 45;
	say(30, 20);
	say(30, 21);
	animate(43, 46);
	playMovie("DATAVB08.000");
	walkTo(1581, 522, 7);
	say(0, 20);
	turnErnie(true);
	say(0, 23, true);
	say(0, 24);
	playMovie("DATAVB09.000");
	_state.flags[kChuckState] = 2;
	if (!loadWalkMap(kScene2020))
		fail("Cannot load the corridor map after the fight");
	_state.position = Common::Point(1493, 496);
	_state.facing = 3;
	_walk.reset(_state.position);
	updateCamera();
	animate(49);
}

void RunawayEngine::takeTools() {
	walkTo(288, 588, 7);
	if (!_state.flags[kSeenTools]) {
		say(26, 0);
		_state.flags[kSeenTools] = 1;
	}
	if (_state.flags[kChuckState] != 2) {
		say(27, 0);
		return;
	}
	animate(46, 0, 32, 47);
	take(kPlans, lineId(27, 20));
	take(kFlashlight, lineId(27, 21));
	animate(46, 33);
	finishChapter2();
}

void RunawayEngine::talkToErnie() {
	walkTo(1581, 522, 7);
	_ambientVoice.stop();
	say(80, 0);
	turnErnie(true);
	say(81, _random.getRandomBit() ? 5 : 3, true);
	Common::Array<Choice> options = {
		{82, 0}, {82, _state.flags[kAskedGame] ? 12u : 10u},
		{82, _random.getRandomBit() ? 32u : 30u}, {82, 40 + _random.getRandomBit()}
	};
	while (running()) {
		const int choice = choose(options);
		if (choice < 0) {
			say(88, 0);
			say(89, 0, true);
			break;
		}
		const uint variant = options[choice].variant;
		options.remove_at(choice);
		if (variant != 12)
			say(83, variant, true);
		if (variant >= 40)
			break;
		switch (variant) {
		case 0:
			askAboutPatients();
			break;
		case 10:
			turnErnie(false);
			say(83, 11, true);
			_state.flags[kAskedGame] = 1;
			break;
		case 12: {
			const uint roll = _random.getRandomNumber(6);
			say(83, roll < 6 ? 12 + roll / 2 : 11, true);
			break;
		}
		case 30:
		case 32:
			say(83, variant + 1, true);
			break;
		}
	}
	turnErnie(false);
}

void RunawayEngine::askAboutPatients() {
	int group = choose({{84, 0}, {84, 1}, {84, 2}});
	if (group < 0 || group == 2)
		return;
	say(85, 0, true);

	// Only a selection of staff and patients is offered in each conversation.
	Common::Array<Choice> topics[2];
	topics[0] = {{86, 0}, {86, 3}, {86, 4 + _random.getRandomNumber(2)}};
	topics[1] = {{86, 20}, {86, 21}};
	if (_state.flags[kEnteredBedroom])
		topics[1].push_back({86, 22});
	if (_state.flags[kSeenRoom302])
		topics[1].push_back({86, 26});
	topics[group].push_back({86, group ? 28u : 7u});
	for (auto &list : topics)
		list.push_back({86, 8});
	while (running()) {
		const int choice = choose(topics[group]);
		if (choice < 0)
			return;
		const uint variant = topics[group].remove_at(choice).variant;
		if (variant == 0) {
			byte &doctors = _state.flags[kAskedDoctors];
			say(87, doctors < 2 ? ++doctors : 1 + _random.getRandomBit(), true);
		} else {
			say(87, variant, true);
		}
		if (variant == 8)
			return;
		if (variant == 3 || variant == 5) {
			_npcFrame = 189;
			say(83, 26, true);
			turnErnie(false);
		}
		if (variant == 7 || variant == 28)
			group = 1 - group;
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
