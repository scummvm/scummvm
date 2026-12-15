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

#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

const Room kScene7130 = {
	kEscape, 1024, 600, 8, {0, 0, 0, 0},
	nullptr, 0, nullptr, 0, nullptr, 0,
	nullptr, 0, nullptr
};

void RunawayEngine::enterEscape() {
	animate(6, 0, 117);
	for (uint i = 0; i < 8; i += 2) {
		say(50, i);
		animate(6, 118, 121);
		reply(50, i + 1, 18);
		animate(6, 121, 118);
	}
	say(50, 8);
	animate(6, 122, 172);
	movie(55);
	goTo(2000);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
