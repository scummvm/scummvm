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
#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene0842.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace Sea {

namespace {

enum {
	kCreatureId = 14,
	kCrabId = 923,
	kBottleId = 1994,
	kHitRight = 475,
	kHitLeft = 546
};

// the end of Scene0842_updateCrab for the modes 2 and 3 (450C11)
void crabCatchOrAttack(Game &game, AniObject *crab, int dx, int dy) {
	if (crabCatchesBoy(game, crab))
		return;

	if (ABS(dx) < 200 && dy < 200) {
		if (game._hero->currMovement()) {
			const int id = game._hero->currMovement()->_id;

			if (id == 16 || id == 3)
				crabStartAttack(game, crab);
		}
	}
}

}

// Scene0842_fishTypeIndex (450290)
int fishTypeIndex(int id) {
	int i = 0;

	while (i < kFishTypes && kFishIds[i] != (uint16)id)
		i++;

	return i;
}

// Scene0842_pickFishType (4502F0)
int pickFishType(Game &game) {
	State &s = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	int available[kFishTypes] = {};
	int count = 0;

	for (int i = 0; i < kFishTypes; i++) {
		AniObject *fish = game._scene->aniById(kFishIds[i], 0);
		const int x = fish->pivotX();

		if (x < view.left - 100 || x > view.right + 100) {
			Ani::queueMessageQueue(fish, nullptr);

			if (fish->_flags & 4) {
				Ani::hide(fish);

				if (i > 5)
					s._largeFish = 1;
			}
		}

		if ((fish->_flags & 4) || kFishLevelLimit[levelIndex(game)] < kFishMinLevel[i]) {
			available[i] = 0;
		} else if (i < 5 || s._largeFish) {
			count++;
			available[i] = 1;
		}
	}

	int result = 0;

	if (count) {
		const int pick = randomNumber() % count;
		int index = -1;

		for (int i = 0; i <= pick; i++) {
			index++;

			while (!available[index])
				index++;
		}

		result = kFishIds[index];

		if (index > 4 && levelIndex(game) < Progress::kLevels - 1)
			s._largeFish = 0;
	}

	return result;
}

// Scene0842_crabStartAttack (450570)
void crabStartAttack(Game &game, AniObject *crab) {
	if (crab->pivotX() > game._hero->pivotX()) {
		Ani::moveToStaticWait(crab, 77);
		Ani::startAnim(crab, 1, 0);
	} else {
		Ani::moveToStaticWait(crab, 16461);
		Ani::startAnim(crab, 928, 0);
	}
}

// Scene0842_updateCrab (450630)
void updateCrab(Game &game) {
	State &s = state();
	AniObject *hero = game._hero;
	AniObject *crab = game._scene->aniById(kCrabId, 0);
	const int bottleDx = game._scene->aniById(kBottleId, 0)->pivotX() - crab->pivotX();
	const int heroDx = hero->pivotX() - crab->pivotX();
	const int heroDy = ABS(hero->pivotY() - crab->pivotY());
	const int flipped = hero->_flags & 8;

	switch (s._crabMode) {
	case 1:
		if (ABS(heroDx) < 340 && ABS(heroDx) > 140 && s._crabReady) {
			uint16 queueId = 0;

			if (heroDx > 0 && ((s._crabSide && !flipped) || (s._crabFlag && flipped))) {
				queueId = 931;
				s._crabFlag = s._crabFlag == 0;
				s._crabSide = s._crabSide == 0;
			} else if (heroDx < 0 && ((s._crabSide && flipped) || (s._crabFlag && !flipped))) {
				queueId = 930;
				s._crabFlag = s._crabFlag == 0;
				s._crabSide = s._crabSide == 0;
			}

			if (queueId) {
				MessageQueue *queue = copyQueue(game._scene, queueId, 0);

				s._crabReady = 0;
				Ani::queueMessageQueue(crab, queue);
			}
		} else {
			crabCatchesBoy(game, crab);
		}
		break;

	case 2:
		crabCatchOrAttack(game, crab, heroDx, heroDy);
		break;

	case 3:
		if (s._crabDelay > 0) {
			s._crabDelay--;
		} else if (ABS(heroDx) >= 350) {
			if (ABS(bottleDx) > 150) {
				if (bottleDx >= 0)
					Ani::queueMessageQueue(crab, copyQueue(game._scene, 2079, 0));
				else
					Ani::queueMessageQueue(crab, copyQueue(game._scene, 2078, 0));

				s._crabDelay = 20;
			}
		} else {
			MessageQueue *queue;

			if (heroDx >= 0)
				queue = copyQueue(game._scene, 2079, 0);
			else
				queue = copyQueue(game._scene, 2078, 0);

			Ani::queueMessageQueue(crab, queue);
			s._crabDelay = kCrabDelay[game._difficulty];
		}

		crabCatchOrAttack(game, crab, heroDx, heroDy);
		break;

	case 4:
		crabCatchesBoy(game, crab);

		if (s._crabDelay > 0) {
			s._crabDelay--;
		} else {
			MessageQueue *queue;

			if (heroDx >= 0)
				queue = copyQueue(game._scene, 2079, 0);
			else
				queue = copyQueue(game._scene, 2078, 0);

			Ani::queueMessageQueue(crab, queue);
			s._crabDelay = kCrabDelay[game._difficulty];
		}
		break;

	default:
		break;
	}
}

