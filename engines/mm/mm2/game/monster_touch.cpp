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

#include "mm/mm2/game/monster_touch.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

bool checkCombatMonsterTouch(byte *resident, uint residentSize, uint16 character, bool &touch) {
	if (!resident || residentSize < 0x10000 || resident[0x9fd0] >= 10) return false;
	touch = false;
	if (resident[0x9fd1] || !resident[0x9e27] || resident[0x54a4] || resident[uint16(character + 0x26)] >= 0x80)
		return true;
	const byte tier = resident[0x9680 + resident[0x9fd0]] >> 4;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		return ok;
	};
	uint16 value;
	if (!roll(100, value)) return false;
	if (byte(value) > byte(tier + resident[0x104a + tier]) || resident[0x9e28]) return true;
	if (!roll(100, value)) return false;
	bool reduction = byte(value) >= 95;
	if (byte(value) > 5 && byte(value) < 95) {
		const byte level = resident[uint16(character + 0x20)];
		if (!roll(uint16(level + 20), value)) return false;
		const byte luck = resident[uint16(character + 0x15)];
		uint16 offset = 0x4d84;
		byte modifier = 0xfd;
		uint visited = 0;
		while (resident[offset] < luck) {
			++offset; ++modifier;
			if (++visited == 0x10000) return false;
		}
		byte adjusted = level + modifier;
		if (adjusted < level) adjusted = 2;
		reduction = byte(value) <= adjusted;
	}
	if (reduction || resident[0x9e27] >= 32) return true;
	if (resident[0x9e27] == 31) {
		if (!roll(30, value)) return false;
		resident[0x9e27] = byte(value);
	}
	touch = true;
	return true;
}

bool resolveStatusTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000 ||
			!((resident[0x9e27] >= 3 && resident[0x9e27] <= 12) ||
			  resident[0x9e27] == 29 || resident[0x9e27] == 30))
		return false;
	const byte effect = resident[0x9e27];
	WRITE_LE_UINT16(resident + 0x54ae, character);
	WRITE_LE_UINT16(resident + 0x54aa, 0);
	applied = false;
	if (effect >= 10 && effect <= 12) {
		resident[uint16(character + 0x26)] = effect == 10 ? 0x81 : effect == 11 ? 0x82 : 0xff;
		return true;
	}
	static const byte masks[] = {8, 4, 0x10, 1, 2, 0x20, 0x40};
	static const byte resistances[] = {0x1c, 0x1c, 0x1b, 0x16, 0x16, 0x1c, 0x1c};
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 roll;
	if (!rng.range(1, 100, roll)) return false;
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	const byte resistance = effect == 29 ? 0x1a : effect == 30 ? 0x1e : resistances[effect - 3];
	applied = resident[uint16(character + resistance)] <= byte(roll);
	WRITE_LE_UINT16(resident + 0x54aa, applied ? 1 : 0);
	if (applied) {
		if (effect == 29)
			WRITE_LE_UINT16(resident + uint16(character + 0x58), 0);
		else if (effect == 30)
			WRITE_LE_UINT16(resident + uint16(character + 0x5e), 0);
		if (effect != 29 && resident[uint16(character + 0x26)] < 0x80)
			resident[uint16(character + 0x26)] |= effect == 30 ? 0x40 : masks[effect - 3];
	}
	return true;
}

bool resolveTheftTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000)
		return false;
	const byte effect = resident[0x9e27];
	if (effect != 1 && effect != 2 && (effect < 15 || effect > 19))
		return false;
	WRITE_LE_UINT16(resident + 0x54ae, character);
	WRITE_LE_UINT16(resident + 0x54aa, 0);
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	bool result = false;
	auto resistance = [&]() {
		uint16 roll;
		if (!rng.range(1, 100, roll)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		result = resident[uint16(character + 0x1e)] <= byte(roll);
		WRITE_LE_UINT16(resident + 0x54aa, result ? 1 : 0);
		return true;
	};
	auto steal = [&](byte resource, bool takeAll) {
		const uint16 rosterAddress = uint16(0x416 + uint16(resident[0x9fcf] * 2));
		if (resource == 0 && int16(READ_LE_UINT16(resident + rosterAddress)) >= 24)
			return true;
		if (!resistance()) return false;
		if (!result) return true;
		if (resource == 0) {
			const uint16 offset = uint16(character + 0x66);
			uint32 gold = READ_LE_UINT32(resident + offset);
			if (takeAll) gold = 0;
			else if (gold >= 0x10000) gold -= 0x10000;
			else if (gold >= 0x100) gold -= 0x100;
			else if (gold) --gold;
			WRITE_LE_UINT32(resident + offset, gold);
		} else if (resource == 1) {
			const uint16 offset = uint16(character + 0x5c);
			uint16 gems = READ_LE_UINT16(resident + offset);
			if (takeAll) gems = 0;
			else if (gems >= 0x100) gems -= 0x100;
			else if (gems) --gems;
			WRITE_LE_UINT16(resident + offset, gems);
		} else {
			byte &food = resident[uint16(character + 0x25)];
			food = takeAll ? 0 : food >> 1;
		}
		return true;
	};
	if (effect == 19) {
		if (!steal(2, true)) return false;
		const bool foodResult = result;
		if (!steal(1, true)) return false;
		const bool gemResult = result;
		if (!steal(0, true)) return false;
		result = result || foodResult || gemResult;
		WRITE_LE_UINT16(resident + 0x54aa, result ? 1 : 0);
	} else {
		const byte resource = effect == 1 || effect == 17 ? 0 : effect == 2 || effect == 18 ? 1 : 2;
		if (!steal(resource, effect >= 16)) return false;
	}
	applied = result;
	return true;
}

