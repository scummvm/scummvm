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

#ifndef MM_MM2_DATA_EQUIPMENT_H
#define MM_MM2_DATA_EQUIPMENT_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Data {

enum ItemUseMode { kExplorationItem, kCombatItem };
enum ItemUseResult { kNoItemPower, kNoItemCharges, kItemDepleted, kItemBoosted, kItemSpell };

ItemUseResult activateItem(byte *state, byte *member, bool backpack, uint slot, ItemUseMode mode, byte &spell);

static const uint kItemCount = 256;
typedef uint32 ItemPrices[kItemCount];

static const uint kItemRecordSize = 20;
static const uint kItemRecordsOffset = 0x6960;

uint16 itemRecordOffset(byte item);

enum ItemField {
	kItemClassRestrictions = 0x0d,
	kItemAttributeBonus = 0x0e,
	kItemUseEffect = 0x0f,
	kItemDamageOrArmor = 0x10,
	kDosItemBasePrice = 0x12
};

void applyItemAttributeBoost(byte *member, byte effect, byte attributes);

enum EquipResult {
	kEquipChanged, kEquipFull, kEquipCursed, kEquipWrongClass, kEquipWrongAlignment, kEquipNotEquippable,
	kEquipHasWeapon, kEquipWithShield, kEquipHasMissile, kEquipHasShield,
	kEquipWithTwoHanded, kEquipHasArmor, kEquipHasHelm, kEquipInvalid
};

EquipResult changeEquipment(byte *resident, uint size, uint partyCount, uint rosterSlot, uint source, bool equip);

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
