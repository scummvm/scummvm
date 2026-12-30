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
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway1/font.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/ui.h"

namespace Hollywood {

namespace {

const int kTextMargin = 20;
const int kTextTop = kRunawayViewportTop + kRunawayViewportHeight;
const int kChoicePadding = 8;
const int kChoiceLeft = kTextMargin + kChoicePadding;
const int kCursorSize = 60;

} // End of anonymous namespace

void RunawayDialogueChoices::set(const RunawayFont &font, const Common::Array<Common::U32String> &texts, int lineHeight, int width, int height) {
	_lineHeight = lineHeight;
	_choices.resize(texts.size());
	// The original font stores the dialogue bullet in the '~' glyph.
	const int textWidth = width - 2 * kChoiceLeft - font.getCharWidth('~');
	int bottom = height - 12;
	for (uint i = texts.size(); i > 0; --i) {
		Choice &choice = _choices[i - 1];
		choice.lines.clear();
		font.wordWrapText(texts[i - 1], textWidth, choice.lines);
		const int choiceHeight = MAX<uint>(1, choice.lines.size()) * lineHeight + kChoicePadding;
		choice.rect = Common::Rect(kTextMargin, bottom - choiceHeight, width - kTextMargin, bottom);
		bottom -= choiceHeight;
	}
}

int RunawayDialogueChoices::choiceAt(Common::Point mouse) const {
	for (uint i = 0; i < _choices.size(); ++i) {
		if (_choices[i].rect.contains(mouse))
			return i;
	}
	return -1;
}

void RunawayDialogueChoices::draw(Graphics::ManagedSurface &screen, const RunawayFont &font, Common::Point mouse, bool pointerEnabled) const {
	if (empty())
		return;
	screen.fillRect(Common::Rect(0, _choices.front().rect.top - kChoicePadding, screen.w, screen.h), 0);
	const int markerWidth = font.getCharWidth('~');
	for (const Choice &choice : _choices) {
		const uint16 color = RunawayFont::getColor(pointerEnabled && choice.rect.contains(mouse) ? 16 : 15);
		font.drawChar(screen.surfacePtr(), '~', kChoiceLeft, choice.rect.top, color);
		int y = choice.rect.top;
		for (const Common::U32String &line : choice.lines) {
			font.drawString(screen.surfacePtr(), line, kChoiceLeft + markerWidth, y, screen.w - 2 * kChoiceLeft - markerWidth, color);
			y += _lineHeight;
		}
	}
}

Common::U32String formatRunawayActionCaption(const Common::U32String &pattern, const Common::U32String &item, const Common::U32String &target) {
	Common::U32String text;
	for (uint32 ch : pattern) {
		if (ch == '#')
			text += item;
		else if (ch == '@')
			text += target;
		else
			text += ch;
	}
	return text;
}

void drawRunawayCaption(Graphics::ManagedSurface &screen, const RunawayFont &font, const Common::U32String &text,
		uint16 color, int offset) {
	font.drawString(screen.surfacePtr(), text, kTextMargin, kTextTop + offset,
		screen.w - 2 * kTextMargin, color, Graphics::kTextAlignCenter);
}

void drawRunawaySubtitle(Graphics::ManagedSurface &screen, const RunawayFont &font, const Common::U32String &text,
		uint16 color, int lineHeight) {
	Common::Array<Common::U32String> lines;
	font.wordWrapText(text, screen.w - 2 * kTextMargin, lines);
	const uint maxLines = (kRunawayScreenHeight - kTextTop) / lineHeight;
	for (uint i = 0; i < MIN(maxLines, lines.size()); ++i)
		drawRunawayCaption(screen, font, lines[i], color, i * lineHeight);
}

Common::Rect RunawayInventoryGrid::itemRect(uint count, uint slot) const {
	// The grid grows symmetrically on a 96-pixel pitch (Runaway 1 table at 0x464508).
	const uint columns = count <= 4 ? MAX<uint>(1, count) : count <= 8 ? 4 : count <= 15 ? 5 : count <= 24 ? 6 : maxColumns;
	const uint rows = (count + columns - 1) / columns;
	const int x = 356 - (columns - 1) * 48 + (slot % columns) * 96;
	const int y = kRunawayViewportTop + 260 - (rows - 1) * 48 + (slot / columns) * 96;
	return Common::Rect(x, y, x + itemSize, y + itemSize);
}

int RunawayInventoryGrid::slotAt(uint count, Common::Point mouse) const {
	for (uint i = 0; i < count; ++i) {
		if (itemRect(count, i).contains(mouse))
			return i;
	}
	return -1;
}

Common::Rect RunawayCursor::tileRect(uint tile) {
	const int x = tile % 15 * kCursorSize, y = tile / 15 * kCursorSize;
	return Common::Rect(x, y, x + kCursorSize, y + kCursorSize);
}

void RunawayCursor::push(const Graphics::ManagedSurface &cursors) {
	const uint16 key = *(const uint16 *)cursors.getPixels();
	_surface.create(kCursorSize, kCursorSize, cursors.format);
	_surface.clear(key);
	CursorMan.pushCursor(_surface, kCursorSize / 2, kCursorSize / 2, key);
	invalidate();
}

void RunawayCursor::update(const Graphics::ManagedSurface &cursors, int tile, uint shade) {
	if (_tile == tile && _shade == shade)
		return;
	const Common::Rect rect = tileRect(tile);
	if (!cursors.getBounds().contains(rect))
		return;
	_tile = tile;
	_shade = shade;
	const uint16 key = *(const uint16 *)cursors.getPixels();
	if (!shade) {
		CursorMan.replaceCursor(cursors.getSubArea(rect), kCursorSize / 2, kCursorSize / 2, key);
		return;
	}

	if (_surface.empty())
		_surface.create(kCursorSize, kCursorSize, cursors.format);
	const uint scale = 31 - shade;
	for (int y = 0; y < kCursorSize; ++y) {
		const uint16 *src = (const uint16 *)cursors.getBasePtr(rect.left, rect.top + y);
		uint16 *dst = (uint16 *)_surface.getBasePtr(0, y);
		for (int x = 0; x < kCursorSize; ++x) {
			const uint r = src[x] >> 11, g = (src[x] >> 5) & 63, b = src[x] & 31;
			dst[x] = src[x] == key ? key : ((r * scale / 31) << 11) | ((g * scale / 31) << 5) | (b * scale / 31);
		}
	}
	CursorMan.replaceCursor(_surface, kCursorSize / 2, kCursorSize / 2, key);
}

} // End of namespace Hollywood
