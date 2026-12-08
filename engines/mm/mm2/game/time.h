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

#ifndef MM_MM2_GAME_TIME_H
#define MM_MM2_GAME_TIME_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

struct WorldTimeChanges {
	bool redrawSidePanel;
	bool redrawDate;
	bool dayAdvanced;
};

class WorldTimeServices {
public:
	virtual ~WorldTimeServices() {}
	virtual bool redrawLightEffectPanel() = 0;
};

bool advanceTime(int16 ticks, byte *resident, uint residentSize, byte *roster,
		uint rosterSize, const uint16 *partySlots, uint partySlotCount, int16 partyCount,
		WorldTimeChanges &changes, WorldTimeServices *services = nullptr);

bool tickMovementEffects(byte *resident, uint residentSize, bool &redrawSidePanel);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
