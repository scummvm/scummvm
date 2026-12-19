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
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/sound.h"
#include "ngi/adv/newbarmalei/statusbar.h"
#include "ngi/adv/newbarmalei/scenes.h"

namespace NGI {

namespace Newbarmalei {

namespace Sea {

const int kReturnIcons[5] = {0, 6, 5, 4, 0};
const int kCrabMode[6] = {0, 0, 2, 3, 1, 4};
const int kCrabDelay[5] = {4, 60, 40, 30, 0};
const int kMineBudget[5] = {0, 1, 2, 3, 0};
const int kMinePush[12] = {0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0};
const int kKnockback[13] = {0, 1, 2, 3, 4, 8, 16, 18, 23, 25, 23, 18, 16};
const int kBottleReach[5] = {13, 70, 70, 70, 0};
const int kMinesAtLevel[13] = {0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
const int kRespawnDistance[4] = {0, 2400, 1500, 1100};
const int kMessageDistance[4] = {0, 300, 250, 200};
const int kReturnIconsStage4[4] = {0, 6, 5, 4};
const int kMineBudgetStage4[6] = {0, 0, 0, 1, 0, 0};
const int kReturnIconsShip[5] = {0, 6, 5, 4, 0};
const int kShipBoyPush[14] = {0, 1, 2, 3, 4, 5, 10, 15, 20, 25, 20, 15, 10, 5};
const int kShipObstaclePushX[12] = {0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0};
const int kShipObstaclePushY[16] = {0, 1, 2, 4, 5, 6, 8, 10, 8, 5, 3, 0, 0, 0, 0, 0};
const uint16 kFishIds[8] = {900, 906, 909, 916, 917, 2083, 2084, 0};
const int kFishMinLevel[8] = {1, 2, 2, 1, 2, 4, 4, 1};
const int kFishLevelLimit[8] = {1, 1, 3, 3, 4, 4, 1, 1};
const int kObstacleCount[4] = {0, 1, 1, 2};
const int kObstacleSpread[4] = {0, 100, 200, 100};

State &state() {
	static State s_state;

	return s_state;
}

// levelMapIndex (4E8A00)
int levelIndex(Game &game) {
	return game._progressState._levelDone;
}

// GetCursorPos
Common::Point cursorPosition(Game &game) {
	return Common::Point(game._mouse.x, game._mouse.y + 40);
}

// AniObject_pixelOverlap (474BE0)
bool pixelOverlap(AniObject *first, AniObject *second) {
	warning("STUB/untested: the pictures of the objects %d and %d are compared by their rectangles", first->_id, second->_id);

	return first->getBounds().intersects(second->getBounds());
}

namespace {

} // End of anonymous namespace

// Scene0842_leaveToMap (401C50)
void leaveToMap(Game &game, int animationId) {
	State &s = state();
	AniObject *hero = game._hero;

	game.stopSound2709();
	game.showCursor(false);
	s._levelOver = 1;

	AniObject *rider = game._scene->aniById(14, 0);

	if (rider)
		Ani::hide(rider);

	s._savedView = g_ngi->_sceneRect;
	s._savedHero = Common::Point(hero->pivotX(), hero->pivotY() + 20);
	s._savedMovement = (hero->_flags & 8) ? 21 : 849;

	MessageQueue *leave = copyQueue(game.sceneById(842), 1999, 0);
	const int offset = hero->pivotX() - s._savedView.left;
	const int movement = (hero->_flags & 8) ? 2027 : 2032;

	leave->getCommandByIndex(1)->_x = offset;
	leave->getCommandByIndex(1)->_messageNum = movement;
	leave->getCommandByIndex(2)->_messageNum = (hero->_flags & 8) ? 2027 : 2032;

	game._scene = game.sceneById(702);
	Ani::queueMessageQueue(hero, nullptr);
	s._waitStatics = 0;
	s._moveLock = 0;
	Ani::stopAnimPlain(hero);
	Ani::hide(hero);
	s._moveLock = 1;
	leave->next();
	game._status = nullptr;

	AniObject *parrot = game.sceneById(429)->aniById(560, 0);

	if (animationId) {
		if (!game._scene->aniById(560, 0))
			game._scene->enterAni(parrot, true);

		MessageQueue *animation = copyQueue(game._scene, 2747, 0);

		animation->getCommandByIndex(0)->_x = offset;
		animation->getCommandByIndex(1)->_z = animationId;
		animation->next();
	} else if (parrot) {
		Ani::hide(parrot);
	}

	game._status = nullptr;
	game._bottom->rectangle(0, 0, 0, 800, 600);
	game.flush(*game._bottom);
	game.setScenePalette(game._scene, false, true);
}

// Scene0842_returnFromMap (402030)
void returnFromMap(Game &game, int icons, int sceneId) {
	State &s = state();

	s._levelOver = 0;
	game.removeAniById(560);
	game._scene = game.sceneById((uint16)sceneId);
	game._status = game.sceneById(965);
	g_ngi->_sceneRect = s._savedView;
	Ani::setStaticsAt(game._hero, s._savedHero.x, s._savedHero.y, s._savedMovement, 0);
	Ani::update(game._hero);
	Ani::startAnim(game._hero, s._savedMovement, 0);
	game.setScenePalette(game._scene, false, true);

	for (int i = 0; i < icons + 1; i++)
		game._statusBar->placeIcon(0);

	setSteering(false);
	game.showCursor(true);

	if (game._menu)
		game.showCursor(true);
}

// Scene0842_setSteeringEnabled (456C20)
void setSteering(bool enabled) {
	state()._steering = enabled;
}

// Scene0842_onClick (456C40)
void onClick(Game &game) {
	State &s = state();
	uint16 statics = 0;
	uint16 movement = 0;
	Movement *current = game._hero->currMovement();

	if (current) {
		const uint16 id = current->_id;

		if (id > 16) {
			if (id == 859) {
				statics = 852;
				movement = 2046;
			} else if (id == 860) {
				statics = 17236;
				movement = 2053;
			}
		} else if (id == 16) {
			statics = 17;
			movement = 2040;
		} else if (id == 3) {
			statics = 16401;
			movement = 2052;
		}
	}

	if (statics) {
		s._moveLock = 0;
		Ani::moveToStaticWait(game._hero, statics);
		Ani::startAnim(game._hero, movement, 0);
		s._moveLock = 1;
	}
}

// Scene0842_updateScroll (454B00)
void updateScroll(Game &game, bool flipped) {
	State &s = state();
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	const int right = view.right;
	const int scrollMax = s._scrollMax;
	const int scrollMin = s._scrollMin;
	const int step = g_ngi->_scrollSpeed;
	int direction = 0;

	if (!flipped) {
		if (view.right < scrollMax - step)
			direction = hero->pivotX() > view.left + 100;
	} else if (view.left > scrollMin + step) {
		if (hero->pivotX() < view.right - 100)
			direction = -1;
	}

	if (direction == 1 && view.right >= scrollMax)
		direction = 0;
	else if (direction == -1 && view.left <= scrollMin)
		direction = 0;

	Scene *scene = game._scene;

	if (direction == -1)
		scene->_x = -20;
	else if (direction)
		scene->_x = 20;
	else
		scene->_x = 0;

	if (right > scrollMax) {
		if (scene->_x > 0)
			scene->_x = 0;

		view.translate(scrollMax - 4 * step - right, 0);
	} else if (view.left < scrollMin) {
		if (scene->_x < 0)
			scene->_x = 0;

		view.translate(scrollMin - 4 * step - view.left, 0);
	}

	Movement *current = hero->currMovement();
	const Common::Point some = hero->getSomeXY();

	if (hero->pivotY() - some.y >= view.top || !current || current->_id == 859 || current->_id == 860 || current->_id == 849 || current->_id == 21) {
		if (hero->pivotY() <= view.bottom - 280)
			game._scene->_y = 0;
		else
			game._scene->_y = 20;
	} else {
		game._scene->_y = -2 * step;
	}
}

// Scene0842_applyScrollToHero (455110)
void applyScrollToHero(Game &game) {
	AniObject *hero = game._hero;
	const int speed = (int)game._scene->_x;

	if (speed > 0)
		hero->setPos(g_ngi->_scrollSpeed + hero->pivotX(), hero->pivotY());
	else if (speed < 0)
		hero->setPos(hero->pivotX() - g_ngi->_scrollSpeed, hero->pivotY());
}

// Scene0842_checkSeaBounds (451900)
bool checkSeaBounds(Game &game) {
	State &s = state();
	AniObject *hero = game._hero;
	Progress &progress = game._progressState;

	if (s._riding)
		return s._levelOver;

	Movement *current = hero->currMovement();
	const int x = hero->pivotX();
	const int y = hero->pivotY();

	if (((x >= s._scrollMin + 250 || y >= -70) && x >= s._scrollMin - 50) || !current || current->_id == 849) {
		if (((x <= s._scrollMax - 250 || y >= -70) && x <= s._scrollMax + 50) || !current || current->_id == 21) {
			if (y < -70) {
				int animation = 0;

				if ((!progress._scrollLevel || (progress._scrollLevel == levelIndex(game) && !progress._extraRun)) && !(randomNumber() % 3))
					animation = randomNumber() % 3 + 2598;

				s._sharkActive = 0;
				leaveToMap(game, animation);
			}
		} else {
			progress._exitSide = 1;
			game.sceneEnd();
		}
	} else {
		progress._exitSide = 0;
		game.sceneEnd();
	}

	return s._levelOver;
}

} // End of namespace Sea

void registerScene0842(Game &game) {
}

} // End of namespace Newbarmalei

} // End of namespace NGI
