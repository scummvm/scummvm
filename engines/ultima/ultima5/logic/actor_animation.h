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

#ifndef ULTIMA5_LOGIC_ACTOR_ANIMATION_H
#define ULTIMA5_LOGIC_ACTOR_ANIMATION_H

#include "ultima/ultima5/data/savegame.h"

namespace Ultima {
namespace Ultima5 {

/**
 * The little movements of the people and creatures that are shown, in place, as they stand or go about
 */
class ActorAnimation {
public:
	/**
	 * Takes one of the actors a step on in how it is shown
	 */
	static void step(Data::ActorRecord &actor);
};

} // namespace Ultima5
} // namespace Ultima

#endif
