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
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kSceneDive = 933,
	kStageDive = 16
};

// the variables of the scene (4E0E40, 4E7E48 to 4E7E98)
struct DiveState {
	int _steerEnabled = 1;
	int _restartX = 0;
	int _restartY = 0;
	Common::Rect _savedView;
	int _restartMovement = 0;
	TimedCommand *_spawnTimer = nullptr;
	int _heading = 0;
	int _bounceCounter = 0;
	uint16 _swimmerIds[3] = {0, 0, 0};
	int _levelEnd = 0;
	int _failed = 0;
	int _bounce[3] = {0, 0, 0};
	int _swimmerOut[3] = {0, 0, 0};
};

DiveState g_dive;

// dword_4CE7B8
const int kBounceOffsets[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2, -3, -4, -5, -8, -11, -14, -16, -18, -20, -25, -20, -15, -10, -5, 0, 0, 2};
// dword_4CE830
const int kJellyShift[] = {0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0};
// dword_4E0E48, dword_4E0E54
const int kSwimmerLevels[] = {800, 1600, 2400, 0};
const int kRespawnDistance[] = {0, 500, 380, 120};
// dword_4CE85C
const int kLives[] = {0, 8, 7, 6, 0, 0};

int livesOfDifficulty(Game &game) {
	// crash guard: the original reads the table without a test
	return kLives[CLIP(game._difficulty, 0, 5)];
}

void setHeadingCursor(Game &game, int heading) {
	switch (heading) {
	case 855:
		game.setCursor(kCursorRightUp);
		break;

	case 17:
		game.setCursor(kCursorRight);
		break;

	case 945:
		game.setCursor(kCursorRightDown);
		break;

	case 16401:
		game.setCursor(kCursorLeft);
		break;

	case 17239:
		game.setCursor(kCursorLeftUp);
		break;

	default:
		game.setCursor(kCursorLeftDown);
		break;
	}
}

// the idle queue of AniObject_moveToStaticOrIdle goes when it holds nothing
void dropIdleQueue(MessageQueue *queue) {
	if (queue->_id == 3333 && !queue->getCommandByIndex(0))
		delete queue;
}

// Scene0933_isHeroFacingRight (434CE0)
bool isHeroFacingRight(Game &game) {
	switch (movementIdOf(game._hero)) {
	case 857:
	case 947:
		return true;

	case 858:
	case 948:
		return false;

	default:
		return (game._hero->_flags & 8) != 0;
	}
}

// Scene0933_updateScrollSpeed (433FD0)
void updateScrollSpeed(Game &game) {
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int y = hero->pivotY();

	if (y <= view.top + 150) {
		if (y >= view.top + 50 || g_dive._levelEnd)
			game._scene->_y = 0;
		else
			game._scene->_y = -20;
	} else {
		int id = movementIdOf(hero);

		if (!hero->currMovement())
			id = staticsIdOf(hero);

		if (id > 862) {
			if (id >= 944 && (id <= 948 || id == 17329))
				game._scene->_y = 20;
			else if (y <= 370)
				game._scene->_y = 0;
			else
				game._scene->_y = 20;
		} else if (id >= 861 || id == 855) {
			game._scene->_y = -20;
		} else if (y <= 370) {
			game._scene->_y = 0;
		} else {
			game._scene->_y = 20;
		}
	}

	if (g_dive._failed)
		game._scene->_y = 0;

	g_ngi->_scrollSpeed = y >= view.top ? 2 : 4;
}

// Scene0933_heroHitByJelly (434790)
void heroHitByJelly(Game &game) {
	AniObject *hero = game._hero;

	g_dive._bounceCounter = 28;
	g_dive._steerEnabled = 0;
	postMessage(game, 0, 4232);
	Ani::gotoMovementEnd(hero);
	Ani::queueMessageQueue(hero, nullptr);
	game._statusBar->stepIcon(6, 0);

	const bool right = isHeroFacingRight(game);
	const int id = hero->currMovement() ? movementIdOf(hero) : staticsIdOf(hero);

	if (right) {
		if (hero->currMovement()) {
			if (id >= 946 && (id <= 948 || id == 951))
				Ani::startAnim(hero, 953, 0x8235);
		} else if (id == 945 || id == 17329) {
			Ani::startAnim(hero, 953, 0x8235);
		}

		game.setCursor(kCursorRight);
		g_dive._heading = 17;
	} else {
		if (hero->currMovement()) {
			if (id == 944 || id == 947 || id == 948 || id == 950)
				Ani::startAnim(hero, 952, 0x8235);
		} else if (id == 945 || id == 17329) {
			Ani::startAnim(hero, 952, 0x8235);
		}

		game.setCursor(kCursorLeft);
		g_dive._heading = 16401;
	}

	dropIdleQueue(Ani::moveToStaticOrIdle(hero, g_dive._heading));
}

