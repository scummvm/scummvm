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

#include "graphics/primitives.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwidget.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/castmember/castmember.h"
#include "director/lingo/lingo.h"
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
--Panel, Tool, 1.0
--© 1989, 1990 MacroMind, Inc.
--by John Thompson and Al McNeil
------------------------------------------------------------------
------------------------------------------------------------------
--=METHODS=--
IISIO	mNew, kindSymbol, titleString, myNameSymbol, windowObj	--Creates a new instance.
--kindSymbol is one of: #pushButton, #checkBox, #radioButton, #staticText, #castBitmap
X 	mDispose	--Disposes of the instance.
S 	mName	--Returns the XObject's name.
X	mShow	--Shows instance.
X	mHide	--Hides instance.
X	mUpdate	--Updates the instance.
XII	mMove, hpos, vpos	---Moves to h, v.
XII	mSize, width, height	--Changes size to the specified width, height.
XII	mDrag, startH, startV
XI	mSetValue, value	--Sets panel value.
I	mGetValue	--Returns panel value.
XI	mSetHilite, flag	--Sets hilite state.
I	mGetHilite	--Returns panel hilite state.
XS	mSetTitle, string	--Sets title for control.
S	mGetTitle	--Returns the control's title string.
XII	mMouseDown, loch, locv	--Sends a mousedown at given location in panel.
/X	mBounds, rectPtr	--Returns the bounding rect
 */

