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

#ifndef M4_RIDDLE_ROOMS_DEMO_ROOM_H
#define M4_RIDDLE_ROOMS_DEMO_ROOM_H

#include "m4/riddle/rooms/room.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

/**
 * The demo reuses candleman shadow series for Mei Chen's shadow
 */
extern const char *DEMO_MEI_SHADOW_NAMES[];

class Room : public Rooms::Room {
protected:
	static void fadeOut(int trigger, int ticks = 20);
	static void escapePressed(void *, void *);

	/**
	 * Draws centred text lines over the screen and removes them again
	 */
	static void showNotice(const char *const *lines, const int *ys, int count);
	static void clearNotice();

	/**
	 * Leaves to the demo's end screen
	 */
	static void endDemo();

public:
	Room() : Rooms::Room() {}
	~Room() override {}
};

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4

#endif
