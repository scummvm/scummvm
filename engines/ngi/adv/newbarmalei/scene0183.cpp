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
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kStage = 6,
	kRopeCount = 3,
	kRows = 7,
	kRowWidth = 5
};

// the stones of a row and the x where they fall (dword_4E07E8, dword_4E0878)
const int kStoneIds[kRows][kRowWidth] = {
	{ 7002, 196, 7002, 196, 0 },
	{ 196, 7002, 7001, 7002, 0 },
	{ 7004, 7006, 7002, 7006, 0 },
	{ 7006, 7003, 7006, 7003, 0 },
	{ 196, 7001, 7002, 7002, 7001 },
	{ 7001, 7004, 7001, 7003, 7004 },
	{ 7006, 7004, 196, 7006, 7004 }
};
const int kStoneX[kRows][kRowWidth] = {
	{ 420, 620, 420, 550, 0 },
	{ 620, 420, 620, 560, 0 },
	{ 420, 620, 420, 560, 0 },
	{ 620, 420, 620, 565, 0 },
	{ 420, 620, 610, 420, 575 },
	{ 620, 420, 610, 420, 550 },
	{ 420, 620, 610, 420, 550 }
};

// how far a stone pushes the robber (dword_4E0790) and the boy (dword_4E07B0) down, by the counter
const int kRobberPush[7] = { 0, 5, 10, 15, 20, 25, 80 };
const int kBoyPush[7] = { 0, 1, 2, 4, 6, 8, 10 };
// dy (4CE648): the shake of the view after the robber has fallen
const int kShake[9] = { 8, -16, 14, -11, 9, -8, 7, -6, 0 };
// dbl_4E07C8: the progress of a step by the difficulty
const double kProgressStep[4] = { 0.0, 1.0, 0.75, 0.5 };

struct State {
	// dword_4E7998: the pieces of the rope
	AniObject *_ropes[kRopeCount];
	int _ropeCount;
	// dword_4E7994
	TimedCommand *_timer;
	// dword_4E79B8: the stone that is falling
	AniObject *_stone;
	// dword_4E79BC: the robber has fallen
	int _fallen;
	// dword_4E79C4, dword_4E79CC: the counters of the push of the robber and of the boy
	int _robberPush;
	int _boyPush;
	// dword_4E79D0: the next stone of the row, dword_4E79D4: the pause
	int _stoneIndex;
	int _pause;
	// dword_4E79E0, 4E79E4, 4E79E8: the climb has started, it is won, the last stone has been thrown
	int _started;
	int _won;
	int _lastStone;
	// s183_row, s183_progress
	int _row;
	double _progress;
	// dword_4E0788: the boy can be hit, dword_4E078C: the robber can act
	int _inputEnabled;
	int _robberReady;
	// dword_4E0904: the step of the shake, -1 while the robber falls
	int _shake;
};

State s = {};

AniObject *robberOf(Scene *scene) {
	return scene->aniById(185, 0);
}

// a stone falls from above the view at x
void dropStone(Scene *scene, AniObject *stone, int id, int x) {
	MessageQueue *queue = copyQueue(scene, 199, 1);

	// crash guard: the original changes the commands of a queue that it may not have made
	if (!queue)
		return;

	queue->getCommandByIndex(0)->_y = g_ngi->_sceneRect.top - 50;
	queue->getCommandByIndex(0)->_x = x;
	Ani::setQueueObject(queue, id, 0);
	Ani::queueMessageQueue(stone, queue);
}

// the falling stone has hit the object and breaks
void stoneHits(AniObject *victim) {
	Ani::queueMessageQueue(s._stone, nullptr);
	Ani::startAnim(s._stone, 127, 0);
	s._stone = nullptr;
	s._inputEnabled = 0;
	Ani::moveToStaticWait(victim, 187);
	Ani::startAnim(victim, 188, 0);
	s._inputEnabled = 1;
}

// Scene0183_restart (41EE70)
void restart(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	MessageQueue *queue = game._startQueue ? new MessageQueue(game._startQueue, 0, 0) : nullptr;

	// crash guard: the original runs the queue without a test
	if (queue)
		queue->next();

	scene->update(1);
	scene->update(1);

	hero->setPos(hero->pivotX(), hero->pivotY() + 400);
	Ani::startAnimEx(hero, 186, 0);

	AniObject *robber = robberOf(scene);

	robber->setPos(robber->pivotX(), robber->pivotY() + 480);
	Ani::startAnimEx(robber, 186, 0);

	AniObject *first = nullptr;

	for (int i = 0; i < s._ropeCount; i++) {
		AniObject *rope = s._ropes[i];

		if (rope->_copyId) {
			// crash guard: the original takes the place of the first piece without a test
			if (first)
				Ani::setStaticsAt(rope, first->pivotX(), first->pivotY() - 480 * rope->_copyId, 866, 0);

			Ani::update(rope);
			Ani::startAnimEx(rope, 866, 0);

			if (first)
				rope->_z = first->_z;
		} else {
			first = rope;
			Ani::startAnimEx(rope, 866, 0);
		}
	}

	s._fallen = 0;
	s._robberReady = 1;
	s._inputEnabled = 1;
	s._shake = -1;
	s._stoneIndex = 0;
	s._pause = 0;
	s._progress = 0.0;
	s._started = 0;
	s._won = 0;
	s._lastStone = 0;
	s._row = randomNumber() % kRows;

	static const int copies[6] = { 196, 7002, 7001, 7003, 7006, 7004 };

	for (int i = 0; i < 6; i++) {
		AniObject *ani = scene->aniById(copies[i], 0);

		// crash guard: the original takes the id of an object that it may not have
		if (ani && !scene->aniById(ani->_id, 1))
			scene->enterAni(new AniObject(ani), true);
	}
}

