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

#include "common/endian.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/party_order.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

bool PartyOrder::dismiss() {
	byte *state = g_engine->playResidentState().data();
	beginDialog();
	g_engine->setActiveDisplayPage(0);
	scripts().drawTrainingEscape();
	const uint16 prompt = READ_LE_UINT16(state + 0x2ab4);
	_last = state[0x426] + '0';
	state[uint16(prompt + 16)] = _last;
	scripts().drawCenteredMessage(reinterpret_cast<const char *>(state + prompt));
	state[0x430] = 1;
	_phase = kDismiss;
	waitCursor(scripts().centeredWindow.column, scripts().centeredWindow.row);
	return tick();
}

bool PartyOrder::reorder(byte first) {
	beginDialog();
	_first = _second = 0x1b;
	_inCombat = first != 0xff;
	_last = g_engine->playResidentState()[0x426] + '0';
	byte *state = g_engine->playResidentState().data();
	const uint16 firstPrompt = READ_LE_UINT16(state + 0x2ad4), secondPrompt = READ_LE_UINT16(state + 0x2ad6);
	state[uint16(firstPrompt + 0x0e)] = _last;
	state[uint16(secondPrompt + 10)] = _last;
	g_engine->setActiveDisplayPage(0);
	Gfx::Windows &w = g_engine->windows();
	_window = w.createTextWindow(9, 8, 0x1e, 0x0d);
	w.textWindow(_window).restoreMode = 1;
	w.textWindow(_window).background = state[0x342];
	w.activateTextWindow(_window);
	w.setTextWindowCachedFile(0);
	w.setTextColor(state[0x345]);
	w.drawStandardDialogBorder();
	w.setTextCursor(2, 1);
	w.writeWrappedString(reinterpret_cast<const char *>(state + firstPrompt));
	w.setTextCursor(6, 2);
	w.writeWrappedString(reinterpret_cast<const char *>(state + secondPrompt));
	w.setTextCursor(2, 4);
	w.writeWrappedString(reinterpret_cast<const char *>(state + READ_LE_UINT16(state + 0x4a0)));
	w.setTextCursor(0x13, 1);
	g_engine->updateScreen();
	_phase = kFirst;
	if (_inCombat) {
		_first = first;
		w.writeCharacter(first + '1');
		w.setTextCursor(0x13, 2);
		_phase = kSecond;
	}
	waitWindowCursor();
	return tick();
}

bool PartyOrder::handleInput(uint16 key) {
	Common::Array<byte> &state = g_engine->playResidentState();
	if (_phase == kDismiss) {
		if (key != 0x1b) {
			const int16 slot = key >= '1' && key <= _last ?
				int16(READ_LE_UINT16(&state[0x416 + (key - '1') * 2])) : -1;
			if (slot < 24)
				return waitCursor(scripts().centeredWindow.column, scripts().centeredWindow.row);
			if (!Data::removePartyRosterSlot(state.data(), state.size(), slot)) return false;
			state[0x430] = 3;
		}
		scripts().drawPlayStatusSeparator();
		return handleDirtyRegions(state.data(), state.size(), scripts()) && endDialog();
	}
	if (key != 0x1b && (key < '1' || key > _last)) return waitWindowCursor();
	Gfx::Windows &w = g_engine->windows();
	if (key != 0x1b) {
		w.writeCharacter(byte(key));
		if (_phase == kFirst) {
			_first = key - '1';
			w.setTextCursor(0x13, 2);
			_phase = kSecond;
			return waitWindowCursor();
		}
		_second = key - '1';
	}
	w.deactivateTextWindow(_window);
	g_engine->updateScreen();
	if (!_inCombat) {
		if (exchanged()) {
			const uint16 slot = READ_LE_UINT16(&state[0x416 + _first * 2]);
			WRITE_LE_UINT16(&state[0x416 + _first * 2], READ_LE_UINT16(&state[0x416 + _second * 2]));
			WRITE_LE_UINT16(&state[0x416 + _second * 2], slot);
			if (_first != _second) g_engine->panels().drawPlayPartyList();
		}
		g_engine->updateScreen();
		g_engine->setActiveDisplayPage(1);
	}
	return endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
