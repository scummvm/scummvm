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

#include "common/memstream.h"
#include "common/system.h"

#include "graphics/thumbnail.h"
#include "engines/metaengine.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/ngiarchive.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/overrides.h"

namespace NGI {

namespace Popovich {

namespace {

// What the original keeps in the loader beyond the engine class: the tree of popovich.xml (+396),
// the global anis (+412), and per tag (Sc2) the XML file (+48) and the dialog state (+308)
struct GlobalAni {
	AniObject *_ani;
	Scene *_scene;
	int _flags;
};

struct LoaderState {
	GameVar *_projectVar = nullptr;
	Common::Array<GlobalAni> _globalAnis;
	Common::HashMap<int, Common::String> _sceneFiles;
	Common::HashMap<int, GameVar *> _dialogVars;
};

LoaderState *g_state = nullptr;

LoaderState &loaderState() {
	if (!g_state)
		g_state = new LoaderState();

	return *g_state;
}

const char *kHeaderName = "gameobj.h";

// GameVar_findSubVarByAttrString (439420): the first child with a string attribute of that value
GameVar *findChildByAttrString(GameVar *var, const char *attrName, const char *value) {
	if (!var)
		return nullptr;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		GameVar *attr = child->getAttr(attrName);

		// the original reads the value as a string of any attribute
		if (attr && attr->_varType == 2 && !scumm_stricmp(attr->_value.stringValue, value))
			return child;
	}

	return nullptr;
}

// GameVar_findSubVarByAttrInt (439480)
GameVar *findChildByAttrInt(GameVar *var, const char *attrName, int value) {
	if (!var)
		return nullptr;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		GameVar *attr = child->getAttr(attrName);

		if (attr && attr->_value.intValue == value)
			return child;
	}

	return nullptr;
}

// GameVar_ctorCopy (438E80): the attributes always, the children and the next nodes as asked
GameVar *copyVar(const GameVar *source, bool children, bool siblings) {
	GameVar *copy = new GameVar();

	copy->_varName = source->_varName;
	copy->_varType = source->_varType;

	if (source->_varType == 2)
		copy->_value.stringValue = scumm_strdup(source->_value.stringValue);
	else
		copy->_value = source->_value;

	if (source->_firstChild) {
		copy->_firstChild = copyVar(source->_firstChild, true, true);

		for (GameVar *attr = copy->_firstChild; attr; attr = attr->_nextVarObj)
			attr->_parentVarObj = copy;
	}

	if (children && source->_subVars) {
		copy->_subVars = copyVar(source->_subVars, true, true);

		for (GameVar *child = copy->_subVars; child; child = child->_nextVarObj)
			child->_parentVarObj = copy;
	}

	if (siblings && source->_nextVarObj) {
		copy->_nextVarObj = copyVar(source->_nextVarObj, children, true);
		copy->_nextVarObj->_prevVarObj = copy;
	}

	return copy;
}

// GameVar_createInt (439310)
GameVar *createIntVar(const char *name, int value) {
	GameVar *var = new GameVar();

	var->_varName = name;
	var->_varType = 0;
	var->_value.intValue = value;

	return var;
}

// Frees a GameVar tree loaded from a savegame: only the links to the children can be trusted
void deleteLoadedVars(GameVar *var) {
	GameVar *child = var->_subVars;

	var->_subVars = nullptr;
	var->_firstChild = nullptr;
	var->_parentVarObj = var->_prevVarObj = var->_nextVarObj = nullptr;

	while (child) {
		GameVar *next = child->_nextVarObj;

		deleteLoadedVars(child);
		child = next;
	}

	delete var;
}

// CArray<Sc2>::SetSize (447840): a moved record must not take its motion controller with it
void appendSc2(GameLoader *loader, const Sc2 &record) {
	Common::Array<MotionController *> controllers;

	for (uint i = 0; i < loader->_sc2array.size(); i++) {
		controllers.push_back(loader->_sc2array[i]._motionController);
		loader->_sc2array[i]._motionController = nullptr;
	}

	loader->_sc2array.push_back(record);

	for (uint i = 0; i < controllers.size(); i++)
		loader->_sc2array[i]._motionController = controllers[i];
}

// a SceneTag of the project list (SceneTagList_add 42E850, SceneTagList_addScene 42E7E0)
void appendSceneTag(int sceneId, Scene *scene) {
	GameProject *project = g_ngi->_gameProject;

	if (!project->_sceneTagList)
		project->_sceneTagList.reset(new SceneTagList());

	// the tag owns its scene: the copy of a tag with one would delete it
	project->_sceneTagList->push_back(SceneTag());

	SceneTag &tag = project->_sceneTagList->back();

	tag._sceneId = sceneId;
	tag._scene = scene;
}

} // End of anonymous namespace

