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

#include "graphics/macgui/macwindow.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/p/panel.h"
#include "director/lingo/xlibs/w/window.h"

/**************************************************
 *
 * USED IN:
 * Standard Macromedia Director XObject
 *
 **************************************************/

/*
--Window, Tool, 1.0
--© 1989, 1990 MacroMind, Inc.
--by John Thompson
-----------------------------------------------------------------------
--NOTE: This XObject will not create a window with scroll bars.--
-----------------------------------------------------------------------
-----------------------------------------------------------------------
--=METHODS=--
--
IIS 	mNew, kind, titleString	--Creates a new instance of the XObject.
--kind: #document #noGrowDoc, #dialog, #roundDialog, #plainDialog, #altDialog
X 	mDispose	--Disposes of the instance.
S 	mName	--Returns name of the XObject.
X	mSelect	--Brings to the front
X	mShow	--Shows instance.
X	mHide	--Hides instance.
XII	mMove, hpos, vpos	--Moves to hpos, vpos.
XII	mSize, width, height	--Changes size to width, height.
XIO	mAddPanel, symbol, panelObj	--Adds a panel.
OI	mGetPanel, panelSymbolName	--Gets a panel.
XO	mSetHandler, handlerObject	--Sets the event handler. Args:
O	mGetHandler	--Return the event handler
/X	mIdle
/XI	mActivate, flag
/X	mUpdate
/XII	mMouseUp, eventRecPtr, mdcode
/XII	mMouseDown, eventRecPtr, mdcode
/XI	mKeyDown, theChar
/X	mWindowPtr
/XX	mSetTitle
X	+mDisposeAll	--Closes all windows.
OI	+mNthWindow, n	--Returns the n'th window.
 */

namespace Director {

const char *const WindowXObj::xlibName = "Window";
const XlibFileDesc WindowXObj::fileNames[] = {
	{ "Window",	nullptr },
	{ nullptr,	nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				WindowXObj::m_new,		 2, 2,	200 },
	{ "name",				WindowXObj::m_name,		 0, 0,	200 },
	{ "select",				WindowXObj::m_select,	 0, 0,	200 },
	{ "show",				WindowXObj::m_show,		 0, 0,	200 },
	{ "hide",				WindowXObj::m_hide,		 0, 0,	200 },
	{ "move",				WindowXObj::m_move,		 2, 2,	200 },
	{ "size",				WindowXObj::m_size,		 2, 2,	200 },
	{ "addPanel",			WindowXObj::m_addPanel,	 2, 2,	200 },
	{ "getPanel",			WindowXObj::m_getPanel,	 1, 1,	200 },
	{ "setHandler",			WindowXObj::m_setHandler, 1, 1,	200 },
	{ "getHandler",			WindowXObj::m_getHandler, 0, 0,	200 },
	{ "idle",				WindowXObj::m_idle,		 0, 0,	200 },
	{ "activate",			WindowXObj::m_activate,	 1, 1,	200 },
	{ "update",				WindowXObj::m_update,	 0, 0,	200 },
	{ "mouseUp",			WindowXObj::m_mouseUp,	 2, 2,	200 },
	{ "mouseDown",			WindowXObj::m_mouseDown, 2, 2,	200 },
	{ "keyDown",			WindowXObj::m_keyDown,	 1, 1,	200 },
	{ "windowPtr",			WindowXObj::m_windowPtr, 0, 0,	200 },
	{ "setTitle",			WindowXObj::m_setTitle,	 1, 1,	200 },
	{ "disposeAll",			WindowXObj::m_disposeAll, 0, 0,	200 },
	{ "nthWindow",			WindowXObj::m_nthWindow, 1, 1,	200 },
	{ nullptr, nullptr, 0, 0, 0 }
};

/** All windows which are not disposed, they stay when no variable refers to them. */
class WindowXObjectState : public Object<WindowXObjectState> {
public:
	WindowXObjectState() : Object<WindowXObjectState>("WindowState") {}
	~WindowXObjectState() override {
		for (auto &it : _windows)
			static_cast<WindowXObject *>(it.u.obj)->release();
	}