// the step of the scene with the view and the objects (1008)
void step(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;

	game.clearTempList();

	AniObject *robber = robberOf(scene);

	if (s._fallen) {
		if (s._shake == -1) {
			if (robber->pivotY() - robber->getSomeXY().y > view.bottom) {
				g_system->delayMillis(0x514);
				game.post(new Message(0, 2222, 0, 0, 0, 1, 0, 0, 0));
				g_system->delayMillis(0x6A4);
				s._shake = 0;

				return;
			}

			robber->setPos(robber->pivotX(), robber->pivotY() + 12 * g_ngi->_scrollSpeed);

			return;
		}

		if (s._shake == 8) {
			g_system->delayMillis(1000);

			if (!game.playMovie("obr5", false, true, true))
				restart(game);
		} else {
			view.translate(0, kShake[s._shake]);
			s._shake++;
		}

		return;
	}

	const bool running = s._started && !s._won;

	if (running) {
		scene->_x = 0;
		scene->_y = -20;
	}

	if (!s._started && !s._won && hero->pivotY() < view.top + 175)
		s._started = 1;

	if (s._started && !s._won) {
		int dy = -g_ngi->_scrollSpeed;

		if (hero->pivotY() >= view.top + 175) {
			dy = g_ngi->_scrollSpeed;

			if (robber->pivotY() <= view.top + 475)
				dy = 0;
		}

		if (dy)
			view.translate(0, dy);
	}

	if (s._stone) {
		if (Ani::pixelOverlap(s._stone, hero)) {
			stoneHits(hero);
			s._boyPush = 6;
		} else if (Ani::pixelOverlap(s._stone, robber)) {
			stoneHits(robber);
			s._robberPush = 6;
		} else {
			const int gap = robber->pivotY() - s._stone->pivotY();

			if (gap < 170 && gap > 0 && s._pause == 2 && randomNumber() % 3 == 2 && !s._won) {
				s._inputEnabled = 0;
				Ani::moveToStaticWait(robber, 187);
				queueCopy(scene, robber, 201);
				s._inputEnabled = 1;
			}
		}
	} else if (s._robberReady) {
		if (robber->pivotY() - hero->pivotY() < 190) {
			const int id = robber->currMovement() ? robber->currMovement()->_id : 0;

			if (id == 186 || id == 191) {
				s._inputEnabled = 0;
				Ani::moveToStaticWait(robber, 187);
				queueCopy(scene, robber, 202);
				s._robberReady = 0;
			}
		}
	}

	if (s._robberPush) {
		robber->setPos(robber->pivotX(), robber->pivotY() + kRobberPush[s._robberPush]);
		s._robberPush--;
	}

	if (s._boyPush) {
		hero->setPos(hero->pivotX(), hero->pivotY() + kBoyPush[s._boyPush]);
		s._boyPush--;
		s._progress -= 2 * game._difficulty;

		if (robber->pivotY() > view.bottom + 75 && s._boyPush == 5)
			robber->setPos(robber->pivotX(), view.bottom);
	}

	for (int i = 0; i < s._ropeCount; i++) {
		AniObject *rope = s._ropes[i];
		const int y = static_cast<int>(scene->_y);

		if (y > 0) {
			if (rope->pivotY() < view.top - 400)
				rope->setPos(rope->pivotX(), rope->pivotY() + 1440);
		} else if (y < 0) {
			if (rope->pivotY() > view.bottom + 400)
				rope->setPos(rope->pivotX(), rope->pivotY() - 1440);
		}
	}

	if (s._started && !s._won)
		s._progress += kProgressStep[game._difficulty];

	game._statusBar->setMarker(static_cast<int>(s._progress + 400.0), 0);

	if (s._progress + 400.0 > 745.0)
		s._won = 1;

	if (s._won && hero->pivotY() < view.top - 70) {
		// crash guard: the original sets the phase of a movement that it does not test
		if (Movement *movement = robber->getMovement(186)) {
			if (Phase *phase = movement->getPhase(1))
				phase->_delay = 1;
		}

		if (robber->pivotY() < view.bottom - 250 && !s._lastStone) {
			s._lastStone = 1;

			AniObject *stone = scene->aniById(7006, 0);

			dropStone(scene, stone, 7006, view.left + 560);
			s._stone = stone;
		}
	}
}