// Scene0933_updateJellyfish (4341A0)
void updateJellyfish(Game &game) {
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int heroX = hero->pivotX();
	const int heroY = hero->pivotY();

	for (int id = 934; id <= 936; id++) {
		AniObject *jelly = game._scene->aniById(id, 0);

		// crash guard: the original takes the animation without a test
		if (!jelly)
			continue;

		int x = jelly->pivotX();
		int y = jelly->pivotY();
		int &bounce = g_dive._bounce[id - 934];

		if (y > heroY && g_dive._steerEnabled && Ani::pixelOverlap(jelly, hero)) {
			heroHitByJelly(game);
			bounce = x >= heroX ? 10 : -10;
		}

		if (bounce) {
			if (bounce >= 0) {
				x += kJellyShift[bounce];
				bounce--;
			} else {
				x -= kJellyShift[-bounce];
				bounce++;
			}
		}

		if (y < view.top - 30) {
			y = kRespawnDistance[CLIP(game._difficulty, 0, 3)] + view.bottom;
			x = heroX + randomNumber() % 400 - 200;
		}

		jelly->setPos(x, y);
	}

	int j = 0;

	for (; j < 3 && g_dive._swimmerOut[j]; j++) {
		AniObject *swimmer = game._scene->aniById(g_dive._swimmerIds[j], 0);

		// crash guard: the original takes the animation without a test
		if (swimmer && swimmer->pivotY() > heroY && g_dive._steerEnabled && Ani::pixelOverlap(swimmer, hero))
			heroHitByJelly(game);
	}

	if (j < 3 && view.top > kSwimmerLevels[j]) {
		g_dive._swimmerOut[j] = 1;

		MessageQueue *queue = copyQueue(game.sceneById(842), 921, true);

		if (!queue)
			return;

		if (randomNumber() % 3)
			queue->addCommand(randomNumber() % 3 + 4, new Command(0, 1, 131, 0, 0, 0, 1, 0, 0, 0));

		if (randomNumber() % 3)
			queue->addCommand(randomNumber() % 3 + 10, new Command(0, 1, 131, 0, 0, 0, 1, 0, 0, 0));

		Ani::setQueueObject(queue, g_dive._swimmerIds[j], 0);
		queue->getCommandByIndex(0)->_y = kSwimmerLevels[j] + randomNumber() % 200 + 300;
		queue->getCommandByIndex(0)->_x = -100;
		queue->next();
	}
}