bool resolveDrainTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000 || resident[0x9e27] < 20 || resident[0x9e27] > 27)
		return false;
	const byte effect = resident[0x9e27];
	WRITE_LE_UINT16(resident + 0x54ae, character);
	WRITE_LE_UINT16(resident + 0x54aa, 0);
	auto subtract = [&](uint16 offset, byte amount) {
		byte &value = resident[uint16(character + offset)];
		if (value < amount) {
			value = 0;
			if (resident[uint16(character + 0x26)] < 0x80)
				resident[uint16(character + 0x26)] = 0x81;
		} else {
			value -= amount;
		}
		WRITE_LE_UINT16(resident + 0x54aa, 1);
	};
	if (effect <= 21) {
		byte &age = resident[uint16(character + 0x21)];
		age = byte(age + (effect == 20 ? 1 : 5));
		if (age > 200) age = 200;
		WRITE_LE_UINT16(resident + 0x54aa, 1);
	} else if (effect <= 24) {
		if (effect == 24) {
			ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
			uint16 roll;
			if (!rng.range(1, 6, roll)) return false;
			WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
			subtract(0x0f + roll, 1);
		} else {
			static const byte offsets[] = {0, 3, 4, 8, 1, 2, 6};
			for (byte offset : offsets) {
				const byte value = resident[uint16(character + 0x6b + offset)];
				const byte amount = effect == 22 ? 2 : value > 1 ? value >> 1 : value;
				subtract(0x6b + offset, amount);
			}
		}
	} else if (effect <= 26) {
		const byte level = resident[uint16(character + 0x71)];
		const byte amount = effect == 25 ? 2 : level >> 1 ? level >> 1 : 1;
		subtract(0x71, amount);
	} else {
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 roll;
		if (!rng.range(1, 80, roll)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		const uint16 offset = uint16(character + 0x62);
		const uint32 experience = READ_LE_UINT32(resident + offset);
		const uint32 loss = roll + 20;
		WRITE_LE_UINT32(resident + offset, experience > loss ? experience - loss : 0);
		WRITE_LE_UINT16(resident + 0x54aa, 1);
	}
	applied = READ_LE_UINT16(resident + 0x54aa) != 0;
	return true;
}

bool resolveItemTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000)
		return false;
	const byte effect = resident[0x9e27];
	if (effect != 13 && effect != 14 && effect != 28)
		return false;
	WRITE_LE_UINT16(resident + 0x54ae, character);
	WRITE_LE_UINT16(resident + 0x54aa, 0);
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 roll;
	if (!rng.range(1, 100, roll)) return false;
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	applied = resident[uint16(character + 0x1e)] <= byte(roll);
	WRITE_LE_UINT16(resident + 0x54aa, applied ? 1 : 0);
	if (!applied) return true;
	static const byte offsets[] = {0x3a, 0x40, 0x46};
	if (effect == 13) {
		uint slot = 0;
		while (slot < 6 && !resident[uint16(character + 0x3a + slot)]) ++slot;
		if (slot < 6) {
			for (; slot < 5; ++slot)
				for (byte offset : offsets)
					resident[uint16(character + offset + slot)] = resident[uint16(character + offset + slot + 1)];
			for (byte offset : offsets) resident[uint16(character + offset + 5)] = 0;
		}
	} else if (effect == 14) {
		for (uint slot = 0; slot < 6; ++slot)
			for (byte offset : offsets) resident[uint16(character + offset + slot)] = 0;
	} else {
		for (uint slot = 0; slot < 6; ++slot) {
			byte &item = resident[uint16(character + 0x3a + slot)];
			if (item && item < 0xd0) {
				if (!rng.range(1, 0xcf, roll)) return false;
				WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
				item = byte(roll);
			}
		}
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
