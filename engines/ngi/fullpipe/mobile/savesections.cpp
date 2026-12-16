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

#include "common/serializer.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/savefiles.h"
#include "ngi/saveext.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/arcadeinterface.h"
#include "ngi/fullpipe/mobile/catalog.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/mobile/inventorycontroller.h"
#include "ngi/fullpipe/mobile/hintmanager.h"
#include "ngi/fullpipe/mobile/map.h"
#include "ngi/fullpipe/mobile/objhelper.h"
#include "ngi/fullpipe/mobile/settings.h"
#include "ngi/fullpipe/mobile/statemanager.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/tremble.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"
#include "ngi/pilot7/framework.h"

namespace NGI {

namespace Fullpipe {

// The sections of the extension block, in the order of CSettings::Save (19F138)
enum {
	kSectionGame = MKTAG('G', 'A', 'M', 'E'),
	kSectionScene = MKTAG('S', 'C', 'N', 'E'),
	kSectionStates = MKTAG('S', 'T', 'A', 'T'),
	kSectionSettings = MKTAG('S', 'E', 'T', 'T'),
	kSectionInventory = MKTAG('I', 'N', 'V', 'T'),
	kSectionInventoryController = MKTAG('I', 'C', 'T', 'L'),
	kSectionMap = MKTAG('M', 'A', 'P', '_'),
	kSectionExit = MKTAG('E', 'X', 'I', 'T'),
	kSectionTutorial = MKTAG('T', 'U', 'T', 'O'),
	kSectionObjHelper = MKTAG('O', 'B', 'J', 'H'),
	kSectionChapter = MKTAG('C', 'H', 'A', 'P'),
	kSectionTask = MKTAG('T', 'A', 'S', 'K'),
	kSectionCatalog = MKTAG('C', 'A', 'T', 'A'),
	kSectionHelp = MKTAG('H', 'E', 'L', 'P'),
	kSectionHint = MKTAG('H', 'I', 'N', 'T'),
	kSectionArcade = MKTAG('A', 'R', 'C', 'D')
};

// The managers whose state is a section: one function syncs a section for saving and loading
static const uint32 kManagerSections[] = {
	kSectionInventory, kSectionInventoryController, kSectionMap, kSectionExit, kSectionChapter, kSectionTask,
	kSectionTutorial, kSectionCatalog, kSectionHelp, kSectionObjHelper, kSectionHint, kSectionArcade
};

} // End of namespace Fullpipe

void NGIEngine::syncSaveSection(uint32 tag, Common::Serializer &serializer) {
	switch (tag) {
	case Fullpipe::kSectionInventory:
		_inventory->syncGame(serializer);
		break;
	case Fullpipe::kSectionInventoryController:
		static_cast<Fullpipe::InventoryController *>(_inventory->_controller.get())->syncGame(serializer);
		break;
	case Fullpipe::kSectionMap:
		_map->syncGame(serializer);
		break;
	case Fullpipe::kSectionExit:
		_exitManager->syncGame(serializer);
		break;
	case Fullpipe::kSectionTutorial:
		_tutorialManager->syncGame(serializer);
		break;
	case Fullpipe::kSectionObjHelper:
		_objHelperManager->syncGame(serializer);
		break;
	case Fullpipe::kSectionChapter:
		_chapterManager->syncGame(serializer);
		break;
	case Fullpipe::kSectionTask:
		_taskManager->syncGame(serializer);
		break;
	case Fullpipe::kSectionCatalog:
		_catalogManager->syncGame(serializer);
		break;
	case Fullpipe::kSectionHelp:
		_help->syncGame(serializer);
		break;
	case Fullpipe::kSectionHint:
		_hintManager->syncGame(serializer);
		break;
	case Fullpipe::kSectionArcade:
		arcadeInterface().syncProgress(serializer);
		break;
	default:
		break;
	}
}

// CGame::GetXmlData (FCEB0, the scene of the load list) and CSettings::GetXmlData (19E14C)
void NGIEngine::writeSaveSections(SaveExtension &extension) {
	// a scene that waits to be entered replaces the current one (the first scene after a restart)
	int32 sceneId = _currentScene ? _currentScene->_sceneId : 0;

	if (_gameLoader && _gameLoader->_preloadSceneId)
		sceneId = _gameLoader->_preloadSceneId;

	// any save of ScummVM is a CSettings::Save (19F138) first: the files get the scenes as they are
	if (!_savingXml) {
		if (!_sceneStack.empty()) {
			if (Scene *scene = getSceneInStack(0))
				scene->updateRoamingsParams();
		}
		saveGameXml(false);
	}

	{
		Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
		stream.writeSint32LE(sceneId);
		extension.add(Fullpipe::kSectionGame, stream);
	}
	{
		Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
		stream.writeByte(settings().getIsCompleted());
		extension.add(Fullpipe::kSectionSettings, stream);
	}

	if (_stateManager) {
		// CSettings::Save (19F138): CStateManager::SaveXml(0), the section is states.sav
		_stateManager->saveXml(false);
		Common::String text;
		if (saveFiles().read(_stateManager->getSavePath(false), text)) {
			Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
			stream.writeString(text);
			extension.add(Fullpipe::kSectionStates, stream);
		}
	}

	// the order of CSettings::Save; the achievements are the ones of the ScummVM (AchMan)
	for (uint i = 0; i < ARRAYSIZE(Fullpipe::kManagerSections); i++) {
		Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
		Common::Serializer serializer(nullptr, &stream);

		syncSaveSection(Fullpipe::kManagerSections[i], serializer);
		extension.add(Fullpipe::kManagerSections[i], stream);
	}

	writeSaveFiles(extension);
}

// The files that CGame::SaveXml wrote into the Player folder (D120); states.sav is the section STAT
void NGIEngine::writeSaveFiles(SaveExtension &extension) {
	const Common::String states = _stateManager ? _stateManager->getSavePath(false) : Common::String();
	const Common::Array<Common::String> paths = saveFiles().list(PathManager::savePath(false));

	for (uint i = 0; i < paths.size(); i++) {
		Common::String text;

		if (paths[i] == states || !saveFiles().read(paths[i], text))
			continue;

		Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
		stream.writeString(paths[i]);
		stream.writeByte(0);
		stream.writeString(text);
		extension.add(Fullpipe::kSectionScene, stream);
	}
}

// The Player folder is what the save holds: files of the session that the save does not know go
void NGIEngine::readSaveFiles(const SaveExtension *extension) {
	saveFiles().deleteDirectory(PathManager::savePath(false));

	for (uint i = 0; extension; i++) {
		const SaveExtension::Section *section = extension->find(Fullpipe::kSectionScene, i);
		if (!section)
			break;

		const char *data = reinterpret_cast<const char *>(section->data.data());
		const Common::String path(data);
		if (path.size() + 1 > section->data.size()) {
			warning("The save section SCNE is broken");
			continue;
		}
		saveFiles().write(path, Common::String(data + path.size() + 1, section->data.size() - path.size() - 1));
	}
}

// CSettings::Load (19F210), CBaseSettings::Load (ED27A), CGame::SetXmlData (FC400); a save without
// the extension block gives the defaults of every manager
bool NGIEngine::readSaveSections(const SaveExtension *extension, GameVar *objectStates) {
	if (_map)
		_map->cleanXml();
	if (_stateManager)
		_stateManager->cleanXml(); // SetStartStates
	if (_taskManager)
		_taskManager->cleanXml();
	if (_tutorialManager)
		_tutorialManager->cleanXml();
	if (_achievementsManager)
		_achievementsManager->cleanXml();
	if (_chapterManager)
		_chapterManager->cleanXml();
	if (_catalogManager)
		_catalogManager->cleanXml();
	if (_tremble)
		_tremble->cleanXml();
	// CFlurryEventManager::CleanXml (F811A) has nothing to clean: the analytics are not ported (D43)
	arcadeInterface().cleanProgress();

	if (_sceneStack.size() > 1) {
		Scene *scene = getSceneInStack(0);
		if (scene) {
			scene->removeCopies();
			scene->stopAllQueues();
		}
		removeSceneInStack(0);
	}

	// the original runs this before RemoveCopies and then uses the freed arrows (D880)
	if (_exitManager)
		_exitManager->cleanXml();

	// CBaseSettings::Load (ED27A): CGame::CleanXml, then CGame::LoadXml reads the files of the save
	readSaveFiles(extension);
	settings().preLoad();

	// a save without game.sav: the scene of the section GAME, entered by its entrance 0
	int32 sceneId = 0;
	if (!_gameLoader->_preloadSceneId && objectStates) {
		GameVar *saved = objectStates->getSubVarByName("SAVEGAME");
		if (saved)
			sceneId = saved->getSubVarAsInt("Scene");
	}

	const SaveExtension::Section *game = extension ? extension->find(Fullpipe::kSectionGame) : nullptr;
	if (!_gameLoader->_preloadSceneId && game && game->data.size() == 4)
		sceneId = (int32)READ_LE_UINT32(game->data.data());
	const SaveExtension::Section *settingsSection = extension ? extension->find(Fullpipe::kSectionSettings) : nullptr;
	if (settingsSection && settingsSection->data.size() == 1)
		settings().setIsCompleted(settingsSection->data[0] != 0);

	// CSettings::Load: CStateManager::LoadXml(0) of states.sav, no SetActivity behind it
	const SaveExtension::Section *states = extension ? extension->find(Fullpipe::kSectionStates) : nullptr;
	if (_stateManager && states) {
		const char *text = reinterpret_cast<const char *>(states->data.data());
		saveFiles().write(_stateManager->getSavePath(false), Common::String(text, states->data.size()));
		_stateManager->loadXml(false);
	} else if (_stateManager && objectStates) {
		_stateManager->syncFromGameVar(objectStates);
	}

	// the achievements of the ScummVM stand in for achievements.sav
	if (_achievementsManager)
		_achievementsManager->loadFromAchMan();

	for (uint i = 0; extension && i < ARRAYSIZE(Fullpipe::kManagerSections); i++) {
		const SaveExtension::Section *section = extension->find(Fullpipe::kManagerSections[i]);
		if (!section)
			continue;

		Common::MemoryReadStream stream(section->data.data(), section->data.size());
		Common::Serializer serializer(&stream, nullptr);

		syncSaveSection(Fullpipe::kManagerSections[i], serializer);
		if (stream.eos() || stream.pos() != stream.size())
			warning("The save section %08x does not match the game data (%d of %d bytes read)",
				Fullpipe::kManagerSections[i], (int)stream.pos(), (int)stream.size());
	}

	if (sceneId)
		_gameLoader->preloadScene(sceneId, 0);
	else if (!_gameLoader->_preloadSceneId)
		warning("The savegame has no scene to enter");

	return sceneId != 0 || _gameLoader->_preloadSceneId != 0;
}

// CGame::CanAddSceneInLoadList (FC20A)
bool NGIEngine::canAddSceneInLoadList(Scene *scene) {
	if (!scene || !scene->_serializable)
		return false;

	for (Common::List<Scene *>::iterator it = _loadList.begin(); it != _loadList.end(); ++it) {
		if ((*it)->_sceneId == scene->_sceneId) {
			_loadList.erase(it);
			_loadList.push_back(scene);
			return false;
		}
	}
	return true;
}

// CGame::AddSceneInLoadList (FC25C)
void NGIEngine::addSceneInLoadList(Scene *scene) {
	if (canAddSceneInLoadList(scene))
		_loadList.push_back(scene);
}

// CGame::AddScenesInLoadList (FC2F8): CGame +56, the scenes in the order they were made
void NGIEngine::addScenesInLoadList() {
	for (SceneTagList::iterator tag = _gameProject->_sceneTagList->begin(); tag != _gameProject->_sceneTagList->end(); ++tag) {
		if (tag->_scene && tag->_initialized)
			addSceneInLoadList(tag->_scene);
	}
}

// CGame::GetSavePath (FCC8C)
Common::String NGIEngine::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/" + "game.sav";
}

