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

namespace {

// the animations of the near layer, a row for every variant of the level
const uint16 kLayerAnimations[6][6] = {
	{863, 1943, 1949, 1941, 1947, 1953},
	{863, 1943, 1949, 1941, 1947, 1953},
	{864, 1944, 1950, 865, 1945, 1951},
	{863, 1943, 1949, 1941, 1947, 1953},
	{1892, 1946, 1952, 1942, 1948, 1954},
	{1892, 1946, 1952, 1942, 1948, 1954}
};

// the pictures of the layers, a row of nine for every variant; the read of a row goes one word on
const uint16 kNearPictures[55] = {
	1915, 1917, 1925, 1930, 1931, 0, 0, 0, 0,
	915, 1903, 1924, 1904, 1912, 1917, 1932, 0, 0,
	1919, 1920, 1905, 1906, 1907, 1908, 1926, 1935, 1933,
	1914, 1916, 1917, 1921, 1925, 1910, 1936, 1937, 0,
	1903, 1904, 1923, 1927, 1909, 1920, 1939, 0, 0,
	1916, 1915, 1917, 1921, 1938, 1933, 1935, 0, 0,
	// the word after the table is a slot of the stack in the original
	0
};

// the pictures of the far layer, a row of six for every variant; the read of a row goes one word on
const uint16 kFarPictures[36] = {
	884, 885, 886, 887, 894, 0,
	875, 882, 883, 888, 897, 0,
	889, 877, 878, 879, 914, 0,
	890, 892, 893, 876, 898, 0,
	891, 880, 881, 896, 882, 0,
	895, 888, 891, 876, 882, 899
};

// the pictures of the middle layer; the eleventh is the first word of kNearPictures
const uint16 kMiddlePictures[11] = {1911, 1913, 1918, 1922, 1928, 1929, 1910, 1906, 1940, 1934, 1915};

// the pictures of the front layer
const uint16 kFrontPictures[2] = {1956, 1957};

// a picture of the layers is moved by the places of the layers when it is above them
void liftPicture(Scene *scene, int id) {
	State &s = state();
	PictureObject *picture = scene->pictureById(id, 0);

	if (!picture)
		return;

	if (picture->pivotY() < s._layerOffsetY)
		picture->setPos(picture->pivotX() + s._layerOffsetX, s._layerOffsetY + picture->pivotY());
}

}

// Scene0842_updateMines (4536B0)
void updateMines(Game &game) {
	State &s = state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;

	if (!kMinesAtLevel[levelIndex(game)])
		return;

	for (int id = 938; id <= 941; id++) {
		for (int copy = 0; copy < 4; copy++) {
			const int index = 4 * (id - 938) + copy;
			AniObject *ani = scene->aniById(id, copy);
			int x = ani->pivotX();
			const int y = ani->pivotY();
			const int scrollX = static_cast<int>(scene->_x);

			if ((ani->_flags & 4) && s._mineActive[index]
					&& (y < view.top - 50 || (x < view.left - 50 && scrollX > 0) || (x > view.right + 50 && scrollX < 0))) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::hide(ani);
				s._minePush[index] = 0;
			}

			const int flags = ani->_flags;

			if ((flags & 4) && !(flags & 1) && y > 350) {
				if (s._riding || (flags & 2) || ABS(game._hero->pivotX() - x) >= 150) {
					if (s._mineActive[index]) {
						const int step = static_cast<int>(scene->_x);

						if (step > 0)
							ani->setPos(x - 1, y);
						else if (step < 0)
							ani->setPos(x + 1, y);
					}
				} else {
					MessageQueue *queue = new MessageQueue(scene->queueById(942), 0, true);

					Ani::setQueueObject(queue, id, copy);
					queue->getCommandByIndex(0)->_messageNum = s._mineParam[index];
					queue->next();
				}
			}

			int push = s._minePush[index];

			if (push) {
				if (push >= 0) {
					x += kMinePush[push];
					push--;
				} else {
					x -= kMinePush[-push];
					push++;
				}

				s._minePush[index] = push;
				ani->setPos(x, y);
			}
		}
	}
}

