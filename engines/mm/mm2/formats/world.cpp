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
 */

#include "common/endian.h"
#include "common/file.h"
#include "common/util.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/formats/world.h"

namespace MM {
namespace MM2 {
namespace Formats {

static bool residentRandomRange(byte *resident, uint16 first, uint16 last, uint16 &result);

bool WorldData::removeBrainSkill(byte *resident, uint residentSize, uint16 record, byte skill) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize) return false;
	auto subtract = [&](byte offset, byte amount) {
		byte &value = resident[record + offset];
		value = value < amount ? 0 : byte(value - amount);
	};
	switch (skill) {
	case 1: subtract(0x14, 5); subtract(0x6f, 5); break;
	case 2: subtract(0x13, 5); subtract(0x6e, 5); break;
	case 5: subtract(0x12, 5); subtract(0x6d, 5); break;
	case 6: subtract(0x15, 5); subtract(0x70, 5); break;
	case 7: subtract(0x10, 5); subtract(0x6b, 5); break;
	case 8: {
		static const byte offsets[] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x1e, 0x27,
			0x6b, 0x6e, 0x6f, 0x73, 0x6c, 0x6d, 0x70};
		for (byte offset : offsets) subtract(offset, 1);
		break;
	}
	case 9: subtract(0x11, 5); subtract(0x6c, 5); break;
	case 14: subtract(0x1e, 15); break;
	case 15: subtract(0x27, 5); subtract(0x73, 5); break;
	}
	return true;
}

static bool trainingAttributeModifier(const byte *resident, byte attribute, byte &modifier) {
	modifier = 0xfd;
	uint16 index = 0;
	do {
		if (resident[uint16(0x4d84 + index)] >= attribute)
			return true;
		++index;
		++modifier;
	} while (index);
	return false;
}

bool WorldData::calculateTrainingCost(const byte *resident, uint residentSize, uint16 record,
		int16 partyIndex, uint32 &cost) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	const uint16 partyOffset = uint16(0x416 + int(partyIndex) * 2);
	if (partyOffset == 0xffff)
		return false;
	if (int16(READ_LE_UINT16(resident + partyOffset)) >= 24) {
		cost = 0;
		return true;
	}
	uint16 level = resident[record + 0x20];
	if (level != 255)
		++level;
	const uint16 multiplierOffset = uint16(0x2f04 + resident[0x392] * 2);
	if (multiplierOffset == 0xffff)
		return false;
	cost = uint16(uint32(READ_LE_UINT16(resident + multiplierOffset)) * level * 50);
	return true;
}

bool WorldData::getTrainingExperience(const byte *resident, uint residentSize, uint16 record,
		uint32 &experience) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	byte level = resident[record + 0x20];
	if (level != 255)
		++level;
	const byte classId = resident[record + 0x0f];
	const bool group = classId == 1 || classId == 2 || classId == 4 || classId == 6;
	const uint16 tableLevel = level > 9 ? 10 : level;
	experience = READ_LE_UINT32(resident + 0x2e5c + (group ? 0x24 : 0) + tableLevel * 4);
	if (level > 10) experience += 0x2ee00;
	if (level > 11) experience += 0x2ee00;
	if (level > 12) experience += 0x2ee00;
	if (level > 13) experience += 0x5dc00;
	if (level > 14) experience += 0x5dc00;
	if (level > 15) experience += uint32(MIN<int>(level - 15, 5)) * 0x000bb800;
	if (level > 20) experience += uint32(MIN<int>(level - 20, 10)) * 0x00177000;
	if (level > 30) experience += uint32(MIN<int>(level - 30, 20)) * 0x002ee000;
	if (level > 50) experience += uint32(MIN<int>(level - 50, 25)) * 0x00190000;
	if (level > 75) experience += uint32(byte(level + 0xb5)) * 0x005dc000;
	return true;
}

bool WorldData::applyTrainingSpellGain(byte *resident, uint residentSize, uint16 record,
		uint16 &gained) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	const byte classId = resident[record + 0x0f];
	const byte oldSpellLevel = resident[record + 0x23];
	byte adjustedLevel = resident[record + 0x20];
	const bool halfCaster = classId == 1 || classId == 2;
	gained = 1;
	if (halfCaster) {
		adjustedLevel = byte(adjustedLevel - 6);
		if (adjustedLevel > 0xef) adjustedLevel = 0;
		if (resident[record + 0x20] < 6) gained = 0;
	}
	byte factor = oldSpellLevel;
	if (gained) {
		factor = byte((uint16(adjustedLevel) + 1) >> 1);
		if (factor <= oldSpellLevel || factor > 9) { --gained; factor = oldSpellLevel; }
		if (gained && halfCaster && factor > 7) --gained;
	}
	if (!gained) {
		if ((halfCaster ? 8 : 9) <= resident[record + 0x23]) factor = resident[record + 0x20];
	} else {
		resident[record + 0x23] = factor;
		resident[record + 0x72] = factor;
		if (factor < 9) {
			const uint16 row = uint16((classId == 3 || classId == 1 ? 0x2f4c : 0x2f2c) + factor * 4);
			for (uint16 index = 0; index < 4; ++index) {
				byte spell = resident[row + index];
				if (spell == 0x80) continue;
				if (spell > 0x2f) spell -= 0x30;
				resident[uint16(record + 0x51 + (spell >> 3))] |= resident[0x2f28 + (spell & 7)];
			}
		}
	}
	const byte attribute = resident[record + (halfCaster ? 0x11 : 0x12)];
	byte modifier;
	if (!trainingAttributeModifier(resident, attribute, modifier)) return false;
	if (modifier > 0xf1) modifier = 0;
	const uint16 points = uint16(factor * (uint16(modifier) + 3));
	WRITE_LE_UINT16(resident + record + 0x5a, points);
	WRITE_LE_UINT16(resident + record + 0x58, points);
	return true;
}

bool WorldData::trainCharacter(byte *resident, uint residentSize, uint16 record, uint32 cost,
		TrainingServices &services) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	services.clearTrainingRegion(7);
	const uint32 oldGold = READ_LE_UINT32(resident + record + 0x66);
	const bool canAfford = cost <= oldGold;
	uint16 gainedSpellLevel = 0;
	if (!resident[record + 0x26]) {
		if (!cost) {
			uint32 gold = oldGold + (oldGold >> 1);
			if (gold > 50000) gold = 50000;
			WRITE_LE_UINT32(resident + record + 0x66, gold);
		} else if (!canAfford) {
			services.setTrainingCursor(18, 19); services.writeTrainingString(0x2f96);
			services.setTrainingCursor(18, 20); services.writeTrainingString(0x2fa7);
		}
		if (canAfford) {
			if (cost) WRITE_LE_UINT32(resident + record + 0x66, oldGold - cost);
			if (resident[record + 0x20] != 0xff) ++resident[record + 0x20];
			if (resident[record + 0x71] != 0xff) ++resident[record + 0x71];
			const byte classId = resident[record + 0x0f];
			if ((classId == 6 || classId == 5) && resident[record + 0x1e] && resident[record + 0x1e] != 0xff)
				++resident[record + 0x1e];
			const uint16 townOffset = resident[0x392] * 2;
			const uint16 numerator = uint16(uint32(READ_LE_UINT16(resident + 0x2f18 + classId * 2)) *
				READ_LE_UINT16(resident + 0x2f04 + townOffset));
			const uint16 divisor = READ_LE_UINT16(resident + 0x2f0e + townOffset);
			if (!divisor) return false;
			uint16 remainder = numerator % divisor;
			uint16 hitPoints = numerator / divisor;
			if (classId == 3 || classId == 6 || classId == 5) remainder = 0;
			if (remainder) ++hitPoints;
			byte modifier;
			if (!trainingAttributeModifier(resident, resident[record + 0x27], modifier)) return false;
			if (modifier > 0xef) modifier = 0;
			hitPoints = uint16(hitPoints + modifier);
			WRITE_LE_UINT16(resident + record + 0x60, uint16(READ_LE_UINT16(resident + record + 0x60) + hitPoints));
			WRITE_LE_UINT16(resident + record + 0x74, uint16(READ_LE_UINT16(resident + record + 0x74) + hitPoints));
			WRITE_LE_UINT16(resident + record + 0x5e, uint16(READ_LE_UINT16(resident + record + 0x5e) + hitPoints));
			if ((classId == 1 || classId == 2 || classId == 3 || classId == 4) &&
				!applyTrainingSpellGain(resident, residentSize, record, gainedSpellLevel)) return false;
			services.setTrainingCursor(20, 19); services.writeTrainingString(0x2fb5); services.writeTrainingNumber(hitPoints);
			services.setTrainingCursor(20, 20); services.writeTrainingString(0x2fc1);
			if (gainedSpellLevel) { services.setTrainingCursor(20, 21); services.writeTrainingString(0x2fcd); }
			services.clearTrainingCells(7, 19, 15, 19); services.setTrainingCursor(7, 19);
			services.writeTrainingGold(READ_LE_UINT32(resident + record + 0x66));
		}
	} else {
		services.setTrainingCursor(18, 19); services.writeTrainingString(0x2f70);
		services.setTrainingCursor(18, 20); services.writeTrainingString(0x2f84);
	}
	return services.advanceTrainingAnimation();
}

static bool trainingRecord(const byte *resident, uint16 index, uint16 &record, int16 &roster) {
	const uint16 partyOffset = uint16(0x416 + index * 2);
	if (partyOffset == 0xffff)
		return false;
	roster = int16(READ_LE_UINT16(resident + partyOffset));
	record = uint16(0x7e20 + int32(roster) * 0x82);
	return uint(record) + 0x81 < 0x10000;
}