// the end of a movement of the boy or of the robber (1012)
void movementEnd(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId;
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent < 184)
		return;

	if (parent > 185) {
		if (parent == 196 && (message->_z == 23 || message->_z == 127))
			s._stone = nullptr;

		return;
	}

	switch (message->_z) {
	case 188:
	case 191:
		if (!s._inputEnabled || s._lastStone) {
			if (s._inputEnabled && s._lastStone) {
				g_system->delayMillis(3);

				if (!game.playMovie("obr6", false, true, true))
					game.sceneEnd();
			}
		} else if (ani) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnimEx(ani, 186, 0);
		}

		break;

	case 192:
		queueCopy(scene, game._hero, 203);

		break;

	case 194:
		s._fallen = 1;
		scene->_y = 0;

		break;

	default:
		break;
	}
}

// a stone of the row falls (2102)
void stoneTimer(Game &game, Message *message) {
	if (!s._started || s._won)
		return;

	if (s._pause > 0) {
		s._pause--;

		return;
	}

	Scene *scene = game._scene;

	if (message->_parentId != 196 || !s._robberReady)
		return;

	const int id = kStoneIds[s._row][s._stoneIndex];
	AniObject *stone = scene->aniById(id, 0);

	// crash guard: the original sends the queue to a stone that the scene may not have
	if (!stone)
		return;

	dropStone(scene, stone, id, kStoneX[s._row][s._stoneIndex] + g_ngi->_sceneRect.left);
	s._stoneIndex++;

	if ((s._stoneIndex == 4 && s._row < 4) || (s._stoneIndex == 5 && s._row >= 4)) {
		s._stone = stone;
		s._pause = 2;
		s._stoneIndex = 0;
	}
}

// Scene0183_handleMessage (41DD50)
void handleMessage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	switch (message->_cmd) {
	case 284:
		if (message->_parentId == 185) {
			Ani::queueMessageQueue(hero, nullptr);
			Ani::hide(hero);
		}

		break;

	case 1001:
		game.post(new Message(184, 2103, 0, 0, 0, 1, 0, 0, 0));

		break;

	case 1008:
		step(game);

		break;

	case 1012:
		movementEnd(game, message);

		break;

	case 2000:
		if (message->_parentId == 0) {
			if ((hero->_flags & 1) && hero->currMovement() && hero->currMovement()->_id == 186 && s._robberReady) {
				Ani::moveToStaticWait(hero, 187);
				queueCopy(scene, hero, 200);
			}
		} else if (message->_parentId == 184) {
			AniObject *robber = robberOf(scene);

			if (!(robber->_flags & 1) && robber->currStatics() && robber->currStatics()->_id == 195)
				Ani::startAnim(robber, 194, 0);
		}

		break;

	case 2021:
		if (message->_param) {
			// crash guard: the original lists the object without a test
			if (AniObject *ani = scene->aniById(message->_parentId, message->_param))
				game._tempAnis.push_back(ani);
		}

		break;

	case 2102:
		stoneTimer(game, message);

		break;

	case 2103:
		if (message->_parentId == 184)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		break;

	default:
		break;
	}
}

// Scene0183_init (41F3E0)
void init(Game &game) {
	Scene *scene = game._scene;

	game._hero = scene->aniById(184, 0);
	game._handler = handleMessage;
	game._startQueue = copyQueue(scene, 198);

	AniObject *rope = scene->aniById(954, 0);

	s._ropeCount = 0;
	s._ropes[s._ropeCount++] = rope;

	for (int i = 1; i < kRopeCount; i++) {
		AniObject *piece = scene->aniById(954, i);

		if (!piece) {
			piece = new AniObject(rope);
			scene->enterAni(piece, true);
		}

		s._ropes[s._ropeCount++] = piece;
	}

	restart(game);

	s._timer = game.addTimedCommand(new Message(196, 2102, 0, 0, 0, 1, 0, 0, 0), 8, 1008, false, 0);
	s._timer->startAt(-1);

	g_ngi->_scrollSpeed = 3;

	// GameObject_setFlags (468630), GameObject_setFlags2 (468670) of the background
	PictureObject *background = scene->_pictureObjects[0];

	background->_flags = (background->_flags & ~2) | 4;
	background->_flags |= 8 | 0x10;

	game._statusBar->setup(1030, 6, 100, 1821, 1029, 1023, 0, 0, 0);

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, game.sceneById(9), 1500);

	// crash guard: the original sets the phase of a movement that it does not test
	if (Movement *movement = robberOf(scene)->getMovement(186)) {
		if (Phase *phase = movement->getPhase(1))
			phase->_delay = 5;
	}

	game.showCursor(false);
}

} // End of anonymous namespace

void registerScene0183(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
