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
#include "ngi/adv/newbarmalei/borrow.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0702.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/sound.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kGlobalScene = 429,
	kRobberScene = 135,
	kMusicScene = 9
};

// word_4CE2C8, word_4CE2D0, dword_4CE2E0 as words: the monkeys of the stage 23
const uint16 kMonkeyMovements23[3] = { 460, 122, 122 };
const uint16 kThrowAnis23[8] = { 1776, 1777, 1775, 2391, 2388, 2387, 2389, 2399 };
const uint16 kThrowMovements23[8] = { 210, 230, 2412, 210, 210, 210, 639, 210 };
// dword_4E7330 .. dword_4E7344
const Common::Point kMonkeyPlaces23[3] = { Common::Point(983, 52), Common::Point(1067, 60), Common::Point(1140, 48) };

// dword_4E7348, dword_4E7308, dword_4E7328
int s_throwState23 = 0;
int s_throwCount23[8] = {};
TimedCommand *s_throwTimer23 = nullptr;

// the music of a scene list, as the scenes set it up
void startMusic(Game &game, Sound *music, int volume) {
	game._sound._music = music;

	if (!music)
		return;

	music->load();

	if (music->buffer())
		music->buffer()->setVolume(volume);

	if (game._sound._musicVolume > game._sound._minVolume)
		music->play(1);
}

void releaseMusic(Game &game) {
	Sound *music = game._sound._music;

	if (music && music->buffer())
		music->release();
}

// scene_findWordInTable (406AA0)
int findThrowAni23(int id) {
	int result = 0;

	for (; result < 8; result++) {
		if (kThrowAnis23[result] == id)
			break;
	}

	return result;
}

// Scene0568_handleMessage_stage23 (406AD0)
void handlerStage23(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;
	const int kind = message->_cmd;
	const int parentId = static_cast<uint16>(message->_parentId);

	if (kind <= 1001) {
		if (kind == 130)
			game.sceneEnd();
	} else if (kind > 2000) {
		switch (kind) {
		case 2004: {
			SoundList *list = game._sound.list(scene->_sceneId);

			if (list) {
				Sound *sound = list->byId(parentId);

				if (sound)
					sound->play(1);
			}
			break;
		}

		case 2100:
			s_throwState23 = message->_z;
			scene->aniById(2389, 0)->_shadowsOn = 1;
			scene->aniById(2388, 0)->_shadowsOn = 1;
			scene->aniById(2391, 0)->_shadowsOn = 1;
			break;

		case 2102:
			scene->aniById(parentId, message->_param);

			if (parentId == 1776 && s_throwState23) {
				const int index = randomNumber() % 8;
				AniObject *ani = scene->aniById(kThrowAnis23[index], 0);

				if (!(ani->_flags & 1)) {
					Ani::startAnim(ani, kThrowMovements23[index], 0);
					s_throwCount23[index] = 0;
				}
			}
			break;

		default:
			break;
		}
	} else if (kind == 2000) {
		if (message->_z == 1) {
			SoundList *list = game._sound.list(scene->_sceneId);

			if (list) {
				releaseMusic(game);
				startMusic(game, list->byId(1894), game._sound._musicVolume);
			}
		} else if (message->_z == 3) {
			releaseMusic(game);
		}
	} else if (kind == 1011) {
		scene->aniById(parentId, message->_param);

		if (parentId == 136 && message->_z == 460) {
			for (int i = 1; i < 3; i++) {
				MessageQueue *queue = copyQueue(scene, 2413, 1);
				AniObject *ani = scene->aniById(136, i);

				if (queue) {
					Ani::setQueueObject(queue, 136, i);
					Ani::queueMessageQueue(ani, queue);
				}
			}
		}
	} else if (kind == 1012) {
		AniObject *ani = scene->aniById(parentId, message->_param);

		if ((parentId >= 1775 && parentId <= 1777) || (parentId >= 2387 && parentId <= 2391) || parentId == 2399) {
			if (findThrowAni23(parentId) == 0 && randomNumber() % 2) {
				Ani::startAnim(ani, 210, 0);
				s_throwCount23[0]++;
			}
		}
	}
}

// Scene0568_init_stage23 (407090)
void initStage23(Game &game) {
	Scene *scene = game._scene;

	game._hero = scene->aniById(586, 0);
	game._handler = handlerStage23;

	if (!scene->aniById(560, 0))
		scene->enterAni(game.sceneById(kGlobalScene)->aniById(560, 0), true);

	AniObject *monkey = scene->aniById(136, 0);

	if (!monkey) {
		monkey = game.sceneById(kRobberScene)->aniById(136, 0);
		scene->enterAni(monkey, true);
	}

	Ani::setStaticsAt(monkey, kMonkeyPlaces23[0].x, kMonkeyPlaces23[0].y, kMonkeyMovements23[0], 0);
	monkey->_shadowsOn = 0;

	for (int i = 1; i < 3; i++) {
		AniObject *copy = scene->aniById(136, i);

		if (!copy) {
			copy = new AniObject(monkey);
			scene->enterAni(copy, true);
		}

		Ani::setStaticsAt(copy, kMonkeyPlaces23[i].x, kMonkeyPlaces23[i].y, kMonkeyMovements23[i], 0);
		copy->_shadowsOn = 0;
	}

	game._startQueue = copyQueue(scene, 2396, 0);

	if (game._startQueue) {
		MessageQueue *queue = new MessageQueue(game._startQueue, 0, 0);

		queue->next();
	}

	scene->update(0);
	scene->update(0);

	scene->aniById(2416, 0)->_shadowsOn = 0;
	scene->aniById(2389, 0)->_shadowsOn = 0;
	scene->aniById(2388, 0)->_shadowsOn = 0;
	scene->aniById(2391, 0)->_shadowsOn = 0;

	s_throwTimer23 = game.addTimedCommand(new Message(1776, 2102, 0, 0, 0, 1, 0, 0, 0), 3, 1008, false, 0);
	s_throwTimer23->startAt(-1);

	game._status = nullptr;

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, game.sceneById(kMusicScene), 1500);
}

} // End of anonymous namespace

void registerScene0568(Game &game) {
	game.registerStage(23, initStage23);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