// Scene0933_updateHero (434E60)
void updateHero(Game &game) {
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	int x = hero->pivotX();
	int y = hero->pivotY();

	if (g_dive._bounceCounter) {
		y += kBounceOffsets[g_dive._bounceCounter--];
	} else if (g_dive._failed || y < -100) {
		if (y >= view.top - 300 && y >= -100) {
			if (staticsIdOf(hero) != 855 || !hero->currStatics()) {
				dropIdleQueue(Ani::moveToStaticOrIdle(hero, 855));
				game.setCursor(kCursorRightUp);
			}
		} else {
			game.stopSound2709();
			game.showCursor(false);

			g_dive._savedView = view;
			g_dive._restartX = x;
			g_dive._restartY = y + 20;
			g_dive._restartMovement = (hero->_flags & 8) ? 946 : 944;

			MessageQueue *fall = copyQueue(game.sceneById(842), 1999, false);
			const int offsetX = x - g_dive._savedView.left;

			if (fall) {
				Command *cmd = fall->getCommandByIndex(1);

				cmd->_x = offsetX;
				cmd->_messageNum = (hero->_flags & 8) ? 2027 : 2032;
				fall->getCommandByIndex(2)->_messageNum = (hero->_flags & 8) ? 2027 : 2032;
			}

			game._status = nullptr;
			game.drawStatusBar();
			game._scene = game.sceneById(702);
			Ani::queueMessageQueue(hero, nullptr);
			Ani::stopAnimPlain(hero);
			Ani::hide(hero);

			if (fall)
				fall->next();

			game._status = nullptr;

			AniObject *parrot = game.sceneById(429)->aniById(560, 0);

			if (!game._scene->aniById(560, 0))
				game._scene->enterAni(parrot, true);

			MessageQueue *restart = copyQueue(game._scene, 2747, false);

			if (restart) {
				restart->getCommandByIndex(0)->_x = offsetX;
				restart->getCommandByIndex(1)->_z = 2666;
				restart->next();
			}

			game.setScenePalette(game._scene, false, true);
		}
	} else if (y >= 3100) {
		if (!g_dive._levelEnd && x < 300 && x > 150) {
			Ani::queueMessageQueue(hero, copyQueue(game._scene, 468, false));
			g_dive._heading = 0;
		}
	} else {
		const int id = hero->currMovement() ? movementIdOf(hero) : staticsIdOf(hero);

		switch (id) {
		case 944:
		case 946:
		case 947:
		case 948:
		case 950:
		case 951:
			if (y >= view.top + 150)
				y += g_ngi->_scrollSpeed;
			else
				y += 2 * g_ngi->_scrollSpeed;
			break;

		default:
			break;
		}
	}

	if (x < 100 && hero->currMovement() && movementIdOf(hero) == 949) {
		const int screenY = y + 40 - view.top;

		game.setCursorPos(800, screenY);
		postMessage(game, 0, 1006, 800, screenY);
	} else if (x > 700 && hero->currMovement() && movementIdOf(hero) == 943) {
		const int screenY = y + 40 - view.top;

		game.setCursorPos(0, screenY);
		postMessage(game, 0, 1006, 0, screenY);
	}

	if (hero->currMovement() && movementIdOf(hero) == 946) {
		if (x > 50)
			x -= g_ngi->_scrollSpeed;
	} else if (hero->currMovement() && movementIdOf(hero) == 944) {
		if (x < 750)
			x += g_ngi->_scrollSpeed;
	} else if (!g_dive._levelEnd && hero->currMovement() && movementIdOf(hero) == 799) {
		if (x >= 270)
			x -= 3 * g_ngi->_scrollSpeed;
		else
			x += g_ngi->_scrollSpeed;
	}

	hero->setPos(x, y);

	if (g_dive._levelEnd) {
		const Common::Point offset = hero->getSomeXY();

		if (offset.y + hero->pivotY() < view.top - 370)
			game.sceneEnd();
	}
}

// Scene0702_updateMapPictures (419F80)
void updateMapPictures(Game &game, bool keepFlag) {
	warning("STUB/untested: the map pictures of scene 702 are not placed (%d)", keepFlag);
}