bool WorldData::removePartyRosterSlot(byte *resident, uint residentSize, uint16 slot) {
	if (!resident || residentSize < 0x428) return false;
	uint16 index = 0;
	while (index < 8 && READ_LE_UINT16(resident + 0x416 + index * 2) != slot) ++index;
	if (index == 8) return true;
	WRITE_LE_UINT16(resident + 0x416 + index * 2, 0xffff);
	while (index != 7) {
		WRITE_LE_UINT16(resident + 0x416 + index * 2, READ_LE_UINT16(resident + 0x416 + (index + 1) * 2));
		++index;
	}
	WRITE_LE_UINT16(resident + 0x424, 0xffff);
	WRITE_LE_UINT16(resident + 0x426, uint16(READ_LE_UINT16(resident + 0x426) - 1));
	return true;
}

bool WorldData::processRest(byte *resident, uint residentSize, RestServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	resident[0x430] = 1;
	services.setRestDisplayPage(0);
	if (resident[0x59c8] & 8) { services.drawTrapMessage(0x2a5c); return true; }
	services.drawTrapMessage(0x2a6b);
	uint16 key;
	do { if (!services.readRestKey(resident[0x39d] == 0, key)) return false; } while (key != 'Y' && key != 'N');
	if (key == 'N') { services.redrawTrapStatus(); resident[0x430] = 0; return true; }
	uint32 hirelingGold = 0;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
		uint16 record; int16 roster;
		if (!trainingRecord(resident, i, record, roster)) return false;
		if (roster >= 24) hirelingGold += READ_LE_UINT32(resident + record + 0x66);
	}
	bool paid;
	if (!deductPartyGold(resident, residentSize, hirelingGold, paid)) return false;
	if (!paid) { services.drawTrapMessage(0x2a7c); return true; }
	const byte oldLatch = resident[0x414];
	resident[0x414] = 0;
	if (resident[0x59c8] < 0x80 && !resident[0x3da] && !oldLatch) {
		uint16 roll;
		if (!residentRandomRange(resident, 1, 50, roll)) return false;
		if (roll == 2) {
			for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
				uint16 record; int16 roster;
				if (!trainingRecord(resident, i, record, roster)) return false;
				if (resident[record + 0x26] < 0x80) resident[record + 0x26] |= 0x10;
			}
			resident[0x415] = 3; resident[0x508] = 0;
			for (uint16 i = 0; i < 11; ++i) resident[0x9680 + i] = 0;
			return services.startRestEncounter();
		}
	}
	resident[0x3da] = resident[0x3d9] = resident[0x3d8] = 0;
	resident[0x3d7] = resident[0x3d6] = resident[0x3d5] = 0;
	resident[0x3e1] = resident[0x3e0] = resident[0x3db] = 0;
	resident[0x3df] = resident[0x3de] = resident[0x3dd] = resident[0x3dc] = 0;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
		uint16 record; int16 roster;
		if (!trainingRecord(resident, i, record, roster)) return false;
		if (resident[record + 0x26] >= 0x80) continue;
		resident[record + 0x26] &= 0x0d;
		if (resident[record + 0x21] > 79) {
			uint16 roll;
			if (!residentRandomRange(resident, 1, 100, roll)) return false;
			if (int16(roll) < 50) resident[record + 0x26] = 0x81;
		}
		if (!READ_LE_UINT16(resident + record + 0x5e)) WRITE_LE_UINT16(resident + record + 0x5e, 1);
		const uint16 maximum = (resident[record + 0x26] & 8) ?
			READ_LE_UINT16(resident + record + 0x74) >> 1 : READ_LE_UINT16(resident + record + 0x60);
		WRITE_LE_UINT16(resident + record + 0x74, maximum);
		if (resident[record + 0x25]) {
			--resident[record + 0x25];
			if (!(resident[record + 0x26] & 4)) WRITE_LE_UINT16(resident + record + 0x5e, maximum);
			if (resident[record + 0x23]) {
				const byte classId = resident[record + 0x0f];
				const byte attribute = resident[record + ((classId == 4 || classId == 2) ? 0x11 : 0x12)];
				byte modifier;
				if (!trainingAttributeModifier(resident, attribute, modifier)) return false;
				if (modifier > 0xf1) modifier = 0;
				WRITE_LE_UINT16(resident + record + 0x5a, uint16(resident[record + 0x20] * (uint16(modifier) + 3)));
			}
			resident[record + 0x6b] = resident[record + 0x10]; resident[record + 0x6f] = resident[record + 0x14];
			resident[record + 0x6d] = resident[record + 0x12]; resident[record + 0x6c] = resident[record + 0x11];
			resident[record + 0x71] = resident[record + 0x20]; resident[record + 0x72] = resident[record + 0x23];
			resident[record + 0x6e] = resident[record + 0x13]; resident[record + 0x73] = resident[record + 0x27];
			resident[record + 0x70] = resident[record + 0x15];
			WRITE_LE_UINT16(resident + record + 0x58, READ_LE_UINT16(resident + record + 0x5a));
		}
	}
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
		uint16 record; int16 roster; byte bonus;
		if (!trainingRecord(resident, i, record, roster) || !trainingAttributeModifier(resident, resident[record + 0x13], bonus)) return false;
		if (bonus >= 0xf0) bonus = 0;
		const uint16 armor = uint16(resident[record + 0x1f]) + bonus;
		resident[record + 0x24] = armor >= 0x100 ? 0xff : byte(armor);
	}
	if (!services.advanceRestTime(85)) return false;
	if (int16(READ_LE_UINT16(resident + 0x3ca)) != 9) {
		uint16 roll;
		if (!residentRandomRange(resident, 1, 60, roll)) return false;
		if (int16(roll) < 10) {
			WRITE_LE_UINT16(resident + 0x3ca, 9);
			if (!services.restMapTransition(0, 0xff, 0xff)) return false;
			resident[0x42e] = 1; resident[0x39b] = 1;
		}
	}
	services.redrawRestParty(); services.drawTrapMessage(0x2a3e);
	return true;
}

uint16 WorldData::getMapRewardIndex(const byte *resident) {
	if (resident[0x39c] == 0) return 0;
	if (resident[0x39c] == 3) return 1;
	if (resident[0x39c] == 1) return 2;
	if (resident[0x39c] == 6 || resident[0x39c] == 4) return 3;
	return 4;
}

bool WorldData::applyTrapDamage(byte *resident, uint residentSize, uint16 member, byte resistance) {
	if (!resident || residentSize < 0x10000) return false;
	uint16 damage = READ_LE_UINT16(resident + 0x2946 + getMapRewardIndex(resident) * 2);
	byte shifts = resident[0x599a];
	while (shifts--) damage = uint16(damage << 1);
	uint16 record; int16 roster;
	if (!trainingRecord(resident, member, record, roster)) return false;
	byte reduction = 1, magicResistance = 1;
	return applyCharacterDamage(resident, residentSize, record, damage, reduction, magicResistance, resistance);
}

bool WorldData::applyPartyTrap(byte *resident, uint residentSize, byte variant, uint16 triggeringMember,
		TrapServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	services.playRewardSound(0); services.playRewardSound(1); services.playRewardSound(0);
	if (!services.waitTrapKey(100)) return false;
	uint16 record; int16 roster;
	if (!trainingRecord(resident, triggeringMember, record, roster)) return false;
	if ((resident[record + 0x0f] == 6 || resident[record + 0x0f] == 5) &&
			!applyTrapDamage(resident, residentSize, triggeringMember, byte(variant - 1))) return false;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i)
		if (!applyTrapDamage(resident, residentSize, i, byte(variant - 1))) return false;
	return true;
}

bool WorldData::showRandomTrap(byte *resident, uint residentSize, uint16 &variant, TrapServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	services.drawTrapMessage(0x2950); services.clearTrainingRegion(0);
	uint16 roll;
	if (!residentRandomRange(resident, 1, 100, roll)) return false;
	variant = byte(roll) & 3;
	const uint16 pair = uint16(0x28f2 + variant * 4 + getMapRewardIndex(resident) * 16);
	services.setTrainingCursor(1, 19); services.writeTrainingString(READ_LE_UINT16(resident + pair));
	services.setTrainingCursor(1, 20); services.writeTrainingString(READ_LE_UINT16(resident + uint16(pair + 2)));
	services.playRewardSound(0); services.playRewardSound(1); services.playRewardSound(0);
	return true;
}

bool WorldData::animateTrap(byte *resident, uint residentSize, uint16 triggeringMember, TrapServices &services) {
	uint16 variant;
	if (!showRandomTrap(resident, residentSize, variant, services)) return false;
	const uint16 frame = byte(byte(variant) * 2 + 4);
	for (uint16 count = 3; count; --count) {
		if (!services.drawTrapFrame(frame, 64, 32) || !services.waitTrapTicks(100) ||
				!services.drawTrapFrame(frame + 1, 64, 32) || !services.waitTrapTicks(100) ||
				!services.drawTrapFrame(0, 64, 32) || !services.waitTrapTicks(300)) return false;
	}
	return applyPartyTrap(resident, residentSize, byte(variant), triggeringMember, services);
}

bool WorldData::openPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion,
		TrapServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	if (trap != 0xff) {
		uint16 selected;
		if (!services.selectTrapMember(selected)) return false;
		if (selected == 0x1b) { services.redrawTrapStatus(); completion = 0; return true; }
		uint16 record; int16 roster;
		if (!trainingRecord(resident, selected, record, roster)) return false;
		const byte thievery = resident[record + 0x1e];
		uint16 roll;
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		if ((byte(roll) > 96 || thievery < byte(roll)) && trap &&
				!animateTrap(resident, residentSize, selected, services)) return false;
	}
	bool active;
	if (!hasActivePartyMember(resident, residentSize, active)) return false;
	if (active) {
		services.drawTrapMessage(0x29aa);
		if (!givePendingRewards(resident, residentSize, services)) return false;
		resident[0x50ff] = 0xfd;
		if (!services.advanceTrainingAnimation()) return false;
	}
	completion = 1;
	return true;
}

