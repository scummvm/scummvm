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
#include "ngi/adv/newbarmalei/borrow.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// the library scene and its animations that give their movements
const int kLibraryScene = 429;
const int kHeroSource = 430;
const int kObjectSource = 593;

AniObject *libraryAni(Game &game, int id) {
	Scene *scene = game.sceneById(kLibraryScene);

	return scene ? scene->aniById(id, 0) : nullptr;
}

// the movements go to the target, with the statics of the target at their ends
void takeMovements(AniObject *source, AniObject *target, const uint16 *movements, const uint16 *prev, const uint16 *next) {
	for (int i = 0; movements[i]; i++) {
		Movement *movement = source->getMovement(movements[i]);

		if (!movement)
			continue;

		if (prev[i])
			movement->_prevStatic = target->getStatic(prev[i]);

		if (next[i])
			movement->_nextStatic = target->getStatic(next[i]);

		Ani::addMovement(target, movement);
	}
}

// the movements go back to the source, the reversed ones first; their ends are its statics again
void giveMovementsBack(AniObject *object, AniObject *source, const uint16 *movements) {
	for (int pass = 0; pass < 2; pass++) {
		for (int i = 0; movements[i]; i++) {
			Movement *movement = object->getMovement(movements[i]);

			if (!movement || (movement->_currMovement != nullptr) != (pass == 0))
				continue;

			Statics *next = movement->_nextStatic ? source->getStatic(static_cast<uint16>(movement->_nextStatic->_id)) : nullptr;
			Statics *prev = movement->_prevStatic ? source->getStatic(static_cast<uint16>(movement->_prevStatic->_id)) : nullptr;

			movement->_nextStatic = next;
			movement->_prevStatic = prev;
			Ani::removeMovement(object, movement);
		}
	}
}

}

Borrow::Borrow(Game &game) : _game(game) {
}

// Hero_borrowMovements (45BAF0)
void Borrow::borrowMovements(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next) {
	AniObject *source = libraryAni(_game, kHeroSource);

	_staticsA = statics;
	_movementsA = movements;

	if (!source || !_game._hero)
		return;

	for (int i = 0; statics[i]; i++) {
		Statics *item = source->getStatic(statics[i]);

		if (item)
			Ani::addStatics(_game._hero, item);
	}

	takeMovements(source, _game._hero, movements, prev, next);
}

// Hero_borrowMovementsFor (45BC00)
void Borrow::borrowMovementsFor(const uint16 *statics, const uint16 *movements, const uint16 *prev, const uint16 *next, AniObject *target) {
	AniObject *source = libraryAni(_game, kObjectSource);

	_staticsB = statics;
	_movementsB = movements;
	_objectB = target;

	if (!source || !target)
		return;

	for (int i = 0; statics && statics[i]; i++) {
		Statics *item = source->getStatic(statics[i]);

		if (item)
			Ani::addStatics(target, item);
	}

	takeMovements(source, target, movements, prev, next);
}

// Stage_unloadScene (45C130): the statics and the movements of the hero go back
void Borrow::restoreHero() {
	if (!_movementsA && !_staticsA)
		return;

	AniObject *source = libraryAni(_game, kHeroSource);

	if (source && _game._hero && _movementsA)
		giveMovementsBack(_game._hero, source, _movementsA);

	if (_staticsA && _game._hero) {
		for (int i = 0; _staticsA[i]; i++) {
			Statics *item = _game._hero->getStatic(_staticsA[i]);

			if (item)
				Ani::removeStatics(_game._hero, item);
		}
	}

	_staticsA = nullptr;
	_movementsA = nullptr;
}

// Hero_restoreMovements (45BD20)
void Borrow::restoreObject() {
	if (!_movementsB && !_staticsB)
		return;

	AniObject *source = libraryAni(_game, kObjectSource);

	if (source && _objectB && _movementsB)
		giveMovementsBack(_objectB, source, _movementsB);

	if (_staticsB && _objectB) {
		for (int i = 0; _staticsB[i]; i++) {
			Statics *item = _objectB->getStatic(_staticsB[i]);

			if (item)
				Ani::removeStatics(_objectB, item);
		}
	}

	_staticsB = nullptr;
	_movementsB = nullptr;
}

} // End of namespace Newbarmalei

} // End of namespace NGI
