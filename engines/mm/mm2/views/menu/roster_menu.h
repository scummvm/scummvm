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
#include "mm/mm2/metaengine.h"

namespace MM {
namespace MM2 {

class Roster;

namespace Views {

/**
 * Shares roster presentation and text entry between the character management screens.
 */
class RosterMenu : public Graphics::Views::UIElement {
public:
	/** Keep names and import paths independent of configured shortcuts. */
	bool editingText() const { return _text._active; }

	/** Additional actions available on the current roster screen. */
	virtual uint32 keymaps() const { return KBMODE_NONE; }

	/**
	 * Register a named roster screen with its own input queue.
	 */
	RosterMenu(const Common::String &name) : Graphics::Views::UIElement(name) {}

	/**
	 * Append a mapped action to the menu queue.
	 */
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	/**
	 * Queue a raw key in arrival order with mapped actions.
	 */
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

private:
	Common::Array<Common::Event> _input; ///< Pending roster menu events in arrival order.
	uint32 _deadline = 0;                ///< Time in milliseconds when the menu wait expires.
	bool _waiting = false;               ///< A timed wait is active.

	/**
	 * Remove the oldest event and report its consumption to the engine. Return false for an empty queue.
	 */
	bool popEvent(Common::Event &event);

	/**
	 * A line being edited in the roster menu.
	 */
	struct TextLine {
		bool _active = false;         ///< The menu is accepting text.
		uint _col = 0;                ///< Starting column in cells.
		uint _row = 0;                ///< Screen row in cells.
		uint _maxLength = 0;          ///< Maximum number of input bytes.
		uint _length = 0;             ///< Bytes entered so far.
		Common::Array<byte> _buffer;  ///< Storage for the edited text.
		uint _cursorFrame = 0;        ///< Current cursor animation frame.
		uint32 _cursorNextMillis = 0; ///< Deadline in milliseconds for the next cursor frame.
	} _text; ///< Line editor state retained across menu ticks.

	/**
	 * Paint the current cursor glyph at the end of the edited line.
	 */
	void drawTextCursor(bool erase);

protected:
	/**
	 * Redraw the text entry buffer and its cursor.
	 */
	void drawTextLine();

	/**
	 * Write the candidate roster and install it only if the write succeeds.
	 */
	bool saveRoster(Roster &candidate);

	/**
	 * Return the roster foreground color for CGA or EGA.
	 */
	static byte textColor();

	/**
	 * Discard events still queued by the previous menu step.
	 */
	void clearInput() { _input.clear(); }

	/**
	 * Skip raw keys and return the next mapped action or KEYBIND_NONE.
	 */
	int takeAction();

	/**
	 * Translate queued input to a menu key. The inn distinguishes Enter from Ctrl+M.
	 * Return a negative value when exhausted.
	 */
	int takeKey(int enterKey = Common::KEYCODE_RETURN);

	/**
	 * Discard keys outside the inclusive bounds except Escape. Return a negative value if none remain.
	 */
	int takeKeyInRange(int first, int last);

	/**
	 * Expire a completed delay and report whether input is still deferred.
	 */
	bool isWaiting();

	/**
	 * Set the next menu deadline in game timer ticks.
	 */
	void startWait(uint16 ticks);

	/**
	 * Disable action bindings and initialize a bounded line editor at the given cell.
	 */
	void startTextLine(uint col, uint row, uint maxLength);

	/**
	 * Update text and cursor until Enter or Escape restores menu bindings. Return true on
	 * completion, with an empty result for Escape.
	 */
	bool stepTextLine(Common::String &result);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
