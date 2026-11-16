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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

static const byte kMenuPromptAnimation[] = { 0x1c, 0x1d, 0x05, 0x1f, 0x1c, 0x1d, 0x05, 0x1f };

static const uint32 kMenuPromptAnimationDelayMs = (0x32 * 858 + 999) / 1000;

KeybindingAction MM2Engine::waitMenuAction() {
	Common::Event event;

	while (!shouldQuit()) {
		while (g_engine->pollEngineEvent(event)) {
			if (event.type == Common::EVENT_QUIT)
				return KEYBIND_ESCAPE;
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
				return (KeybindingAction)event.customType;
		}

		g_engine->sleepMillis(10);
	}

	return KEYBIND_ESCAPE;
}

void MM2Engine::animateMenuPromptCursor(bool eraseOnly) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const uint32 now = g_system->getMillis();

	if (!eraseOnly && now < _menuPromptNextMillis)
		return;

	const byte glyph = eraseOnly ? 0x20 :
		kMenuPromptAnimation[_menuPromptFrame++ % ARRAYSIZE(kMenuPromptAnimation)];
	Common::String text;
	text += (char)glyph;
	drawTextAt(_menuTextCursorCol * kTextCellWidth, _menuTextCursorRow * kTextCellHeight,
		text, color, true);

	if (eraseOnly) {
		_menuPromptNextMillis = 0;
	} else {
		_menuPromptNextMillis = now + kMenuPromptAnimationDelayMs;
	}
}

int MM2Engine::waitMenuKey(bool allowEnter) {
	Common::Event event;

	while (!shouldQuit()) {
		while (g_engine->pollEngineEvent(event)) {
			if (event.type == Common::EVENT_QUIT)
				return 27;
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
				const KeybindingAction action = (KeybindingAction)event.customType;
				if (action == KEYBIND_ESCAPE)
					return 27;
				if (action == KEYBIND_ENTER && allowEnter)
					return 13;
				if (action == KEYBIND_YES)
					return 'Y';
				if (action == KEYBIND_NO)
					return 'N';
				if (action == KEYBIND_CTRL_D)
					return kMenuKeyCtrlD;
				if (action == KEYBIND_CTRL_N)
					return kMenuKeyCtrlN;
				if (action == KEYBIND_RETINN_CTRL_M)
					return 13;
				if (action == KEYBIND_CREATE_CHARACTER)
					return 'C';
				if (action == KEYBIND_VIEW_CHARACTERS)
					return 'V';
				if (action == KEYBIND_TRANSFER_CHARACTERS)
					return 'T';
				if (action == KEYBIND_GOTO_TOWN)
					return 'G';
			}
			if (event.type == Common::EVENT_KEYUP) {
				if (event.kbd.keycode == Common::KEYCODE_LCTRL ||
						event.kbd.keycode == Common::KEYCODE_RCTRL)
					_menuCtrlDown = false;
				continue;
			}
			if (event.type == Common::EVENT_KEYDOWN) {
				if (event.kbd.keycode == Common::KEYCODE_LCTRL ||
						event.kbd.keycode == Common::KEYCODE_RCTRL) {
					_menuCtrlDown = true;
					continue;
				}
				if ((event.kbd.flags & Common::KBD_CTRL) || _menuCtrlDown) {
					if (event.kbd.keycode >= Common::KEYCODE_a &&
							event.kbd.keycode <= Common::KEYCODE_z)
						return event.kbd.keycode - Common::KEYCODE_a + 1;
					if (event.kbd.ascii >= 1 && event.kbd.ascii <= 26)
						return event.kbd.ascii;
				}
				if (event.kbd.keycode == Common::KEYCODE_RETURN ||
						event.kbd.keycode == Common::KEYCODE_KP_ENTER)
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
		}

		g_engine->sleepMillis(10);
	}

	return 27;
}

int MM2Engine::waitMenuKeyInRange(int first, int last) {
	while (!shouldQuit()) {
		const int key = waitMenuKey();
		if (key == 27 || (key >= first && key <= last))
			return key;
	}

	return 27;
}

Common::String MM2Engine::readMenuText(uint col, uint row, uint maxLen) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	Common::Array<byte> buffer;
	buffer.resize(maxLen + 1);
	uint length = 0;
	Common::Event event;
	_menuTextCursorCol = col;
	_menuTextCursorRow = row;
	_menuPromptNextMillis = 0;
	MetaEngine::setKeybindingMode(KBMODE_NONE);

	auto finishInput = [&]() {
		animateMenuPromptCursor(true);
		MetaEngine::setKeybindingMode(KBMODE_MENU2);
		return Common::String((const char *)buffer.data(), length);
	};

	while (!shouldQuit()) {
		while (g_engine->pollEngineEvent(event)) {
			if (event.type == Common::EVENT_QUIT)
				return finishInput();

			int key = -1;
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
				const KeybindingAction action = (KeybindingAction)event.customType;
				if (action == KEYBIND_ENTER)
					key = 13;
				else if (action == KEYBIND_ESCAPE)
					key = 27;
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
			const uint typedLength = length;
			const Formats::TextInputAction action = Formats::processTextInputKey(byte(key), buffer.data(), maxLen, length);
			if (action == Formats::kTextCancel) {
				animateMenuPromptCursor(true);
				for (uint i = 0; i < typedLength; ++i) {
					drawText(col, row, " ", color, true);
					if (col)
						--col;
				}
				_menuTextCursorCol = col;
				_menuTextCursorRow = row;
			}
			if (action == Formats::kTextCancel || action == Formats::kTextComplete)
				return finishInput();
			if (action == Formats::kTextErase) {
				animateMenuPromptCursor(true);
				drawText(col, row, " ", color, true);
				--col;
				_menuTextCursorCol = col;
				_menuTextCursorRow = row;
			} else if (action == Formats::kTextAppend) {
				animateMenuPromptCursor(true);
				drawText(col++, row, Common::String::format("%c", key),
					color, true);
				_menuTextCursorCol = col;
				_menuTextCursorRow = row;
			}
		}

		animateMenuPromptCursor();
		g_engine->sleepMillis(10);
	}

	return finishInput();
}

} // namespace MM2
} // namespace MM
