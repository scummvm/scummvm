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

#include "common/textconsole.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/font.h"
#include "ngi/guitextfield.h"
#include "ngi/scene.h"

namespace NGI {

namespace {

enum {
	kKeyDelete = 67 // AKEYCODE_DEL
};

// CRender::DrawQuad: a flat quad of the colour, here blended into the pixels of the target
void drawQuad(Graphics::ManagedSurface &target, const XmlColor &color, float x, float y, float width, float height) {
	static bool warned = false;
	if (!warned) {
		warning("STUB/untested: CRender::DrawQuad of the cursor of CGuiTextField is a blend into the pixels");
		warned = true;
	}

	const int wide = &target == &g_ngi->_backgroundSurface ? g_ngi->_wideOfs : 0;
	const Common::Rect area = Common::Rect(target.w, target.h).findIntersectingRect(Common::Rect(
		static_cast<int>(floorf(x + 0.5f)) + wide, static_cast<int>(floorf(y + 0.5f)),
		static_cast<int>(floorf(x + width + 0.5f)) + wide, static_cast<int>(floorf(y + height + 0.5f))));

	for (int py = area.top; py < area.bottom; py++) {
		for (int px = area.left; px < area.right; px++) {
			byte a, r, g, b;
			target.format.colorToARGB(target.getPixel(px, py), a, r, g, b);
			r = static_cast<byte>(r * (1.0f - color.a) + color.r * 255.0f * color.a);
			g = static_cast<byte>(g * (1.0f - color.a) + color.g * 255.0f * color.a);
			b = static_cast<byte>(b * (1.0f - color.a) + color.b * 255.0f * color.a);
			target.setPixel(px, py, target.format.ARGBToColor(a, r, g, b));
		}
	}
}

} // End of anonymous namespace

// CGuiTextField::CGuiTextField (103840)
GuiTextField::GuiTextField(Scene &scene, const XmlNode &node) : GuiText(scene, node) {
	_limit = node.attrInt("limit", 10);
	_blinkPeriod = node.attrInt("cursor_time", 500);
	setText(g_ngi->getText(_text));
	_spacing = node.attrInt("spacing", 2);
	if (_width == 0.0f) {
		float height;
		_font->getTextSize(_text, _width, height, static_cast<float>(_spacing));
	}

	const int r = node.attrInt("cursor_color_r", -1);
	const int g = node.attrInt("cursor_color_g", -1);
	const int b = node.attrInt("cursor_color_b", -1);
	const int a = node.attrInt("cursor_color_a", 50);
	_cursorColor = XmlColor();
	if (r != -1 && g != -1 && b != -1) {
		_cursorColor.a = a / 255.0f;
		_cursorColor.r = r / 255.0f;
		_cursorColor.g = g / 255.0f;
		_cursorColor.b = b / 255.0f;
	}
	if (node.checkAttr("cursor_color")) {
		// the four numbers are copied to +92 as they come out of AttrColor: a, r, g, b of the cursor
		const XmlColor color = node.attrColor("cursor_color", _cursorColor.a, _cursorColor.r, _cursorColor.g, _cursorColor.b);
		_cursorColor.a = color.r;
		_cursorColor.r = color.g;
		_cursorColor.g = color.b;
		_cursorColor.b = color.a;
	}
	_numeric = false;
}

// CGuiTextField::Hit (FFA04)
bool GuiTextField::hit(Common::Point pos) const {
	// the scene gives the mouse in scene coordinates and the scroll next to it
	float x = pos.x + _scene._x;
	float y = pos.y + _scene._y;

	if (!_scrolling) {
		x = x - _scene._x;
		y = y - _scene._y;
	}

	if (!isVisible())
		return false;

	const float elementX = _pos.x;
	const float elementY = _pos.y;
	float left;
	float right;
	float top;
	float bottom;

	switch (_align) {
	case BitmapFont::kAlignLeft:
	case BitmapFont::kAlignJustify:
		left = elementX;
		right = elementX + _width;
		top = elementY;
		bottom = top + _height;
		break;
	case BitmapFont::kAlignRight:
		left = elementX - _width;
		right = elementX;
		top = elementY;
		bottom = top + _height;
		break;
	case BitmapFont::kAlignCenter:
		left = elementX - _width * 0.5f;
		right = elementX + _width * 0.5f;
		top = elementY - _height * 0.5f;
		bottom = elementY + _height * 0.5f;
		break;
	default:
		// the original compares with uninitialised values here
		return false;
	}

	return left <= x && right > x && top <= y && bottom > y;
}

// CGuiTextField::OnMouseRKeyDown (FFAE0)
bool GuiTextField::onMouseRKeyDown(Common::Point pos) {
	return false;
}

// CGuiTextField::OnMouseLKeyUp (FFAE4)
bool GuiTextField::onMouseLKeyUp(Common::Point pos) {
	return false;
}

// CGuiTextField::OnMouseRKeyUp (FFAE8)
bool GuiTextField::onMouseRKeyUp(Common::Point pos) {
	return false;
}

// CGuiTextField::AddText (FFC16)
void GuiTextField::addText(const Common::String &text) {
	GuiText::addText(text);
}

// CGuiTextField::Update (10030C)
bool GuiTextField::update(uint32 elapsed) {
	if (!_editing)
		return false;

	_blinkTime += elapsed;
	if (_blinkTime < _blinkPeriod)
		return false;

	_blinkTime = 0;
	_cursorVisible = !_cursorVisible;
	return true;
}

// CGuiTextField::OnMouseMove (10033C)
bool GuiTextField::onMouseMove(Common::Point pos) {
	if (!isActive() || !isVisible())
		return false;

	const bool result = hit(pos);
	setSelected(result);
	return result;
}

// CGuiTextField::SetActiveChar (100CA4)
void GuiTextField::setActiveChar(int index) {
	if (index < 0 || index > static_cast<int>(_shownText.size()))
		return;

	int active = index;
	if (active > _limit)
		active = _limit;

	_activeChar = active;
	_cursorOffsetX = 0;
	_cursorOffsetY = 0;

	for (int i = 0; i < active; i++) {
		const Vector2 size = _font->getSize(_shownText[i]);
		_cursorOffsetX = (static_cast<float>(_spacing) + size.x) + _cursorOffsetX;
	}

	Vector2 size;
	if (active >= static_cast<int>(_shownText.size()))
		size = _font->getSize(32);
	else
		size = _font->getSize(_shownText[active]);

	_cursorWidth = size.x + static_cast<float>(_spacing);
	_cursorHeight = size.y;

	Common::String text = _shownText;
	if (text.empty())
		text = " ";

	const float x = _pos.x;
	const float y = _pos.y;
	float textWidth;
	float textHeight;

	switch (_align) {
	case BitmapFont::kAlignLeft:
	case BitmapFont::kAlignJustify:
		_cursorX = x + _cursorOffsetX;
		_cursorY = y + _cursorOffsetY;
		break;
	case BitmapFont::kAlignRight:
		_font->getTextSize(text, textWidth, textHeight, static_cast<float>(_spacing));
		_cursorX = (x - textWidth) + _cursorOffsetX;
		_cursorY = y + _cursorOffsetY;
		break;
	case BitmapFont::kAlignCenter:
		_font->getTextSize(text, textWidth, textHeight, static_cast<float>(_spacing));
		_cursorX = (x - textWidth * 0.5f) + _cursorOffsetX;
		_font->getTextSize(text, textWidth, textHeight);
		_cursorY = (y - textHeight * 0.5f) + _cursorOffsetY;
		break;
	default:
		break;
	}
}

// CGuiTextField::SetFont (100EBC)
void GuiTextField::setFont(const BitmapFont *font) {
	GuiText::setFont(font);
	setActiveChar(_activeChar);
}

// CGuiTextField::OnMouseLKeyDown (100ED0)
bool GuiTextField::onMouseLKeyDown(Common::Point pos) {
	if (!isVisible())
		return false;

	if (isSelected()) {
		_scene.onGuiEvent(_id, "press");
		setPressed(true);
		warning("STUB/untested: PP_ShowKeyBoard (CppToJava::JavaShowKeyBoard): the on-screen keyboard is not shown");
		_editing = true;
		_blinkTime = 0;
		_cursorVisible = true;

		// the x of the mouse in scene coordinates, as CScene::OnMouseLKeyDown gives it
		const float x = pos.x + _scene._x;
		for (int i = 0; i <= static_cast<int>(_shownText.size()); i++) {
			setActiveChar(i);
			if (i != 0 && _cursorX > x) {
				setActiveChar(i - 1);
				return false;
			}
		}
	} else {
		_scene.onGuiEvent(_id, "unpress");
		setPressed(false);
		warning("STUB/untested: PP_HideKeyBoard (CppToJava::JavaHideKeyBoard): the on-screen keyboard is not hidden");
		_editing = false;
	}

	return false;
}

// CGuiTextField::Render (101590)
void GuiTextField::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!isVisible())
		return;

	float scrollX = 0;
	float scrollY = 0;
	if (_scrolling) {
		scrollX = -scroll.x;
		scrollY = -scroll.y;
	}

	if (_editing && _cursorVisible) {
		const int keyState = 0; // PP_GetKeyState (E8ABA) is 0
		const float x = scrollX + _cursorX;
		const float y = scrollY + _cursorY;

		if (keyState != 0)
			drawQuad(target, _cursorColor, x, y + _cursorHeight, _cursorWidth - static_cast<float>(_spacing), 1.0f);
		else
			drawQuad(target, _cursorColor, x - 1.0f, y, 1.0f, _cursorHeight);
	}

	float x = _pos.x;
	float y = _pos.y;
	if (_scrolling) {
		x = x - scroll.x;
		y = y - scroll.y;
	}

	_font->printAlignedSpacing(target, _shownText, x, y, _align, _width, static_cast<float>(_spacing), _color, static_cast<float>(_z));
}

