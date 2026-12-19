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
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0842.h"
#include "ngi/adv/newbarmalei/scene0702.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kShipScene = 470,
	kMapScene = 702,
	kSeaScene = 842,
	kSourceScene = 933,
	kStageShip = 17,
	kBoyId = 843,
	kCrabFishId = 2212
};

// the animations that scroll with the layers of the ship
const uint16 kLayerAnis[18] = {
	863, 864, 865, 1892, 1941, 1942, 1943, 1944, 1945, 1946, 1947, 1948, 1949, 1950, 1951, 1952, 1953, 1954
};

// scene_respawnAni (459110)
void respawnAni(Game &game, AniObject *ani) {
	const int movementId = game._progressState._shipReturn ? 925 : 866;
	const int x = randomNumber() % 1200 + 800;
	const int y = randomNumber() % 380 + 50;

	Ani::setStaticsAt(ani, x, y, movementId, 0);
	ani->_z = 4;
	Ani::update(ani);
	Ani::startAnimEx(ani, movementId, 0);

	for (int steps = randomNumber() % 10; steps > 0; steps--)
		Ani::update(ani);
}

// Scene0470_handleMessage (458280): the picture 774 goes left when the level is over
void shiftPicture(Game &game) {
	PictureObject *picture = game._scene->pictureById(774, 0);

	if (picture)
		picture->setPos(picture->pivotX() - 1, picture->pivotY());
}

// Scene0470_handleMessage (458280): the end of the messages 1008 and 2001
void updateView(Game &game) {
	if (Sea::state()._levelOver) {
		shiftPicture(game);

		return;
	}

	Sea::scrollLayers(game, 0);
	Sea::applyScrollToHero(game);

	StatusBar *bar = game._statusBar.get();
	int timeLeft = 0;

	if (bar->_icons[0])
		timeLeft = static_cast<uint16>(bar->_icons[0]->_copyId) * bar->_ticks + bar->_timers[0];

	if (timeLeft)
		bar->tick(0);
}

// Scene0470_handleMessage (458280): an obstacle comes back from the side, flies on or hits the boy
void updateObstacle(Game &game, int type, int copy, bool flipped) {
	Sea::State &state = Sea::state();
	AniObject *ani = game._scene->aniById(471 + type, copy);

	if (!ani)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int index = 4 * type + copy;
	const int spread = Sea::kObstacleSpread[game._difficulty];
	const bool returning = game._progressState._shipReturn != 0;

	if (!returning && ani->pivotX() < view.left - 70 && game._hero->pivotX() < 2000) {
		int y = game._hero->pivotY() + randomNumber() % spread - spread / 2;

		if (y > 450)
			y = 450;
		else if (y < 30)
			y = 30;

		ani->setPos(view.right + 70, y);
		state._obstacleDx[index] = 0;

		return;
	}

	if (returning && ani->pivotX() > view.right + 70 && game._hero->pivotX() > 200) {
		int y = game._hero->pivotY() + randomNumber() % spread - spread / 2;

		if (y > 450)
			y = 450;
		else if (y < 30)
			y = 30;

		ani->setPos(view.left - 70, y);
		state._obstacleDx[index] = 0;

		return;
	}

	int dx = state._obstacleDx[index];

	if (!dx) {
		if (!Ani::pixelOverlap(ani, game._hero))
			return;

		AniObject *hero = game._hero;

		Sea::resetMovement(hero);
		state._waitStatics = 0;
		state._moveLock = 0;
		Ani::queueMessageQueue(hero, nullptr);
		Ani::stopAnimPlain(hero);

		if (hero->pivotX() > ani->pivotX()) {
			state._obstacleDx[index] = -10;
			state._shipKnock = 13;
		} else {
			state._obstacleDx[index] = 10;
			state._shipKnock = -13;
		}

		if (flipped)
			Ani::startAnim(hero, 546, 0);
		else
			Ani::startAnim(hero, 475, 0);

		if (ani->pivotY() <= hero->pivotY())
			state._obstacleDy[index] = -10;
		else
			state._obstacleDy[index] = 10;

		state._moveLock = 1;

		return;
	}

	int x = ani->pivotX();
	int y = ani->pivotY();

	if (dx > 0) {
		x += Sea::kShipObstaclePushX[dx];
		state._obstacleDx[index] = dx - 1;
	} else {
		x -= Sea::kShipObstaclePushX[-dx];
		state._obstacleDx[index] = dx + 1;
	}

	const int dy = state._obstacleDy[index];

	if (dy > 0) {
		y += Sea::kShipObstaclePushY[dy];
		state._obstacleDy[index] = dy - 1;
	} else {
		y -= Sea::kShipObstaclePushY[-dy];
		state._obstacleDy[index] = dy + 1;
	}

	ani->setPos(x, y);
}

