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

#include "common/util.h"
#include "graphics/managed_surface.h"
#include "hollywood/tnbt/dialogue.h"
#include "hollywood/tnbt/font.h"

namespace Hollywood {
namespace NextBigThing {

static const int kMaxTextWidth = 1680, kLineHeight = 43;
static const int kBoxMiddle = 960, kBoxBottom = 1070, kBoxRadius = 16;
static const int kMarginX = 30, kMarginY = 15;

void Dialogue::clear() {
	*this = Dialogue();
}

void Dialogue::setOption(uint menu, uint option, bool visible, byte nextMenu, byte row, byte variant, byte answerRow,
		byte answerVariant, bool once, bool silent, byte delay, byte event) {
	assert(menu < kMenuCount && option < kOptionCount);
	Option &result = _menus[menu][option];
	result.visible = visible;
	result.nextMenu = nextMenu;
	result.row = row;
	result.variant = variant;
	result.answerRow = answerRow;
	result.answerVariant = answerVariant;
	result.once = once;
	result.silent = silent;
	result.delay = delay;
	result.event = event;
}

Common::Array<byte> Dialogue::visibleOptions() const {
	Common::Array<byte> result;
	for (uint i = 0; i < kOptionCount; ++i) {
		if (_menus[_menu][i].visible)
			result.push_back(i);
	}
	return result;
}

void Dialogue::choose(uint number) {
	_chosen = number;
	_lastOption = visibleOptions().size() == 1;
}

bool Dialogue::advance() {
	Option &option = _menus[_menu][_chosen];
	// When a menu has no more options the dialogue goes back to the first one.
	const bool back = _lastOption && option.nextMenu == _menu;
	if (option.once || back)
		option.visible = false;
	if (option.nextMenu == kEnd)
		return false;
	_menu = back ? 0 : option.nextMenu;
	return true;
}

Common::Rect textBox(const Font &, int width, int height) {
	const Common::Point corner(kBoxMiddle - width / 2 - kMarginX, kBoxBottom - height - 2 * kMarginY);
	return Common::Rect(corner.x, corner.y, corner.x + width + 2 * kMarginX, kBoxBottom);
}

void drawTextBox(Graphics::ManagedSurface &screen, const Common::Rect &box) {
	for (int y = MAX<int>(0, box.top); y < box.bottom; ++y) {
		const int down = MAX(0, kBoxRadius - MIN(y - box.top, box.bottom - 1 - y));
		const int corner = kBoxRadius - (int)sqrtf(kBoxRadius * kBoxRadius - down * down);
		uint32 *pixel = (uint32 *)screen.getBasePtr(box.left + corner, y);
		for (int x = box.left + corner; x < box.right - corner; ++x, ++pixel) {
			byte r, g, b;
			screen.format.colorToRGB(*pixel, r, g, b);
			*pixel = screen.format.RGBToColor(r / 2, g / 2, b / 2);
		}
	}
}

void drawSubtitle(Graphics::ManagedSurface &screen, const Font &font, const Common::U32String &text, uint32 color) {
	Common::Array<Common::U32String> lines;
	const int width = font.wordWrapText(text, kMaxTextWidth, lines);
	const Common::Rect box = textBox(font, width, (lines.size() - 1) * kLineHeight + font.getFontHeight());
	drawTextBox(screen, box);
	int y = box.top + kMarginY;
	for (const Common::U32String &line : lines) {
		font.drawString(&screen, line, box.left, y, box.width(), color, Graphics::kTextAlignCenter);
		y += kLineHeight;
	}
}

void DialogueChoices::set(const Font &font, const Common::Array<Common::U32String> &texts) {
	// The font has the bullet of the options in the place of the '~'.
	_marker = font.getStringWidth(Common::U32String("~ "));
	_choices.resize(texts.size());
	int width = 0, height = 0;
	for (uint i = 0; i < texts.size(); ++i) {
		_choices[i].lines.clear();
		width = MAX(width, _marker + font.wordWrapText(texts[i], kMaxTextWidth - _marker, _choices[i].lines));
		height += (_choices[i].lines.size() - 1) * kLineHeight + font.getFontHeight();
	}
	_box = textBox(font, width, height);
	int y = _box.top + kMarginY;
	for (Choice &choice : _choices) {
		const int bottom = y + (choice.lines.size() - 1) * kLineHeight + font.getFontHeight();
		choice.rect = Common::Rect(_box.left + kMarginX, y, _box.right - kMarginX, bottom);
		y = bottom;
	}
}

int DialogueChoices::choiceAt(Common::Point mouse) const {
	for (uint i = 0; i < _choices.size(); ++i) {
		if (_choices[i].rect.contains(mouse))
			return i;
	}
	return -1;
}

void DialogueChoices::draw(Graphics::ManagedSurface &screen, const Font &font, Common::Point mouse, uint32 color,
		uint32 chosenColor) const {
	drawTextBox(screen, _box);
	for (const Choice &choice : _choices) {
		const uint32 ink = choice.rect.contains(mouse) ? chosenColor : color;
		font.drawString(&screen, Common::U32String("~"), choice.rect.left, choice.rect.top, _marker, ink);
		int y = choice.rect.top;
		for (const Common::U32String &line : choice.lines) {
			font.drawString(&screen, line, choice.rect.left + _marker, y, choice.rect.width() - _marker, ink);
			y += kLineHeight;
		}
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
