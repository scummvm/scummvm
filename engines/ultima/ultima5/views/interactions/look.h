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
	enum State {
		STATE_DIRECTION,
		STATE_SIGN,
		STATE_COIN,
		STATE_WISH,
		STATE_FOUNTAIN,
		STATE_SKY
	};

	// A planet that is shown in the sky, and which of the party's marks are on it
	struct Planet {
		int _x = 0;
		int _y = 0;
		bool _marked = false;
	};

	State _state = STATE_DIRECTION;
	DirectionChooser _chooser;
	PartyMemberChooser _member;
	LineInput _wish;
	Common::Array<byte> _sign;
	uint _signPos = 0;
	bool _waiting = false;
	int _x = 0;
	int _y = 0;
	Common::Array<Common::Point> _stars;
	Common::Array<Planet> _planets;

	/**
	 * Has the well be asked about, and the coin dropped in it
	 */
	void askWell();

	/**
	 * Says what comes of a wish that was made at the well
	 */
	void wished(const Common::String &wish);

	/**
	 * Has the sky be looked at through a window, which does harm if it is by day
	 */
	void lookAtSky();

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
	void draw(View &view) override;
};

} // namespace Interactions
} // namespace Views
} // namespace Ultima5
} // namespace Ultima

#endif
