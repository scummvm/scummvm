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

#ifndef NGI_ANIGAMES_INPUT_H
#define NGI_ANIGAMES_INPUT_H

#include "common/array.h"

#include "ngi/adv/anigames/timer.h"

namespace NGI {

namespace AniGames {

class InputListener;
class Resources;

// the Windows messages that the dispatcher of Leo.exe takes (WndProc_dispatch 410E70)
enum WindowMessage {
	kKeyDown = 0x100,
	kKeyUp = 0x101,
	kChar = 0x102,
	kSysKeyDown = 0x104,
	kSysKeyUp = 0x105,
	kMouseMove = 0x200,
	kLeftDown = 0x201,
	kLeftUp = 0x202,
	kLeftDoubleClick = 0x203,
	kRightDown = 0x204,
	kRightUp = 0x205,
	kMouseWheel = 0x20A
};

// Event_build (412010): the mouse event, the listener is the capture one
struct MouseEvent {
	int _x = 0;
	int _y = 0;
	int _wParam = 0;
	InputListener *_capture = nullptr;
};

struct KeyEvent {
	int _wParam = 0;
	int _lParam = 0;
};

// The listener of a widget (the table at 46D510): a slot returns true when it took the message
class InputListener {
public:
	virtual ~InputListener() {}

	virtual bool onMouseMove(const MouseEvent &event) { return false; }
	virtual bool onLeftDown(const MouseEvent &event) { return false; }
	virtual bool onLeftUp(const MouseEvent &event) { return false; }
	virtual bool onRightDown(const MouseEvent &event) { return false; }
	virtual bool onRightUp(const MouseEvent &event) { return false; }
	virtual bool onLeftDoubleClick(const MouseEvent &event) { return false; }
	virtual bool onMouseWheel(const MouseEvent &event) { return false; }
	virtual bool onChar(const KeyEvent &event) { return false; }
	virtual bool onKeyDown(const KeyEvent &event) { return false; }
	virtual bool onKeyUp(const KeyEvent &event) { return false; }
	virtual bool onSysKeyDown(const KeyEvent &event) { return false; }
	virtual bool onSysKeyUp(const KeyEvent &event) { return false; }
};

// The tooltip loses its target before every message but the mouse move (Tooltip_setTarget 40E3D0)
class TooltipTarget {
public:
	virtual ~TooltipTarget() {}

	virtual void clearTarget() = 0;
};

// Dispatcher_handleMessage (410EE0): the listeners, the modal ones and the capture listener
class Dispatcher {
public:
	explicit Dispatcher(HiResTimer *timer) : _timer(timer) {}

	void setTooltip(TooltipTarget *tooltip) { _tooltip = tooltip; }

	// Dispatcher_addListener (4094E0); a modal listener gets the messages first (Widget_ctor 40DB70)
	void addListener(InputListener *listener, bool modal);
	// the end of Widget_dtor (40DDD0): the last listener goes
	void removeLast();
	void setCapture(InputListener *listener) { _capture = listener; }
	InputListener *capture() const { return _capture; }
	uint listeners() const { return _listeners.size(); }
	uint modals() const { return _modal.size(); }
	InputListener *modal(uint index) const { return _modal[index]; }

	// true when a listener took the message
	bool handleMessage(uint message, int wParam, int lParam);

	// the last mouse position and the tick of the last mouse message
	void setMouse(int x, int y) {
		_mouseX = x;
		_mouseY = y;
	}
	int mouseX() const { return _mouseX; }
	int mouseY() const { return _mouseY; }
	// Clock_secondsSince (411FD0): the time without a mouse message
	double secondsSinceMouse() const { return _timer->secondsSince(_stamp); }
	// the time of the tooltip delay (0.5 in ClockCache_init 411D80)
	float tooltipDelay() const { return _tooltipDelay; }

private:
	typedef bool (InputListener::*MouseSlot)(const MouseEvent &event);
	typedef bool (InputListener::*KeySlot)(const KeyEvent &event);

	bool sendMouse(MouseSlot slot, bool needCapture, int wParam, int lParam);
	bool sendKey(KeySlot slot, int wParam, int lParam);
	uint firstTarget() const;

	HiResTimer *_timer;
	TooltipTarget *_tooltip = nullptr;
	Common::Array<InputListener *> _listeners;
	Common::Array<InputListener *> _modal;
	InputListener *_capture = nullptr;
	int _mouseX = 0;
	int _mouseY = 0;
	uint64 _stamp = 0;
	float _tooltipDelay = 0.5f;
};

// The cursor stack of Leo.exe (Cursor_push 411E00, Cursor_pop 411F40, Cursor_init 412050)
class CursorStack {
public:
	enum {
		kArrow = 0,
		kWait = 1,
		kDirections = 2,
		kScrollUp = 3,
		kScrollDown = 4,
		kScrollLeft = 5,
		kScrollRight = 6,
		kArea = 7,
		kFinger = 8
	};

	explicit CursorStack(Resources *resources) : _resources(resources) {}
	virtual ~CursorStack() {}

	// the stack holds the cursor of the start, the arrow is shown
	void init();
	// the cursor is shown; the one that was shown is kept for the pop when asked
	void push(int cursor, bool keep);
	void pop();
	int current() const { return _current; }
	uint size() const { return _stack.size(); }

protected:
	// the image of the cursor in the table of Resources_loadCursor goes to the host
	virtual void show(int cursor);

private:
	Resources *_resources;
	Common::Array<int> _stack;
	int _current = -1;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