// Scene0470_handleMessage (458280): the message 1008, the boy before the ship has entered it
void flyBoy(Game &game) {
	Sea::State &state = Sea::state();

	Sea::followCursor(game);

	const bool flipped = (game._hero->_flags & 8) != 0;

	for (int type = 0; type < 4; type++) {
		for (int copy = 0; copy < Sea::kObstacleCount[game._difficulty]; copy++)
			updateObstacle(game, type, copy, flipped);
	}

	g_ngi->_scrollSpeed = 2;

	AniObject *hero = game._hero;

	if (state._shipKnock) {
		game._scene->_x = state._shipKnock <= 0 ? -20 : 20;

		if (state._shipKnock > 0) {
			const int x = hero->pivotX() + Sea::kShipBoyPush[state._shipKnock];

			state._shipKnock--;
			hero->setPos(x, hero->pivotY());
		} else {
			const int x = hero->pivotX() - Sea::kShipBoyPush[-state._shipKnock];

			state._shipKnock++;
			hero->setPos(x, hero->pivotY());
		}

		return;
	}

	Sea::updateScroll(game, (game._hero->_flags & 8) != 0);

	if (state._shipEntered) {
		const int y = game._hero->pivotY();
		const Common::Point point = game._hero->getSomeXY();

		if (y - point.y > g_ngi->_sceneRect.bottom)
			game.sceneEnd();
	}
}

// Scene0470_handleMessage (458280): the message 1008
void updateShip(Game &game) {
	Sea::State &state = Sea::state();

	if (!state._levelOver) {
		const int x = game._hero->pivotX();
		const int y = game._hero->pivotY();

		if (!((x >= 150 || y >= -70) && x >= -50)) {
			game._progressState._exitSide = 0;
			game.sceneEnd();
		} else if (y < -70) {
			Sea::leaveToMap(game, 0);
		}

		if (!state._levelOver) {
			if (!state._shipEntered && state._shipEdge) {
				flyBoy(game);
			} else if (state._shipEntered) {
				const int heroY = game._hero->pivotY();
				const Common::Point point = game._hero->getSomeXY();

				if (heroY - point.y > g_ngi->_sceneRect.bottom)
					game.sceneEnd();
			} else if (game._hero->pivotY() < 300) {
				state._shipEdge = 1;
			}

			const int span = state._scrollMax - state._scrollMin;

			game._statusBar->setMarker(350 * (game._hero->pivotX() - state._scrollMin) / span + 400, 0);
		}
	}

	updateView(game);
}

// Scene0470_handleMessage (458280): the boy has swum to the ship
void enterShip(Game &game) {
	Sea::State &state = Sea::state();

	if (game._progressState._shipReturn)
		return;

	AniObject *hero = game._hero;

	if (hero->pivotX() <= 2600 || state._shipEntered)
		return;

	if (hero->pivotY() <= 180 || hero->pivotY() >= 280)
		return;

	Sea::resetMovement(hero);
	state._waitStatics = 0;
	state._moveLock = 0;
	state._shipEntered = 1;
	Ani::stopAnimPlain(hero);

	if (hero->_flags & 8)
		Ani::startAnim(hero, 799, 0);
	else
		Ani::startAnim(hero, 693, 0);

	Ani::startAnim(game._scene->aniById(588, 0), 116, 0);
	game.post(new Message(0, 1298, 0, 0, 0, 1, 0, 0, 0));
	state._shipEdge = 0;
}

