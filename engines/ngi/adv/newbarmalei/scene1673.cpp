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
#include "ngi/adv/newbarmalei/scroll.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kStageHill = 19
};

// unk_4E0740: the messages that play now and then
const uint16 kAmbient[11] = {1654, 1639, 1638, 1643, 1644, 1646, 1647, 1648, 1809, 1811, 1819};

// the speech of the parrot: the sounds (aDEZI) and the gate of each (unk_4E0768)
const uint16 kSpeech[5] = {2500, 2501, 2502, 2503, 2504};
const int kSpeechGate[5] = {1, 1, 1, 1, 1};

// dword_4E7930, 4CE60C, 4CE61C: the start, the depth and the shadow of the copies of 1678
const Common::Point kCrowdPoints[3] = {Common::Point(1330, 400), Common::Point(1360, 410), Common::Point(1390, 400)};
const int kCrowdDepth[3] = {55, 52, 55};
const int kCrowdShadow[3] = {420, 430, 420};
// dword_4CE628: how close the copy of the crowd must be to the boy before it stops
const int kCrowdDistance[4] = {140, 170, 200, 230};

// the variables of the scene (4E7900 to 4E796C, s1673_*)
struct HillState {
	// dword_4E7900, dword_4E7904: the timers of the boy that follows and of the bird 444
	TimedCommand *_followTimer = nullptr;
	TimedCommand *_birdTimer = nullptr;
	// s1673_inputEnabled
	int _inputEnabled = 0;
	// s1673_killCount: the copies of the crowd that have stopped
	int _killCount = 0;
	// s1673_waveState: 0 nothing, 1 the crowd runs, 2 it is gone
	int _waveState = 0;
	// dword_4E7954: the queue 1681 has started
	bool _queueStarted = false;
	// dword_4E7958: the boy 1164 stands
	bool _standing = false;
	// dword_4E7960: the monkey of the copy has started its queue
	bool _monkeyStarted[2] = {false, false};
	// dword_4E7968: the end queue of the object 1671 has started
	bool _endStarted = false;
	// dword_4E796C: the last picture of the list stopped moving
	bool _pictureStopped = false;
	// dword_4E7908: the pictures that move with the view
	PictureObject *_pictures[9] = {};
	int _pictureCount = 0;
};

HillState g_hill;

AniObject *aniOf(Game &game, int id, int copy = 0) {
	return game._scene->aniById(id, copy);
}

// a copy of the animation that the scene has not got yet
AniObject *copyFor(Game &game, AniObject *source, int copy) {
	AniObject *ani = aniOf(game, source->_id, copy);

	if (!ani) {
		ani = new AniObject(source);
		game._scene->enterAni(ani, true);
	}

	return ani;
}

// the picture of a copy that the scene has not got yet
PictureObject *pictureCopy(Game &game, int id, int copy) {
	PictureObject *picture = game._scene->pictureById(id, copy);

	if (picture)
		return picture;

	PictureObject *source = game._scene->pictureById(id, 0);

	// crash guard: the original copies the picture without a test
	if (!source)
		return nullptr;

	picture = new PictureObject(source);
	game._scene->addPicture(picture);

	return picture;
}

void addPicture(PictureObject *picture) {
	// crash guard: the original takes the picture without a test and the list has no limit
	if (picture && g_hill._pictureCount < 9)
		g_hill._pictures[g_hill._pictureCount++] = picture;
}

// the queue of the scene 429 as a copy; deep copies the commands
MessageQueue *libraryQueue(Game &game, int queueId, bool deep) {
	return copyQueue(game.sceneById(429), queueId, deep);
}

// the queue that AniObject_moveToStaticOrIdle made, which goes when it is empty
void moveToStaticAndDrop(AniObject *ani, int staticsId) {
	MessageQueue *queue = Ani::moveToStaticOrIdle(ani, staticsId);

	// crash guard: the original takes the queue without a test
	if (queue)
		dropIdleQueue(queue);
}

// Scene1673_triggerQueue1681 (41AAE0)
void triggerQueue1681(Game &game) {
	if (g_hill._queueStarted || g_ngi->_sceneRect.left <= 200)
		return;

	if (!facesRight(game._hero))
		return;

	g_hill._queueStarted = true;

	MessageQueue *queue = libraryQueue(game, 1681, true);

	// crash guard: the original takes the queue without a test
	if (queue) {
		queue->getCommandByIndex(0)->_y = 420;
		queue->getCommandByIndex(0)->_z = 70;
		queue->next();
	}
}