// openArchive (43BCB0): the library becomes the current one (NGIArchive does it)
NGIArchive *openArchive(const Common::String &fileName) {
	return makeNGIArchive(Common::Path(fileName));
}

// GameLoader_loadXml (446E40)
bool GameLoader_loadXml(GameLoader *loader, const Common::Path &fileName) {
	// the data of the old tags
	for (uint i = 0; i < loader->_sc2array.size(); i++) {
		Sc2 &record = loader->_sc2array[i];

		record._defPicAniInfos.clear();
		record._picAniInfos.clear();
		delete record._motionController;
		record._motionController = nullptr;
		record._data1.clear();
		record._entranceData.clear();
	}

	delete loaderState()._projectVar;
	loaderState()._projectVar = nullptr;

	delete loader->_gameVar;
	loader->_gameVar = nullptr;

	loaderState()._projectVar = var_loadXml(fileName, kHeaderName);

	if (!loaderState()._projectVar)
		return false;

	GameProject *project = new GameProject();

	loader->_gameProject.reset(project);
	project->_sceneTagList.reset(new SceneTagList());
	project->_objectIds.load(kHeaderName);
	g_ngi->_gameProject = project;

	loader->_gameName = loaderState()._projectVar->getAttrAsString("title") ? loaderState()._projectVar->getAttrAsString("title") : "";

	for (GameVar *child = loaderState()._projectVar->_subVars; child; child = child->_nextVarObj) {
		if (child->_varName == "SCENE") {
			static_cast<Loader *>(loader)->createSceneFromXml(child);
		} else if (child->_varName == "PASSAGE") {
			loader->addPreloadItem(PreloadItem_createFromXml(child));
		} else if (child->_varName == "INTERACTIONS") {
			static_cast<Loader *>(loader)->loadInteractionsXml(child);
		} else if (child->_varName == "INVENTORY") {
			static_cast<Loader *>(loader)->loadInventoryXml(child);
		} else if (child->_varName == "LOGIC") {
			loader->_gameVar = copyVar(child, true, false);
		} else if (child->_varName == "INPUTCONTROLLER") {
			CursorController_loadXml(inputController(loader), child);
		}
	}

	loader->_heroId = loaderState()._projectVar->getAttrAsInt("nIdHero");
	loader->_heroSceneId = loaderState()._projectVar->getAttrAsInt("nIdHeroscene");

	BehaviorController_resetSceneVars(loaderState()._projectVar);

	if (!loader->_gameVar)
		loader->_gameVar = createIntVar("LOGIC", 0);

	return true;
}

// GameLoader_loadSceneXml (447280)
bool GameLoader_loadSceneXml(GameLoader *loader, int sceneId) {
	SceneTag *tag;
	const int index = loader->getSceneTagBySceneId(sceneId, &tag);

	if (index < 0)
		return false;

	Sc2 &record = loader->_sc2array[index];

	if (record._scene)
		return true;

	if (!loaderState()._sceneFiles.contains(record._sceneId))
		return false;

	GameVar *root = var_loadXml(Common::Path(loaderState()._sceneFiles[record._sceneId]), kHeaderName);

	// the original does not test the tree
	if (!root)
		return false;

	openArchive(genNlFileName(sceneId));
	static_cast<Loader *>(loader)->createSceneFromXml(root);
	BehaviorController_addSceneVar(loader->_sc2array[index]._sceneId, root);
	CursorController_loadContextXml(inputController(loader), loader->_sc2array[index]._sceneId, root);
	static_cast<PopScene *>(loader->_sc2array[index]._scene)->setLibHandle(g_ngi->_currArchive);

	delete root;

	return true;
}

