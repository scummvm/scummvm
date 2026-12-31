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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 */

#include "gob/pregob/onceupon/input.h"
#include "common/system.h"
#include "common/util.h"

namespace Gob {

namespace OnceUpon {

const KeyboardInput::Binding KeyboardInput::kBindings[] = {
	{Common::KEYCODE_UP,       0x00001}, {Common::KEYCODE_DOWN,     0x00002},
	{Common::KEYCODE_RIGHT,    0x00004}, {Common::KEYCODE_LEFT,     0x00008},
	{Common::KEYCODE_RETURN,   0x00010}, {Common::KEYCODE_KP_ENTER, 0x00010},
	{Common::KEYCODE_SPACE,    0x00020}, {Common::KEYCODE_ESCAPE,   0x00040},
	{Common::KEYCODE_LCTRL,    0x00080}, {Common::KEYCODE_RCTRL,    0x00080},
	{Common::KEYCODE_LSHIFT,   0x00100}, {Common::KEYCODE_RSHIFT,   0x00200},
	{Common::KEYCODE_LALT,     0x00400}, {Common::KEYCODE_RALT,     0x00400},
	{Common::KEYCODE_F1,       0x00800}, {Common::KEYCODE_F2,       0x01000},
	{Common::KEYCODE_F3,       0x02000}, {Common::KEYCODE_F4,       0x04000},
	{Common::KEYCODE_HOME,     0x08000}, {Common::KEYCODE_KP7,      0x08000},
	{Common::KEYCODE_PAGEUP,   0x10000}, {Common::KEYCODE_KP9,      0x10000},
	{Common::KEYCODE_END,      0x20000}, {Common::KEYCODE_KP1,      0x20000},
	{Common::KEYCODE_PAGEDOWN, 0x40000}, {Common::KEYCODE_KP3,      0x40000}
};

KeyboardInput::KeyboardInput() : _confirmation(0), _registered(false) {
	memset(_pressed, 0, sizeof(_pressed));
}

KeyboardInput::~KeyboardInput() {
	end();
}

void KeyboardInput::begin() {
	end();
	memset(_pressed, 0, sizeof(_pressed));
	_confirmation = 0;
	// Dialogs can consume releases before they reach Gob's input loop.
	g_system->getEventManager()->getEventDispatcher()->registerObserver(this, Common::EventManager::kEventRemapperPriority + 1, false);
	_registered = true;
}

void KeyboardInput::end() {
	if (_registered)
		g_system->getEventManager()->getEventDispatcher()->unregisterObserver(this);
	_registered = false;
}

bool KeyboardInput::notifyEvent(const Common::Event &event) {
	if (event.type == Common::EVENT_FOCUS_LOST) {
		memset(_pressed, 0, sizeof(_pressed));
		_confirmation = 0;
	} else if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP) {
		const bool down = event.type == Common::EVENT_KEYDOWN;
		for (uint i = 0; i < ARRAYSIZE(kBindings); ++i) {
			if (kBindings[i].key != event.kbd.keycode)
				continue;
			if (!down || !event.kbdRepeat)
				_pressed[i] = down;
			return false;
		}

		static const Common::KeyCode answers[] = {Common::KEYCODE_y, Common::KEYCODE_j,
			Common::KEYCODE_s, Common::KEYCODE_o, Common::KEYCODE_n};
		for (uint i = 0; i < ARRAYSIZE(answers); ++i) {
			if (answers[i] != event.kbd.keycode)
				continue;
			if (!down)
				_confirmation &= ~(1 << i);
			else if (!event.kbdRepeat)
				_confirmation |= 1 << i;
			break;
		}
	}
	return false;
}

void KeyboardInput::clampActionPointer(int16 &x, int16 &y) {
	x = CLIP<int16>(x, 15, 288);
	y = CLIP<int16>(y, 49, 171);
}

void KeyboardInput::moveActionPointer(int16 &x, int16 &y, uint32 heldKeys) {
	if (heldKeys & 1)
		y -= 4;
	if (heldKeys & 2)
		y += 4;
	if (heldKeys & 4)
		x += 4;
	if (heldKeys & 8)
		x -= 4;
}

uint32 KeyboardInput::heldKeys() const {
	uint32 result = 0;
	for (uint i = 0; i < ARRAYSIZE(kBindings); ++i)
		if (_pressed[i])
			result |= kBindings[i].mask;
	return result;
}

} // End of namespace OnceUpon

} // End of namespace Gob
