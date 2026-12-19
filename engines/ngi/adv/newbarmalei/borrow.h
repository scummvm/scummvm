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

#ifndef NGI_NEWBARMALEI_BORROW_H
#define NGI_NEWBARMALEI_BORROW_H

#include "ngi/ngi.h"

namespace NGI {

namespace Newbarmalei {

class Game;

/** The statics and movements that a scene takes over from the animations of the library scene */
class Borrow {
public:
	explicit Borrow(Game &game);

	/** Hero_borrowMovements (45BAF0): the hero takes statics and movements of the animation 430;
	 *  prev and next give the statics at the ends of the movements, 0 keeps them */
	void borrowMovements(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next);
	/** Hero_borrowMovementsFor (45BC00): from the animation 593 to the object; statics may be null */
	void borrowMovementsFor(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next, AniObject *target);
	/** The part of Stage_unloadScene (45C130) that gives the statics and the movements of 430 back */
	void restoreHero();
	/** Hero_restoreMovements (45BD20): the same for the object of borrowMovementsFor */
	void restoreObject();

	bool hero() const { return _movementsA || _staticsA; }
	bool object() const { return _movementsB || _staticsB; }

private:
	Game &_game;

	/** g_savedStatA, g_savedMovA */
	const uint16 *_staticsA = nullptr;
	const uint16 *_movementsA = nullptr;
	/** g_savedStatB, g_savedMovB, g_savedObjB */
	const uint16 *_staticsB = nullptr;
	const uint16 *_movementsB = nullptr;
	AniObject *_objectB = nullptr;
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