namespace Director {

const char *const PanelXObj::xlibName = "Panel";
const XlibFileDesc PanelXObj::fileNames[] = {
	{ "Panel",	nullptr },
	{ nullptr,	nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				PanelXObj::m_new,		 4, 4,	200 },
	{ "name",				PanelXObj::m_name,		 0, 0,	200 },
	{ "show",				PanelXObj::m_show,		 0, 0,	200 },
	{ "hide",				PanelXObj::m_hide,		 0, 0,	200 },
	{ "update",				PanelXObj::m_update,		 0, 0,	200 },
	{ "move",				PanelXObj::m_move,		 2, 2,	200 },
	{ "size",				PanelXObj::m_size,		 2, 2,	200 },
	{ "drag",				PanelXObj::m_drag,		 2, 2,	200 },
	{ "setValue",				PanelXObj::m_setValue,		 1, 1,	200 },
	{ "getValue",				PanelXObj::m_getValue,		 0, 0,	200 },
	{ "setHilite",				PanelXObj::m_setHilite,		 1, 1,	200 },
	{ "getHilite",				PanelXObj::m_getHilite,		 0, 0,	200 },
	{ "setTitle",				PanelXObj::m_setTitle,		 1, 1,	200 },
	{ "getTitle",				PanelXObj::m_getTitle,		 0, 0,	200 },
	{ "mouseDown",				PanelXObj::m_mouseDown,		 2, 2,	200 },
	{ "bounds",				PanelXObj::m_bounds,		 0, 0,	200 },
	{ nullptr, nullptr, 0, 0, 0 }
};

PanelXObject::PanelXObject(ObjectType ObjectType) :Object<PanelXObject>("Panel") {
	_objType = ObjectType;
}

PanelXObject::PanelXObject(const PanelXObject &obj) : Object<PanelXObject>(obj) {}

void PanelXObject::redraw() {
	if (_owner)
		_owner->redraw();
}

void PanelXObject::dispose() {
	if (_disposed)
		return;
	Object<PanelXObject>::dispose();
	WindowXObject *owner = _owner;
	if (!owner)
		return;
	_owner = nullptr;
	owner->redraw();
	for (uint i = 0; i < owner->_panels.size(); i++) {
		if (owner->_panels[i].u.obj == this) {
			owner->_panels.remove_at(i);	// May delete this object
			return;
		}
	}
}

void PanelXObject::drawBitmap(Graphics::ManagedSurface *surface) {
	CastMember *member = g_director->getCurrentMovie()->getCastMember(_value.asMemberID());
	if (!member || member->_type != kCastBitmap)
		return;
	member->load();
	Common::Rect size(member->_initialRect.width(), member->_initialRect.height());
	Graphics::MacWidget *widget = member->createWidget(size, nullptr, kBitmapSprite);
	if (!widget)
		return;
	surface->blitFrom(*widget->getSurface(), widget->getSurface()->getBounds(), _rect);
	delete widget;
}

void PanelXObject::draw(Graphics::ManagedSurface *surface, bool pressed) {
	Graphics::MacWindowManager *wm = g_director->_wm;
	const uint32 black = wm->_colorBlack, white = wm->_colorWhite;

	if (_kind == kPicture) {
		drawBitmap(surface);
		return;
	}

	const Graphics::Font *font = wm->_fontMan->getFont(Graphics::MacFont(_kind == kStaticText ? Graphics::kMacFontGeneva : Graphics::kMacFontSystem, 12));
	if (_kind == kStaticText) {
		Common::Array<Common::String> lines;
		font->wordWrapText(_title, _rect.width() - 2, lines);
		for (uint i = 0; i < lines.size() && (int)(i + 1) * font->getFontHeight() <= _rect.height(); i++)
			font->drawString(surface, lines[i], _rect.left + 1, _rect.top + i * font->getFontHeight(), _rect.width() - 1, black);
		return;
	}

	const bool disabled = _hilite == 255;
	pressed |= _hilite && !disabled;
	const uint32 color = disabled ? wm->findBestColor(0x80, 0x80, 0x80) : black;
	const int textY = _rect.top + (_rect.height() - font->getFontHeight()) / 2;

	if (_kind == kPushButton) {
		// The first pixels of the rows in the round corners
		static const int corner[] = { 3, 1, 1 };
		for (int y = _rect.top; y < _rect.bottom; y++) {
			const int row = MIN(y - _rect.top, _rect.bottom - 1 - y);
			const int start = row < ARRAYSIZE(corner) ? corner[row] : 0;
			const int end = row == 1 ? 2 : start;
			if (row == 0 || pressed) {
				surface->hLine(_rect.left + start, y, _rect.right - 1 - start, black);
			} else {
				surface->hLine(_rect.left + start, y, _rect.left + end, black);
				surface->hLine(_rect.right - 1 - end, y, _rect.right - 1 - start, black);
			}
		}
		font->drawString(surface, _title, _rect.left, textY, _rect.width(), pressed ? white : color, Graphics::kTextAlignCenter);
		return;
	}

	// Rows of the circles: ring, ring of a pressed button, dot
	static const uint16 ring[] = { 0x0f0, 0x30c, 0x402, 0x402, 0x801, 0x801, 0x801, 0x801, 0x402, 0x402, 0x30c, 0x0f0 };
	static const uint16 pressedRing[] = { 0x0f0, 0x3fc, 0x70e, 0x606, 0xc03, 0xc03, 0xc03, 0xc03, 0x606, 0x70e, 0x3fc, 0x0f0 };
	static const uint16 dot[] = { 0, 0, 0, 0x0f0, 0x1f8, 0x1f8, 0x1f8, 0x1f8, 0x0f0, 0, 0, 0 };
	const int kSize = 12;
	const int left = _rect.left + 2, top = _rect.top + (_rect.height() - kSize) / 2;
	const bool isOn = _value.asInt() != 0;
	for (int y = 0; y < kSize; y++) {
		for (int x = 0; x < kSize; x++) {
			const int edge = MIN(MIN(x, y), MIN(kSize - 1 - x, kSize - 1 - y));
			bool isBlack;
			if (_kind == kCheckBox)
				isBlack = edge == 0 || (pressed && edge == 1) || (isOn && (x == y || x == kSize - 1 - y));
			else
				isBlack = (((pressed ? pressedRing[y] : ring[y]) | (isOn ? dot[y] : 0)) >> (kSize - 1 - x)) & 1;
			const Common::Point pos(left + x, top + y);
			if (isBlack && surface->getBounds().contains(pos))
				surface->setPixel(pos.x, pos.y, color);
		}
	}
	font->drawString(surface, _title, left + 16, textY, MAX(0, _rect.right - left - 16), color);
}

void PanelXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		PanelXObject::initMethods(xlibMethods);
		PanelXObject *xobj = new PanelXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void PanelXObj::close(ObjectType type) {
	if (type == kXObj) {
		PanelXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

static PanelXObject *getMe() {
	return static_cast<PanelXObject *>(g_lingo->_state->me.u.obj);
}

void PanelXObj::m_new(int nargs) {
	static const char *const kinds[] = { "pushButton", "checkBox", "radioButton", "staticText", "castBitmap" };
	const Datum owner = g_lingo->pop(), name = g_lingo->pop();
	const Common::String title = g_lingo->pop().asString();
	const Datum kind = g_lingo->pop();
	const Common::String kindName = kind.type == SYMBOL ? *kind.u.s : kind.asString();

	PanelXObject *me = getMe();
	for (int i = 0; i < ARRAYSIZE(kinds); i++) {
		if (kindName.equalsIgnoreCase(kinds[i]))
			me->_kind = (PanelXObject::Kind)i;
	}
	me->_title = title;
	me->_value = Datum(0);
	// Text and pictures are hidden at first
	me->_visible = me->isControl();
	if (me->isControl())
		me->_rect = Common::Rect(80, 20);
	else if (me->_kind == PanelXObject::kStaticText)
		me->_rect = Common::Rect(100, 20);

	if (owner.type == OBJECT && owner.u.obj->getName() == WindowXObj::xlibName)
		static_cast<WindowXObject *>(owner.u.obj)->addPanel(name, g_lingo->_state->me);
	g_lingo->push(g_lingo->_state->me);
}

void PanelXObj::m_name(int nargs) {
	g_lingo->push(Datum(Common::String(xlibName)));
}

void PanelXObj::m_show(int nargs) {
	getMe()->_visible = true;
	getMe()->redraw();
}

void PanelXObj::m_hide(int nargs) {
	getMe()->_visible = false;
	getMe()->redraw();
}

void PanelXObj::m_update(int nargs) {
	getMe()->redraw();
}

void PanelXObj::m_move(int nargs) {
	const int y = g_lingo->pop().asInt(), x = g_lingo->pop().asInt();
	getMe()->_rect.moveTo(x, y);
	getMe()->redraw();
}

void PanelXObj::m_size(int nargs) {
	const int h = g_lingo->pop().asInt(), w = g_lingo->pop().asInt();
	getMe()->_rect.setWidth(MAX(w, 0));
	getMe()->_rect.setHeight(MAX(h, 0));
	getMe()->redraw();
}

void PanelXObj::m_setValue(int nargs) {
	const Datum value = g_lingo->pop();
	if (getMe()->_kind == PanelXObject::kStaticText)
		return;
	getMe()->_value = value;
	getMe()->redraw();
}

void PanelXObj::m_getValue(int nargs) {
	g_lingo->push(getMe()->_value);
}

// Only controls have a highlight, only static texts a title which can be changed
void PanelXObj::m_setHilite(int nargs) {
	const int hilite = g_lingo->pop().asInt();
	if (!getMe()->isControl())
		return;
	getMe()->_hilite = hilite == 2 ? 255 : hilite;
	getMe()->redraw();
}

void PanelXObj::m_getHilite(int nargs) {
	g_lingo->push(Datum(getMe()->_hilite == 255 ? 2 : getMe()->_hilite));
}

void PanelXObj::m_setTitle(int nargs) {
	const Common::String title = g_lingo->pop().asString();
	if (getMe()->_kind != PanelXObject::kStaticText)
		return;
	getMe()->_title = title;
	getMe()->redraw();
}

void PanelXObj::m_getTitle(int nargs) {
	g_lingo->push(Datum(getMe()->_kind == PanelXObject::kStaticText ? getMe()->_title : Common::String()));
}

XOBJSTUBNR(PanelXObj::m_drag)
XOBJSTUBNR(PanelXObj::m_mouseDown)
XOBJSTUBNR(PanelXObj::m_bounds)

}
