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

enum PartySpellKind { kUnsupportedPartySpell, kPartyStatusSpell, kPartyMemberSpell, kPartyTravelSpell, kPartyItemSpell };

PartySpellKind partySpellKind(uint16 spellId);

enum PartyCastReply { kApplyPartyCast, kCancelPartyCast, kFailPartyCast, kFailNoCost, kRepeatFailureNoCost };

bool allowsMapTravelSpell(const byte *state);

bool beginPartyCast(byte *state, uint size, byte *member, uint16 spell, bool item, PartySpellKind &kind, uint16 &healing);

bool canActFromSheet(const byte *state, const byte *member, bool casting);

PartyCastReply confirmPartyCast(byte *state, PartySpellKind kind, bool selectingMember, bool cancelled);

void endPartyCast(byte *state, bool item);

bool resolvePartyCastResult(byte *state, PartyCastReply &reply, bool succeeded, bool jump, byte x, byte y);

enum TravelResult { kTravelFailed, kInvalidFacing, kInvalidTile, kJumpPrepared, kChooseDistance, kTravelApplied };

TravelResult castDirectionalSpell(byte *state, uint16 spellId, int &dx, int &dy, byte &jumpX, byte &jumpY);

bool castMapExit(byte *state, uint16 spellId);

bool castPartyTarget(byte *state, uint size, byte *member, byte targetIndex, uint16 spellId, uint16 healing, bool &succeeded);

void flyToRegion(byte *state, byte column, byte row);

void portalToTown(byte *state, byte town);

void travelSquares(byte *state, int dx, int dy, uint distance);

void useTravelBeacon(byte *state, bool set);

enum class InventoryCast { emptySlot, cancelled, failed, applied, invalid };

InventoryCast castInventorySpell(byte *state, byte *member, uint16 spell, int item);

bool awakenSpellParty(byte *resident, uint size);

bool setSpellProtection(byte *resident, uint size, const byte *character, uint characterSize, uint16 spellId);

bool applyCast1Status(byte *resident, uint size, byte *character, uint characterSize,
		uint16 spellId, bool &succeeded);

bool healSpellTarget(byte *resident, uint size, byte target, uint16 amount, bool &healed);

bool rollSpellHealing(byte *resident, uint size, byte levels, uint16 &amount);

bool raiseSpellTarget(byte *resident, uint size, byte target, bool &raised);

bool cureSpellTarget(byte *resident, uint size, byte target, uint16 spellId, bool &cured);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
