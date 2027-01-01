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

#ifndef MM_MM2_VIEWS_LOCATIONS_TEMPLE_H
#define MM_MM2_VIEWS_LOCATIONS_TEMPLE_H

#include "mm/mm2/game/town_services.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Shares the character selection and service screens for temples and guilds.
 */
class Temple : public ServiceDialog {
public:
	uint32 keymaps() const override {
		return _phase == kGreeting ? KBMODE_CONFIRM : _phase == kMember ? KBMODE_PARTY | KBMODE_GATHER : KBMODE_NONE;
	}

	/**
	 * Paint the greeting, service offers or result for the active temple or guild visit.
	 */
	void draw() override;

	/**
	 * Register the shared temple and guild view.
	 */
	Temple() : ServiceDialog("Temple") {}

	/**
	 * Start a guild visit when requested, otherwise offer temple services.
	 */
	bool visit(bool guild);

private:
	/**
	 * Shared temple and guild flow from greeting to the selected member's service result.
	 */
	enum Phase {
		kGreeting, ///< Greet the party and check access.
		kMember,   ///< Choose a service for the current member.
		kResult    ///< Acknowledge the purchase or refusal.
	};
	Phase _phase = kGreeting;  ///< Service selection or response awaiting input.
	uint _selected = 0;        ///< Zero-based party position of the customer.
	bool _guild = false;       ///< Offer guild spells rather than temple services.
	bool _membership = false;  ///< At least one party member belongs to the local guild.
	bool _blessing = false;    ///< A blessing must be shown before returning to the menu.
	bool _refreshName = false; ///< Refresh the name after changing customers.
	Game::TempleOffer _offer;  ///< Spells and prices prepared for the selected customer.
	uint _message = 0;         ///< Index of the service response to display.

	/**
	 * Show membership information or spells for the selected customer. Reject an invalid roster slot.
	 */
	bool drawGuild();

	/**
	 * Show temple offers and gold or the hireling response. Reject an invalid roster slot.
	 */
	bool drawMember();

	/**
	 * Dispatch admission, member changes, gold collection and purchases, refreshing offers after
	 * each result.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Prepare the selected customer's offers and wait for a choice if preparation succeeds.
	 */
	bool selectCustomer();

	/**
	 * Load town prices and messages, checking party membership for a guild visit.
	 */
	bool startDialog() override;

	/**
	 * Update the displayed customer balance with the supplied gold amount.
	 */
	void drawGold(uint32 gold);

	/**
	 * Restore the play regions and select the protection panel after receiving temple blessings.
	 */
	bool leave();

	/**
	 * Present the indexed service response and wait for acknowledgement.
	 */
	bool showMessage(uint index);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
