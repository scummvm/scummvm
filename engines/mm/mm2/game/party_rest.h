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

#ifndef MM_MM2_GAME_PARTY_REST_H
#define MM_MM2_GAME_PARTY_REST_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Return whether the current cell permits resting.
 */
bool canRestHere(const byte *resident);

/**
 * Provides time, travel and display operations needed when the party rests.
 */
class RestServices {
public:
	/**
	 * Allow the rest handler to be destroyed through the service interface.
	 */
	virtual ~RestServices() {}

	/**
	 * Advance the game clock by the requested rest interval and report success.
	 */
	virtual bool advanceRestTime(int16 ticks) = 0;

	/**
	 * Show the rest result or a message explaining why the party cannot rest.
	 */
	virtual void drawCenteredMessage(const char *message) = 0;

	/**
	 * Refresh the party display after rest changes character statistics.
	 */
	virtual void redrawRestParty() = 0;

	/**
	 * Load the specified destination after resting. An X value of 0xff requests the default entry cell.
	 */
	virtual bool restMapTransition(byte map, byte x, byte y) = 0;

	/**
	 * Start the surprise encounter prepared when the party was disturbed.
	 */
	virtual bool startRestEncounter() = 0;
};

/**
 * Pay hirelings before checking for an interruption. If undisturbed, expire protections,
 * recover members and advance time. Insufficient pay displays a message and returns true
 * without resting.
 */
bool completeRest(byte *resident, uint residentSize, RestServices &services);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
