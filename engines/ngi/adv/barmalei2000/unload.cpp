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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

// the scene of the sounds and the animations that the scenes of the stages borrow from
const int kLibraryScene = 429;
const int kParrotId = 560;

// the animation leaves the scene, starts over and its counter is 0
void dropAni(Game &game, int id) {
	Scene *scene = game._scene;

	// the original tests the current scene before each of these, a recursive unload may clear it
	if (!scene)
		return;

	AniObject *ani = scene->aniById(id, 0);

	if (!ani)
		return;

	scene->removeAni(ani);
	Ani::reset(ani);
	ani->_initialCounter = 0;
}

Statics *staticsOf(AniObject *ani, int id) {
	return ani ? ani->getStatic(id) : nullptr;
}

// the movement leaves the object; a statics that is given replaces one end of it
void giveBackMovement(AniObject *owner, int movementId, Statics *prev, Statics *next) {
	Movement *movement = owner->getMovement(movementId);

	// crash guard: the original removes the movement without a test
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

// the animation of another scene
AniObject *aniOfScene(Game &game, int sceneId, int aniId) {
	Scene *scene = game.sceneById(sceneId);

	return scene ? scene->aniById(aniId, 0) : nullptr;
}

// LABEL_366: the scene unloads as the current scene, the lists of the stages do not apply to it
void unloadOther(Game &game, int sceneId) {
	game._scene = game.sceneById(sceneId);
	game.unloadScene();
}

// LABEL_98: the hero gives back what it took from the animation 731 of the scene 702
void giveBackHero731(Game &game) {
	AniObject *hero = game._hero;

	// crash guard: the original takes the hero without a test
	if (!hero)
		return;

	giveBackMovement(hero, 813, staticsOf(aniOfScene(game, 702, 731), 77), nullptr);
	giveBackMovement(hero, 1000, nullptr, staticsOf(aniOfScene(game, 702, 731), 77));
	giveBackMovement(hero, 2057, nullptr, staticsOf(aniOfScene(game, 702, 731), 16461));
	giveBackStatics(hero, 17194);
	giveBackStatics(hero, 814);
	giveBackStatics(hero, 182);
}

// LABEL_178: the animations of the scene 135 that the scene 1673 has too
void dropAnis135(Game &game) {
	dropAni(game, 560);
	dropAni(game, 593);
	dropAni(game, 430);
	dropAni(game, 1163);
	dropAni(game, 1164);
	dropAni(game, 1678);
	dropAni(game, 1680);
	dropAni(game, 1671);
	dropAni(game, 444);
}

// LABEL_258 (the scene 3106): the animation 3145 gives its movements and statics up
void dropAnis3106(Game &game) {
	if (!game._scene)
		return;

	dropAni(game, 1163);
	dropAni(game, 1164);
	dropAni(game, 560);

	if (!game._scene)
		return;

	AniObject *ani = game._scene->aniById(3145, 0);

	if (!ani)
		return;

	giveBackMovement(ani, 1329, nullptr, nullptr);
	giveBackMovement(ani, 3132, nullptr, nullptr);
	giveBackMovement(ani, 1333, nullptr, nullptr);
	giveBackMovement(ani, 3131, nullptr, nullptr);
	giveBackMovement(ani, 109, nullptr, nullptr);
	giveBackMovement(ani, 76, nullptr, nullptr);
	giveBackStatics(ani, 3133);
	giveBackStatics(ani, 1191);
	giveBackStatics(ani, 111);
}

// LABEL_254 (the scene 2886 and the like)
void dropAnis2886(Game &game) {
	if (!game._scene)
		return;

	dropAni(game, 430);
	dropAnis3106(game);
}

// LABEL_250 (the scene 3290)
void dropAnis3290(Game &game) {
	if (!game._scene)
		return;

	dropAni(game, 593);
	dropAnis2886(game);
}

// the end of the scene 3404 and of the scene 3403
void dropAnis3403(Game &game) {
	if (!game._scene)
		return;

	dropAni(game, 2763);
	dropAni(game, 2764);
	dropAni(game, 184);
}

// the part of Stage_unloadScene that depends on the scene; false when another scene was unloaded
// in its place and the lists of the stages do not apply
bool dropSceneAnis(Game &game) {
	bool finish = true;
	const int prev = game._prevStage;

	switch (game._scene->_sceneId) {
	case 106:
		dropAni(game, 430);
		dropAni(game, 560);
		dropAni(game, 593);
		dropAni(game, 1163);
		break;

	case 135:
		dropAnis135(game);
		break;

	case 183:
		if (prev == 29) {
			unloadOther(game, 3290);
			finish = false;
			break;
		}

		dropAni(game, 560);
		dropAni(game, 2069);
		giveBackHero731(game);
		break;

	case 568:
		dropAni(game, 593);
		dropAni(game, 560);
		dropAni(game, 1163);
		dropAni(game, 1164);
		dropAni(game, 136);
		dropAni(game, 388);
		break;

	case 702:
		if (prev == 4 || prev == 29) {
			unloadOther(game, prev == 4 ? 842 : 3290);
			finish = false;
		}

		// LABEL_156: it goes on with whatever scene is the current one now
		dropAni(game, 560);
		dropAni(game, 593);
		dropAni(game, 136);
		dropAni(game, 388);
		break;

	case 842:
		game.stopSound2709();
		break;

	case 1673:
		dropAni(game, 136);
		dropAni(game, 388);
		dropAnis135(game);
		break;

	case 2835:
		dropAni(game, 843);
		dropAni(game, 900);
		dropAni(game, 916);
		dropAni(game, 1994);
		game.stopSound2709();
		break;

	case 2886:
	case 2887:
	case 2937:
	case 2950:
	case 2962:
	case 3104:
	case 3105:
		dropAnis2886(game);
		break;

	case 2917:
		dropAni(game, 430);
		dropAni(game, 560);
		break;

	case 3106:
		dropAnis3106(game);
		break;

	case 3180:
		giveBackHero731(game);
		break;

	case 3229:
		if (prev == 12) {
			unloadOther(game, 2962);
			finish = false;
		} else {
			dropAni(game, 430);
			dropAni(game, 560);
		}

		dropAnis3290(game);
		break;

	case 3242:
		dropAni(game, 593);
		finish = false;

		switch (prev) {
		case 3:
			unloadOther(game, 183);
			break;

		case 7:
			unloadOther(game, 2860);
			break;

		case 8:
			unloadOther(game, 3180);
			break;

		case 24:
			unloadOther(game, 106);
			break;

		case 29:
			unloadOther(game, 3290);
			break;

		default:
			finish = true;
			break;
		}

		break;

	case 3290:
		dropAnis3290(game);
		break;

	case 3330:
		dropAni(game, 593);

		if (prev == 21) {
			unloadOther(game, 3106);
			finish = false;
			break;
		}

		dropAni(game, 430);
		dropAni(game, 1163);
		dropAni(game, 1164);
		dropAni(game, 560);
		dropAni(game, 3107);
		dropAni(game, 3130);
		dropAni(game, 3119);
		break;

	case 3331:
		dropAni(game, 593);

		if (prev == 12) {
			unloadOther(game, 2962);
			finish = false;
			break;
		}

		dropAni(game, 430);
		dropAni(game, 1163);
		dropAni(game, 560);
		dropAni(game, 2938);
		dropAni(game, 2951);
		break;

	case 3403:
		dropAnis3403(game);
		break;

	case 3404: {
		dropAni(game, 1163);
		dropAni(game, 560);
		dropAni(game, 430);

		AniObject *hero = game._hero;

		// crash guard: the original takes the hero without a test
		if (hero && hero->getMovement(186)) {
			Statics *statics = staticsOf(aniOfScene(game, 183, 184), 187);

			giveBackMovement(hero, 186, statics, statics);
			giveBackMovement(hero, 2755, statics, statics);
		}

		dropAnis3403(game);
		break;
	}

	case 3418:
		dropAni(game, 430);
		dropAni(game, 560);
		dropAni(game, 2951);
		dropAni(game, 2258);
		dropAni(game, 1164);
		break;

	case 3927:
		game._scene = game.sceneById(106);
		break;

	case 3944:
		unloadOther(game, 2886);
		finish = false;
		break;

	case 4860:
		if (prev == 29) {
			unloadOther(game, 3290);
			finish = false;
		}

		break;

	default:
		break;
	}

	return finish;
}

// the scenes (or the scenes to keep) of the stages are appended while fewer than eight are there;
// true when the scene with the id is not one of them
bool appendScenes(const int *stages, int count, bool keep, int id, uint16 *out, int &outCount) {
	bool absent = true;

	for (int n = 0; n < count; n++) {
		if (outCount >= 8)
			break;

		const StageTable &table = Game::table(stages[n]);
		const uint16 *scenes = keep ? table._keep : table._scenes;
		int copied = 0;

		while (copied < StageTable::kScenes && scenes[copied]) {
			out[outCount + copied] = scenes[copied];

			if (scenes[copied] == id)
				absent = false;

			copied++;
		}

		outCount += copied;
	}

	return absent;
}

}

