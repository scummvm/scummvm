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

#ifndef MM_MM2_GAME_TURN_H
#define MM_MM2_GAME_TURN_H

#include "common/scummsys.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/encounter_rules.h"

namespace MM {
namespace MM2 {
namespace Game {

void recordPartyDeath(byte *state);

void returnPartyToInn(byte *state);

enum PlayLoopAction {
	kLoopResumeAfterDeath, kLoopDrawView, kLoopCopyView,
	kLoopDrawAutomap, kLoopCopyAutomap, kLoopPageZero, kLoopDrawFacing,
	kLoopPageOne, kLoopProcessTileEvent, kLoopSearch, kLoopDirtyRegions, kLoopRefreshStatus
};

class PlayLoopServices {
public:
	virtual ~PlayLoopServices() {}

	virtual bool isTurnSuspended() const = 0;

	virtual bool performPlayLoopAction(PlayLoopAction action, uint16 argument = 0) = 0;
};

bool beginLivingTurn(byte *resident, uint residentSize, PlayLoopServices &loop,
		PlayEncounterServices &encounters, bool &needsInput);

bool beginPlayTurn(byte *resident, uint residentSize, PlayLoopServices &loop,
			PlayEncounterServices &encounters, bool resumeAtInput, bool &needsInput);

bool continueTileEvents(byte *resident, uint residentSize, PlayLoopServices &loop, bool &needsInput);

bool endTileEvents(byte *resident, uint residentSize, bool &needsInput);

bool finishPlayTurn(byte *resident, uint residentSize, PlayLoopServices &loop);

bool runPlayCommand(byte *resident, uint residentSize, PlayLoopServices &loop,
			PlayCommandServices &commands, uint16 key);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
