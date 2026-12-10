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
#include "mm/mm2/data/characters.h"
#include "common/endian.h"
#include "mm/mm2/game/time.h"

namespace MM {
namespace MM2 {
namespace Game {

bool advanceTime(int16 ticks, byte *resident, uint residentSize, byte *roster,
		uint rosterSize, const uint16 *partySlots, uint partySlotCount, int16 partyCount,
		WorldTimeChanges &changes, const std::function<bool()> &redrawLight) {
	if (!resident || residentSize <= Data::kCurrentCellFlags)
		return false;
	const uint16 index = READ_LE_UINT16(resident + Data::kCalendarIndex);
	const uint16 dayOffset = uint16(Data::kCalendarDays + index * 2);
	const uint16 yearOffset = uint16(Data::kCalendarYears + index * 2);
	const int16 nextTicks = int16(uint16(READ_LE_UINT16(resident + Data::kSubdayTicks) + uint16(ticks)));
	const bool advanceDay = nextTicks >= 256;
	if (advanceDay) {
		if (index >= 10)
			return false;
		if (uint(dayOffset) + 1 >= residentSize || uint(yearOffset) + 1 >= residentSize)
			return false;
		if (partyCount > 0 && (!roster || !partySlots || uint(partyCount) > partySlotCount))
			return false;
		for (int i = 0; i < partyCount; ++i) {
			if (partySlots[i] >= 48 || (uint(partySlots[i]) + 1) * Data::kCharacterRecordSize > rosterSize)
				return false;
		}
	}
	changes = {false, false, advanceDay};
	if (ticks == 1 && (resident[Data::kCurrentCellFlags] & 0x20) && resident[Data::kLightRemaining]) {
		--resident[Data::kLightRemaining];
		changes.redrawSidePanel = true;
		if (redrawLight && !redrawLight())
			return false;
	}
	WRITE_LE_UINT16(resident + Data::kSubdayTicks, uint16(nextTicks));
	if (!advanceDay)
		return true;
	const uint16 day = uint16(READ_LE_UINT16(resident + dayOffset) + 1);
	WRITE_LE_UINT16(resident + dayOffset, day);
	WRITE_LE_UINT16(resident + Data::kSubdayTicks, uint16(nextTicks % 256));
	for (int i = 0; i < partyCount; ++i) {
		byte *record = roster + uint(partySlots[i]) * Data::kCharacterRecordSize;
		if (++record[Data::kAgeDays] >= 181) {
			++record[Data::kAgeYears];
			record[Data::kAgeDays] = 1;
		}
	}
	if (day == 60 || day == 120 || day == 180)
		resident[Data::kCalendarPeriodFlags] = resident[Data::kCalendarPeriodFlags + 1] = 0;
	if (int16(READ_LE_UINT16(resident + dayOffset)) > 180) {
		WRITE_LE_UINT16(resident + dayOffset, 1);
		const uint16 year = READ_LE_UINT16(resident + yearOffset);
		if (year != 999)
			WRITE_LE_UINT16(resident + yearOffset, uint16(year + 1));
		resident[Data::kYearBoundaryReset] = 0;
	}
	changes.redrawDate = ticks == 1 && !resident[Data::kStatusMessageVisible];
	return true;
}

bool tickMovementEffects(byte *resident, uint residentSize, bool &redrawSidePanel) {
	if (!resident || residentSize <= Data::kWizardEye)
		return false;
	const uint timerOffset = resident[Data::kOutdoors] ? Data::kEagleEye : Data::kWizardEye;
	const bool hadEffect = (resident[Data::kLevitation] | resident[Data::kWalkOnWater] | resident[Data::kGuardDog] | resident[timerOffset]) != 0;
	if (resident[timerOffset])
		--resident[timerOffset];
	redrawSidePanel = !resident[Data::kPanelMode] && hadEffect;
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
