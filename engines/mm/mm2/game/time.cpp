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

#include "common/endian.h"
#include "mm/mm2/game/time.h"

namespace MM {
namespace MM2 {
namespace Game {

bool advanceTime(int16 ticks, byte *resident, uint residentSize, byte *roster,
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

bool tickMovementEffects(byte *resident, uint residentSize, bool &redrawSidePanel) {
	if (!resident || residentSize <= 0x3e1)
		return false;
	const uint timerOffset = resident[0x39d] ? 0x3e0 : 0x3e1;
	const bool hadEffect = (resident[0x3d8] | resident[0x3d9] | resident[0x3da] | resident[timerOffset]) != 0;
	if (resident[timerOffset])
		--resident[timerOffset];
	redrawSidePanel = !resident[0x3ce] && hadEffect;
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
