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

#ifndef MM_MM2_VIEWS_PARTY_SHEET_H
#define MM_MM2_VIEWS_PARTY_SHEET_H

#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Displays one party member and collects inventory, trading and spell commands.
 */
class PartySheet : public ServiceDialog {
public:
	uint32 keymaps() const override;

	/**
	 * Render the quick list, member record or current inventory, trade or casting prompt.
	 */
	void draw() override;

	/**
	 * Register the in-game character sheet.
	 */
	PartySheet() : ServiceDialog("PartySheet") {}

	/**
	 * Start the sheet using the opening key to select a member or the quick list.
	 */
	bool open(uint16 key);

private:
	uint16 _initialKey = 0;      ///< Command that opened the sheet.
	byte _spellError = 0;        ///< Failure code for the spell error display.
	bool _refreshDetail = false; ///< Redraw the selected member's details when returning to the sheet.
	Common::String _message;     ///< Formatted response to the last character command.

	/**
	 * Which character command or follow-up prompt consumes the next key.
	 */
	enum Phase {
		kQuick,       ///< Wait for a member number at quick reference.
		kMember,      ///< Accept a command for the displayed member.
		kBook,        ///< Inspect known spells.
		kItem,        ///< Choose an inventory slot for the current command.
		kPool,        ///< Select supplies to gather or share.
		kTradeType,   ///< Choose gold, gems, food or an item.
		kTradeMember, ///< Choose the recipient.
		kTradeItem,   ///< Choose which item to give.
		kTradeAmount, ///< Enter the quantity to transfer.
		kMessage,     ///< Acknowledge feedback from the last command.
		kLevel,       ///< Choose spell level.
		kSpell,       ///< Choose a spell within the level.
		kConfirm,     ///< Confirm a cast without a target choice.
		kSpellItem,   ///< Choose the item to enchant or change.
		kSpellMember, ///< Choose the recipient of a spell.
		kSpellResult, ///< Resolve the reply and settle casting costs.
		kCastError,   ///< Dismiss the spell error.
		kMap,         ///< Return from the map opened by Location.
		kCharges,     ///< Show item charges for Detect Magic.
		kBeacon,      ///< Choose an operation for Lloyd's Beacon.
		kTown,        ///< Select a Town Portal destination.
		kFlight,      ///< Choose the region letter for Fly.
		kFlightRow,   ///< Choose the row within the selected region.
		kDistance     ///< Choose how many squares to travel.
	};
	Phase _phase = kQuick;                                          ///< Prompt that consumes the next key or completed operation.
	byte _savedMap = 0;                                             ///< Map at sheet entry, used to detect travel before closing.
	byte _savedX = 0;                                               ///< Party column at sheet entry.
	byte _savedY = 0;                                               ///< Party row at sheet entry.
	uint16 _count = 0;                                              ///< Number of party positions available for selection, 1 to 8.
	uint16 _slot = 0;                                               ///< Roster slot of the displayed character, 0 to 47.
	uint16 _partyIndex = 0;                                         ///< Zero-based party position of the displayed character.
	uint16 _tradeSlot = 0;                                          ///< Roster slot of the receiving party member.
	byte _command = 0;                                              ///< Character command key retained across follow-up prompts.
	byte _tradeType = 0;                                            ///< Digit key selecting gold, gems, food or an item.
	bool _cursed = false;                                           ///< The attempted equipment change involved a cursed item.
	Gfx::TextWindowState _edit;                                     ///< Numeric input window used for the trade amount.
	byte _castMap = 0;                                              ///< Map before the current cast, used to finish spell travel.
	byte _castX = 0;                                                ///< Party column before the cast.
	byte _castY = 0;                                                ///< Party row before the cast.
	byte _level = 0;                                                ///< Selected spell level.
	byte _letter = 0;                                               ///< Region letter entered before the row for Fly.
	uint16 _spell = 0;                                              ///< Spell ID selected from a book or supplied by an item.
	uint16 _healing = 0;                                            ///< Hit points rolled for the selected healing spell.
	byte _targetMember = 0;                                         ///< Zero-based party position receiving the spell.
	byte _jumpX = 0;                                                ///< Destination column held until the jump is resolved.
	byte _jumpY = 0;                                                ///< Destination row held until the jump is resolved.
	int _dx = 0;                                                    ///< Horizontal displacement in map squares.
	int _dy = 0;                                                    ///< Vertical displacement in map squares.
	Game::PartySpellKind _spellKind = Game::kUnsupportedPartySpell; ///< Determines which spell prompts and rules apply.
	bool _accepted = false;                                         ///< The cast was accepted for resolution, even if its effect fails.
	bool _itemCast = false;                                         ///< An item supplied the spell instead of the spell book.
	bool _jump = false;                                             ///< A jump destination is ready to apply.
	bool _success = false;                                          ///< Whether the spell effect succeeded.
	Game::PartyCastReply _reply = Game::kApplyPartyCast;            ///< Response to use when resolving the party cast.

