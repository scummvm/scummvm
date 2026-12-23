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

#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static const int16 kGateDays[] = {20, 40, 60, 80, 93, 94, 100, 120, 130, 140, 150, 181, 255};
static const byte kGateMaps[] = {11, 14, 33, 9, 37, 8, 37, 6, 14, 39, 8, 11, 11, 0};
static const byte kGatePositions[] = {181, 97, 116, 44, 85, 101, 85, 212, 15, 115, 236, 55, 184, 84};
static const byte kFlightMaps[] = {5, 9, 12, 15, 6, 10, 13, 16, 7, 11, 14, 38, 8, 34, 36, 39, 33, 35, 37, 40};

bool allowsMapTravelSpell(const byte *state) {
	return !(state[Data::kMapSpellRestrictions] & 0x40);
}

bool beginPartyCast(byte *state, uint size, byte *member, uint16 spell, bool item, PartySpellKind &kind, uint16 &healing) {
	kind = partySpellKind(spell);
	state[Data::kCastingSpell] = 1;
	WRITE_LE_UINT16(state + Data::kCurrentSpellCasterOffset, (uint16)(member - state));
	if (item)
		state[Data::kCastingFromItem] = 1;
	if (kind == kUnsupportedPartySpell || kind == kPartyItemSpell)
		return true;
	healing = spell == kFirstAid ? 8 : 15;
	if (spell == kPowerCure && !rollSpellHealing(state, size, member[Data::kCurrentLevel], healing))
		return false;
	if (kind == kPartyMemberSpell)
		state[Data::kSpellActed] = 0;
	return true;
}

bool canActFromSheet(const byte *state, const byte *member, bool casting) {
	if (state[Data::kPanelMode] == Data::kCombatPanel)
		return false;
	const byte condition = member[Data::kCondition];
	if (!casting)
		return condition >= Data::kTerminalCondition || !(condition & Data::kCursed);
	return member[Data::kBaseSpellLevel] && condition < Data::kTerminalCondition &&
			!(condition & (Data::kAsleep | Data::kParalyzed | Data::kUnconscious));
}

PartyCastReply confirmPartyCast(byte *state, PartySpellKind kind, bool selectingMember, bool cancelled) {
	if (!selectingMember && !state[Data::kCastingFromItem])
		state[Data::kSpellActed] = !cancelled;
	if (cancelled) {
		if (kind == kPartyMemberSpell)
			clearSpellCosts(state);
		return kCancelPartyCast;
	}

	const bool blocked = (state[Data::kCurrentCellFlags] & 2) != 0;
	if (!selectingMember && blocked) {
		if (kind == kPartyMemberSpell)
			return state[Data::kSpellActed] ? kRepeatFailureNoCost : kFailNoCost;
		return kFailPartyCast;
	}
	if (kind == kPartyMemberSpell) {
		state[Data::kSpellActed] = 1;
		if (blocked)
			return kFailPartyCast;
	}
	return kApplyPartyCast;
}

void endPartyCast(byte *state, bool item) {
	state[Data::kCastingSpell] = 0;
	state[item ? Data::kCastingFromItem : Data::kSpellActed] = 0;
}

bool resolvePartyCastResult(byte *state, PartyCastReply &reply, bool succeeded, bool jump, byte x, byte y) {
	if (reply == kFailNoCost || reply == kRepeatFailureNoCost) {
		clearSpellCosts(state);
		const bool repeat = reply == kRepeatFailureNoCost;
		reply = kFailPartyCast;
		if (repeat)
			return false;
	}
	if (succeeded)
		state[Data::kSpellActed] = 1;
	if (jump) {
		state[Data::kPlayX] = x;
		state[Data::kPlayY] = y;
	}
	return true;
}

PartySpellKind partySpellKind(uint16 spellId) {
	switch (spellId) {
	case Game::kSorcererAwaken:
	case Game::kDetectMagic:
	case Game::kSorcererLight:
	case Game::kLocation:
	case Game::kEagleEye:
	case Game::kLevitate:
	case Game::kProtectionFromMagic:
	case Game::kWizardEye:
	case Game::kGuardDog:
	case Game::kShelter:
	case Game::kClericAwaken:
	case Game::kClericLight:
	case Game::kProtectionFromElements:
	case Game::kCreateFood:
	case Game::kLastingLight:
	case Game::kWalkOnWater:
	case Game::kAirTransmutation:
	case Game::kEarthTransmutation:
	case Game::kWaterTransmutation:
	case Game::kFireTransmutation:
		return kPartyStatusSpell;
	case Game::kFirstAid:
	case Game::kPowerCure:
	case Game::kCureWounds:
	case Game::kCurePoison:
	case Game::kCureDisease:
	case Game::kRestoreAlignment:
	case Game::kRemoveCondition:
	case Game::kRejuvenate:
	case Game::kStoneToFlesh:
	case Game::kRaiseDead:
	case Game::kResurrection:
		return kPartyMemberSpell;
	case Game::kRechargeItem:
	case Game::kDuplication:
	case Game::kEnchantItem:
	case Game::kUncurseItem:
		return kPartyItemSpell;
	case Game::kJump:
	case Game::kLloydsBeacon:
	case Game::kFly:
	case Game::kTeleport:
	case Game::kEtherealize:
	case Game::kNaturesGate:
	case Game::kSurface:
	case Game::kTownPortal:
		return kPartyTravelSpell;
	default:
		return kUnsupportedPartySpell;
	}
}

