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

#ifndef ULTIMA5_VIEWS_INTERACTIONS_LOOK_H
#define ULTIMA5_VIEWS_INTERACTIONS_LOOK_H

#include "ultima/ultima5/views/interactions/interaction.h"

namespace Ultima {
namespace Ultima5 {
namespace Views {
namespace Interactions {

/**
 * Names what lies on the map next to the party in a chosen direction
 */
class Look : public Interaction {
private:
	DirectionChooser _chooser;
	Common::Array<byte> _sign;
	uint _signPos = 0;
	bool _waiting = false;

	/**
	 * Finds what is written on the sign at a place on the map
	 */
	void put(const Common::String &text);

	bool findSign(int level, int x, int y);

	/**
	 * Prints the sign from where it is up to a pause in it
	 * @returns		True if all of it has been printed
	 */
	bool printSign();

	/**
	 * Prints the poster of those that are wanted
	 */
	void printPoster();

public:
	Look(MessageLog &log) : Interaction(log) {}

	bool keypress(const KeypressMessage &msg) override;
};

} // namespace Interactions
} // namespace Views
} // namespace Ultima5
} // namespace Ultima

#endif
