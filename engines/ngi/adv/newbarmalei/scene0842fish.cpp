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

// the boy turns round against the creature; the flag is g_sharkTurned or g_turnPending
void turnBoy(Game &game, int &turnFlag, int movementId) {
	State &s = state();
	AniObject *hero = game._hero;

	resetMovement(hero);
	turnFlag = 1;
	Ani::queueMessageQueue(hero, nullptr);
	s._moveLock = 0;
	s._waitStatics = 0;
	Ani::stopAnimPlain(hero);
	Ani::startAnim(hero, movementId, 0);
	s._moveLock = 1;
}

// the id of the movement of the boy, or of his statics when he stands
int heroStateId(AniObject *hero) {
	if (hero->currMovement())
		return hero->currMovement()->_id;

	// crash guard: an object without movement and statics
	if (!hero->currStatics())
		return 0;

	return hero->currStatics()->_id;
}

// the creature bites: its movement is stopped and the bite starts
void creatureBites(AniObject *creature, int movementId) {
	resetMovement(creature);
	Ani::stopAnimPlain(creature);
	Ani::startAnim(creature, movementId, 0);
}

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

// the marker of the status bar shows the picture
void setMarkerPicture(Game &game, int pictureId) {
	// crash guard: the status bar may not exist
	if (game._statusBar)
		game._statusBar->setMarkerPicture(pictureId);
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

			if (Ani::pixelOverlap(fish, hero)) {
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

// Scene0842_updateShark (451B40)
void updateShark(Game &game) {
	State &s = state();

	if (!s._sharkLevels[levelIndex(game)])
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	AniObject *shark = game._scene->aniById(kCreatureId, 0);
	const int heroX = hero->pivotX();
	const int heroY = hero->pivotY();
	bool placed = false;

	if (!s._sharkActive && heroY < 150) {
		const int roll = randomNumber();
		const int chance = s._sharkChance[game._difficulty];

		// crash guard: the chance of the level 0 is zero
		if (chance > 0 && roll % chance == 0) {
			s._sharkActive = 1;
			Ani::setStaticsAt(shark, view.right + 150, heroY, 3, 0);
			Ani::update(shark);
			Ani::startAnimEx(shark, 3, 0);
			postMessage(game, 0, 2221);
			placed = true;
		}
	}

	if (placed || !s._sharkActive)
		return;

	if (shark->getSomeXY().x + shark->pivotX() < view.left && (shark->_flags & 8)) {
		Ani::hide(shark);
		s._sharkActive = 0;

		if (s._riding) {
			game._progressState._exitSide = 0;
			game._progressState._creatureCaught = 1;
			game.sceneEnd();
		}
	}

	int mouthX = shark->pivotX();
	int mouthY = shark->pivotY();

	if (shark->_flags & 8) {
		mouthX -= shark->getSomeXY().x;

		if (mouthX > view.right && mouthX < view.right + 40)
			mouthY = heroY + randomNumber() % 200 - 100;
	} else {
		mouthX += shark->getSomeXY().x;

		if (mouthX < view.left && mouthX > view.left - 40)
			mouthY = heroY + randomNumber() % 200 - 100;
	}

	if (shark->currMovement() && !s._riding && shark->currMovement()->_id != 1 && shark->currMovement()->_id != 928
			&& shark->currMovement()->_id != 695 && shark->currMovement()->_id != 696) {
		if (shark->_flags & 8) {
			if (ABS(mouthY - heroY) < 150 && mouthX > heroX && mouthX - heroX < 200)
				creatureBites(shark, 928);
			else if (mouthX < heroX - 200 && !s._sharkTurned && !(hero->_flags & 8))
				turnBoy(game, s._sharkTurned, 845);
		} else {
			if (ABS(mouthY - heroY) < 150 && mouthX < heroX && heroX - mouthX < 200)
				creatureBites(shark, 1);
			else if (mouthX > heroX + 200 && !s._sharkTurned && (hero->_flags & 8))
				turnBoy(game, s._sharkTurned, 867);
		}
	}

	int step;

	if (shark->_flags & 8)
		step = s._riding ? -2 * s._sharkSpeed : -s._sharkSpeed;
	else
		step = s._riding ? 2 * s._sharkSpeed : s._sharkSpeed;

	const int y = CLIP(mouthY, 30, 450);

	shark->setPos(shark->pivotX() + step, y);

	if (s._riding)
		hero->setPos(mouthX, mouthY);

	if ((shark->_flags & 4) && shark->pivotX() - shark->getSomeXY().x < view.right
			&& shark->pivotX() + shark->getSomeXY().x > view.left)
		g_ngi->_scrollSpeed = 4;
	else
		g_ngi->_scrollSpeed = 2;
}

// Scene0842_updateSharkStage4 (4575B0)
void updateSharkStage4(Game &game) {
	State &s = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	AniObject *shark = game._scene->aniById(kCreatureId, 0);
	// the movement that puts the creature at the edge of the view again, 0 for none
	int placeMovement = 0;
	int placeX = 0;

	if (!s._stage4Active) {
		if (hero->pivotX() >= -600)
			return;

		s._stage4Active = 1;
		Ani::setStaticsAt(shark, 0, 0, -1, 0);

		const int flipped = shark->_flags & 8;
		const int movementId = flipped ? 3 : 16;
		const int x = shark->pivotX();

		if (x > view.left - 200 && x < view.right + 200)
			shark->setPos(flipped ? view.right + 300 : view.left - 300, 300);

		Ani::startAnimEx(shark, movementId, 0);
		return;
	}

	if (shark->getSomeXY().x + shark->pivotX() < view.left && (shark->_flags & 8)) {
		placeMovement = s._riding ? 697 : 16;

		if (s._riding) {
			setMarkerPicture(game, 2096);
			placeX = view.left - 200;
		} else {
			placeX = view.left - kRespawnDistance[game._difficulty];
		}

		s._turnPending = 0;

		if (!s._riding && view.left < s._firstRunLimit && randomNumber() % 2) {
			placeMovement = 3;
			placeX = view.right + kRespawnDistance[game._difficulty];
		}
	} else if (shark->pivotX() - shark->getSomeXY().x > view.right && !(shark->_flags & 8)) {
		if (s._riding) {
			game._progressState._creatureCaught = 1;
			game._progressState._exitSide = 1;
			game.sceneEnd();
			return;
		}

		if (view.left < s._firstRunLimit && randomNumber() % 2) {
			placeMovement = 16;
			s._turnPending = 0;
			placeX = view.left - kRespawnDistance[game._difficulty];
		} else {
			placeMovement = 3;
			s._turnPending = 0;
			placeX = view.right + kRespawnDistance[game._difficulty];
		}
	}

	if (placeMovement) {
		Ani::setStaticsAt(shark, placeX, randomNumber() % 340 + 200, placeMovement, 0);
		Ani::update(shark);
		Ani::startAnimEx(shark, placeMovement, 0);
	} else {
		int targetY = shark->pivotY();
		const int heroX = hero->pivotX();
		const int heroY = hero->pivotY();
		int mouthX;

		if (shark->_flags & 8) {
			mouthX = shark->pivotX() - shark->getSomeXY().x;
			const int limit = kMessageDistance[game._difficulty] + view.right;

			if (mouthX > limit && mouthX < limit + 40) {
				targetY = heroY;
				postMessage(game, 0, 2221);
			}
		} else {
			mouthX = shark->pivotX() + shark->getSomeXY().x;
			const int limit = view.left - kMessageDistance[game._difficulty];

			if (mouthX < limit && mouthX > limit - 40) {
				targetY = heroY;
				postMessage(game, 0, 2221);
			}
		}

		if (shark->currMovement() && !s._riding && shark->currMovement()->_id != 1 && shark->currMovement()->_id != 928
				&& shark->currMovement()->_id != 695 && shark->currMovement()->_id != 696) {
			if (shark->_flags & 8) {
				if (ABS(targetY - heroY) < 150 && mouthX > heroX && mouthX - heroX < 200) {
					creatureBites(shark, 928);
				} else if (mouthX < heroX - 200 && !s._turnPending && !(hero->_flags & 8)) {
					const int id = heroStateId(hero);

					if (id == 17 || id == 16)
						turnBoy(game, s._turnPending, 845);
				}
			} else {
				if (ABS(targetY - heroY) < 150 && mouthX < heroX && heroX - mouthX < 200) {
					creatureBites(shark, 1);
				} else if (mouthX > heroX + 200 && !s._turnPending && (hero->_flags & 8)) {
					const int id = heroStateId(hero);

					if (id == 16401 || id == 3)
						turnBoy(game, s._turnPending, 867);
				}
			}
		}

		int step;

		if (shark->_flags & 8)
			step = s._riding ? -40 : -20;
		else
			step = s._riding ? 40 : 20;

		shark->setPos(shark->pivotX() + step, CLIP(targetY, 30, 450));

		if (s._riding)
			hero->setPos(mouthX, targetY);
	}

	if (shark->pivotX() - shark->getSomeXY().x < view.right && shark->pivotX() + shark->getSomeXY().x > view.left)
		g_ngi->_scrollSpeed = 8;
	else
		g_ngi->_scrollSpeed = 4;
}

// Scene0842_onSharkMovementEnd (455AB0)
void onSharkMovementEnd(Game &game, Message *message) {
	State &s = state();
	AniObject *shark = game._scene->aniById(kCreatureId, message->_param);

	switch (message->_z) {
	case 194:
		Ani::startAnimEx(shark, 697, 0);
		setMarkerPicture(game, 2096);
		break;

	case 467:
		Ani::startAnimEx(shark, 698, 0);
		setMarkerPicture(game, 2127);
		break;

	case 695:
		Ani::startAnimEx(shark, 16, 0);
		break;

	case 696:
		Ani::startAnimEx(shark, 3, 0);
		break;

	case 1:
	case 928: {
		AniObject *hero = game._hero;
		const int x = shark->pivotX();
		const int y = shark->pivotY();
		int mouthX;

		if (shark->_flags & 8)
			mouthX = x - shark->getSomeXY().x;
		else
			mouthX = shark->getSomeXY().x + x;

		if (s._riding || ABS(mouthX - hero->pivotX()) >= 100 || ABS(y - hero->pivotY()) >= 100 || !Ani::pixelOverlap(shark, hero)) {
			if (shark->_flags & 8)
				Ani::startAnim(shark, 696, 0);
			else
				Ani::startAnim(shark, 695, 0);
		} else {
			s._riding = 1;
			game.showCursor(false);
			postMessage(game, 0, 1298);
			s._hit = 1;
			s._waitStatics = 0;

			if (shark->_flags & 8)
				Ani::startAnim(shark, 467, 0);
			else
				Ani::startAnim(shark, 194, 0);

			Ani::queueMessageQueue(hero, nullptr);
			Ani::hide(hero);
		}
		break;
	}

	default:
		break;
	}
}

} // End of namespace Sea

} // End of namespace Newbarmalei

} // End of namespace NGI