	Common::Array<Datum> _windows;		// From back to front
};

static WindowXObjectState *getState() {
	AbstractObject *state = g_lingo->_openXLibsState.getValOrDefault(WindowXObj::xlibName, nullptr);
	if (!state) {
		state = new WindowXObjectState();
		g_lingo->_openXLibsState[WindowXObj::xlibName] = state;
	}
	return static_cast<WindowXObjectState *>(state);
}

static int callHandler(const Datum &handler, const char *method, const Common::Array<Datum> &args) {
	if (handler.type != OBJECT || handler.u.obj->isDisposed())
		return 0;
	Symbol sym = handler.u.obj->getMethod(method);
	if (sym.type == VOIDSYM)
		return 0;

	const int frame = g_lingo->_state->callstack.size();
	g_lingo->push(handler);
	for (auto &it : args)
		g_lingo->push(it);
	LC::call(sym, args.size() + 1, true);
	g_lingo->execute(frame);
	return g_lingo->pop().asInt();
}

class XObjectWindow : public Graphics::MacWindow {
public:
	XObjectWindow(Graphics::MacWindowManager *wm, WindowXObject *object) : MacWindow(wm->getNextId(), false, false, false, wm), _object(object) {
		setVisible(false);
	}

	bool draw(bool forceRedraw = false) override;
	bool draw(Graphics::ManagedSurface *g, bool forceRedraw = false) override { return MacWindow::draw(g, forceRedraw); }
	bool processEvent(Common::Event &event) override;
	bool hasAllFocus() override { return MacWindow::hasAllFocus() || _pressed.type == OBJECT; }

	WindowXObject *_object;		// nullptr when it is disposed

private:
	Datum _pressed;				// Panel
	bool _closing = false;
};

bool XObjectWindow::draw(bool forceRedraw) {
	const bool redraw = _contentIsDirty || forceRedraw;
	if (!MacWindow::draw(forceRedraw))
		return false;
	if (!redraw || !_object)
		return true;

	_composeSurface->clear(_wm->_colorWhite);
	// The controls are in front of the other panels
	for (int controls = 0; controls < 2; controls++) {
		for (auto &it : _object->_panels) {
			PanelXObject *panel = static_cast<PanelXObject *>(it.u.obj);
			if (panel->_visible && panel->isControl() == (controls == 1))
				panel->draw(_composeSurface, _pressed.type == OBJECT && _pressed.u.obj == panel);
		}
	}
	return true;
}

// The handler may dispose the window or let the window manager delete it, so calling it is always the last step
bool XObjectWindow::processEvent(Common::Event &event) {
	if (!_object)
		return true;

	Datum object;	// Keeps the object until the end
	object = Datum(_object);
	const Datum handler = _object->_handler;

	if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP) {
		if (event.type == Common::EVENT_KEYDOWN && event.kbd.ascii && isVisible())
			callHandler(handler, "mKeyDown", { Datum((int)event.kbd.ascii) });
		return g_director->getStage()->getMacWindow()->processEvent(event);
	}

	const bool isDown = event.type == Common::EVENT_LBUTTONDOWN, isUp = event.type == Common::EVENT_LBUTTONUP;
	const Common::Point pos(event.mouse.x - _innerDims.left, event.mouse.y - _innerDims.top);
	const bool inContent = _innerDims.contains(event.mouse);
	const bool inCloseBox = isInBorder(event.mouse.x, event.mouse.y) == Graphics::kBorderCloseButton;
	MacWindow::processEvent(event);

	if (isDown) {
		_closing = inCloseBox;
		const Datum panel = inContent ? _object->findPanel(pos) : Datum();
		if (panel.type != OBJECT || handler.type != OBJECT)
			return true;
		PanelXObject *part = static_cast<PanelXObject *>(panel.u.obj);
		// Buttons stay highlighted until the mouse button is released, wherever the pointer is
		if (!callHandler(handler, "mMouseDown", { part->_panelName, Datum(pos.x), Datum(pos.y) }) &&
				part->isControl() && part->_owner && !object.u.obj->isDisposed()) {
			_pressed = panel;
			_contentIsDirty = true;
		}
	} else if (isUp) {
		if (_pressed.type == OBJECT) {
			_pressed = Datum();
			_contentIsDirty = true;
		}
		const bool close = _closing && inCloseBox;
		_closing = false;
		const Datum panel = inContent ? _object->findPanel(pos) : Datum();
		if (close)
			callHandler(handler, "mGoAway", {});
		else if (panel.type == OBJECT)
			callHandler(handler, "mMouseUp", { static_cast<PanelXObject *>(panel.u.obj)->_panelName, Datum(pos.x), Datum(pos.y) });
	}
	return true;
}

