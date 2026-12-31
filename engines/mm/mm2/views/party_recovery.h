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

#ifndef MM_MM2_VIEWS_PARTY_RECOVERY_H
#define MM_MM2_VIEWS_PARTY_RECOVERY_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Handles the return from a lost-party sequence.
 */
class PartyRecovery : public ServiceDialog {
public:
	/**
	 * Draw the lost-party notice or death text, leaving the inn to draw its own screen.
	 */
	void draw() override;

	/**
	 * Register the lost-party and death recovery view.
	 */
	PartyRecovery() : ServiceDialog("PartyRecovery") {}

	/**
	 * Start the death sequence leading to inn selection.
	 */
	bool died();

	/**
	 * Return whether recovery follows death, including the subsequent inn visit.
	 */
	bool isDeath() const { return _phase != kLost; }

	/**
	 * Start the lost-party acknowledgement.
	 */
	bool lost();

private:
	/**
	 * Progress from party loss through the death sequence to the inn.
	 */
	enum Phase {
		kLost,  ///< Show that the party was lost.
		kDeath, ///< Advance the death sequence.
		kInn    ///< Return to party selection at the inn.
	};
	Phase _phase = kLost; ///< Step of the party loss sequence awaiting input.

	/**
	 * Finish lost-party recovery or open the inn on Enter after death and process its selection on return.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Wait for a key immediately when lost or after the death sound has finished.
	 */
	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