// Scene0842_crabCatchesBoy (450E60)
bool crabCatchesBoy(Game &game, AniObject *crab) {
	AniObject *hero = game._hero;
	bool caught = false;

	if (crab->currMovement() && (crab->currMovement()->_id == 1 || crab->currMovement()->_id == 928)
			&& hero->currMovement() && hero->currMovement()->_id != kHitRight && hero->currMovement()->_id != kHitLeft) {
		caught = true;
		hitBoy(game, crab, hero->_flags & 8, ((crab->_flags & 8) != 0) + 1);
	}

	return caught;
}

// Scene0842_updateFish (450FA0)
void updateFish(Game &game) {
	State &s = state();
	AniObject *hero = game._hero;

	for (int type = 0; type < kFishTypes; type++) {
		for (int copy = 0; copy < kFishCopies; copy++) {
			AniObject *fish = game._scene->aniById(kFishIds[type], copy);
			const int slot = kFishCopies * type + copy;

			if (!fish || !(fish->_flags & 4))
				continue;

			if (pixelOverlap(fish, hero)) {
				switch (type) {
				case 0:
				case 3:
					if (s._fishSpeed[slot] < 12)
						postMessage(game, 0, 2742);

					s._fishSpeed[slot] = 12;
					break;

				case 1:
				case 4:
					if (s._fishSpeed[slot] < 12)
						postMessage(game, 0, 2743);

					s._fishSpeed[slot] = 12;
					break;

				case 2:
				case 5:
				case 6:
					if (hero->currMovement() && hero->currMovement()->_id != kHitRight && hero->currMovement()->_id != kHitLeft) {
						hitBoy(game, fish, hero->_flags & 8, (hero->pivotX() > fish->pivotX()) + 1);

						if (type != 2) {
							MessageQueue *queue;

							if (fish->_flags & 8) {
								queue = copyQueue(game._scene, 2087, 1);

								if (type == 6)
									queue->addCommand(0, new Command(0, 19, 17196, 0, 0, 0, 1, 0, 0, 0));
							} else {
								queue = copyQueue(game._scene, 2086, 1);

								if (type == 6)
									queue->addCommand(0, new Command(0, 19, 812, 0, 0, 0, 1, 0, 0, 0));
							}

							Ani::setQueueObject(queue, (int16)fish->_id, (uint16)fish->_copyId);
							s._fishState[slot] = 1;
							Ani::gotoMovementEnd(fish);
							Ani::queueMessageQueue(fish, queue);
						}
					}
					break;

				default:
					break;
				}
			}

			int direction = 1;

			if (fish->_flags & 8)
				direction = -1;

			if (fish->currMovement()) {
				const uint16 id = fish->currMovement()->_id;

				if (id == 253 || id == 259) {
					direction = 0;
				} else if ((id == 131 || id == 904) && s._fishState[slot]) {
					direction = 0;
				}
			}

			fish->setPos(direction * s._fishSpeed[slot] + fish->pivotX(), fish->pivotY());
		}
	}
}

} // End of namespace Sea

} // End of namespace Newbarmalei

} // End of namespace NGI
