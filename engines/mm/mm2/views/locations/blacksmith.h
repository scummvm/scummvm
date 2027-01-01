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

#ifndef MM_MM2_VIEWS_LOCATIONS_BLACKSMITH_H
#define MM_MM2_VIEWS_LOCATIONS_BLACKSMITH_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Lets a party member buy, sell or identify equipment.
 */
class Blacksmith : public ServiceDialog {
public:
	uint32 keymaps() const override {
		return _phase == kGreeting ? KBMODE_CONFIRM :
			_phase == kMenu || _phase == kStock ? KBMODE_PARTY | KBMODE_GATHER : KBMODE_NONE;
	}

	/**
	 * Paint the greeting, trade choices, stock, identification or transaction result.
	 */
	void draw() override;

	/**
	 * Register the town equipment shop.
	 */
	Blacksmith() : ServiceDialog("Blacksmith") {}

	/**
	 * Allow the map service to start a shop visit.
	 */
	using ServiceDialog::beginDialog;

private:
	/**
	 * Which shop screen receives the next key, from greeting through item identification.
	 */
	enum Phase {
		kGreeting, ///< Welcome the party.
		kMenu,     ///< Choose a shop service.
		kStock,    ///< Select an item from the current stock.
		kResult,   ///< Acknowledge the transaction outcome.
		kIdentify  ///< Inspect the selected item's properties.
	};
	Phase _phase = kGreeting; ///< Shop operation awaiting the next selection.
	uint _selected = 0;       ///< Zero-based party position of the customer.
	int _saleSlot = -1;       ///< Item awaiting sale completion, or -1 when no sale is pending.
	uint _message = 0;        ///< Result message index for the current transaction.
	uint _identified = 0;     ///< Item index whose properties are being displayed.

	/**
	 * Show the selected customer's details and balance. Reject an invalid roster slot.
	 */
	bool drawMember();

	/**
	 * Paint the shop heading and common gold, party selection and exit commands.
	 */
	void drawPanel();

	/**
	 * Route customer and offer selections, completing a pending sale only after its result is acknowledged.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Load shop text and item records, reset stock and open the town greeting.
	 */
	bool startDialog() override;

	/**
	 * Describe the indexed offer's properties, restrictions and effects. Return false for an
	 * invalid effect.
	 */
	bool drawIdentity(uint itemIndex);

	/**
	 * Display the available shop transactions.
	 */
	void drawMenu();

	/**
	 * List nonempty offers with their attributes and formatted prices.
	 */
	void drawStock();

	/**
	 * Restore the play status area and close the shop after a successful redraw.
	 */
	bool leave();

	/**
	 * Present the requested shop phase and wait for input with monster animation.
	 */
	bool show(Phase phase);

	/**
	 * Select the indexed response and switch to the transaction result display.
	 */
	bool showResult(uint result);

	/**
	 * Process an indexed offer and show the outcome. A refused trade is a displayed result, not a
	 * dialog failure.
	 */
	bool trade(uint itemIndex);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
