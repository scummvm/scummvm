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
#include "common/system.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/gfx/images.h"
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

static const uint16 kMenu2ThrowX[] = {
	0, 24, 40, 40, 40, 40, 280, 264, 216, 192, 184
};

static const byte kMenu2ThrowY[] = {
	0, 0, 0, 0, 0, 0, 41, 44, 41, 44, 42
};

void CharacterCreation::drawOptions() {
	const byte color = textColor();
	if (g_engine->roster().findFreeSlot() < 0)
		g_engine->getScreen()->drawText(9, 11, "*** Roster is Full ***", color, false);
	for (uint i = 0; i < Data::kRollCount; ++i)
		g_engine->getScreen()->drawText(2, 12 + i, kMenu2StatLabels[i], color, false);
	for (uint i = 0; i < Data::kClassCount; ++i)
		g_engine->getScreen()->drawText(0x1b, 12 + i, Common::String::format("- %s", Data::kClassNames[i]), color, false);
	g_engine->getScreen()->drawText(2, 20, "Select Class  (1-8)", color, false);
	g_engine->getScreen()->drawText(2, 21, "Exchange Stat (A-G)  (ENT) to Reroll", color, false);
}

void CharacterCreation::drawRolled() {
	const byte color = textColor();
	for (uint i = 0; i < Data::kRollCount; ++i)
		g_engine->getScreen()->drawText(20, 12 + i, Common::String::format("%2u", _roll.stats[i]), color, false);
	for (uint i = 0; i < Data::kClassCount; ++i)
		g_engine->getScreen()->drawText(0x19, 12 + i, _roll.eligible[i] ? Common::String::format("%u", i + 1) : " ", color, false);
}

void CharacterCreation::rollAttributes() {
	g_engine->setResidentSeed(_roll.roll(g_engine->residentSeed()));
}

void CharacterCreation::draw() {
	const byte color = textColor();
	g_engine->getScreen()->clearMenu2Cells(1, 0x0b, 0x26, 0x16);
	g_engine->getScreen()->drawText(10, 0, "(Create New Characters)", color, false);
	g_engine->getScreen()->drawText(0x0b, 0x17, Data::kEscapePrompt, color, false);
	drawOptions();
	for (uint i = 0; i < _throwFrame; ++i)
		drawThrow(i);
	if (!_rolled)
		return;
	drawRolled();
	if (_state == kExchange) {
		g_engine->getScreen()->clearMenu2Cells(2, 0x14, 0x1d, 0x14);
		g_engine->getScreen()->drawText(2, 21, Common::String::format("Exchange Stat (%c) with stat (A-G)?  ", 'A' + _exchangeStat), color, false);
		return;
	}
	if (_state < kRace)
		return;
	g_engine->getScreen()->clearMenu2Cells(0x18, 0x0c, 0x26, 0x14);
	g_engine->getScreen()->clearMenu2Cells(2, 0x15, 0x26, 0x15);
	g_engine->getScreen()->drawText(0x17, 0x0c, Common::String::format("Class= %s", Data::kClassNames[_classId]), color, false);
	for (uint i = 0; i < ARRAYSIZE(Data::kRaceNames); ++i)
		g_engine->getScreen()->drawText(0x19, 0x0e + i, Common::String::format("%u) %s", i + 1, Data::kRaceNames[i]), color, false);
	g_engine->getScreen()->drawText(9, 20, "Race (1-5)   ", color, false);
	if (_state == kRace)
		return;
	g_engine->getScreen()->drawText(0x17, 0x0d, Common::String::format(" Race= %s", Data::kRaceNames[_race]), color, false);
	g_engine->getScreen()->clearMenu2Cells(0x19, 0x0e, 0x26, 0x13);
	for (uint i = 0; i < ARRAYSIZE(Data::kAlignmentNames); ++i)
		g_engine->getScreen()->drawText(0x19, 0x0f + i, Common::String::format("%u) %s", i + 1, Data::kAlignmentNames[i]), color, false);
	g_engine->getScreen()->drawText(9, 20, "Alignment (1-3)", color, false);
	if (_state == kAlignment)
		return;
	g_engine->getScreen()->drawText(0x17, 0x0e, Common::String::format("Align= %s", Data::kAlignmentNames[_alignment]), color, false);
	g_engine->getScreen()->clearMenu2Cells(0x19, 0x0f, 0x26, 0x11);
	for (uint i = 0; i < ARRAYSIZE(kMenu2Sexes); ++i)
		g_engine->getScreen()->drawText(0x19, 0x10 + i, Common::String::format("%u) %s", i + 1, kMenu2Sexes[i]), color, false);
	g_engine->getScreen()->drawText(9, 20, "Sex (1-2)      ", color, false);
	if (_state == kSex)
		return;
	g_engine->getScreen()->drawText(0x17, 0x0f, Common::String::format("  Sex= %s", kMenu2Sexes[_sex]), color, false);
	g_engine->getScreen()->clearMenu2Cells(0x19, 0x10, 0x26, 0x11);
	g_engine->getScreen()->clearMenu2Cells(2, 0x14, 0x15, 0x14);
	g_engine->getScreen()->drawPlayWrappedText("Type Name of Character and", 0, 0, 39, 23, 1, 20, 2, color, 0);
	g_engine->getScreen()->drawPlayWrappedText("Press 'Return' to Save", 0, 0, 39, 23, 0, 21, 2, color, 0);
	g_engine->getScreen()->drawText(0x17, 0x11, "Name:", color, false);
	drawTextLine();
}

