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

const Room kScene2030 = {kCasino, 1280, 720, 20, "RESOURCE.B03", 0, 1, 3};

void RunawayEngine::drawCasino() {
	drawAnimation(8, _animation == 12 ? (_frame + 34) % 47 : 0);
	drawAnimation(9, _animation == 13 && _frame > 29 ? MIN<uint>(10, _frame - 29) : 0);
	drawActor();
	drawAnimation(5, 0, true);
}

void RunawayEngine::playCasinoSequence() {
	enter(kCasino, Common::Point(199, 581), 3);
	animate(12);
	walkTo(363, 544, 0);
	animate(13);
	playMovie("DATAVB15.000");
	_blackout = true;
	for (uint variant = 71; variant <= 75; ++variant)
		say(3, variant);
	_blackout = false;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
