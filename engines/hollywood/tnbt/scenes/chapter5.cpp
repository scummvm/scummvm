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

#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

// What the doll has on it. The last thing holds it still.
enum { kPlainDoll, kDollWithApron, kDollWithBracelet, kDollWithBoth, kDollWithClamp };

void NextBigThingEngine::startChapter5(bool secondPart) {
	// Liz is dreaming. Between the two parts of her dream comes the first half of chapter 6.
	if (secondPart) {
		_state.items.clear();
		enter(kOtherFilmSet, 2);
	} else {
		_state.items = {kFirstButton, kSecondButton};
		enter(kElevatorPanel, 1);
	}
}

void NextBigThingEngine::updateChapter5Sounds() {
	const uint channel = _scene->musicChannel(), piece = _scene->musicPiece(*this);
	for (Music &music : _musics)
		music.leave();
	if (piece && _musics[channel].sample() == piece)
		resumeMusic(channel, kMusicVolume);
	_noises[0].stop();
	_noises[1].stop();
}

void NextBigThingEngine::advanceChapter5Sounds(uint elapsed) {
	const uint channel = _scene->musicChannel(), piece = _scene->musicPiece(*this);
	if (piece)
		keepMusic(channel, piece, kMusicVolume, elapsed);
	// Where the music is over something strange makes a sound now and then.
	const bool heard = _dreamSound && _dreamSound->isPlaying();
	if (channel != kNoMusic && !_musics[channel].isPlaying() && !heard && !_random.getRandomNumber(99)) {
		const uint sample = 30 + 2 * _random.getRandomNumber(12);
		_dreamSound = &playEffect(sample, 0.5f, 0.4f * kQuiet);
		playEffect(sample + 1, 0.5f, 0.6f * kQuiet);
	}
}

void NextBigThingEngine::chapter5MovieCue(const Common::String &name, uint frame) {
	if (name == "VE15" && frame == 1) {
		playNoise(0, 56, 0.8f, 0.2f);
		playNoise(1, 57, 0.3f, 0.2f);
	} else if (name == "VE15" && frame == 98) {
		_noises[0].set(0.8f, 0.5f);
		_noises[1].set(0.8f, 0.5f);
	} else if (name == "VE15" && frame == 410) {
		playTheme(0, 0.45f, 1000, 9750, kPaintingMusic);
	} else if (name == "VE18" && frame == 90) {
		playEffect(60, 0.5f, kQuiet);
	} else if (name == "VE51" && frame == 288) {
		playMusic(kFilmSetMusic, 3, kMusicVolume, 0.5f, 300, 6521);
	} else if (name == "VE52" && frame == 168) {
		playEffect(127, 1);
	}
}

void NextBigThingEngine::pressElevatorButton(uint chunk, uint frame) {
	playEffect(65);
	animate(chunk, frame + 1, frame + 6);
}

void NextBigThingEngine::setUpElevator() {
	static const AnimationState doorStates[] = {
		{0, 14, kElevatorIsHalfOpen}, {15, 34, kElevatorIsOpen}, {35, 35, kElevatorIsOpen}, {35, 1, kElevatorIsClosed},
		{0, 0, kElevatorIsClosed}
	};
	_actors[kElevator].setStates(doorStates);
	_actors[kElevator].set(kElevatorIsClosed);
}

void NextBigThingEngine::comeFromElevator(bool atOnce) {
	_actors[kElevator].set(atOnce ? kElevatorIsClosed : kElevatorCloses);
	comeIn(1, atOnce);
}

void NextBigThingEngine::takeElevator() {
	const Entrance *entrance = _room.findEntrance(1);
	if (!_atOnce && entrance) {
		waitForActor(kElevator, kElevatorIsClosed);
		_actors[kElevator].set(kElevatorOpens);
		waitForActor(kElevator, kElevatorIsHalfOpen);
		walkInView(Common::Point(entrance->fromX, entrance->fromY), entrance->fromFacing);
		waitForActor(kElevator, kElevatorIsClosed);
	}
	enter(isSecondDream() ? kOtherElevatorPanel : kElevatorPanel, 1, _atOnce);
}

