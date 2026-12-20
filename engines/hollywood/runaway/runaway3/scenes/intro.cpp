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

#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

void RunawayEngine::startDemo() {
	playMovie("DATAVZ01.000");
	playMovie("DATAVZ02.000");
	_state.items.push_back(kFunnel);
	enter(kCorridor, Common::Point(324, 520), 3);
	playMovie("DATAVZ03.000");
	animate(6, 0, 13, 7);
	say(0, 70);
	walkTo(798, 496, 1);
	say(0, 71);
	walkTo(798, 496, 4);
	say(0, 72);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