TravelResult castDirectionalSpell(byte *state, uint16 spellId, int &dx, int &dy, byte &jumpX, byte &jumpY) {
	dx = dy = 0;
	switch (state[Data::kPlayFacing]) {
	case 'N':
		dy = 1;
		break;
	case 'S':
		dy = -1;
		break;
	case 'E':
		dx = 1;
		break;
	case 'W':
		dx = -1;
		break;
	default:
		return kInvalidFacing;
	}
	if (spellId == Game::kEtherealize) {
		if (!(state[Data::kMapSpellRestrictions] & 0x20)) {
			state[Data::kPlayX] = (byte)((state[Data::kPlayX] + dx) & 15);
			state[Data::kPlayY] = (byte)((state[Data::kPlayY] + dy) & 15);
			state[Data::kPlayExitState] = 1;
			state[Data::kViewRefreshMode] = 0;
			return kTravelApplied;
		}
	} else if (spellId == Game::kJump) {
		const uint cell = state[Data::kPlayX] + state[Data::kPlayY] * 16;
		if (cell >= 256)
			return kInvalidTile;
		if (state[Data::kOutdoors] != 1 && !(state[Data::kFacingWallMask] & state[Data::kMapWalls + cell]) &&
				!(state[Data::kCurrentCellFlags] & state[Data::kFacingWallMask] & 0x55)) {
			const byte middleX = (byte)((state[Data::kPlayX] + dx) & 15), middleY = (byte)((state[Data::kPlayY] + dy) & 15);
			const uint middle = middleX + middleY * 16;
			if (!(state[Data::kFacingWallMask] & state[Data::kMapWalls + middle]) && !(state[Data::kMapTileFlags + middle] & state[Data::kFacingWallMask] & 0x55)) {
				jumpX = (byte)((middleX + dx) & 15);
				jumpY = (byte)((middleY + dy) & 15);
				state[Data::kViewRefreshMode] = 1;
				state[Data::kPlayExitState] = 1;
				return kJumpPrepared;
			}
		}
	} else if (!(state[Data::kMapSpellRestrictions] & 0x10)) {
		return kChooseDistance;
	}
	return kTravelFailed;
}

bool castMapExit(byte *state, uint16 spellId) {
	if (spellId == Game::kSurface) {
		if (state[Data::kSurfaceExitPosition]) {
			state[Data::kPlayX] = state[Data::kSurfaceExitPosition] & 15;
			state[Data::kPlayY] = state[Data::kSurfaceExitPosition] >> 4;
			state[Data::kCurrentMapId] = state[Data::kSurfaceExitMapId];
			state[Data::kViewRefreshMode] = 1;
			state[Data::kPlayExitState] = 1;
			return true;
		}
	} else if (spellId == Game::kNaturesGate) {
		if (READ_LE_INT16(state + Data::kCalendarIndex) == 9) {
			const uint16 day = READ_LE_UINT16(state + Data::kCalendarDays + 9 * 2);
			uint destination = 12;
			if (day & 1) {
				destination = 0;
				while (destination < 13 && (int16)day >= kGateDays[destination])
					++destination;
			}
			if ((int16)day > 149) {
				WRITE_LE_UINT16(state + Data::kCalendarIndex, 8);
				destination = 11;
			}
			state[Data::kCurrentMapId] = kGateMaps[destination];
			state[Data::kPlayX] = kGatePositions[destination] & 15;
			state[Data::kPlayY] = kGatePositions[destination] >> 4;
			state[Data::kDirtyRegions] = Data::kRedrawStatus;
			state[Data::kPlayExitState] = 1;
			return true;
		}
	}
	return false;
}

