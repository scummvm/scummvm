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
#include "mm/mm2/maps/character_script.h"

namespace MM {
namespace MM2 {
namespace Maps {

struct ScriptFieldLayout {
	byte offset;
	byte width;
};

static const ScriptFieldLayout kScriptCharacterFields[] = {
	{ 0, 1 }, { 0, 1 }, { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 }, { 5, 1 }, { 6, 1 }, { 7, 1 },
	{ 8, 1 }, { 9, 1 }, { Data::kSex, 1 }, { Data::kBaseAlignment, 1 }, { Data::kRace, 1 },
	{ Data::kClass, 1 },
	{ Data::kBaseMight, 1 }, { Data::kBaseIntelligence, 1 }, { Data::kBasePersonality, 1 },
	{ Data::kBaseSpeed, 1 }, { Data::kBaseAccuracy, 1 }, { Data::kBaseLuck, 1 },
	{ Data::kMagicResistance, 1 }, { Data::kFireResistance, 1 }, { Data::kElectricResistance, 1 },
	{ Data::kColdResistance, 1 }, { Data::kEnergyResistance, 1 }, { Data::kSleepResistance, 1 },
	{ Data::kPoisonResistance, 1 }, { Data::kAcidResistance, 1 }, { Data::kThievery, 1 },
	{ Data::kEquipmentArmorClass, 1 },
	{ Data::kCurrentMaxHitPoints, 2 }, { Data::kCurrentMaxHitPoints + 1, 1 }, { Data::kCurrentMight, 1 },
	{ Data::kCurrentSpeed, 1 }, { Data::kCurrentAccuracy, 1 }, { Data::kCurrentAlignment, 1 },
	{ Data::kCurrentLevel, 1 }, { Data::kCurrentSpellLevel, 1 }, { Data::kSpellPoints, 2 },
	{ Data::kSpellPoints + 1, 1 }, { Data::kCurrentEndurance, 1 }, { Data::kCurrentIntelligence, 1 },
	{ Data::kCurrentPersonality, 1 }, { Data::kCurrentLuck, 1 }, { Data::kBaseLuck, 1 },
	{ Data::kAgeYears, 1 },
	{ Data::kAgeDays, 1 }, { Data::kExperience, 4 }, { Data::kExperience + 1, 1 },
	{ Data::kExperience + 2, 1 }, { Data::kExperience + 3, 1 }, { Data::kMaxSpellPoints + 1, 1 },
	{ Data::kMaxSpellPoints, 1 }, { Data::kBaseSpellLevel, 1 }, { Data::kGems, 2 },
	{ Data::kGems + 1, 1 }, { Data::kHitPoints, 2 }, { Data::kHitPoints + 1, 1 },
	{ Data::kBaseMaxHitPoints, 2 }, { Data::kBaseMaxHitPoints + 1, 1 }, { Data::kGold, 4 },
	{ Data::kGold + 1, 1 },
	{ Data::kGold + 2, 1 }, { Data::kArmorClass, 1 }, { Data::kFood, 1 }, { Data::kCondition, 1 },
	{ Data::kBaseEndurance, 1 }, { Data::kEquippedItemIds, 1 }, { Data::kEquippedItemIds + 1, 1 },
	{ Data::kEquippedItemIds + 2, 1 }, { Data::kEquippedItemIds + 3, 1 },
	{ Data::kEquippedItemIds + 4, 1 }, { Data::kEquippedItemIds + 5, 1 }, { Data::kBackpackItems, 1 },
	{ Data::kBackpackItems + 1, 1 }, { Data::kBackpackItems + 2, 1 }, { Data::kBackpackItems + 3, 1 },
	{ Data::kBackpackItems + 4, 1 },
	{ Data::kBackpackItems + 5, 1 }, { Data::kEquippedCharges, 1 }, { Data::kEquippedCharges + 1, 1 },
	{ Data::kEquippedCharges + 2, 1 }, { Data::kEquippedCharges + 3, 1 },
	{ Data::kEquippedCharges + 4, 1 }, { Data::kEquippedCharges + 5, 1 }, { Data::kBackpackCharges, 1 },
	{ Data::kBackpackCharges + 1, 1 }, { Data::kBackpackCharges + 2, 1 },
	{ Data::kBackpackCharges + 3, 1 }, { Data::kBackpackCharges + 4, 1 },
	{ Data::kBackpackCharges + 5, 1 }, { Data::kEquippedAttributes, 1 },
	{ Data::kEquippedAttributes + 1, 1 }, { Data::kEquippedAttributes + 2, 1 },
	{ Data::kEquippedAttributes + 3, 1 }, { Data::kEquippedAttributes + 4, 1 },
	{ Data::kEquippedAttributes + 5, 1 }, { Data::kBackpackAttributes, 1 },
	{ Data::kBackpackAttributes + 1, 1 }, { Data::kBackpackAttributes + 2, 1 },
	{ Data::kBackpackAttributes + 3, 1 }, { Data::kBackpackAttributes + 4, 1 },
	{ Data::kBackpackAttributes + 5, 1 }, { Data::kMeleeDamageDieSides, 1 },
	{ Data::kMeleeWeaponBonus, 1 }, { Data::kMissileDamageDieSides, 1 },
	{ Data::kMissileWeaponBonus, 1 }, { Data::kSecondarySkillsPacked, 1 }, { Data::kKnownSpells, 1 },
	{ Data::kKnownSpells + 1, 1 },
	{ Data::kKnownSpells + 2, 1 }, { Data::kKnownSpells + 3, 1 }, { Data::kKnownSpells + 4, 1 },
	{ Data::kKnownSpells + 5, 1 }, { Data::kGuildAndProgressFlags, 1 }, { 0x7a, 1 }, { 0x7b, 1 },
	{ Data::kTavernSpecialtyFlags, 1 }, { Data::kTavernSpecialtyFlags + 1, 1 },
	{ Data::kQuestTargetId, 1 }, { Data::kQuestFlags, 1 }, { Data::kCircusAndProgressFlags, 1 },
	{ 0x7e, 1 }, { 0x7f, 1 }, { Data::kTimeTravelAndProgressFlags, 1 }, { Data::kProgressFlags, 1 },
};

bool getCharacterScriptField(byte selector, CharacterScriptField &field, int rosterIndex) {
	if (selector >= ARRAYSIZE(kScriptCharacterFields))
		return false;
	field.isScratch = selector < 2;
	field.scratchValue = 0;
	if (field.isScratch) {
		field.offset = 0;
		field.width = 1;
		field.scratchValue = rosterIndex >= 0 && rosterIndex < 48 ? rosterIndex : 0xff;
		if (selector == 1 && field.scratchValue > 0x17)
			field.scratchValue = 0x80;
		return true;
	}
	field.offset = kScriptCharacterFields[selector].offset;
	field.width = kScriptCharacterFields[selector].width;
	return true;
}

bool decodeCharacterField(byte *resident, uint residentSize, uint rosterIndex,
		byte selector, CharacterScriptField &field) {
	if (!resident || residentSize <= Data::kScriptFieldAddress + 1 || rosterIndex >= 48 ||
			!getCharacterScriptField(selector, field, rosterIndex))
		return false;
	const uint16 address = field.isScratch ? (uint)Data::kScriptFieldByte : Data::kRoster + rosterIndex * Data::kCharacterRecordSize + field.offset;
	if ((uint)address + field.width > residentSize)
		return false;
	WRITE_LE_UINT16(resident + Data::kScriptFieldAddress, address);
	resident[Data::kScriptFieldWidth] = field.width;
	if (field.isScratch)
		resident[Data::kScriptFieldByte] = field.scratchValue;
	else if (field.width == 1)
		resident[Data::kScriptFieldByte] = resident[address];
	else if (field.width == 2)
		WRITE_LE_UINT16(resident + Data::kScriptFieldWord, READ_LE_UINT16(resident + address));
	else
		WRITE_LE_UINT32(resident + Data::kScriptFieldDword, READ_LE_UINT32(resident + address));
	return true;
}

bool processFieldMask(CharacterScriptState &state, const byte *script,
		uint scriptSize, uint &cursor, byte operationMode, byte *resident, uint residentSize) {
	const uint argumentCount = operationMode ? 4 : 3;
	const byte partyCount = state.partyCount;
	if (!script || !state.roster || !state.partySlots || cursor > scriptSize ||
			scriptSize - cursor < argumentCount || partyCount == 0 ||
			partyCount > state.partySlotCount)
		return false;
	if (resident && (residentSize <= Data::kScriptFieldAddress + 1 || state.roster != resident + Data::kRoster))
		return false;
	state.selectedMember = state.condition;
	state.writeMask = 0;
	state.condition = 0;
	byte member = script[cursor++];
	state.fieldSelector = script[cursor++];
	state.compareMask = script[cursor++];
	if (operationMode)
		state.writeMask = script[cursor++];
	if (member & 0x80)
		state.writeMask = state.selectedMember;
	member &= 0x7f;
	if (member && member != 9 && member > partyCount)
		member = 1;
	uint remaining = 1;
	if (!member) {
		remaining = partyCount;
		member = partyCount;
	}
	while (remaining--) {
		byte memberIndex = member--;
		if (memberIndex == 9) {
			memberIndex = state.partyMemberSelector;
			if (!memberIndex)
				state.partyMemberSelector = memberIndex = state.selectedMember;
		}
		if (!memberIndex || memberIndex > state.partySlotCount)
			return false;
		const uint rosterIndex = state.partySlots[memberIndex - 1];
		if (rosterIndex >= 48 || (rosterIndex + 1) * Data::kCharacterRecordSize > state.rosterSize)
			return false;
		CharacterScriptField field;
		if (!getCharacterScriptField(state.fieldSelector, field, rosterIndex))
			return false;
		byte *value;
		if (field.isScratch) {
			state.scratchValue = field.scratchValue;
			value = &state.scratchValue;
		} else {
			value = state.roster + rosterIndex * Data::kCharacterRecordSize + field.offset;
		}
		if (resident && !decodeCharacterField(resident, residentSize, rosterIndex, state.fieldSelector, field))
			return false;
		if (!operationMode) {
			state.condition |= state.compareMask ? *value & state.compareMask : *value;
		} else {
			*value = (*value & state.compareMask) | state.writeMask;
			if (resident && field.isScratch)
				resident[Data::kScriptFieldByte] = *value;
		}
	}
	return true;
}

} // namespace Maps
} // namespace MM2
} // namespace MM
