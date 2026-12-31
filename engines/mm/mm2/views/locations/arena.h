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

#ifndef MM_MM2_VIEWS_LOCATIONS_ARENA_H
#define MM_MM2_VIEWS_LOCATIONS_ARENA_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Handles arena admission and the choices leading to a fight.
 */
class Arena : public ServiceDialog {
public:
	/**
	 * Display ticket acceptance, refusal or the winner's reward when a notice is pending.
	 */
	void draw() override;

	/**
	 * Register the ticketed arena encounter.
	 */
	Arena() : ServiceDialog("Arena") {}

	/**
	 * Expose the service entry point for an arena visit.
	 */
	using ServiceDialog::beginDialog;

private:
	/**
	 * Whether the arena is waiting for combat to finish or for the player to dismiss a message.
	 */
	enum Phase {
		kBattle, ///< Resume when the arena encounter ends.
		kMessage ///< Wait for acknowledgement of the current notice.
	};
	Phase _phase = kMessage; ///< Admission or battle step to resume after input.

	/**
	 * Admission and victory messages drawn by the arena.
	 */
	enum Notice {
		kNoTicket, ///< Admission requires a ticket.
		kAccepted, ///< Ticket accepted; the battle can begin.
		kWinner,   ///< Show the prize earned for winning.
		kNone      ///< No admission or result message.
	};
	Notice _notice = kNone; ///< Ticket or victory message currently on screen.
	uint32 _reward = 0;     ///< Gold awarded for winning the arena battle.
	byte _ticket = 0;       ///< Item ID of the accepted ticket used to settle the battle.

	/**
	 * Settle the completed encounter against the ticket and present any winnings.
	 */
	bool finishBattle();

	/**
	 * Resume after combat or restore the play regions after acknowledging the result.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Apply the arena cell departure rules and close the service.
	 */
	bool leave();

	/**
	 * Wait for acknowledgement unless a pending play exit requires immediate departure.
	 */
	bool showResult();

	/**
	 * Check for and take a ticket, starting a child encounter only on admission.
	 */
	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