// CGame::GetXmlData (FC314)
void NGIEngine::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "GAME");
	xmlStartChildren(text);
	for (const Scene *scene : _loadList) {
		xmlOpenNodeWithAttr(text, "SCENE");
		xmlSerializeString(text, "id", _gameProject->_objectIds.findName(static_cast<uint16>(scene->_sceneId)));
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "GAME");
}

// CGame::SetXmlData (FC400): the last SCENE of game.sav is the scene to enter
void NGIEngine::setXmlData(const XmlNode &node) {
	const ObjectIdList &ids = _gameProject->_objectIds;
	uint32 sceneId = 0;

	addScenesInLoadList();
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "SCENE")
			sceneId = ids.find(node[i].attrStr("id", ""));
	}
	if (sceneId)
		_gameLoader->preloadScene(sceneId, 0);
	else
		_gameLoader->preloadScene(_gameProject->_startSceneId, _gameProject->_startEntranceId);
}

// CGame::SaveXml (FCEB0): the files are the Player folder of the memory (D120)
void NGIEngine::saveGameXml(bool temp) {
	if (!_serializable)
		return;

	GObject::saveXml(temp);
	settings().saveXml(temp);
	if (_inventory)
		_inventory->saveXml(temp);
	if (_gameLoader && _gameLoader->_interactionController)
		_gameLoader->_interactionController->saveXml(temp);
	for (Common::List<Scene *>::iterator it = _loadList.begin(); it != _loadList.end(); ++it)
		(*it)->saveXml(temp);
	// only the last scene stays in the load list
	while (_loadList.size() > 1)
		_loadList.pop_front();
}

