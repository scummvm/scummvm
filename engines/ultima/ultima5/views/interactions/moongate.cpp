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

#include "ultima/ultima5/views/interactions/moongate.h"
#include "ultima/ultima5/views/interactions/shrine.h"
#include "ultima/ultima5/ultima5.h"

namespace Ultima {
namespace Ultima5 {
namespace Views {
namespace Interactions {

constexpr int GATE_FULL_HEIGHT = 0x10;
constexpr int SHRINE_MINUTES = 10;

Moongate::Moongate(MessageLog &log) : Interaction(log), _height(GATE_FULL_HEIGHT) {
	Data::Savegame &sg = _G(savegame);

	g_engine->sound().pulse(0x170C, 1, 30000, 2000, 2);

	// The party is gone from sight, in the gate
	_partyTile = sg._partyTile;
	sg._partyTile = 0;
	WorldLogic::syncPartyObject(sg);
	sg._moongateHeight = _height;
}

Moongate::~Moongate() {
	delete _next;
}

int Moongate::tick() {
	Data::Savegame &sg = _G(savegame);

	if (_height > 1) {
		sg._moongateHeight = --_height;
		return TICK_REDRAW;
	}

	finish();
	return TICK_DONE;
}

void Moongate::finish() {
	Data::Savegame &sg = _G(savegame);

	sg._moongateHeight = 0;
	_G(world).setTile(sg._mapX, sg._mapY, Data::TILE_GRASS);
	_G(visibility).invalidate();

	sg._partyTile = _partyTile;
	WorldLogic::syncPartyObject(sg);

	if (sg._hour == 0 && sg._minute < SHRINE_MINUTES)
		_next = new Shrine(_log, false, false);
	else
		WorldLogic::jumpToMoonstone(sg, WorldLogic::gateMoonstone(sg));
}

Interaction *Moongate::takeNext() {
	Interaction *next = _next;
	_next = nullptr;
	return next;
}

} // namespace Interactions
} // namespace Views
} // namespace Ultima5
} // namespace Ultima
