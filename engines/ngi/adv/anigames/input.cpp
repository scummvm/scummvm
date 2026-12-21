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
#include "graphics/cursorman.h"

#include "ngi/adv/anigames/input.h"
#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

// Dispatcher_addListener (4094E0)
void Dispatcher::addListener(InputListener *listener, bool modal) {
	_listeners.push_back(listener);

	if (modal)
		_modal.push_back(listener);
}

// Widget_dtor (40DDD0)
void Dispatcher::removeLast() {
	if (_listeners.empty())
		return;

	InputListener *last = _listeners.back();

	if (_capture == last)
		_capture = nullptr;

	if (!_modal.empty() && _modal.back() == last)
		_modal.pop_back();

	_listeners.pop_back();
}

// the first listener to ask: the last modal one, else the first registered one
uint Dispatcher::firstTarget() const {
	InputListener *target = _modal.empty() ? _listeners[0] : _modal.back();

	for (uint i = 0; i < _listeners.size(); i++) {
		if (_listeners[i] == target)
			return i;
	}

	return _listeners.size();
}

// Dispatcher_handleMessage (410EE0), the mouse messages
bool Dispatcher::sendMouse(MouseSlot slot, bool needCapture, int wParam, int lParam) {
	if (needCapture && !_capture)
		return false;

	MouseEvent event;

	event._x = (int16)lParam;
	event._y = (int16)((uint32)lParam >> 16);
	event._wParam = wParam;
	event._capture = _capture;

	// Event_build (412010)
	_mouseX = event._x;
	_mouseY = event._y;
	_stamp = _timer->ticks();

	if (_capture)
		return (_capture->*slot)(event);

	if (_listeners.empty())
		return false;

	for (uint i = firstTarget(); i < _listeners.size(); i++) {
		if ((_listeners[i]->*slot)(event))
			return true;
	}

	return false;
}

// Dispatcher_handleMessage (410EE0), the keys
bool Dispatcher::sendKey(KeySlot slot, int wParam, int lParam) {
	KeyEvent event;

	event._wParam = wParam;
	event._lParam = lParam;

	if (_capture)
		return (_capture->*slot)(event);

	if (_listeners.empty())
		return false;

	for (uint i = firstTarget(); i < _listeners.size(); i++) {
		if ((_listeners[i]->*slot)(event))
			return true;
	}

	return false;
}

// Dispatcher_handleMessage (410EE0)
bool Dispatcher::handleMessage(uint message, int wParam, int lParam) {
	switch (message) {
	case kMouseMove:
		return sendMouse(&InputListener::onMouseMove, false, wParam, lParam);

	case kLeftDown:
	case kLeftUp:
	case kLeftDoubleClick:
	case kRightDown:
	case kRightUp:
	case kMouseWheel:
	case kChar:
	case kKeyDown:
	case kKeyUp:
	case kSysKeyDown:
	case kSysKeyUp:
		// the tooltip drops its target for every message but the mouse move
		if (_tooltip)
			_tooltip->clearTarget();
		break;

	default:
		return false;
	}

	switch (message) {
	case kLeftDown:
		return sendMouse(&InputListener::onLeftDown, false, wParam, lParam);

	case kLeftUp:
		return sendMouse(&InputListener::onLeftUp, true, wParam, lParam);

	case kLeftDoubleClick:
		return sendMouse(&InputListener::onLeftDoubleClick, false, wParam, lParam);

	case kRightDown:
		return sendMouse(&InputListener::onRightDown, false, wParam, lParam);

	case kRightUp:
		return sendMouse(&InputListener::onRightUp, true, wParam, lParam);

	case kMouseWheel:
		return sendMouse(&InputListener::onMouseWheel, false, wParam, lParam);

	case kChar:
		return sendKey(&InputListener::onChar, wParam, lParam);

	case kKeyDown:
		return sendKey(&InputListener::onKeyDown, wParam, lParam);

	case kKeyUp:
		return sendKey(&InputListener::onKeyUp, wParam, lParam);

	case kSysKeyDown:
		return sendKey(&InputListener::onSysKeyDown, wParam, lParam);

	default:
		return sendKey(&InputListener::onSysKeyUp, wParam, lParam);
	}
}

// Cursor_init (412050)
void CursorStack::init() {
	_stack.clear();
	_current = -1;

	g_system->warpMouse(512, 384);
	push(kArrow, true);
	CursorMan.showMouse(true);
}

// Cursor_push (411E00)
void CursorStack::push(int cursor, bool keep) {
	if (keep)
		_stack.push_back(_current);

	if (_current != cursor)
		show(cursor);

	_current = cursor;
}

// Cursor_pop (411F40)
void CursorStack::pop() {
	if (_stack.empty())
		return;

	int cursor = _stack.back();

	if (_current != cursor)
		show(cursor);

	_current = cursor;
	_stack.pop_back();
}

void CursorStack::show(int cursor) {
	// the table of 411E00: the id of the cursor in Resources_getCursor (401A60)
	static const int kResourceIds[] = { 5, 6, 7, 0, 1, 2, 3, 4, 8 };

	if (cursor < 0 || cursor >= (int)ARRAYSIZE(kResourceIds))
		return;

	CursorImage *image = _resources->getCursor(kResourceIds[cursor]);

	if (!image || image->_pixels.empty())
		return;

	byte palette[9];

	for (int i = 0; i < 2; i++) {
		palette[i * 3] = (image->_colors[i] >> 16) & 0xFF;
		palette[i * 3 + 1] = (image->_colors[i] >> 8) & 0xFF;
		palette[i * 3 + 2] = image->_colors[i] & 0xFF;
	}

	palette[6] = palette[7] = palette[8] = 0;

	CursorMan.replaceCursorPalette(palette, 0, 3);
	CursorMan.replaceCursor(image->_pixels.data(), image->_width, image->_height, image->_hotX, image->_hotY,
	                        CursorImage::kKey);
}

} // End of namespace AniGames

} // End of namespace NGI