// Scene0842_scrollLayers (4539B0)
void scrollLayers(Game &game, int mines) {
	State &s = state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;

	for (uint i = 0; i < s._layerA.size(); i++) {
		AniObject *ani = s._layerA[i];
		const int x = ani->pivotX();
		const int y = ani->pivotY();
		const int span = 250 * s._layerCountD - 800;
		const int scrollX = static_cast<int>(scene->_x);
		int target;

		if (scrollX > 0 && x + ani->getSomeXY().x < view.left && view.right + span < s._layerLimit) {
			target = x + (view.right - view.left + span);
		} else if (scrollX < 0 && x - ani->getSomeXY().x > view.right) {
			target = x + (view.left - view.right - span);

			if (target >= 0 && target <= 500)
				continue;
		} else {
			continue;
		}

		ani->setPos(target, y);
	}

	for (uint i = 0; i < s._layerD.size(); i++) {
		PictureObject *picture = s._layerD[i];
		const int scrollX = static_cast<int>(scene->_x);

		if (scrollX > 0)
			picture->setPos(picture->pivotX() - 1, picture->pivotY());
		else if (scrollX < 0)
			picture->setPos(picture->pivotX() + 1, picture->pivotY());
	}

	wrapLayer(game, s._layerB, 700 * s._layerCountA - 800, 0);
	wrapLayer(game, s._layerC, 350 * s._layerCountB - 800, 0);
	wrapLayer(game, s._layerD, 600 * s._layerCountC - 800, mines);
}

// Scene0842_wrapLayer (453BB0)
void wrapLayer(Game &game, Common::Array<PictureObject *> &layer, int span, int mines) {
	State &s = state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;

	for (uint i = 0; i < layer.size(); i++) {
		PictureObject *picture = layer[i];
		int x = picture->pivotX();
		const int y = picture->pivotY();
		bool moved = false;
		const int scrollX = static_cast<int>(scene->_x);

		if (scrollX > 0 && x + picture->getFullSize().x < view.left && view.right + span < s._layerLimit) {
			x += view.right + span - view.left;

			if (x < view.left - picture->getFullSize().x || x > view.right)
				picture->setPos(x, y);

			moved = true;
		} else if (scrollX < 0 && x > view.right) {
			x += view.left - span - view.right;

			if (x < view.left - picture->getFullSize().x || x > view.right)
				picture->setPos(x, y);

			moved = true;
		}

		if (!moved || !mines || !kMinesAtLevel[levelIndex(game)])
			continue;

		int count = randomNumber() % 3 + 1;

		if (s._mineBudget > -1 && count > s._mineBudget)
			count = s._mineBudget;

		int param = 0;

		while (count > 0) {
			const int id = randomNumber() % 4 + 938;
			AniObject *ani = scene->aniById(id, randomNumber() % 4);

			if (ani->_flags & 4)
				continue;

			Ani::setStaticsAt(ani, picture->pivotX() + 100, picture->pivotY() + 40, 16, 0);

			const int index = static_cast<uint16>(ani->_copyId) + 4 * static_cast<uint16>(ani->_id) - 3752;

			s._mineParam[index] = param;
			s._mineActive[index] = 1;
			param += 30;
			count--;
		}
	}
}

