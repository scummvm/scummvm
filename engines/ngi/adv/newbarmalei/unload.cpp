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
#include "ngi/adv/newbarmalei/quiz.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// word_4CEDC0: the sound of the music of a step, 0 for none
const int kStepMusicSound[Game::kTable] = {
	1500, 1498, 1492, 1497, 1712, 1499, 0, 1507, 1498, 2111, 2111, 2111,
	1712, 2111, 2111, 2111, 2111, 1492, 1500, 1500, 1712, 1500, 0, 0
};

// the animations of the library scene and of the others that scenes borrow from
const int kLibraryScene = 429;
const int kParrotId = 560;

// the animation leaves the scene and starts over
void dropAni(Scene *scene, int id, int copy = 0) {
	AniObject *ani = scene->aniById(id, copy);

	if (!ani)
		return;

	scene->removeAni(ani);
	Ani::reset(ani);
	ani->_initialCounter = 0;
}

// the animation leaves the scene
void leaveAni(Scene *scene, int id, int copy = 0) {
	AniObject *ani = scene->aniById(id, copy);

	if (ani)
		scene->removeAni(ani);
}

// the copy of the animation leaves the scene and goes
void deleteCopy(Scene *scene, int id, int copy) {
	AniObject *ani = scene->aniById(id, copy);

	if (!ani)
		return;

	scene->removeAni(ani);
	delete ani;
}

Statics *staticsOf(AniObject *ani, int id) {
	return ani ? ani->getStatic(id) : nullptr;
}

// the movement leaves the object; the statics at its ends are those of the source again
void giveBack(AniObject *owner, int movementId, AniObject *source, bool ends = true) {
	Movement *movement = owner->getMovement(movementId);

	if (!movement)
		return;

	if (ends) {
		if (movement->_nextStatic)
			movement->_nextStatic = staticsOf(source, static_cast<uint16>(movement->_nextStatic->_id));

		if (movement->_prevStatic)
			movement->_prevStatic = staticsOf(source, static_cast<uint16>(movement->_prevStatic->_id));
	}

	Ani::removeMovement(owner, movement);
}

// the movement leaves the object, with the given statics at its ends (null keeps the end)
void giveBackAs(AniObject *owner, int movementId, Statics *prev, Statics *next) {
	Movement *movement = owner->getMovement(movementId);

	if (!movement)
		return;

	if (prev)
		movement->_prevStatic = prev;

	if (next)
		movement->_nextStatic = next;

	Ani::removeMovement(owner, movement);
}

void giveBackStatics(AniObject *owner, int staticsId) {
	Statics *statics = owner->getStatic(staticsId);

	if (statics)
		Ani::removeStatics(owner, statics);
}

}

// the global list forgets its queues: a queue may share the commands of a scene that is gone
void Game::dropQueues() {
	delete _startQueue;
	_startQueue = nullptr;

	// crash guard: the queues are not deleted, their commands may be freed with the scene already
	g_ngi->_globalMessageQueueList->Common::Array<MessageQueue *>::clear();
}

// Stage_unloadScene (45C130): what the scene took from the library goes back, then the scenes go
void Game::unloadScene() {
	dropMenu();

	if (!_scene)
		return;

	loadFadeTables(Common::String(), true);

	delete _startQueue;
	_startQueue = nullptr;

	// the font of the texts
	_font.clear();
	_flock.clear();
	_parrot.release();
	_parrot.setAltPose(0);

	AniObject *parrot = _scene->aniById(kParrotId, 0);

	if (parrot)
		parrot->_shadowsOn = 1;

	if (_quiz)
		_quiz->cancel();

	if (_statusBar)
		_statusBar->clear();

	const int step = CLIP(_step, 0, kTable - 1);

	if (_sound._music && _sound._music->id() != kStepMusicSound[step] && (_step != 16 || _prevStep != 17)) {
		_sound._music->release();
		_sound._music = nullptr;
	}

	if (_music2) {
		if (_music2->buffer())
			_music2->release();

		_music2 = nullptr;
	}

	// the timed commands go, the one of the idle time stays
	for (uint i = 0; i < _timedCommands.size();) {
		TimedCommand *command = _timedCommands[i];

		if (command == _idleTimer) {
			i++;
			continue;
		}

		delete command->_message;
		delete command;
		_timedCommands.remove_at(i);
	}

	g_ngi->_globalMessageQueueList->_deleteParent = true;
	_scene->reset();
	g_ngi->_globalMessageQueueList->compact();
	g_ngi->_globalMessageQueueList->_deleteParent = false;

	_borrow.restoreHero();
	_borrow.restoreObject();

	if (_status)
		_status->reset();

	_sound._lists.clear();
	_sound._heroLists[1] = nullptr;

	cleanScene();
	unloadUnused();
}

