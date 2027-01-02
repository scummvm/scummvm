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

#include "common/algorithm.h"
#include "common/rect.h"

#include "gui/gui-manager.h"
#include "gui/dialog.h"
#include "gui/ThemeEval.h"
#include "gui/widget.h"

namespace GUI {

Dialog::Dialog(int x, int y, int w, int h, bool scale)
	: GuiObject(x, y, w, h, scale),
	  _mouseWidget(nullptr), _focusedWidget(nullptr), _dragWidget(nullptr), _dragHookWidget(nullptr), _tickleWidget(nullptr),
	  _visible(false), _backgroundType(GUI::ThemeEngine::kDialogBackgroundDefault), _handlingMouseWheel(false) {
	// Some dialogs like LauncherDialog use internally a fixed size, even though
	// their widgets rely on the layout to be initialized correctly by the theme.
	// Thus we need to catch screen changes here too. If we do not do that, it
	// will for example crash after returning to the launcher when the user
	// started a 640x480 game with a non 1x scaler.
	g_gui.checkScreenChange();

	_result = -1;
}

Dialog::Dialog(const Common::String &name)
	: GuiObject(name),
	  _mouseWidget(nullptr), _focusedWidget(nullptr), _dragWidget(nullptr), _dragHookWidget(nullptr), _tickleWidget(nullptr),
	  _visible(false), _backgroundType(GUI::ThemeEngine::kDialogBackgroundDefault), _handlingMouseWheel(false) {

	// It may happen that we have 3x scaler in launcher (960xY) and then 640x480
	// game will be forced to 1x. At this stage GUI will not be aware of
	// resolution change, so widgets will be off screen. This forces it to
	// recompute
	//
	// Fixes bug #2892: "HE: When 3x graphics are chosen, F5 crashes game"
	// and bug #2903: "SCUMM: F5 crashes game (640x480)"
	g_gui.checkScreenChange();

	_result = -1;
}

int Dialog::runModal() {
	// Open up
	open();

	// Start processing events
	g_gui.runLoop();

	// Return the result code
	return _result;
}

void Dialog::open() {
	_result = 0;
	g_gui.openDialog(this);

	// Give the focus before showing the dialog, so that the focused widget is
	// announced after what the dialog says, as screen readers do
	setDefaultFocusedWidget();
	_visible = true;

	const Common::U32String description = getSpokenDescription();
	if (!description.empty())
		read(description);

	if (_focusedWidget)
		_focusedWidget->readDescription(description.empty() ? Common::TextToSpeechManager::INTERRUPT_NO_REPEAT : Common::TextToSpeechManager::QUEUE);
}

Common::U32String Dialog::getSpokenDescription() const {
	for (const Widget *w = _firstWidget; w; w = w->_next) {
		if (w->_type != kStaticTextWidget || !w->isVisible())
			continue;

		const Common::String &name = w->getName();
		if (name.hasSuffix(".Title") || name.hasSuffix(".Headline"))
			return static_cast<const StaticTextWidget *>(w)->getLabel();
	}

	return Common::U32String();
}

void Dialog::close() {
	_visible = false;

	if (_mouseWidget) {
		_mouseWidget->handleMouseLeft(0);
		_mouseWidget = nullptr;
	}
	releaseFocus();
	g_gui.closeTopDialog();
}

void Dialog::reflowLayout() {
	// The screen has changed. That means the screen visual may also have
	// changed, so any cached image may be invalid. The subsequent redraw
	// should be treated as the very first draw.

	if (!_name.empty()) {
		g_gui.xmlEval()->reflowDialogLayout(_name, _firstWidget);
	}

	GuiObject::reflowLayout();

	Widget *w = _firstWidget;
	while (w) {
		w->reflowLayout();
		w = w->_next;
	}
}

void Dialog::lostFocus() {
	if (_dragWidget) {
		if (_dragHookWidget) {
			// We can't eat a cancelDrag
			_dragHookWidget->handleDragHook(_dragWidget, kDragHookStateCancel, 0, 0, 0);
			_dragHookWidget = nullptr;
		}
		_dragWidget->cancelDrag();
		_dragWidget = nullptr;
	}

	if (_tickleWidget) {
		_tickleWidget->cancelTickle();
		_tickleWidget = nullptr;
	}
}

void Dialog::setFocusWidget(Widget *widget) {
	// releaseFocus() clears it, so keep it to tell whether the focus moved
	Widget *previousWidget = _focusedWidget;

	// The focus will change. Tell the old focused widget (if any)
	// that it lost the focus.
	releaseFocus();

	// Tell the new focused widget (if any) that it just gained the focus.
	if (widget)
		widget->receivedFocus();

	// Announce the focused widget, once the dialog is shown
	if (widget && widget != previousWidget && isVisible())
		widget->readDescription();

	_focusedWidget = widget;
}

void Dialog::setDefaultFocusedWidget() {
	Widget *w = _firstWidget;
	// Search for the first objects that wantsFocus() (if any) and give it the focus
	while (w && !w->wantsFocus()) {
		w = w->_next;
	}

	setFocusWidget(w);
}

void Dialog::releaseFocus() {
	if (_focusedWidget) {
		_focusedWidget->lostFocus();
		_focusedWidget = nullptr;
	}
}

static bool isBeforeVertically(const Widget *a, const Widget *b) {
	if (a->getRelY() != b->getRelY())
		return a->getRelY() < b->getRelY();
	return a->getRelX() < b->getRelX();
}

static bool isBeforeHorizontally(const Widget *a, const Widget *b) {
	if (a->getRelX() != b->getRelX())
		return a->getRelX() < b->getRelX();
	return a->getRelY() < b->getRelY();
}

void Dialog::collectKeyboardFocusWidgets(Widget *first, Common::Array<Widget *> &widgets) const {
	// The chain is in reverse order of creation, so order the widgets by
	// position instead: rows from top to bottom, each from left to right
	Common::Array<Widget *> siblings;
	for (Widget *w = first; w; w = w->_next) {
		if (w->isVisible() && w->getWidth() > 0 && w->getHeight() > 0)
			siblings.push_back(w);
	}

	Common::sort(siblings.begin(), siblings.end(), isBeforeVertically);

	// A widget whose vertical centre is within the first widget of a row
	// belongs to that row
	uint rowStart = 0;
	for (uint i = 1; i <= siblings.size(); ++i) {
		if (i < siblings.size()) {
			const Widget *rowFirst = siblings[rowStart];
			const int centre = siblings[i]->getRelY() + siblings[i]->getHeight() / 2;
			if (centre < rowFirst->getRelY() + rowFirst->getHeight())
				continue;
		}
		Common::sort(siblings.begin() + rowStart, siblings.begin() + i, isBeforeHorizontally);
		rowStart = i;
	}

	for (uint i = 0; i < siblings.size(); ++i) {
		Widget *w = siblings[i];
		if (w->wantsKeyboardFocus() && w->isEnabled())
			widgets.push_back(w);

		// Containers may hold widgets accepting the focus, even when they
		// take it themselves, as tab widgets do
		collectKeyboardFocusWidgets(w->_firstWidget, widgets);
	}
}

void Dialog::scrollIntoView(Widget *widget) {
	// Let each container up to the dialog scroll the widget into view,
	// innermost first
	GuiObject *boss = widget->_boss;
	while (boss && boss != this) {
		Widget *container = static_cast<Widget *>(boss);
		container->scrollChildIntoView(widget);
		boss = container->_boss;
	}
}

void Dialog::moveFocus(int direction) {
	Common::Array<Widget *> widgets;
	collectKeyboardFocusWidgets(_firstWidget, widgets);
	if (widgets.empty())
		return;

	int current = -1;
	for (uint i = 0; i < widgets.size(); ++i) {
		if (widgets[i] == _focusedWidget) {
			current = i;
			break;
		}
	}

	// With nothing focused, start from the first or the last widget
	const int count = widgets.size();
	int next;
	if (current == -1)
		next = direction > 0 ? 0 : count - 1;
	else
		next = (current + (direction > 0 ? 1 : -1) + count) % count;

	scrollIntoView(widgets[next]);
	widgets[next]->enterFromKeyboard(direction);
	setFocusWidget(widgets[next]);
}

void Dialog::markWidgetsAsDirty() {
	Widget *w = _firstWidget;
	while (w) {
		w->markAsDirty();
		w = w->_next;
	}
}

Common::Rect Dialog::getMaxDirtyRect() const {
	int16 x = _x;
	if (g_gui.useRTL()) {
		x = g_system->getOverlayWidth() - _x - _w;
	}
	return g_gui.theme()->getDialogDirtyRect(Common::Rect(x, _y, x + _w, _y + _h), _backgroundType);
}

void Dialog::drawDialog(DrawLayer layerToDraw, bool resetClipping) {

	if (!isVisible())
		return;

	if (resetClipping) {
		g_gui.theme()->disableClipRect();
	}
	g_gui.theme()->_layerToDraw = layerToDraw;
	int16 x = _x;
	if (g_gui.useRTL()) {
		x = g_system->getOverlayWidth() - _x - _w;
	}
	g_gui.theme()->drawDialogBackground(Common::Rect(x, _y, x + _w, _y + _h), _backgroundType);

	markWidgetsAsDirty();

#ifdef LAYOUT_DEBUG_DIALOG
	return;
#endif
	drawWidgets();
}

void Dialog::drawWidgets() {

	if (!isVisible())
		return;

	// Draw all children
	Widget *w = _firstWidget;
	while (w) {
		//if (w->_debugVisible)
		w->draw();
		w = w->_next;
	}
}

void Dialog::handleMouseDown(int x, int y, int button, int clickCount) {
	Widget *w;

	w = findWidget(x, y);

	if (w) {
		_dragWidget = w;

		// Find the next parent willing to hook for drag
		Widget *it = w;
		while (true) {
			if (it->getFlags() & WIDGET_HOOK_DRAG) {
				_dragHookWidget = it;
				break;
			}

			if (it->_boss == this) {
				break;
			}
			it = (Widget *)it->_boss;
		}

		// If the widget hooks itself disable the hook
		// This allows a widget to prevent hooking by its parents
		if (_dragHookWidget == w) {
			_dragHookWidget = nullptr;
		}
	}

	// If the click occurred inside a widget which is not the currently
	// focused one, change the focus to that widget.
	if (w && w != _focusedWidget && w->wantsFocus()) {
		setFocusWidget(w);
	} else if (_focusedWidget && w != _focusedWidget &&
			_focusedWidget->wantsKeyboardFocus() && !_focusedWidget->wantsFocus()) {
		// A widget only taking the focus from the keyboard loses it when
		// clicking elsewhere
		releaseFocus();
	}

	if (_dragHookWidget) {
		if (_dragHookWidget->handleDragHook(w, kDragHookStateMouseDown,
			x - (_dragHookWidget->getAbsX() - _x),
			y - (_dragHookWidget->getAbsY() - _y),
			button)) {
			// hook widget ate the event and will eat the next ones
			_dragWidget = _dragHookWidget;
			_dragHookWidget = nullptr;
			return;
		}
	}

	if (w)
		w->handleMouseDown(x - (w->getAbsX() - _x), y - (w->getAbsY() - _y), button, clickCount);
}

void Dialog::handleMouseUp(int x, int y, int button, int clickCount) {
	Widget *w;

	if (_dragWidget)
		w = _dragWidget;
	else
		w = findWidget(x, y);

	if (_dragHookWidget) {
		if (_dragHookWidget->handleDragHook(_dragWidget, kDragHookStateMouseUp,
			x - (_dragHookWidget->getAbsX() - _x),
			y - (_dragHookWidget->getAbsY() - _y),
			button)) {
			// hook widget ate the event and no other event will arise
			w = nullptr;
		}
	}

	if (w)
		w->handleMouseUp(x - (w->getAbsX() - _x), y - (w->getAbsY() - _y), button, clickCount);

	if (_dragWidget) {
		_dragWidget = nullptr;
		_dragHookWidget = nullptr;
		// Fake a mouse move to refresh now hovered widget
		handleMouseMoved(x, y, button);
	}
}

void Dialog::handleMouseWheel(int x, int y, int direction) {
	// Guard against recursive call.
	// This can happen as we call handleMouseWheel() on the widget under the mouse,
	// and the default implementation of Widget::handleMouseWheel() is to call it
	// for the widget boss, which can be this dialog.
	if (_handlingMouseWheel)
		return;
	_handlingMouseWheel = true;

	// This may look a bit backwards, but I think it makes more sense for
	// the mouse wheel to primarily affect the widget the mouse is at than
	// the widget that happens to be focused.
	Widget *w = findWidget(x, y);
	if (!w)
		w = _focusedWidget;

	if (w)
		w->handleMouseWheel(x - (w->getAbsX() - _x), y - (w->getAbsY() - _y), direction);

	_handlingMouseWheel = false;
}

void Dialog::handleKeyDown(Common::KeyState state) {
	if (_focusedWidget) {
		if (_focusedWidget->handleKeyDown(state))
			return;
	}

	// Hotkey handling

	// Convert keypad Enter to Return key
	if (state.keycode == Common::KEYCODE_KP_ENTER) {
		state.ascii = Common::ASCII_RETURN;
	}
	if (state.ascii != 0) {
		Widget *w = _firstWidget;
		state.ascii = toupper(state.ascii);
		while (w) {
			if (w->_type == kButtonWidget && state.ascii == toupper(((ButtonWidget *)w)->_hotkey)) {
				// The hotkey for widget w was pressed. We fake a mouse click into the
				// button by invoking the appropriate methods.
				w->handleMouseDown(0, 0, 1, 1);
				w->handleMouseUp(0, 0, 1, 1);
				return;
			}
			w = w->_next;
		}
	}

	// ESC closes all dialogs by default
	if (state.keycode == Common::KEYCODE_ESCAPE) {
		setResult(-1);
		close();
	}

	if (state.keycode == Common::KEYCODE_TAB && !(state.flags & (Common::KBD_ALT | Common::KBD_META))) {
		if (state.hasFlags(Common::KBD_CTRL)) {
			// Ctrl+Tab and Ctrl+Shift+Tab switch tabs
			Widget *w = _firstWidget;
			while (w) {
				if (w->_type == kTabWidget)
					if (w->handleKeyDown(state))
						return;

				w = w->_next;
			}
		} else {
			// Tab and Shift+Tab move the focus between widgets
			moveFocus(state.hasFlags(Common::KBD_SHIFT) ? -1 : 1);
		}
	}
}

void Dialog::handleKeyUp(Common::KeyState state) {
	// Focused widget receives keyup events
	if (_focusedWidget)
		_focusedWidget->handleKeyUp(state);
}

void Dialog::handleMouseMoved(int x, int y, int button) {
	Widget *w;

	// We process mouseEntered/Left events if we don't have any
	// currently active dragged widget or if the currently dragged widget
	// does not want to be informed about the mouse mouse events.
	if (!_dragWidget || !(_dragWidget->getFlags() & WIDGET_TRACK_MOUSE))
		w = findWidget(x, y);
	else
		w = _dragWidget;

	if (_mouseWidget != w) {
		if (_mouseWidget)
			_mouseWidget->handleMouseLeft(button);

		// If we have a widget in drag mode we prevent mouseEntered
		// events from being sent to other widgets.
		if (_dragWidget && w != _dragWidget)
			w = nullptr;

		if (w)
			w->handleMouseEntered(button);
		_mouseWidget = w;
	}

	if (_dragHookWidget) {
		if (_dragHookWidget->handleDragHook(_dragWidget, kDragHookStateMouseMoved,
			x - (_dragHookWidget->getAbsX() - _x),
			y - (_dragHookWidget->getAbsY() - _y),
			button)) {
			// hook widget ate the event and will eat the next ones
			_dragWidget = _dragHookWidget;
			_dragHookWidget = nullptr;
			return;
		}
	}

	// We only sent mouse move events when the widget requests to be informed about them.
	if (w && (w->getFlags() & WIDGET_TRACK_MOUSE))
		w->handleMouseMoved(x - (w->getAbsX() - _x), y - (w->getAbsY() - _y), button);
}

void Dialog::handleTickle() {
	if (_tickleWidget)
		_tickleWidget->handleTickle();

	// Focused widget receives tickle notifications
	if (_focusedWidget &&
	    _focusedWidget != _tickleWidget &&
	    _focusedWidget->getFlags() & WIDGET_WANT_TICKLE)
		_focusedWidget->handleTickle();

	// Drag widget also receives tickle notifications
	if (_dragWidget &&
	    _dragWidget != _tickleWidget &&
	    _dragWidget != _focusedWidget &&
	    _dragWidget->getFlags() & WIDGET_WANT_TICKLE)
		_dragWidget->handleTickle();

}

void Dialog::handleOtherEvent(const Common::Event &evt) {
	if (_focusedWidget)
		_focusedWidget->handleOtherEvent(evt);
}

void Dialog::handleCommand(CommandSender *sender, uint32 cmd, uint32 data) {
	switch (cmd) {
	case kCloseCmd:
		close();
		break;
	case kCloseWithResultCmd:
		setResult(data);
		close();
		break;
	default:
		break;
	}
}

/*
 * Determine the widget at location (x,y) if any. Assumes the coordinates are
 * in the local coordinate system, i.e. relative to the top left of the dialog.
 */
Widget *Dialog::findWidget(int x, int y) {
	return Widget::findWidgetInChain(_firstWidget, x, y);
}

Widget *Dialog::findWidget(const char *name) {
	return Widget::findWidgetInChain(_firstWidget, name);
}

Widget *Dialog::findWidget(uint32 type) {
	return Widget::findWidgetInChain(_firstWidget, type);
}

void Dialog::removeWidget(Widget *del) {
	if (del == _mouseWidget || del->containsWidget(_mouseWidget))
		_mouseWidget = nullptr;
	if (del == _focusedWidget || del->containsWidget(_focusedWidget))
		_focusedWidget = nullptr;
	if (del == _dragWidget || del->containsWidget(_dragWidget)) {
		_dragWidget = nullptr;
		// As _dragHookWidget is a parent of _dragWidget we don't need a specific check
		_dragHookWidget = nullptr;
	}

	GuiObject::removeWidget(del);
}

void Dialog::registerTickleWidget(Widget *widget) {
	if (_tickleWidget && _tickleWidget != widget) {
		_tickleWidget->cancelTickle();
	}
	_tickleWidget = widget;
}

void Dialog::unregisterTickleWidget(Widget *widget) {
	if (_tickleWidget == widget) {
		_tickleWidget = nullptr;
	}
}

} // End of namespace GUI
