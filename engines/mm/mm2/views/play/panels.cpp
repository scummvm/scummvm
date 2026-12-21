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

#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/characters.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/console.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/views/views.h"
#include "mm/mm2/views/play/panels.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"

namespace MM {
namespace MM2 {
namespace Views {

static const char *const kOptionLabels[] = {
	"  OPTIONS  ", "\x05\x05\x05\x05\x05\x05\x05\x05\x05\x05\x05",
	"\x18 Forward  ", "\x19 Move Back", "\x1a Turn Left", "\x1b Turn Rght",
	"B Bash Door", "C Controls ", "D Dismiss  ", "E Exchange ",
	"Q Quick Ref", "R Rest     ", "S Search   ", "U Unlock   ", "# View Char"
};

static const byte kMessageColumns[] = { 0x0c, 0x15, 0x1f };

static const char *const kConditionNames[] = {
	"Good", "Cursed", "Silenced", "Diseased", "Poisoned", "Asleep",
	"Paralyzed", "Unconscious", "Dead", "Stone", "Eradicated"
};

static const char *const kSpellErrors[] = {
	"", "", "Not in Combat", "Combat Only", "Outdoors Only", "Not Enough Gems", "Not Enough Pts"
};

bool DirtyRegionServices::redrawRegions(byte *resident, uint residentSize) {
	if (!resident || residentSize <= Data::kDisplayedMonsterPicture)
		return false;
	resetViewport();
	resident[Data::kDisplayedMonsterPicture] = 0xff;
	reloadMapResources();
	if ((resident[Data::kDirtyRegions] & (Data::kRedrawStatus | Data::kRedrawParty)) == (Data::kRedrawStatus | Data::kRedrawParty)) {
		setTextColor(resident[Data::kFrameColor]);
		drawStatusSeparator();
		setTextColor(resident[Data::kNormalTextColor]);
	}
	if (resident[Data::kDirtyRegions] & Data::kRedrawStatus)
		drawStatusBar();
	if (resident[Data::kDirtyRegions] & Data::kRedrawParty)
		drawPartyList();
	if (resident[Data::kDirtyRegions] & Data::kRedrawMap) {
		drawPlayView();
		copyPlayView();
	}
	resident[Data::kDirtyRegions] = 0;
	return true;
}

void PlayPanelsView::drawPlayBorderJunctions() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.setTextCursor(0, 0x12);
	w.writeCharacter(0x0b);
	w.setTextCursor(0x27, 0x12);
	w.writeCharacter(0x0b);
	w.setTextCursor(0x0c, 0x10);
	w.writeCharacter(5);
	w.setTextCursor(0x15, 0x10);
	w.writeCharacter(5);
	w.setTextCursor(0x1f, 0x10);
	w.writeCharacter(5);
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
}

void PlayPanelsView::drawPlayStatusSeparator() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.setTextCursor(2, 0x17);
	for (int remaining = 0x24; remaining; --remaining)
		w.writeCharacter(5);
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
}

void PlayPanelsView::drawPlayStatusSeparators() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.drawVerticalBorder(0x10, 0x12, 0x0c);
	w.drawVerticalBorder(0x10, 0x12, 0x15);
	w.drawVerticalBorder(0x10, 0x12, 0x1f);
}

void PlayPanelsView::prepareFrame(Frame frame) {
	if (frame != Frame::partial)
		g_engine->playResidentState()[Data::kStatusMessageVisible] = 0;
	_frame = frame;
	_paint = Paint::frame;
}

void PlayPanelsView::selectPanel(Data::PlayPanelMode mode, bool refreshStatus) {
	byte &selected = g_engine->playResidentState()[Data::kPanelMode];
	const bool changed = selected != mode;
	selected = mode;
	redrawSidePanel();
	if (changed || refreshStatus)
		redrawStatus();
}

void PlayPanelsView::redrawSidePanel() {
	_paint = Paint::side;
	draw();
}

