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

#ifndef MM_MM2_GAME_CAVE_RULES_H
#define MM_MM2_GAME_CAVE_RULES_H

#include "common/scummsys.h"
#include "mm/mm2/data/equipment.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Clear the encounter list and choose a monster from the current map row, placing one copy per
 * party member. Reject an oversized party or failed roll.
 */
bool prepareCaveEncounter(byte *state);

/**
 * Resident offset of the quest giver selected for the cave visit.
 */
enum {
	kQuestLord = 0x55c4 ///< Zero for Hoardall, one for Slayer.
};

/**
 * Report whether any party member has the circus eligibility flag. Return false for an invalid
 * party count or slot.
 */
bool checkCircusBooth(const byte *state, bool &eligible);

/**
 * Check for a member with the time travel flag. Report permission separately from a party
 * lookup failure.
 */
bool checkEraTravel(const byte *state, bool &permitted);

/**
 * Disable the event under the party in both the current cell and stored map flags.
 */
void clearCaveEvent(byte *state);

/**
 * Match the party's coordinates to a slide entrance, disable its event and move to the paired
 * exit. Return false if no slide matches.
 */
bool enterCaveSlide(byte *state);

/**
 * Convert each regular adventurer's entire gold balance to three times as much experience.
 * Skip hirelings and reject invalid party indices.
 */
bool exchangePartyGold(byte *resident);

/**
 * Move the party to the exit cell associated with the current quest lord.
 */
void leaveQuestLord(byte *state);

/**
 * Set the exit coordinates for the chosen era and return its destination map. Choices from
 * index four onward also change the calendar slot.
 */
byte selectCaveEra(byte *state, byte index);

/**
 * Replace the party's cell coordinates without loading a new map or sampling its surroundings.
 */
void setCavePosition(byte *state, byte x, byte y);

/**
 * Quest results retained while the cave view displays successive rewards.
 */
struct QuestVisit {
	/**
	 * One item or monster turned in during a visit to a quest giver.
	 */
	struct Reward {
		byte target;       ///< Item ID for Hoardall or monster ID for Slayer.
		uint32 experience; ///< Experience awarded for this target.
	};
	uint32 completion = 0; ///< Experience for completing the quest.
	Reward rewards[8];     ///< Turn-ins in party order, at most one per party member.
	uint count = 0;        ///< Number of populated reward entries.
	bool reminder = false; ///< Show the outstanding assignment after the rewards.
	byte flags = 0;        ///< Quest flags of the member receiving a reminder.
	byte target = 0;       ///< Requested item or monster ID when reminder is set.
};

/**
 * Refreshes the scene after the cave rules have moved the party.
 */
class CaveArrivalServices {
public:
	/**
	 * Allow the arrival service to be destroyed through its interface.
	 */
	virtual ~CaveArrivalServices() {}

	/**
	 * Reevaluate the map edge and sight lines at the cave destination.
	 */
	virtual void refreshBoundary() = 0;

	/**
	 * Repaint the arrival scene and report whether drawing completed.
	 */
	virtual bool redrawCaveArrival() = 0;
};

/**
 * Refresh the destination boundary, optionally redraw and request a tile check after a
 * successful arrival.
 */
bool finishCaveArrival(byte *state, CaveArrivalServices &services, bool redraw = false);

/**
 * Set the first encounter ID and decode its 26-byte monster entry for the quest display.
 * Return false if the entry cannot be decoded.
 */
bool loadQuestMonster(byte *state, uint size, const byte *monsters, uint monsterSize, byte id);

/**
 * Decode monster records needed for the lord's rewards and outstanding target reminder. Leave
 * the last decoded target in resident memory.
 */
bool prepareQuestTargets(byte *state, uint size, const byte *monsters, uint monsterSize, byte lord, const QuestVisit &visit);

/**
 * Assign the lord's item or monster target to the party, or flag members eligible for the
 * final quest. Report whether assignments changed.
 */
bool acceptCaveQuest(byte *state, byte lord, uint choice, byte &target, bool &changed);

/**
 * Resolve returning members' quests, consume requested items and award experience. Populate
 * the visit with rewards, reminders and the next offer.
 */
bool visitQuestLord(byte *state, byte lord, const Data::ItemPrices &basePrices, QuestVisit &visit);

/**
 * Halve each member's current fields from alignment through Endurance and halve remaining
 * spell points. Stop on an invalid roster slot.
 */
bool applySlidePenalty(byte *state);

/**
 * Consume eligible members' circus flags for a booth attribute bonus, or roll for a backpack
 * prize. Select the response message for the outcome.
 */
bool playCircusBooth(byte *state, byte booth, bool eligible, uint &message);

/**
 * Roll an item in the rack's range and try to place it in the first free backpack slot. A full
 * party inventory leaves found false.
 */
bool takeRackItem(byte *state, byte rack, byte &item, bool &found);

/**
 * Apply the selected member's maximum health service or exchange gold or gems for experience.
 * Return the response message separately from processing errors.
 */
bool tradeCaveMember(byte *resident, byte trade, uint index, uint &message);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