// GameLoader_getOrLoadScene (4473B0)
Scene *GameLoader_getOrLoadScene(GameLoader *loader, int sceneId) {
	SceneTag *tag;
	const int index = loader->getSceneTagBySceneId(sceneId, &tag);

	if (index < 0)
		return nullptr;

	if (loader->_sc2array[index]._scene) {
		if (!loader->_sc2array[index]._isLoaded)
			GameLoader_loadScene(loader, sceneId);
	} else {
		if (loaderState()._sceneFiles.contains(loader->_sc2array[index]._sceneId))
			GameLoader_loadSceneXml(loader, sceneId);

		GameLoader_loadScene(loader, sceneId);
	}

	return loader->_sc2array[index]._scene;
}

// GameLoader_loadScene (444D20)
bool GameLoader_loadScene(GameLoader *loader, int sceneId) {
	SceneTag *tag;
	const int index = loader->getSceneTagBySceneId(sceneId, &tag);

	if (index < 0)
		return false;

	if (!tag->_scene) {
		if (loaderState()._sceneFiles.contains(loader->_sc2array[index]._sceneId))
			GameLoader_loadSceneXml(loader, sceneId);
		else
			tag->loadScene();
	}

	if (!tag->_scene)
		return false;

	tag->_scene->init();

	Sc2 &record = loader->_sc2array[index];

	loader->applyPicAniInfos(tag->_scene, record._defPicAniInfos);
	loader->applyPicAniInfos(tag->_scene, record._picAniInfos);

	record._scene = tag->_scene;

	DialogController *dialogs = tag->_scene->_dialogs;

	if (dialogs && loaderState()._dialogVars.contains(record._sceneId) && loaderState()._dialogVars[record._sceneId])
		dialogs->loadState(loaderState()._dialogVars[record._sceneId]);

	// the project lists a scene as loaded for findLoadedScene
	tag->_initialized = true;
	record._isLoaded = true;

	return true;
}

// GameLoader_unloadScene (444C60): the motion controller goes with the scene, XML makes it again
bool GameLoader_unloadScene(GameLoader *loader, int sceneId) {
	SceneTag *tag;
	const int index = loader->getSceneTagBySceneId(sceneId, &tag);

	if (index < 0)
		return false;

	if (loader->_sc2array[index]._isLoaded)
		GameLoader_saveScenePicAniInfos(loader, sceneId);

	Sc2 &record = loader->_sc2array[index];

	if (record._motionController) {
		record._motionController->detachAllObjects();
		delete record._motionController;
		record._motionController = nullptr;
	}

	delete tag->_scene;
	tag->_scene = nullptr;
	tag->_initialized = false;

	record._isLoaded = false;
	record._scene = nullptr;

	return true;
}

