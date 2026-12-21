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

#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/winevents.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kMkLeft = 1,
	kMkRight = 2,
	kMkShift = 4,
	kMkControl = 8,
	kWheelDelta = 120
};

}

int WindowEvents::virtualKey(Common::KeyCode code) {
	if (code >= Common::KEYCODE_0 && code <= Common::KEYCODE_9)
		return code;

	if (code >= Common::KEYCODE_a && code <= Common::KEYCODE_z)
		return code - Common::KEYCODE_a + 'A';

	if (code >= Common::KEYCODE_KP0 && code <= Common::KEYCODE_KP9)
		return 0x60 + code - Common::KEYCODE_KP0;

	if (code >= Common::KEYCODE_F1 && code <= Common::KEYCODE_F12)
		return 0x70 + code - Common::KEYCODE_F1;

	switch (code) {
	case Common::KEYCODE_BACKSPACE:
		return 0x08;

	case Common::KEYCODE_TAB:
		return 0x09;

	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		return 0x0D;

	case Common::KEYCODE_PAUSE:
		return 0x13;

	case Common::KEYCODE_ESCAPE:
		return 0x1B;

	case Common::KEYCODE_SPACE:
		return 0x20;

	case Common::KEYCODE_PAGEUP:
		return 0x21;

	case Common::KEYCODE_PAGEDOWN:
		return 0x22;

	case Common::KEYCODE_END:
		return 0x23;

	case Common::KEYCODE_HOME:
		return 0x24;

	case Common::KEYCODE_LEFT:
		return 0x25;

	case Common::KEYCODE_UP:
		return 0x26;

	case Common::KEYCODE_RIGHT:
		return 0x27;

	case Common::KEYCODE_DOWN:
		return 0x28;

	case Common::KEYCODE_INSERT:
		return 0x2D;

	case Common::KEYCODE_DELETE:
		return 0x2E;

	case Common::KEYCODE_KP_MULTIPLY:
		return 0x6A;

	case Common::KEYCODE_KP_PLUS:
		return 0x6B;

	case Common::KEYCODE_KP_MINUS:
		return 0x6D;

	case Common::KEYCODE_KP_PERIOD:
		return 0x6E;

	case Common::KEYCODE_KP_DIVIDE:
		return 0x6F;

	default:
		return 0;
	}
}

int WindowEvents::character(uint16 unicode) {
	if (unicode >= 8 && unicode < 128)
		return unicode;

	if (unicode >= 0x410 && unicode <= 0x44F)
		return unicode - 0x410 + 0xC0;

	if (unicode == 0x401)
		return 0xA8;

	if (unicode == 0x451)
		return 0xB8;

	return 0;
}

void WindowEvents::sendMouse(uint message, const Common::Point &position, int wheel) {
	int flags = _buttons;
	const int modifiers = g_system->getEventManager()->getModifierState();

	if (modifiers & Common::KBD_SHIFT)
		flags |= kMkShift;

	if (modifiers & Common::KBD_CTRL)
		flags |= kMkControl;

	const int wParam = flags | (wheel << 16);
	const int lParam = (position.x & 0xFFFF) | (position.y << 16);

	_app->dispatcher().handleMessage(message, wParam, lParam);
}

void WindowEvents::flush(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		_buttons |= kMkLeft;
		break;

	case Common::EVENT_LBUTTONUP:
		_buttons &= ~kMkLeft;
		break;

	case Common::EVENT_RBUTTONDOWN:
		_buttons |= kMkRight;
		break;

	case Common::EVENT_RBUTTONUP:
		_buttons &= ~kMkRight;
		break;

	case Common::EVENT_FOCUS_GAINED:
	case Common::EVENT_FOCUS_LOST:
		handle(event);
		break;

	default:
		break;
	}
}

void WindowEvents::handle(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		sendMouse(kMouseMove, event.mouse, 0);
		break;

	case Common::EVENT_LBUTTONDOWN:
		_buttons |= kMkLeft;
		sendMouse(kLeftDown, event.mouse, 0);
		break;

	case Common::EVENT_LBUTTONUP:
		_buttons &= ~kMkLeft;
		sendMouse(kLeftUp, event.mouse, 0);
		break;

	case Common::EVENT_RBUTTONDOWN:
		_buttons |= kMkRight;
		sendMouse(kRightDown, event.mouse, 0);
		break;

	case Common::EVENT_RBUTTONUP:
		_buttons &= ~kMkRight;
		sendMouse(kRightUp, event.mouse, 0);
		break;

	case Common::EVENT_WHEELUP:
		sendMouse(kMouseWheel, event.mouse, kWheelDelta);
		break;

	case Common::EVENT_WHEELDOWN:
		sendMouse(kMouseWheel, event.mouse, -kWheelDelta);
		break;

	case Common::EVENT_KEYDOWN: {
		const int key = virtualKey(event.kbd.keycode);
		const int repeat = event.kbdRepeat ? 0x40000001 : 1;

		if (key)
			_app->dispatcher().handleMessage(kKeyDown, key, repeat);

		// TranslateMessage: the character of the key follows
		const int chr = character(event.kbd.ascii);

		if (chr)
			_app->dispatcher().handleMessage(kChar, chr, repeat);

		break;
	}

	case Common::EVENT_KEYUP: {
		const int key = virtualKey(event.kbd.keycode);

		if (key)
			_app->dispatcher().handleMessage(kKeyUp, key, static_cast<int>(0xC0000001U));

		break;
	}

	// WM_ACTIVATEAPP (40FB50)
	case Common::EVENT_FOCUS_GAINED:
		_app->setActive(true);
		break;

	case Common::EVENT_FOCUS_LOST:
		_app->setActive(false);
		break;

	default:
		break;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