// Sound2709_stop (402360)
void Game::stopSound2709() {
	sceneById(842);

	SoundList *list = _sound.list(842);
	Sound *sound = list ? list->byId(2709) : nullptr;

	// crash guard: the original takes the buffer of the sound without a test
	if (sound && sound->buffer())
		sound->buffer()->stop();
}

// WatchSea_enter (456030)
void Game::enterSea() {
	_seaScene = _scene;
	dropMenu();
	_scene = sceneById(3486);
	_seaHandler = _handler;
	_seaView = g_ngi->_sceneRect;
	_handler = seaHandler;
	_seaStatus = _status;
	_status = nullptr;
	showCursor(false);
	_seaMenuAllowed = _menuAllowed;
	_menuAllowed = false;
	_stageLoaded = false;
}

// WatchSea_handleMessage (455E60)
void Game::seaHandler(Game &game, Message *message) {
	globalHandler(game, message);

	if (message->_cmd == 1001) {
		game.leaveSea();

		return;
	}

	if (message->_cmd != 1008 && message->_cmd != 2001)
		return;

	// GetCursorPos is the position of the window, the stages keep it without the bar of 40
	int x = game._mouse.x;
	int y = game._mouse.y + 40;

	if (x < 165)
		x = 165;
	else if (x > 635)
		x = 635;

	game.setCursorPos(x, y);

	const int mouseX = x;
	int pictureX = static_cast<int>((x - 400) * 4.404255319149 + 565.0);

	y -= 40;

	PictureObject *picture = game._scene->findPictureObjectById(3487, 0);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	y -= picture->getFullSize().y / 2;

	if (y < -150)
		y = -150;
	else if (y > 0)
		y = 0;

	Common::Rect &view = g_ngi->_sceneRect;

	view.left = static_cast<int>((mouseX - 165) * 3.404255319149);
	view.right = view.left + 800;

	if (pictureX > view.left - 3)
		pictureX = view.left - 3;

	picture->setPos(pictureX, y);
}

