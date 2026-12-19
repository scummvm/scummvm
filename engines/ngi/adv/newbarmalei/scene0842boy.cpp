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
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/scene0842.h"

namespace NGI {

namespace Newbarmalei {

namespace Sea {

namespace {

// the statics the boy is sent to by the cursor: left and right, and the four diagonals
enum {
	kStaticsRight = 0x11,
	kStaticsRightDown = 0x354,
	kStaticsRightUp = 0x357,
	kStaticsLeft = 0x4011,
	kStaticsLeftDown = 0x4354,
	kStaticsLeftUp = 0x4357
};

// the hero is past the slanted limit of the sea on the right (only when steering) or on the left
bool pastRightLimit(AniObject *hero) {
	return state()._steerMode && hero->pivotX() > (510 - hero->pivotY()) / 3 + state()._scrollMax - 380;
}

bool pastLeftLimit(AniObject *hero) {
	return hero->pivotX() < state()._scrollMin - (510 - hero->pivotY()) / 3 + 380;
}

// the movement of the hero ends where it is, and he goes to the statics
void goToStatics(AniObject *hero, int staticsId) {
	resetMovement(hero);
	Ani::moveToStaticOrIdle(hero, staticsId);
}

// the same, and the queue is dropped when it has no command (it is the empty one, id 3333)
void goToStaticsDropIdle(AniObject *hero, int staticsId) {
	MessageQueue *queue = Ani::moveToStaticOrIdle(hero, staticsId);

	if (static_cast<uint16>(queue->_id) == 3333 && !queue->getCommandByIndex(0))
		delete queue;
}

// the cursor of the statics the boy is sent to; none for any other value
void setStaticsCursor(Game &game, uint16 staticsId) {
	switch (staticsId) {
	case kStaticsRight:
		game.setCursor(kCursorRight);
		break;

	case kStaticsRightDown:
		game.setCursor(kCursorRightDown);
		break;

	case kStaticsRightUp:
		game.setCursor(kCursorRightUp);
		break;

	case kStaticsLeft:
		game.setCursor(kCursorLeft);
		break;

	case kStaticsLeftDown:
		game.setCursor(kCursorLeftDown);
		break;

	case kStaticsLeftUp:
		game.setCursor(kCursorLeftUp);
		break;

	default:
		break;
	}
}

// the view is brought to the hero: the drift that followCursor takes up
void startDrift(AniObject *hero) {
	State &st = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = hero->pivotX();
	const bool flipped = (hero->_flags & 8) != 0;

	st._drift = view.left - x + 400;

	if (ABS(view.right - st._scrollMax) <= 200 && !flipped)
		st._drift = st._scrollMax - x - 100;
	else if (ABS(view.left - st._scrollMin) <= 200 && flipped)
		st._drift = st._scrollMin - x + 100;
}

// the hero goes on with a movement of the steering: no queue, the drift, the movement again
void restartMovement(AniObject *hero, int movementId) {
	Ani::queueMessageQueue(hero, nullptr);
	startDrift(hero);
	Ani::startAnimEx(hero, movementId, 0);
}

// the same without the drift
void restartWithoutDrift(AniObject *hero, int movementId) {
	Ani::queueMessageQueue(hero, nullptr);
	Ani::startAnimEx(hero, movementId, 0);
}

}

// Scene0842_followCursor (453F20)
void followCursor(Game &game) {
	State &st = state();

	if (st._hit)
		return;

	AniObject *hero = game._hero;

	if (!(hero->_flags & 4))
		return;

	int step = g_ngi->_scrollSpeed;

	if (step >= 2)
		step = 2;

	const Common::Rect &view = g_ngi->_sceneRect;
	Common::Point cursor = cursorPosition(game);

	cursor.x += view.left;
	cursor.y = view.top + cursor.y - 40;

	const int height = game._scene->_pictureObjects[0]->getFullSize().y;

	if (cursor.y > height - 100)
		cursor.y = height - 100;

	if (cursor.y < 30 || st._steering)
		cursor.y = -130;

	const int x = hero->pivotX();
	const int y = hero->pivotY();
	Movement *movement = hero->currMovement();
	const uint16 movementId = movement ? static_cast<uint16>(movement->_id) : 0;
	uint16 target = 0;

	if (cursor.x < x - 100 && !(hero->_flags & 8)) {
		st._moveLock = 0;
		goToStatics(hero, kStaticsLeft);
		st._moveLock = 1;
		target = kStaticsLeft;
	} else if (cursor.x > x + 100 && (hero->_flags & 8)) {
		st._moveLock = 0;
		goToStatics(hero, kStaticsRight);
		st._moveLock = 1;
		target = kStaticsRight;
	} else {
		switch (movementId) {
		case 3:
			if (pastLeftLimit(hero)) {
				goToStatics(hero, kStaticsLeftUp);
				target = kStaticsLeftUp;
			}

			if (!target) {
				target = kStaticsLeft;

				if (cursor.y > y + 100) {
					goToStatics(hero, kStaticsLeftDown);
					target = kStaticsLeftDown;
				} else if (cursor.y < y - 100) {
					goToStatics(hero, kStaticsLeftUp);
					target = kStaticsLeftUp;
				} else if (cursor.y > y + 20) {
					hero->setPos(x, y + step);
				} else if (cursor.y < y - 20) {
					hero->setPos(x, y - step);
				}
			}
			break;

		case 16:
			if (pastRightLimit(hero)) {
				goToStatics(hero, kStaticsRightUp);
				target = kStaticsRightUp;
			}

			if (!target) {
				target = kStaticsRight;

				if (cursor.y > y + 100) {
					goToStatics(hero, kStaticsRightDown);
					target = kStaticsRightDown;
				} else if (cursor.y < y - 100) {
					goToStatics(hero, kStaticsRightUp);
					target = kStaticsRightUp;
				} else if (cursor.y > y + 20) {
					hero->setPos(x, y + step);
				} else if (cursor.y < y - 20) {
					hero->setPos(x, y - step);
				}
			}
			break;

		case 859:
			if (pastRightLimit(hero)) {
				goToStatics(hero, kStaticsRightUp);
				target = kStaticsRightUp;
			}

			if (!target) {
				target = kStaticsRightDown;

				if (cursor.y < y - 100) {
					goToStatics(hero, kStaticsRightUp);
					target = kStaticsRightUp;
				} else if (cursor.y < y + 50) {
					goToStaticsDropIdle(hero, kStaticsRight);
					target = kStaticsRight;
				}
			}
			break;

		case 860:
			if (pastLeftLimit(hero)) {
				goToStatics(hero, kStaticsLeftUp);
				target = kStaticsLeftUp;
			}

			if (!target) {
				target = kStaticsLeftDown;

				if (cursor.y < y - 100) {
					goToStatics(hero, kStaticsLeftUp);
					target = kStaticsLeftUp;
				} else if (cursor.y < y + 50) {
					goToStaticsDropIdle(hero, kStaticsLeft);
					target = kStaticsLeft;
				}
			}
			break;

		case 861:
			if (!pastRightLimit(hero)) {
				target = kStaticsRightUp;

				if (cursor.y > y + 100) {
					goToStatics(hero, kStaticsRightDown);
					target = kStaticsRightDown;
				} else if (cursor.y > y - 50) {
					goToStaticsDropIdle(hero, kStaticsRight);
					target = kStaticsRight;
				}
			}
			break;

		case 862:
			if (!pastLeftLimit(hero)) {
				target = kStaticsLeftUp;

				if (cursor.y > y + 100) {
					goToStatics(hero, kStaticsLeftDown);
					target = kStaticsLeftDown;
				} else if (cursor.y > y - 50) {
					goToStaticsDropIdle(hero, kStaticsLeft);
					target = kStaticsLeft;
				}
			}
			break;

		default:
			break;
		}
	}

	setStaticsCursor(game, target);

	// the view runs ahead of the hero: the drift is taken up step by step
	const bool scrolling = static_cast<int>(game._scene->_x) != 0;
	const bool flipped = (hero->_flags & 8) != 0;

	if (st._drift > 1) {
		if ((scrolling && hero->pivotX() >= view.left + 50) || flipped)
			hero->setPos(hero->pivotX() + step, hero->pivotY());
		else
			hero->setPos(hero->pivotX() + 4 * step, hero->pivotY());

		st._drift -= step;
	} else if (st._drift < -1) {
		if ((scrolling && hero->pivotX() <= view.right - 50) || !flipped)
			hero->setPos(hero->pivotX() - step, hero->pivotY());
		else
			hero->setPos(hero->pivotX() - 4 * step, hero->pivotY());

		st._drift += step;
	}
}

// Scene0842_onBoyMovementEnd (455180)
void onBoyMovementEnd(Game &game, Message *message) {
	State &st = state();
	AniObject *hero = game._hero;

	if (st._waitStatics == static_cast<uint16>(hero->currStatics()->_id)) {
		st._moveLock = 1;
		st._hit = 0;
		st._waitStatics = 0;
	}

	if (!st._moveLock)
		return;

	switch (message->_z) {
	case 3:
	case 16:
		startDrift(hero);
		break;

	case 21:
		st._steering = 0;
		game.setCursor(kCursorLeft);
		st._hit = 0;
		restartMovement(hero, 3);
		break;

	case 475:
		restartMovement(hero, 16);
		break;

	case 546:
		restartMovement(hero, 3);
		break;

	case 693:
	case 799:
		Ani::moveToStaticOrIdle(hero, 945);
		st._moveLock = 0;
		st._waitStatics = 945;
		break;

	case 845:
		Ani::startAnim(hero, 847, 0);
		break;

	case 847:
		Ani::startAnim(hero, 848, 0);
		break;

	case 848:
	case 853:
	case 856:
	case 858:
		restartMovement(hero, 16);
		break;

	case 849:
		st._steering = 0;
		game.setCursor(kCursorRight);
		st._hit = 0;
		restartMovement(hero, 16);
		break;

	case 851:
		restartWithoutDrift(hero, 859);
		break;

	case 854:
		restartWithoutDrift(hero, 861);
		break;

	case 857:
	case 869:
	case 871:
	case 873:
		restartMovement(hero, 3);
		break;

	case 867:
		Ani::startAnim(hero, 868, 0);
		break;

	case 868:
		Ani::startAnim(hero, 869, 0);
		break;

	case 870:
		restartWithoutDrift(hero, 860);
		break;

	case 872:
		restartWithoutDrift(hero, 862);
		break;

	case 950:
		Ani::queueMessageQueue(hero, nullptr);
		Ani::startAnimEx(hero, 944, 0);
		Ani::setStepMove(hero, 0, 0, 0, 8);
		break;

	case 2040:
	case 2046:
	case 2052:
	case 2053:
		catchBottle(game, static_cast<uint16>(message->_z));
		break;

	case 2042:
	case 2044:
	case 2047:
	case 2049:
		restartMovement(hero, 16);
		break;

	case 2043:
	case 2045:
	case 2050:
	case 2051:
		restartMovement(hero, 3);
		break;

	default:
		break;
	}
}

// Scene0842_catchBottle (455810)
void catchBottle(Game &game, int movementId) {
	AniObject *hero = game._hero;
	AniObject *bottle = game._scene->aniById(1994, 0);
	int bottleX = -10000;
	int bottleY = -10000;

	if (bottle) {
		bottleX = bottle->pivotX();
		bottleY = bottle->pivotY();
	}

	int x = hero->pivotX();
	int y = hero->pivotY();
	const uint16 id = static_cast<uint16>(movementId);
	uint16 caught = id;
	uint16 missed = id;

	switch (id) {
	case 2040:
		x += 118;
		y += 37;
		caught = 2042;
		missed = 2044;
		break;

	case 2046:
		x += 83;
		y += 97;
		caught = 2049;
		missed = 2047;
		break;

	case 2052:
		x -= 118;
		y += 37;
		caught = 2043;
		missed = 2045;
		break;

	case 2053:
		x -= 83;
		y += 97;
		caught = 2050;
		missed = 2051;
		break;

	default:
		break;
	}

	const int reach = kBottleReach[game._difficulty];

	if (ABS(x - bottleX) > reach || ABS(y - bottleY) > reach || !bottle || !(bottle->_flags & 4)) {
		Ani::startAnim(hero, missed, 0);
		return;
	}

	Ani::startAnim(hero, caught, 0);
	Ani::hide(bottle);

	if (game._progressState._extraRun)
		game._progressState._bottleCaught = 1;
	else
		game._progressState._levelState[levelIndex(game)] = 1;

	const int markX = 400 * bottleX / game._scene->_pictureObjects[0]->getFullSize().x + 400;

	game.sceneById(965)->pictureById(2718, 0)->setPos(markX, 30);
}

} // End of namespace Sea

} // End of namespace Newbarmalei

} // End of namespace NGI
