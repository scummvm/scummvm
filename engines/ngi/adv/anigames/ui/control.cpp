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


#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/control.h"
#include "ngi/adv/anigames/ui/tooltip.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

// Control_ctor (40E6C0)
Control::Control() {
}

// Control_ctor_rect (40E950)
Control::Control(Control *parent, const Area &area) : _area(area), _parent(parent) {
	link(parent);
}

// Control_ctor_text (40E7E0)
Control::Control(Control *parent, const char *text) : _parent(parent) {
	if (text) {
		_text = text;
		_dirty = true;
		onTextChanged();
	}

	link(parent);
}

// the end of the constructors: the control is the last child of the parent
void Control::link(Control *parent) {
	if (!parent)
		return;

	Control *last = parent->_firstChild;

	if (last) {
		while (last->_next)
			last = last->_next;

		last->_next = this;
	} else {
		parent->_firstChild = this;
	}

	parent->_childCount++;
	parent->onChildAdded(this);
	_index = parent->_childCount - 1;
}

// Control_dtor (40EAA0)
Control::~Control() {
	if (_parent)
		_parent->removeChild(this);

	// crash guard: the tooltip is itself a control that goes with the Ui
	Tooltip *tooltip = ui() ? ui()->existingTooltip() : nullptr;

	if (tooltip && tooltip->target() == this)
		tooltip->setTarget(nullptr);
}

// Control_dtorSlot (40EDA0)
void Control::tick() {
	if (_dirty)
		redraw();

	for (Control *c = _firstChild; c; c = c->_next)
		c->tick();
}

// Control_hitTest (40EC00)
bool Control::hitTest(int x, int y) const {
	return _area.contains(x, y);
}

// Control_redraw (40ED60)
void Control::redraw() {
	if (_visible)
		paint();
}

// Control_paintChildren (40ED70)
void Control::paint() {
	for (Control *c = _firstChild; c; c = c->_next)
		c->redraw();

	_dirty = false;
}

// Control_move (40EC30)
void Control::move(int x, int y) {
	const int dx = x - _area._left;
	const int dy = y - _area._top;

	_area._left = x;
	_area._top = y;
	_area._right += dx;
	_area._bottom += dy;
	onMove(x, y);
}

// Control_resize (40EC80)
void Control::resize(int width, int height) {
	_area._right = _area._left + width;
	_area._bottom = _area._top + height;
	onResize(width, height);
}

// Control_setVisible (40ECB0)
void Control::setEnabled(bool enabled) {
	if (enabled)
		enable();
	else
		disable();
}

// Control_show (40ECE0)
void Control::enable() {
	if (!_enabled) {
		_enabled = true;
		onEnable();
	}
}

// Control_hide (40ED00)
void Control::disable() {
	if (_enabled) {
		_enabled = false;
		onDisable();
	}
}

// Control_enable (40ED20)
void Control::show() {
	if (!_visible) {
		_visible = true;
		onShow();
	}
}

// Control_disable (40ED40)
void Control::hide() {
	if (_visible) {
		_visible = false;
		onHide();
	}
}

// Control_setText (40EEC0)
void Control::setText(const char *text) {
	_text = text;
	_dirty = true;
	onTextChanged();
}

// Control_addChild (40EDD0)
int Control::addChild(Control *child) {
	child->_parent = this;

	if (_firstChild) {
		Control *last = _firstChild;

		while (last->_next)
			last = last->_next;

		last->_next = child;
	} else {
		_firstChild = child;
	}

	_childCount++;
	onChildAdded(child);

	return _childCount - 1;
}

// Control_removeChild (40EE10)
int Control::removeChild(Control *child) {
	child->_parent = nullptr;

	if (child == _firstChild) {
		_firstChild = child->_next;
	} else {
		Control *previous = _firstChild;

		while (previous && previous->_next != child)
			previous = previous->_next;

		if (!previous)
			return 0;

		previous->_next = child->_next;
	}

	_childCount--;
	onChildRemoved();

	return _childCount;
}

// Control_getChild (40EE70)
Control *Control::child(int index) const {
	Control *c = _firstChild;

	for (int i = 0; c && i < index; i++)
		c = c->_next;

	return c;
}

// Control_notifyParent (40EEA0)
void Control::notifyParent(int code) {
	if (_parent)
		_parent->onCommand(this, code);
}

// Widget_ctor (40DB70)
Widget::Widget(Control *parent, const Area &area, const char *tooltipKey, const char *textKey, bool modal) : Control(parent, area) {
	ui()->dispatcher().addListener(this, modal);

	if (textKey)
		setText(ui()->resources().getText(textKey).c_str());

	if (tooltipKey)
		_tooltipText = ui()->resources().getText(tooltipKey);
}

// Widget_dtor (40DDD0)
Widget::~Widget() {
	ui()->dispatcher().removeLast();
}

// Widget_setHover (40DEB0)
void Widget::setHover(bool hover) {
	if (_hover != hover) {
		_hover = hover;
		onHoverChanged();
	}
}

// Widget_onMouseMove (40DE30)
bool Widget::onMouseMove(const MouseEvent &event) {
	if (!_visible || !hitTest(event._x, event._y)) {
		if (_hover) {
			_hover = false;
			onHoverChanged();
		}

		return false;
	}

	if (_hover != true) {
		_hover = true;
		onHoverChanged();
	}

	if (_tooltipText.empty() || !_enabled || event._capture)
		return false;

	ui()->tooltip()->setTarget(this);

	return true;
}

} // End of namespace AniGames

} // End of namespace NGI