// CGuiTextField::SetText (103238)
void GuiTextField::setText(const Common::String &id) {
	Common::String text = id;
	if (static_cast<int>(text.size()) > _limit)
		text.erase(_limit);

	GuiText::setText(text);
	setActiveChar(_shownText.size());
}

// CGuiTextField::OnKeyDown (103280)
void GuiTextField::onKeyDown(uint32 key) {
	if (!isVisible() || !isActive())
		return;

	if (!_editing)
		return;

	if (key == 0) {
		setActiveChar(_activeChar - 1);
		return;
	}

	if (key != kKeyDelete)
		return;

	Common::String text = _text;
	if (text.empty())
		return;

	int i = _activeChar - 1;
	int last;
	while (true) {
		last = static_cast<int>(text.size()) - 1;
		if (i >= last)
			break;

		if (i == -1)
			return;

		text.setChar(text[i + 1], i);
		i++;
	}

	text.erase(last);
	GuiText::setText(text);
	setActiveChar(_activeChar - 1);
}

// CGuiTextField::OnChar (103362)
void GuiTextField::onChar(uint16 ch) {
	if (_numeric) {
		if (ch > 0x2F) {
			if (ch > 0x39)
				return;
		} else if (ch != 46) {
			return;
		}
	}

	if (!isVisible() || !isActive())
		return;

	if (!_editing)
		return;

	const int keyState = 0; // PP_GetKeyState (E8ABA) is 0
	if ((_limit != static_cast<int>(_shownText.size()) || keyState != 0) && _font->isChar(static_cast<char>(ch))) {
		Common::String text = _text;
		const int size = text.size();

		if (_activeChar >= size) {
			text += static_cast<char>(ch);
		} else {
			if (keyState == 0) {
				text += text[size - 1];
				for (int i = static_cast<int>(text.size()) - 2; i > _activeChar; i--)
					text.setChar(text[i - 1], i);
			}
			text.setChar(static_cast<char>(ch), _activeChar);
		}

		if (static_cast<int>(text.size()) > _limit)
			text.erase(_limit);

		GuiText::setText(text);
		setActiveChar(_activeChar + 1);
	}
}

} // End of namespace NGI
