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

} // End of namespace Sea

} // End of namespace Newbarmalei

} // End of namespace NGI