void NextBigThingEngine::advanceElevator(float side) {
	Actor &doors = _actors[kElevator];
	Effect &opening = _ownEffects[8], &closing = _ownEffects[9];
	const uint frame = doors.frame();
	// They close behind Liz, from where they are.
	if ((doors.state() == kElevatorIsHalfOpen || doors.state() == kElevatorIsOpen) && _scene->isInElevator(_state.position)) {
		doors.set(kElevatorCloses);
		doors.setFrame(frame);
	}
	if (doors.state() == kElevatorOpens && !frame) {
		playEffect(opening, 80, side, 1);
	} else if (doors.state() == kElevatorCloses && frame == 33) {
		playEffect(closing, 81, side, 1);
	} else if (doors.state() == kElevatorCloses && frame == 15 && !closing.isPlaying()) {
		opening.fadeOut(200);
		playEffect(closing, 82, side, 1);
	}
	doors.advance();
}

void NextBigThingEngine::chapter5Goals(byte *goals) const {
	const byte *flags = _state.flags;
	if (flags[kVisitedRoom501]) {
		goals[23] = flags[kFoundWish506] ? 2 : 1;
		goals[24] = flags[kWentToMouth503] ? 2 : 1;
		goals[25] = flags[kTunedOrchestra504] ? 2 : 1;
	}
	if (flags[kTalkedToQueenie505])
		goals[26] = flags[kPaintings505] < 5 ? 1 : 2;
	if (flags[kUsedSafe502])
		goals[27] = flags[kUsedPaintWithQueenie505] ? 2 : 1;
	if (flags[kVisitedRoom601])
		goals[31] = flags[kChapter6Phase600] ? 2 : 1;
}

void NextBigThingEngine::chapter5Hint() {
	const byte *flags = _state.flags;
	if (isSecondDream()) {
		secondDreamHint();
	} else if (!flags[kSeenCanvas505]) {
		hint(1, 10, 9);
	} else if (!flags[kTookSewingKit505]) {
		hint(2, 1, 1);
	} else if (hasItem(kFirstButton) || hasItem(kSecondButton)) {
		setHelpGesture(1);
		hint(3, 2, 2);
	} else if (!flags[kVisitedRoom504]) {
		setHelpGesture(1);
		hint(4, 3);
	} else if (!flags[kTookShowerhead502]) {
		setHelpGesture(1);
		hint(5, 4, 3);
	} else if (!flags[kUsedShowerheadWithCardTree503]) {
		setHelpGesture(1);
		hint(6, 5, 4, 5);
	} else if (!flags[kWateredCardTree502]) {
		setHelpGesture(1);
		hint(7, 4, 3);
	} else if (!flags[kTookDanceCard503]) {
		hint(8, 7, 6);
	} else if (!flags[kTunedOrchestra504]) {
		hint(9, 8, 7);
	} else if (flags[kUsedPaintWithQueenie505]) {
		setHelpGesture(2);
		hint(23, 23, 22);
	} else if (!flags[kUsedSafe502]) {
		setHelpGesture(1);
		hint(10, 9, 8);
	} else if (!flags[kUsedTeddyBearWithQueenie505]) {
		hint(12, 12, 11);
	} else if (!flags[kUsedHelmetWithQueenie505]) {
		hint(13, 12, 12);
	} else if (!flags[kTookHipFlask504]) {
		hint(14, 12, 13);
	} else if (!flags[kGaveHipFlask505]) {
		hint(15, 15, 14);
	} else if (!flags[kTookNotebook507]) {
		hint(16, 16, 15);
	} else if (!flags[kUsedNotebookWithQueenie505]) {
		hint(17, 15, 16);
	} else if (!flags[kTookCactusButton507]) {
		setHelpGesture(2);
		hint(18, 18, 17);
	} else if (!flags[kUsedCactusButtonWithQueenie505]) {
		hint(19, 19, 18);
	} else if (!flags[kTookJuicer504]) {
		hint(20, 20, 19);
	} else if (!flags[kUsedJuicerWithFireExtinguisher503]) {
		setHelpGesture(2);
		hint(21, 21, 20, 21);
	} else {
		setHelpGesture(1);
		hint(22, 22);
	}
}

