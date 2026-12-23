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

#ifndef MM_MM2_VIEWS_MENU_ROSTER_MENU_H
#define MM_MM2_VIEWS_MENU_ROSTER_MENU_H

#include "common/array.h"
#include "common/events.h"
#include "common/str.h"
#include "graphics/views/view.h"

namespace MM {
namespace MM2 {

class Roster;

namespace Views {

class RosterMenu : public Graphics::Views::UIElement {
public:
	RosterMenu(const Common::String &name) : Graphics::Views::UIElement(name) {}

	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

private:
	Common::Array<Common::Event> _input;
	uint32 _deadline = 0;
	bool _waiting = false;

	bool popEvent(Common::Event &event);

	struct TextLine {
		bool _active = false;
		uint _col = 0;
		uint _row = 0;
		uint _maxLength = 0;
		uint _length = 0;
		Common::Array<byte> _buffer;
		uint _cursorFrame = 0;
		uint32 _cursorNextMillis = 0;
	} _text;

	void drawTextCursor(bool erase);

protected:
	void drawTextLine();

	bool saveRoster(Roster &candidate);

	static byte textColor();

	void clearInput() { _input.clear(); }

	int takeAction();

	int takeKey(bool allowEnter = true);

	int takeKeyInRange(int first, int last);

	bool isWaiting();

	void startWait(uint16 ticks);

	void startTextLine(uint col, uint row, uint maxLength);

	bool stepTextLine(Common::String &result);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
