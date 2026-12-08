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

#include "common/algorithm.h"
#include "mm/mm2/data/characters.h"
#include "common/system.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/character_creation.h"

namespace MM {
namespace MM2 {
namespace Views {

static const uint16 kThrowFrameTicks = 0x4b;

static const char *const kMenu2Sexes[] = {
	"Male", "Female"
};

static const char *const kMenu2StatLabels[] = {
	"A - Might.......=", "B - Intellect...=", "C - Personality.=",
	"D - Endurance...=", "E - Speed.......=", "F - Accuracy....=", "G - Luck........="
};

static const int8 kMenu2RaceStatAdjustments[5][7] = {
	{ 0, 0, 0, 0, 0, 0, 0 },
	{ -1, 1, 0, -1, 0, 1, 0 },
	{ 0, -1, 0, 1, -1, 0, 1 },
	{ 0, 0, 0, 0, -1, -1, 2 },
	{ 1, -1, -1, 1, 0, 0, -1 }
};

static const uint16 kMenu2ThrowX[] = {
	0, 24, 40, 40, 40, 40, 280, 264, 216, 192, 184
};

static const byte kMenu2ThrowY[] = {
	0, 0, 0, 0, 0, 0, 41, 44, 41, 44, 42
};

void CharacterCreation::checkEligibility(const byte stats[7], byte eligible[8]) {
	eligible[0] = stats[0] >= 15;
	eligible[1] = stats[0] >= 13 && stats[2] >= 13 && stats[3] >= 13;
	eligible[2] = stats[1] >= 13 && stats[5] >= 13;
	eligible[3] = stats[2] >= 13;
	eligible[4] = stats[1] >= 13;
	eligible[5] = stats[6] >= 13;
	eligible[6] = stats[4] >= 13 && stats[5] >= 13;
	eligible[7] = stats[3] >= 15;
}

void CharacterCreation::rollAttributes() {
	ResidentRandom rng(g_engine->residentSeed());
	Common::fill(_stats, _stats + 7, 0);
	for (uint pass = 0; pass < 3; ++pass) {
		for (uint stat = 0; stat < 7; ++stat) {
			uint16 value = 0;
			rng.range(10, 79, value);
			_stats[stat] += (value & 0xff) / 10;
		}
	}
	g_engine->setResidentSeed(rng.seed());
	checkEligibility(_stats, _eligible);
}

void CharacterCreation::drawOptions() {
	const byte color = textColor();
	if (g_engine->roster().findFreeSlot() < 0)
		g_engine->drawText(9, 11, "*** Roster is Full ***", color, false);
	for (uint i = 0; i < 7; ++i)
		g_engine->drawText(2, 12 + i, kMenu2StatLabels[i], color, false);
	for (uint i = 0; i < 8; ++i)
		g_engine->drawText(0x1b, 12 + i, Common::String::format("- %s", Data::kClassNames[i]), color, false);
	g_engine->drawText(2, 20, "Select Class  (1-8)", color, false);
	g_engine->drawText(2, 21, "Exchange Stat (A-G)  (ENT) to Reroll", color, true);
}

void CharacterCreation::drawRolled(bool showEligible) {
	const byte color = textColor();
	for (uint i = 0; i < 7; ++i)
		g_engine->drawText(20, 12 + i, Common::String::format("%2u", _stats[i]), color, false);
	if (showEligible) {
		for (uint i = 0; i < 8; ++i)
			g_engine->drawText(0x19, 12 + i, _eligible[i] ? Common::String::format("%u", i + 1) : " ", color, false);
	}
	g_engine->updateScreen();
}

void CharacterCreation::redrawScreen() {
	g_engine->clearMenu2Cells(2, 0x0c, 0x26, 0x15);
	drawOptions();
	drawRolled(true);
}

void CharacterCreation::restoreStats() {
	Common::copy(_originalStats, _originalStats + 7, _stats);
}

bool CharacterCreation::msgFocus(const Graphics::Views::FocusMessage &msg) {
	clearInput();
	_throw.loadFile(g_engine->getImageResourceName("throw"));
	const byte color = textColor();
	g_engine->clearMenu2Cells(1, 0x0b, 0x26, 0x16);
	g_engine->drawText(10, 0, "(Create New Characters)", color, false);
	g_engine->drawText(0x0b, 0x17, "('ESC' to go back)", color, false);
	drawOptions();
	startThrow(kShowRoll);
	return true;
}

void CharacterCreation::startThrow(AfterThrow after) {
	_afterThrow = after;
	_throwFrame = 0;
	_state = kThrowing;
	stepThrow();
}

void CharacterCreation::stepThrow() {
	const byte background = g_engine->renderMode() == Common::kRenderCGA ? 1 : 14;
	const Common::Rect visibleRect(8, 8, 0x138, 0x4f);
	while (_throwFrame < 11 && !_throw.empty()) {
		const uint imageIndex = _throwFrame++;
		const Gfx::ImageFrame *frame = _throw.find(imageIndex);
		if (!frame)
			continue;
		const bool leftSide = imageIndex < 5;
		g_engine->fillPixelRectInclusive(leftSide ? 8 : 0xd8, 8, 0x137, 0x33, 0);
		g_engine->fillPixelRectInclusive(leftSide ? 8 : 0xd8, 0x34, 0x137, 0x4e, background);
		g_engine->drawSurfaceClipped(frame->_surface, kMenu2ThrowX[imageIndex] + 8, kMenu2ThrowY[imageIndex] + 8,
			visibleRect, &frame->_mask, true);
		g_engine->updateScreen();
		startWait(kThrowFrameTicks);
		return;
	}
	rollAttributes();
	if (_afterThrow == kShowScreen)
		redrawScreen();
	else
		drawRolled(true);
	_state = kChoose;
}

void CharacterCreation::choose(int key) {
	const byte color = textColor();
	if (key == 27) {
		close();
		return;
	}
	if (key == ' ') {
		startThrow(kShowRoll);
		return;
	}
	if (key == 13) {
		rollAttributes();
		drawRolled(true);
		return;
	}
	if (key >= 'A' && key <= 'G') {
		_exchangeStat = key - 'A';
		g_engine->clearMenu2Cells(2, 0x14, 0x1d, 0x14);
		g_engine->drawText(2, 21, Common::String::format("Exchange Stat (%c) with stat (A-G)?  ", key), color, true);
		_state = kExchange;
		return;
	}
	if (key < '1' || key > '8' || g_engine->roster().findFreeSlot() < 0)
		return;
	_classId = key - '1';
	if (!_eligible[_classId])
		return;
	Common::copy(_stats, _stats + 7, _originalStats);
	g_engine->clearMenu2Cells(0x18, 0x0c, 0x26, 0x14);
	g_engine->clearMenu2Cells(2, 0x15, 0x26, 0x15);
	g_engine->drawText(0x17, 0x0c, Common::String::format("Class= %s", Data::kClassNames[_classId]), color, false);
	for (uint i = 0; i < ARRAYSIZE(Data::kRaceNames); ++i)
		g_engine->drawText(0x19, 0x0e + i, Common::String::format("%u) %s", i + 1, Data::kRaceNames[i]), color, false);
	g_engine->drawText(9, 20, "Race (1-5)   ", color, true);
	_state = kRace;
}

void CharacterCreation::chooseRace(int key) {
	const byte color = textColor();
	if (key == 27) {
		redrawScreen();
		_state = kChoose;
		return;
	}
	_race = key - '1';
	g_engine->drawText(0x17, 0x0d, Common::String::format(" Race= %s", Data::kRaceNames[_race]), color, false);
	for (uint i = 0; i < 7; ++i)
		_stats[i] += kMenu2RaceStatAdjustments[_race][i];
	drawRolled(false);
	g_engine->clearMenu2Cells(0x19, 0x0e, 0x26, 0x13);
	for (uint i = 0; i < ARRAYSIZE(Data::kAlignmentNames); ++i)
		g_engine->drawText(0x19, 0x0f + i, Common::String::format("%u) %s", i + 1, Data::kAlignmentNames[i]), color, false);
	g_engine->drawText(9, 20, "Alignment (1-3)", color, true);
	_state = kAlignment;
}

void CharacterCreation::chooseAlignment(int key) {
	const byte color = textColor();
	if (key == 27) {
		restoreStats();
		redrawScreen();
		_state = kChoose;
		return;
	}
	_alignment = key - '1';
	g_engine->drawText(0x17, 0x0e, Common::String::format("Align= %s", Data::kAlignmentNames[_alignment]), color, false);
	g_engine->clearMenu2Cells(0x19, 0x0f, 0x26, 0x11);
	for (uint i = 0; i < ARRAYSIZE(kMenu2Sexes); ++i)
		g_engine->drawText(0x19, 0x10 + i, Common::String::format("%u) %s", i + 1, kMenu2Sexes[i]), color, false);
	g_engine->drawText(9, 20, "Sex (1-2)      ", color, true);
	_state = kSex;
}

void CharacterCreation::chooseSex(int key) {
	const byte color = textColor();
	if (key == 27) {
		restoreStats();
		redrawScreen();
		_state = kChoose;
		return;
	}
	_sex = key - '1';
	g_engine->drawText(0x17, 0x0f, Common::String::format("  Sex= %s", kMenu2Sexes[_sex]), color, false);
	g_engine->clearMenu2Cells(0x19, 0x10, 0x26, 0x11);
	g_engine->clearMenu2Cells(2, 0x14, 0x15, 0x14);
	g_engine->drawPlayWrappedText("Type Name of Character and", 0, 0, 39, 23, 1, 20, 2, color, 0);
	g_engine->drawPlayWrappedText("Press 'Return' to Save", 0, 0, 39, 23, 0, 21, 2, color, 0);
	g_engine->drawText(0x17, 0x11, "Name:", color, true);
	startTextLine(0x1c, 0x11, 10);
	_state = kName;
}

void CharacterCreation::finishName(const Common::String &name) {
	if (!name.empty()) {
		if (g_engine->roster().createCharacter(_classId, _race, _alignment, _sex, name, _stats))
			g_engine->roster().save(g_engine->rosterSaveName());
		startThrow(kShowScreen);
		return;
	}
	restoreStats();
	redrawScreen();
	_state = kChoose;
}

bool CharacterCreation::tick() {
	if (isWaiting())
		return true;
	if (_state == kThrowing) {
		stepThrow();
		return true;
	}
	if (_state == kName) {
		Common::String name;
		if (stepTextLine(name))
			finishName(name);
		return true;
	}
	for (;;) {
		int key;
		switch (_state) {
		case kChoose:
			key = takeKey();
			if (key < 0)
				return true;
			choose(key);
			break;
		case kExchange:
			key = takeKeyInRange('A', 'G');
			if (key < 0)
				return true;
			if (key >= 'A' && key <= 'G' && key != int('A' + _exchangeStat))
				SWAP(_stats[_exchangeStat], _stats[key - 'A']);
			checkEligibility(_stats, _eligible);
			drawOptions();
			drawRolled(true);
			_state = kChoose;
			break;
		case kRace:
			key = takeKeyInRange('1', '5');
			if (key < 0)
				return true;
			chooseRace(key);
			break;
		case kAlignment:
			key = takeKeyInRange('1', '3');
			if (key < 0)
				return true;
			chooseAlignment(key);
			break;
		case kSex:
			key = takeKeyInRange('1', '2');
			if (key < 0)
				return true;
			chooseSex(key);
			break;
		default:
			return true;
		}
		if (_state == kThrowing || _state == kName || g_engine->focusedView() != this)
			return true;
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
