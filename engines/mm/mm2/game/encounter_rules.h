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

const uint kDispositionCount = 4; ///< Number of disposition settings for encounter generation.

/**
 * Advance to the next disposition, wrapping to zero after the final setting.
 */
void cycleDisposition(byte *resident);

/**
 * Cache average party thievery for the hide and surprise checks. Return false for an invalid party.
 */
bool prepareEncounterReaction(byte *resident, uint size);

/**
 * Draw an encounter reaction roll from one to 100 and advance the resident seed.
 */
bool rollEncounterReaction(byte *resident, uint16 &roll);

/**
 * Resolve Hide or Run in place, replacing the action key with attack or success. A successful
 * escape also applies the retreat consequences.
 */
bool resolveEncounterAction(byte *state, uint size, uint16 &key, uint16 &roll);

/**
 * Save party order and count for combat restoration, then clear the previous treasure.
 */
bool saveEncounterParty(byte *state, uint size);

/**
 * Connects encounter checks to the current map and party.
 */
class PlayEncounterServices {
public:
	/**
	 * Allow encounter services to be destroyed through their play interface.
	 */
	virtual ~PlayEncounterServices() {}

	/**
	 * Report whether an encounter or lost-party view has interrupted the turn.
	 */
	virtual bool isTurnSuspended() const { return false; }

	/**
	 * Rebuild the play screen after relocating a lost party and report success.
	 */
	virtual bool redrawScreen() = 0;

	/**
	 * Refresh the map boundary at the party's new position and report success.
	 */
	virtual bool refreshBoundary() = 0;

	/**
	 * Show the lost-party notice and arrange for acknowledgement before relocation.
	 */
	virtual bool showLostMessageAndWait() = 0;

	/**
	 * Open the encounter prepared in resident state and report whether it started.
	 */
	virtual bool startEncounter() = 0;
};

/**
 * Return to the entry cell, clear treasure and count the retreat. Unless protected by Time
 * Distortion, members with a condition code at least Asleep are marked dead.
 */
bool applyPartyRetreat(byte *resident, uint residentSize);

/**
 * Test the chosen food, gold or gem offer against monster preferences and the roll. Charge
 * accepted offers and set choice to success or attack. A zero amount leaves choice unchanged.
 */
bool resolveBribe(byte *resident, uint residentSize, uint32 amount,
			byte threshold, byte roll, uint16 &choice);

/**
 * Move a lost party to the map entry point and refresh the boundary before redrawing.
 */
bool finishLostParty(byte *resident, uint residentSize, PlayEncounterServices &services);

/**
 * Skip marked event tiles. Otherwise test for a random encounter or for getting lost outdoors
 * without a Navigator. A deferred notice resumes through finishLostParty().
 */
bool processRandomEncounter(byte *resident, uint residentSize, PlayEncounterServices &services);

/**
 * Clear per-encounter flags and battle experience and return the previous panel mode for later restoration.
 */
bool setupEncounterState(byte *resident, uint residentSize, byte &savedDisplayMode);

/**
 * Count consecutive visible monster IDs and include the stored reserve count when a reserve ID
 * is present.
 */
bool countSeededMonsters(byte *resident, uint residentSize);

/**
 * Average thievery across the party using integer division. Reject empty, oversized or invalid parties.
 */
bool getAveragePartyThievery(const byte *resident, uint residentSize, byte &average);

/**
 * Roll surprise only for an unset encounter mode. Party surprise depends on thievery and Guard
 * Dog prevents monster surprise.
 */
bool calculateCombatSurprise(byte *resident, uint residentSize);

/**
 * Derive a disposition-adjusted budget from total maximum hit points and record the highest
 * halved character level for tier selection.
 */
bool calculateEncounterBudget(byte *resident, uint residentSize);

/**
 * Update and return the stop flag based on visible and reserve tier costs, the map limit and
 * the 250-monster cap.
 */
bool encounterLimitReached(byte *resident);

/**
 * Select a tier within the map limits, decode one monster and roll its group size. Add members
 * to the encounter, using reserves beyond the visible slots.
 */
bool appendRandomMonsterGroup(byte *resident, uint residentSize,
		const byte *monsters, uint monsterSize);

/**
 * Save the display mode, count seeded opponents and fill nonfixed encounters to budget. Supply
 * a random opponent if the resulting encounter is empty.
 */
bool prepareCombatEncounter(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte &savedDisplayMode);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