bool WorldData::disarmPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion,
		TrapServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	uint16 selected;
	if (!services.selectTrapMember(selected)) return false;
	if (selected == 0x1b) { services.redrawTrapStatus(); completion = 0; return true; }
	uint16 record; int16 roster;
	if (!trainingRecord(resident, selected, record, roster)) return false;
	const byte thievery = resident[record + 0x1e];
	uint16 roll;
	if (!residentRandomRange(resident, 1, 100, roll)) return false;
	if ((byte(roll) > 96 || thievery < byte(roll)) && trap &&
			!animateTrap(resident, residentSize, selected, services)) return false;
	uint16 ignored;
	if (!openPendingChest(resident, residentSize, 0xff, ignored, services)) return false;
	completion = 1;
	return true;
}

bool WorldData::inspectPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion,
		TrapServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	uint16 magical = 0;
	for (uint16 i = 0; i < 3; ++i)
		if (resident[0x6953 + i] || resident[0x6956 + i]) ++magical;
	services.drawTrapMessage(0x29b4);
	services.setTrainingCursor(1, 17); services.writeTrainingString(0x29b5);
	services.writeTrainingString(READ_LE_UINT16(resident + (magical ? 0x2942 : 0x2944)));
	services.writeTrainingString(0x29c8);
	services.writeTrainingString(READ_LE_UINT16(resident + (trap ? 0x2942 : 0x2944)));
	services.writeTrainingCharacter(')'); completion = 0;
	return true;
}