// WatchSea_leave (455CD0)
void Game::leaveSea() {
	if (!_seaScene)
		return;

	_scene = _seaScene;
	_status = _seaStatus;
	_handler = _seaHandler;
	g_ngi->_sceneRect = _seaView;

	MessageQueue *queue = nullptr;

	// crash guard: the original takes the hero and the queue without a test
	if (_hero)
		queue = copyQueueFor(sceneById(kLibraryScene), 3887, false, _hero->_id, 0);

	const int animation = randomNumber() % 3 + 8064;

	if (queue) {
		Command *command = queue->getCommandByIndex(2);

		if (command)
			command->_z = animation;

		Ani::queueMessageQueue(_hero, queue);
	}

	showCursor(true);
	_seaScene = nullptr;
	_seaStatus = nullptr;
	_stageLoaded = true;
	_menuAllowed = _seaMenuAllowed;
}

// Stage_unloadScene (43C570)
void Game::unloadScene() {
	_sound._musicVolume = _volumeSaved;
	dropMenu();

	if (!_scene)
		return;

	leaveSea();

	if (_faList) {
		removeFaAnis(*this, _faList);
		_faList = nullptr;
	}

	// word_4E0936: the picture of the item 15 in the hand is the default again
	if (_statusBar)
		_statusBar->_inventory->setHeldPicture(0, 15, 3272);

	if (_scene->_sceneId == 2917 && _prevStage == 1) {
		Scene *first = sceneById(568);

		// crash guard: the original takes the scene without a test
		if (first)
			_scene = first;
	}

	loadFadeTables(Common::String(), true);

	delete _entryQueue;
	_entryQueue = nullptr;

	_flock.clear();
	_parrot.release();
	// sub_401041 (0)
	_parrot.setAltPose(0);

	AniObject *parrot = _scene ? _scene->aniById(kParrotId, 0) : nullptr;

	if (parrot)
		parrot->_shadowsOn = 1;

	// crash guard: the original takes the status bar without a test
	if (_statusBar) {
		_statusBar->clear();
		_statusBar->_inventory->dropHeld(false);
	}

	// movieOrSoundObj: the notify object that Music_recreateNotifyEvent (42C7A0) made is released
	releaseNotifyObject();

	if (_sound._music) {
		_sound._music->release();
		_sound._music = nullptr;
	}

	if (_music2) {
		if (_music2->buffer())
			_music2->release();

		_music2 = nullptr;
	}

	if (!_sound._lists.empty()) {
		// Project_getSceneById reads a scene that is not there
		sceneById(1658);

		if (SoundList *list = _sound.list(1658))
			list->releaseAll();

		sceneById(kLibraryScene);

		// crash guard: the original takes the list without a test
		if (SoundList *list = _sound.list(kLibraryScene))
			list->releaseAll();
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
	g_ngi->_globalMessageQueueList->clear();
	g_ngi->_globalMessageQueueList->_deleteParent = false;

	_borrow.restoreHero();
	// Hero_restoreMovements (43C150)
	_borrow.restoreObject();

	if (_status)
		_status->reset();

	_sound._lists.clear();

	dropAni(*this, 4310);

	if (_scene->_sceneId != 702)
		dropAni(*this, 2018);

	dropAni(*this, 4415);
	dropAni(*this, 4416);

	if (!dropSceneAnis(*this))
		return;

	// SceneTagList_unloadUnused (46B0B0): the scenes of the stage and of the stage after its first
	// exit stay, with the scenes that every stage has
	int stages[2] = { _stage, -1 };
	int stageCount = 1;

	for (int n = 0; n < stageCount; n++) {
		for (int i = 0; i < StageTable::kExits && stageCount < 2; i++) {
			const int next = table(stages[n])._next[i];

			if (next > -1 && next != stages[0])
				stages[stageCount++] = next;
		}
	}

	const int currentId = _scene ? _scene->_sceneId : -1;
	uint16 scenes[22];
	int sceneCount = 0;
	const bool absent = appendScenes(stages, stageCount, false, currentId, scenes, sceneCount);

	scenes[sceneCount++] = 2322;
	scenes[sceneCount++] = 2316;
	scenes[sceneCount++] = 1658;
	scenes[sceneCount++] = 965;

	uint16 keep[18];
	int keepCount = 0;

	appendScenes(stages, stageCount, true, currentId, keep, keepCount);

	GameLoader *loader = g_ngi->_gameLoader.get();

	if (loader && loader->_gameProject) {
		SceneTagList *tags = loader->_gameProject->_sceneTagList.get();

		for (SceneTagList::iterator it = tags->begin(); it != tags->end(); ++it) {
			if (!it->_scene)
				continue;

			bool wanted = false;

			for (int i = 0; i < sceneCount; i++)
				wanted = wanted || scenes[i] == it->_sceneId;

			if (!wanted) {
				delete it->_scene;
				it->_scene = nullptr;
				it->_initialized = false;
				continue;
			}

			SoundList *list = _sound.list(it->_sceneId);
			bool kept = false;

			for (int i = 0; i < keepCount; i++)
				kept = kept || keep[i] == it->_sceneId;

			if (list && !kept)
				list->releaseAll();
		}
	}

	if (absent)
		_scene = nullptr;
}

} // End of namespace Barmalei2000

} // End of namespace NGI
