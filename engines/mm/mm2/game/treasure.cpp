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

#include "common/algorithm.h"
#include "common/endian.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

bool canHandleTrap(const byte *member) {
	return !(member[Data::kCondition] & (Data::kAsleep | Data::kParalyzed | Data::kUnconscious | Data::kTerminalCondition));
}

bool rollTrapVariant(byte *resident, uint16 &variant) {
	uint16 roll;
	if (!residentRandomRange(resident, 1, 100, roll))
		return false;
	variant = (byte)roll % 4;
	return true;
}

SearchReward searchReward(const byte *resident) {
	bool found = READ_LE_UINT32(resident + Data::kPendingGold) || READ_LE_UINT16(resident + Data::kPendingGems);
	for (uint i = 0; i < 3 && !found; ++i)
		found = resident[Data::kPendingItems + i] != 0;
	if (!found)
		return SearchReward::none;
	return resident[Data::kPendingTreasure] ? SearchReward::treasure : SearchReward::chest;
}

DoorAction bashDoor(byte *resident) {
	const uint16 cell = (uint16)(Data::kMapWalls + resident[Data::kPlayX] + resident[Data::kPlayY] * 16);
	const byte terrain = (resident[cell] >> (resident[Data::kFacingWallShift] & 31)) & 3;
	if (resident[Data::kOutdoors] == 1 || !terrain || !(resident[Data::kCurrentCellFlags] & resident[Data::kFacingWallMask] & 0x55))
		return DoorAction::move;
	if (terrain != 2)
		return DoorAction::wall;
	const int16 count = Data::partyMemberCount(resident);
	if (count <= 0)
		return DoorAction::invalid;
	const uint16 first = READ_LE_UINT16(resident + Data::kPartyRosterIndices);
	if (first >= 48)
		return DoorAction::invalid;
	uint32 might = resident[Data::kRoster + first * Data::kCharacterRecordSize + Data::kCurrentMight];
	if (count > 1) {
		const uint16 second = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2);
		if (second >= 48)
			return DoorAction::invalid;
		might += resident[Data::kRoster + second * Data::kCharacterRecordSize + Data::kCurrentMight];
	}
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 value;
	if (!rng.range(10, 109, value))
		return DoorAction::invalid;
	const byte roll = (byte)value / 10;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if (roll != 5 && resident[Data::kDoorBashDifficulty] > might + roll)
		return DoorAction::tooStrong;
	if (!rng.range(1, 100, value))
		return DoorAction::invalid;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if ((byte)value < 51)
		return DoorAction::trap;
	const uint16 tile = (uint16)(resident[Data::kPlayY] * 16 + resident[Data::kPlayX]);
	resident[Data::kCurrentCellFlags] = ((resident[Data::kMapWalls + tile] & resident[Data::kFacingWallMask]) >> 1) ^ resident[Data::kCurrentCellFlags];
	resident[Data::kMapTileFlags + tile] = resident[Data::kCurrentCellFlags];
	return DoorAction::move;
}

LockState inspectDoor(const byte *resident) {
	if (resident[Data::kOutdoors])
		return LockState::noDoor;
	const uint16 cell = (uint16)(Data::kMapWalls + resident[Data::kPlayX] + resident[Data::kPlayY] * 16);
	const byte facingBits = resident[cell] & resident[Data::kFacingWallMask];
	if ((facingBits >> (resident[Data::kFacingWallShift] & 31)) != 2)
		return LockState::noDoor;
	return resident[Data::kCurrentCellFlags] & (facingBits >> 1) ? LockState::locked : LockState::unlocked;
}

void claimPendingItem(byte *resident) {
	if (resident[Data::kPendingTreasure] != 0xff) {
		resident[Data::kPendingItems] = resident[Data::kPendingTreasure];
		resident[Data::kPendingItemCharges] = 0;
		resident[Data::kPendingItemAttributes] = 0;
	}
	resident[Data::kPendingTreasure] = 0;
}

bool rollChestTrap(byte *resident, byte &quality, byte &trap) {
	quality = 0;
	for (uint16 address = Data::kPendingGold; address <= Data::kPendingGold + 2; ++address) {
		if (resident[address])
			++quality;
	}
	if (resident[Data::kPendingGems])
		++quality;
	if (resident[Data::kPendingGems + 1])
		++quality;
	if (!quality)
		quality = 1;
	byte highestBonus = 0;
	for (uint16 i = 0; i < 3; ++i)
		highestBonus = MAX<byte>(highestBonus, resident[Data::kPendingItemAttributes + i] & 0x3f);
	if (highestBonus > 1)
		++quality;
	quality = MIN<byte>((byte)(quality + (highestBonus >> 2)), 8);
	trap = quality;
	if (quality < 4) {
		ResidentRandom rng(READ_LE_UINT16(&resident[Data::kRandomSeed]));
		uint16 value;
		if (!rng.range(1, 100, value))
			return false;
		WRITE_LE_UINT16(&resident[Data::kRandomSeed], rng.seed());
		trap = (byte)value;
		if (trap < 30)
			trap = 0;
	}
	return true;
}

bool tryChestTrap(byte *resident, uint16 record, byte trap, bool &safe) {
	uint16 roll;
	if (!residentRandomRange(resident, 1, 100, roll))
		return false;
	safe = !trap || ((byte)roll <= 96 && resident[record + Data::kThievery] >= (byte)roll);
	return true;
}