// Scene0470_handleMessage (458280)
void handleMessage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Sea::State &state = Sea::state();

	switch (message->_cmd) {
	case 130:
		if (message->_z == 2) {
			game.resumeSound2709();
			Sea::setSteering(true);
		}

		break;

	case 284: {
		AniObject *hero = game._hero;
		int movementId;

		Sea::resetMovement(hero);
		state._waitStatics = 0;
		Ani::stopAnimPlain(hero);

		if (hero->_flags & 8) {
			movementId = 944;
			game.setCursor(kCursorRightDown);
		} else {
			movementId = 946;
			game.setCursor(kCursorLeftDown);
		}

		Ani::setStaticsAt(hero, hero->pivotX(), hero->pivotY(), movementId, 0);
		Ani::update(hero);
		Ani::startAnimEx(hero, movementId, 0);
		Ani::setStepMove(hero, 0, 0, 0, 8);
		break;
	}

	case 1001:
		if (state._shipGate)
			warning("STUB/untested: Click x %d y %d", message->_x + g_ngi->_sceneRect.left, message->_y + g_ngi->_sceneRect.top);

		if (!state._shipEntered)
			Sea::onClick(game);

		break;

	case 1008:
		updateShip(game);
		break;

	case 1012:
		if (static_cast<uint16>(message->_parentId) != kBoyId)
			break;

		Sea::onBoyMovementEnd(game, message);

		switch (message->_z) {
		case 857:
			game._statusBar->setMarkerPicture(2127);
			break;

		case 858:
			game._statusBar->setMarkerPicture(2096);
			break;

		case 2040:
		case 2046:
		case 2052:
		case 2053:
			enterShip(game);
			break;

		default:
			break;
		}

		break;

	case 2001:
		updateView(game);
		break;

	case 2004:
		if (message->_z == 10)
			Sea::returnFromMap(game, Sea::kReturnIconsShip[game._difficulty], kShipScene);

		break;

	case 2102: {
		const int id = static_cast<uint16>(message->_parentId);
		AniObject *ani = game._scene->aniById(id, message->_param);

		if (ani && id == kCrabFishId && !(ani->_flags & 4) && randomNumber() % 2) {
			MessageQueue *queue = new MessageQueue(game.sceneById(kSourceScene)->queueById(2213), 0, 0);
			const int y = g_ngi->_sceneRect.bottom + 10;
			const int x = g_ngi->_sceneRect.left + randomNumber() % 800;
			Command *command = queue->getCommandByIndex(0);

			command->_x = x;
			command->_y = y;
			queue->next();
		}

		break;
	}

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		break;

	default:
		break;
	}
}

