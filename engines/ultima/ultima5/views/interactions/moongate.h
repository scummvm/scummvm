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

#ifndef ULTIMA5_VIEWS_INTERACTIONS_MOONGATE_H
#define ULTIMA5_VIEWS_INTERACTIONS_MOONGATE_H

#include "ultima/ultima5/views/interactions/interaction.h"

namespace Ultima {
namespace Ultima5 {
namespace Views {
namespace Interactions {

/**
 * The party stepping through a moongate: the party fades from sight as the gate collapses, and then
 * is where the moons' phases have sent it, or at midnight is taken to a shrine
 */
class Moongate : public Interaction {
private:
	int _height;
	byte _partyTile;
	Interaction *_next = nullptr;

	void finish();

public:
	Moongate(MessageLog &log);
	~Moongate() override;

	bool keypress(const KeypressMessage &) override {
		return false;
	}

	bool takesTime() const override {
		return false;
	}

	bool controlsMoongates() const override {
		return true;
	}

	int tick() override;
	Interaction *takeNext() override;
};

} // namespace Interactions
} // namespace Views
} // namespace Ultima5
} // namespace Ultima

#endif