// GameLoader_setScene (446540)
bool GameLoader_setScene(GameLoader *loader, int sceneId, int entranceId, bool fromSave) {
	SceneTag *tag;
	const int index = loader->getSceneTagBySceneId(sceneId, &tag);

	if (index < 0 || !loader->_sc2array[index]._isLoaded)
		return false;

	Sc2 &record = loader->_sc2array[index];

	InteractionController_sortInteractions(loader->_interactionController, sceneId);

	if (record._entranceData.empty()) {
		g_ngi->_currentScene = tag->_scene;
		return true;
	}

	const Entrance *entrance = nullptr;

	for (uint i = 0; i < record._entranceData.size(); i++) {
		if (record._entranceData[i]._id == entranceId) {
			entrance = &record._entranceData[i];
			break;
		}
	}

	if (!entrance)
		return false;

	GameVar *state = loader->_gameVar->getSubVarByName("SAVEGAME");

	if (!state)
		state = loader->_gameVar->addSubVarAsInt("SAVEGAME", 0);

	if (state)
		state->setAttrAsInt("nIdEntrance", entranceId);

	GameLoader_attachGlobalAnis(loader, record._scene);

	for (uint i = 0; i < record._scene->_renderableAnis.size(); i++) {
		AniObject *ani = record._scene->_renderableAnis[i];

		// an animation without a state starts with its first statics
		if (!ani->currMovement() && !ani->currStatics() && !ani->_staticsList.empty())
			ani->setCurStatics(ani->_staticsList[0]);
	}

	BehaviorController_initBehavior(g_ngi->_behaviorManager.get(), record._scene);
	CursorController_setScene(inputController(loader), record._sceneId);

	// the entrance callback of the loader (+356) is doSetScene
	if (!g_ngi->doSetScene(*entrance))
		return false;

	g_ngi->_msgObjectId2 = -1;
	g_ngi->_msgY = -1;
	g_ngi->_msgX = -1;
	g_ngi->_msgId = 0;
	g_ngi->_currentScene = tag->_scene;

	Scene *scene = g_ngi->_currentScene;
	MessageQueue *queue = static_cast<Loader *>(loader)->entranceQueue(scene, *entrance, fromSave);

	if (queue) {
		MessageQueue *copy = new MessageQueue(queue, 0, 0);
		AniObject *hero = scene->findAniObjectByCopy(loader->_heroId);

		if (hero) {
			hero->setFlags(hero->_flags | 0x100);

			Command *command = new Command(hero->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

			command->_z = 256;
			command->_messageNum = 0;
			command->_excFlags |= 3;
			copy->addCommandToEnd(command);
		}

		static_cast<Loader *>(loader)->finishEntranceQueue(copy);

		copy->setFlags(copy->getFlags() | 1);

		if (!copy->run(nullptr)) {
			delete copy;
			return false;
		}
	} else {
		AniObject *hero = scene->findAniObjectByCopy(loader->_heroId);

		if (hero)
			hero->setFlags(hero->_flags & 0xFEFF);
	}

	return true;
}

// GameLoader_preloadScene (445F00)
bool GameLoader_preloadScene(GameLoader *loader, int sceneId, int entranceId) {
	if (loader->_preloadSceneId != sceneId || loader->_preloadEntranceId != entranceId) {
		loader->_preloadSceneId = sceneId;
		loader->_preloadEntranceId = entranceId;
		return true;
	}

	int found = -1;

	for (uint i = 0; i < loader->_preloadItems.size(); i++) {
		if (loader->_preloadItems[i].preloadId1 == sceneId && loader->_preloadItems[i].preloadId2 == entranceId) {
			found = i;
			break;
		}
	}

	if (found == -1) {
		loader->_preloadSceneId = 0;
		loader->_preloadEntranceId = 0;
		return false;
	}

	WinPreloadItem &item = loader->_preloadItems[found];
	bool result = true;

	if (loader->_preloadCallback) {
		result = loader->_preloadCallback(item, 0);

		if (!result)
			return false;
	}

	if (g_ngi->_currentScene && g_ngi->_currentScene->_sceneId == sceneId)
		g_ngi->_currentScene = nullptr;

	GameLoader_detachGlobalAnis(loader);
	BehaviorController_initBehavior(g_ngi->_behaviorManager.get(), nullptr);
	GameLoader_saveScenePicAniInfos(loader, sceneId);
	clearGlobalMessageQueueList1();
	GameLoader_unloadScene(loader, sceneId);

	if (loader->_preloadCallback)
		loader->_preloadCallback(item, 50);

	GameLoader_loadScene(loader, item.sceneId);
	static_cast<PopScene *>(GameLoader_getOrLoadScene(loader, item.sceneId))->initAnisSecond();

	Command *command = new Command(item.sceneId, kCmdMessage, kMsgSetScene, 0, 0, 0, 1, 0, 0, 0);

	command->_excFlags = 2;
	command->_param = item.param;

	loader->_preloadSceneId = 0;
	loader->_preloadEntranceId = 0;

	if (loader->_preloadCallback)
		loader->_preloadCallback(item, 100);

	command->postMessage();

	return result;
}

// GameLoader_updateContent (4468D0)
bool GameLoader_updateContent(GameLoader *loader, int counterdiff) {
	if (g_ngi->_currentScene) {
		g_ngi->_currentScene->update(counterdiff);
		soundLists_updatePanAll();
		g_ngi->_behaviorManager->update();
		CursorController_update(inputController(loader));

		loader->_updateCounter++;
		loader->_exCommand._cmd = kCmdMessage;
		loader->_exCommand._messageNum = kMsgUpdate;

		// GameLoader_updateContent (442970): the frame message carries the elapsed time
		if (g_ngi->usesEngine2006())
			loader->_exCommand._param = counterdiff;

		loader->_exCommand._excFlags = 0;
		loader->_exCommand.postMessage();
	}

	processMessages();

	if (loader->_preloadSceneId) {
		processMessages();
		return GameLoader_preloadScene(loader, loader->_preloadSceneId, loader->_preloadEntranceId);
	}

	return true;
}

// GameLoader_saveScenePicAniInfos (4453B0): and the state of the dialogs of the scene
bool GameLoader_saveScenePicAniInfos(GameLoader *loader, int sceneId) {
	SceneTag *tag;
	const int index = loader->getSceneTagBySceneId(sceneId, &tag);

	if (index < 0)
		return false;

	Sc2 &record = loader->_sc2array[index];

	if (!record._isLoaded || !tag->_scene)
		return false;

	record._picAniInfos = loader->savePicAniInfos(tag->_scene, 0, 128);

	DialogController *dialogs = tag->_scene->_dialogs;

	if (dialogs) {
		delete loaderState()._dialogVars[record._sceneId];

		GameVar *state = new GameVar();

		dialogs->saveState(state);
		loaderState()._dialogVars[record._sceneId] = state;
	}

	return true;
}

// GameLoader_addVar (4458C0): the saved tree goes into the live one, children are found by an
// attribute (the first one) or else by name
void GameLoader_addVar(GameVar *var, GameVar *subvar) {
	if (!var || !subvar)
		return;

	if (var->_varType == subvar->_varType && var->_varType <= 1)
		subvar->_value.intValue = var->_value.intValue;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		GameVar *attr = child->_firstChild;
		GameVar *found;

		if (attr && attr->_varType == 2)
			found = findChildByAttrString(subvar, attr->_varName.c_str(), attr->_value.stringValue);
		else if (attr && attr->_varType == 0)
			found = findChildByAttrInt(subvar, attr->_varName.c_str(), attr->_value.intValue);
		else
			found = subvar->getSubVarByName(child->_varName);

		if (!found) {
			found = new GameVar();
			found->_varName = child->_varName;
			found->_varType = child->_varType;
			subvar->addSubVar(found);
		}

		GameLoader_addVar(child, found);
	}
}

