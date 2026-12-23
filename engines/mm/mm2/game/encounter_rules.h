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

#ifndef MM_MM2_GAME_ENCOUNTER_RULES_H
#define MM_MM2_GAME_ENCOUNTER_RULES_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

const uint kDispositionCount = 4;

void cycleDisposition(byte *resident);

bool prepareEncounterReaction(byte *resident, uint size);

bool rollEncounterReaction(byte *resident, uint16 &roll);

bool resolveEncounterAction(byte *state, uint size, uint16 &key, uint16 &roll);

bool saveEncounterParty(byte *state, uint size);

class PlayEncounterServices {
public:
	virtual ~PlayEncounterServices() {}

	virtual bool isTurnSuspended() const { return false; }

	virtual bool redrawScreen() = 0;

	virtual bool refreshBoundary() = 0;

	virtual bool showLostMessageAndWait() = 0;

	virtual bool startEncounter() = 0;
};

bool applyPartyRetreat(byte *resident, uint residentSize);

bool resolveBribe(byte *resident, uint residentSize, uint32 amount,
			byte threshold, byte roll, uint16 &choice);

bool finishLostParty(byte *resident, uint residentSize, PlayEncounterServices &services);

bool processRandomEncounter(byte *resident, uint residentSize, PlayEncounterServices &services);

bool setupEncounterState(byte *resident, uint residentSize, byte &savedDisplayMode);

bool countSeededMonsters(byte *resident, uint residentSize);

bool getAveragePartyThievery(const byte *resident, uint residentSize, byte &average);

bool calculateCombatSurprise(byte *resident, uint residentSize);

bool calculateEncounterBudget(byte *resident, uint residentSize);

bool encounterLimitReached(byte *resident);

bool appendRandomMonsterGroup(byte *resident, uint residentSize,
		const byte *monsters, uint monsterSize);

bool prepareCombatEncounter(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte &savedDisplayMode);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