WindowXObject::WindowXObject(ObjectType ObjectType) :Object<WindowXObject>("Window") {
	_objType = ObjectType;
}

WindowXObject::WindowXObject(const WindowXObject &obj) : Object<WindowXObject>(obj) {}

void WindowXObject::create(const Common::String &kind, const Common::String &title) {
	static const struct {
		const char *name;
		int borderType;		// Number of the window definition
	} kinds[] = {
		{ "document", 0 }, { "noGrowDoc", 4 }, { "dialog", 1 }, { "roundDialog", 16 }, { "plainDialog", 2 }, { "altDialog", 3 }
	};
	int borderType = 0;
	for (auto &it : kinds) {
		if (kind.equalsIgnoreCase(it.name))
			borderType = it.borderType;
	}

	_window = new XObjectWindow(g_director->_wm, this);
	g_director->_wm->addWindowInitialized(_window);
	_window->setBorderType(borderType);
	_window->setSizeBox(borderType == 0 ? 15 : 0);
	_window->setInnerDimensions(Common::Rect(100, 100, 200, 200));
	_window->setTitle(title);
	getState()->_windows.push_back(Datum(this));
}

void WindowXObject::setVisible(bool visible) {
	if (!_window)
		return;
	_window->setVisible(visible);
	if (visible) {
		g_director->_wm->setActiveWindow(_window->getId());
		return;
	}

	// The next window gets active
	int next = g_director->getStage()->getMacWindow()->getId();
	for (auto &it : getState()->_windows) {
		XObjectWindow *window = static_cast<WindowXObject *>(it.u.obj)->_window;
		if (window && window->isVisible())
			next = window->getId();
	}
	g_director->_wm->setActiveWindow(next, false);
}

void WindowXObject::redraw() {
	if (_window)
		_window->setContentDirty(true);
}

void WindowXObject::release() {
	for (auto &it : _panels)
		static_cast<PanelXObject *>(it.u.obj)->_owner = nullptr;
	_panels.clear();
	_handler = Datum();
	if (_window)
		_window->_object = nullptr;
	_window = nullptr;
}

void WindowXObject::dispose() {
	if (_disposed)
		return;
	Object<WindowXObject>::dispose();
	XObjectWindow *window = _window;
	if (!window)
		return;
	setVisible(false);
	release();
	g_director->_wm->removeWindow(window);

	Common::Array<Datum> &windows = getState()->_windows;
	for (uint i = 0; i < windows.size(); i++) {
		if (windows[i].u.obj == this) {
			windows.remove_at(i);	// May delete this object
			return;
		}
	}
}

void WindowXObject::addPanel(const Datum &name, const Datum &panel) {
	if (panel.type != OBJECT || panel.u.obj->getName() != PanelXObj::xlibName)
		return;
	PanelXObject *object = static_cast<PanelXObject *>(panel.u.obj);
	object->_panelName = name;
	object->_owner = this;
	for (auto &it : _panels) {
		PanelXObject *old = static_cast<PanelXObject *>(it.u.obj);
		if (old->_panelName.asString().equalsIgnoreCase(name.asString())) {
			if (old != object)
				old->_owner = nullptr;
			it = panel;
			redraw();
			return;
		}
	}
	_panels.push_back(panel);
	redraw();
}

Datum WindowXObject::getPanel(const Datum &name) const {
	for (auto &it : _panels) {
		if (static_cast<PanelXObject *>(it.u.obj)->_panelName.asString().equalsIgnoreCase(name.asString()))
			return it;
	}
	return Datum(0);
}