bool WorldData::givePendingRewards(byte *resident, uint residentSize, RewardServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	uint16 eligible = 0;
	for (int16 i = 0; i < count; ++i) {
		uint16 record; int16 roster;
		if (!trainingRecord(resident, uint16(i), record, roster)) return false;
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
		if (!trainingRecord(resident, i, record, roster)) return false;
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
				if (!trainingRecord(resident, i, recipient, roster)) return false;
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

bool WorldData::processTrainingHall(byte *resident, uint residentSize, TrainingServices &services) {
	if (!resident || residentSize < 0x10000)
		return false;
	uint16 selected = 0;
	bool redraw = true;
	resident[0x50ff] = 0xfd;
	resident[0x430] |= 6;
	services.clearTrainingRegion(0);
	for (uint16 i = 0; i < 4; ++i) {
		services.setTrainingCursor(1, byte(i + 19));
		services.writeTrainingString(READ_LE_UINT16(resident + 0x2e3c + resident[0x392] * 8 + i * 2));
	}
	if (!services.trainingStartupPrompt())
		return false;
	if (resident[0x42f]) {
		resident[0x430] |= 1;
		services.drawTrainingJunctions();
		services.drawTrainingEscape();
		services.clearTrainingRegion(2);
		services.setTrainingHighlight(true);
		services.setTrainingCursor(2, 17); services.writeTrainingString(0x2ff9);
		services.setTrainingHighlight(false);
		services.setTrainingCursor(2, 21); services.writeTrainingString(0x3006);
		uint16 record = 0, key;
		uint32 cost = 0;
		bool enoughExperience = false;
		do {
			int16 roster;
			if (redraw) {
				services.clearTrainingRegion(7);
				redraw = false;
				if (!trainingRecord(resident, selected, record, roster)) return false;
				services.clearTrainingCells(2, 18, 15, 20);
				services.setTrainingCursor(2, 18);
				services.writeTrainingCharacter(byte(selected + '1'));
				services.writeTrainingString(0x2fdc);
				services.writeTrainingString(record);
				services.setTrainingCursor(2, 19);
				services.writeTrainingString(roster < 24 ? 0x2fdf : 0x2ff3);
				services.writeTrainingGold(READ_LE_UINT32(resident + record + 0x66));
				if (roster < 24) { services.setTrainingCursor(2, 20); services.writeTrainingString(0x2fe5); }
				byte target = resident[record + 0x20];
				if (target != 255) ++target;
				uint32 required;
				if (!getTrainingExperience(resident, residentSize, record, required)) return false;
				services.setTrainingCursor(17, 18); services.writeTrainingString(0x3013); services.writeTrainingNumber(target);
				const uint32 experience = READ_LE_UINT32(resident + record + 0x62);
				enoughExperience = experience >= required;
				services.setTrainingCursor(17, 20);
				if (!enoughExperience) {
					services.writeTrainingString(0x3024); services.writeTrainingGold(required - experience);
					services.setTrainingCursor(21, 21); services.writeTrainingString(0x3030);
				} else {
					if (!calculateTrainingCost(resident, residentSize, record, int16(selected), cost)) return false;
					services.writeTrainingString(0x3041);
					if (!cost) services.writeTrainingString(0x3051); else services.writeTrainingGold(cost);
					services.setTrainingCursor(17, 21); services.writeTrainingString(0x3056);
				}
			}
			if (!services.readTrainingKey(key)) return false;
			const uint16 partyOffset = uint16(0x416 + selected * 2);
			if (partyOffset == 0xffff) return false;
			if (key == 'G' && int16(READ_LE_UINT16(resident + partyOffset)) < 24) {
				if (!services.gatherTrainingGold(selected)) return false;
				services.setTrainingCursor(7, 19); services.writeTrainingGold(READ_LE_UINT32(resident + record + 0x66));
			} else if (key == 'T' && enoughExperience) {
				if (!trainCharacter(resident, residentSize, record, cost, services)) return false;
				redraw = true;
			} else if (key != 0x1b) {
				const int16 index = int16(uint16(key - '1'));
				if (index >= 0 && index < int16(READ_LE_UINT16(resident + 0x426))) {
					redraw = true; selected = uint16(index);
				}
			}
		} while (key != 0x1b);
		services.drawTrainingSeparator();
	}
	services.finishTrainingRegions();
	return true;
}

uint32 g_animationRandomDraws = 0;
uint32 g_animationDepth = 0;

bool WorldData::isAnimationActive() {
	return g_animationDepth != 0;
}

uint32 WorldData::getAnimationRandomDraws() {
	return g_animationRandomDraws;
}

static bool residentRandomRange(byte *resident, uint16 first, uint16 last, uint16 &result) {
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	const bool valid = rng.range(first, last, result);
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	return valid;
}

static bool waitPlayAnimation(byte *resident, uint16 &key, PlayAnimationServices &services) {
	while (resident[0x50f8]) {
		--resident[0x50f8];
		if (!services.waitAnimationTick(key)) return false;
		if (key) return true;
	}
	key = 0;
	return true;
}

static bool drawAnimationSequence(byte *resident, byte sequence, uint16 &ax, PlayAnimationServices &services) {
	uint16 cursor = READ_LE_UINT16(resident + 0x50fd);
	if (cursor == 0xffff) {
		if (!sequence) return false;
		cursor = 0x9e48;
		for (uint i = 0; i < sequence; ++i) {
			uint searched = 0;
			while (resident[cursor++] != 0xff) {
				if (++searched == 0x10000) return false;
			}
		}
	}
	for (;;) {
		const byte frame = resident[cursor++];
		if (frame == 0xff) {
			WRITE_LE_UINT16(resident + 0x50fd, 0xffff);
			ax = 0;
			return true;
		}
		const uint16 selected = int8(frame) >= int8(resident[0x9f76]) ? 0 : frame;
		if (!services.drawAnimationFrame(selected, READ_LE_UINT16(resident + 0x50f9), READ_LE_UINT16(resident + 0x50fb)))
			return false;
		resident[0x50f8] = resident[cursor++];
		if (!waitPlayAnimation(resident, ax, services)) return false;
		if (resident[0x50ff] == 0xff || ax) return true;
	}
}

bool WorldData::processPlayAnimationStep(byte *resident, uint residentSize, uint16 &ax, PlayAnimationServices &services) {
	struct AnimationDepth {
		AnimationDepth() { ++g_animationDepth; }
		~AnimationDepth() { --g_animationDepth; }
	} animationDepth;
	if (!resident || residentSize < 0x10000) return false;
	WRITE_LE_UINT16(resident + 0x50f9, resident[0x3ce] == 2 ? 0x10 : 0x40);
	WRITE_LE_UINT16(resident + 0x50fb, resident[0x3ce] == 2 ? 0x0c : 0x20);
	if (READ_LE_UINT16(resident + 0x9f7c) == 0xffff) {
		resident[0x50f8] = 0;
		WRITE_LE_UINT16(resident + 0x50fd, 0xffff);
		WRITE_LE_UINT16(resident + 0x9f7c, 0);
	}
	if (resident[0x50f8]) {
		if (!waitPlayAnimation(resident, ax, services)) return false;
		if (ax) return true;
	}
	for (;;) {
		if (READ_LE_UINT16(resident + 0x50fd) == 0xffff) {
			uint16 cursor = READ_LE_UINT16(resident + 0x9f7c);
			byte sequence = resident[uint16(0x9e48 + cursor)];
			if (sequence == 0xff) {
				if (resident[0x50ff] != 0xfd) {
					ax = (ax & 0xff00) | 0xff;
					return true;
				}
				WRITE_LE_UINT16(resident + 0x9f7c, 0);
				sequence = resident[0x9e48];
			}
			ax = (ax & 0xff00) | sequence;
			if (sequence & 0x80) {
				++g_animationRandomDraws;
				if (!residentRandomRange(resident, 1, sequence & 0x7f, ax)) return false;
			}
		}
		if (!drawAnimationSequence(resident, byte(ax), ax, services)) return false;
		if (resident[0x50ff] != 0xfd) return true;
		uint16 cursor = READ_LE_UINT16(resident + 0x9f7c);
		++cursor;
		const byte delay = resident[uint16(0x9e48 + cursor)];
		WRITE_LE_UINT16(resident + 0x9f7c, uint16(cursor + 1));
		if (ax) return true;
		resident[0x50f8] = delay;
		if (!waitPlayAnimation(resident, ax, services)) return false;
		if (ax) return true;
	}
}

bool WorldData::getResidentTerrainImage(const byte *resident, uint residentSize, byte code, byte &image) {
	if (!resident || residentSize <= 0x39c)
		return false;
	if (code >= 0x80) {
		image = 0x4b;
		return true;
	}
	static const uint16 offsets[] = {0x164c, 0x167c, 0x16ac, 0x1662, 0x1694, 0x16ac, 0x1694};
	const byte type = resident[0x39c];
	if (type >= ARRAYSIZE(offsets))
		return false;
	const uint address = offsets[type] + byte(code - 1);
	if (address >= residentSize)
		return false;
	image = resident[address];
	return true;
}

bool WorldData::applyCharacterDamage(byte *resident, uint residentSize, uint16 record, uint16 damage,
		byte &reductionFlag, byte &magicFlag, byte &resistanceKind) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (resident[uint16(record + 0x26)] >= 0x80)
		return true;
	uint16 roll;
	if (magicFlag) {
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		if (byte(resident[uint16(record + 0x16)] + resident[0x3d6]) >= byte(roll)) return true;
	}
	magicFlag = 0;
	if (reductionFlag) {
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		bool reduce = byte(roll) >= 95;
		if (byte(roll) > 5 && byte(roll) < 95) {
			const byte level = resident[uint16(record + 0x20)];
			if (!residentRandomRange(resident, 1, uint16(level + 20), roll)) return false;
			const byte luck = resident[uint16(record + 0x15)];
			uint16 offset = 0x4d84;
			byte modifier = 0xfd;
			uint count = 0;
			while (resident[offset] < luck) {
				++offset; ++modifier;
				if (++count == 0x10000) return false;
			}
			byte adjusted = byte(level + modifier);
			if (adjusted < level) adjusted = 2;
			reduce = byte(roll) <= adjusted;
		}
		if (reduce) damage >>= 1;
	}
	const byte kind = resistanceKind;
	if (kind != 3 && kind != 0xff) {
		const uint16 resistanceOffset = kind == 1 ? 0x17 : kind == 2 ? 0x1c : kind == 0 ? 0x18 : uint16(kind + 0x11);
		const byte resistance = byte(resident[0x3d7] + resident[uint16(record + resistanceOffset)]);
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		if (resistance >= byte(roll)) damage >>= 2;
		else resistanceKind = 0;
	}
	const uint16 condition = uint16(record + 0x26);
	const uint16 health = uint16(record + 0x5e);
	const uint16 hp = resident[health] | (uint16(resident[uint16(health + 1)]) << 8);
	if (damage) {
		resident[condition] &= 0xef;
		if (resident[condition] & 0x40) {
			resident[condition] = 0x81;
			resident[health] = resident[uint16(health + 1)] = 0;
		} else if (hp <= damage) {
			resident[condition] |= 0x40;
			resident[health] = resident[uint16(health + 1)] = 0;
		} else {
			const uint16 remaining = hp - damage;
			resident[health] = byte(remaining);
			resident[uint16(health + 1)] = byte(remaining >> 8);
		}
	}
	WRITE_LE_UINT16(resident + 0x9fd4, damage);
	return true;
}

static bool readResource(const char *lower, const char *upper, Common::Array<byte> &data) {
	Common::File file;
	if (!file.open(lower) && !file.open(upper))
		return false;
	data.resize(file.size());
	return !data.empty() && file.read(data.data(), data.size()) == data.size();
}

bool WorldData::loadMonsterRecords(Common::Array<byte> &records) {
	Common::Array<byte> compressed;
	records.clear();
	if (!readResource("monsters.dat", "MONSTERS.DAT", compressed) || compressed.size() < 4)
		return false;
	const uint32 expectedSize = READ_LE_UINT32(compressed.data());
	records = ImageResource::decompressLzw(compressed.data() + 4, compressed.size() - 4);
	return records.size() == expectedSize && records.size() >= 256 * 26;
}

bool WorldData::loadResidentItemRecords(byte *resident, uint residentSize) {
	Common::Array<byte> items;
	if (!resident || residentSize < 0x7d60 || !readResource("items.dat", "ITEMS.DAT", items) || items.size() < 256 * 20)
		return false;
	Common::copy(items.begin(), items.begin() + 256 * 20, resident + 0x6960);
	return true;
}

bool WorldData::decodeStringBank(byte *resident, uint residentSize, byte bank,
		const byte *data, uint dataSize) {
	static const uint16 starts[] = {0x0000, 0x063c, 0x0f5c, 0x1286, 0x1844};
	if (!resident || residentSize < 0x10000 || !data || bank >= ARRAYSIZE(starts) || starts[bank] >= dataSize)
		return false;
	const uint available = dataSize - starts[bank];
	const uint length = MIN<uint>(available, 0x960);
	if (length < 0x960) {
		if (bank != 4) return false;
		uint terminators = 0;
		for (uint i = 0; i < length; ++i)
			if (data[starts[bank] + i] == 1) ++terminators;
		if (terminators < 72) return false;
	}
	for (uint i = 0; i < length; ++i) {
		const byte value = byte(data[starts[bank] + i] + 0x1c);
		resident[0xa06e + i] = value == 0x1d ? 0 : value;
	}
	WRITE_LE_UINT16(resident + 0x52f2, 0);
	return true;
}

bool WorldData::loadStringBank(byte *resident, uint residentSize, byte bank) {
	Common::Array<byte> compressed;
	if (!readResource("str.dat", "STR.DAT", compressed) || compressed.size() < 4) return false;
	const uint32 expectedSize = READ_LE_UINT32(compressed.data());
	const Common::Array<byte> data = ImageResource::decompressLzw(compressed.data() + 4, compressed.size() - 4);
	return data.size() == expectedSize && decodeStringBank(resident, residentSize, bank, data.data(), data.size());
}

bool WorldData::load() {
	Common::Array<byte> compressedAttributes;
	_attributes.clear();
	_mapFile.clear();
	if (!readResource("attrib.dat", "ATTRIB.DAT", compressedAttributes) ||
			compressedAttributes.size() < 4 || !readResource("map.dat", "MAP.DAT", _mapFile))
		return false;
	const uint32 expectedSize = READ_LE_UINT32(compressedAttributes.data());
	_attributes = ImageResource::decompressLzw(compressedAttributes.data() + 4,
		compressedAttributes.size() - 4);
	return _attributes.size() == expectedSize;
}

bool WorldData::loadMapLayer(byte mapIndex, uint layerOffset, byte *destination) const {
	const uint index = mapIndex & 0x3f;
	if (!destination || (layerOffset != 0 && layerOffset != 0x100) || _mapFile.size() < 2)
		return false;
	const uint tableSize = READ_LE_UINT16(_mapFile.data());
	if (tableSize > _mapFile.size() || index * 2 + 2 > tableSize)
		return false;
	const uint offset = READ_LE_UINT16(&_mapFile[index * 2]);
	if (offset + 4 > _mapFile.size())
		return false;
	const Common::Array<byte> decoded = ImageResource::decompressLzw(
		&_mapFile[offset + 4], _mapFile.size() - offset - 4);
	if (decoded.size() != 0x200)
		return false;
	Common::copy(decoded.begin() + layerOffset, decoded.begin() + layerOffset + 0x100, destination);
	return true;
}

bool WorldData::loadMapEvents(byte mapIndex, bool outdoor, Common::Array<byte> &events) const {
	Common::Array<byte> file;
	events.clear();
	if (!readResource(outdoor ? "eventso.dat" : "eventsi.dat",
			outdoor ? "EVENTSO.DAT" : "EVENTSI.DAT", file) || file.size() < 0x11c || mapIndex >= 71)
		return false;
	const uint32 offset = READ_LE_UINT32(&file[mapIndex * 4]);
	if (offset > file.size() || file.size() - offset < 4)
		return false;
	const uint expectedSize = READ_LE_UINT16(&file[offset]);
	events = ImageResource::decompressLzw(&file[offset + 4], file.size() - offset - 4);
	return events.size() == expectedSize;
}

const byte *WorldData::attributesForMap(byte mapIndex) const {
	const uint offset = uint(mapIndex) * 0x40;
	return offset + 0x40 <= _attributes.size() ? &_attributes[offset] : nullptr;
}

MapBoundaryResult WorldData::resolveMapBoundary(byte x, byte y, const byte neighbors[4]) {
	byte target = 0xff;
	if (x == 0x10)
		target = neighbors[1];
	else if (x == 0xff)
		target = neighbors[3];
	else if (y == 0x10)
		target = neighbors[0];
	else if (y == 0xff)
		target = neighbors[2];
	if (target == 0xff)
		return {false, target, x, y};
	return {true, target, byte(x & 0x0f), byte(y & 0x0f)};
}

int16 WorldData::getMovementBlockReason(byte currentFlags, byte facingMask, byte facingShift,
		bool outdoor, const byte lookaheadTiles[2], const byte terrainClassTable[32], int16 skill11Count, int16 skill13Count,
		byte mapAttribute, byte waterWalk) {
	if (!(currentFlags & facingMask & 0x55))
		return -1;
	if (!outdoor) {
		const uint reason = (lookaheadTiles[0] >> (facingShift & 0x1f)) & 3;
		return reason == 3 ? 1 : reason;
	}
	for (int i = 1; i >= 0; --i) {
		const byte terrain = terrainClassTable[lookaheadTiles[i] & 0x1f];
		if (terrain == 1 || terrain == 3)
			return (terrain == 1 ? skill11Count : skill13Count) < 2 ? 5 : -1;
		if (terrain == 4 && mapAttribute == 10)
			return waterWalk ? -1 : 6;
	}
	return -1;
}

bool WorldData::getResidentBlockReason(const byte *resident, uint residentSize, int16 &reason) {
	if (!resident || residentSize <= 0x59cb)
		return false;
	const byte flags = resident[0x59c8];
	const byte mask = resident[0x59c6];
	const bool outdoor = resident[0x39d] != 0;
	int16 skill11 = 0, skill13 = 0;
	if ((flags & mask & 0x55) && outdoor) {
		byte skill = 0;
		for (int i = 1; i >= 0; --i) {
			const byte terrain = resident[0x52b2 + (resident[0x59ca + i] & 0x1f)];
			if (terrain == 1 || terrain == 3) {
				skill = terrain == 1 ? 0x0b : 0x0d;
				break;
			}
			if (terrain == 4 && resident[0x16da] == 10)
				break;
		}
		if (skill) {
			const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
			if (partyCount > 8)
				return false;
			int16 count = 0;
			for (int i = 0; i < partyCount; ++i) {
				const uint slot = READ_LE_UINT16(resident + 0x416 + i * 2);
				const uint record = 0x7e20 + slot * 0x82;
				if (slot >= 48 || record + 0x82 > residentSize)
					return false;
				if (resident[record + 0x26] <= 0x80) {
					const byte packed = resident[record + 0x50];
					count += (packed & 15) == skill;
					count += (packed >> 4) == skill;
				}
			}
			if (skill == 0x0b)
				skill11 = count;
			else
				skill13 = count;
		}
	}
	reason = getMovementBlockReason(flags, mask, resident[0x59c7], outdoor, resident + 0x59ca,
		resident + 0x52b2, skill11, skill13, resident[0x16da], resident[0x3d9]);
	return true;
}

bool WorldData::selectOutdoorTerrain(const byte *resident, uint residentSize, OutdoorTerrainSelection &selection) {
	if (!resident || residentSize <= 0x598a)
		return false;
	byte kind = resident[0x598a] & 15;
	if (kind == resident[0x16da]) {
		selection = {true, kind, READ_LE_UINT16(resident + 0x37a) != 0 || READ_LE_UINT16(resident + 0x37c) != 0};
		return true;
	}
	const byte mapId = resident[0x392];
	if (mapId >= 0x29 && mapId <= 0x2c)
		kind = resident[0x16dc + mapId - 0x29];
	uint resourceOffset = 0;
	switch (kind) {
	case 9: resourceOffset = 0x4f8; break;
	case 10: resourceOffset = 0x4fa; break;
	case 11: resourceOffset = 0x4fe; break;
	case 12: resourceOffset = 0x4fc; break;
	default: break;
	}
	selection = {false, kind, resourceOffset && READ_LE_UINT16(resident + resourceOffset) != 0};
	return true;
}

bool WorldData::advanceTime(int16 ticks, byte *resident, uint residentSize, byte *roster,
		uint rosterSize, const uint16 *partySlots, uint partySlotCount, int16 partyCount,
		WorldTimeChanges &changes, WorldTimeServices *services) {
	if (!resident || residentSize <= 0x59c8)
		return false;
	const uint16 index = READ_LE_UINT16(resident + 0x3ca);
	const uint16 dayOffset = uint16(0x3a2 + index * 2);
	const uint16 yearOffset = uint16(0x3b6 + index * 2);
	const int16 nextTicks = int16(uint16(READ_LE_UINT16(resident + 0x3cc) + uint16(ticks)));
	const bool advanceDay = nextTicks >= 256;
	if (advanceDay) {
		if (index >= 10)
			return false;
		if (uint(dayOffset) + 1 >= residentSize || uint(yearOffset) + 1 >= residentSize)
			return false;
		if (partyCount > 0 && (!roster || !partySlots || uint(partyCount) > partySlotCount))
			return false;
		for (int i = 0; i < partyCount; ++i) {
			if (partySlots[i] >= 48 || uint(partySlots[i]) * 0x82 + 0x82 > rosterSize)
				return false;
		}
	}
	changes = {false, false, advanceDay};
	if (ticks == 1 && (resident[0x59c8] & 0x20) && resident[0x3d5]) {
		--resident[0x3d5];
		changes.redrawSidePanel = true;
		if (services && !services->redrawLightEffectPanel())
			return false;
	}
	WRITE_LE_UINT16(resident + 0x3cc, uint16(nextTicks));
	if (!advanceDay)
		return true;
	const uint16 day = uint16(READ_LE_UINT16(resident + dayOffset) + 1);
	WRITE_LE_UINT16(resident + dayOffset, day);
	WRITE_LE_UINT16(resident + 0x3cc, uint16(nextTicks % 256));
	for (int i = 0; i < partyCount; ++i) {
		byte *record = roster + uint(partySlots[i]) * 0x82;
		if (++record[0x22] >= 181) {
			++record[0x21];
			record[0x22] = 1;
		}
	}
	if (day == 60 || day == 120 || day == 180)
		resident[0x3f4] = resident[0x3f5] = 0;
	if (int16(READ_LE_UINT16(resident + dayOffset)) > 180) {
		WRITE_LE_UINT16(resident + dayOffset, 1);
		const uint16 year = READ_LE_UINT16(resident + yearOffset);
		if (year != 999)
			WRITE_LE_UINT16(resident + yearOffset, uint16(year + 1));
		resident[0x3ea] = 0;
	}
	changes.redrawDate = ticks == 1 && !resident[0x39a];
	return true;
}

bool WorldData::tickMovementEffects(byte *resident, uint residentSize, bool &redrawSidePanel) {
	if (!resident || residentSize <= 0x3e1)
		return false;
	const uint timerOffset = resident[0x39d] ? 0x3e0 : 0x3e1;
	const bool hadEffect = (resident[0x3d8] | resident[0x3d9] | resident[0x3da] | resident[timerOffset]) != 0;
	if (resident[timerOffset])
		--resident[timerOffset];
	redrawSidePanel = !resident[0x3ce] && hadEffect;
	return true;
}

bool WorldData::clearPendingTreasure(byte *resident, uint residentSize) {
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

bool WorldData::applyPartyRetreat(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
	if (!resident[0x9fc8]) {
		if (partyCount > 8)
			return false;
		for (int i = 0; i < partyCount; ++i)
			if (READ_LE_UINT16(resident + 0x416 + i * 2) >= 48)
				return false;
	}
	resident[0x393] = resident[0x5994] & 0x0f;
	resident[0x394] = resident[0x5994] >> 4;
	if (!clearPendingTreasure(resident, residentSize))
		return false;
	WRITE_LE_UINT16(resident + 0x412, READ_LE_UINT16(resident + 0x412) + 1);
	WRITE_LE_UINT16(resident + 0x6050, 1);
	if (!resident[0x9fc8]) {
		for (int i = 0; i < partyCount; ++i) {
			const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
			byte &condition = resident[0x7e20 + slot * 0x82 + 0x26];
			if (condition >= 0x10)
				condition = 0x81;
		}
	}
	return true;
}

static bool movementFacing(byte facing, byte &mask, byte &shift, int8 &dx, int8 &dy) {
	switch (facing) {
	case 'N': mask = 0xc0; shift = 6; dx = 0; dy = 1; return true;
	case 'E': mask = 0x30; shift = 4; dx = 1; dy = 0; return true;
	case 'S': mask = 0x0c; shift = 2; dx = 0; dy = -1; return true;
	case 'W': mask = 0x03; shift = 0; dx = -1; dy = 0; return true;
	default: return false;
	}
}

bool WorldData::handleDirtyRegions(byte *resident, uint residentSize, DirtyRegionServices &services) {
	if (!resident || residentSize <= 0x9f84)
		return false;
	services.resetViewport();
	resident[0x9f84] = 0xff;
	services.reloadMapResources();
	if ((resident[0x430] & 3) == 3) {
		services.setTextColor(resident[0x33e]);
		services.drawStatusSeparator();
		services.setTextColor(resident[0x346]);
	}
	if (resident[0x430] & 1)
		services.drawStatusBar();
	if (resident[0x430] & 2)
		services.drawPartyList();
	if (resident[0x430] & 4) {
		services.drawPlayView();
		services.copyPlayView();
	}
	resident[0x430] = 0;
	return true;
}

static uint16 partyRosterSlot(const byte *resident, uint16 partyIndex) {
	return READ_LE_UINT16(resident + uint16(0x416 + partyIndex * 2));
}

static bool sharePartyResource(byte *resident, uint residentSize, uint16 recipient, bool food) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count <= 0 || count > 8)
		return false;
	uint16 members[8];
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		members[i] = 0x7e20 + slot * 0x82 + (food ? 0x25 : 0x5c);
	}
	const uint16 recipientSlot = partyRosterSlot(resident, recipient);
	if (recipientSlot >= 48)
		return false;
	uint32 total = 0;
	for (int i = 0; i < count; ++i)
		total += food ? resident[members[i]] : READ_LE_UINT16(resident + members[i]);
	const uint16 share = total / count;
	for (int i = 0; i < count; ++i) {
		if (food) resident[members[i]] = byte(share);
		else WRITE_LE_UINT16(resident + members[i], share);
	}
	const uint16 address = 0x7e20 + recipientSlot * 0x82 + (food ? 0x25 : 0x5c);
	const uint16 remainder = total - share * count;
	if (food) resident[address] += byte(remainder);
	else WRITE_LE_UINT16(resident + address, READ_LE_UINT16(resident + address) + remainder);
	return true;
}