void NextBigThingEngine::secondDreamHint() {
	const byte *flags = _state.flags, doll = flags[kUsedDollWithPieceOfApron510];
	if (!flags[kTookTomTom516]) {
		setHelpGesture(2);
		hint(1, 1, 50);
	} else if (!flags[kUsedTomTomWithAnneMarie515]) {
		hint(2, 2, 51);
	} else if (!flags[kAsked516_94_0]) {
		setHelpGesture(1);
		hint(3, 3, 52);
	} else if (!flags[kTookTickets517]) {
		hint(4, 4, 53);
	} else if (!flags[kTookSheetMusic516]) {
		setHelpGesture(2);
		hint(5, 5, 52);
	} else if (flags[kUsedTomTomWithAnneMarie515] < 2) {
		setHelpGesture(1);
		hint(6, 6, 54);
	} else if (!flags[kTookDoll515]) {
		setHelpGesture(1);
		hint(7, 7, 55, 56);
	} else if (!flags[kVisitedRoom512]) {
		setHelpGesture(1);
		hint(8, 3, 52);
	} else if (!flags[kTookMagnet517]) {
		setHelpGesture(2);
		hint(9, 9, 63);
	} else if (!flags[kMagnetizedApple510]) {
		setHelpGesture(1);
		hint(10, 10, 57, 58);
	} else if (flags[kVisitedRoom512] < 2) {
		hint(11, 11, 52);
	} else if (!flags[kTookPieceOfApron514]) {
		hint(12, 12, 64, 59);
	} else if (doll == kPlainDoll || doll == kDollWithBracelet) {
		setHelpGesture(2);
		hint(13, 13, 60);
	} else if (doll == kDollWithApron) {
		setHelpGesture(2);
		hint(14, 13, 61);
	} else {
		setHelpGesture(2);
		hint(15, 13, 62);
	}
}

NextBigThingEngine::ItemInfo NextBigThingEngine::chapter5Item(byte item) const {
	static const ItemInfo items[] = {
		{0, 1, 49}, {1, 50, 98}, {2, 99, 147}, {3, 148, 196}, {4, 197, 245}, {5, 246, 294}, {6, 295, 343}, {7, 344, 392},
		{8, 393, 441}, {9, 442, 490}, {10, 491, 539}, {11, 540, 588}, {12, 589, 637}, {13, 638, 686}
	};
	static const ItemInfo secondItems[] = {
		{0, 1, 49, 0, 15}, {1, 50, 98, 0, 16}, {2, 99, 147, 0, 17}, {3, 148, 196, 0, 18}, {4, 197, 245, 0, 19},
		{5, 246, 294, 0, 20}, {7, 344, 392, 0, 22}, {8, 393, 441, 0, 23}, {9, 442, 490, 0, 24}, {14, 687, 735, 0, 25},
		{15, 736, 784, 0, 26}, {16, 785, 833, 0, 27}, {17, 834, 882, 0, 28}
	};
	assert(item && item <= (isSecondDream() ? ARRAYSIZE(secondItems) : ARRAYSIZE(items)));
	if (!isSecondDream())
		return items[item - 1];
	if (item == kApple && _state.flags[kMagnetizedApple510])
		return {6, 295, 343, 1, 21};
	ItemInfo info = secondItems[item - 1];
	if (item == kDoll) {
		const uint doll = _state.flags[kUsedDollWithPieceOfApron510];
		info.picture += doll;
		info.firstFrame += doll * 49;
		info.lastFrame += doll * 49;
	}
	return info;
}

