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
#include "mm/mm2/views/play.h"

namespace MM {
namespace MM2 {
namespace Views {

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

bool Play::readEvent(Common::Event &event, bool pump) {
	if (_input.empty() && pump)
		g_engine->pumpViewEvents();
	if (_input.empty())
		return false;
	event = _input.pop();
	return true;
}

bool Play::hasPendingKey() {
	for (const Common::Event &event : _peeked) {
		if (translatePlayKey(event))
			return true;
	}
	Common::Event event;
	while (readEvent(event, false)) {
		_peeked.push_back(event);
		if (translatePlayKey(event))
			return true;
	}
	return false;
}

uint16 Play::pollKey(bool pump) {
	Common::Event event;
	for (;;) {
		if (!_peeked.empty()) {
			event = _peeked.front();
			_peeked.remove_at(0);
		} else if (!readEvent(event, pump)) {
			return 0;
		}
		g_engine->noteInputConsumed(event);
		const uint16 key = translatePlayKey(event);
		if (key)
			return key;
	}
}

uint16 Play::waitKey(uint16 count) {
	uint16 remaining = count * 2;
	do {
		const uint16 key = pollKey();
		if (key || g_engine->shouldQuit() || !g_engine->_pendingSaveState.empty())
			return key;
		g_engine->waitTimerTicks(5);
	} while (remaining-- != 0);
	return 0;
}

void Play::clearPeeked(bool consumed) {
	if (consumed)
		for (const Common::Event &event : _peeked)
			g_engine->noteInputConsumed(event);
	_peeked.clear();
}

} // namespace Views
} // namespace MM2
} // namespace MM
