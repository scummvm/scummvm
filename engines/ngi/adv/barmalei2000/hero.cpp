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

#include "ngi/ngi.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/hero.h"

namespace NGI {

namespace Barmalei2000 {

namespace Ani = Barmalei::Ani;

namespace {

// the library scene and its animation that gives the movements of the hero
const int kLibraryScene = 429;
const int kHeroSource = 430;

}

Borrow::Borrow(Barmalei::Core &game) : _game(game), _object(game) {
}

// Hero_borrowMovements (43BF10)
void Borrow::borrowMovements(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next,
		AniObject *source) {
	_statics = statics;
	_movements = movements;

	if (!source) {
		Barmalei::Scene *library = _game.sceneById(kLibraryScene);

		source = library ? library->aniById(kHeroSource, 0) : nullptr;
	}

	// crash guard: the original takes the animations without a test
	if (!source || !_game._hero)
		return;

	for (int i = 0; statics[i]; i++) {
		Statics *item = source->getStatic(statics[i]);

		if (item)
			Ani::addStatics(_game._hero, item);
	}

	Barmalei::takeMovements(source, _game._hero, movements, prev, next);
	_source = source;
}

// Hero_borrowMovementsFor (43C030)
void Borrow::borrowMovementsFor(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next,
		AniObject *target) {
	_object.borrowMovementsFor(statics, movements, prev, next, target);
}

// Stage_unloadScene (43C570): the statics and the movements of the hero go back
void Borrow::restoreHero() {
	if (!_movements && !_statics)
		return;

	if (_source && _game._hero && _movements)
		Barmalei::giveMovementsBack(_game._hero, _source, _movements);

	if (_statics && _game._hero) {
		for (int i = 0; _statics[i]; i++) {
			Statics *item = _game._hero->getStatic(_statics[i]);

			if (item)
				Ani::removeStatics(_game._hero, item);
		}
	}

	_statics = nullptr;
	_movements = nullptr;
}

// Hero_restoreMovements (43C150)
void Borrow::restoreObject() {
	_object.restoreObject();
}

} // End of namespace Barmalei2000

} // End of namespace NGI
