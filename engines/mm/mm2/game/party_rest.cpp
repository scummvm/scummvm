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

#include "mm/mm2/data/resident.h"
#include "common/endian.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/game/party_rest.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

bool canRestHere(const byte *resident) {
	return !(resident[Data::kCurrentCellFlags] & 8);
}

static bool payRestHirelings(byte *resident, uint residentSize, bool &paid) {
	uint32 hirelingGold = 0;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + Data::kPartyCount)); ++i) {
		uint16 record; int16 roster;
		if (!Data::getPartyRecordOffset(resident, i, record, roster)) return false;
		if (roster >= 24) hirelingGold += READ_LE_UINT32(resident + record + Data::kGold);
	}
	return Data::deductPartyGold(resident, residentSize, hirelingGold, paid);
}

bool completeRest(byte *resident, uint residentSize, RestServices &services) {
	bool paid;
	if (!payRestHirelings(resident, residentSize, paid)) return false;
	if (!paid) { services.drawCenteredMessage("Not enough gold - Dismiss hirelings"); return true; }
	const byte oldLatch = resident[Data::kShelter];
	resident[Data::kShelter] = 0;
	if (resident[Data::kCurrentCellFlags] < 0x80 && !resident[Data::kGuardDog] && !oldLatch) {
		uint16 roll;
		if (!residentRandomRange(resident, 1, 50, roll)) return false;
		if (roll == 2) {
			for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + Data::kPartyCount)); ++i) {
				uint16 record; int16 roster;
				if (!Data::getPartyRecordOffset(resident, i, record, roster)) return false;
				if (resident[record + Data::kCondition] < Data::kTerminalCondition) resident[record + Data::kCondition] |= Data::kAsleep;
			}
			resident[Data::kEncounterMode] = Data::kMonstersSurprise; resident[Data::kEncounterMonsterCount] = 0;
			for (uint16 i = 0; i < 11; ++i) resident[Data::kEncounterMonsterIds + i] = 0;
			return services.startRestEncounter();
		}
	}
	resident[Data::kGuardDog] = resident[Data::kWalkOnWater] = resident[Data::kLevitation] = 0;
	resident[Data::kProtectionFromElements] = resident[Data::kProtectionFromMagic] = resident[Data::kLightRemaining] = 0;
	resident[Data::kWizardEye] = resident[Data::kEagleEye] = resident[Data::kPartyAttackCurse] = 0;
	resident[Data::kEarthTransmutation] = resident[Data::kFireTransmutation] = resident[Data::kAirTransmutation] = resident[Data::kWaterTransmutation] = 0;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + Data::kPartyCount)); ++i) {
		uint16 record; int16 roster;
		if (!Data::getPartyRecordOffset(resident, i, record, roster)) return false;
		if (resident[record + Data::kCondition] >= Data::kTerminalCondition) continue;
		resident[record + Data::kCondition] &= Data::kCursed | Data::kDiseased | Data::kPoisoned;
		if (resident[record + Data::kAgeYears] > 79) {
			uint16 roll;
			if (!residentRandomRange(resident, 1, 100, roll)) return false;
			if (int16(roll) < 50) resident[record + Data::kCondition] = Data::kDead;
		}
		if (!READ_LE_UINT16(resident + record + Data::kHitPoints)) WRITE_LE_UINT16(resident + record + Data::kHitPoints, 1);
		const uint16 maximum = (resident[record + Data::kCondition] & Data::kPoisoned) ?
			READ_LE_UINT16(resident + record + Data::kCurrentMaxHitPoints) >> 1 : READ_LE_UINT16(resident + record + Data::kBaseMaxHitPoints);
		WRITE_LE_UINT16(resident + record + Data::kCurrentMaxHitPoints, maximum);
		if (resident[record + Data::kFood]) {
			--resident[record + Data::kFood];
			if (!(resident[record + Data::kCondition] & Data::kDiseased)) WRITE_LE_UINT16(resident + record + Data::kHitPoints, maximum);
			if (resident[record + Data::kBaseSpellLevel]) {
				const byte classId = resident[record + Data::kClass];
				const byte attribute = resident[record + ((classId == Data::kSorcerer || classId == Data::kArcher) ? Data::kBaseIntelligence : Data::kBasePersonality)];
				byte modifier;
				if (!Data::getAttributeModifier(resident, attribute, modifier)) return false;
				if (modifier > 0xf1) modifier = 0;
				WRITE_LE_UINT16(resident + record + Data::kMaxSpellPoints, uint16(resident[record + Data::kBaseLevel] * (uint16(modifier) + 3)));
			}
			resident[record + Data::kCurrentMight] = resident[record + Data::kBaseMight]; resident[record + Data::kCurrentAccuracy] = resident[record + Data::kBaseAccuracy];
			resident[record + Data::kCurrentPersonality] = resident[record + Data::kBasePersonality]; resident[record + Data::kCurrentIntelligence] = resident[record + Data::kBaseIntelligence];
			resident[record + Data::kCurrentLevel] = resident[record + Data::kBaseLevel]; resident[record + Data::kCurrentSpellLevel] = resident[record + Data::kBaseSpellLevel];
			resident[record + Data::kCurrentSpeed] = resident[record + Data::kBaseSpeed]; resident[record + Data::kCurrentEndurance] = resident[record + Data::kBaseEndurance];
			resident[record + Data::kCurrentLuck] = resident[record + Data::kBaseLuck];
			WRITE_LE_UINT16(resident + record + Data::kSpellPoints, READ_LE_UINT16(resident + record + Data::kMaxSpellPoints));
		}
	}
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + Data::kPartyCount)); ++i) {
		uint16 record; int16 roster; byte bonus;
		if (!Data::getPartyRecordOffset(resident, i, record, roster) || !Data::getAttributeModifier(resident, resident[record + Data::kBaseSpeed], bonus)) return false;
		if (bonus >= 0xf0) bonus = 0;
		const uint16 armor = uint16(resident[record + Data::kEquipmentArmorClass]) + bonus;
		resident[record + Data::kArmorClass] = armor >= 0x100 ? 0xff : byte(armor);
	}
	if (!services.advanceRestTime(85)) return false;
	if (int16(READ_LE_UINT16(resident + Data::kCalendarIndex)) != 9) {
		uint16 roll;
		if (!residentRandomRange(resident, 1, 60, roll)) return false;
		if (int16(roll) < 10) {
			WRITE_LE_UINT16(resident + Data::kCalendarIndex, 9);
			if (!services.restMapTransition(0, 0xff, 0xff)) return false;
			resident[Data::kCheckTileEvent] = 1; resident[Data::kViewRefreshMode] = 1;
		}
	}
	services.redrawRestParty(); services.drawCenteredMessage("Rest complete, no encounters.");
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
