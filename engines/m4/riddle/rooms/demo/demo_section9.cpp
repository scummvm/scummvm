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

#include "m4/riddle/rooms/demo/demo_section9.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

Section9::Section9() : Section() {
	add(901, &_room901);
	add(902, &_room902);
	add(903, &_room903);
	add(905, &_room905);
	add(906, &_room906);
	add(951, &_room951);
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