void NextBigThingEngine::examineChapter5(byte item) {
	byte *flags = _state.flags;
	if (isSecondDream()) {
		examineSecondDream(item);
		return;
	}
	switch (item) {
	case kFirstButton:
		showItem(item, 1, nextLine(kExaminedFirstButton500, 2));
		break;
	case kSecondButton:
		showItem(item, 1, nextLine(kExaminedSecondButton500, 2));
		break;
	case kSewingKit:
		showItem(item, 3, nextLine(kExaminedSewingKit500, 2));
		break;
	case kShowerhead:
		showItem(item, 4, 0);
		break;
	case kDanceCard:
		showItem(item, 5, flags[kTunedOrchestra504] ? 1 + nextLine(kExaminedDanceCard500, 2) : 0);
		break;
	case kThirdButton:
		showItem(item, 6, nextLine(kExaminedThirdButton500, 2));
		break;
	case kDreamHipFlask:
		showItem(item, 7, nextLineAfter(kExaminedHipFlask500, flags[kGaveHipFlask505]));
		break;
	case kDreamNotebook:
		showItem(item, 8, nextLineAfter(kExaminedNotebook500, flags[kUsedNotebookWithQueenie505]));
		break;
	case kTeddyBear:
		showItem(item, 9, nextLineAfter(kExaminedTeddyBear500, flags[kUsedTeddyBearWithQueenie505]));
		break;
	case kHelmet:
		showItem(item, 10, nextLineAfter(kExaminedHelmet500, flags[kUsedHelmetWithQueenie505]));
		break;
	case kCactusButton:
		showItem(item, 11, nextLineAfter(kExaminedCactusButton500, flags[kUsedCactusButtonWithQueenie505]));
		break;
	case kJuicer:
		if (flags[kUsedJuicerWithFireExtinguisher503] && (!flags[kExaminedJuicer500] || _random.getRandomBit())) {
			showItem(item, 12, 1);
			flags[kExaminedJuicer500] = 1;
		} else {
			showItem(item, 12, 0);
		}
		break;
	case kPaint:
		showItem(item, 13, flags[kPaintings505] < 5 ? 0 : 1);
		break;
	case kCourage:
		showItem(item, 14, nextLine(kExaminedCourage500, 2));
		break;
	default:
		break;
	}
}

void NextBigThingEngine::examineSecondDream(byte item) {
	byte *flags = _state.flags;
	const byte doll = flags[kUsedDollWithPieceOfApron510];
	const uint row = 50 + item;
	switch (item) {
	case kDreamTickets:
		showItem(item, row, nextLine(kExaminedTickets510, 2));
		break;
	case kDreamBracelet:
		if (!flags[kAsked517_92_5]) {
			showItem(item, row, 0);
		} else if (flags[kExaminedBracelet510] < 2) {
			showItem(item, row, 1);
			++flags[kExaminedBracelet510];
		} else {
			showItem(item, row, _random.getRandomBit());
		}
		break;
	case kClamp:
		showItem(item, row, nextLine(kExaminedClamp510, 2));
		break;
	case kMagnet:
		showItem(item, row, nextLine(kExaminedMagnet510, 2));
		break;
	case kTomTom:
		if (!flags[kExaminedTomTom510] || _random.getRandomBit()) {
			showItem(item, row, 0);
			flags[kExaminedTomTom510] = 1;
		} else {
			showItem(item, 9, 0, -1, -1, kOtherJungle);
		}
		break;
	case kApple:
		showItem(item, row, flags[kMagnetizedApple510] ? 2 : nextLine(kExaminedApple510, 2));
		break;
	case kKnife:
		showItem(item, row, nextLine(kExaminedKnife510, 2));
		break;
	case kPieceOfApron:
		showItem(item, row, nextLine(kExaminedPieceOfApron510, 2));
		break;
	case kDoll:
		showItem(item, row, doll == kPlainDoll ? 0 : doll == kDollWithBoth ? 2 : 1);
		break;
	case kSheetMusic:
		showItem(item, row, 0);
		break;
	case kDreamParachute:
		showItem(item, row, nextLine(kExaminedParachute510, 2));
		break;
	case kDreamCrank:
		showItem(item, row, nextLine(kExaminedCrank510, 2));
		break;
	case kDreamJacket:
		showItem(item, row, nextLine(kExaminedJacket510, 2));
		break;
	default:
		break;
	}
}

