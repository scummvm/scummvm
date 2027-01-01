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

#ifndef MM_MM2_VIEWS_MENU_TRANSFER_H
#define MM_MM2_VIEWS_MENU_TRANSFER_H

#include "mm/mm2/data/roster.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/views/menu/roster_menu.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Imports a ScummVM or DOS Might and Magic I roster into the MM2 roster.
 */
class Transfer : public RosterMenu {
public:
	uint32 keymaps() const override {
		return _state == kSaveRoster ? KBMODE_CONFIRM : KBMODE_NONE;
	}

	/**
	 * Register the Might and Magic I roster import screen.
	 */
	Transfer() : RosterMenu("Transfer") {}

	/**
	 * Draw the current transfer image, blink effect and path or confirmation prompt.
	 */
	void draw() override;

	/**
	 * Load the walk frames if needed and restart the transfer animation.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Advance the animation, collect a path or process the import result.
	 */
	bool tick() override;

private:
	/**
	 * Transfer animation and file prompts preceding replacement of the roster.
	 */
	enum State {
		kWalk,      ///< Animate the walk across the transfer screen.
		kBlink,     ///< Flash the transfer image.
		kGrowBlink, ///< Flash the wider image.
		kPath,      ///< Enter an MM1 target name or roster filename.
		kNotFound,  ///< Report an unreadable roster.
		kSaveRoster ///< Confirm replacement with the imported roster.
	};
	Gfx::ImageResource _xfer; ///< Image resource for the character transfer sequence.
	State _state = kWalk;     ///< Path entry, import confirmation or animation stage.
	uint _step = 0;           ///< Progress through the current walk or blink sequence.
	int _x = 0;               ///< Horizontal position in pixels for the next walk step.
	int _imageX = 0;          ///< Horizontal position of the currently displayed frame.
	int _image = -1;          ///< Frame to draw, or a negative value to hide the image.
	int _blinkWidth = 0;      ///< Width in pixels to invert, zero between flashes.
	Roster _candidate;        ///< Working copy of the roster until the player confirms the import.

	/**
	 * Close on empty input or import the chosen file into a candidate roster for confirmation.
	 */
	void finishPath(const Common::String &typed);

	/**
	 * Save the candidate on approval or return to path entry on rejection.
	 */
	void saveKey(int key);

	/**
	 * Start a fresh path entry line below the transfer animation.
	 */
	void showPathPrompt();

	/**
	 * Schedule the next walk or blink frame, opening path entry when the sequence ends.
	 */
	void stepAnimation();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