// the part of Stage_unloadScene that depends on the scene
void Game::cleanScene() {
	Scene *scene = _scene;
	const int id = _scene->_sceneId;
	Scene *library = sceneById(kLibraryScene);
	AniObject *libraryHero = library ? library->aniById(593, 0) : nullptr;

	switch (id) {
	case 83:
		for (int copy = 0; copy < 15; copy++)
			leaveAni(scene, 59, copy);

		dropAni(scene, 22);
		dropAni(scene, 101);
		// fall through
	case 9:
		if (_step && _engineSound && _engineSound->buffer()) {
			_engineSound->buffer()->stop();
			_engineSound = nullptr;
		}

		break;

	case 106:
		dropAni(scene, 430);
		dropAni(scene, 560);
		dropAni(scene, 593);
		dropAni(scene, 1163);
		break;

	case 441:
		dropAni(scene, 825);
		// fall through
	case 135:
		dropAni(scene, 1536);
		dropAni(scene, 282);
		dropAni(scene, 1164);
		dropAni(scene, 560);
		dropAni(scene, 1163);
		dropAni(scene, 593);
		break;

	case 159:
		dropAni(scene, 560);
		dropAni(scene, 1671);
		dropAni(scene, 593);
		dropAni(scene, 1163);
		dropAni(scene, 1164);
		break;

	case 208: {
		AniObject *ani = scene->aniById(249, 0);

		if (ani) {
			giveBackAs(ani, 257, staticsOf(libraryHero, 16461), staticsOf(libraryHero, 16635));
			giveBackAs(ani, 250, staticsOf(libraryHero, 77), staticsOf(libraryHero, 251));
			giveBackAs(ani, 623, staticsOf(libraryHero, 77), staticsOf(libraryHero, 77));
			giveBackAs(ani, 233, nullptr, nullptr);
			giveBackAs(ani, 213, staticsOf(libraryHero, 278), staticsOf(libraryHero, 278));
			giveBackAs(ani, 579, staticsOf(libraryHero, 278), staticsOf(libraryHero, 278));
			giveBackAs(ani, 576, nullptr, staticsOf(libraryHero, 278));
			giveBackAs(ani, 575, staticsOf(libraryHero, 278), nullptr);
			giveBackStatics(ani, 234);
		}

		leaveAni(scene, 560);
		leaveAni(scene, 1537);
		dropAni(scene, 282);
		break;
	}

	case 470: {
		stopSound2709();

		Scene *tower = sceneById(933);
		AniObject *source = tower ? tower->aniById(932, 0) : nullptr;

		if (_hero) {
			giveBackAs(_hero, 693, staticsOf(source, 17), staticsOf(source, 16401));
			giveBackAs(_hero, 799, staticsOf(source, 16401), staticsOf(source, 17));
			giveBackAs(_hero, 950, staticsOf(source, 17), nullptr);
			giveBackAs(_hero, 946, nullptr, nullptr);
			giveBackAs(_hero, 944, nullptr, nullptr);
			giveBackStatics(_hero, 17329);
			giveBackStatics(_hero, 945);
			scene->removeAni(_hero);
		}

		static const int kIds[18] = {
			863, 864, 865, 1892, 1941, 1942, 1943, 1944, 1945, 1946, 1947, 1948, 1949, 1950, 1951, 1952, 1953, 1954
		};

		for (int i = 0; i < 18; i++)
			leaveAni(scene, kIds[i]);

		while (_scene->_pictureObjects.size() > 1)
			_scene->_pictureObjects.pop_back();

		dropAni(scene, 2212);
		break;
	}

	case 568:
		clean568();
		break;

	case 702:
		clean702();
		break;

	case 842:
		stopSound2709();
		break;

	case 933: {
		stopSound2709();

		Scene *tunnel = sceneById(842);
		AniObject *source = tunnel ? tunnel->aniById(843, 0) : nullptr;

		if (_hero && source) {
			static const int kMovements[8] = { 873, 856, 872, 862, 854, 861, 858, 857 };

			for (int i = 0; i < 8; i++)
				giveBack(_hero, kMovements[i], source);

			giveBackStatics(_hero, 17239);
			giveBackStatics(_hero, 855);
		}

		dropAni(scene, 2083);
		dropAni(scene, 2084);
		break;
	}

	case 1673:
		dropAni(scene, 560);
		dropAni(scene, 430);
		dropAni(scene, 1163);
		dropAni(scene, 1164);
		dropAni(scene, 1678);
		dropAni(scene, 1680);
		dropAni(scene, 136);
		dropAni(scene, 388);
		dropAni(scene, 1671);
		dropAni(scene, 444);
		break;

	case 1828:
		dropAni(scene, 593);
		dropAni(scene, 430);
		dropAni(scene, 560);

		if (_prevStep == 8)
			cleanRobbers();

		break;

	case 2060:
	case 2177: {
		dropAni(scene, 4209);
		dropAni(scene, 4014);
		dropAni(scene, 593);
		dropAni(scene, 1163);

		// the hero scene of the stage 21 and 13 is the scene 702
		_scene = sceneById(702);
		unloadScene();
		_scene = sceneById(id);
		break;
	}

	default:
		break;
	}
}

