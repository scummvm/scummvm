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


#ifndef NGI_ANIGAMES_UI_CONTROL_H
#define NGI_ANIGAMES_UI_CONTROL_H

#include "common/str.h"

#include "ngi/adv/anigames/input.h"
#include "ngi/adv/anigames/timer.h"

namespace NGI {

namespace AniGames {

struct FontData;

// The rectangle of a control: the right and bottom edges are outside (Control_hitTest 40EC00)
struct Area {
	int _left = 0;
	int _top = 0;
	int _right = 0;
	int _bottom = 0;

	Area() {}
	Area(int left, int top, int right, int bottom) : _left(left), _top(top), _right(right), _bottom(bottom) {}

	int width() const { return _right - _left; }
	int height() const { return _bottom - _top; }
	bool contains(int x, int y) const { return x >= _left && x < _right && y >= _top && y < _bottom; }
};

// The base of every widget of Leo.exe (vtable 46D698): a rectangle, a state, the children
class Control : public Ticker {
public:
	// Control_ctor (40E6C0)
	Control();
	// Control_ctor_rect (40E950)
	Control(Control *parent, const Area &area);
	// Control_ctor_text (40E7E0)
	Control(Control *parent, const char *text);
	// Control_dtor (40EAA0): the children are not deleted
	~Control() override;

	// slot 0, Control_dtorSlot (40EDA0): a control that is dirty draws, then the children work
	void tick() override;
	// slot 2, Control_hitTest (40EC00)
	virtual bool hitTest(int x, int y) const;
	// slot 3, Control_redraw (40ED60): the visible control paints
	virtual void redraw();
	// slot 4, Control_paintChildren (40ED70)
	virtual void paint();
	// slots 5 and 6: the visibility changes
	virtual void onShow() {}
	virtual void onHide() {}
	// slots 7 and 8: Control_move (40EC30), Control_resize (40EC80)
	virtual void onMove(int x, int y) {}
	virtual void onResize(int width, int height) {}
	// slots 9 and 10: Control_show (40ECE0), Control_hide (40ED00)
	virtual void onEnable() { _dirty = true; }
	virtual void onDisable() { _dirty = true; }
	// slot 11: the code a child reports (Control_notifyParent 40EEA0)
	virtual void onCommand(Control *child, int code) {}
	// slot 12: Control_setText (40EEC0)
	virtual void onTextChanged() {}
	// slots 13 and 14: Control_addChild (40EDD0), Control_removeChild (40EE10)
	virtual void onChildAdded(Control *child) {}
	virtual void onChildRemoved() {}

	void move(int x, int y);
	// the field at +8 alone: the viewer of an article sets the left edge of its text
	void setLeft(int left) { _area._left = left; }
	void resize(int width, int height);
	// Control_setVisible (40ECB0): the +25 flag and its slots 9 and 10
	void setEnabled(bool enabled);
	void enable();
	void disable();
	// Control_enable (40ED20), Control_disable (40ED40): the +24 flag and its slots 5 and 6
	void show();
	void hide();
	void setText(const char *text);
	void setTooltipText(const Common::String &text) { _tooltipText = text; }
	int addChild(Control *child);
	int removeChild(Control *child);
	Control *child(int index) const;
	void notifyParent(int code);

	const Area &area() const { return _area; }
	bool dirty() const { return _dirty; }
	void setDirty(bool dirty) { _dirty = dirty; }
	bool visible() const { return _visible; }
	bool enabled() const { return _enabled; }
	Control *parent() const { return _parent; }
	Control *firstChild() const { return _firstChild; }
	Control *nextSibling() const { return _next; }
	const Common::String &text() const { return _text; }
	const Common::String &tooltipText() const { return _tooltipText; }
	int childCount() const { return _childCount; }
	int index() const { return _index; }
	// the field at +72 of a control: a list keeps the number of its row there
	int data() const { return _data; }
	void setData(int data) { _data = data; }
	FontData *font() const { return _font; }

protected:
	void init();
	void link(Control *parent);

	bool _dirty = false;
	Area _area;
	bool _visible = true;
	bool _enabled = true;
	Control *_parent = nullptr;
	Control *_firstChild = nullptr;
	Control *_next = nullptr;
	Common::String _text;
	Common::String _tooltipText;
	int _childCount = 0;
	int _index = -1;
	int _data = 0;
	FontData *_font = nullptr;
};

// A control that takes the mouse and the keys (Widget_ctor 40DB70)
class Widget : public Control, public InputListener {
public:
	// the texts are keys of the text table; a modal widget gets the messages first
	Widget(Control *parent, const Area &area, const char *tooltipKey, const char *textKey, bool modal);
	// Widget_dtor (40DDD0): the last listener of the dispatcher goes
	~Widget() override;

	// slot 15: the pointer enters or leaves
	virtual void onHoverChanged() {}

	// Widget_onMouseMove (40DE30)
	bool onMouseMove(const MouseEvent &event) override;

	// Widget_setHover (40DEB0)
	void setHover(bool hover);
	bool hover() const { return _hover; }

protected:
	bool _hover = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
