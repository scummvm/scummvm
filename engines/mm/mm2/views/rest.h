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

#ifndef MM_MM2_VIEWS_REST_H
#define MM_MM2_VIEWS_REST_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Asks the party to rest and follows interruptions back into play.
 */
class Rest : public ServiceDialog {
public:
	uint32 keymaps() const override { return KBMODE_CONFIRM; }

	/**
	 * Show the rest question or danger warning unless a child encounter is active.
	 */
	void draw() override;

	/**
	 * Register the rest confirmation view.
	 */
	Rest() : ServiceDialog("Rest") {}

	/**
	 * Check for a full resident buffer before starting the rest dialog.
	 */
	bool run();

private:
	bool _allowed = false;     ///< Whether the party may rest here.
	bool _inEncounter = false; ///< An encounter interrupted rest and has not returned control yet.

	/**
	 * Complete a confirmed rest and wait for any resulting encounter before closing.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Test whether resting is safe and close after the warning if it is not.
	 */
	bool startDialog() override;

	/**
	 * Wait for a plain key outdoors or use the indoor scene wait.
	 */
	bool waitAnswer();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