// Scene0470_init (4591D0)
void init(Game &game) {
	Sea::State &state = Sea::state();
	Progress &progress = game._progressState;
	Scene *ship = game._scene;
	Scene *map = game.sceneById(kMapScene);

	game._scene = map;
	map->reset();
	g_ngi->_sceneRect.translate(0, 240);

	MessageQueue *queue = new MessageQueue(map->queueById(1977), 0, 0);

	queue->next();
	updateMapPictures(game, 0);

	// GameObject_setFlags (468630), GameObject_setFlags2 (468670)
	PictureObject *picture = map->pictureById(774, 0);

	picture->_flags = (picture->_flags | 2 | 8) & ~(4 | 0x10);
	game._scene = ship;

	Scene *sea = game.sceneById(kSeaScene);

	game._hero = sea->aniById(kBoyId, 0);

	if (!game._scene->aniById(kBoyId, 0))
		game._scene->enterAni(game._hero, true);

	game._hero->_z = 100;

	if (!game._scene->aniById(kCrabFishId, 0))
		game._scene->enterAni(game.sceneById(kSourceScene)->aniById(kCrabFishId, 0), true);

	AniObject *source = game.sceneById(kSourceScene)->aniById(932, 0);
	AniObject *hero = game._hero;
	Movement *movement = source->getMovement(799);

	movement->_link = 0;
	movement->_nextStatic = hero->getStatic(17);
	movement->_prevStatic = hero->getStatic(16401);
	Ani::addMovement(hero, movement);

	movement = source->getMovement(693);
	movement->_link = 0;
	movement->_prevStatic = hero->getStatic(17);
	movement->_nextStatic = hero->getStatic(16401);
	Ani::addMovement(hero, movement);
	Ani::addMovement(hero, source->getMovement(944));
	Ani::addMovement(hero, source->getMovement(946));
	Ani::addStatics(hero, source->getStatic(945));
	Ani::addStatics(hero, source->getStatic(17329));

	movement = source->getMovement(950);
	movement->_prevStatic = hero->getStatic(17);
	Ani::addMovement(hero, movement);

	game._status = game.sceneById(965);
	queue = nullptr;

	if (progress._shipReturn) {
		if (progress._riddleResult) {
			Ani::setStaticsAt(hero, 10, 10, 849, 0);
			Ani::update(hero);
			Ani::startAnim(hero, 849, 0);
			game._statusBar->setup(2080, Sea::kReturnIconsShip[game._difficulty], 50, 2126, 2097, 2096, 0, 0, 0);
			progress._exitSide = 0;
		} else {
			queue = new MessageQueue(game._scene->queueById(2171), 0, 0);
			game._statusBar->setup(2080, Sea::kReturnIconsShip[game._difficulty], 50, 2126, 2097, 2127, 0, 0, 0);
			progress._shipSkipIntro = 1;
			progress._exitSide = 0;
		}
	} else {
		queue = new MessageQueue(game._scene->queueById(821), 0, 0);
		Ani::setStaticsAt(hero, 10, 10, 849, 0);
		Ani::update(hero);
		Ani::startAnim(hero, 849, 0);
		progress._exitSide = 1;
		game._statusBar->setup(2080, Sea::kReturnIconsShip[game._difficulty], 50, 2126, 2097, 2096, 0, 0, 0);
	}

	if (queue)
		queue->next();

	progress._riddleResult = 0;
	game._handler = handleMessage;

	for (int type = 0; type < 4; type++) {
		AniObject *obstacle = game._scene->aniById(471 + type, 0);
		const int copies = Sea::kObstacleCount[game._difficulty] - 1;

		for (int copy = 1; copies > 0 && copy <= copies; copy++) {
			AniObject *item = game._scene->aniById(471 + type, copy);

			if (!item) {
				item = new AniObject(obstacle);
				game._scene->enterAni(item, true);
			}

			respawnAni(game, item);
		}

		respawnAni(game, obstacle);
	}

	g_ngi->_scrollSpeed = 2;

	int x = 100;

	for (int i = 0; x < 5500; i++) {
		AniObject *layer = game._scene->aniById(kLayerAnis[i], 0);

		if (!layer) {
			layer = sea->aniById(kLayerAnis[i], 0);
			game._scene->enterAni(layer, true);
		}

		layer->_z = 3;
		Ani::setStaticsAt(layer, x, 250, 866, 0);
		Ani::update(layer);
		x += 300;
	}

	Sea::setupLayers(game, 0, 0);

	const int width = game._scene->_pictureObjects[0]->getFullSize().x - 3;

	state._scrollMin = 0;
	state._scrollMax = width;
	state._layerLimit = width - 600;

	if (progress._shipSkipIntro) {
		for (int i = 0; i < 400; i++) {
			game._scene->_x = -100;
			game._scene->updateScrolling();
			Sea::scrollLayers(game, 1);
		}

		for (int i = 0; i < 400; i++) {
			game._scene->_x = 100;
			game._scene->updateScrolling();
			Sea::scrollLayers(game, 1);
		}
	}

	progress._lateGame = true;
	game._scene->_x = 0;

	if (progress._shipReturn) {
		state._waitStatics = 17239;
		state._shipEdge = 0;
	} else {
		state._shipEdge = 1;
	}

	state._shipKnock = 0;
	state._shipEntered = 0;
	state._steerMode = 0;

	Message *message = new Message(kCrabFishId, 2102, 0, 0, 0, 1, 0, 0, 0);

	state._shipTimer = game.addTimedCommand(message, 24, 1008, false, 0);
	state._shipTimer->startAt(-1);

	SoundList *list = game._sound.list(kSeaScene);

	if (list)
		game._sound._music = list->byId(2111);
}

}

void registerScene0470(Game &game) {
	game.registerStage(kStageShip, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