// Scene0842_setupLayers (455E60)
void setupLayers(Game &game, int first, int second) {
	State &s = state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;

	if (first) {
		if (!scene->_pictureObjects.empty()) { // crash guard: the scene has no picture
			GameObject *background = scene->_pictureObjects[0];

			background->_flags |= 2;
			background->_flags &= ~4;
		}

		g_ngi->_scrollSpeed = 2;
	}

	const int variant = game._progressState._levelVariant[levelIndex(game)];

	for (int row = 0; row < 6; row++) {
		for (int col = 0; col < 6; col++)
			Ani::hide(scene->aniById(kLayerAnimations[row][col], 0));
	}

	s._layerCountD = 0;
	s._layerA.clear();

	int offset = 0;

	for (int col = 0; offset < 1500; col++) {
		AniObject *ani = scene->aniById(kLayerAnimations[variant][col], 0);

		Ani::setStaticsAt(ani, s._layerStartX, s._layerStartY, -1, 0);
		ani->setPos(view.left + offset + 100, ani->pivotY());
		s._layerCountD++;
		Ani::startAnimEx(ani, 866, 0);
		ani->_z = 2;
		s._layerA.push_back(ani);
		offset += 250;
	}

	if (second) {
		// the words of the table of the far layer and the one after it: the variant, later a position
		uint16 far[37];

		for (int i = 0; i < 36; i++)
			far[i] = kFarPictures[i];

		far[36] = static_cast<uint16>(variant);

		for (int row = 0; row < 6; row++) {
			for (int i = 0; i < 9; i++)
				liftPicture(scene, kNearPictures[row * 9 + i]);

			for (int i = 0; i < 7; i++)
				liftPicture(scene, far[row * 6 + i]);
		}

		if (first) {
			s._layerCountA = 0;
			s._layerCountB = 0;
			s._layerB.clear();
			s._layerC.clear();
		}

		offset = 0;

		for (int i = 0; i < 10; i++) {
			const int id = kNearPictures[9 * variant + i];
			PictureObject *picture = scene->pictureById(id, 0);

			if (picture) {
				const int x = view.left + offset + 500;

				far[36] = static_cast<uint16>(x);

				if (first)
					s._layerC.push_back(picture);

				int y = 530 - picture->getFullSize().y + randomNumber() % 40;

				if (id == 1925) {
					y = picture->pivotY();

					if (y > s._layerOffsetY)
						y -= s._layerOffsetY;
				}

				picture->setPos(x, y);
				s._layerCountB++;
			}

			offset += 350;
		}

		offset = 350 * s._layerCountB;

		for (int i = 0; i < 11; i++) {
			PictureObject *picture = scene->pictureById(kMiddlePictures[i], 0);

			if (picture) {
				const int x = view.left + offset + 500;

				if (first)
					s._layerC.push_back(picture);

				picture->setPos(x, 530 - picture->getFullSize().y + randomNumber() % 40);

				if (first)
					s._layerCountB++;
			}

			offset += 350;
		}

		int x = 550;

		for (int i = 0; i < 7; i++) {
			PictureObject *picture = scene->pictureById(far[6 * variant + i], 0);

			if (picture) {
				if (first)
					s._layerB.push_back(picture);

				randomNumber();

				int y = picture->pivotY();

				if (y > s._layerOffsetY)
					y -= s._layerOffsetY;

				picture->setPos(x, y);

				if (first)
					s._layerCountA++;
			}

			x += 700;
		}
	} else {
		s._layerCountA = 0;
		s._layerCountB = 0;
		s._layerB.clear();
		s._layerC.clear();
	}

	const bool front = first || !second;

	if (front) {
		s._layerCountC = 0;
		s._layerD.clear();
	}

	offset = 0;

	for (int i = 0; i < 2; i++) {
		PictureObject *picture = scene->pictureById(kFrontPictures[i], 0);

		if (picture) {
			const int x = view.left + offset + 500;

			if (front)
				s._layerD.push_back(picture);

			randomNumber();

			int y = picture->pivotY();

			if (y > s._layerOffsetY)
				y -= s._layerOffsetY;

			picture->setPos(x, y);

			if (front)
				s._layerCountC++;
		}

		offset += 600;
	}

	if (first && kMinesAtLevel[levelIndex(game)]) {
		for (int id = 938; id <= 941; id++) {
			scene->aniById(id, 0)->_z = 95;

			for (int copy = 1; copy <= 3; copy++) {
				if (!scene->aniById(id, copy))
					scene->enterAni(new AniObject(scene->aniById(id, 0)), true);
			}
		}
	}

	s._riding = 0;
	game._progressState._bottleCaught = 0;
	s._levelOver = 0;
	s._knockback = 0;
	s._moveLock = 1;
	s._steerMode = 1;
	s._mineBudget = kMineBudget[game._difficulty];
	s._layerLimit = 16000;
}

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
