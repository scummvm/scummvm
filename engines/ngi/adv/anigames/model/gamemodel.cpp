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

#include "ngi/adv/anigames/model/gamemodel.h"

namespace NGI {

namespace AniGames {

// Game_update (421720)
void GameModel::update() {
	_parts._clock->tick();
	_host->updateMapView();
	_parts._objects->tick();
	_parts._scenario->tick();
	_parts._records->onDay(_parts._clock->totalDays());
	_parts._deals->onDay(_parts._clock->totalDays());
	_parts._office->onDay();
	_parts._events->process(*_host);
	_parts._end->onDay(*_parts._clock, *_parts._leo, *_parts._grid, *_parts._misc);
	_parts._leo->ageTick(_parts._clock->totalDays(), *_parts._misc);
}

// Game_serialize (4215B0)
void GameModel::save(Common::WriteStream &stream) {
	_parts._clock->save(stream);
	_parts._grid->save(stream);
	_parts._leo->save(stream);
	_parts._objects->save(stream);
	_host->savePart(Host::kSelection, stream);
	_host->savePart(Host::kMapView, stream);
	_parts._funds->save(stream);
	_parts._year->save(stream);
	_parts._office->save(stream);
	_parts._state->save(stream);
	_host->savePart(Host::kMapState, stream);
	_parts._scenario->save(stream);
	_parts._records->saveDay(stream);
	_parts._deals->saveDay(stream);
	_parts._end->save(stream);
	_parts._records->save(stream);
	_parts._deals->save(stream);
}

void GameModel::load(Common::ReadStream &stream) {
	_parts._clock->load(stream);
	_parts._grid->load(stream);
	_parts._leo->load(stream);
	_parts._objects->load(stream);
	_host->loadPart(Host::kSelection, stream);
	_host->loadPart(Host::kMapView, stream);
	_parts._funds->load(stream);
	_parts._year->load(stream);
	_parts._office->load(stream);
	_parts._state->load(stream);
	_host->loadPart(Host::kMapState, stream);
	_parts._scenario->load(stream);
	_parts._records->loadDay(stream);
	_parts._deals->loadDay(stream);
	_parts._end->load(stream);
	_parts._records->load(stream);
	_parts._deals->load(stream);
}

} // End of namespace AniGames

} // End of namespace NGI
