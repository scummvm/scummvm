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

#ifndef HOLLYWOOD_RUNAWAY_UI_H
#define HOLLYWOOD_RUNAWAY_UI_H

#include "common/array.h"
#include "common/rect.h"
#include "common/ustr.h"
#include "graphics/managed_surface.h"

namespace Hollywood {

class RunawayFont;

class RunawayDialogueChoices {
public:
	void set(const RunawayFont &font, const Common::Array<Common::U32String> &texts, int lineHeight, int width = 1024, int height = 768);
	bool empty() const { return _choices.empty(); }
	int top() const { return _choices.front().rect.top; }
	int choiceAt(Common::Point mouse) const;
	void draw(Graphics::ManagedSurface &screen, const RunawayFont &font, Common::Point mouse, bool pointerEnabled = true) const;

private:
	struct Choice {
		Common::Rect rect;
		Common::Array<Common::U32String> lines;
	};
	Common::Array<Choice> _choices;
	int _lineHeight = 0;
};

Common::U32String formatRunawayActionCaption(const Common::U32String &pattern, const Common::U32String &item, const Common::U32String &target);
void drawRunawayCaption(Graphics::ManagedSurface &screen, const RunawayFont &font, const Common::U32String &text,
	uint16 color, int offset = 0);
void drawRunawaySubtitle(Graphics::ManagedSurface &screen, const RunawayFont &font, const Common::U32String &text,
	uint16 color, int lineHeight);

struct RunawayInventoryGrid {
	uint itemSize, maxColumns;

	Common::Rect itemRect(uint count, uint slot) const;
	int slotAt(uint count, Common::Point mouse) const;
};

class RunawayCursor {
public:
	static Common::Rect tileRect(uint tile);
	void push(const Graphics::ManagedSurface &cursors);
	void invalidate() { _tile = -1; }
	void update(const Graphics::ManagedSurface &cursors, int tile, uint shade = 0);

private:
	Graphics::ManagedSurface _surface;
	int _tile = -1;
	uint _shade = 0;
};

} // End of namespace Hollywood

#endif
