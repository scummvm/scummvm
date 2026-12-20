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

#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/barmalei/movie.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/halge/game.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/towertools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kOwlMusicId = 484,
	kCommonScene = 867,
	kStatusScene = 117,
	kOwlScene = 123
};

// word_4F9804, unk_4E5FB8, dword_4E5AE0 and dword_4E5EC8 of every stage; the stages 0 to 31 are the
// ones of Barmaley Returns, 32 to 55 are Halge's (the lists of the stages 32 and up are the exe's)
const StageTable kStageTables[Game::kStages] = {
	// 0
	{ { 1673, 429, 4747, 0, 0, 0, 0, 0, 0 }, { 1673, 429, 4747, 0, 0, 0, 0, 0, 0 }, { -1, 1, -1, -1, -1 }, true },
	// 1
	{ { 568, 429, 2917, 135, 183, 0, 0, 0, 0 }, { 568, 429, 183, 135, 0, 0, 0, 0, 0 }, { 0, 2, 5, -1, -1 }, true },
	// 2
	{ { 135, 429, 568, 183, 0, 0, 0, 0, 0 }, { 135, 429, 568, 183, 0, 0, 0, 0, 0 }, { 1, 3, -1, -1, -1 }, true },
	// 3
	{ { 183, 429, 702, 3242, 842, 568, 135, 0, 0 }, { 183, 429, 702, 842, 568, 135, 0, 0, 0 }, { 2, 4, -1, -1, -1 }, true },
	// 4
	{ { 842, 702, 0, 0, 0, 0, 0, 0, 0 }, { 842, 702, 0, 0, 0, 0, 0, 0, 0 }, { 3, 6, 3, 28, -1 }, true },
	// 5
	{ { 2917, 429, 0, 0, 0, 0, 0, 0, 0 }, { 2917, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, 1, -1, -1 }, true },
	// 6
	{ { 2835, 842, 429, 0, 0, 0, 0, 0, 0 }, { 2835, 842, 0, 0, 0, 0, 0, 0, 0 }, { 4, 7, 7, 6, 8 }, true },
	// 7
	{ { 2860, 2805, 429, 3242, 0, 0, 0, 0, 0 }, { 2860, 429, 0, 0, 0, 0, 0, 0, 0 }, { 6, -1, 6, -1, -1 }, true },
	// 8
	{ { 3180, 429, 702, 0, 0, 0, 0, 0, 0 }, { 3180, 429, 702, 0, 0, 0, 0, 0, 0 }, { -1, 9, -1, -1, 6 }, true },
	// 9
	{ { 3229, 429, 0, 0, 0, 0, 0, 0, 0 }, { 3229, 429, 0, 0, 0, 0, 0, 0, 0 }, { 8, 12, -1, -1, -1 }, true },
	// 10
	{ { 4747, 0, 0, 0, 0, 0, 0, 0, 0 }, { 4747, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, 0, -1, -1, -1 }, true },
	// 11
	{ { 3403, 429, 183, 4747, 3330, 0, 0, 0, 0 }, { 3403, 429, 3331, 4747, 0, 0, 0, 0, 0 }, { -1, 17, -1, -1, -1 }, true },
	// 12
	{ { 2962, 429, 3331, 2950, 2937, 3229, 4747, 0, 0 }, { 2962, 429, 3229, 4747, 3331, 0, 0, 0, 0 }, { 9, 13, 15, -1, -1 }, true },
	// 13
	{ { 3331, 429, 2950, 2937, 4747, 0, 0, 0, 0 }, { 3331, 429, 4747, 0, 0, 0, 0, 0, 0 }, { 12, 14, 16, 17, -1 }, true },
	// 14
	{ { 2950, 429, 3331, 4747, 0, 0, 0, 0, 0 }, { 2950, 429, 4747, 3331, 0, 0, 0, 0, 0 }, { 13, -1, -1, -1, -1 }, true },
	// 15
	{ { 3418, 429, 2950, 4747, 0, 0, 0, 0, 0 }, { 3418, 429, 4747, 0, 0, 0, 0, 0, 0 }, { -1, 21, 12, -1, -1 }, true },
	// 16
	{ { 2937, 429, 3331, 4747, 0, 0, 0, 0, 0 }, { 2937, 429, 4747, 3331, 0, 0, 0, 0, 0 }, { -1, -1, 13, -1, -1 }, true },
	// 17
	{ { 3404, 429, 183, 3331, 4747, 3330, 0, 0, 0 }, { 3404, 429, 4747, 3331, 3330, 0, 0, 0, 0 }, { -1, 18, 11, 13, -1 }, true },
	// 18
	{ { 3330, 429, 3105, 3104, 4747, 0, 0, 0, 0 }, { 3330, 429, 4747, 0, 0, 0, 0, 0, 0 }, { 17, 20, 21, 19, -1 }, true },
	// 19
	{ { 3104, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 3104, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { -1, -1, -1, 18, -1 }, true },
	// 20
	{ { 3105, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 3105, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 18, -1, -1, -1, -1 }, true },
	// 21
	{ { 3106, 429, 3105, 3330, 4747, 0, 0, 0, 0 }, { 3106, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 15, 22, 18, -1, -1 }, true },
	// 22
	{ { 106, 3927, 429, 0, 0, 0, 0, 0, 0 }, { 106, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, 23, -1, 22, -1 }, true },
	// 23
	{ { 2805, 0, 0, 0, 0, 0, 0, 0, 0 }, { 2805, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, 25, 26, -1 }, true },
	// 24
	{ { 106, 3242, 429, 0, 0, 0, 0, 0, 0 }, { 106, 3242, 429, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, 3 }, true },
	// 25
	{ { 2887, 429, 0, 0, 0, 0, 0, 0, 0 }, { 2887, 429, 0, 0, 0, 0, 0, 0, 0 }, { 23, -1, -1, -1, -1 }, true },
	// 26
	{ { 2886, 429, 3106, 183, 0, 0, 0, 0, 0 }, { 2886, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, 24, 23, -1, -1 }, true },
	// 27
	{ { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 28
	{ { 3242, 429, 0, 0, 0, 0, 0, 0, 0 }, { 3242, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, 29, 29, 29, -1 }, true },
	// 29
	{ { 3290, 429, 702, 183, 3242, 0, 0, 0, 0 }, { 3290, 429, 3242, 702, 0, 0, 0, 0, 0 }, { 28, -1, -1, -1, -1 }, true },
	// 30
	{ { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 31
	{ { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 32
	{ { 266, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 33
	{ { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 34
	{ { 46, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 35
	{ { 1, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 36
	{ { 108, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 37
	{ { 164, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 38
	{ { 381, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 39
	{ { 55, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 40
	{ { 179, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 41
	{ { 202, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 42
	{ { 286, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 43
	{ { 337, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 44
	{ { 427, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 45
	{ { 529, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 46
	{ { 326, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 47
	{ { 565, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 48
	{ { 345, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 49
	{ { 659, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 50
	{ { 699, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 1, 1, 1, 1 }, true },
	// 51
	{ { 700, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 1, 1, 1, 1 }, true },
	// 52
	{ { 701, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 1, 1, 1, 1 }, true },
	// 53
	{ { 702, 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 1, 0 }, { 1, 1, 1, 1, 1 }, false },
	// 54
	{ { 809, 0, 0, 0, 0, 0, 0, 0, 0 }, { 65535, 65535, 0, 0, 0, 0, 29568, 78, 25496 }, { 1, 1, 1, 1, 1 }, true },
	// 55
	{ { 123, 0, 0, 0, 0, 0, 0, 0, 0 }, { 78, 273, 0, 0, 0, 57664, 0, 57664, 0 }, { 1, 1, 1, 1, 1 }, true }
};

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

const StageTable &Game::table(int stage) {
	return kStageTables[(stage >= 0 && stage < kStages) ? stage : 0];
}

void Game::registerStage(int stage, StageCode code) {
	if (stage < 0 || stage >= kStages)
		return;

	_stageInits[stage] = code;
}

const StageTable &Game::stageTable(int stage) const {
	return table(stage);
}

// the scene of the stage (Stage_loadSceneThread 409290)
void Game::selectScene() {
	if (_stage >= kFirstStage && _stage < kStages)
		_scene = sceneById(_sceneOfStage);
	else
		warning("STUB/untested: the stage %d is a scene of Barmaley Returns", _stage);
}

// Scene_initStaticANIObjects (490600)
void Game::initStaticScene() {
	_scene->initStaticAnis();
}

// the code of the stage (Stage_loadSceneThread 409290)
void Game::runStageInit() {
	if (_stageInits[_stage])
		_stageInits[_stage](*this);
	else
		warning("STUB/untested: stage %d has no code (scene %d)", _stage, _sceneOfStage);
}

// Stage_advance (40AFA0)
void Game::changeStage(int stage, int next) {
	const int requested = _loadScreenOverride;

	if (requested) {
		_loadScreen = requested != 1;
		_loadScreenOverride = 0;
	} else {
		_loadScreen = table(_stage)._loadScreen;
	}

	_prevStage = _stage;
	_handler = globalHandler;
	_stage = (stage <= -1) ? next : stage;
}

// Stage_change (409830): the music volume follows the setting of the owl
void Game::stageEntered() {
	_sound._musicVolume = _sound._minVolume + 7 * (_volumeSetting - _sound._minVolume) / 10;

	if (_sound._music && _sound._music->buffer())
		_sound._music->buffer()->setVolume(_sound._musicVolume);

	_sound.resetAllVolumes();
}

// the sounds of the scene and of the scenes that share theirs (Stage_loadSceneThread 409290)
void Game::buildSoundStack() {
	const int sceneId = _scene->_sceneId;
	SoundList *own = _sound.list(sceneId);

	_sound._lists.clear();

	if (own)
		_sound._lists.push_back(own);

	// the way tower 1 and the tower 1 add the sounds that every scene has
	if (sceneId == 46 || sceneId == 202) {
		sceneById(kCommonScene);
		_sound._lists.push_back(_sound.list(kCommonScene));
	} else if (sceneId == kOwlScene) {
		// the music of the owl is the sound 484 of its list
		_sound._music = own ? own->byId(kOwlMusicId) : nullptr;
	}
}

// Stage_unload (40AB60): what the scene holds goes back, the scenes the next stages do not need go
void Game::unloadScene() {
	_sound._musicVolume = _volumeSaved;

	if (!_scene)
		return;

	// Stage_unload (40AB60) also sets word_4F94B0 = 3272 and calls Fa_removeAnisFromScene: not done
	delete _entryQueue;
	_entryQueue = nullptr;

	if (_statusBar) {
		_statusBar->clear();
		_statusBar->_inventory->dropHeld(false);
	}

	if (_sound._music) {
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
	g_ngi->_globalMessageQueueList->clear();
	g_ngi->_globalMessageQueueList->_deleteParent = false;

	if (_status)
		_status->reset();

	_sound._lists.clear();

	// the scenes that follow a cut scene or a room keep everything
	bool unload = true;
	const int sceneId = _scene->_sceneId;
	const int next = _globals._nextStage;

	switch (sceneId) {
	case 659:
		unload = next != 47;
		break;

	case 337:
		unload = next != 48;
		break;

	case 345:
		unload = next != 43;
		break;

	case 565:
		unload = next != 49;
		break;

	case 699:
	case 700:
	case 701:
	case 702:
		unload = next < 50 || next > 53;
		break;

	case 809:
		unload = false;
		break;

	default:
		break;
	}

	if (_globals._selector == 13)
		unload = false;

	// the frame is gone when the game itself is deleted
	if (_frame && sceneId != 123 && sceneId != 809 && sceneId != 117 && sceneId != 266) {
		_frame->removePictures();
		_frame->removeAnis();
	}

	if (!unload)
		return;

	// SceneTagList_unloadUnused: the scenes of the stage and of the stage after its exit stay,
	// with the scenes that every stage has
	int stages[2] = { _stage, -1 };
	int stageCount = 1;

	for (int n = 0; n < stageCount; n++) {
		for (int i = 0; i < StageTable::kExits && stageCount < 2; i++) {
			const int following = table(stages[n])._next[i];

			if (following > -1 && following != stages[0])
				stages[stageCount++] = following;
		}
	}

	uint16 scenes[22];
	int sceneCount = 0;
	const bool absent = appendScenes(stages, stageCount, false, sceneId, scenes, sceneCount);

	scenes[sceneCount++] = 2322;
	scenes[sceneCount++] = 284;
	scenes[sceneCount++] = 1658;
	scenes[sceneCount++] = kStatusScene;

	uint16 keep[18];
	int keepCount = 0;

	appendScenes(stages, stageCount, true, sceneId, keep, keepCount);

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

} // End of namespace Halge

} // End of namespace NGI