// GameLoader_writeSavegame (445510): the logic tree, the inventory and the scene states
bool GameLoader_writeSavegame(GameLoader *loader, Scene *scene, const char *fileName, const Common::String &description,
		bool isAutosave) {
	GameVar *state = loader->_gameVar->getSubVarByName("SAVEGAME");

	if (!state) {
		state = loader->_gameVar->addSubVarAsInt("SAVEGAME", 0);

		if (!state)
			return false;
	}

	state->setAttrAsInt("nIdScene", scene->_sceneId);
	GameLoader_saveScenePicAniInfos(loader, scene->_sceneId);

	SaveHeader header;

	memset(&header, 0, sizeof(header));
	header.version = 48;
	Common::strcpy_s(header.magic, "QuestWorks Savegame");
	header.updateCounter = loader->_updateCounter;
	header.unkField = 1;

	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	MfcArchive archive(&stream);

	// the tree is written as a root
	GameVar *root = loader->_gameVar;
	GameVar *next = root->_nextVarObj;
	GameVar *prev = root->_prevVarObj;
	GameVar *parent = root->_parentVarObj;

	root->_parentVarObj = nullptr;
	root->_nextVarObj = nullptr;
	root->_prevVarObj = nullptr;
	archive.writeObject(root);
	root->_parentVarObj = parent;
	root->_nextVarObj = next;
	root->_prevVarObj = prev;

	loader->_inventory.savePartial(archive);

	archive.writeUint32LE(loader->_sc2array.size());

	for (uint i = 0; i < loader->_sc2array.size(); i++) {
		Sc2 &record = loader->_sc2array[i];

		archive.writeUint32LE(record._picAniInfos.size());

		for (uint j = 0; j < record._picAniInfos.size(); j++)
			record._picAniInfos[j].save(archive);

		GameVar *dialogs = loaderState()._dialogVars.contains(record._sceneId) ? loaderState()._dialogVars[record._sceneId] : nullptr;

		if (dialogs && dialogs->_subVars) {
			archive.writeUint32LE(1);
			archive.writeObject(dialogs);
		} else {
			archive.writeUint32LE(static_cast<uint32>(-1));
		}
	}

	header.encSize = stream.size();

	// GameLoader_encryptSavegame (446CE0)
	for (int i = 0; i < header.encSize; i++)
		stream.getData()[i] += i & 0x7f;

	Common::OutSaveFile *saveFile = g_system->getSavefileManager()->openForSaving(fileName);

	if (!saveFile) {
		warning("Cannot open file for writing: %s", transCyrillic(fileName));
		return false;
	}

	saveFile->writeUint32LE(header.version);
	saveFile->write(header.magic, 32);
	saveFile->writeUint32LE(header.updateCounter);
	saveFile->writeUint32LE(header.unkField);
	saveFile->writeUint32LE(header.encSize);
	saveFile->write(stream.getData(), stream.size());

	// the footer that ScummVM reads for the list of the saves, as GameLoader::writeSavegame
	uint headerPos = saveFile->pos();
	ExtendedSavegameHeader header2;

	Common::strcpy_s(header2.id, "SVMCR");
	header2.version = NGI_SAVEGAME_VERSION;

	TimeDate curTime;
	g_system->getTimeAndDate(curTime);

	header2.date = ((curTime.tm_mday & 0xFF) << 24) | (((curTime.tm_mon + 1) & 0xFF) << 16) | ((curTime.tm_year + 1900) & 0xFFFF);
	header2.time = ((curTime.tm_hour & 0xFF) << 8) | ((curTime.tm_min) & 0xFF);
	header2.playtime = g_ngi->getTotalPlayTime() / 1000;

	saveFile->write(header2.id, 6);
	saveFile->writeByte(header2.version);
	saveFile->writeUint32LE(header2.date);
	saveFile->writeUint16LE(header2.time);
	saveFile->writeUint32LE(header2.playtime);

	Common::String desc(description.c_str(), MIN(255u, description.size()));

	saveFile->writeByte(desc.size());
	saveFile->writeString(desc);
	saveFile->writeByte(isAutosave);

	// the thumbnail draws the scene: the screen is put back, the original draws nothing here
	Graphics::Surface shown;
	Graphics::Surface *screen = g_system->lockScreen();

	shown.copyFrom(*screen);
	g_system->unlockScreen();

	g_ngi->_currentScene->render();

	Graphics::saveThumbnail(*saveFile);

	g_system->copyRectToScreen(shown.getPixels(), shown.pitch, 0, 0, shown.w, shown.h);
	shown.free();

	saveFile->writeUint32LE(headerPos);
	saveFile->finalize();

	delete saveFile;

	return true;
}

