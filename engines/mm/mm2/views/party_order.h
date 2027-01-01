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

#ifndef MM_MM2_VIEWS_PARTY_ORDER_H
#define MM_MM2_VIEWS_PARTY_ORDER_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Dismiss a hireling or exchange two party members, optionally during combat.
 */
class PartyOrder : public ServiceDialog {
public:
	uint32 keymaps() const override { return KBMODE_PARTY; }

	/**
	 * Register the party dismissal and exchange prompts.
	 */
	PartyOrder() : ServiceDialog("PartyOrder") {}

	/**
	 * Ask which party member to dismiss.
	 */
	bool dismiss();

	/**
	 * Paint the dismissal question or the exchange window with the first choice when available.
	 */
	void draw() override;

	/**
	 * Return whether both positions were supplied, even if they are the same.
	 */
	bool exchanged() const { return _first != 0x1b && _second != 0x1b; }

	/**
	 * Return the first zero-based position or Escape if not chosen.
	 */
	byte first() const { return _first; }

	/**
	 * Begin an exchange with a fixed combat position, or pass 0xff to ask for both positions
	 * outside combat.
	 */
	bool reorder(byte first = 0xff);

	/**
	 * Return the second zero-based position or Escape if not chosen.
	 */
	byte second() const { return _second; }

private:
	/**
	 * Which member to select for dismissal or for one side of an exchange.
	 */
	enum Phase {
		kDismiss, ///< Select a hireling to remove.
		kFirst,   ///< Pick the first party position.
		kSecond   ///< Pick the position to exchange with the first.
	};
	Phase _phase = kFirst;  ///< Selection currently requested.
	byte _first = 0;        ///< Source slot, or Escape if no selection was made.
	byte _second = 0;       ///< Destination slot, or Escape if cancelled.
	byte _last = 0;         ///< Highest accepted party digit.
	uint16 _window = 0;     ///< Exchange window whose background is restored on close.
	bool _inCombat = false; ///< Combat supplies the source slot and performs the exchange.

	/**
	 * Validate the choice and dismiss or exchange members, leaving combat exchanges to the caller.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Set the upper party key and start the appropriate centered or window cursor.
	 */
	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