bool WorldData::sharePartyGems(byte *resident, uint residentSize, uint16 recipient) {
	return sharePartyResource(resident, residentSize, recipient, false);
}

bool WorldData::sharePartyFood(byte *resident, uint residentSize, uint16 recipient) {
	return sharePartyResource(resident, residentSize, recipient, true);
}

static bool deductPartyResource(byte *resident, uint residentSize, uint16 cost, bool food, bool &paid) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8)
		return false;
	uint16 members[8];
	uint memberCount = 0;
	uint16 first = 0xffff;
	uint16 total = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			if (first == 0xffff) first = i;
			members[memberCount++] = 0x7e20 + slot * 0x82 + (food ? 0x25 : 0x5c);
			total += food ? resident[members[memberCount - 1]] : READ_LE_UINT16(resident + members[memberCount - 1]);
			if (food) total = byte(total);
		}
	}
	paid = total >= cost;
	resident[0x42f] = paid ? 1 : 0;
	if (!paid)
		return true;
	total -= cost;
	for (uint i = 0; i < memberCount; ++i) {
		if (food) resident[members[i]] = byte(total);
		else WRITE_LE_UINT16(resident + members[i], total);
		total = 0;
	}
	return sharePartyResource(resident, residentSize, first, food);
}

bool WorldData::deductPartyGems(byte *resident, uint residentSize, uint16 cost, bool &paid) {
	return deductPartyResource(resident, residentSize, cost, false, paid);
}