// the scene of the robber monkeys (568) when the step came from 8: its animations go
void Game::cleanRobbers() {
	Scene *saved = _scene;

	_scene = sceneById(568);
	dropAni(_scene, 560);
	dropAni(_scene, 1164);
	dropAni(_scene, 1163);
	leaveAni(_scene, 388);
	leaveAni(_scene, 136);
	_scene->reset();
	_scene = saved;
}

// Stage_unloadScene (45C130), the scene 568
void Game::clean568() {
	Scene *scene = _scene;
	AniObject *ani = scene->aniById(570, 0);

	switch (_prevStep) {
	case 7:
		if (ani) {
			static const int kMovements[4] = { 1064, 1063, 313, 315 };
			static const int kStatics[4] = { 16696, 312, 17083, 699 };

			for (int i = 0; i < 4; i++)
				giveBack(ani, kMovements[i], nullptr, false);

			for (int i = 0; i < 4; i++)
				giveBackStatics(ani, kStatics[i]);
		}

		if (_hero) {
			static const int kHeroMovements[4] = { 497, 499, 488, 480 };

			for (int i = 0; i < 4; i++)
				giveBack(_hero, kHeroMovements[i], nullptr, false);
		}

		{
			SoundList *list = _sound.list(scene->_sceneId);

			static const int kSounds[3] = { 2706, 2707, 2733 };

			for (int i = 0; list && i < 3; i++) {
				Sound *sound = list->byId(kSounds[i]);

				if (sound && sound->buffer())
					sound->buffer()->stop();
			}
		}

		break;

	case 19: {
		static const int kIds[5] = { 586, 570, 1777, 1776, 1775 };

		for (int i = 0; i < 5; i++) {
			AniObject *item = scene->aniById(kIds[i], 0);

			if (item)
				item->_initialCounter = 0;
		}

		break;
	}

	default:
		break;
	}

	dropAni(scene, 593);
	dropAni(scene, 560);
	dropAni(scene, 1163);
	dropAni(scene, 1164);
	dropAni(scene, 136);
	dropAni(scene, 388);

	for (int copy = 17; copy > 0; copy--) {
		deleteCopy(scene, 388, copy);
		deleteCopy(scene, 136, copy);
	}
}

// Stage_unloadScene (45C130), the scene 702
void Game::clean702() {
	Scene *saved = _scene;
	int other = 0;

	switch (_prevStep) {
	case 8:
		cleanRobbers();
		break;

	case 9:
	case 17:
		other = 842;
		break;

	case 13:
	case 15:
		other = 470;
		break;

	case 14:
		other = 933;
		break;

	default:
		break;
	}

	if (other) {
		_scene = sceneById(other);
		unloadScene();
		_scene = sceneById(702);
	} else {
		_scene = saved;
	}

	dropAni(_scene, 560);
	dropAni(_scene, 593);
	dropAni(_scene, 136);
	dropAni(_scene, 388);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
