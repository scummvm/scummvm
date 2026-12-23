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

bool prepareCaveEncounter(byte *state);

enum { kQuestLord = 0x55c4 };

bool checkCircusBooth(const byte *state, bool &eligible);

bool checkEraTravel(const byte *state, bool &permitted);

void clearCaveEvent(byte *state);

bool enterCaveSlide(byte *state);

bool exchangePartyGold(byte *resident);

void leaveQuestLord(byte *state);

byte selectCaveEra(byte *state, byte index);

void setCavePosition(byte *state, byte x, byte y);

struct QuestVisit {
	struct Reward {
		byte target;
		uint32 experience;
	};
	uint32 completion = 0;
	Reward rewards[8];
	uint count = 0;
	bool reminder = false;
	byte flags = 0, target = 0;
};

class CaveArrivalServices {
public:
	virtual ~CaveArrivalServices() {}

	virtual void refreshBoundary() = 0;

	virtual bool redrawCaveArrival() = 0;
};

bool finishCaveArrival(byte *state, CaveArrivalServices &services, bool redraw = false);

bool loadQuestMonster(byte *state, uint size, const byte *monsters, uint monsterSize, byte id);

bool prepareQuestTargets(byte *state, uint size, const byte *monsters, uint monsterSize, byte lord, const QuestVisit &visit);

bool acceptCaveQuest(byte *state, byte lord, uint choice, byte &target, bool &changed);

bool visitQuestLord(byte *state, byte lord, const Data::ItemPrices &basePrices, QuestVisit &visit);

bool applySlidePenalty(byte *state);

bool playCircusBooth(byte *state, byte booth, bool eligible, uint &message);

bool takeRackItem(byte *state, byte rack, byte &item, bool &found);

bool tradeCaveMember(byte *resident, byte trade, uint index, uint &message);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
