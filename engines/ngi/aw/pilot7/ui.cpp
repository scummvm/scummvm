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

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"
#include "ngi/aw/pilot7/ui.h"

namespace NGI {

namespace Pilot7 {

// the position of the window cursor (Point 475CD8)
static int mouseX() {
	return g_ngi->_mouseScreenPos.x;
}

static int mouseY() {
	return g_ngi->_mouseScreenPos.y;
}

// a message of the dialog: Command(0, 17, message) for the modal on top, else posted
static void sendDialogMessage(int message, int param, int excFlags) {
	Command *cmd = new Command(0, kCmdMessage, message, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= excFlags;
	cmd->_param = param;
	cmd->handle();
}

// uiWidget_setEnabled (429640)
void UiWidget::setEnabled(int flag) {
	if (flag)
		_flags &= ~0x10;
	else
		_flags |= 0x10;
}

// uiWidget_isEnabled (429660)
bool UiWidget::isEnabled() const {
	return !(_flags & 0x10);
}

// uiButton_ctor (4296E0)
UiButton::UiButton(Scene *scene, int msg, int picId) {
	_pic = scene->findPictureObjectById((int16)picId, 0);
	_pic->setFlags(0);
	_msg = msg;
}

// uiButton_dtor (429690): the picture is hidden
UiButton::~UiButton() {
	_pic->setFlags(0);
}

// uiButton_updateHover (429750)
void UiButton::updateHover() {
	if (!isEnabled() || !_pic->hit(mouseX(), mouseY())) {
		_pic->setFlags(0);
		return;
	}

	_pic->setFlags(4);
	g_ngi->_cursorId = 381;
}

// uiButton_onClick (4297A0)
void UiButton::onLeftDown() {
	if (!isEnabled())
		return;

	if (!_pic->hit(mouseX(), mouseY()))
		return;

	sendDialogMessage(_msg, 0, 3);
}

// uiButton_draw (429850)
void UiButton::draw() {
	if (_pic->_flags & 4)
		_pic->render();
}

// uiImage_ctor (429E10)
UiImage::UiImage(Scene *scene, int picId) {
	_pic = scene->findPictureObjectById((int16)picId, 0);
	_pic->setFlags(4);
}

// uiImage_dtor (429DC0)
UiImage::~UiImage() {
	_pic->setFlags(0);
}

void UiImage::draw() {
	if (_pic->_flags & 4)
		_pic->render();
}

// uiSlider_ctor (4298E0)
UiSlider::UiSlider(Scene *scene, int xLeft, int xRight, int y, int msg, int thumbId, int hoverId, int steps) {
	_hoverThumb = scene->findPictureObjectById((int16)hoverId, 0);
	_hoverThumb->setFlags(0);
	_thumb = scene->findPictureObjectById((int16)thumbId, 0);
	_thumb->setFlags(4);
	_xLeft = xLeft;
	_msg = msg;
	_xRight = xRight;
	_value = 0.0;
	_y = y;
	_halfWidth = _thumb->getFullSize().x / 2;
	_steps = steps;
	_dragging = 0;

	apply();
}

// uiSlider_dtor (429880)
UiSlider::~UiSlider() {
	_hoverThumb->setFlags(0);
	_thumb->setFlags(0);
}

// uiSlider_onMouseDown (4299B0)
void UiSlider::onLeftDown() {
	if (mouseX() >= _xLeft - _halfWidth && mouseX() <= _xRight + _halfWidth) {
		if (abs(mouseY() - _y) <= _halfWidth)
			_dragging = 1;
	}
}

// the value from the cursor position, snapped to the steps (onMouseUp 4299F0, update 429BB0)
void UiSlider::followMouse() {
	if (_steps <= 0) {
		_value = (double)(mouseX() - _xLeft) / (double)(_xRight - _xLeft);
	} else {
		const double steps = (double)(_steps - 1);
		const double pos = (double)(mouseX() - _xLeft) * steps / (double)(_xRight - _xLeft);
		const double half = pos < 0.0 ? -0.5 : 0.5;

		_value = (double)(int)(int64)(pos + half) / steps;
	}

	if (_value < 0.0)
		_value = 0.0;

	if (_value > 1.0)
		_value = 1.0;
}

// uiSlider_onMouseUp (4299F0)
void UiSlider::onLeftUp() {
	if (!_dragging)
		return;

	followMouse();
	apply();
	_dragging = 0;
}

// uiSlider_apply (429AD0)
void UiSlider::apply() {
	Command *cmd = new Command(0, kCmdMessage, _msg, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 2;

	const int x = _xLeft + (int64)((double)(_xRight - _xLeft) * _value);

	cmd->_param = (int64)(_value * 1000.0);

	_hoverThumb->setPos(x - _halfWidth, _y - _halfWidth);
	_thumb->setPos(x - _halfWidth, _y - _halfWidth);

	cmd->handle();
}

// uiSlider_update (429BB0)
void UiSlider::updateHover() {
	if (_dragging) {
		_hoverThumb->setFlags(4);
		g_ngi->_cursorId = 381;
		followMouse();
		apply();
		return;
	}

	if (!_hoverThumb->hit(mouseX(), mouseY())) {
		if (_hoverThumb->_flags & 4)
			_hoverThumb->setFlags(0);
	} else if (!(_hoverThumb->_flags & 4)) {
		_hoverThumb->setFlags(4);
	}

	if (mouseX() >= _xLeft - _halfWidth && mouseX() <= _xRight + _halfWidth) {
		if (abs(mouseY() - _y) <= _halfWidth)
			g_ngi->_cursorId = 381;
	}
}

// uiSlider_setValue (429D30)
void UiSlider::setValue(double value) {
	if (value >= 0.0) {
		if (value > 1.0)
			value = 1.0;

		_value = value;
	} else {
		_value = 0.0;
	}

	apply();
}

// uiSlider_draw (429D80)
void UiSlider::draw() {
	if (_hoverThumb->_flags & 4)
		_hoverThumb->render();
	else
		_thumb->render();
}

void Glyph::render(int x, int y) const {
	if (texture)
		texture->render(x, y, 0, 0);
	else if (phase)
		phase->render(x, y, 0, 0);
}

int Glyph::height() const {
	if (texture)
		return texture->getDimensions().y;

	return phase->getDimensions().y;
}

// uiScreen_dtor (428650)
UiScreen::~UiScreen() {
	for (uint i = 0; i < _widgets.size(); i++)
		delete _widgets[i];
}

void UiScreen::addWidget(UiWidget *widget) {
	_widgets.push_back(widget);
}

// uiScreen_update (428730)
void UiScreen::update() {
	if (_scene) {
		_scene->render();
		return;
	}

	if (_parentObj)
		_parentObj->update();

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->draw();
}

// uiScreen_init (428780)
bool UiScreen::init(int counterdiff) {
	g_ngi->_cursorId = 380;

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->updateHover();

	if (_result >= 0)
		return false;

	g_ngi->setCursor(g_ngi->_cursorId);

	return true;
}

// uiScreen_handleMessage (4287D0)
bool UiScreen::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		for (uint i = 0; i < _widgets.size(); i++)
			_widgets[i]->onLeftDown();

		return false;
	case kMsgLButtonUp:
		for (uint i = 0; i < _widgets.size(); i++)
			_widgets[i]->onLeftUp();

		return false;
	case kMsgKeyDown:
		if (cmd->_param != 27)
			return false;

		_result = 0;
		return true;
	case 38:
		for (uint i = 0; i < _widgets.size(); i++)
			_widgets[i]->onRightDown();

		return false;
	default:
		return false;
	}
}

// uiScreen_setWidgetsEnabled (4288A0)
void UiScreen::setWidgetsEnabled(int flag) {
	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->setEnabled(flag);
}

} // End of namespace Pilot7

} // End of namespace NGI
