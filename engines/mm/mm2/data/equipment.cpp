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

#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"

namespace MM {
namespace MM2 {
namespace Data {

static const byte kRestrictedClassMasks[] = {128, 64, 32, 16, 8, 4, 2, 1};
static const byte kRequiredAlignments[] = {0, 2, 0, 1};
static const byte kItemBoostFields[] = {
	kCurrentMaxHitPoints + 1, kCurrentMight, kCurrentSpeed, kCurrentAccuracy,
	kCurrentAlignment, kCurrentLevel, kCurrentSpellLevel, kSpellPoints
};

uint16 itemRecordOffset(byte item) {
	return kItemRecordsOffset + item * kItemRecordSize;
}

void applyItemAttributeBoost(byte *member, byte effect, byte attributes) {
	const byte increment = (byte)(attributes + (effect & 15));
	byte &target = member[kItemBoostFields[(effect >> 4) & 7]];
	target = (byte)MIN<uint>(target + increment, 255);
}

ItemUseResult activateItem(byte *state, byte *member, bool backpack, uint slot, ItemUseMode mode, byte &spell) {
	byte &id = member[(backpack ? kBackpackItems : kEquippedItemIds) + slot];
	byte &charges = member[(backpack ? kBackpackCharges : kEquippedCharges) + slot];
	byte &attributes = member[(backpack ? kBackpackAttributes : kEquippedAttributes) + slot];
	const byte effect = state[itemRecordOffset(id) + kItemUseEffect];
	if (!effect)
		return kNoItemPower;
	if (!charges)
		return kNoItemCharges;
	if ((backpack || mode == kCombatItem) && !--charges) {
		id = 0xff;
		attributes = 0;
		if (!backpack)
			return kItemDepleted;
	}
	if (effect & 0x80) {
		spell = (byte)((effect & 0x7f) - 1);
		return kItemSpell;
	}
	applyItemAttributeBoost(member, effect, attributes);
	if (mode == kCombatItem)
		state[kCastingFromItem] = 1;
	return kItemBoosted;
}

static bool updatePartyArmor(byte *state, uint partyCount) {
	for (uint i = 0; i < partyCount; ++i) {
		const uint16 slot = partyRosterSlot(state, i);
		if (slot >= 48)
			return false;
		byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
		byte modifier;
		if (!getAttributeModifier(state, member[Data::kBaseSpeed], modifier))
			return false;
		if (modifier >= 0xf0)
			modifier = 0;
		member[Data::kArmorClass] = (byte)MIN<uint>(member[Data::kEquipmentArmorClass] + modifier, 255);
	}
	return true;
}

static void applyEquipmentBonus(const byte *state, byte *character, uint slot, bool add) {
	const byte id = character[Data::kEquippedItemIds + slot], attributes = character[Data::kEquippedAttributes + slot];
	const uint16 item = itemRecordOffset(id);
	const byte amount = state[item + Data::kItemDamageOrArmor];
	auto adjust = [&](byte &value, byte delta) {
		if (add)
			value = (byte)MIN<uint>(value + delta, 255);
		else
			value = value < delta ? 0 : (byte)(value - delta);
	};
	if (id >= 1 && id <= 0x5b) {
		character[Data::kMeleeDamageDieSides] = add ? amount : 0;
		character[Data::kMeleeWeaponBonus] = add ? attributes & 0x3f : 0;
	}
	if (id >= 0x5c && id <= 0x72) {
		character[Data::kMissileDamageDieSides] = add ? amount : 0;
		character[Data::kMissileWeaponBonus] = add ? attributes & 0x3f : 0;
	}
	if (id >= 0x73 && id <= 0x9f) {
		adjust(character[Data::kEquipmentArmorClass], attributes & 0x3f);
		adjust(character[Data::kEquipmentArmorClass], amount);
	}
	const byte bonus = state[item + Data::kItemAttributeBonus], kind = bonus >> 4;
	if (bonus & 15) {
		const byte delta = (byte)((attributes & 0x3f) + (bonus & 15));
		adjust(character[Data::kBaseMight + kind], delta);
		if (kind < 6)
			adjust(character[Data::kCurrentMight + kind], delta);
	}
}

EquipResult changeEquipment(byte *state, uint size, uint partyCount, uint rosterSlot, uint source, bool equip) {
	if (!state || size < 0x10000 || partyCount > 8 || rosterSlot >= 48 || source >= kInventorySlots)
		return kEquipInvalid;
	byte *member = state + Data::kRoster + rosterSlot * Data::kCharacterRecordSize;
	uint destination = 0;
	while (destination < kInventorySlots && member[(equip ? Data::kEquippedItemIds : Data::kBackpackItems) + destination])
		++destination;
	if (destination == kInventorySlots)
		return kEquipFull;
	if (!member[(equip ? Data::kBackpackItems : Data::kEquippedItemIds) + source])
		return kEquipInvalid;
	if (!equip) {
		applyEquipmentBonus(state, member, source, false);
		if (!updatePartyArmor(state, partyCount))
			return kEquipInvalid;
		member[Data::kBackpackItems + destination] = member[Data::kEquippedItemIds + source];
		member[Data::kBackpackAttributes + destination] = member[Data::kEquippedAttributes + source];
		member[Data::kBackpackCharges + destination] = member[Data::kEquippedCharges + source];
		for (uint i = source; i + 1 < kInventorySlots; ++i) {
			member[Data::kEquippedItemIds + i] = member[kEquippedItemIds + i + 1];
			member[Data::kEquippedCharges + i] = member[kEquippedCharges + i + 1];
			member[Data::kEquippedAttributes + i] = member[kEquippedAttributes + i + 1];
		}
		member[kEquippedItemIds + kInventorySlots - 1] = member[kEquippedCharges + kInventorySlots - 1] = member[kEquippedAttributes + kInventorySlots - 1] = 0;
	} else {
		const byte id = member[Data::kBackpackItems + source], attributes = member[Data::kBackpackAttributes + source];
		const uint16 item = itemRecordOffset(id);
		EquipResult result = kEquipChanged;
		if (attributes == 0xff) {
			member[Data::kCondition] |= Data::kCursed;
			return kEquipCursed;
		} else {
			if (member[Data::kClass] >= ARRAYSIZE(kRestrictedClassMasks))
				return kEquipInvalid;
			if (state[item + Data::kItemClassRestrictions] & kRestrictedClassMasks[member[Data::kClass]])
				result = kEquipWrongClass;
			if ((attributes >> 6) && kRequiredAlignments[attributes >> 6] != member[Data::kCurrentAlignment])
				result = kEquipWrongAlignment;
			if (state[item + Data::kItemAttributeBonus] == 0xf0)
				result = kEquipNotEquippable;
			if (result == kEquipChanged) {
				bool melee = false, twoHanded = false, missile = false, shield = false, armor = false, helm = false;
				for (uint i = 0; i < kInventorySlots; ++i) {
					const byte equipped = member[Data::kEquippedItemIds + i];
					melee |= equipped >= 1 && equipped <= 0x5b;
					twoHanded |= equipped >= 0x42 && equipped <= 0x5b;
					missile |= equipped >= 0x5c && equipped <= 0x72;
					shield |= equipped >= 0x73 && equipped <= 0x7e;
					armor |= equipped >= 0x7f && equipped <= 0x9a;
					helm |= equipped >= 0x9b && equipped <= 0x9f;
				}
				if (id >= 1 && id <= 0x5b && melee)
					result = kEquipHasWeapon;
				else if (id >= 0x42 && id <= 0x5b && shield)
					result = kEquipWithShield;
				else if (id >= 0x5c && id <= 0x72 && missile)
					result = kEquipHasMissile;
				else if (id >= 0x73 && id <= 0x7e && shield)
					result = kEquipHasShield;
				else if (id >= 0x73 && id <= 0x7e && twoHanded)
					result = kEquipWithTwoHanded;
				else if (id >= 0x7f && id <= 0x9a && armor)
					result = kEquipHasArmor;
				else if (id >= 0x9b && id <= 0x9f && helm)
					result = kEquipHasHelm;
			}
		}
		if (result != kEquipChanged)
			return result;
		member[Data::kEquippedItemIds + destination] = id;
		member[Data::kEquippedCharges + destination] = member[Data::kBackpackCharges + source];
		member[Data::kEquippedAttributes + destination] = attributes;
		applyEquipmentBonus(state, member, destination, true);
		if (!updatePartyArmor(state, partyCount) || !removeBackpackSlot(member, kCharacterRecordSize, source) || !updatePartyArmor(state, partyCount))
			return kEquipInvalid;
	}
	return kEquipChanged;
}

} // namespace Data
} // namespace MM2
} // namespace MM
