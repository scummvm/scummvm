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

#ifndef MM_MM2_GAME_TIME_H
#define MM_MM2_GAME_TIME_H

#include "common/func.h"
#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Consequences of advancing the game clock that the caller must handle.
 */
struct WorldTimeChanges {
	bool redrawSidePanel; ///< Refresh the side panel after the time change.
	bool redrawDate;      ///< Update the date shown to the player.
	bool dayAdvanced;     ///< The advance crossed a day boundary.
};

/**
 * Advance the subday clock and update the calendar and party ages on a day boundary. Report
 * required panel and date redraws and propagate a failed light refresh.
 */
bool advanceTime(int16 ticks, byte *resident, uint residentSize, byte *roster,
		uint rosterSize, const uint16 *partySlots, uint partySlotCount, int16 partyCount,
		WorldTimeChanges &changes, const Common::Functor0<bool> *redrawLight = nullptr);

/**
 * Decrement Eagle Eye outdoors or Wizard Eye indoors and report whether the visible effects
 * panel needs updating.
 */
bool tickMovementEffects(byte *resident, uint residentSize, bool &redrawSidePanel);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