bool CharacterCreation::msgFocus(const Graphics::Views::FocusMessage &msg) {
	clearInput();
	g_engine->resources().loadImage("throw", _throw);
	_rolled = false;
	startThrow();
	return true;
}

void CharacterCreation::choose(int key) {
	if (key == 27) {
		close();
		return;
	}
	if (key == ' ') {
		startThrow();
	} else if (key == 13) {
		rollAttributes();
	} else if (key >= 'A' && key <= 'G') {
		_exchangeStat = key - 'A';
		_state = kExchange;
	} else if (key >= '1' && key <= '8' && g_engine->roster().findFreeSlot() >= 0 && _roll.eligible[key - '1']) {
		_classId = key - '1';
		_state = kRace;
	}
	redraw();
}

void CharacterCreation::chooseAlignment(int key) {
	if (key == 27) {
		_roll.resetRace();
		_state = kChoose;
	} else {
		_alignment = key - '1';
		_state = kSex;
	}
	redraw();
}

void CharacterCreation::chooseRace(int key) {
	if (key == 27) {
		_state = kChoose;
	} else {
		_race = key - '1';
		_roll.selectRace(_race);
		_state = kAlignment;
	}
	redraw();
}

void CharacterCreation::chooseSex(int key) {
	if (key == 27) {
		_roll.resetRace();
		_state = kChoose;
	} else {
		_sex = key - '1';
		startTextLine(0x1c, 0x11, 10);
		_state = kName;
	}
	redraw();
}

void CharacterCreation::drawThrow(uint imageIndex) {
	const Gfx::ImageFrame *frame = _throw.find(imageIndex);
	if (!frame)
		return;
	const byte background = g_engine->renderMode() == Common::kRenderCGA ? 1 : 14;
	const Common::Rect visibleRect(8, 8, 0x138, 0x4f);
	const bool leftSide = imageIndex < 5;
	g_engine->getScreen()->fillPixelRectInclusive(leftSide ? 8 : 0xd8, 8, 0x137, 0x33, 0);
	g_engine->getScreen()->fillPixelRectInclusive(leftSide ? 8 : 0xd8, 0x34, 0x137, 0x4e, background);
	g_engine->getScreen()->drawSurfaceClipped(frame->_surface, kMenu2ThrowX[imageIndex] + 8, kMenu2ThrowY[imageIndex] + 8,
		visibleRect, &frame->_mask, false);
}

void CharacterCreation::finishName(const Common::String &name) {
	if (name.empty()) {
		_roll.resetRace();
		_state = kChoose;
	} else {
		Roster candidate = g_engine->roster();
		if (candidate.createCharacter(_classId, _race, _alignment, _sex, name, _roll.stats) && saveRoster(candidate)) {
			_rolled = false;
			startThrow();
		} else {
			startTextLine(0x1c, 0x11, 10);
		}
	}
	redraw();
}

void CharacterCreation::startThrow() {
	_throwFrame = 0;
	_state = kThrowing;
	stepThrow();
}

void CharacterCreation::stepThrow() {
	redraw();
	while (_throwFrame < ARRAYSIZE(kMenu2ThrowX) && !_throw.empty()) {
		const uint index = _throwFrame++;
		if (!_throw.find(index))
			continue;
		startWait(kThrowFrameTicks);
		return;
	}
	rollAttributes();
	_rolled = true;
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
			if (key != 27)
				_roll.exchange(_exchangeStat, key - 'A');
			redraw();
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