// Scene1673_triggers (41AC60)
void triggers(Game &game) {
	AniObject *monkey = aniOf(game, 136);

	// crash guard: the original takes the animation without a test
	if (!g_hill._pictureStopped && monkey && monkey->pivotX() < g_ngi->_sceneRect.right) {
		g_hill._pictureStopped = true;

		if (g_hill._pictureCount > 0)
			g_hill._pictureCount--;
	}

	AniObject *end = aniOf(game, 1671);
	AniObject *parrot = aniOf(game, 560);

	// crash guard: the original takes the animations without a test
	if (!end || !parrot)
		return;

	if (!g_hill._endStarted && game._hero->pivotX() > g_ngi->_sceneRect.right && parrot->pivotX() > g_ngi->_sceneRect.right) {
		g_hill._endStarted = true;
		queueOn(end, copyQueue(game._scene, 1705, false));
	}
}

// the walk of the boy 1163 by where the hero is (the end of the handler 41ADD0)
void followHero(Game &game, AniObject *ani, int movementId) {
	AniObject *hero = game._hero;
	const bool right = facesRight(hero);

	switch (movementId) {
	case 76:
		Ani::startAnim(ani, 109, 0);
		break;

	case 78:
		if (right)
			g_hill._followTimer->start();
		else
			Ani::startAnim(ani, 253, 0);
		break;

	case 109:
		if (right && ani->pivotX() <= MIN(hero->pivotX() + 300, 1240))
			Ani::startAnim(ani, 109, 0);
		else
			Ani::startAnim(ani, 78, 0);
		break;

	case 253:
		Ani::startAnim(ani, 254, 0);
		break;

	case 254:
		Ani::startAnim(ani, 255, 0);
		break;

	case 255:
		if (ani->pivotX() < hero->pivotX() - 300 || right)
			Ani::startAnim(ani, 256, 0);
		else
			Ani::startAnim(ani, 255, 0);
		break;

	case 256:
		if (right)
			Ani::startAnim(ani, 259, 0);
		else
			g_hill._followTimer->start();
		break;

	case 259:
		Ani::startAnim(ani, 76, 0);
		break;

	default:
		break;
	}
}

// the view, the pictures and the birds move with the boy
void scrollView(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	const int speed = g_ngi->_scrollSpeed;
	const int heroX = hero->pivotX();

	if (facesRight(hero)) {
		if (heroX > 948 && view.left < 948) {
			scene->_x = 948 - view.left;
			scene->_y = 0;
		} else if (heroX > view.right - 400 && view.right < backgroundWidth(scene) - speed) {
			scene->_x = speed;
		} else if (scene->_x < 0) {
			scene->_x = 0;
		}
	} else if (heroX < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}

	int shiftX = 0;

	if (static_cast<int>(scene->_x) >= speed)
		shiftX = speed / 2;
	else if (static_cast<int>(scene->_x) <= -speed && view.left > 0)
		shiftX = -(speed / 2);

	Common::Array<VisibleObject *> pictures;

	for (int i = 0; i < g_hill._pictureCount; i++)
		pictures.push_back(g_hill._pictures[i]);

	shiftObjects(pictures, shiftX, 0);
	game._flock.offsetAll(shiftX, 0);
	game.playRandomAmbientMessage();
}