bool WorldData::deductPartyFood(byte *resident, uint residentSize, byte cost, bool &paid) {
	return deductPartyResource(resident, residentSize, cost, true, paid);
}

bool WorldData::sharePartyGold(byte *resident, uint residentSize, uint16 recipient, bool &eligible) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8)
		return false;
	const int16 recipientSlot = int16(partyRosterSlot(resident, recipient));
	eligible = recipientSlot < 24;
	if (!eligible)
		return true;
	if (recipientSlot < 0)
		return false;
	uint16 members[8];
	uint memberCount = 0;
	uint32 total = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			members[memberCount++] = 0x7e20 + slot * 0x82 + 0x66;
			total += READ_LE_UINT32(resident + members[memberCount - 1]);
		}
	}
	if (memberCount > 1) {
		const uint32 share = total / memberCount;
		const uint32 remainder = total - share * memberCount;
		for (uint i = 0; i < memberCount; ++i)
			WRITE_LE_UINT32(resident + members[i], share);
		const uint16 recipientAddress = 0x7e20 + recipientSlot * 0x82 + 0x66;
		WRITE_LE_UINT32(resident + recipientAddress, READ_LE_UINT32(resident + recipientAddress) + remainder);
	}
	return true;
}

bool WorldData::deductPartyGold(byte *resident, uint residentSize, uint32 cost, bool &paid) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8)
		return false;
	uint16 eligible[8];
	uint eligibleCount = 0;
	uint16 firstEligible = 0xffff;
	uint32 total = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			if (firstEligible == 0xffff)
				firstEligible = i;
			eligible[eligibleCount++] = 0x7e20 + slot * 0x82 + 0x66;
			total += READ_LE_UINT32(resident + eligible[eligibleCount - 1]);
		}
	}
	paid = total >= cost;
	resident[0x42f] = paid ? 1 : 0;
	if (!paid)
		return true;
	total -= cost;
	for (uint i = 0; i < eligibleCount; ++i) {
		WRITE_LE_UINT32(resident + eligible[i], total);
		total = 0;
	}
	bool recipientEligible;
	return sharePartyGold(resident, residentSize, firstEligible, recipientEligible);
}

bool WorldData::resolveBribe(byte *resident, uint residentSize, uint16 amount,
		byte threshold, byte roll, uint16 &choice) {
	if (!resident || residentSize < 0x10000 || choice < '1' || choice > '3')
		return false;
	if (!amount)
		return true;
	if (choice != '2' && byte(amount) < resident[0x9680]) {
		choice = 'A';
		return true;
	}
	const uint16 preference = choice == '1' ? 0x9e1e : choice == '2' ? 0x9e1f : 0x9e20;
	bool paid = false;
	if (resident[preference] && threshold <= roll) {
		const bool valid = choice == '1' ? deductPartyFood(resident, residentSize, byte(amount), paid) :
			choice == '2' ? deductPartyGold(resident, residentSize, amount, paid) :
			deductPartyGems(resident, residentSize, amount, paid);
		if (!valid)
			return false;
	}
	choice = paid ? 'S' : 'A';
	if (paid)
		resident[0x509] = 1;
	return true;
}

bool WorldData::countPartySecondarySkill(const byte *resident, uint residentSize, byte skill, int16 &count) {
	if (!resident || residentSize < 0x10000)
		return false;
	uint16 total = 0;
	const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
	for (int16 index = 0; index < partyCount; ++index) {
		const uint16 slotAddress = uint16(0x416 + uint16(index * 2));
		const uint16 slot = resident[slotAddress] | (uint16(resident[uint16(slotAddress + 1)]) << 8);
		const uint16 record = uint16(0x7e20 + slot * 0x82);
		const byte packed = resident[uint16(record + 0x50)];
		if (resident[uint16(record + 0x26)] <= 0x80) {
			total += (packed & 15) == skill;
			total += (packed >> 4) == skill;
		}
	}
	count = int16(total);
	return true;
}

bool WorldData::hasActivePartyMember(const byte *resident, uint residentSize, bool &active) {
	if (!resident || residentSize < 0x10000)
		return false;
	active = false;
	const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
	for (int16 index = 0; index < partyCount; ++index) {
		const uint16 slotAddress = uint16(0x416 + uint16(index * 2));
		const uint16 slot = resident[slotAddress] | (uint16(resident[uint16(slotAddress + 1)]) << 8);
		const uint16 conditionAddress = uint16(0x7e20 + 0x82 * slot + 0x26);
		if ((resident[conditionAddress] & 0xe0) == 0) {
			active = true;
			break;
		}
	}
	return true;
}

byte WorldData::getPlayMapType(byte mapId) {
	static const byte types[] = {0, 3, 1, 6, 4, 5, 2};
	static const byte first[] = {0, 5, 17, 33, 41, 45, 55};
	static const byte last[] = {4, 16, 32, 40, 44, 54, 59};
	for (uint i = 0; i < ARRAYSIZE(types); ++i) {
		if (mapId >= first[i] && mapId <= last[i])
			return types[i];
	}
	return 7;
}

bool WorldData::transitionPlayMap(byte mapId, byte x, byte y, byte *resident, uint residentSize, MapTransitionServices &services) {
	if (!resident || residentSize <= 0x5994)
		return false;
	const byte type = getPlayMapType(mapId);
	const bool outdoor = type == 3 || type == 4 || type == 6;
	const bool reloadResources = outdoor ? resident[0x39d] != 1 : type != resident[0x39c];
	uint32 result = 0;
	#define TRANSITION_ACTION(action, argument) do { if (!services.performMapTransition(action, argument, result)) return false; } while (0)
	TRANSITION_ACTION(kTransitionPageZero, 0);
	if (mapId != resident[0x392]) {
		resident[0x39d] = outdoor ? 1 : 0;
		resident[0x392] = mapId;
		if (reloadResources) {
			TRANSITION_ACTION(kTransitionLoadingMessage, 0);
			TRANSITION_ACTION(kTransitionFreeResources, 0);
			TRANSITION_ACTION(kTransitionLoadResources, type);
		}
		TRANSITION_ACTION(kTransitionLoadAttributes, 0);
		if (outdoor) {
			TRANSITION_ACTION(kTransitionLoadOutdoorTerrain, 0);
			WRITE_LE_UINT32(resident + 0x37a, result);
			WRITE_LE_UINT16(resident + 0x3a0, 0xffff);
		}
		resident[0x39c] = type;
		TRANSITION_ACTION(kTransitionLoadEvents, 0);
		WRITE_LE_UINT16(resident + 0x42c, 0xffff);
		TRANSITION_ACTION(kTransitionLoadMapData, 0);
	}
	if (x == 0xff) {
		resident[0x393] = resident[0x5994] & 0x0f;
		resident[0x394] = resident[0x5994] >> 4;
	} else {
		resident[0x393] = x;
		resident[0x394] = y;
	}
	TRANSITION_ACTION(kTransitionPageOne, 0);
	TRANSITION_ACTION(kTransitionClearScreen, 4);
	TRANSITION_ACTION(kTransitionDrawFrame, 0);
	TRANSITION_ACTION(kTransitionDrawStatus, 0);
	TRANSITION_ACTION(kTransitionDrawParty, 0);
	TRANSITION_ACTION(kTransitionUpdateLookahead, 0);
	TRANSITION_ACTION(kTransitionDrawView, 0);
	TRANSITION_ACTION(resident[0x3ce] == 1 ? kTransitionDrawOutdoorPanel : kTransitionDrawIndoorPanel, 0);
	TRANSITION_ACTION(kTransitionCopyPage, 0);
	resident[0x430] = 0;
	resident[0x42e] = 1;
	TRANSITION_ACTION(kTransitionPageOne, 0);
	#undef TRANSITION_ACTION
	return true;
}

bool WorldData::processPlayLoopIteration(byte *resident, uint residentSize, PlayLoopServices &loop,
		PlayEncounterServices &encounters, PlayCommandServices &commands, bool resumeAtInput) {
	if (!resident || residentSize < 0x10000)
		return false;
	uint16 result = 0;
	#define LOOP_ACTION(action, argument) do { if (!loop.performPlayLoopAction(action, argument, result)) return false; } while (0)
	bool active;
	if (!resumeAtInput) {
		if (!hasActivePartyMember(resident, residentSize, active))
			return false;
		if (!active)
			LOOP_ACTION(kLoopResumeAfterDeath, 0);
		if (resident[0x39b] && !resident[0x430]) {
			LOOP_ACTION(kLoopDrawView, 0);
			LOOP_ACTION(kLoopCopyView, 0);
			if (resident[0x3ce] == 1) {
				LOOP_ACTION(kLoopDrawAutomap, 0);
				LOOP_ACTION(kLoopCopyAutomap, 0);
			}
			LOOP_ACTION(kLoopPageZero, 0);
			LOOP_ACTION(kLoopDrawFacing, resident[0x3cf]);
			LOOP_ACTION(kLoopPageOne, 0);
		}
		if (!processRandomEncounter(resident, residentSize, encounters))
			return false;
		while (resident[0x59c8] >= 0x80 && resident[0x42e]) {
			resident[0x42e] = 0;
			LOOP_ACTION(kLoopProcessTileEvent, 0);
		}
		if (resident[0x434] == 0xfe) {
			++resident[0x434];
			LOOP_ACTION(kLoopSearch, 0);
		}
		resident[0x395] = 0;
		WRITE_LE_UINT16(resident + 0x6050, 0);
	}
	if (!hasActivePartyMember(resident, residentSize, active))
		return false;
	if (active) {
		resident[0x39b] = 0;
		do {
			if (!resident[0x39d]) {
				LOOP_ACTION(kLoopPageZero, 0);
				LOOP_ACTION(kLoopPollIndoor, 0);
			} else {
				LOOP_ACTION(kLoopPollOutdoor, 0);
			}
		} while (!result);
		uint16 key = result;
		if (resident[uint16(0x482b + key)] & 2)
			key -= 0x20;
		if (resident[0x430])
			LOOP_ACTION(kLoopDirtyRegions, 0);
		LOOP_ACTION(kLoopPageOne, 0);
		if (!dispatchPlayCommand(key, resident, residentSize, commands))
			return false;
	}
	if (!hasActivePartyMember(resident, residentSize, active))
		return false;
	if (active && READ_LE_UINT16(resident + 0x6050)) {
		resident[0x42e] = 1;
		LOOP_ACTION(kLoopRefreshStatus, 0);
	}
	#undef LOOP_ACTION
	return true;
}

