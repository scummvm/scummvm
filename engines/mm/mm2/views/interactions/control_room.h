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

#ifndef MM_MM2_VIEWS_INTERACTIONS_CONTROL_ROOM_H
#define MM_MM2_VIEWS_INTERACTIONS_CONTROL_ROOM_H

#include "mm/mm2/gfx/images.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Runs the final cipher challenge and returns its outcome to the tile prompt.
 */
class ControlRoom : public ServiceDialog {
public:
	uint32 keymaps() const override {
		return _phase == kPassword || _phase == kCode ? KBMODE_TEXT : KBMODE_NONE;
	}

	/**
	 * Draw the guard sequence, password exchange, timed cipher or current ending image.
	 */
	void draw() override;

	/**
	 * Register the Control Room endgame sequence.
	 */
	ControlRoom() : ServiceDialog("ControlRoom") {}

	/**
	 * Expose the entry point used by the Control Room map service.
	 */
	using ServiceDialog::beginDialog;

private:
	/**
	 * Progress from the entrance guards through password entry, the cipher and the ending.
	 */
	enum Phase {
		kEntrance, ///< Present the entrance to the Control Room.
		kBattle,   ///< Wait for the guard battle to end.
		kArrive,   ///< Continue after entering the room.
		kPassword, ///< Edit the guard password.
		kAccepted, ///< Continue after a correct password.
		kOverride, ///< Present the override sequence.
		kCode,     ///< Collect the timed cipher response.
		kEnding,   ///< Advance the ending animation and score.
		kRejected  ///< Handle the rejected response.
	};
	Phase _phase = kEntrance;  ///< Step of the cipher challenge or ending sequence.
	Gfx::ImageResource _image; ///< Pictures for the Control Room sequence.
	byte _answer[11] = {};     ///< Typed cipher response with room for a terminator.
	uint32 _score = 0;         ///< Final score returned by the ending rules.
	uint32 _timeLeft = 0;      ///< Cipher time remaining in milliseconds.
	byte _cursor = ' ';        ///< Glyph displayed at the answer insertion point.
	uint _length = 0;          ///< Number of answer bytes entered.
	uint _frame = 0;           ///< Ending animation frame, 0 to 11.

	/**
	 * Refresh the countdown, typed answer and animated cursor.
	 */
	void drawCipher();

	/**
	 * Draw the ending text and awarded score on the score page.
	 */
	void drawScore();

	/**
	 * Shuffle the cipher, reset the answer and start polling the resident countdown.
	 */
	bool beginCipher();

	/**
	 * Evaluate the guard's reply and time the acceptance or rejection message. Reject invalid
	 * reply data.
	 */
	bool checkPassword();

	/**
	 * Advance from the guard encounter through the cipher, synchronizing the roster when the
	 * ending is dismissed.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Release the ending artwork and close the dialog.
	 */
	bool leave();

	/**
	 * Advance the cipher clock and edit the answer, handling retries, timeout and successful completion.
	 */
	bool pollCipher();

	/**
	 * Present the current ending frame for 75 timer ticks. Return false if it is missing.
	 */
	bool showFrame();

	/**
	 * Award and display the ending score, then start the animation at frame zero.
	 */
	bool showScore();

	/**
	 * Show the entrance before starting the guard encounter.
	 */
	bool startDialog() override;

	/**
	 * Load the Control Room messages and ending frames after the encounter and start the arrival delay.
	 */
	bool visit(ScriptServices &services);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