	/**
	 * Apply the prepared spell or request its remaining travel, map or target interaction.
	 */
	bool applySpell();

	/**
	 * Remember the cast origin and prepare the supplied item spell, or ask for a level when passed 0xffff.
	 */
	bool beginCast(uint16 itemSpell);

	/**
	 * Advance the spell prompt, including target selection, travel parameters and acknowledgement
	 * of results.
	 */
	bool castInput(uint16 key);

	/**
	 * Resolve a backpack spell by letter. Retry empty slots and settle costs on cancellation.
	 */
	bool castOnItem(uint16 itemKey);

	/**
	 * Validate the worn or backpack slot and dispatch the pending discard, use or equipment change.
	 */
	bool changeItem(uint16 key);

	/**
	 * Select a member or start a permitted sheet command, respecting combat restrictions.
	 */
	bool chooseAction(uint16 key);

	/**
	 * Resolve confirmation or a party target and dispatch cancellation, failure or spell application.
	 */
	bool confirmSpell(uint16 key);

	/**
	 * Paint the active casting question, error or result.
	 */
	void drawCast();

	/**
	 * Complete travel for an accepted non-item cast, then resume the member or leave on a play exit.
	 */
	bool finishCast();

	/**
	 * Route a key to the active sheet step and return from transient messages or the spell book.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Finish travel relative to the opening position and restore the appropriate play panels
	 * before closing.
	 */
	bool leave();

	/**
	 * Show a short timed message, optionally enclosing the label in asterisks.
	 */
	bool message(const char *label, bool decorated);

	/**
	 * Settle the prepared spell using its item or caster payment rules before finishing the cast.
	 */
	bool paySpellCosts();

	/**
	 * Gather or share the selected supply, rejecting choices unavailable to the current member.
	 */
	bool pool(uint16 key);

	/**
	 * Check spell and location restrictions and start the required target or confirmation step.
	 */
	bool prepareCast(uint16 spellId);

	/**
	 * Open a valid numbered member, leave on Escape or wait for selection in the quick list.
	 */
	bool selectMember(uint16 key);

	/**
	 * Present the current member using the resident sheet refresh flag and await a command.
	 */
	bool showMember();

	/**
	 * Begin trade by asking which resource or item to transfer.
	 */
	bool showTrade();

	/**
	 * Remember the outcome and show the timed spell response, playing a sound on failure.
	 */
	bool spellMessage(bool success);

	/**
	 * Validate party size, save the opening map and coordinates and process the initial key.
	 */
	bool startDialog() override;

	/**
	 * Collect the recipient and amount or backpack slot and attempt the transfer, reporting a full pack.
	 */
	bool trade(uint16 key);

	/**
	 * Activate a worn or carried item and start its spell or report its charge or power outcome.
	 */
	bool useItem(uint16 key);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