// GameLoader_readSavegame (4459E0): the tree, the inventory and the states of the scenes are read,
// then the scene of the save is loaded as by a preload
bool GameLoader_readSavegame(GameLoader *loader, Common::SeekableReadStream &stream) {
	GameLoader_detachGlobalAnis(loader);
	BehaviorController_initBehavior(g_ngi->_behaviorManager.get(), nullptr);

	SaveHeader header;

	header.version = stream.readUint32LE();
	stream.read(header.magic, 32);
	header.updateCounter = stream.readUint32LE();
	header.unkField = stream.readUint32LE();
	header.encSize = stream.readUint32LE();

	if (header.version != 48)
		return false;

	loader->_updateCounter = header.updateCounter;

	Common::Array<byte> data(header.encSize);

	stream.read(data.data(), header.encSize);

	ExtendedSavegameHeader header2;

	if (MetaEngine::readSavegameHeader(&stream, &header2))
		g_ngi->setTotalPlayTime(header2.playtime * 1000);

	// GameLoader_decryptSavegame (446D40)
	for (int i = 0; i < header.encSize; i++)
		data[i] -= i & 0x7f;

	Common::MemoryReadStream archiveStream(data.data(), header.encSize, DisposeAfterUse::NO);
	MfcArchive archive(&archiveStream);

	GameVar *var = archive.readClass<GameVar>();
	GameVar *state = var ? var->getSubVarByName("SAVEGAME") : nullptr;

	if (!state) {
		if (var)
			deleteLoadedVars(var);

		return false;
	}

	const int sceneId = state->getAttrAsInt("nIdScene");
	const int entranceId = state->getAttrAsInt("nIdEntrance");

	GameLoader_addVar(var, loader->_gameVar);
	deleteLoadedVars(var);

	loader->_inventory.loadPartial(archive);

	const uint count = archive.readUint32LE();

	for (uint i = 0; i < count && i < loader->_sc2array.size(); i++) {
		Sc2 &record = loader->_sc2array[i];
		const uint picAniInfosCount = archive.readUint32LE();

		record._picAniInfos.clear();
		record._picAniInfos.resize(picAniInfosCount);

		for (uint j = 0; j < picAniInfosCount; j++)
			record._picAniInfos[j].load(archive);

		if (archive.readUint32LE() == 1) {
			delete loaderState()._dialogVars[record._sceneId];
			loaderState()._dialogVars[record._sceneId] = archive.readClass<GameVar>();
		}

		record._isLoaded = false;
	}

	loader->_inventory.recalcItemPos();

	WinPreloadItem item;

	item.preloadId1 = g_ngi->_currentScene ? static_cast<uint16>(g_ngi->_currentScene->_sceneId) : 0;
	item.preloadId2 = 0;
	item.sceneId = static_cast<uint16>(sceneId);
	item.param = static_cast<uint16>(entranceId);

	if (loader->_preloadCallback && !loader->_preloadCallback(item, 0))
		return false;

	clearGlobalMessageQueueList1();

	if (g_ngi->_currentScene)
		GameLoader_unloadScene(loader, g_ngi->_currentScene->_sceneId);

	g_ngi->_currentScene = nullptr;

	if (loader->_preloadCallback)
		loader->_preloadCallback(item, 50);

	GameLoader_loadScene(loader, item.sceneId);

	Command *command = new Command(item.sceneId, kCmdMessage, kMsgSetScene, 0, 0, 0, 1, 0, 0, 0);

	command->_excFlags = 2;
	command->_param = item.param;

	if (loader->_preloadCallback)
		loader->_preloadCallback(item, 100);

	command->postMessage();

	return true;
}