bool tryDoorLock(byte *resident, uint16 selected, LockResult &result) {
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + selected * 2);
	if (slot >= 48)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 random;
	if (!rng.range(1, 100, random))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	const byte roll = (byte)random;
	if (roll < 96 && roll <= resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kThievery]) {
		const uint16 tile = (uint16)(resident[Data::kPlayY] * 16 + resident[Data::kPlayX]);
		resident[Data::kCurrentCellFlags] = ((resident[Data::kMapWalls + tile] & resident[Data::kFacingWallMask]) >> 1) ^ resident[Data::kCurrentCellFlags];
		resident[Data::kMapTileFlags + tile] = resident[Data::kCurrentCellFlags];
		result = kLockOpened;
	} else {
		if (!rng.range(1, 100, random))
			return false;
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		if (resident[Data::kDoorTrapThreshold] < (byte)random) {
			result = kTriggeredTrap;
			return true;
		}
		result = kLockFailed;
	}
	return true;
}

uint16 getMapRewardIndex(const byte *resident) {
	if (resident[Data::kMapType] == 0)
		return 0;
	if (resident[Data::kMapType] == 3)
		return 1;
	if (resident[Data::kMapType] == 1)
		return 2;
	if (resident[Data::kMapType] == 6 || resident[Data::kMapType] == 4)
		return 3;
	return 4;
}

bool giveRewardItem(byte *resident, uint16 pending, TrainingServices &services) {
	if (!resident || pending >= 3)
		return false;
	services.setTrainingCursor(1, (byte)(pending + 20));
	const byte item = resident[Data::kPendingItems + pending];
	byte attributes = resident[Data::kPendingItemAttributes + pending];
	const byte charges = resident[Data::kPendingItemCharges + pending];
	if (item) {
		bool given = false;
		uint16 recipient = 0;
		for (int16 i = 0; i < Data::partyMemberCount(resident); ++i) {
			int16 roster;
			if (!Data::getPartyRecordOffset(resident, i, recipient, roster))
				return false;
			uint16 slot = 0;
			while (slot < 6 && resident[recipient + Data::kBackpackItems + slot])
				++slot;
			if (slot < 6) {
				resident[recipient + Data::kBackpackItems + slot] = item;
				resident[recipient + Data::kBackpackCharges + slot] = charges;
				resident[recipient + Data::kBackpackAttributes + slot] = attributes;
				resident[Data::kPendingItems + pending] = 0;
				resident[Data::kPendingItemCharges + pending] = 0;
				resident[Data::kPendingItemAttributes + pending] = 0;
				given = true;
				break;
			}
		}
		if (!given) {
			if (!resident[Data::kUngivenRewardItems])
				services.writeText("Backpacks full!");
			++resident[Data::kUngivenRewardItems];
			resident[Data::kPendingTreasure] = 0xff;
		} else {
			uint16 cursor = recipient, scan = 16;
			while (scan) {
				--scan;
				if (!resident[cursor++])
					break;
			}
			uint16 length = (uint16)(cursor - recipient - 1);
			if (length) {
				cursor = (uint16)(cursor - 2);
				do {
					const byte value = resident[cursor--];
					--length;
					if (value != ' ')
						break;
				} while (length);
				++length;
			}
			for (uint16 i = 0; i < length; ++i)
				services.writeTrainingCharacter(resident[(uint16)(recipient + i)]);
			services.writeText(" found ");
			services.writeItemName(item);
			attributes &= 0x3f;
			if (attributes) {
				services.writeTrainingCharacter('+');
				services.writeTrainingNumber(attributes);
			}
		}
	}
	return true;
}

bool shareRewardMoney(byte *resident, uint residentSize, TrainingServices &services) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = Data::partyMemberCount(resident);
	uint16 eligible = 0;
	for (int16 i = 0; i < count; ++i) {
		uint16 record;
		int16 roster;
		if (!Data::getPartyRecordOffset(resident, (uint16)i, record, roster))
			return false;
		if (roster < (int)Roster::kSlotCount)
			++eligible;
	}
	const uint16 divisor = (uint16)count;
	if (!divisor)
		return false;
	const uint32 goldShare = eligible ? READ_LE_UINT32(resident + Data::kPendingGold) / eligible : 0;
	const uint16 gemShare = READ_LE_UINT16(resident + Data::kPendingGems) / divisor;
	WRITE_LE_UINT32(resident + Data::kPendingGold, 0);
	WRITE_LE_UINT16(resident + Data::kPendingGems, 0);
	resident[Data::kUngivenRewardItems] = 0;
	services.clearTrainingRegion(0);
	services.setTrainingCursor(1, 19);
	services.writeText("Each share = ");
	services.writeTrainingGold(goldShare);
	services.writeText(" Gold");
	if (gemShare) {
		services.writeText(" + ");
		services.writeTrainingNumber(gemShare);
		services.writeText(" Gems");
	}
	for (int16 i = 0; i < Data::partyMemberCount(resident); ++i) {
		uint16 record;
		int16 roster;
		if (!Data::getPartyRecordOffset(resident, i, record, roster))
			return false;
		byte *gems = resident + record + Data::kGems;
		const uint32 total = (uint32)(READ_LE_UINT16(gems)) + gemShare;
		WRITE_LE_UINT16(gems, MIN<uint32>(total, 0xffff));
		if (roster < (int)Roster::kSlotCount)
			WRITE_LE_UINT32(resident + record + Data::kGold, READ_LE_UINT32(resident + record + Data::kGold) + goldShare);
	}
	return true;
}

bool clearPendingTreasure(byte *resident, uint residentSize) {
	if (!resident || residentSize <= Data::kPendingGold + 3)
		return false;
	WRITE_LE_UINT32(resident + Data::kPendingGold, 0);
	WRITE_LE_UINT16(resident + Data::kPendingGems, 0);
	for (uint slot = 0; slot < 3; ++slot) {
		resident[Data::kPendingItemCharges + slot] = 0;
		resident[Data::kPendingItemAttributes + slot] = 0;
		resident[Data::kPendingItems + slot] = 0;
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
