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
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/internal.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/menu/menu_view.h"

namespace MM {
namespace MM2 {
namespace Views {

static const byte kTextCursorAnimation[] = { 0x1c, 0x1d, 0x05, 0x1f, 0x1c, 0x1d, 0x05, 0x1f };
static const uint32 kTextCursorDelayMillis = (0x32 * 858 + 999) / 1000;

byte MenuView::textColor() {
	return g_engine->renderMode() == Common::kRenderCGA ? 3 : 15;
}

bool MenuView::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	Common::Event event;
	event.type = Common::EVENT_KEYDOWN;
	event.kbd = msg;
	if (_blocking)
		g_engine->queueEngineEvent(event);
	else
		_input.push_back(event);
	return true;
}

bool MenuView::msgAction(const Graphics::Views::ActionMessage &msg) {
	Common::Event event;
	event.type = Common::EVENT_CUSTOM_ENGINE_ACTION_START;
	event.customType = msg._action;
	if (_blocking) {
		const Common::KeyState key = MetaEngine::getActionKeyState((KeybindingAction)msg._action);
		if (key.keycode != Common::KEYCODE_INVALID) {
			event.type = Common::EVENT_KEYDOWN;
			event.kbd = key;
		}
		g_engine->queueEngineEvent(event);
	} else {
		_input.push_back(event);
	}
	return true;
}

bool MenuView::popEvent(Common::Event &event) {
	if (_input.empty())
		return false;
	event = _input[0];
	_input.remove_at(0);
	g_engine->noteInputConsumed(event);
	return true;
}

int MenuView::takeKey(bool allowEnter) {
	Common::Event event;
	while (popEvent(event)) {
		if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
			const KeybindingAction action = (KeybindingAction)event.customType;
			const int key = MetaEngine::getActionNativeKey(action);
			if (key && (allowEnter || action != KEYBIND_ENTER))
				return key;
			continue;
		}
		if (event.type != Common::EVENT_KEYDOWN)
			continue;
		if (event.kbd.flags & Common::KBD_CTRL) {
			if (event.kbd.keycode >= Common::KEYCODE_a && event.kbd.keycode <= Common::KEYCODE_z)
				return event.kbd.keycode - Common::KEYCODE_a + 1;
			if (event.kbd.ascii >= 1 && event.kbd.ascii <= 26)
				return event.kbd.ascii;
		}
		if (event.kbd.keycode == Common::KEYCODE_RETURN || event.kbd.keycode == Common::KEYCODE_KP_ENTER)
			return allowEnter ? 13 : 0;
		if (event.kbd.keycode == Common::KEYCODE_ESCAPE)
			return 27;
		if (event.kbd.ascii >= 1 && event.kbd.ascii <= 26)
			return event.kbd.ascii;
		if (!event.kbd.ascii)
			continue;
		const int key = event.kbd.ascii;
		return key >= 'a' && key <= 'z' ? key - 0x20 : key;
	}
	return -1;
}

int MenuView::takeKeyInRange(int first, int last) {
	for (;;) {
		const int key = takeKey();
		if (key < 0 || key == 27 || (key >= first && key <= last))
			return key;
	}
}

int MenuView::takeAction() {
	Common::Event event;
	while (popEvent(event)) {
		if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
			return event.customType;
	}
	return KEYBIND_NONE;
}

void MenuView::startWait(uint16 ticks) {
	_deadline = g_engine->timerTickDeadline(ticks);
	_waiting = true;
}

bool MenuView::isWaiting() {
	if (_waiting && g_system->getMillis() >= _deadline)
		_waiting = false;
	return _waiting;
}

void MenuView::drawTextCursor(bool erase) {
	const uint32 now = g_system->getMillis();
	if (!erase && now < _text._cursorNextMillis)
		return;
	const byte glyph = erase ? 0x20 : kTextCursorAnimation[_text._cursorFrame++ % ARRAYSIZE(kTextCursorAnimation)];
	g_engine->drawTextAt(_text._col * kTextCellWidth, _text._row * kTextCellHeight, Common::String((char)glyph),
		textColor(), true);
	_text._cursorNextMillis = erase ? 0 : now + kTextCursorDelayMillis;
}

void MenuView::startTextLine(uint col, uint row, uint maxLength) {
	_text._active = true;
	_text._col = col;
	_text._row = row;
	_text._maxLength = maxLength;
	_text._length = 0;
	_text._buffer.resize(maxLength + 1);
	_text._cursorNextMillis = 0;
	MetaEngine::setKeybindingMode(KBMODE_NONE);
	drawTextCursor(false);
}

bool MenuView::stepTextLine(Common::String &result) {
	Common::Event event;
	while (popEvent(event)) {
		int key = -1;
		if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
			const KeybindingAction action = (KeybindingAction)event.customType;
			if (action == KEYBIND_ENTER || action == KEYBIND_ESCAPE)
				key = MetaEngine::getActionNativeKey(action);
		} else if (event.type == Common::EVENT_KEYDOWN) {
			if ((event.kbd.flags & Common::KBD_CTRL) && event.kbd.keycode >= Common::KEYCODE_a &&
					event.kbd.keycode <= Common::KEYCODE_z)
				key = event.kbd.keycode - Common::KEYCODE_a + 1;
			else if (event.kbd.keycode == Common::KEYCODE_RETURN || event.kbd.keycode == Common::KEYCODE_KP_ENTER)
				key = 13;
			else if (event.kbd.keycode == Common::KEYCODE_ESCAPE)
				key = 27;
			else if (event.kbd.keycode == Common::KEYCODE_BACKSPACE)
				key = 8;
			else if (event.kbd.keycode == Common::KEYCODE_LEFT)
				key = 0xf0;
			else if (event.kbd.keycode != Common::KEYCODE_DELETE && event.kbd.ascii <= 0xff)
				key = event.kbd.ascii;
		}
		if (key < 0)
			continue;
		const uint typedLength = _text._length;
		const Formats::TextInputAction action = Formats::processTextInputKey(byte(key), _text._buffer.data(),
			_text._maxLength, _text._length);
		if (action == Formats::kTextCancel) {
			drawTextCursor(true);
			for (uint i = 0; i < typedLength; ++i) {
				g_engine->drawText(_text._col, _text._row, " ", textColor(), true);
				if (_text._col)
					--_text._col;
			}
		}
		if (action == Formats::kTextCancel || action == Formats::kTextComplete) {
			drawTextCursor(true);
			MetaEngine::setKeybindingMode(KBMODE_MENU2);
			_text._active = false;
			result = Common::String((const char *)_text._buffer.data(), _text._length);
			return true;
		}
		if (action == Formats::kTextErase) {
			drawTextCursor(true);
			g_engine->drawText(_text._col, _text._row, " ", textColor(), true);
			--_text._col;
		} else if (action == Formats::kTextAppend) {
			drawTextCursor(true);
			g_engine->drawText(_text._col++, _text._row, Common::String::format("%c", key), textColor(), true);
		}
	}
	drawTextCursor(false);
	return false;
}

bool MenuView::tick() {
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
