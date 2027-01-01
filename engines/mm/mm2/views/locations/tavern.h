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

#ifndef MM_MM2_VIEWS_LOCATIONS_TAVERN_H
#define MM_MM2_VIEWS_LOCATIONS_TAVERN_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Offers food, drinks and news to the party.
 */
class Tavern : public ServiceDialog {
public:
	uint32 keymaps() const override {
		return _phase == kGreeting ? KBMODE_CONFIRM :
			_phase == kMenu || _phase == kDrinks || _phase == kSpecialties ? KBMODE_PARTY | KBMODE_GATHER : KBMODE_NONE;
	}

	/**
	 * Paint the greeting, customer choices or selected pair of message lines.
	 */
	void draw() override;

	/**
	 * Register the town tavern.
	 */
	Tavern() : ServiceDialog("Tavern") {}

	/**
	 * Allow the map service to start a tavern visit.
	 */
	using ServiceDialog::beginDialog;

	/**
	 * Return false because the tavern supplies no input polling deadline.
	 */
	bool nextInputPoll(uint32 &deadline) const override { return false; }

private:
	/**
	 * Menu or message active during a tavern visit.
	 */
	enum Phase {
		kClosed,      ///< No visit in progress.
		kGreeting,    ///< Greet the party.
		kMenu,        ///< Choose a tavern service.
		kDrinks,      ///< Select a drink.
		kSpecialties, ///< Select a local specialty.
		kMessage      ///< Show the reply before returning to the saved menu.
	};
	Phase _phase = kClosed;     ///< Current tavern choice or response.
	Phase _returnMenu = kMenu;  ///< Menu to restore after the message is acknowledged.
	uint _selected = 0;         ///< Zero-based party position of the current customer.
	uint16 _messageAddress = 0; ///< Resident offset of the pair of message pointers.
	byte _messageColumn = 0;    ///< Starting column of both message lines.

	/**
	 * Load the town's message tables, clear drink counters and start the greeting.
	 */
	bool startDialog() override;

	/**
	 * Charge a fit customer for the indexed drink or specialty and display its effect. Refusals
	 * are normal results.
	 */
	bool buyItem(uint index);

	/**
	 * Reset the resident counters for drinks served.
	 */
	void clearDrinks();

	/**
	 * Display the current customer's party number, name and gold.
	 */
	void drawCharacter();

	/**
	 * List the commands or prices for the current tavern menu.
	 */
	void drawChoices();

	/**
	 * Charge the selected customer for a party meal or display the insufficient funds response.
	 */
	bool feedParty();

	/**
	 * Dispatch a key, closing on departure or resuming the animated input wait.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Handle a greeting, message acknowledgement, customer change or purchase without closing the
	 * view directly.
	 */
	bool handleKey(uint16 key);

	/**
	 * Restore play regions and mark the tavern closed only if the redraw succeeds.
	 */
	bool leave();

	/**
	 * Return the mutable roster record of the selected customer.
	 */
	byte *member() const;

	/**
	 * Select an eligible customer by number, retaining drink counters in the specialties menu.
	 */
	void selectMember(uint16 key);

	/**
	 * Request a rumor or tip and show the town-specific reply or payment outcome.
	 */
	bool showNews(bool rumor);

	/**
	 * Remember the menu to resume and display two lines from the given resident address at the
	 * specified column.
	 */
	void showPair(uint16 address, byte column);

	/**
	 * Select a tavern response by its starting line index.
	 */
	void showResult(uint index);

	/**
	 * Deduct the cost and redraw the balance. Return false if the customer cannot pay.
	 */
	bool spendGold(uint32 cost);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
