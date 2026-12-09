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

#include "common/events.h"
#include "mm/mm2/mm2.h"

namespace MM {
namespace MM2 {

static uint16 translatePlayKey(const Common::Event &event) {
	if (event.type != Common::EVENT_KEYDOWN || (event.kbd.flags & Common::KBD_ALT))
		return 0;
	const bool modified = (event.kbd.flags & (Common::KBD_SHIFT | Common::KBD_CTRL)) != 0;
	switch (event.kbd.keycode) {
	case Common::KEYCODE_LEFT: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xf0;
	case Common::KEYCODE_RIGHT: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xf1;
	case Common::KEYCODE_UP: return 0xf2;
	case Common::KEYCODE_DOWN: return 0xf3;
	case Common::KEYCODE_HOME: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xdc;
	case Common::KEYCODE_PAGEUP: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xde;
	case Common::KEYCODE_END: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xdd;
	case Common::KEYCODE_PAGEDOWN: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xdf;
	case Common::KEYCODE_INSERT: return 0xe0;
	case Common::KEYCODE_DELETE: return 0xe1;
	default: break;
	}
	if (event.kbd.keycode >= Common::KEYCODE_F1 && event.kbd.keycode <= Common::KEYCODE_F10)
		return modified ? 0 : 0xc9 + event.kbd.keycode - Common::KEYCODE_F1;
	if ((event.kbd.flags & Common::KBD_CTRL) && event.kbd.keycode >= Common::KEYCODE_a &&
			event.kbd.keycode <= Common::KEYCODE_z)
		return event.kbd.keycode - Common::KEYCODE_a + 1;
	return event.kbd.ascii > 0 && event.kbd.ascii <= 0xff ? event.kbd.ascii : 0;
}

bool MM2Engine::isPlayKeyPending() {
	for (const Common::Event &event : _playBufferedEvents) {
		if (translatePlayKey(event))
			return true;
	}
	Common::Event event;
	_peekingInput = true;
	while (g_engine->pollEngineEvent(event)) {
		_playBufferedEvents.push_back(event);
		if (event.type == Common::EVENT_QUIT || translatePlayKey(event)) {
			_peekingInput = false;
			return event.type != Common::EVENT_QUIT;
		}
	}
	_peekingInput = false;
	return false;
}

uint16 MM2Engine::pollPlayKeyboard(bool pump) {
	Common::Event event;
	for (;;) {
		if (!_playBufferedEvents.empty()) {
			event = _playBufferedEvents[0];
			_playBufferedEvents.remove_at(0);
			noteInputConsumed(event);
		} else if (!pollEngineEvent(event, pump)) {
			return 0;
		}
		if (event.type == Common::EVENT_QUIT)
			return 0;
		const uint16 key = translatePlayKey(event);
		if (key)
			return key;
	}
}

uint16 MM2Engine::waitPlayKeyboard(uint16 count) {
	uint16 remaining = count * 2;
	do {
		const uint16 key = pollPlayKeyboard();
		if (key || shouldQuit() || !_pendingSaveState.empty())
			return key;
		waitTimerTicks(5);
	} while (remaining-- != 0);
	return 0;
}

} // namespace MM2
} // namespace MM
