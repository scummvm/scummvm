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

#include "mm/mm2/data/resident.h"
#include "common/endian.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/party_order.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

bool PartyOrder::dismiss() {
	_phase = kDismiss;
	beginDialog();
	return true;
}

bool PartyOrder::reorder(byte first) {
	_inCombat = first != 0xff;
	_first = _inCombat ? first : 0x1b;
	_second = 0x1b;
	_phase = _inCombat ? kSecond : kFirst;
	beginDialog();
	return true;
}

bool PartyOrder::msgFocus(const Graphics::Views::FocusMessage &msg) {
	byte *state = g_engine->playResidentState().data();
	_last = state[Data::kPartyCount] + '0';
	g_engine->getScreen()->selectPage(0);

	if (_phase == kDismiss) {
		g_engine->drawElements();
		state[Data::kDirtyRegions] = Data::kRedrawStatus;
		waitCursor(scripts().centeredWindow.column, scripts().centeredWindow.row);
	} else {
		Gfx::Windows &w = g_engine->getScreen()->windows();
		_window = w.createTextWindow(9, 8, 0x1e, 0x0d);
		w.textWindow(_window).restoreMode = 1;
		w.textWindow(_window).background = state[Data::kBackgroundColor];
		w.activateTextWindow(_window);
		g_engine->drawElements();
		waitWindowCursor();
	}
	return tick();
}

void PartyOrder::draw() {
	if (_phase == kDismiss) {
		scripts().drawEscapePrompt();
		scripts().drawCenteredMessage(Common::String::format("Dismiss whom (1-%c)?", _last).c_str());
		return;
	}

	const byte *state = g_engine->playResidentState().data();
	Gfx::Windows &w = g_engine->getScreen()->windows();
	w.setTextWindowCachedFile(0);
	w.setTextColor(state[Data::kMenuTextColor]);
	w.drawStandardDialogBorder();
	w.setTextCursor(2, 1);
	w.writeWrappedString(Common::String::format("Exchange (1 - %c)", _last).c_str());
	w.setTextCursor(6, 2);
	w.writeWrappedString(Common::String::format("with (1 - %c)", _last).c_str());
	w.setTextCursor(2, 4);
	w.writeWrappedString(Data::kEscapePrompt);
	w.setTextCursor(0x13, 1);
	if (_phase == kSecond) {
		w.writeCharacter(_first + '1');
		w.setTextCursor(0x13, 2);
	}
	g_engine->updateScreen();
}

bool PartyOrder::handleInput(uint16 key) {
	Common::Array<byte> &state = g_engine->playResidentState();
	if (_phase == kDismiss) {
		if (key != 0x1b) {
			if (key < '1' || key > _last)
				return waitCursor(scripts().centeredWindow.column, scripts().centeredWindow.row);
			const Data::DismissResult result = Data::dismissHireling(state.data(), state.size(), key - '1');
			if (result == Data::kCannotDismiss)
				return waitCursor(scripts().centeredWindow.column, scripts().centeredWindow.row);
			if (result == Data::kDismissFailed) return false;
			state[Data::kDirtyRegions] = (Data::kRedrawStatus | Data::kRedrawParty);
		}
		scripts().drawPlayStatusSeparator();
		return scripts().redrawRegions(state.data(), state.size()) && endDialog();
	}
	if (key != 0x1b && (key < '1' || key > _last)) return waitWindowCursor();
	Gfx::Windows &w = g_engine->getScreen()->windows();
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
			Data::swapPartySlots(state.data(), _first, _second);
			if (_first != _second) g_engine->panels().drawPlayPartyList();
		}
		g_engine->updateScreen();
		g_engine->getScreen()->selectPage(1);
	}
	return endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
