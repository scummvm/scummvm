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

#include "graphics/font.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/util.h"

#include "engines/nancy/state/scene.h"

#include "engines/nancy/ui/ndui/control.h"
#include "engines/nancy/ui/ndui/panel.h"
#include "engines/nancy/ui/ndui/manager.h"

namespace Nancy {
namespace UI {
namespace NDUI {

void Control::read(Common::SeekableReadStream &stream) {
	stream.skip(33); // version

	_initialState = stream.readSint32LE();
	if (_initialState == kStartDisabled) {
		_enabled = false;
	} else if (_initialState == kStartHidden) {
		_visible = false;
	}

	readFilename(stream, _name);
	readExclusiveRect(stream, _bounds);
	readFilename(stream, _text);
	_autoHeight = _bounds.height() == 0;

	// Texts and tooltips are autotext keys when an autotext entry by that name
	// exists. Nancy25 has an entry for the empty key, which is never shown.
	// In Nancy16, only the Russian version has texts as keys.
	const CVTX *autotext = (const CVTX *)g_nancy->getEngineData("AUTOTEXT");
	if (autotext && !_text.empty() && autotext->texts.contains(_text)) {
		_text = autotext->texts[_text];
	}

	if (g_nancy->getGameType() >= kGameTypeNancy17) {
		readFilename(stream, _tooltip);

		if (autotext && !_tooltip.empty() && autotext->texts.contains(_tooltip)) {
			_tooltip = autotext->texts[_tooltip];
		}
	}

	_events.resize(stream.readSint16LE());
	for (Action &event : _events) {
		event.read(stream);
	}

	_elements.resize(1);
	_elements[0].read(stream);

	readExtra(stream);

	if (_autoHeight) {
		fitHeightToText();
	}
}

bool Control::takeAction(const Action &action) {
	return _name.equalsIgnoreCase(action.target) && doAction(action);
}

bool Control::doAction(const Action &action) {
	switch (action.type) {
	case kActionShow:
		setVisible(true);
		break;
	case kActionHide:
		setVisible(false);
		break;
	case kActionToggle:
		setVisible(!_visible);
		break;
	case kActionEnable:
		setEnabled(true);
		break;
	case kActionDisable:
		setEnabled(false);
		break;
	case kActionToggleEnabled:
		setEnabled(!_enabled);
		break;
	case kActionBeginFlash:
		if (_numFlashes <= 0) {
			_isFlashOn = true;
		}

		// Without a number of flashes, it flashes until told to stop
		_numFlashes = action.value > 0 ? (int)action.value : INT_MAX;
		break;
	case kActionEndFlash:
		_numFlashes = 0;
		break;
	default:
		return false;
	}

	return true;
}

void Control::updateFlash() {
	if (_numFlashes <= 0) {
		return;
	}

	if (_isFlashOn) {
		if (_elements[0].hasReached(kStateMouseOver)) {
			_isFlashOn = false;
		}
	} else if (_elements[0].hasReached(kStateDisabled)) {
		--_numFlashes;
		_isFlashOn = true;
	}
}

ControlState Control::getFlashState() const {
	if (_numFlashes <= 0) {
		return kStateNormal;
	}

	return _isFlashOn ? kStateMouseOver : kStateDisabled;
}

void Control::setVisible(bool visible) {
	if (_visible != visible) {
		_visible = visible;
		_isMouseOver = false;
		_isPressed = false;
		_panel->arrangeControls();
	}
}

void Control::setEnabled(bool enabled) {
	if (_enabled != enabled) {
		_enabled = enabled;
		_panel->setDirty();
	}
}

void Control::setText(const Common::String &text) {
	if (_text == text) {
		return;
	}

	_text = text;
	_panel->setDirty();

	if (_autoHeight) {
		fitHeightToText();
		_panel->arrangeControls();
	}
}

void Control::fitToPicture() {
	const Common::Rect &src = _elements[0]._src;
	if (!src.isEmpty()) {
		_bounds.setWidth(src.width());
		_bounds.setHeight(src.height());
	}
}

void Control::refitText() {
	if (_autoHeight) {
		fitHeightToText();
	}
}

void Control::fitHeightToText() {
	_bounds.bottom = _bounds.top + MAX(_elements[0].measureTextHeight(_text, getTextWidth()), getMinHeight());
}

void Control::fireEvents(int32 eventType, bool isOwnEvent, double value, const Common::String &text) {
	if (_eventHandler) {
		// What the handler sends comes from this control. The handler can go as
		// far as taking the control down, so nothing of it gets used afterwards.
		Manager *manager = _panel->getManager();
		const Common::String previousSender = manager->getEventSender();
		manager->setEventSender(_name);
		_eventHandler->onEvent(eventType, isOwnEvent, value, text);
		manager->setEventSender(previousSender);
		return;
	}

	for (const Action &event : _events) {
		if (event.eventType != eventType && !(isOwnEvent && event.eventType == kEventOwn)) {
			continue;
		}

		Action action = event;
		action.sender = _name;
		if (!action.hasValue) {
			action.hasValue = true;
			action.value = value;
			action.text = text;
		}

		_panel->getManager()->takeAction(action);
	}
}

void Control::sendEvent(int32 eventType) {
	double value = 0;
	Common::String text;
	if (getValue(eventType, value, text)) {
		fireEvents(eventType, isOwnEvent(eventType), value, text);
	}
}

void Control::setImage(uint element, const Action &action) {
	if (element >= _elements.size()) {
		return;
	}

	Element &elem = _elements[element];
	if (!action.text.empty()) {
		elem.setTextureName(action.text);
	}

	if (action.value > 0) {
		elem._src = decodeRect(action.value);
	}

	_panel->setDirty();
}

ControlState Control::getState() const {
	if (!_enabled || !_panel->isEnabled()) {
		return kStateDisabled;
	}

	return kStateNormal;
}

void Control::drawSprite(Graphics::ManagedSurface &surface, uint element, const Common::Rect &dest) const {
	drawSprite(surface, element, _elements[element]._src, dest);
}

void Control::drawSprite(Graphics::ManagedSurface &surface, uint element, const Common::Rect &src, const Common::Rect &dest) const {
	const Element &elem = _elements[element];
	if (elem._textureName.empty()) {
		return;
	}

	const Graphics::ManagedSurface *texture = _panel->getManager()->getTexture(elem._textureName);
	if (texture) {
		elem.drawSprite(surface, src, dest, *texture);
	}
}

bool Static::update(float seconds) {
	if (!_visible) {
		return false;
	}

	return _elements[0].blend(getState(), seconds, kStaticBlendRate);
}

void Static::draw(Graphics::ManagedSurface &surface, const Common::Point &offset) const {
	if (!_visible) {
		return;
	}

	Common::Rect dest = _bounds;
	dest.translate(offset.x, offset.y);
	drawSprite(surface, 0, dest);
	_elements[0].drawText(surface, _text, dest, _elements[0].hasTextShadow());
}

bool Static::doAction(const Action &action) {
	switch (action.type) {
	case kActionAddText:
		setText(_text + action.text);
		return true;
	case kActionSetText:
		setText(action.text);
		return true;
	case kActionSetValue:
		setVisible(action.value != 0);
		return true;
	case kActionSetTexture:
		_elements[0].setTextureName(action.text);
		_panel->setDirty();
		return true;
	case kActionSetImage:
		setImage(0, action);
		return true;
	default:
		return Control::doAction(action);
	}
}

void Tooltip::readExtra(Common::SeekableReadStream &stream) {
	_showAfter = stream.readDoubleLE();
	_hideAfter = stream.readDoubleLE();
	_preventFlag = stream.readSint16LE();
}

bool Tooltip::isPrevented() const {
	return NancySceneState.getEventFlag(_preventFlag, g_nancy->_true);
}

void Tooltip::render(Graphics::ManagedSurface &surface, const Common::String &text) {
	// From Nancy19 on, the tooltip is just as large as its text
	const int kPadding = g_nancy->getGameType() >= kGameTypeNancy19 ? 0 : 3;

	const Graphics::Font *font = _elements[0].getSystemFont();
	int width = (font ? font->getStringWidth(text) : 0) + 2 * kPadding;
	int height = _elements[0].getFontHeight() + 2 * kPadding;

	surface.create(width, height, g_nancy->_graphics->getTransparentPixelFormat());
	surface.clear(argbToColor(surface.format, _elements[0]._colors[kStateNormal]));

	_text = text;
	_bounds = Common::Rect(width, height);
	_visible = true;

	// The colors are there at once
	update(10.0f);
	draw(surface, Common::Point());
	_visible = false;
}

void VarStatic::readExtra(Common::SeekableReadStream &stream) {
	_width = stream.readSint32LE();
	_precision = stream.readSint32LE();
}

bool VarStatic::doAction(const Action &action) {
	if (action.type == kActionSetValue) {
		setText(_prefix + Common::String::format("%0*.*f", (int)_width, (int)_precision, action.value) + _suffix);
		return true;
	}

	return Static::doAction(action);
}

} // End of namespace NDUI
} // End of namespace UI
} // End of namespace Nancy
