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



#ifndef NGI_ANIGAMES_CLIENT_PANDA_H
#define NGI_ANIGAMES_CLIENT_PANDA_H

#include "common/ptr.h"

#include "ngi/adv/anigames/client/automove.h"

namespace NGI {

class PictureObject;

namespace AniGames {

class GameSystem;

/** Panda (0x14 bytes, ctor 100090E0): the panda that walks to the edge of the screen and waves */
class Panda {
public:
	explicit Panda(GameSystem *system);

	/** Panda_create (10009130): the frames the panda shows up, starts to talk and waves */
	void create(uint show, uint start, uint bye);
	/** Panda_update (10009390) */
	void update(uint frame);
	/** Panda_release (10009630) */
	void release();

private:
	GameSystem *_system;
	Common::ScopedPtr<AutoObject> _auto;
	PictureObject *_picture = nullptr;
	uint _show = 0;
	uint _start = 0;
	uint _bye = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