void NextBigThingEngine::combineChapter5(byte item) {
	if (isSecondDream()) {
		combineSecondDream(item);
		return;
	}
	const auto together = [&](byte one, byte other) { return (item == one && _held == other) || (item == other && _held == one); };
	if (together(kSewingKit, kFirstButton) || together(kSewingKit, kSecondButton)) {
		inventoryLine(15, 0);
	} else if (together(kSewingKit, kThirdButton) || (item == kDanceCard && _held == kSewingKit)) {
		inventoryLine(16, 0);
	} else if (together(kTeddyBear, kCactusButton)) {
		inventoryLine(21, 0);
	} else if (together(kTeddyBear, kHelmet)) {
		inventoryLine(22, 0);
	} else if (together(kTeddyBear, kDreamHipFlask)) {
		inventoryLine(23, 0);
	} else if (together(kTeddyBear, kDanceCard)) {
		inventoryLine(24, 0);
	} else {
		switch (_held) {
		case kSewingKit:
			inventoryLine(17, 0);
			break;
		case kShowerhead:
			inventoryLine(18, 0);
			break;
		case kCactusButton:
			inventoryLine(26, nextLine(kUsedCactusButton500, 2));
			break;
		case kJuicer:
			inventoryLine(25, nextLine(kUsedJuicer500, 2));
			break;
		case kPaint:
			inventoryLine(20, nextLine(kUsedPaint500, 2));
			break;
		case kCourage:
			inventoryLine(19, 0);
			break;
		default:
			refuse();
			break;
		}
	}
}

void NextBigThingEngine::combineSecondDream(byte item) {
	byte *flags = _state.flags, &doll = flags[kUsedDollWithPieceOfApron510];
	const auto together = [&](byte one, byte other) { return (item == one && _held == other) || (item == other && _held == one); };
	if (together(kApple, kMagnet)) {
		removeItem(kMagnet);
		_held = 0;
		flags[kMagnetizedApple510] = 1;
		showItem(kApple, 2, 1, -1, -1, 0);
	} else if (together(kDoll, kPieceOfApron) || together(kDoll, kDreamBracelet)) {
		const bool apron = item == kPieceOfApron || _held == kPieceOfApron, ready = doll != kPlainDoll;
		removeItem(apron ? kPieceOfApron : kDreamBracelet);
		_held = 0;
		if (apron && !ready)
			inventoryLine(64, 2);
		doll = ready ? kDollWithBoth : apron ? kDollWithApron : kDollWithBracelet;
		showItem(kDoll, 64, ready);
	} else if (together(kDoll, kClamp)) {
		if (doll != kDollWithBoth) {
			inventoryLine(67, doll == kPlainDoll ? 0 : 1);
			return;
		}
		removeItem(kClamp);
		_held = 0;
		doll = kDollWithClamp;
		showItem(kDoll, 67, 2);
		endDream();
	} else if (together(kDoll, kDreamTickets)) {
		inventoryLine(75, 0);
	} else if (together(kDoll, kApple)) {
		inventoryLine(76, 0);
	} else if (together(kDoll, kDreamJacket)) {
		inventoryLine(79, 0);
	} else if (together(kTomTom, kSheetMusic)) {
		inventoryLine(71, 0);
	} else if (together(kTomTom, kDreamCrank)) {
		inventoryLine(72, 0);
	} else if (together(kKnife, kApple)) {
		inventoryLine(73, 0);
	} else {
		switch (_held) {
		case kClamp:
			inventoryLine(68, nextLine(kUsedClamp510, 2));
			break;
		case kMagnet:
			// The clamp and the crank are made of metal.
			if (item == kClamp || item == kDreamCrank)
				inventoryLine(69, 0);
			else
				inventoryLine(70, nextLine(kUsedMagnet510, 2));
			break;
		case kKnife:
			inventoryLine(74, nextLine(kUsedKnife510, 2));
			break;
		case kDreamParachute:
			inventoryLine(78, nextLine(kUsedParachute510, 2));
			break;
		case kDreamCrank:
			inventoryLine(77, 0);
			break;
		default:
			refuse();
			break;
		}
	}
}

void NextBigThingEngine::refuseAloud() {
	speak(TextStore::textId(0, 3 + 2 * _random.getRandomNumber(2), 0));
}

void NextBigThingEngine::endDream() {
	// Liz is herself again, and wakes up.
	if (_inventory)
		toggleInventory();
	showGoal(28, TextStore::textId(500, 67, 10));
	_noises[0].fadeOut(300);
	for (Music &music : _musics)
		music.fadeOut(1500);
	playMovie("VE53");
	startChapter6();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
