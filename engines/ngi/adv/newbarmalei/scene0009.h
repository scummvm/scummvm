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
#ifndef NGI_NEWBARMALEI_SCENE0009_H
#define NGI_NEWBARMALEI_SCENE0009_H

#include "common/list.h"

#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {

namespace Newbarmalei {

/** The variables of the flight over the clouds (scene 9) that the fall of scene 83 uses too */
struct Flight {
	/** cloudList (4E74B8): the animations of the clouds, in the scene 83 the birds */
	Common::List<AniObject *> _clouds;
	/** dword_4E74A8, dword_4E74AC: the scroll of the scene in every tick */
	int _scrollDx = 0;
	int _scrollDy = 0;
};

Flight &flight();

/** Scene0009_spawnClouds (40EC80): mode 1 the first wave, 2 the clouds on the left */
void spawnClouds(Game &game, int mode);

/** Scene0083_init (4419D0): the fall of the boy */
void initFall(Game &game);

/** Scene0083_initFromFlight (40FB40): the flight goes over into the fall */
void initFallFromFlight(Game &game);

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