bool castPartyTarget(byte *state, uint size, byte *member, byte targetIndex, uint16 spellId, uint16 healing, bool &succeeded) {
	succeeded = false;
	const uint16 targetSlot = READ_LE_UINT16(state + Data::kPartyRosterIndices + targetIndex * 2);
	if (targetSlot >= 48)
		return false;
	byte *target = state + Data::kRoster + targetSlot * Data::kCharacterRecordSize;
	if (spellId == Game::kFirstAid || spellId == Game::kPowerCure || spellId == Game::kCureWounds) {
		if (!Game::healSpellTarget(state, size, targetIndex, healing, succeeded))
			return false;
	} else if (spellId == Game::kCurePoison || spellId == Game::kCureDisease || spellId == Game::kRemoveCondition ||
		spellId == Game::kStoneToFlesh) {
		if (!Game::cureSpellTarget(state, size, targetIndex, spellId, succeeded))
			return false;
	} else if (spellId == Game::kRaiseDead) {
		if (!Game::raiseSpellTarget(state, size, targetIndex, succeeded))
			return false;
	} else if (spellId == Game::kRestoreAlignment) {
		target[Data::kCurrentAlignment] = target[Data::kBaseAlignment];
		succeeded = true;
		if (target == member)
			state[Data::kRefreshCharacterSheet] = 1;
	} else if (spellId == Game::kRejuvenate) {
		ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
		uint16 years, outcome;
		if (!rng.range(1, 10, years) || !rng.range(1, 100, outcome))
			return false;
		WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
		if ((int16)outcome < 50 && target[Data::kAgeYears] > 17) {
			target[Data::kAgeYears] -= (byte)years;
			succeeded = true;
		} else {
			target[Data::kAgeYears] = (byte)(target[Data::kAgeYears] + years);
			if (target[Data::kAgeYears] > 200)
				target[Data::kAgeYears] = 200;
		}
	} else {
		if (target[Data::kCondition] >= Data::kTerminalCondition) {
			member[Data::kAgeYears] = (byte)(member[Data::kAgeYears] + 1);
			if (member[Data::kAgeYears] > 200)
				member[Data::kAgeYears] = 200;
			target[Data::kAgeYears] = (byte)(target[Data::kAgeYears] + 5);
			if (target[Data::kAgeYears] > 200)
				target[Data::kAgeYears] = 200;
			if (target[Data::kBaseEndurance]) {
				--target[Data::kBaseEndurance];
				target[Data::kCurrentEndurance] = target[Data::kBaseEndurance];
				target[Data::kCondition] = Data::kHealthy;
				succeeded = true;
			}
		}
	}
	return true;
}

void flyToRegion(byte *state, byte column, byte row) {
	portalToTown(state, kFlightMaps[column * 4 + row]);
}

void portalToTown(byte *state, byte town) {
	state[Data::kCurrentMapId] = town;
	state[Data::kPlayX] = state[Data::kPlayY] = 0xff;
	state[Data::kViewRefreshMode] = state[Data::kPlayExitState] = 1;
}

void travelSquares(byte *state, int dx, int dy, uint distance) {
	for (uint i = 0; i < distance; ++i) {
		state[Data::kPlayX] = (byte)((state[Data::kPlayX] + dx) & 15);
		state[Data::kPlayY] = (byte)((state[Data::kPlayY] + dy) & 15);
	}
	state[Data::kViewRefreshMode] = state[Data::kPlayExitState] = 1;
}

void useTravelBeacon(byte *state, bool set) {
	if (set) {
		state[Data::kBeaconMapId] = state[Data::kCurrentMapId];
		state[Data::kBeaconPosition] = (byte)(state[Data::kPlayY] * 16 + state[Data::kPlayX]);
	} else {
		state[Data::kCurrentMapId] = state[Data::kBeaconMapId];
		state[Data::kPlayX] = state[Data::kBeaconPosition] & 15;
		state[Data::kPlayY] = state[Data::kBeaconPosition] >> 4;
		state[Data::kViewRefreshMode] = state[Data::kPlayExitState] = 1;
	}
}