void PlayPanelsView::redrawStatus() {
	g_engine->playResidentState()[Data::kStatusMessageVisible] = 0;
	_paint = Paint::status;
	draw();
}

void PlayPanelsView::redrawDate() {
	g_engine->playResidentState()[Data::kStatusMessageVisible] = 0;
	_paint = Paint::date;
	draw();
}

void PlayPanelsView::draw() {
	const Paint paint = _paint;
	_paint = Paint::none;
	switch (paint) {
	case Paint::none:
		break;
	case Paint::frame:
		if (_frame != Frame::partial)
			drawPlayScreenFrame();
		if (_frame == Frame::initial)
			drawDateAndFacing();
		drawPlayPartyList();
		if (_frame == Frame::full)
			drawStatusBar();
		break;
	case Paint::side:
		if (g_engine->playResidentState()[Data::kPanelMode] == Data::kProtectionPanel)
			drawProtectionPanel();
		else
			drawOptionsPanel();
		break;
	case Paint::status:
		drawStatusBar();
		break;
	case Paint::date:
		drawDateAndFacing();
		break;
	}
}

void PlayPanelsView::drawPlayScreenFrame() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.drawCharacterFrame();
	w.drawHorizontalBorder(0, 0x27, 0x10);
	w.drawHorizontalBorder(0, 0x27, 0x12);
	w.drawVerticalBorder(0, 0x10, 0x1b);
	drawPlayStatusSeparators();
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
}

void PlayPanelsView::drawPlayPartyList() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	byte column = 1;
	for (uint16 index = 0; index < 8; ++index) {
		const byte row = (byte)(index / 2 + 0x13);
		const uint16 slot = Data::partyRosterSlot(g_engine->_playState.resident.data(), index);
		if (slot == 0xffff) {
			w.clearTextCells(column, row, column + 0x12, row, g_engine->getScreen()->mainGraphicsWindow());
		} else {
			const Data::CharacterRecord member(&g_engine->_playState.resident[(uint16)(Data::kRoster + slot * Data::kCharacterRecordSize)]);
			w.setTextCursor(column, row);
			w.writeCharacter(' ');
			w.writeCharacter(index + '1');
			w.writeCharacter(')');
			w.setTextHighlight(member.condition() != Data::kHealthy);
			w.writeCharacter(' ');
			w.writeWrappedString(member.name());
			w.writeCharacter(' ');
			w.setTextHighlight(0);
			w.writeCharacter('/');
			const uint16 hitPoints = member.hitPoints();
			if (hitPoints < 1000) {
				w.writePaddedNumber(hitPoints, 1, ' ');
				if (hitPoints < 100)
					w.writeCharacter(' ');
				if (hitPoints < 10)
					w.writeCharacter(' ');
			} else {
				w.writeWrappedString("+++");
			}
		}
		column = column == 1 ? 0x14 : 1;
	}
}

void PlayPanelsView::drawOptionsPanel() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.clearTextCells(0x1c, 1, 0x26, 0x0f, g_engine->getScreen()->mainGraphicsWindow());
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.setTextCursor(0x1b, 9);
	w.writeCharacter(0x0b);
	w.setTextCursor(0x27, 9);
	w.writeCharacter(0x0b);
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
	for (uint i = 0; i < ARRAYSIZE(kOptionLabels); ++i) {
		w.setTextCursor(0x1c, (byte)(i + 1));
		w.writeWrappedString(kOptionLabels[i]);
	}
}