// Scene1673_handleMessage (41ADD0)
void handleMessage(Game &game, Message *msg) {
	Game::globalHandler(game, msg);

	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	Common::Rect &view = g_ngi->_sceneRect;
	const int pid = msg->_parentId & 0xFFFF;

	switch (msg->_cmd) {
	case 130:
		game._statusBar->refresh(6, false);
		break;

	case 359: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		// crash guard: the original takes the animation and its movement without a test
		if (ani && ani->currMovement() && movementIdOf(ani) == 140)
			ani->_z = 60;
		break;
	}

	case 1001: {
		const int mouseX = view.left + msg->_x;
		const int mouseY = view.top + msg->_y;
		const int hit = scene->clickHit(mouseX, mouseY);

		if (hit == 1164 || hit == 1165 || hit == 1167 || hit == 1169 || hit == 1171 || hit == 1228 || hit == 1678)
			break;

		if (!g_hill._inputEnabled)
			break;

		int x = mouseX;

		if (x > backgroundWidth(scene) - 200) {
			x = backgroundWidth(scene) + 300;
			game._parrot.setRightEdgeFree(1);
		}

		if (x < 50)
			x = 80;

		const int heroX = hero->pivotX();
		MessageQueue *queue = nullptr;

		if (ABS(x - heroX) > 60 || hero->currMovement()) {
			uint16 cycle[2] = {static_cast<uint16>(x <= heroX ? 321 : 319), 0};

			queue = Ani::makeRunQueue(hero, x, mouseY, 1, cycle, x <= heroX ? 16461 : 77, false, 0, -1, -1, false);

			if ((x > heroX && scene->_x < 0) || (x < heroX && scene->_x > 0))
				scene->_x = 0;
		}

		if (queue) {
			g_ngi->_globalMessageQueueList->addMessageQueue(queue);
			Ani::queueMessageQueue(hero, queue);
		}
		break;
	}

	case 1006:
	case 1007:
	case 2000:
		break;

	case 1008:
		if (game._active) {
			const Common::Point point(game._mouse.x + view.left, game._mouse.y + view.top);
			const int id = static_cast<uint16>(scene->hitTest(point.x, point.y, nullptr));
			int cursor;

			if (id == 1164 || id == 1678) {
				cursor = g_hill._waveState == 1 ? kCursorHand : kCursorPointer;
			} else {
				cursor = game._flock.cursorAt(id);

				if (cursor == kCursorPointer)
					cursor = game._scrollLimits.cursorAt(point.x);
			}

			game.setCursor(cursor);
		}

		triggerQueue1681(game);

		if (!g_hill._waveState && view.left > 350 && facesRight(hero)) {
			g_hill._waveState = 1;
			runQueue(libraryQueue(game, 1685, false));
		} else if (g_hill._waveState == 1) {
			bool gone = true;

			for (int i = 0; i < 4; i++) {
				AniObject *crowd = aniOf(game, 1678, i);

				// crash guard: the original takes the animation without a test
				if (crowd && crowd->pivotX() > view.left - 100) {
					gone = false;
					break;
				}
			}

			if (gone) {
				g_hill._waveState = 2;

				MessageQueue *queue = libraryQueue(game, 1683, true);

				// crash guard: the original takes the queue without a test
				if (queue) {
					queue->getCommandByIndex(0)->_x = view.right + 70;
					queue->getCommandByIndex(0)->_y = 370;
					queue->getCommandByIndex(0)->_z = 77;
				}

				queueOn(aniOf(game, 1164), queue);

				for (int i = 0; i < 4; i++) {
					AniObject *crowd = aniOf(game, 1678, i);

					// crash guard: the original takes the animation without a test
					if (crowd) {
						Ani::queueMessageQueue(crowd, nullptr);
						Ani::hide(crowd);
					}
				}
			}
		}

		triggers(game);

		{
			const int width = backgroundWidth(scene);
			AniObject *parrot = aniOf(game, 560);
			AniObject *end = aniOf(game, 1671);

			// crash guard: the original takes the animations without a test
			if (parrot && end && hero->pivotX() > width + 50 && parrot->pivotX() > width + 50 && end->pivotX() > width)
				game.sceneEnd();

			game._statusBar->setMarker(350 * hero->pivotX() / width + 400, 0);
			game._statusBar->tick(0);
		}

		scrollView(game);
		break;

	case 2001:
		scrollView(game);
		break;

	case 1011: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		if (pid == 1164) {
			if (msg->_z == 254)
				g_hill._killCount = 0;
		} else if (pid == 1671 && msg->_z == 112) {
			// crash guard: the original takes the animation without a test
			if (ani)
				ani->_shadowsOn = 0;
		}
		break;
	}

	case 1012: {
		if (game._flock.rebounce(msg))
			break;

		AniObject *ani = aniOf(game, pid, msg->_param);
		const int z = msg->_z;

		if (pid <= 388) {
			if ((pid != 388 && pid != 136) || (z != 116 && z != 142))
				break;

			// crash guard: the original takes the animation without a test
			if (!ani)
				break;

			const int copy = static_cast<uint16>(ani->_copyId);

			// crash guard: the original reads the flag of any copy
			if (copy > 1 || g_hill._monkeyStarted[copy])
				break;

			if (pid == 388 && ani->pivotX() - hero->pivotX() < 350) {
				g_hill._monkeyStarted[copy] = true;

				MessageQueue *armQueue = copyQueueFor(scene, 1706 + msg->_param, true, ani->_id, copy);

				// crash guard: the original takes the queue without a test
				if (armQueue) {
					armQueue->getCommandByIndex(0)->_messageNum = 0;
					armQueue->getCommandByIndex(6)->_messageNum = 5 * msg->_param + 1;
				}

				queueOn(ani, armQueue);

				AniObject *monkey = aniOf(game, 136, ani->_copyId);

				// crash guard: the original takes the animation without a test
				if (!monkey)
					break;

				Ani::moveToStaticWait(monkey, 139);

				MessageQueue *monkeyQueue = copyQueueFor(scene, 1706 + msg->_param, true, monkey->_id, monkey->_copyId);

				// crash guard: the original takes the queue without a test
				if (monkeyQueue)
					monkeyQueue->getCommandByIndex(0)->_messageNum = 0;

				queueOn(monkey, monkeyQueue);
			} else {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnim(ani, 142, 0);
			}
		} else if (pid > 1163) {
			// crash guard: the original takes the animation without a test
			if (!ani)
				break;

			if (pid == 1164) {
				if (g_hill._waveState != 1)
					break;

				switch (z) {
				case 254: {
					AniObject *first = aniOf(game, 1678, 0);

					queueOn(first, copyQueueFor(game.sceneById(429), 1686, true, 1678, 0));
					g_hill._standing = false;
					break;
				}

				case 255: {
					int i = 0;

					for (; i < 4; i++) {
						AniObject *crowd = aniOf(game, 1678, i);

						// crash guard: the original takes the animation without a test
						if (crowd && crowd->pivotX() - ani->pivotX() > 300)
							break;
					}

					if (i < 4) {
						moveToStaticAndDrop(ani, 77);
						g_hill._standing = true;
					}
					break;
				}

				case 256:
					if (!g_hill._standing) {
						MessageQueue *queue = libraryQueue(game, 1685, false);

						// crash guard: the original takes the queue without a test
						if (queue)
							queue->getCommandByIndex(0)->_messageNum = randomNumber() % 12 + 12;

						queueOn(ani, queue);
					}
					break;

				case 259:
				case 461: {
					MessageQueue *queue = libraryQueue(game, 1685, false);

					// crash guard: the original takes the queue without a test
					if (queue) {
						queue->getCommandByIndex(0)->_messageNum = 6;

						if (z == 259)
							queue->getCommandByIndex(0)->_messageNum = 76;
					}

					queueOn(ani, queue);
					break;
				}

				default:
					break;
				}
			} else if (pid == 1678) {
				switch (z) {
				case 254:
					if (msg->_param < 3) {
						AniObject *next = aniOf(game, 1678, msg->_param + 1);

						queueOn(next, copyQueueFor(game.sceneById(429), 1686, true, 1678, msg->_param + 1));
					}
					break;

				case 255: {
					AniObject *follow = aniOf(game, 1164);

					// crash guard: the original takes the animation and the table without a test
					if (!follow || msg->_param < 0 || msg->_param > 3)
						break;

					if (ani->pivotX() - follow->pivotX() < kCrowdDistance[msg->_param]) {
						moveToStaticAndDrop(ani, 16461);

						if (++g_hill._killCount >= 4) {
							// crash guard: the original waits for the movement without a limit
							for (int i = 0; i < 10000 && !(follow->_flags & 1); i++)
								Ani::update(follow);
						}
					}
					break;
				}

				case 461: {
					MessageQueue *queue = libraryQueue(game, 1686, true);

					// crash guard: the original takes the queue without a test
					if (queue) {
						queue->getCommandByIndex(0)->_messageNum = 12;
						Ani::setQueueObject(queue, 1678, msg->_param);
					}

					queueOn(ani, queue);
					break;
				}

				default:
					break;
				}
			}
		} else if (pid == 560) {
			game._parrot.onMovementEnd(msg);
		} else if (pid == 1163) {
			// crash guard: the original takes the animation without a test
			if (ani)
				followHero(game, ani, z);
		}
		break;
	}

	case 2004:
		if (pid == 560) {
			AniObject *parrot = aniOf(game, 560);

			if (!msg->_z) {
				// crash guard: the original takes the animation without a test
				if (parrot) {
					game._parrot.place(static_cast<int>(parrot->_z), parrot->pivotX(), parrot->pivotY());
					game._parrot.setSpeechList(5, kSpeech, kSpeechGate);
					game._parrot.setRightLimit(2300);
				}
			} else if (msg->_z == 3) {
				game._parrot.attach();
			} else if (msg->_z == 4) {
				game._parrot.release();

				// crash guard: the original takes the animation without a test
				if (parrot)
					Ani::setStepMove(parrot, 0, 0, 2, 0);
			}
		}
		break;

	case 2100:
		g_hill._inputEnabled = msg->_z;
		break;

	case 2102: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		if (pid > 1163) {
			if (pid == 1165 || pid == 1167 || pid == 1169 || pid == 1171 || pid == 1228)
				game._flock.startQueue(msg);
		} else if (pid != 1163) {
			// crash guard: the original takes the animation without a test
			if (pid == 444 && ani && !(ani->_flags & 4)) {
				MessageQueue *queue;

				if (randomNumber() % 2) {
					queue = copyQueue(game.sceneById(441), 1708, true);
					ani->_shadowsOn = 470;
				} else {
					queue = copyQueue(game.sceneById(441), 1710, true);
					ani->_shadowsOn = 448;
				}

				const int limit = randomNumber() % 3 + 3;

				// crash guard: the original takes the queue without a test
				if (queue) {
					for (int i = 3; i < limit; i++)
						queue->removeCommand(i, true);

					Ani::setQueueObject(queue, 444, 0);
				}

				queueOn(ani, queue);
			}
		} else if (ani) {
			const bool right = facesRight(hero);

			if (right && ani->pivotX() < MIN(hero->pivotX() + 100, 1240)) {
				Ani::startAnim(ani, (ani->_flags & 8) ? 259 : 76, 0);
			} else if (right || ani->pivotX() <= hero->pivotX() - 100) {
				g_hill._followTimer->start();
			} else {
				Ani::startAnim(ani, (ani->_flags & 8) ? 254 : 253, 0);
			}
		}
		break;
	}

	case 2103: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		if (pid == 1678 || pid == 1164) {
			if (g_hill._waveState == 1) {
				MessageQueue *queue = libraryQueue(game, 1684, true);

				// crash guard: the original takes the queue and the animation without a test
				if (queue)
					Ani::setQueueObject(queue, pid, msg->_param);

				if (ani) {
					Ani::setStatic(ani, pid == 1164 ? 16461 : 16495);
					queueOn(ani, queue);
				}
			}
		} else if (pid == 1165 || pid == 1167 || pid == 1169 || pid == 1171 || pid == 1228) {
			game._flock.goStatics(msg);
		}
		break;
	}

	default:
		break;
	}
}