InventoryCast castInventorySpell(byte *state, byte *member, uint16 spell, int item) {
	if (item < -1 || item >= 6)
		return InventoryCast::invalid;
	if (item >= 0 && !member[Data::kBackpackItems + item])
		return InventoryCast::emptySlot;
	if (item < 0)
		clearSpellCosts(state);
	else
		state[Data::kSpellActed] = 1;
	if (state[Data::kCurrentCellFlags] & 2)
		return InventoryCast::failed;
	if (item < 0)
		return InventoryCast::cancelled;
	bool success = false;
	if (spell == Game::kRechargeItem) {
		byte &charges = member[Data::kBackpackCharges + item];
		if (charges) {
			ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
			uint16 added;
			if (!rng.range(1, 6, added))
				return InventoryCast::invalid;
			WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
			charges = (byte)(MIN<uint32>((uint32)charges + added, 0xff));
			success = true;
		}
	} else if (spell == Game::kUncurseItem) {
		if (member[Data::kBackpackCharges + item] != 0xff) {
			member[Data::kBackpackCharges + item] = 1;
			success = true;
		}
	} else if (spell == Game::kDuplication) {
		uint destination = 0;
		while (destination < 6 && member[Data::kBackpackItems + destination])
			++destination;
		if (destination < 6 && member[Data::kBackpackItems + item] < 0xd0) {
			member[Data::kBackpackItems + destination] = member[Data::kBackpackItems + item];
			member[Data::kBackpackCharges + destination] = member[Data::kBackpackCharges + item];
			member[Data::kBackpackAttributes + destination] = member[Data::kBackpackAttributes + item];
			state[Data::kRefreshCharacterSheet] = 1;
			success = true;
		}
	} else {
		const byte attribute = member[Data::kBackpackAttributes + item];
		byte bonus = attribute & 0x3f;
		const uint16 cost = bonus * 50;
		WRITE_LE_UINT16(state + Data::kSelectedSpellPointCost, cost);
		if (READ_LE_UINT16(member + Data::kSpellPoints) >= cost) {
			if (bonus < 0x40)
				++bonus;
			member[Data::kBackpackAttributes + item] = bonus | (attribute & 0xc0);
			success = true;
		}
	}
	return success ? InventoryCast::applied : InventoryCast::failed;
}

bool awakenSpellParty(byte *resident, uint size) {
	if (!resident || size < 0x10000)
		return false;
	const uint16 count = READ_LE_UINT16(resident + Data::kPartyCount);
	if (count > 8)
		return false;
	for (uint i = 0; i < count; ++i) {
		if (READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2) >= 48)
			return false;
	}
	for (uint i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		byte &condition = resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition];
		if (condition < Data::kTerminalCondition)
			condition &= 0x6f;
	}
	resident[Data::kRefreshCharacterSheet] = 1;
	return true;
}

bool setSpellProtection(byte *resident, uint size, const byte *character, uint characterSize, uint16 spellId) {
	if (!resident || size < 0x10000 || !character || characterSize < 0x72 || (spellId != kProtectionFromMagic && spellId != kProtectionFromElements))
		return false;
	resident[spellId == kProtectionFromMagic ? Data::kProtectionFromMagic : Data::kProtectionFromElements] = (byte)(character[Data::kCurrentLevel] + (spellId == kProtectionFromMagic ? 10 : 20));
	resident[Data::kPlayExitState] = 1;
	resident[Data::kViewRefreshMode] = 0;
	return true;
}

bool applyCast1Status(byte *resident, uint size, byte *character, uint characterSize,
		uint16 spellId, bool &succeeded) {
	if (!resident || size < 0x10000 || !character || characterSize < Data::kCharacterRecordSize)
		return false;
	succeeded = true;
	uint16 offset = 0;
	switch (spellId) {
	case kSorcererAwaken:
	case kClericAwaken:
		return awakenSpellParty(resident, size);
	case kProtectionFromMagic:
	case kProtectionFromElements:
		return setSpellProtection(resident, size, character, characterSize, spellId);
	case kSorcererLight:
	case kClericLight:
		if (resident[Data::kLightRemaining] < 254)
			++resident[Data::kLightRemaining];
		resident[Data::kViewRefreshMode] = 1;
		resident[Data::kPlayExitState] = 1;
		return true;
	case kLastingLight:
		resident[Data::kLightRemaining] = resident[Data::kLightRemaining] < 236 ? (byte)(resident[Data::kLightRemaining] + 20) : 255;
		resident[Data::kViewRefreshMode] = 1;
		resident[Data::kPlayExitState] = 1;
		return true;
	case kLevitate:
		offset = Data::kLevitation;
		break;
	case kGuardDog:
		offset = Data::kGuardDog;
		break;
	case kShelter:
		offset = Data::kShelter;
		break;
	case kEagleEye:
	case kWizardEye: {
		byte &timer = resident[spellId == kEagleEye ? Data::kEagleEye : Data::kWizardEye];
		if (timer > 250)
			timer = 255;
		for (uint i = 0; i < character[Data::kCurrentLevel]; ++i) {
			if (timer < 250)
				timer += 5;
		}
		resident[Data::kPlayExitState] = 1;
		resident[Data::kViewRefreshMode] = 0;
		return true;
	}
	case kCreateFood:
		if (character[Data::kFood] < 40) {
			character[Data::kFood] += 8;
			resident[Data::kRefreshCharacterSheet] = 1;
		} else
			succeeded = false;
		return true;
	case kWalkOnWater:
		resident[Data::kWalkOnWater] = 1;
		resident[Data::kPlayExitState] = 1;
		resident[Data::kViewRefreshMode] = 0;
		return true;
	case kAirTransmutation:
		resident[Data::kAirTransmutation] = 1;
		return true;
	case kEarthTransmutation:
		resident[Data::kEarthTransmutation] = 1;
		return true;
	case kWaterTransmutation:
		resident[Data::kWaterTransmutation] = 1;
		return true;
	case kFireTransmutation:
		resident[Data::kFireTransmutation] = 1;
		return true;
	default:
		return false;
	}
	if (resident[offset] != 255)
		++resident[offset];
	resident[Data::kPlayExitState] = 1;
	resident[Data::kViewRefreshMode] = 0;
	return true;
}