bool WorldData::processRandomEncounter(byte *resident, uint residentSize, PlayEncounterServices &services) {
	if (!resident || residentSize <= 0x968a)
		return false;
	if (resident[0x59c8] >= 0x80)
		return true;
	uint16 roll;
	if (!residentRandomRange(resident, 1, resident[0x598f], roll))
		return false;
	byte encounter = byte(roll);
	if (READ_LE_UINT16(resident + 0x6050) || resident[0x509])
		encounter = 0;
	byte encounterType = 0;
	const bool outdoor = resident[0x39d] == 1;
	const byte terrainMode = resident[0x16da];
	if (encounter == 1 && outdoor && terrainMode == 10) {
		const uint16 tileOffset = uint16(0x59d6 + resident[0x393] + uint16(resident[0x394]) * 16);
		if (tileOffset >= residentSize)
			return false;
		const byte sprite = resident[0x52b2 + (resident[tileOffset] & 0x1f)];
		if (sprite == 4) {
			if (!residentRandomRange(resident, 1, 5, roll))
				return false;
			encounterType = byte(roll);
			encounter = 2;
		} else {
			encounter = 0;
		}
	} else if (encounter != 1) {
		encounter = 0;
	}
	if (encounter) {
		for (uint i = 0; i < 11; ++i)
			resident[0x9680 + i] = 0;
		resident[0x508] = resident[0x415] = 0;
		if (encounter == 2) {
			for (uint i = 0; i < uint(6 - encounterType); ++i)
				resident[0x9680 + i] = byte(encounterType - 0x1f);
		}
		return services.startEncounter();
	}
	if (outdoor && terrainMode != 10) {
		const uint16 tileOffset = uint16(0x59d6 + resident[0x393] + uint16(resident[0x394]) * 16);
		int16 skillCount;
		if (tileOffset >= residentSize)
			return false;
		const byte sprite = resident[0x52b2 + (resident[tileOffset] & 0x1f)];
		if (sprite == 4) {
			if (!countPartySecondarySkill(resident, residentSize, 12, skillCount))
				return false;
			if (!skillCount) {
				if (!residentRandomRange(resident, 1, 60, roll))
					return false;
				if (roll < 10) {
					if (!services.showLostMessageAndWait())
						return false;
					resident[0x393] = resident[0x5994] & 15;
					resident[0x394] = resident[0x5994] >> 4;
					return services.refreshBoundary() && services.redrawScreen();
				}
			}
		}
	}
	return true;
}

bool WorldData::dispatchPlayCommand(uint16 key, byte *resident, uint residentSize, PlayCommandServices &services) {
	if (!resident || residentSize <= 0x42e)
		return false;
	#define PLAY_ACTION(action, argument) do { if (!services.performPlayCommandAction(action, argument)) return false; } while (0)
	switch (key) {
	case 0x11:
		PLAY_ACTION(kPlayQuitConfirmation, 0);
		resident[0x39a] = 0;
		break;
	case 'B': PLAY_ACTION(kPlayBashDoor, 0); break;
	case 'C':
		PLAY_ACTION(kPlayRefreshStatus, 0);
		PLAY_ACTION(kPlayGameOptions, 0);
		break;
	case 'D': PLAY_ACTION(kPlayDismissHireling, 0); break;
	case 'E':
		PLAY_ACTION(kPlayRefreshStatus, 0);
		PLAY_ACTION(kPlayReorderParty, 0);
		break;
	case 'M':
		PLAY_ACTION(kPlayRefreshStatus, 0);
		PLAY_ACTION(kPlayShowMap, 0);
		break;
	case 'O':
	case 'P':
		if ((key == 'O' && resident[0x3ce] == 1) || (key == 'P' && resident[0x3ce] == 0)) {
			PLAY_ACTION(kPlaySetPageZero, 0);
			PLAY_ACTION(key == 'O' ? kPlayDrawIndoorPanel : kPlayDrawOutdoorPanel, 0);
			PLAY_ACTION(kPlaySetPageOne, 0);
		}
		break;
	case 'Q':
		PLAY_ACTION(kPlayRefreshStatus, 0);
		PLAY_ACTION(kPlayCharacterDetails, key);
		break;
	case 'R':
		PLAY_ACTION(kPlayRest, 0);
		PLAY_ACTION(kPlayScreenReset, 0);
		resident[0x42e] = 1;
		resident[0x39a] = 1;
		break;
	case 'S': PLAY_ACTION(kPlaySearch, 0); break;
	case 'U': PLAY_ACTION(kPlayUnlockDoor, 0); break;
	case 0xf0:
	case 0xf1:
		PLAY_ACTION(kPlayRefreshStatus, 0);
		PLAY_ACTION(kPlayTurn, key);
		resident[0x42e] = 1;
		break;
	case 0xf2:
	case 0xf3:
		PLAY_ACTION(kPlayMove, key);
		PLAY_ACTION(kPlayAdvanceTime, 1);
		break;
	default:
		PLAY_ACTION(kPlayRefreshStatus, 0);
		if (key > 0x30 && key <= uint16(READ_LE_UINT16(resident + 0x426) + 0x30)) {
			PLAY_ACTION(kPlayCharacterDetails, key);
			PLAY_ACTION(kPlaySetPageZero, 0);
			PLAY_ACTION(kPlayDrawPartyList, 0);
			PLAY_ACTION(kPlaySetPageOne, 0);
		}
		break;
	}
	#undef PLAY_ACTION
	return true;
}

bool WorldData::turnParty(uint16 key, byte *resident, uint residentSize, MovementServices &services) {
	if (!resident || residentSize <= 0x59c7)
		return false;
	byte &facing = resident[0x3cf];
	if (key == 0xf1) {
		switch (facing) {
		case 'N': facing = 'E'; break;
		case 'E': facing = 'S'; break;
		case 'S': facing = 'W'; break;
		default: facing = 'N'; break;
		}
	}
	if (key == 0xf0) {
		switch (facing) {
		case 'N': facing = 'W'; break;
		case 'E': facing = 'N'; break;
		case 'S': facing = 'E'; break;
		default: facing = 'S'; break;
		}
	}
	byte mask, shift;
	int8 dx, dy;
	if (movementFacing(facing, mask, shift, dx, dy)) {
		resident[0x59c6] = mask;
		resident[0x59c7] = shift;
	}
	services.playMovementSound();
	services.refreshMapBoundary();
	resident[0x39b] = 1;
	return true;
}

bool WorldData::moveParty(bool backward, byte *resident, uint residentSize, MovementServices &services) {
	if (!resident || residentSize <= 0x695f)
		return false;
	const byte originalFacing = resident[0x3cf];
	byte mask, shift;
	int8 dx, dy;
	if (!movementFacing(originalFacing, mask, shift, dx, dy))
		return false;
	bool redrawEffects;
	if (backward) {
		tickMovementEffects(resident, residentSize, redrawEffects);
		if (redrawEffects)
			services.redrawEffectPanel();
		switch (originalFacing) {
		case 'N': resident[0x3cf] = 'S'; break;
		case 'S': resident[0x3cf] = 'N'; break;
		case 'E': resident[0x3cf] = 'W'; break;
		case 'W': resident[0x3cf] = 'E'; break;
		}
		movementFacing(resident[0x3cf], mask, shift, dx, dy);
		resident[0x59c6] = mask;
		resident[0x59c7] = shift;
		services.refreshMapBoundary();
	}
	const int16 blockReason = services.getBlockReason();
	if (backward) {
		resident[0x3cf] = originalFacing;
		byte restoredMask, restoredShift;
		int8 unusedX, unusedY;
		movementFacing(originalFacing, restoredMask, restoredShift, unusedX, unusedY);
		resident[0x59c6] = restoredMask;
		resident[0x59c7] = restoredShift;
	}
	if (blockReason != -1) {
		if (!backward)
			services.showBlockedMessage(blockReason);
		return true;
	}
	if (!backward) {
		tickMovementEffects(resident, residentSize, redrawEffects);
		if (redrawEffects)
			services.redrawEffectPanel();
	}
	resident[0x393] += dx;
	resident[0x394] += dy;
	if (backward)
		resident[0x39b] = 2;
	services.refreshMapBoundary();
	if (backward)
		--resident[0x39b];
	else
		resident[0x39b] = 1;
	WRITE_LE_UINT16(resident + 0x6050, 1);
	resident[0x509] = 0;
	clearPendingTreasure(resident, residentSize);
	services.playMovementSound();
	return true;
}