// Scene1673_init (41CE50)
void init(Game &game) {
	AniObject *hero = game.sceneById(429)->aniById(430, 0);

	game._hero = hero;

	// crash guard: the original takes the animation without a test
	if (!aniOf(game, 430))
		game._scene->enterAni(hero, true);

	takeFromScene(game, 429, 560);
	takeFromScene(game, 429, 1671);

	AniObject *monkey = takeFromScene(game, 135, 136);

	copyFor(game, monkey, 1);

	AniObject *arm = takeFromScene(game, 135, 388);

	copyFor(game, arm, 1);
	takeFromScene(game, 429, 1680);
	takeFromScene(game, 441, 444);

	AniObject *boy = takeFromScene(game, 429, 1163);

	game._scene->reset();
	Ani::setStaticsAt(boy, -30, 320, 76, 0);
	Ani::update(boy);
	Ani::startAnim(boy, 76, 0);
	boy->_z = 110;

	AniObject *chaser = takeFromScene(game, 429, 1164);

	chaser->_shadowsOn = 428;

	AniObject *crowd = takeFromScene(game, 429, 1678);

	crowd->_shadowsOn = 430;

	for (int i = 0; i < 3; i++) {
		AniObject *copy = copyFor(game, crowd, i + 1);

		Ani::setStaticsAt(copy, kCrowdPoints[i].x, kCrowdPoints[i].y, 254, 0);
		copy->_z = kCrowdDepth[i];
		copy->_shadowsOn = kCrowdShadow[i];
	}

	game._status = game.sceneById(965);
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 1023, 0, 0, 0);
	game._handler = handleMessage;
	game._startQueue = copyQueue(game._scene, 1672, false);

	// crash guard: the original copies the queue without a test
	if (game._startQueue)
		runQueue(new MessageQueue(game._startQueue, 0, 0));

	game._scene->update(1);

	static const Common::Point kBirds[5] = {
		Common::Point(450, 400), Common::Point(710, 410), Common::Point(1150, 400), Common::Point(1450, 410), Common::Point(2150, 370)
	};

	game._flock.spawn(5, kBirds);
	game._flock.spawnArea(randomNumber() % 2 + 3, -10, 0, 2000, 300, 1, 0, 256);
	g_ngi->_scrollSpeed = 4;
	g_hill._pictureCount = 0;

	static const int kScrolled[6] = {1675, 1676, 1677, 1713, 1714, 1715};

	for (int i = 0; i < 6; i++)
		addPicture(game._scene->pictureById(kScrolled[i], 0));

	PictureObject *picture = pictureCopy(game, 1677, 1);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(0, 0);

	addPicture(picture);
	picture = pictureCopy(game, 1676, 1);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(1600, 0);

	addPicture(picture);
	picture = pictureCopy(game, 1675, 1);

	// crash guard: the original takes the picture without a test
	if (picture) {
		picture->setPos(1750, 0);
		picture->_z = 52;
	}

	addPicture(picture);
	queueOn(aniOf(game, 388), copyQueue(game._scene, 1704, true));

	int pause = 0;
	int offset = 0;

	for (int copy = 0; offset < 420; copy++) {
		MessageQueue *queue = copyQueueFor(game._scene, 1704, true, 136, copy);

		// crash guard: the original takes the queue without a test
		if (queue) {
			queue->getCommandByIndex(1)->_x -= 3;
			queue->getCommandByIndex(1)->_x += offset;
			queue->getCommandByIndex(1)->_y -= 62;
			queue->getCommandByIndex(1)->_z -= 5;
			queue->getCommandByIndex(0)->_messageNum = pause;
		}

		queueOn(aniOf(game, 136, copy), queue);
		aniOf(game, 136, copy)->_shadowsOn = 0;
		offset += 210;
		pause += 3;
	}

	MessageQueue *armQueue = copyQueueFor(game._scene, 1704, true, 388, 1);

	// crash guard: the original takes the queue without a test
	if (armQueue) {
		armQueue->getCommandByIndex(0)->_messageNum = 3;
		armQueue->getCommandByIndex(1)->_x += 210;
	}

	queueOn(aniOf(game, 388, 1), armQueue);
	aniOf(game, 388, 1)->_shadowsOn = 0;
	aniOf(game, 388, 0)->_shadowsOn = 0;

	g_hill._followTimer = game.addTimedCommand(new Message(1163, 2102, 0, 0, 0, 1, 0, 0, 0), 8, 1008, true, 0);
	g_hill._birdTimer = game.addTimedCommand(new Message(444, 2102, 0, 0, 0, 1, 0, 0, 0), 100, 1008, false, 0);
	g_hill._birdTimer->startAt(-1);

	SoundList *list = game._sound.list(game._scene->_sceneId);

	if (list)
		game._sound._music = list->byId(1712);

	game._ambientCount = 11;
	game._ambientList = kAmbient;
	g_hill._inputEnabled = 0;
	game._scrollLimits.init(game._scene, true, false);
	g_hill._killCount = 0;
	g_hill._queueStarted = false;
	g_hill._standing = false;
	g_hill._waveState = 0;
	g_hill._monkeyStarted[1] = false;
	g_hill._monkeyStarted[0] = false;
	g_hill._endStarted = false;
	g_hill._pictureStopped = false;
}

} // End of anonymous namespace

void registerScene1673(Game &game) {
	game.registerStage(kStageHill, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