Datum WindowXObject::findPanel(const Common::Point &pos) const {
	for (int i = (int)_panels.size() - 1; i >= 0; i--) {
		if (static_cast<PanelXObject *>(_panels[i].u.obj)->_rect.contains(pos))
			return _panels[i];
	}
	return Datum();
}

void WindowXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		WindowXObject::initMethods(xlibMethods);
		WindowXObject *xobj = new WindowXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void WindowXObj::close(ObjectType type) {
	if (type == kXObj) {
		m_disposeAll(0);
		WindowXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

static WindowXObject *getMe() {
	return static_cast<WindowXObject *>(g_lingo->_state->me.u.obj);
}

void WindowXObj::m_new(int nargs) {
	const Common::String title = g_lingo->pop().asString();
	const Datum kind = g_lingo->pop();
	getMe()->create(kind.type == SYMBOL ? *kind.u.s : kind.asString(), title);
	g_lingo->push(g_lingo->_state->me);
}

void WindowXObj::m_name(int nargs) {
	g_lingo->push(Datum(Common::String(xlibName)));
}

void WindowXObj::m_select(int nargs) {
	if (getMe()->_window)
		g_director->_wm->setActiveWindow(getMe()->_window->getId());
}

void WindowXObj::m_show(int nargs) {
	getMe()->setVisible(true);
}

void WindowXObj::m_hide(int nargs) {
	getMe()->setVisible(false);
}

void WindowXObj::m_move(int nargs) {
	const int y = g_lingo->pop().asInt(), x = g_lingo->pop().asInt();
	XObjectWindow *window = getMe()->_window;
	if (!window)
		return;
	Common::Rect dims = window->getInnerDimensions();
	dims.moveTo(x, y);
	window->setInnerDimensions(dims);
	g_director->_wm->setFullRefresh(true);
}

void WindowXObj::m_size(int nargs) {
	const int h = g_lingo->pop().asInt(), w = g_lingo->pop().asInt();
	XObjectWindow *window = getMe()->_window;
	if (!window)
		return;
	const Common::Rect &dims = window->getInnerDimensions();
	window->setInnerDimensions(Common::Rect(dims.left, dims.top, dims.left + MAX(w, 1), dims.top + MAX(h, 1)));
	window->setTitle(Common::String(window->getTitle()));
	getMe()->redraw();
	g_director->_wm->setFullRefresh(true);
}

void WindowXObj::m_addPanel(int nargs) {
	const Datum panel = g_lingo->pop(), name = g_lingo->pop();
	getMe()->addPanel(name, panel);
}

void WindowXObj::m_getPanel(int nargs) {
	const Datum name = g_lingo->pop();
	g_lingo->push(getMe()->getPanel(name));
}

void WindowXObj::m_setHandler(int nargs) {
	getMe()->_handler = g_lingo->pop();
}

void WindowXObj::m_getHandler(int nargs) {
	g_lingo->push(getMe()->_handler.type == OBJECT ? getMe()->_handler : Datum(0));
}

void WindowXObj::m_update(int nargs) {
	getMe()->redraw();
}

void WindowXObj::m_setTitle(int nargs) {
	const Common::String title = g_lingo->pop().asString();
	if (getMe()->_window)
		getMe()->_window->setTitle(title);
}

void WindowXObj::m_disposeAll(int nargs) {
	const Common::Array<Datum> windows = getState()->_windows;
	for (auto &it : windows)
		it.u.obj->dispose();
}

void WindowXObj::m_nthWindow(int nargs) {
	const int n = g_lingo->pop().asInt();
	const Common::Array<Datum> &windows = getState()->_windows;
	g_lingo->push(n >= 0 && n < (int)windows.size() ? windows[n] : Datum(0));
}

// Only called by Director itself
XOBJSTUBNR(WindowXObj::m_idle)
XOBJSTUBNR(WindowXObj::m_activate)
XOBJSTUBNR(WindowXObj::m_mouseUp)
XOBJSTUBNR(WindowXObj::m_mouseDown)
XOBJSTUBNR(WindowXObj::m_keyDown)
XOBJSTUBNR(WindowXObj::m_windowPtr)

}