bool WorldData::transferPersistentState(byte *resident, uint residentSize, byte *stream,
		uint streamSize, bool load) {
	struct Block { uint16 offset, size; };
	static const Block blocks[] = {
		{0x3a2, 20}, {0x3b6, 20}, {0x416, 16}, {0x426, 2},
		{0x3ca, 2}, {0x3cc, 2}, {0x40e, 2}, {0x410, 2}, {0x412, 2},
		{0x968c, 1920}, {0x3ec, 10}, {0x3f6, 24}, {0x3dc, 4},
		{0x3ce, 1}, {0x3d0, 12}, {0x3e0, 11}, {0x414, 2}
	};
	if (!resident || !stream || streamSize < 0x804 || residentSize < 0x9e0c)
		return false;
	uint streamOffset = 0;
	for (const Block &block : blocks) {
		if (load)
			Common::copy(stream + streamOffset, stream + streamOffset + block.size, resident + block.offset);
		else
			Common::copy(resident + block.offset, resident + block.offset + block.size, stream + streamOffset);
		streamOffset += block.size;
	}
	return true;
}

bool WorldData::scanTileEvents(const byte *events, uint size, byte x, byte y, byte facing, TileEventScan &result) {
	byte facingMask;
	switch (facing) {
	case 'N': facingMask = 0x80; break;
	case 'E': facingMask = 0x40; break;
	case 'S': facingMask = 0x20; break;
	case 'W': facingMask = 0x10; break;
	default: return false;
	}
	if (!events || x >= 16 || y >= 16)
		return false;
	result = {0, false, 0, 0};
	const byte currentTile = y * 16 + x;
	while (result.nextOffset <= size && size - result.nextOffset >= 3) {
		const byte tile = events[result.nextOffset];
		const byte selector = events[result.nextOffset + 1];
		const byte directions = events[result.nextOffset + 2];
		result.nextOffset += 3;
		if (tile == currentTile) {
			++result.matchingTileCount;
			if (directions & facingMask) {
				result.hasScript = true;
				result.scriptSelector = selector;
				return true;
			}
		}
		if (!(tile | selector | directions))
			return true;
	}
	return false;
}

bool WorldData::locateEventScript(const byte *events, uint size, byte selector, EventScriptLocation &result) {
	if (!events)
		return false;
	uint offset = 0;
	for (;;) {
		if (offset > size || size - offset < 3)
			return false;
		const bool terminator = !(events[offset] | events[offset + 1] | events[offset + 2]);
		offset += 3;
		if (terminator)
			break;
	}
	if (offset > size || size - offset < 2)
		return false;
	const uint end = offset + READ_LE_UINT16(events + offset);
	const uint start = offset + 2;
	if (end > size || start > 0xffff || end > 0xffff)
		return false;
	uint cursor = start;
	uint16 remaining = (int8)selector;
	while (remaining) {
		while (cursor < size && events[cursor] != 0xff)
			++cursor;
		if (cursor == size)
			return false;
		++cursor;
		--remaining;
	}
	if (cursor > 0xffff)
		return false;
	result.start = start;
	result.end = end;
	result.cursor = cursor;
	result.hasOpcode = (int16)result.cursor < (int16)result.end;
	return true;
}

static bool samplePlayLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], byte lookahead[3][4]) {
	static const int8 offsets[4][6] = {
		{0, 1, -1, 0, 1, 0}, {0, -1, 1, 0, -1, 0},
		{1, 0, 0, 1, 0, -1}, {-1, 0, 0, -1, 0, 1}
	};
	uint direction;
	switch (facing) {
	case 'N': direction = 0; break;
	case 'S': direction = 1; break;
	case 'E': direction = 2; break;
	case 'W': direction = 3; break;
	default: return false;
	}
	if (!current || !adjacent || !lookahead)
		return false;
	const int8 *step = offsets[direction];
	for (uint path = 0; path < 3; ++path) {
		byte sampleX = x + (path ? step[path * 2] : 0);
		byte sampleY = y + (path ? step[path * 2 + 1] : 0);
		for (uint i = 0; i < 4; ++i) {
			const byte *map = current;
			if (sampleX >= 0x10 && sampleX <= 0x12)
				map = adjacent[2];
			else if (sampleX > 0xfc)
				map = adjacent[3];
			if (sampleY >= 0x10 && sampleY <= 0x12)
				map = adjacent[0];
			else if (sampleY > 0xfc)
				map = adjacent[1];
			lookahead[path][i] = map[(sampleY & 15) * 16 + (sampleX & 15)];
			sampleX += step[0];
			sampleY += step[1];
		}
	}
	return true;
}

bool WorldData::updateLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], const byte *events, byte lookahead[3][4], byte &eventTile) {
	if (!events || x >= 16 || y >= 16 || !samplePlayLookahead(x, y, facing, current, adjacent, lookahead))
		return false;
	eventTile = events[y * 16 + x];
	return true;
}

bool WorldData::storeResidentLookahead(byte *resident, uint residentSize, byte facing,
		const byte lookahead[3][4], byte eventTile) {
	if (!resident || !lookahead || residentSize < 0x59d6)
		return false;
	byte mask, shift;
	int8 dx, dy;
	if (!movementFacing(facing, mask, shift, dx, dy))
		return false;
	resident[0x3cf] = facing;
	resident[0x59c6] = mask;
	resident[0x59c7] = shift;
	resident[0x59c8] = eventTile;
	for (uint path = 0; path < 3; ++path)
		Common::copy(lookahead[path], lookahead[path] + 4, resident + 0x59ca + path * 4);
	return true;
}

bool WorldData::storeResidentMap(byte *resident, uint residentSize, byte mapId, const byte *attributes,
		const byte *visual, const byte *events, const byte adjacent[4][256]) {
	static const uint offsets[] = {0x5bd6, 0x5cd6, 0x5dd8, 0x5ed8};
	if (!resident || !attributes || !visual || !events || !adjacent || residentSize < 0x5fd8)
		return false;
	resident[0x399] = mapId;
	Common::copy(attributes, attributes + 0x40, resident + 0x5986);
	Common::copy(visual, visual + 0x100, resident + 0x59d6);
	Common::copy(events, events + 0x100, resident + 0x5ad6);
	for (uint i = 0; i < 4; ++i)
		Common::copy(adjacent[i], adjacent[i] + 0x100, resident + offsets[i]);
	return true;
}

MapRefreshResult WorldData::refreshResidentBoundary(byte *resident, uint residentSize,
		MapBoundaryResult &boundary) {
	if (!resident || residentSize < 0x5fd8)
		return kMapRefreshUnsupported;
	boundary = resolveMapBoundary(resident[0x393], resident[0x394], resident + 0x598b);
	if (boundary.transition)
		return kMapTransitionRequired;
	byte adjacent[4][256];
	static const uint offsets[] = {0x5bd6, 0x5cd6, 0x5dd8, 0x5ed8};
	for (uint i = 0; i < 4; ++i)
		Common::copy(resident + offsets[i], resident + offsets[i] + 256, adjacent[i]);
	byte lookahead[3][4];
	if (!samplePlayLookahead(resident[0x393], resident[0x394], resident[0x3cf], resident + 0x59d6,
			adjacent, lookahead))
		return kMapRefreshUnsupported;
	const uint16 eventAddress = uint16(0x5ad6 + uint(resident[0x394]) * 16 + resident[0x393]);
	if (eventAddress >= residentSize)
		return kMapRefreshUnsupported;
	resident[0x59c8] = resident[eventAddress];
	for (uint i = 0; i < 3; ++i)
		Common::copy(lookahead[i], lookahead[i] + 4, resident + 0x59ca + i * 4);
	return kMapRefreshed;
}

bool WorldData::calculateVisibleSprites(byte facing, const byte lookahead[3][4], byte selectors[20]) {
	byte mask, shift;
	switch (facing) {
	case 'N': mask = 0xc0; shift = 6; break;
	case 'E': mask = 0x30; shift = 4; break;
	case 'S': mask = 0x0c; shift = 2; break;
	case 'W': mask = 0x03; shift = 0; break;
	default: return false;
	}
	if (!lookahead || !selectors)
		return false;
	Common::fill(selectors, selectors + 20, 0);
	const byte leftMask = mask == 0xc0 ? 3 : byte(mask << 2);
	const byte rightMask = mask == 3 ? 0xc0 : byte(mask >> 2);
	const byte leftShift = (shift + 2) & 7;
	const byte rightShift = shift ? shift - 2 : 6;
	static const byte leftInner[] = {17, 18, 19, 0};
	static const byte leftOuter[] = {13, 14, 15, 16};
	static const byte rightInner[] = {1, 2, 3, 4};
	static const byte rightOuter[] = {9, 10, 11, 12};
	static const byte center[] = {5, 6, 7, 8};
	for (uint depth = 0; depth < 4; ++depth) {
		const byte centerTile = lookahead[0][depth];
		const byte left = centerTile & leftMask;
		const byte right = centerTile & rightMask;
		if (left)
			selectors[leftInner[depth]] = left >> leftShift;
		else
			selectors[leftOuter[depth]] = (lookahead[1][depth] & mask) >> shift;
		if (right)
			selectors[rightInner[depth]] = right >> rightShift;
		else
			selectors[rightOuter[depth]] = (lookahead[2][depth] & mask) >> shift;
		if (centerTile & mask) {
			selectors[center[depth]] = (centerTile & mask) >> shift;
			if (depth < 2) {
				if (!selectors[leftInner[depth]] && !selectors[leftOuter[depth]])
					selectors[leftOuter[depth + 1]] = (lookahead[1][depth + 1] & mask) >> shift;
				if (!selectors[rightInner[depth]] && !selectors[rightOuter[depth]])
					selectors[rightOuter[depth + 1]] = (lookahead[2][depth + 1] & mask) >> shift;
			}
			break;
		}
	}
	for (uint depth = 0; depth < 2; ++depth) {
		if (selectors[leftInner[depth]] && selectors[leftOuter[depth + 1]] == 3)
			selectors[leftOuter[depth + 1]] = 1;
		if (selectors[rightInner[depth]] && selectors[rightOuter[depth + 1]] == 3)
			selectors[rightOuter[depth + 1]] = 1;
	}
	return true;
}

} // namespace Formats
} // namespace MM2
} // namespace MM
