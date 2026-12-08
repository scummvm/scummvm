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
 */

#include "common/endian.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/game/treasure.h"

namespace MM {
namespace MM2 {
namespace Game {

uint16 getMapRewardIndex(const byte *resident) {
	if (resident[0x39c] == 0) return 0;
	if (resident[0x39c] == 3) return 1;
	if (resident[0x39c] == 1) return 2;
	if (resident[0x39c] == 6 || resident[0x39c] == 4) return 3;
	return 4;
}

bool givePendingRewards(byte *resident, uint residentSize, RewardServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	uint16 eligible = 0;
	for (int16 i = 0; i < count; ++i) {
		uint16 record; int16 roster;
		if (!Data::getPartyRecordOffset(resident, uint16(i), record, roster)) return false;
		if (roster < 24) ++eligible;
	}
	const uint16 divisor = READ_LE_UINT16(resident + 0x426);
	if (!divisor) return false;
	const uint32 goldShare = eligible ? READ_LE_UINT32(resident + 0x695c) / eligible : 0;
	const uint16 gemShare = READ_LE_UINT16(resident + 0x695a) / divisor;
	WRITE_LE_UINT16(resident + 0x695e, 0); WRITE_LE_UINT16(resident + 0x695c, 0);
	WRITE_LE_UINT16(resident + 0x695a, 0); resident[0x55c0] = 0;
	services.clearTrainingRegion(0);
	services.setTrainingCursor(1, 19); services.writeTrainingString(0x2973);
	services.writeTrainingGold(goldShare); services.writeTrainingString(0x2981);
	if (gemShare) {
		services.writeTrainingString(0x2987); services.writeTrainingNumber(gemShare); services.writeTrainingString(0x298b);
	}
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
		uint16 record; int16 roster;
		if (!Data::getPartyRecordOffset(resident, i, record, roster)) return false;
		WRITE_LE_UINT16(resident + record + 0x5c, uint16(READ_LE_UINT16(resident + record + 0x5c) + gemShare));
		if (roster < 24) WRITE_LE_UINT32(resident + record + 0x66, READ_LE_UINT32(resident + record + 0x66) + goldShare);
	}
	services.playRewardSound(9);
	for (uint16 pending = 0; pending < 3; ++pending) {
		services.setTrainingCursor(1, byte(pending + 20));
		const byte item = resident[0x6950 + pending];
		byte attributes = resident[0x6953 + pending];
		const byte charges = resident[0x6956 + pending];
		if (item) {
			bool given = false; uint16 recipient = 0;
			for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
				int16 roster;
				if (!Data::getPartyRecordOffset(resident, i, recipient, roster)) return false;
				uint16 slot = 0;
				while (slot < 6 && resident[recipient + 0x3a + slot]) ++slot;
				if (slot < 6) {
					resident[recipient + 0x3a + slot] = item;
					resident[recipient + 0x40 + slot] = charges;
					resident[recipient + 0x46 + slot] = attributes;
					resident[0x6950 + pending] = 0; resident[0x6956 + pending] = 0; resident[0x6953 + pending] = 0;
					given = true; break;
				}
			}
			if (!given) {
				if (!resident[0x55c0]) services.writeTrainingString(0x295b);
				++resident[0x55c0]; resident[0x434] = 0xff;
			} else {
				uint16 cursor = recipient, scan = 16;
				while (scan) { --scan; if (!resident[cursor++]) break; }
				uint16 length = uint16(cursor - recipient - 1);
				if (length) {
					cursor = uint16(cursor - 2);
					do { const byte value = resident[cursor--]; --length; if (value != ' ') break; } while (length);
					++length;
				}
				for (uint16 i = 0; i < length; ++i) services.writeTrainingCharacter(resident[uint16(recipient + i)]);
				services.writeTrainingString(0x296b); services.writeTrainingString(uint16(0x6960 + item * 0x14));
				attributes &= 0x3f;
				if (attributes) { services.writeTrainingCharacter('+'); services.writeTrainingNumber(attributes); }
			}
		}
		services.playRewardSound(9);
		if (resident[0x55c0]) return true;
	}
	return true;
}

bool clearPendingTreasure(byte *resident, uint residentSize) {
	if (!resident || residentSize <= 0x695f)
		return false;
	WRITE_LE_UINT16(resident + 0x695e, 0);
	WRITE_LE_UINT16(resident + 0x695c, 0);
	WRITE_LE_UINT16(resident + 0x695a, 0);
	for (uint slot = 0; slot < 3; ++slot) {
		resident[0x6956 + slot] = 0;
		resident[0x6953 + slot] = 0;
		resident[0x6950 + slot] = 0;
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
