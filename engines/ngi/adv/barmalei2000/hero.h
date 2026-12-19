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

#ifndef NGI_BARMALEI2000_HERO_H
#define NGI_BARMALEI2000_HERO_H

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/borrow.h"
#include "ngi/adv/barmalei/flock.h"

namespace NGI {

namespace Barmalei {

class Core;

}

namespace Barmalei2000 {

/** The statics and movements that a scene takes over from the animations of the library scene */
class Borrow {
public:
	explicit Borrow(Barmalei::Core &game);

	/** Hero_borrowMovements (43BF10): the hero takes statics and movements of the source
	 *  (animation 430 of scene 429 without one); prev and next are the statics at the ends */
	void borrowMovements(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next,
		AniObject *source = nullptr);
	/** Hero_borrowMovementsFor (43C030): from the animation 593 to the object; statics may be null */
	void borrowMovementsFor(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next, AniObject *target);
	/** Stage_unloadScene (43C570), the part that gives the hero's statics and movements back */
	void restoreHero();
	/** Hero_restoreMovements (43C150): the same for the object of borrowMovementsFor */
	void restoreObject();

	bool hero() const { return _movements || _statics; }
	bool object() const { return _object.object(); }

private:
	Barmalei::Core &_game;
	/** The part for another object is the one of the family layer */
	Barmalei::Borrow _object;

	/** The statics (IDB: heroMovementsList), the movements (heroStaticsList), the source */
	const uint16 *_statics = nullptr;
	const uint16 *_movements = nullptr;
	AniObject *_source = nullptr;
};

/** The birds of the library scene 429 that fly through a scene (404560..404DF0) */
class Flock : public Barmalei::Flock {
public:
	explicit Flock(Barmalei::Core &game) : Barmalei::Flock(game) {}

protected:
	/** Flock_spawn (4045B0) sets the field at +24 of a bird to 3 */
	int birdDepth() const override { return 3; }
};

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
