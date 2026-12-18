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

#include "ngi/debugger.h"
#include "ngi/gameloader.h"
#include "ngi/scene.h"
#include "ngi/input.h"
#include "ngi/statics.h"
#include "ngi/interaction.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/adv/fullpipe/floaters.h"

namespace NGI {

Inventory2 *getGameLoaderInventory() {
	return &g_ngi->_gameLoader->_inventory;
}

static MotionController *getMotionControllerBySceneId(int16 sceneId) {
	if (g_ngi->_gameVersion >= 201501) {
		Scene *scene = g_ngi->findScene(sceneId);
		return scene ? scene->_motionController.get() : nullptr;
	}
	for (uint i = 0; i < g_ngi->_gameLoader->_sc2array.size(); i++) {
		if (g_ngi->_gameLoader->_sc2array[i]._sceneId == sceneId) {
			return g_ngi->_gameLoader->_sc2array[i]._motionController;
		}
	}

	return nullptr;
}

MovGraph *getSc2MovGraphBySceneId(int16 sceneId) {
	MotionController *mc = getMotionControllerBySceneId(sceneId);
	if (mc) {
		assert(mc->_objtype == kObjTypeMovGraph);
		return static_cast<MovGraph *>(mc);
	}
	return nullptr;
}

MctlCompound *getSc2MctlCompoundBySceneId(int16 sceneId) {
	MotionController *mc = getMotionControllerBySceneId(sceneId);
	if (mc) {
		assert(mc->_objtype == kObjTypeMctlCompound);
		return static_cast<MctlCompound *>(mc);
	}
	return nullptr;
}

InteractionController *getGameLoaderInteractionController() {
	return g_ngi->_gameLoader->_interactionController;
}

GameLoader::GameLoader() {
	_interactionController = g_ngi->_game->createInteractionController();
	_inputController = g_ngi->_game->createInputController();

	// the queues of the 2015 build run their commands themselves (CMessageQueue::Execute), no handlers
	if (g_ngi->_gameVersion < 201501) {
		addMessageHandlerByIndex(global_messageHandler2, 0, 0);
		insertMessageHandler(g_ngi->_game->messageHandler3(), 0, 128);
		insertMessageHandler(global_messageHandler4, 0, 1);
	}

	_heroId = 0;
	_heroSceneId = 0;
	_sceneSwitcher = nullptr;
	_preloadCallback = nullptr;
	_savegameCallback = nullptr;
	_gameVar = nullptr;
	_preloadSceneId = 0;
	_preloadEntranceId = 0;
	_updateCounter = 0;

	g_ngi->_msgX = 0;
	g_ngi->_msgY = 0;
	g_ngi->_msgObjectId2 = 0;
	g_ngi->_msgId = 0;
}

GameLoader::~GameLoader() {
	delete _interactionController;
	delete _inputController;
	delete _gameVar;
}

bool GameLoader::load(MfcArchive &file) {
	debugC(1, kDebugLoading, "GameLoader::load()");

	_gameName = file.readPascalString();
	debugC(1, kDebugLoading, "_gameName: %s", transCyrillic(_gameName));

	_gameProject.reset(new GameProject());

	if (!_gameProject->load(file))
		error("Cannot load project");

	g_ngi->_gameProject = _gameProject.get();

	if (g_ngi->_gameProjectVersion < 12) {
		error("GameLoader::load(): old gameProjectVersion: %d", g_ngi->_gameProjectVersion);
	}

	_gameName = file.readPascalString();
	debugC(1, kDebugLoading, "_gameName: %s", transCyrillic(_gameName));

	_inventory.load(file);

	_interactionController->load(file);

	debugC(1, kDebugLoading, "sceneTag count: %d", _gameProject->_sceneTagList->size());

	_sc2array.resize(_gameProject->_sceneTagList->size());

	int i = 0;
	for (SceneTagList::const_iterator it = _gameProject->_sceneTagList->begin(); it != _gameProject->_sceneTagList->end(); ++it, i++) {
		char tmp[12];

		snprintf(tmp, 11, "%04d.sc2", it->_sceneId);

		debugC(1, kDebugLoading, "sc: %s", transCyrillic(tmp));

		_sc2array[i].loadFile(tmp);
	}

	_preloadItems.load(file);

	_heroId = file.readUint16LE();
	_heroSceneId = file.readUint16LE();

	debugC(1, kDebugLoading, "_heroId: %d\n_heroSceneId: %d", _heroId, _heroSceneId);

	_gameVar = file.readClass<GameVar>();

	return true;
}

bool GameLoader::loadScene(int sceneId) {
	SceneTag *st;

	int idx = getSceneTagBySceneId(sceneId, &st);

	if (idx < 0)
		return false;

	if (!st->_scene)
		st->loadScene();

	if (st->_scene) {
		st->_scene->init();

		applyPicAniInfos(st->_scene, _sc2array[idx]._defPicAniInfos);
		applyPicAniInfos(st->_scene, _sc2array[idx]._picAniInfos);

		_sc2array[idx]._scene = st->_scene;
		_sc2array[idx]._isLoaded = true;

		return true;
	}

	return false;
}

bool GameLoader::setScene(int sceneId, int entranceId, bool fromSave) {
	const bool xmlEntrances = g_ngi->usesXMLProject();
	Scene *scene;
	const Common::Array<Entrance> *entrances;
	if (xmlEntrances) {
		scene = _gameProject->findScene(sceneId);
		if (!scene)
			return false;
		entrances = &scene->_entrances;
	} else {
		SceneTag *tag;
		int index = getSceneTagBySceneId(sceneId, &tag);
		if (index < 0 || !_sc2array[index]._isLoaded)
			return false;
		scene = tag->_scene;
		entrances = &_sc2array[index]._entranceData;
		if (entrances->empty()) {
			g_ngi->_currentScene = scene;
			return true;
		}
	}

	if (g_ngi->_gameVersion >= 201501) {
		// CGame::DoSetScene (FE430) takes the entrance id as it is, CScene::Entrance (1225FA) looks it up
		// in the scene and does nothing when it is not there
		if (!g_ngi->doSetScene(Entrance(sceneId, entranceId, 0, 0)))
			return false;
		debugC(1, kDebugSceneLogic, "Entered scene %d through entrance %d", sceneId, entranceId);
		scene->entrance();
		_preloadEntranceId = 0;
		return true;
	}

	// XML projects may name a start scene without specifying an entrance.
	const Entrance defaultEntrance = {sceneId, 0, 0, 0};
	const Entrance *entrance = xmlEntrances && !entranceId ? &defaultEntrance : nullptr;
	for (const Entrance &entry : *entrances) {
		// The original desktop workaround uses the first entrance in scene 726.
		if ((!xmlEntrances && sceneId == 726) || (entry._id == entranceId && (!xmlEntrances || entry._sceneId == sceneId))) {
			entrance = &entry;
			break;
		}
	}
	if (!entrance)
		return false;

	if (_gameVar) {
		GameVar *states = _gameVar->getSubVarByName("OBJSTATES");
		// guard: the original lookups accept a null node, pilot7.gam has no OBJSTATES
		GameVar *sg = states ? states->getSubVarByName("SAVEGAME") : nullptr;
		if (sg || (states && (sg = states->addSubVarAsInt("SAVEGAME", 0)) != nullptr))
			sg->setSubVarAsInt("Entrance", entranceId);
	}

	if (!g_ngi->doSetScene(*entrance))
		return false;

	g_ngi->_currentScene = scene;
	if (xmlEntrances) {
		if (entrance->_queueId && !scene->runQueue(entrance->_queueId, 2, true))
			return false;
		debugC(1, kDebugSceneLogic, "Entered scene %d through entrance %d, queue %d", sceneId, entranceId, entrance->_queueId);
		return true;
	}

	g_ngi->_msgObjectId2 = 0;
	g_ngi->_msgY = -1;
	g_ngi->_msgX = -1;

	MessageQueue *mq1 = scene->findMessageQueue(entrance->_queueId);
	if (mq1) {
		MessageQueue *mq = new MessageQueue(mq1, 0, 0);

		AniObject *stobj = g_ngi->_currentScene->findAniObjectByCopy(_heroId);
		if (stobj) {
			stobj->_flags |= 0x100;

			Command *ex = new Command(stobj->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

			ex->_z = 256;
			ex->_messageNum = 0;
			ex->_excFlags |= 3;

			mq->addCommandToEnd(ex);
		}

		mq->setFlags(mq->getFlags() | 1);

		if (!mq->run(nullptr)) {
			delete mq;

			return false;
		}
	} else {
		AniObject *stobj = g_ngi->_currentScene->findAniObjectByCopy(_heroId);
		if (stobj)
			stobj->_flags &= 0xfeff;
	}

	return true;
}

bool preloadCallback(WinPreloadItem &pre, int flag) {
	if (flag) {
		if (flag == 50)
			g_ngi->_aniMan->preloadMovements(g_ngi->_movTable.get());

		AniObject *pbar = g_ngi->_loaderScene->findAniObjectByCopy(ANI_PBAR);

		if (pbar) {
			int sz;

			if (pbar->currMovement()->_currMovement)
				sz = pbar->currMovement()->_currMovement->_phases.size();
			else
				sz = pbar->currMovement()->_phases.size();

			pbar->currMovement()->setCurFrame(flag * (sz - 1) / 100);
		}

		g_ngi->updateMap(&pre);

		g_ngi->_currentScene = g_ngi->_loaderScene;

		g_ngi->_loaderScene->render();

		g_ngi->_system->updateScreen();
	} else {
		if (g_ngi->_scene2) {
			g_ngi->_aniMan = g_ngi->_scene2->getAniMan();
			g_ngi->_scene2 = nullptr;
			setInputDisabled(1);
		}

		g_ngi->_floaters->deleteAllFlies();

		if (g_ngi->_soundEnabled) {
			g_ngi->_currSoundListCount = 1;
			g_ngi->_currSoundList1[0] = g_ngi->findScene(SC_COMMON)->_soundList.get();
		}

		g_vars->scene18_inScene18p1 = false;

		if ((pre.preloadId1 != SC_18 || pre.sceneId != SC_19) && (pre.preloadId1 != SC_19 || (pre.sceneId != SC_18 && pre.sceneId != SC_19))) {
			if (g_ngi->_scene3) {
				if (pre.preloadId1 != SC_18)
					g_ngi->_gameLoader->unloadScene(SC_18);

				g_ngi->_scene3 = nullptr;
			}
		} else {
			Fullpipe::scene19_setMovements(g_ngi->findScene(pre.preloadId1), pre.param);

			g_vars->scene18_inScene18p1 = true;

			if (pre.preloadId1 == SC_18) {
				g_ngi->_gameLoader->saveScenePicAniInfos(SC_18);

				Fullpipe::scene18_preload();
			}
		}

		if (((pre.sceneId == SC_19 && pre.param == TrubaRight) || (pre.sceneId == SC_18 && pre.param == TrubaRight)) && !pre.preloadId2) {
			pre.sceneId = SC_18;
			pre.param = TrubaLeft;
		}

		if (!g_ngi->_loaderScene) {
			g_ngi->_gameLoader->loadScene(SC_LDR);
			g_ngi->_loaderScene = g_ngi->findScene(SC_LDR);
		}

		AniObject *pbar = g_ngi->_loaderScene->findAniObjectByCopy(ANI_PBAR);

		if (pbar) {
			pbar->show1(ST_EGTR_SLIMSORROW, ST_MAN_GOU, MV_PBAR_RUN, 0);
			pbar->startMovement(MV_PBAR_RUN, 0, -1);
		}

		g_ngi->_inventoryScene = nullptr;
		g_ngi->_updateCursorCallback = nullptr;

		g_ngi->_sceneRect.translate(-g_ngi->_sceneRect.left, -g_ngi->_sceneRect.top);

		g_ngi->_system->delayMillis(10);

		Scene *oldsc = g_ngi->_currentScene;

		g_ngi->_currentScene = g_ngi->_loaderScene;

		g_ngi->_loaderScene->render();

		g_ngi->_system->updateScreen();

		g_ngi->_currentScene = oldsc;
	}

	return true;
}

void GameLoader::addPreloadItem(const WinPreloadItem &item) {
	_preloadItems.push_back(item);
}

bool GameLoader::preloadScene(int sceneId, int entranceId) {
	debugC(0, kDebugLoading, "preloadScene(%d, %d), ", sceneId, entranceId);

	// XML entrances identify their destination directly. The frame loop commits
	// the pending change once the current dialog has closed.
	if (g_ngi->_gameVersion >= 201501 || _preloadSceneId != sceneId || _preloadEntranceId != entranceId) {
		_preloadSceneId = sceneId;
		_preloadEntranceId = entranceId;
		return true;
	}

	int idx = -1;

	for (uint i = 0; i < _preloadItems.size(); i++)
		if (_preloadItems[i].preloadId1 == sceneId && _preloadItems[i].preloadId2 == entranceId) {
			idx = i;
			break;
		}

	if (idx == -1) {
		_preloadSceneId = 0;
		_preloadEntranceId = 0;
		return false;
	}

	if (_preloadCallback) {
		if (!_preloadCallback(_preloadItems[idx], 0))
			return false;
	}

	if (g_ngi->_currentScene && g_ngi->_currentScene->_sceneId == sceneId)
		g_ngi->_currentScene = nullptr;

	saveScenePicAniInfos(sceneId);
	clearGlobalMessageQueueList1();
	unloadScene(sceneId);

	if (_preloadCallback)
		_preloadCallback(_preloadItems[idx], 50);

	loadScene(_preloadItems[idx].sceneId);

	Command *ex = new Command(_preloadItems[idx].sceneId, kCmdMessage, kMsgSetScene, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags = 2;
	ex->_param = _preloadItems[idx].param;

	_preloadSceneId = 0;
	_preloadEntranceId = 0;

	if (_preloadCallback)
		_preloadCallback(_preloadItems[idx], 100);

	ex->postMessage();

	return true;
}

bool GameLoader::unloadScene(int sceneId) {
	SceneTag *tag;
	int sceneTag = getSceneTagBySceneId(sceneId, &tag);

	if (sceneTag < 0)
		return false;

	if (_sc2array[sceneTag]._isLoaded)
		saveScenePicAniInfos(sceneId);

	_sc2array[sceneTag]._motionController->detachAllObjects();

	delete tag->_scene;
	tag->_scene = nullptr;

	_sc2array[sceneTag]._isLoaded = false;
	_sc2array[sceneTag]._scene = nullptr;

	return true;
}

int GameLoader::getSceneTagBySceneId(int sceneId, SceneTag **st) {
	// the projects of the 1997 and 2000 builds have no files with the state of the scenes
	if (g_ngi->usesEngine1997() || g_ngi->usesEngine2000()) {
		int num = 0;

		for (SceneTagList::iterator s = _gameProject->_sceneTagList->begin(); s != _gameProject->_sceneTagList->end(); ++s, num++) {
			if (s->_sceneId == sceneId) {
				*st = &(*s);
				return num;
			}
		}

		*st = nullptr;
		return -1;
	}

	if (_sc2array.size() > 0 && _gameProject->_sceneTagList->size() > 0) {
		for (uint i = 0; i < _sc2array.size(); i++) {
			if (_sc2array[i]._sceneId == sceneId) {
				int num = 0;
				for (SceneTagList::iterator s = _gameProject->_sceneTagList->begin(); s != _gameProject->_sceneTagList->end(); ++s, num++) {
					if (s->_sceneId == sceneId) {
						*st = &(*s);
						return num;
					}
				}
			}
		}
	}

	*st = nullptr;
	return -1;
}

// GameLoader_getSc2BySceneId (4472C0)
Sc2 *GameLoader::getSc2BySceneId(int sceneId) {
	for (uint i = 0; i < _sc2array.size(); i++) {
		if (_sc2array[i]._sceneId == static_cast<int16>(sceneId))
			return &_sc2array[i];
	}

	return nullptr;
}

void GameLoader::applyPicAniInfos(Scene *sc, const PicAniInfoList &picAniInfo) {
	if (!picAniInfo.size())
		return;

	debugC(0, kDebugAnimation, "GameLoader::applyPicAniInfos(sc, ptr, %d)", picAniInfo.size());

	PictureObject *pict;
	AniObject *ani;

	for (uint i = 0; i < picAniInfo.size(); i++) {
		const PicAniInfo &info = picAniInfo[i];
		debugC(7, kDebugAnimation, "PicAniInfo: id: %d type: %d", info.objectId, info.type);
		if (info.type & 2) {
			pict = sc->findPictureObjectById(info.objectId, info.copyId);
			if (pict) {
				pict->setPicAniInfo(info);
				continue;
			}
			pict = sc->findPictureObjectById(info.objectId, 0);
			if (pict) {
				PictureObject *pictNew = new PictureObject(pict);

				sc->_pictureObjects.push_back(pictNew);
				sc->renderableAdded(pictNew);
				pictNew->setPicAniInfo(info);
				continue;
			}
		} else {
			if (!(info.type & 1))
				continue;

			Scene *scNew = g_ngi->findScene(info.sceneId);
			if (!scNew)
				continue;

			ani = sc->findAniObjectById(info.objectId, info.copyId);
			if (ani) {
				ani->setPicAniInfo(picAniInfo[i]);
				continue;
			}

			ani = scNew->findAniObjectById(info.objectId, 0);
			if (ani) {
				AniObject *aniNew = new AniObject(ani);

				sc->addStaticAni(aniNew, 1);

				aniNew->setPicAniInfo(picAniInfo[i]);
				continue;
			}
		}
	}
}

void GameLoader::saveScenePicAniInfos(int sceneId) {
	SceneTag *st;

	int idx = getSceneTagBySceneId(sceneId, &st);

	if (idx < 0)
		return;

	if (!_sc2array[idx]._isLoaded)
		return;

	if (!st->_scene)
		return;

	_sc2array[idx]._picAniInfos = savePicAniInfos(st->_scene, 0, 128);
}

PicAniInfoList GameLoader::savePicAniInfos(Scene *sc, int flag1, int flag2) {
	if (!sc)
		return PicAniInfoList();

	if (!sc->_pictureObjects.size())
		return PicAniInfoList();

	int numInfos = sc->_aniObjects.size() + sc->_pictureObjects.size() - 1;
	if (numInfos < 1)
		return PicAniInfoList();

	PicAniInfoList res;
	res.reserve(numInfos);

	// GameLoader_savePicAniInfos (44A490): the list starts at the second picture
	for (uint i = g_ngi->_gameVersion < 200408 ? 1 : 0; i < sc->_pictureObjects.size(); i++) {
		PictureObject *obj = sc->_pictureObjects[i];

		// GameLoader_savePicAniInfos (4410D0, 200601): every picture is saved, the masks are for the anis
		if (obj && (g_ngi->usesEngine2006() || (((obj->_flags & flag1) == flag1) && ((obj->_objectFlags & flag2) == flag2)))) {
			res.push_back(PicAniInfo());
			obj->getPicAniInfo(res.back());
		}
	}

	for (uint i = 0; i < sc->_aniObjects.size(); i++) {
		AniObject *obj = sc->_aniObjects[i];

		if (obj && ((obj->_flags & flag1) == flag1) && ((obj->_objectFlags & flag2) == flag2)) {
			res.push_back(PicAniInfo());
			obj->getPicAniInfo(res.back());
			res.back().type &= 0xFFFF;
		}
	}

	debugC(4, kDebugBehavior, "savePicAniInfos: Stored %d infos", res.size());

	return res;
}

// CGame::UpdateContent (FCB24); the result (redraw) is ours, the analytics update is D43
bool GameLoader::updateContent(int counterdiff) {
	if (g_ngi->_gameVersion >= 201501) {
		g_ngi->_soundManager.update();
		bool changed = false;
		Scene *scene = g_ngi->getCurrentScene();
		if (scene) {
			_inputController->update(counterdiff);
			changed = scene->update(counterdiff);
		}
		if (g_ngi->isInventoryEnabled())
			changed |= g_ngi->_inventory->update(counterdiff);
		g_ngi->debugger().update(counterdiff);
		return changed;
	}

	if (g_ngi->_currentScene) {
		g_ngi->_currentScene->update(counterdiff);

		_exCommand._cmd = kCmdMessage;
		_updateCounter++;
		_exCommand._messageNum = kMsgUpdate;
		_exCommand._excFlags = 0;
		_exCommand.postMessage();
	}

	processMessages();

	if (_preloadSceneId) {
		processMessages();
		preloadScene(_preloadSceneId, _preloadEntranceId);
	}
	return true;
}

Sc2::Sc2() :
	_sceneId(0),
	_padding2(0),
	_scene(nullptr),
	_isLoaded(false),
	_motionController(nullptr) {}

Sc2::~Sc2() {
	delete _motionController;
}

bool Sc2::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Sc2::load()");

	_sceneId = file.readUint16LE();

	delete _motionController;
	_motionController = file.readClass<MotionController>();

	const uint count1 = file.readUint32LE();
	debugC(4, kDebugLoading, "count1: %d", count1);
	if (count1) {
		_data1.reserve(count1);
		for (uint i = 0; i < count1; i++) {
			_data1.push_back(file.readUint32LE());
		}
	}

	const uint defPicAniInfosCount = file.readUint32LE();
	debugC(4, kDebugLoading, "defPicAniInfos: %d", defPicAniInfosCount);
	if (defPicAniInfosCount) {
		_defPicAniInfos.resize(defPicAniInfosCount);
		for (uint i = 0; i < defPicAniInfosCount; i++) {
			_defPicAniInfos[i].load(file);
		}
	}

	const uint entranceDataCount = file.readUint32LE();
	debugC(4, kDebugLoading, "_entranceData: %d", entranceDataCount);

	if (entranceDataCount) {
		_entranceData.resize(entranceDataCount);
		for (uint i = 0; i < entranceDataCount; i++) {
			_entranceData[i].load(file);
		}
	}

	if (file.size() - file.pos() > 0)
		error("Sc2::load(): (%d bytes left)", (int)(file.size() - file.pos()));

	return true;
}

bool PreloadItems::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "PreloadItems::load()");

	int count = file.readCount();

	clear();

	resize(count);
	for (int i = 0; i < count; i++) {
		WinPreloadItem &t = (*this)[i];
		t.preloadId1 = file.readUint32LE();
		t.preloadId2 = file.readUint32LE();
		t.sceneId = file.readUint32LE();
		t.param = file.readSint32LE();
	}

	return true;
}

void GameLoader::restoreDefPicAniInfos() {
	for (uint i = 0; i < _sc2array.size(); i++) {
		_sc2array[i]._picAniInfos.clear();

		if (_sc2array[i]._scene)
			applyPicAniInfos(_sc2array[i]._scene, _sc2array[i]._defPicAniInfos);
	}
}

GameVar *NGIEngine::getGameLoaderGameVar() {
	if (_gameLoader)
		return _gameLoader->_gameVar;
	else
		return nullptr;
}

CursorController *NGIEngine::getGameLoaderInputController() {
	if (_gameLoader)
		return _gameLoader->_inputController;
	else
		return nullptr;
}

MctlCompound *getCurrSceneSc2MotionController() {
	return getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId);
}

} // End of namespace NGI