// GameLoader_addScene (444850): the tag of a scene that was made in the code
void GameLoader_addScene(GameLoader *loader, Scene *scene) {
	Sc2 record;

	record._sceneId = scene->_sceneId;
	record._scene = scene;
	record._motionController = new MctlCompound();

	appendSc2(loader, record);
	loaderState()._sceneFiles[scene->_sceneId] = Common::String::format("sc%08i.xml", static_cast<uint16>(scene->_sceneId));

	appendSceneTag(scene->_sceneId, scene);

	// the record was copied, the controller belongs to the array now
	record._motionController = nullptr;
}

// GameLoader_addSceneTagByFile (444B00)
void GameLoader_addSceneTagByFile(GameLoader *loader, int sceneId, const char *fileName) {
	Sc2 record;

	record._sceneId = sceneId;
	record._isLoaded = false;

	appendSc2(loader, record);
	loaderState()._sceneFiles[sceneId] = fileName;

	appendSceneTag(sceneId, nullptr);
}

// GameLoader_getSceneTag (444C10)
Sc2 *GameLoader_getSceneTag(GameLoader *loader, int sceneId) {
	return loader->getSc2BySceneId(sceneId);
}

// GameLoader_getGameVar (446890)
GameVar *GameLoader_getGameVar() {
	return loaderState()._projectVar;
}

// GameLoader_getUserDataVar (4477C0)
GameVar *GameLoader_getUserDataVar() {
	return loaderState()._projectVar ? loaderState()._projectVar->getSubVarByName("USERDATA") : nullptr;
}