void PlayPanelsView::drawProtectionPanel() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.clearTextCells(0x1c, 1, 0x26, 0x0f, g_engine->getScreen()->mainGraphicsWindow());
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.drawHorizontalBorder(0x1b, 0x27, 9);
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
	w.setTextCursor(0x1c, 10);
	w.writeWrappedString("Light     )");
	w.setTextCursor(0x1c, 11);
	w.writeWrappedString("Magic     %");
	w.setTextCursor(0x1c, 12);
	w.writeWrappedString("Forces    %");
	const auto &state = g_engine->playResidentState();
	const byte light = state[Data::kLightRemaining];
	const byte magic = state[Data::kProtectionFromMagic];
	const byte forces = state[Data::kProtectionFromElements];
	w.setTextCursor((byte)(0x24 - (light > 9) - (light > 99)), 10);
	w.writeCharacter('(');
	w.writePaddedNumber(light, 1, ' ');
	w.setTextCursor((byte)(0x25 - (magic > 9) - (magic > 99)), 11);
	w.writePaddedNumber(magic, 1, ' ');
	w.setTextCursor((byte)(0x25 - (forces > 9) - (forces > 99)), 12);
	w.writePaddedNumber(forces, 1, ' ');
	if (state[Data::kLevitation]) {
		w.setTextCursor(0x1c, 13);
		w.writeWrappedString("Levitate");
	}
	if (state[Data::kWalkOnWater]) {
		w.setTextCursor(0x1c, 14);
		w.writeWrappedString("Walk/Water");
	}
	if (state[Data::kGuardDog]) {
		w.setTextCursor(0x1c, 15);
		w.writeWrappedString("Guard Dog");
	}
	g_engine->mapView().drawAutomapPanel();
}

void PlayPanelsView::drawCenteredPlayMessage(const char *text) {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.drawHorizontalBorder(0, 0x27, 0x12);
	if (!g_engine->_playState.resident[Data::kStatusMessageVisible]) {
		w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
		for (byte row = 0x10; row <= 0x12; row += 2) {
			for (byte column : kMessageColumns) {
				w.setTextCursor(column, row);
				w.writeCharacter(5);
			}
		}
	}
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
	w.clearTextCells(1, 0x11, 0x26, 0x11, g_engine->getScreen()->mainGraphicsWindow());
	w.setTextAlignment(2);
	w.setTextCursor(0, 0x11);
	w.writeWrappedString(text);
	w.setTextAlignment(0);
}

void PlayPanelsView::writeConditionName(byte condition) {
	byte index = 0;
	if (condition && condition < Data::kTerminalCondition) {
		bool more;
		do {
			++index;
			more = condition != Data::kCursed;
			condition >>= 1;
		} while (more);
	} else if (condition == Data::kDead) {
		index = 8;
	} else if (condition == Data::kStone) {
		index = 9;
	} else if (condition) {
		index = 10;
	}
	g_engine->getScreen()->windows().writeWrappedString(kConditionNames[index]);
}

void PlayPanelsView::drawQuickReference() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	g_engine->getScreen()->clearMenu2Cells(0, 0, 0x27, 0x18);
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.drawCharacterFrame();
	w.drawHorizontalBorder(0, 0x27, 0x0b);
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
	w.setTextCursor(1, 1);
	w.writeWrappedString("#     Name    Hit Points  Spell Points");
	w.setTextCursor(1, 0x0c);
	w.writeWrappedString("# Lvl SL AC Age Gems  Food Condition  ");
	for (uint16 index = 0; index < 8 && Data::partyRosterSlot(g_engine->_playState.resident.data(), index) != 0xffff; ++index) {
		const byte *character = &g_engine->_playState.resident[(uint16)(Data::kRoster + Data::partyRosterSlot(g_engine->_playState.resident.data(), index) * Data::kCharacterRecordSize)];
		const byte row = (byte)(index + 3);
		w.setTextCursor(1, row);
		w.writeCharacter(index + '1');
		w.writeCharacter(')');
		w.writeCharacter(' ');
		w.writeWrappedString(reinterpret_cast<const char *>(character));
		w.writeCharacter(' ');
		w.writePaddedNumber(READ_LE_UINT16(character + Data::kHitPoints), 1, ' ');
		w.setTextCursor(0x14, row);
		w.writeCharacter('/');
		w.writePaddedNumber(READ_LE_UINT16(character + Data::kCurrentMaxHitPoints), 1, ' ');
		w.setTextCursor(0x1b, row);
		w.writePaddedNumber(READ_LE_UINT16(character + Data::kSpellPoints), 1, ' ');
		w.setTextCursor(0x20, row);
		w.writeCharacter('/');
		w.writePaddedNumber(READ_LE_UINT16(character + Data::kMaxSpellPoints), 1, ' ');
		const byte statRow = (byte)(index + 0x0e);
		w.setTextCursor(1, statRow);
		w.writeCharacter(index + '1');
		w.writeCharacter(')');
		w.writeCharacter(' ');
		w.writePaddedNumber(character[Data::kCurrentLevel], 1, ' ');
		w.setTextCursor(8, statRow);
		w.writePaddedNumber(character[Data::kCurrentSpellLevel], 1, ' ');
		w.setTextCursor(10, statRow);
		w.writePaddedNumber(character[Data::kArmorClass], 1, ' ');
		w.setTextCursor(0x0e, statRow);
		w.writePaddedNumber(character[Data::kAgeYears], 1, ' ');
		w.setTextCursor(0x12, statRow);
		w.writePaddedNumber(READ_LE_UINT16(character + Data::kGems), 1, ' ');
		w.setTextCursor(0x18, statRow);
		w.writePaddedNumber(character[Data::kFood], 1, ' ');
		w.setTextCursor(0x1c, statRow);
		writeConditionName(character[Data::kCondition]);
	}
	drawEscToGoBackPrompt();
}

