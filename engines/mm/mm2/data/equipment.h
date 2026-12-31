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

/**
 * Context that determines how an item's power is applied.
 */
enum ItemUseMode {
	kExplorationItem, ///< Apply the item's power outside battle.
	kCombatItem       ///< Use the combat path for item effects.
};

/**
 * Whether using an item changed the character directly or requires spell resolution.
 */
enum ItemUseResult {
	kNoItemPower,   ///< The item has no usable power.
	kNoItemCharges, ///< No charges remain.
	kItemDepleted,  ///< The equipped item has been exhausted.
	kItemBoosted,   ///< The power changed a character attribute.
	kItemSpell      ///< Continue through the spell casting rules.
};

/**
 * Use a backpack or equipped item. Spend a charge for backpack or combat use and return the
 * outcome. The spell output is valid only for kItemSpell.
 */
ItemUseResult activateItem(byte *state, byte *member, bool backpack, uint slot, ItemUseMode mode, byte &spell);

static const uint kItemCount = 256;    ///< Size of the item table including the empty slot ID.
typedef uint32 ItemPrices[kItemCount]; ///< Base gold prices indexed by item ID, kept at full 32-bit precision.

static const uint kItemRecordSize = 20;        ///< Byte stride between item definitions.
static const uint kItemRecordsOffset = 0x6960; ///< Resident offset where the loaded item table begins.

/**
 * Return the resident byte offset of the item definition indexed by item ID.
 */
uint16 itemRecordOffset(byte item);

/**
 * Byte offsets within a 20-byte item definition. The DOS price field is distinct from the
 * full-width price table.
 */
enum ItemField {
	kItemClassRestrictions = 0x0d, ///< Mask of classes restricted from using the item.
	kItemAttributeBonus = 0x0e,    ///< Modifier applied by the equipped item.
	kItemUseEffect = 0x0f,         ///< Power invoked by the Use command.
	kItemDamageOrArmor = 0x10,     ///< Weapon damage or armor value, depending on item type.
	kDosItemBasePrice = 0x12       ///< Original price field at the end of the packed record.
};

/**
 * Select the affected field from the effect code and add the item bonus, capping the result at 255.
 */
void applyItemAttributeBoost(byte *member, byte effect, byte attributes);

/**
 * Outcome of moving an item between the backpack and equipped slots.
 */
enum EquipResult {
	kEquipChanged,        ///< The item moved between inventories.
	kEquipFull,           ///< No free destination slot.
	kEquipCursed,         ///< A curse prevents the requested change.
	kEquipWrongClass,     ///< The character's class cannot equip this item.
	kEquipWrongAlignment, ///< The required alignment does not match.
	kEquipNotEquippable,  ///< The item cannot be worn or wielded.
	kEquipHasWeapon,      ///< A melee weapon is already equipped.
	kEquipWithShield,     ///< A shield prevents equipping a two-handed weapon.
	kEquipHasMissile,     ///< A missile weapon is already equipped.
	kEquipHasShield,      ///< A shield is already equipped.
	kEquipWithTwoHanded,  ///< A two-handed weapon prevents using a shield.
	kEquipHasArmor,       ///< Armor is already equipped.
	kEquipHasHelm,        ///< A helmet is already equipped.
	kEquipInvalid         ///< Invalid record or source slot.
};

/**
 * Move the source slot between the backpack and equipment of the specified roster member.
 * Update bonuses and party armor or return the reason the change failed.
 */
EquipResult changeEquipment(byte *resident, uint size, uint partyCount, uint rosterSlot, uint source, bool equip);

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
