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


#ifndef MM_MM2_VIEWS_MENU_MENU_VIEW_H
#define MM_MM2_VIEWS_MENU_MENU_VIEW_H

#include "common/array.h"
#include "common/events.h"
#include "common/str.h"
#include "graphics/views/view.h"

namespace MM {
namespace MM2 {
namespace Views {

class MenuView : public Graphics::Views::UIElement {
private:
	Common::Array<Common::Event> _input;
	bool _blocking = false;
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
	static byte textColor();

	void clearInput() { _input.clear(); }
	int takeKey(bool allowEnter = true);
	int takeKeyInRange(int first, int last);
	int takeAction();

	void startWait(uint16 ticks);
	bool isWaiting();

	void startTextLine(uint col, uint row, uint maxLength);
	bool isTextLineActive() const { return _text._active; }
	bool stepTextLine(Common::String &result);

	void runBlocking(bool active) { _blocking = active; }
	bool isBlocking() const { return _blocking; }

public:
	MenuView(const Common::String &name) : Graphics::Views::UIElement(name) {}

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;
	bool tick() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
