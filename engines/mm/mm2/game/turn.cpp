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
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/turn.h"

namespace MM {
namespace MM2 {
namespace Game {

void recordPartyDeath(byte *state) {
	WRITE_LE_UINT16(state + Data::kPartyDeathCount, READ_LE_UINT16(state + Data::kPartyDeathCount) + 1);
}

void returnPartyToInn(byte *state) {
	state[Data::kCurrentMapId] = state[Data::kReturnMapId];
}

static bool checkTurnInput(byte *resident, uint residentSize, bool &needsInput) {
	if (!Data::hasActivePartyMember(resident, residentSize, needsInput))
		return false;
	if (needsInput)
		resident[Data::kViewRefreshMode] = 0;
	return true;
}

bool beginLivingTurn(byte *resident, uint residentSize, PlayLoopServices &loop,
		PlayEncounterServices &encounters, bool &needsInput) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (resident[Data::kViewRefreshMode] && !resident[Data::kDirtyRegions]) {
		if (!loop.performPlayLoopAction(kLoopDrawView))
			return false;
		if (!loop.performPlayLoopAction(kLoopCopyView))
			return false;
		if (resident[Data::kPanelMode] == Data::kProtectionPanel) {
			if (!loop.performPlayLoopAction(kLoopDrawAutomap))
				return false;
			if (!loop.performPlayLoopAction(kLoopCopyAutomap))
				return false;
		}
		if (!loop.performPlayLoopAction(kLoopPageZero))
			return false;
		if (!loop.performPlayLoopAction(kLoopDrawFacing, resident[Data::kPlayFacing]))
			return false;
		if (!loop.performPlayLoopAction(kLoopPageOne))
			return false;
	}
	if (!processRandomEncounter(resident, residentSize, encounters))
		return false;
	if (loop.isTurnSuspended()) {
		needsInput = false;
		return true;
	}
	return continueTileEvents(resident, residentSize, loop, needsInput);
}

bool beginPlayTurn(byte *resident, uint residentSize, PlayLoopServices &loop,
		PlayEncounterServices &encounters, bool resumeAtInput, bool &needsInput) {
	if (!resident || residentSize < 0x10000)
		return false;
	bool active;
	if (!resumeAtInput) {
		if (!Data::hasActivePartyMember(resident, residentSize, active))
			return false;
		if (!active && !loop.performPlayLoopAction(kLoopResumeAfterDeath))
			return false;
		if (!active && loop.isTurnSuspended()) {
			needsInput = false;
			return true;
		}
		return beginLivingTurn(resident, residentSize, loop, encounters, needsInput);
	}
	return checkTurnInput(resident, residentSize, needsInput);
}

bool continueTileEvents(byte *resident, uint residentSize, PlayLoopServices &loop, bool &needsInput) {
	if (!resident || residentSize < 0x10000)
		return false;
	while (resident[Data::kCurrentCellFlags] >= 0x80 && resident[Data::kCheckTileEvent]) {
		resident[Data::kCheckTileEvent] = 0;
		if (!loop.performPlayLoopAction(kLoopProcessTileEvent))
			return false;
		if (loop.isTurnSuspended()) {
			needsInput = false;
			return true;
		}
	}
	if (resident[Data::kPendingTreasure] == 0xfe) {
		++resident[Data::kPendingTreasure];
		if (!loop.performPlayLoopAction(kLoopSearch))
			return false;
		if (loop.isTurnSuspended()) {
			needsInput = false;
			return true;
		}
	}
	return endTileEvents(resident, residentSize, needsInput);
}

bool endTileEvents(byte *resident, uint residentSize, bool &needsInput) {
	resident[Data::kPlayExitState] = 0;
	WRITE_LE_UINT16(resident + 0x6050, 0);
	return checkTurnInput(resident, residentSize, needsInput);
}

bool finishPlayTurn(byte *resident, uint residentSize, PlayLoopServices &loop) {
	if (!resident || residentSize < 0x10000)
		return false;
	bool active;
	if (!Data::hasActivePartyMember(resident, residentSize, active))
		return false;
	if (active && READ_LE_UINT16(resident + 0x6050)) {
		resident[Data::kCheckTileEvent] = 1;
		return loop.performPlayLoopAction(kLoopRefreshStatus);
	}
	return true;
}

bool runPlayCommand(byte *resident, uint residentSize, PlayLoopServices &loop,
		PlayCommandServices &commands, uint16 key) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (key) {
		if (resident[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (resident[Data::kDirtyRegions] && !loop.performPlayLoopAction(kLoopDirtyRegions))
			return false;
		if (!loop.performPlayLoopAction(kLoopPageOne) || !dispatchPlayCommand(key, resident, residentSize, commands))
			return false;
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