// GameLoader_freeSc2Extra (4477E0): the saved dialog states of all the scenes
void GameLoader_freeSc2Extra(GameLoader *loader) {
	for (Common::HashMap<int, GameVar *>::iterator it = loaderState()._dialogVars.begin(); it != loaderState()._dialogVars.end(); ++it) {
		delete it->_value;
		it->_value = nullptr;
	}
}

// GameLoader_dtor_ (443F90): the scenes go, then what the original keeps in the loader
void GameLoader_dtor_(GameLoader *loader) {
	for (uint i = 0; i < loader->_sc2array.size(); i++) {
		Sc2 &record = loader->_sc2array[i];

		if (record._scene) {
			record._isLoaded = false;
			GameLoader_unloadScene(loader, record._sceneId);
		}
	}

	GameLoader_freeSc2Extra(loader);
	loaderState()._dialogVars.clear();
	loaderState()._sceneFiles.clear();

	delete g_state;
	g_state = nullptr;
}

// GameLoader_addGlobalAni (447460)
bool GameLoader_addGlobalAni(GameLoader *loader, int sceneId, int aniId, int flags) {
	Scene *scene = GameLoader_getOrLoadScene(loader, sceneId);

	if (!scene)
		return false;

	AniObject *ani = scene->findAniObjectByCopy(aniId);

	if (!ani)
		return false;

	GlobalAni entry;

	entry._ani = ani;
	entry._scene = scene;
	entry._flags = flags;
	loaderState()._globalAnis.push_back(entry);

	return true;
}

// GameLoader_detachGlobalAnis (447660)
void GameLoader_detachGlobalAnis(GameLoader *loader) {
	for (uint i = 0; i < loaderState()._globalAnis.size(); i++) {
		GlobalAni &entry = loaderState()._globalAnis[i];

		if (entry._scene) {
			entry._scene->removeAni(entry._ani);
			entry._scene = nullptr;
		}
	}
}

// GameLoader_attachGlobalAnis (4476B0)
void GameLoader_attachGlobalAnis(GameLoader *loader, Scene *scene) {
	for (uint i = 0; i < loaderState()._globalAnis.size(); i++) {
		GlobalAni &entry = loaderState()._globalAnis[i];

		if (entry._scene) {
			entry._scene->removeAni(entry._ani);
			entry._scene = nullptr;
		}

		if (entry._flags & 1) {
			AniObject *ani = entry._ani;

			ani->setPos(0, 0);
			ani->clearFlags();
			ani->_callback2 = nullptr;
			ani->_callback1 = nullptr;
			ani->_shadowsOn = 1;
			ani->setFlags(0);
		}

		scene->addStaticAni(entry._ani, true);
		entry._scene = scene;
	}
}

// GameLoader_findGlobalAniById (447770)
AniObject *GameLoader_findGlobalAniById(GameLoader *loader, int aniId) {
	for (uint i = 0; i < loaderState()._globalAnis.size(); i++) {
		if (static_cast<uint16>(loaderState()._globalAnis[i]._ani->_id) == aniId)
			return loaderState()._globalAnis[i]._ani;
	}

	return nullptr;
}

// the logic variables: children of the logic tree (this+400) with the attribute "name" (449500)
static GameVar *findLogicVar(const char *name) {
	GameLoader *loader = g_ngi->_gameLoader.get();

	return findChildByAttrString(loader ? loader->_gameVar : nullptr, "name", name);
}

int logicVar_inc(const char *name) {
	GameVar *var = findLogicVar(name);

	if (!var)
		return 0;

	return ++var->_value.intValue;
}

int logicVar_dec(const char *name) {
	GameVar *var = findLogicVar(name);

	if (!var)
		return 0;

	return --var->_value.intValue;
}

void logicVar_set(const char *name, int value) {
	GameVar *var = findLogicVar(name);

	if (var)
		var->_value.intValue = value;
}

int logicVar_get(const char *name) {
	GameVar *var = findLogicVar(name);

	return var ? var->_value.intValue : 0;
}

int logicVar_getState(const char *name, const char *state) {
	GameVar *var = findLogicVar(name);
	GameVar *stateVar = findChildByAttrString(var, "name", state);

	if (var && stateVar)
		return stateVar->getAttrAsInt("value");

	return 0;
}

} // End of namespace Popovich

} // End of namespace NGI