// CGame::SaveXml (FCEB0), then the ScummVM save that carries the files (D125)
void NGIEngine::saveXml(bool temp) {
	saveGameXml(temp);
	if (temp)
		return;

	_savingXml = true;
	saveAutosaveIfEnabled();
	_savingXml = false;
}

// CGame::LoadXml (FCDD8)
void NGIEngine::loadXml(bool temp) {
	if (!_serializable)
		return;

	settings().loadXml(temp);
	GObject::loadXml(temp);
	for (Common::List<Scene *>::iterator it = _loadList.begin(); it != _loadList.end(); ++it)
		(*it)->loadXml(temp);
	if (_gameLoader && _gameLoader->_interactionController)
		_gameLoader->_interactionController->loadXml(temp);
	if (_inventory)
		_inventory->loadXml(temp);
}

namespace Fullpipe {

static bool sceneIdGreater(const Scene *a, const Scene *b) {
	return a->_sceneId > b->_sceneId;
}

} // End of namespace Fullpipe

// CGame::CleanXml (FCF9E)
void NGIEngine::cleanXml(bool settingsToo) {
	_loadList.clear();
	if (settingsToo)
		settings().cleanXml();
	if (_inventory)
		_inventory->cleanXml();
	if (_gameLoader && _gameLoader->_interactionController)
		_gameLoader->_interactionController->cleanXml();

	// the scene map is walked from the highest id to the lowest
	Common::Array<Scene *> scenes;
	for (SceneTagList::iterator tag = _gameProject->_sceneTagList->begin(); tag != _gameProject->_sceneTagList->end(); ++tag) {
		if (tag->_scene && tag->_initialized)
			scenes.push_back(tag->_scene);
	}
	Common::sort(scenes.begin(), scenes.end(), Fullpipe::sceneIdGreater);
	for (Scene *scene : scenes)
		scene->cleanXml();
}

void NGIEngine::autosaveOnQuit() {
	if (usesXMLProject() && _gameLoader && _currentScene)
		saveAutosaveIfEnabled();
}

bool NGIEngine::canSaveGameStateCurrently(Common::U32String *) {
	if (getGameGID() == GID_PILOT7)
		return Pilot7::canSaveGame();

	if (usesXMLProject())
		return _gameLoader && _currentScene && settings().getSaving();
	return _isSaveAllowed;
}

} // End of namespace NGI
