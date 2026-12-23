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
#include "common/array.h"
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/resident.h"

namespace MM {
namespace MM2 {
namespace Data {

static const uint kDecodedMonsterSize = 0x38;

bool decodeEncounterMonster(const byte *packed, uint packedSize, byte *resident, uint residentSize) {
	if (!packed || packedSize < 26 || !resident || residentSize < kDecodedMonsterWorkBuffer + kDecodedMonsterSize)
		return false;
	byte *out = resident + Data::kDecodedMonsterWorkBuffer;
	Common::fill(out, out + kDecodedMonsterSize, 0);
	for (uint i = 0; i < 14; ++i)
		out[i] = packed[i] & 0x7f;
	const byte hp = packed[14], xp = packed[15];
	WRITE_LE_UINT16(resident + kDecodedMonsterHitPoints, (uint16)(READ_LE_UINT16(resident + Data::kMonsterStatScales + (hp >> 6) * 2) * ((hp & 0x3f) + 1)));
	uint32 experience = READ_LE_UINT16(resident + Data::kMonsterStatScales + ((xp & 0x60) >> 5) * 2) * ((xp & 0x1f) + 1);
	if (xp & 0x80)
		experience *= 1000;
	WRITE_LE_UINT32(resident + kDecodedMonsterExperience, experience);
	const byte *a = packed + 16;
	resident[kMonsterAcceptsGems] = !!(a[0] & 0x80);
	resident[kMonsterAcceptsGold] = !!(a[0] & 0x40);
	resident[kMonsterAcceptsFood] = !!(a[0] & 0x20);
	resident[kMonsterDropsGems] = !!(a[0] & 4);
	resident[kMonsterLootTier] = a[0] & 3;
	resident[kMonsterGoldTier] = (a[0] >> 3) & 3;
	resident[kMonsterSpecialAttack] = a[1] & 0x1f;
	resident[kMonsterSpecialChance] = resident[Data::kMonsterChanceValues + ((a[1] & 0xe0) >> 4)];
	resident[kMonsterIsUndead] = !!(a[2] & 0x80);
	resident[kMonsterHasRangedAttack] = !!(a[2] & 0x40);
	resident[kMonsterTouchDisabled] = !!(a[2] & 0x20);
	resident[kMonsterTouchEffect] = a[2] & 0x1f;
	resident[kMonsterMultiplies] = !!(a[3] & 0x80);
	resident[kMonsterGroupSize] = (a[3] & 15) + 1;
	if (a[3] & 0x10)
		resident[kMonsterGroupSize] *= 10;
	resident[kMonsterFleeTier] = (a[3] >> 5) & 3;
	resident[kMonsterDamageDice] = (a[4] & 15) + 1;
	resident[kMonsterSpecialUses] = (a[4] >> 4) + 1;
	resident[kMonsterPictureId] = a[5] & 0x7f;
	out[0x26] = !!(a[6] & 0x80);
	resident[kMonsterTakesFrontRank] = !!(a[6] & 0x40);
	resident[kMonsterArmorClass] = (a[6] & 0x1f) + 1;
	if (a[6] & 0x20)
		resident[kMonsterArmorClass] *= 10;
	out[0x29] = !!(a[7] & 0x80);
	out[0x28] = !!(a[7] & 0x40);
	resident[kMonsterDamageDieSides] = (a[7] & 0x1f) + 1;
	if (a[7] & 0x20)
		resident[kMonsterDamageDieSides] = resident[kMonsterDamageDieSides] > 25 ? 250 : resident[kMonsterDamageDieSides] * 10;
	out[0x2b] = !!(a[8] & 0x80);
	out[0x2a] = !!(a[8] & 0x40);
	resident[kMonsterSpeed] = (a[8] & 0x1f) + 1;
	if (a[8] & 0x20)
		resident[kMonsterSpeed] = resident[kMonsterSpeed] > 25 ? 250 : resident[kMonsterSpeed] * 10;
	out[0x2d] = !!(a[9] & 1);
	out[0x2c] = !!(a[9] & 2);
	resident[kMonsterWeaponImmunity] = !!(a[9] & 4);
	resident[kMonsterSexRestriction] = (a[9] >> 3) & 3;
	resident[kMonsterMagicResistance] = resident[Data::kMonsterChanceValues + (a[9] >> 5)];
	return true;
}

Common::String monsterName(const byte *resident) {
	const char *name = reinterpret_cast<const char *>(resident + Data::kDecodedMonsterWorkBuffer);
	uint length = 0;
	while (length < 14 && name[length])
		++length;
	while (length > 1 && name[length - 1] == ' ')
		--length;
	return Common::String(name, length);
}

} // namespace Data
} // namespace MM2
} // namespace MM