// Scene0933_handleMessage (432270)
void handleMessage(Game &game, Message *msg) {
	Game::globalHandler(game, msg);

	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	const int mouseX = view.left + msg->_x;
	const int mouseY = view.top + msg->_y;

	switch (msg->_cmd) {
	case 130:
		if (msg->_z == 2) {
			g_dive._failed = 1;
			g_dive._steerEnabled = 0;
			game.resumeSound2709();
			game.setCursor(kCursorRightUp);
		}
		break;

	case 284: {
		PictureObject *picture = game._scene->pictureById(469, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(static_cast<int>(picture->_x) - 300, static_cast<int>(picture->_y));

		game.showCursor(false);
		g_dive._steerEnabled = 0;
		g_dive._levelEnd = 1;
		game._progressState._shipSkipIntro = 1;
		g_dive._heading = 0;
		break;
	}

	case 1001:
		game._scene->clickHit(mouseX, mouseY);
		break;

	case 1006: {
		if (!g_dive._steerEnabled || game._scene->_sceneId != kSceneDive)
			break;

		int heading = 0;
		const int heroX = hero->pivotX();
		const int heroY = hero->pivotY();
		const bool mirrored = (hero->_flags & 8) != 0;
		const int id = movementIdOf(hero);

		if (mouseX > heroX + 50 && mirrored) {
			if (mouseY > heroY + 150)
				heading = 945;
			else if (mouseY < heroY - 50)
				heading = 855;
			else
				heading = 17;
		} else if (mouseX >= heroX - 50 || mirrored) {
			if (mouseY > heroY + 150) {
				if (id == 854 || id == 861 || id == 862 || id == 872 || id == 943 || id == 949 || id == 952 || id == 953 || id == 253 || !id)
					heading = mirrored ? 17329 : 945;
			} else if (mouseY < heroY - 50) {
				if (id == 943 || id == 944 || id == 946 || id == 947 || id == 949 || id == 950 || id == 951 || id == 952 || id == 953 || id == 253 || !id)
					heading = mirrored ? 17239 : 855;
			} else if (mouseY < heroY + 150) {
				if (id == 861 || id == 862 || id == 872 || id == 944 || id == 946 || id == 947 || id == 950 || id == 951 || id == 854 || !id)
					heading = mirrored ? 16401 : 17;
			}
		} else {
			if (mouseY > heroY + 150)
				heading = 17329;
			else if (mouseY < heroY - 50)
				heading = 17239;
			else
				heading = 16401;
		}

		if (!heading)
			break;

		g_dive._heading = heading;
		setHeadingCursor(game, heading);

		switch (movementIdOf(hero)) {
		case 861:
		case 862:
		case 943:
		case 944:
		case 946:
		case 949:
			Ani::gotoMovementEnd(hero);
			break;

		default:
			break;
		}

		MessageQueue *queue = Ani::moveToStaticOrIdle(hero, heading);

		if (queue->_id != 3333 || queue->getCommandByIndex(0) || (hero->_flags & 1))
			g_dive._steerEnabled = 0;
		else
			delete queue;

		break;
	}

	case 1007:
	case 1011:
	case 2000:
		break;

	case 1008:
		if (game._scene->_sceneId == kSceneDive) {
			updateScrollSpeed(game);
			updateJellyfish(game);

			if (!g_dive._heading)
				game.setCursor(kCursorRightDown);

			if (!g_dive._levelEnd)
				game._statusBar->setMarker(360 * hero->pivotY() / 3200 + 400, 0);
		}
		// fall through

	case 2001:
		if (game._scene->_sceneId == kSceneDive) {
			StatusBar *bar = game._statusBar.get();
			int gauge = 0;

			if (bar->_icons[0])
				gauge = static_cast<uint16>(bar->_icons[0]->_copyId) * bar->_ticks + bar->_timers[0];

			if (gauge)
				bar->tick(0);

			updateHero(game);
		} else {
			PictureObject *picture = game._scene->pictureById(774, 0);

			if (picture)
				picture->setPos(static_cast<int>(picture->_x) - 1, static_cast<int>(picture->_y));
		}
		break;

	case 1012:
		if ((msg->_parentId & 0xFFFF) == 932) {
			const int z = msg->_z;

			if (staticsIdOf(hero) == g_dive._heading) {
				g_dive._steerEnabled = 1;

				int next = 0;

				switch (z) {
				case 854:
					next = 861;
					break;

				case 856:
				case 952:
				case 858:
					next = 943;
					break;

				case 857:
				case 873:
				case 953:
					next = 949;
					break;

				case 872:
					next = 862;
					break;

				case 947:
				case 951:
					next = 946;
					break;

				case 948:
				case 950:
					next = 944;
					break;

				default:
					break;
				}

				if (next) {
					Ani::queueMessageQueue(hero, nullptr);
					Ani::startAnimEx(hero, next, 0);
				}
			}

			if (z == 799) {
				if (g_dive._levelEnd) {
					Ani::queueMessageQueue(hero, nullptr);
					Ani::startAnim(hero, 854, 0);
				}
			} else if (z == 854) {
				Ani::queueMessageQueue(hero, nullptr);
				Ani::startAnimEx(hero, 861, 0);
			}
		}
		break;

	case 2004:
		if (msg->_z == 10) {
			g_dive._failed = 0;
			g_dive._steerEnabled = 1;
			game.removeAniById(560);
			game.dropMenu();
			game._scene = game.sceneById(kSceneDive);
			game._status = game.sceneById(965);
			view = g_dive._savedView;
			g_dive._restartY -= view.top;

			if (g_dive._restartY < -80)
				g_dive._restartY = -80;

			view.translate(0, -view.top);
			Ani::stopAnimPlain(hero);
			Ani::setStaticsAt(hero, g_dive._restartX, g_dive._restartY, g_dive._restartMovement, 0);
			Ani::update(hero);
			Ani::startAnimEx(hero, g_dive._restartMovement, 0);
			game._status = game.sceneById(965);
			game.setScenePalette(game._scene, false, true);

			for (int i = 0; i < livesOfDifficulty(game) + 1; i++)
				game._statusBar->placeIcon(0);

			if (g_dive._restartMovement == 944)
				game.setCursor(kCursorRightDown);
			else if (g_dive._restartMovement == 946)
				game.setCursor(kCursorLeftDown);

			game.showCursor(true);
		}
		break;

	case 2102: {
		AniObject *ani = game._scene->aniById(msg->_parentId & 0xFFFF, msg->_param);

		if (ani && (msg->_parentId & 0xFFFF) == 2212 && !(ani->_flags & 4) && randomNumber() % 2) {
			MessageQueue *queue = copyQueue(game._scene, 2213, false);
			const int y = view.bottom + 10;
			const int x = randomNumber() % 800;

			// crash guard: the original takes the queue without a test
			if (queue) {
				Command *cmd = queue->getCommandByIndex(0);

				cmd->_x = x;
				cmd->_y = y;
				queue->next();
			}
		}
		break;
	}

	case 2103:
		if ((msg->_parentId & 0xFFFF) == 151)
			postMessage(game, 0, 2000);
		break;

	default:
		break;
	}
}

// Scene0933_init (435AE0)
void init(Game &game) {
	game._hero = game._scene->aniById(932, 0);
	game._handler = handleMessage;

	Scene *saved = game._scene;

	game._scene = game.sceneById(702);
	game._scene->reset();
	g_ngi->_sceneRect.translate(0, 240);
	runQueue(copyQueue(game._scene, 1977, false));
	updateMapPictures(game, false);

	PictureObject *picture = game._scene->pictureById(774, 0);

	// crash guard: the original takes the picture without a test
	if (picture) {
		setObjectFlags(picture, true, false);
		setObjectFlags2(picture, true, false);
	}

	game._scene = saved;
	game._startQueue = copyQueue(game._scene, 937, false);

	// crash guard: the original copies the queue without a test
	if (game._startQueue)
		runQueue(new MessageQueue(game._startQueue, 0, 0));

	game._scene->update(1);
	game._scene->update(1);

	for (int id = 934; id <= 936; id++) {
		AniObject *jelly = game._scene->aniById(id, 0);

		// crash guard: the original takes the animation without a test
		if (jelly)
			Ani::startAnimEx(jelly, 16, 0);

		for (int i = 0; i < 4; i++)
			game._scene->update(1);
	}

	AniObject *hero = game._hero;
	AniObject *source = game.sceneById(842)->aniById(843, 0);

	// crash guard: the original takes the template without a test
	if (source) {
		Ani::addStatics(hero, source->getStatic(855));
		Ani::addStatics(hero, source->getStatic(17239));

		Movement *movement = source->getMovement(857);

		movement->_prevStatic = hero->getStatic(17);
		movement->_nextStatic = hero->getStatic(16401);
		Ani::addMovement(hero, movement);

		movement = source->getMovement(858);
		movement->_nextStatic = hero->getStatic(17);
		movement->_prevStatic = hero->getStatic(16401);
		Ani::addMovement(hero, movement);

		Ani::addMovement(hero, source->getMovement(861));

		movement = source->getMovement(854);
		movement->_prevStatic = hero->getStatic(17);
		Ani::addMovement(hero, movement);

		Ani::addMovement(hero, source->getMovement(862));

		movement = source->getMovement(872);
		movement->_prevStatic = hero->getStatic(16401);
		Ani::addMovement(hero, movement);

		movement = source->getMovement(856);
		movement->_nextStatic = hero->getStatic(17);
		Ani::addMovement(hero, movement);

		movement = source->getMovement(873);
		movement->_nextStatic = hero->getStatic(16401);
		Ani::addMovement(hero, movement);
	}

	Movement *swim = hero->getMovement(799);

	// crash guard: the original takes the movement without a test
	if (swim)
		swim->_link = 0;

	Ani::startAnimEx(hero, 944, 0);
	g_ngi->_scrollSpeed = 2;

	for (int id = 2083; id <= 2084; id++) {
		AniObject *swimmer = game.sceneById(842)->aniById(id, 0);

		// crash guard: the original takes the animation without a test
		if (!swimmer)
			continue;

		if (!game._scene->aniById(swimmer->_id, 0))
			game._scene->enterAni(swimmer, true);

		Ani::setStepMove(swimmer, 0, 0, 4, 0);
	}

	for (int i = 0; i < 3; i++)
		g_dive._swimmerIds[i] = randomNumber() % 2 + 2083;

	game._statusBar->setup(2080, livesOfDifficulty(game), 180, 2126, 2117, 2096, 0, 0, 0);
	game._progressState._shipReturn = 1;

	g_dive._spawnTimer = game.addTimedCommand(new Message(2212, 2102, 0, 0, 0, 1, 0, 0, 0), 24, 1008, false, 0);
	g_dive._spawnTimer->startAt(-1);

	game._progressState._riddleResult = 0;
	g_ngi->_sceneRect.translate(0, -g_ngi->_sceneRect.top);

	SoundList *list = game._sound.list(842);

	if (list)
		game._sound._music = list->byId(2111);
}

} // End of anonymous namespace

void registerScene0933(Game &game) {
	game.registerStage(kStageDive, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
