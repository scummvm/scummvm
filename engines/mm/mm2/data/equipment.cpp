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

#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/party.h"

namespace MM {
namespace MM2 {
namespace Data {

static bool updatePartyArmor(byte *state, uint partyCount) {
	for (uint i = 0; i < partyCount; ++i) {
		const uint16 slot = partyRosterSlot(state, i);
		if (slot >= 48)
			return false;
		byte *member = state + 0x7e20 + slot * 0x82;
		byte modifier;
		if (!getAttributeModifier(state, member[0x13], modifier))
			return false;
		if (modifier >= 0xf0)
			modifier = 0;
		member[0x24] = byte(MIN<uint>(uint(member[0x1f]) + modifier, 255));
	}
	return true;
}

static void applyEquipmentBonus(const byte *state, byte *character, uint slot, bool add) {
	const byte id = character[0x28 + slot], attributes = character[0x34 + slot];
	const uint16 item = uint16(0x6960 + id * 0x14);
	const byte amount = state[item + 0x10];
	auto adjust = [&](byte &value, byte delta) {
		if (add) value = byte(MIN<uint>(uint(value) + delta, 255));
		else value = value < delta ? 0 : byte(value - delta);
	};
	if (id >= 1 && id <= 0x5b) {
		character[0x4c] = add ? amount : 0;
		character[0x4d] = add ? attributes & 0x3f : 0;
	}
	if (id >= 0x5c && id <= 0x72) {
		character[0x4e] = add ? amount : 0;
		character[0x4f] = add ? attributes & 0x3f : 0;
	}
	if (id >= 0x73 && id <= 0x9f) {
		adjust(character[0x1f], attributes & 0x3f);
		adjust(character[0x1f], amount);
	}
	const byte bonus = state[item + 0x0e], kind = bonus >> 4;
	if (bonus & 15) {
		const byte delta = byte((attributes & 0x3f) + (bonus & 15));
		adjust(character[0x10 + kind], delta);
		if (kind < 6) adjust(character[0x6b + kind], delta);
	}
}

EquipResult changeEquipment(byte *state, uint size, uint partyCount, uint rosterSlot, uint source, bool equip) {
	if (!state || size < 0x10000 || partyCount > 8 || rosterSlot >= 48 || source >= 6)
		return kEquipInvalid;
	byte *member = state + 0x7e20 + rosterSlot * 0x82;
	uint destination = 0;
	while (destination < 6 && member[(equip ? 0x28 : 0x3a) + destination])
		++destination;
	if (destination == 6)
		return kEquipFull;
	if (!member[(equip ? 0x3a : 0x28) + source])
		return kEquipInvalid;
	if (!equip) {
		applyEquipmentBonus(state, member, source, false);
		if (!updatePartyArmor(state, partyCount))
			return kEquipInvalid;
		member[0x3a + destination] = member[0x28 + source];
		member[0x46 + destination] = member[0x34 + source];
		member[0x40 + destination] = member[0x2e + source];
		for (uint i = source; i < 5; ++i) {
			member[0x28 + i] = member[0x29 + i];
			member[0x2e + i] = member[0x2f + i];
			member[0x34 + i] = member[0x35 + i];
		}
		member[0x2d] = member[0x33] = member[0x39] = 0;
	} else {
		const byte id = member[0x3a + source], attributes = member[0x46 + source];
		const uint16 item = uint16(0x6960 + id * 0x14);
		EquipResult result = kEquipChanged;
		static const byte masks[] = {128, 64, 32, 16, 8, 4, 2, 1};
		static const byte alignments[] = {0, 2, 0, 1};
		if (attributes == 0xff) {
			member[0x26] |= 1;
			return kEquipCursed;
		} else {
			if (member[0x0f] >= ARRAYSIZE(masks)) return kEquipInvalid;
			if (state[item + 0x0d] & masks[member[0x0f]]) result = kEquipWrongClass;
			if ((attributes >> 6) && alignments[attributes >> 6] != member[0x6a]) result = kEquipWrongAlignment;
			if (state[item + 0x0e] == 0xf0) result = kEquipNotEquippable;
			if (result == kEquipChanged) {
				bool melee = false, twoHanded = false, missile = false, shield = false, armor = false, helm = false;
				for (uint i = 0; i < 6; ++i) {
					const byte equipped = member[0x28 + i];
					melee |= equipped >= 1 && equipped <= 0x5b;
					twoHanded |= equipped >= 0x42 && equipped <= 0x5b;
					missile |= equipped >= 0x5c && equipped <= 0x72;
					shield |= equipped >= 0x73 && equipped <= 0x7e;
					armor |= equipped >= 0x7f && equipped <= 0x9a;
					helm |= equipped >= 0x9b && equipped <= 0x9f;
				}
				if (id >= 1 && id <= 0x5b && melee) result = kEquipHasWeapon;
				else if (id >= 0x42 && id <= 0x5b && shield) result = kEquipWithShield;
				else if (id >= 0x5c && id <= 0x72 && missile) result = kEquipHasMissile;
				else if (id >= 0x73 && id <= 0x7e && shield) result = kEquipHasShield;
				else if (id >= 0x73 && id <= 0x7e && twoHanded) result = kEquipWithTwoHanded;
				else if (id >= 0x7f && id <= 0x9a && armor) result = kEquipHasArmor;
				else if (id >= 0x9b && id <= 0x9f && helm) result = kEquipHasHelm;
			}
		}
		if (result != kEquipChanged)
			return result;
		member[0x28 + destination] = id;
		member[0x2e + destination] = member[0x40 + source];
		member[0x34 + destination] = attributes;
		applyEquipmentBonus(state, member, destination, true);
		if (!updatePartyArmor(state, partyCount) || !removeBackpackSlot(member, 0x82, source) || !updatePartyArmor(state, partyCount))
			return kEquipInvalid;
	}
	return kEquipChanged;
}

} // namespace Data
} // namespace MM2
} // namespace MM