bool healSpellTarget(byte *resident, uint size, byte target, uint16 amount, bool &healed) {
	if (!resident || size < 0x10000 || target >= READ_LE_UINT16(resident + Data::kPartyCount) || target >= 8)
		return false;
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + target * 2);
	if (slot >= 48)
		return false;
	const uint16 offset = Data::kRoster + slot * Data::kCharacterRecordSize;
	byte *character = resident + offset;
	healed = character[Data::kCondition] < Data::kTerminalCondition;
	if (!healed)
		return true;
	character[Data::kCondition] &= 0x2f;
	uint16 hp = (uint16)(READ_LE_UINT16(character + Data::kHitPoints) + amount);
	const uint16 maximum = READ_LE_UINT16(character + Data::kCurrentMaxHitPoints);
	if (hp > maximum)
		hp = maximum;
	WRITE_LE_UINT16(character + Data::kHitPoints, hp);
	if (offset == READ_LE_UINT16(resident + Data::kCurrentSpellCasterOffset))
		resident[Data::kRefreshCharacterSheet] = 1;
	return true;
}

bool rollSpellHealing(byte *resident, uint size, byte levels, uint16 &amount) {
	if (!resident || size < 0x10000)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	amount = 0;
	while (levels--) {
		uint16 roll;
		if (!rng.range(1, 10, roll))
			return false;
		amount = (uint16)(amount + roll);
	}
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	return true;
}

bool raiseSpellTarget(byte *resident, uint size, byte target, bool &raised) {
	if (!resident || size < 0x10000 || target >= READ_LE_UINT16(resident + Data::kPartyCount) || target >= 8)
		return false;
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + target * 2);
	const uint16 caster = READ_LE_UINT16(resident + Data::kCurrentSpellCasterOffset);
	if (slot >= 48 || caster > 0xff7d)
		return false;
	byte *character = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
	raised = false;
	if (character[Data::kCondition] != Data::kDead)
		return true;
	byte &casterAge = resident[caster + Data::kAgeYears];
	casterAge = (byte)(casterAge + 1);
	if (casterAge > 200)
		casterAge = 200;
	character[Data::kAgeYears] = (byte)(character[Data::kAgeYears] + 1);
	if (character[Data::kAgeYears] > 200)
		character[Data::kAgeYears] = 200;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, 100, roll))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if (roll > 10) {
		character[Data::kCondition] = Data::kHealthy;
		WRITE_LE_UINT16(character + Data::kHitPoints, 1);
		raised = true;
	} else if (roll == 10) {
		character[Data::kCondition] = Data::kEradicated;
	}
	return true;
}

bool cureSpellTarget(byte *resident, uint size, byte target, uint16 spellId, bool &cured) {
	if (!resident || size < 0x10000 || target >= READ_LE_UINT16(resident + Data::kPartyCount) || target >= 8 ||
			(spellId != kCurePoison && spellId != kCureDisease && spellId != kRemoveCondition && spellId != kStoneToFlesh))
		return false;
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + target * 2);
	if (slot >= 48)
		return false;
	const uint16 offset = Data::kRoster + slot * Data::kCharacterRecordSize;
	byte &condition = resident[offset + 0x26];
	cured = spellId == kStoneToFlesh ? condition == Data::kStone : condition < Data::kTerminalCondition;
	if (!cured)
		return true;
	condition &= spellId == kCurePoison ? 0x77 : spellId == kCureDisease ? 0x7b : 0;
	if (spellId != kStoneToFlesh && offset == READ_LE_UINT16(resident + Data::kCurrentSpellCasterOffset))
		resident[Data::kRefreshCharacterSheet] = 1;
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
