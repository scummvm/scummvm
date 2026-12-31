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

#ifndef MM_MM2_GAME_PARTY_SPELLS_H
#define MM_MM2_GAME_PARTY_SPELLS_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Type of target or travel prompt needed to cast a spell outside combat.
 */
enum PartySpellKind {
	kUnsupportedPartySpell, ///< No exploration handler for this spell.
	kPartyStatusSpell,      ///< Update party or world state.
	kPartyMemberSpell,      ///< Choose a party member to affect.
	kPartyTravelSpell,      ///< Resolve a destination or change position.
	kPartyItemSpell         ///< Select an inventory slot.
};

/**
 * Classify a spell ID by the type of target or travel input required outside combat.
 */
PartySpellKind partySpellKind(uint16 spellId);

/**
 * How to finish an exploration cast, including failures that should not consume spell points.
 */
enum PartyCastReply {
	kApplyPartyCast,     ///< Resolve the requested effect.
	kCancelPartyCast,    ///< Cancel before applying the effect.
	kFailPartyCast,      ///< Report a failed attempt.
	kFailNoCost,         ///< Fail without charging the caster.
	kRepeatFailureNoCost ///< Repeat the failure response without charging the caster.
};

/**
 * Test the map restriction bit governing travel magic.
 */
bool allowsMapTravelSpell(const byte *state);

/**
 * Record the caster offset and item source, classify the spell and prepare any healing roll. A
 * true result can still report an unsupported spell kind.
 */
bool beginPartyCast(byte *state, uint size, byte *member, uint16 spell, bool item, PartySpellKind &kind, uint16 &healing);

/**
 * Reject sheet actions during combat. For casting check spell training and incapacitation; for
 * other actions apply the curse and terminal condition rules.
 */
bool canActFromSheet(const byte *state, const byte *member, bool casting);

/**
 * Decide whether to proceed, cancel or show a failure based on target selection and the tile's
 * magic restriction. Update the action flag and clear cancelled member spell costs.
 */
PartyCastReply confirmPartyCast(byte *state, PartySpellKind kind, bool selectingMember, bool cancelled);

/**
 * Clear the casting flag and reset the item source or regular spell action flag as appropriate.
 */
void endPartyCast(byte *state, bool item);

/**
 * Convert no-cost failures into ordinary failures and clear their charges. Return false for
 * the repeat failure; otherwise record success and commit any prepared jump.
 */
bool resolvePartyCastResult(byte *state, PartyCastReply &reply, bool succeeded, bool jump, byte x, byte y);

/**
 * Whether travel has occurred, needs another selection or was blocked.
 */
enum TravelResult {
	kTravelFailed,   ///< Travel did not succeed.
	kInvalidFacing,  ///< The facing cannot be used for this spell.
	kInvalidTile,    ///< The selected cell is unsuitable.
	kJumpPrepared,   ///< Keep the destination until the jump is confirmed.
	kChooseDistance, ///< Prompt for the number of squares to travel.
	kTravelApplied   ///< The party position has been updated.
};

/**
 * Derive movement from facing. Apply Etherealize immediately, prepare a two-cell Jump
 * destination or request a distance, distinguishing invalid input from blocked travel.
 */
TravelResult castDirectionalSpell(byte *state, uint16 spellId, int &dx, int &dy, byte &jumpX, byte &jumpY);

/**
 * Set the destination for Surface or a calendar-dependent Nature's Gate. Return false if there
 * is no applicable exit.
 */
bool castMapExit(byte *state, uint16 spellId);

/**
 * Apply a member-targeted spell to a party position, using the prepared healing amount where
 * applicable. Report spell success separately from processing failure.
 */
bool castPartyTarget(byte *state, uint size, byte *member, byte targetIndex, uint16 spellId, uint16 healing, bool &succeeded);

/**
 * Look up the flight destination by column and row and select its default entry point.
 */
void flyToRegion(byte *state, byte column, byte row);

/**
 * Set the destination map, request its default entry cell and signal a scene change.
 */
void portalToTown(byte *state, byte town);

/**
 * Move the requested number of steps along the supplied vector, wrapping within the 16 by 16
 * map and requesting a view refresh.
 */
void travelSquares(byte *state, int dx, int dy, uint distance);

/**
 * Save the current map and packed position when set is true, otherwise recall the party to the
 * stored beacon.
 */
void useTravelBeacon(byte *state, bool set);

/**
 * Outcome of casting on an inventory slot, distinguishing cancellation from an empty slot.
 */
enum class InventoryCast {
	emptySlot, ///< The chosen slot contains no item.
	cancelled, ///< The player backed out of the selection.
	failed,    ///< The spell did not change the item.
	applied,   ///< The spell changed the item.
	invalid    ///< Invalid inventory or spell data.
};

/**
 * Resolve a backpack spell for a zero-based slot or -1 for cancellation. Distinguish invalid
 * or empty slots from a failed effect.
 */
InventoryCast castInventorySpell(byte *state, byte *member, uint16 spell, int item);

/**
 * Clear sleep on eligible party members, rejecting invalid party data.
 */
bool awakenSpellParty(byte *resident, uint size);

/**
 * Set magic or elemental protection from the caster's current level plus ten or twenty
 * respectively and signal a play state change.
 */
bool setSpellProtection(byte *resident, uint size, const byte *character, uint characterSize, uint16 spellId);

/**
 * Apply a party status or resource spell and update its display flags. Distinguish a valid
 * spell with no effect from an unsupported spell or invalid record.
 */
bool applyCast1Status(byte *resident, uint size, byte *character, uint characterSize,
		uint16 spellId, bool &succeeded);

/**
 * Restore hit points up to the current maximum for a nonterminal target. Report eligibility in
 * healed and refresh the sheet for self-healing.
 */
bool healSpellTarget(byte *resident, uint size, byte target, uint16 amount, bool &healed);

/**
 * Sum one roll from one to ten per level and store the resulting random seed.
 */
bool rollSpellHealing(byte *resident, uint size, byte levels, uint16 &amount);

/**
 * Attempt to raise a dead member, aging both caster and target. A roll of ten eradicates the
 * target; higher rolls revive with one hit point. Check raised for success.
 */
bool raiseSpellTarget(byte *resident, uint size, byte target, bool &raised);

/**
 * Apply the specified cure to a valid party member. Stone to Flesh requires petrification;
 * other cures reject terminal conditions through the cured output.
 */
bool cureSpellTarget(byte *resident, uint size, byte target, uint16 spellId, bool &cured);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