void PlayPanelsView::drawSpellCastError(byte index) {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	const byte row = g_engine->_playState.resident[Data::kPanelMode] == Data::kCombatPanel ? 0x0f : 0x14;
	w.clearTextCells(1, row, 0x26, row + 2, g_engine->getScreen()->mainGraphicsWindow());
	w.setTextCursor((byte)(0x10 - (strlen(kSpellErrors[index]) >> 1)), row + 1);
	w.writeWrappedString("*** ");
	w.writeWrappedString(kSpellErrors[index]);
	w.writeWrappedString(" ***");
	g_engine->updateScreen();
}

void PlayPanelsView::drawPressSpacePrompt() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextCursor(9, 0x17);
	w.writeWrappedString(Data::kContinuePrompt);
}

void PlayPanelsView::drawEscToGoBackPrompt() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextCursor(0x0b, 0x17);
	w.writeWrappedString(Data::kEscapePrompt);
}

void PlayPanelsView::drawStatusBar() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	drawPlayStatusSeparators();
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
	drawDateAndFacing();
}

void PlayPanelsView::drawDateAndFacing() {
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextCursor(1, 0x11);
	if (g_engine->_playState.resident[Data::kPanelMode] == Data::kProtectionPanel)
		w.writeWrappedString("'O' Options");
	else if (g_engine->_playState.resident[Data::kPanelMode] == Data::kOptionsPanel)
		w.writeWrappedString("'P' Protect");
	const uint16 calendar = (uint16)(READ_LE_UINT16(&g_engine->_playState.resident[Data::kCalendarIndex]) * 2);
	w.setTextCursor(0x0d, 0x11);
	w.writeWrappedString("Day=");
	w.writePaddedNumber(READ_LE_UINT16(&g_engine->_playState.resident[(uint16)(Data::kCalendarDays + calendar)]), 3, ' ');
	w.writeCharacter(' ');
	w.setTextCursor(0x16, 0x11);
	w.writeWrappedString("Year=");
	w.writePaddedNumber(READ_LE_UINT16(&g_engine->_playState.resident[(uint16)(Data::kCalendarYears + calendar)]), 4, ' ');
	w.setTextCursor(0x20, 0x11);
	w.writeWrappedString("Face= ");
	w.writeCharacter(g_engine->_playState.resident[Data::kPlayFacing]);
}

void PlayPanelsView::refreshStatus() {
	if (g_engine->playResidentState()[Data::kStatusMessageVisible]) {
		g_engine->getScreen()->selectPage(0);
		redrawStatus();
		g_engine->updateScreen();
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
