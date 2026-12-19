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
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/scene0842.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace Sea {

// scene_pickIdleAni (453630)
AniObject *pickIdleAni(Game &game) {
	AniObject *ani;

	do {
		const int id = randomNumber() % 4 + 938;

		ani = game._scene->aniById(id, randomNumber() % 4);
	} while (ani->_flags & 4);

	return ani;
}

// AniObject_resetMovement (453E30)
void resetMovement(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (!movement)
		return;

	movement->setLast();
	ani->setPos(ani->pivotX(), ani->pivotY());
}

// scene_checkExitPos (453E60)
int checkExitPos(Game &game, int x, int y) {
	State &s = state();
	bool out = false;

	if (s._steerMode)
		out = x > (510 - y) / 3 + s._scrollMax - 380;

	if (!out)
		return 0;

	resetMovement(game._hero);
	Ani::moveToStaticOrIdle(game._hero, 855);

	return 855;
}

// Scene0842_hitBoy (454D30)
bool hitBoy(Game &game, AniObject *obj, int flipped, int side) {
	State &s = state();
	AniObject *hero = game._hero;

	if (!Ani::pixelOverlap(obj, hero))
		return false;

	s._hit = 1;
	Ani::queueMessageQueue(hero, nullptr);
	resetMovement(hero);
	s._waitStatics = 0;
	s._moveLock = 0;
	Ani::stopAnimPlain(hero);

	if (!flipped) {
		s._waitStatics = 17;

		if (side >= 0) {
			if (side <= 1)
				s._knockback = -13;
			else if (side == 2)
				s._knockback = 13;
		}

		Ani::startAnim(hero, 475, 0);
	} else {
		s._waitStatics = 16401;

		if (side == 0 || side == 2)
			s._knockback = 13;
		else if (side == 1)
			s._knockback = -13;

		Ani::startAnim(hero, 546, 0);
	}

	s._drift = 0;

	if (game._statusBar) // crash guard: the scene has no status bar
		game._statusBar->stepIcon(6, 0);

	return true;
}

// Scene0842_checkMineHits (454EC0)
void checkMineHits(Game &game, int first) {
	State &s = state();
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int flipped = hero->_flags & 8;

	if (!s._hit) {
		int id = static_cast<uint16>(first);

		for (int base = 0; base <= 16; base += 4) {
			for (int copy = 0; copy < 4; copy++) {
				AniObject *ani = scene->aniById(id, copy);

				if (!ani)
					continue;

				if ((flipped && ani->pivotX() < hero->pivotX()) || (!flipped && ani->pivotX() > hero->pivotX())) {
					if (!hitBoy(game, ani, flipped, 0))
						continue;

					// crash guard: the original writes past the mines when a fifth animation exists
					if (base + copy < kMines)
						s._minePush[base + copy] = (hero->_flags & 8) ? -10 : 10;
				}
			}

			id++;
		}
	}

	const int knockback = s._knockback;

	if (!knockback) {
		g_ngi->_scrollSpeed = 2;
		return;
	}

	g_ngi->_scrollSpeed = 4;

	if (knockback > 0 && view.right < s._scrollMax - 8)
		scene->_x = 20;
	else if (knockback < 0 && view.left > s._scrollMin + 8)
		scene->_x = -20;
	else
		scene->_x = 0;

	int x = hero->pivotX();

	if (knockback > 0) {
		x += kKnockback[knockback];
		s._knockback = knockback - 1;
	} else {
		x -= kKnockback[-knockback];
		s._knockback = knockback + 1;
	}

	hero->setPos(x, hero->pivotY());
}

} // End of namespace Sea

} // End of namespace Newbarmalei

} // End of namespace NGI
