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

#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"
#include "ngi/detection.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/objects.h"
#include "ngi/saveext.h"
#include "ngi/scene.h"
#include "ngi/statics.h"

#include "common/file.h"
#include "common/array.h"
#include "common/list.h"
#include "common/memstream.h"

#include "graphics/thumbnail.h"

namespace NGI {

// Frees a GameVar tree loaded from a savegame. Only the links to the children can be trusted: the
// parent and previous sibling links of ScummVM savegames are wrong (see MfcArchive::writeObject)
static void deleteLoadedVars(GameVar *var) {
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

bool GameLoader::readSavegame(const char *fname) {
	Common::ScopedPtr<Common::InSaveFile> saveFile(g_system->getSavefileManager()->openForLoading(fname));

	if (!saveFile) {
		warning("Cannot open save %s for loading", transCyrillic(fname));
		return false;
	}

	return readSavegame(*saveFile);
}

bool GameLoader::readSavegame(Common::SeekableReadStream &stream) {
	SaveHeader header;

	header.version = stream.readUint32LE();
	stream.read(header.magic, 32);
	header.updateCounter = stream.readUint32LE();
	header.unkField = stream.readUint32LE();
	header.encSize = stream.readUint32LE();

	debugC(3, kDebugLoading, "version: %d magic: %s updateCounter: %d unkField: %d encSize: %d, pos: %d",
			header.version, header.magic, header.updateCounter, header.unkField, header.encSize, (int)stream.pos());

	if (header.version != 48)
		return false;

	_updateCounter = header.updateCounter;

	Common::Array<byte> data(header.encSize);
	stream.read(data.data(), header.encSize);

	// the XML projects write no map table, but an extension block (see SaveExtension)
	const bool xmlProject = g_ngi->usesXMLProject();
	Common::Array<byte> map(800);
	if (!xmlProject)
		stream.read(map.data(), 800);

	SaveExtension extension;
	bool hasExtension = false;
	{
		// the footer is found by the pointer in the last four bytes
		const uint32 extensionPos = stream.pos();
		stream.seek(-4, SEEK_END);
		const uint32 footerPos = stream.readUint32LE();
		stream.seek(extensionPos, SEEK_SET);
		if (footerPos > extensionPos)
			hasExtension = extension.read(stream, footerPos - extensionPos);
		stream.seek(extensionPos, SEEK_SET);
	}

	// a save of another engine version is refused, the save names cannot clash
	if (hasExtension && extension._gameVersion != (uint32)g_ngi->_gameVersion) {
		warning("The save was made by the engine version %u, this one is %d", extension._gameVersion, g_ngi->_gameVersion);
		return false;
	}

	ExtendedSavegameHeader header2;
	if (MetaEngine::readSavegameHeader(&stream, &header2)) {
		g_ngi->setTotalPlayTime(header2.playtime * 1000);
	}

	if (!xmlProject) {
		Common::MemoryReadStream tempStream(map.data(), 800, DisposeAfterUse::NO);
		MfcArchive temp(&tempStream);

		if (_savegameCallback)
			_savegameCallback(&temp, false);
	}

	// Deobfuscate the data
	for (int i = 0; i < header.encSize; i++)
		data[i] -= i & 0x7f;

	Common::MemoryReadStream archiveStream(data.data(), header.encSize, DisposeAfterUse::NO);
	MfcArchive archive(&archiveStream);

	GameVar *var = archive.readClass<GameVar>();

	GameVar *v = _gameVar->getSubVarByName("OBJSTATES");

	if (!v) {
		v = _gameVar->addSubVarAsInt("OBJSTATES", 0);

		if (!v) {
			warning("No state to save");
			delete var;
			return false;
		}
	}

	addVar(var, v);
	// the values are merged into the live tree, the loaded one goes (as in the original)
	if (var)
		deleteLoadedVars(var);


	getGameLoaderInventory()->loadPartial(archive);

	uint32 arrSize = archive.readUint32LE();

	debugC(3, kDebugLoading, "Reading %d infos", arrSize);

	for (uint i = 0; i < arrSize; i++) {

		const uint picAniInfosCount = archive.readUint32LE();
		if (picAniInfosCount)
			debugC(3, kDebugLoading, "Count %d: %d", i, picAniInfosCount);

		_sc2array[i]._picAniInfos.clear();
		_sc2array[i]._picAniInfos.resize(picAniInfosCount);

		for (uint j = 0; j < picAniInfosCount; j++) {
			_sc2array[i]._picAniInfos[j].load(archive);
		}

		_sc2array[i]._isLoaded = false;
	}

	// XML projects: CStateManager and the other managers are saved in sections
	if (xmlProject)
		return g_ngi->readSaveSections(hasExtension ? &extension : nullptr, v);

	getGameLoaderInventory()->recalcItemPos();

	WinPreloadItem preloadItem;

	v = _gameVar->getSubVarByName("OBJSTATES")->getSubVarByName("SAVEGAME");

	if (v) {
		if (g_ngi->_currentScene)
			preloadItem.preloadId1 = g_ngi->_currentScene->_sceneId & 0xffff;
		else
			preloadItem.preloadId1 = 0;

		preloadItem.param = v->getSubVarAsInt("Entrance");
		preloadItem.preloadId2 = 0;
		preloadItem.sceneId = v->getSubVarAsInt("Scene");

		if (_preloadCallback) {
			if (!_preloadCallback(preloadItem, 0))
				return false;
		}

		clearGlobalMessageQueueList1();
		// CSettings::Load: StopAllQueues of the scene of the stack
		if (g_ngi->_gameVersion >= 201501 && g_ngi->_currentScene)
			g_ngi->_currentScene->stopAllQueues();

		if (g_ngi->_currentScene)
			unloadScene(g_ngi->_currentScene->_sceneId);

		g_ngi->_currentScene = nullptr;

		if (_preloadCallback)
			_preloadCallback(preloadItem, 50);

		loadScene(preloadItem.sceneId);

		Command *ex = new Command(preloadItem.sceneId, kCmdMessage, kMsgSetScene, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags = 2;
		ex->_param = preloadItem.param;

		if (_preloadCallback)
			_preloadCallback(preloadItem, 100);

		ex->postMessage();
		return true;
	}

	// GameLoader_readSavegame (44AD10): a state without the SAVEGAME node does not change the scene
	return false;
}

void GameLoader::addVar(GameVar *var, GameVar *subvar) {
	if (var && subvar) {
		int type = var->_varType;
		if (type == subvar->_varType && (!type || type == 1))
			subvar->_value.intValue = var->_value.intValue;

		for (GameVar *v = var->_subVars; v; v = v->_nextVarObj) {
			GameVar *nv = subvar->getSubVarByName(v->_varName.c_str());
			if (!nv) {
				nv = new GameVar;
				nv->_varName = v->_varName;
				nv->_varType = v->_varType;

				subvar->addSubVar(nv);
			}

			addVar(v, nv);
		}
	}
}

void gameLoaderSavegameCallback(MfcArchive *archive, bool mode) {
	if (mode)
		for (int i = 0; i < 200; i++)
			archive->writeUint32LE(g_ngi->_mapTable[i]);
	else
		for (int i = 0; i < 200; i++)
			g_ngi->_mapTable[i] = archive->readUint32LE();
}

bool NGIEngine::loadGam(const char *fname, int scene) {
	_gameLoader.reset(g_ngi->_game->createGameLoader());

	if (!_gameLoader->loadFile(fname))
		return false;

	_currSoundListCount = 0;
	initObjectStates();
	// set_g_messageQueueCallback1(messageQueueCallback1); // substituted with direct call

	addMessageHandlerByIndex(global_messageHandler1, 0, 4);

	_inventory2 = getGameLoaderInventory();

	if (isDemo() && getLanguage() == Common::RU_RUS) {
		_inventory2->addItem(ANI_INV_HAMMER, 1);
	} else {
		_inventory2->setItemFlags(ANI_INV_MAP, 0x10003);
		_inventory2->addItem(ANI_INV_MAP, 1);
	}

	_inventory2->recalcItemPos();

	for (uint i = 0; i < _inventory2->getScene()->_pictureObjects.size(); i++)
		_inventory2->getScene()->_pictureObjects[i]->_picture->MemoryObject::load();

	// _sceneSwitcher = doSetScene; // substituted with direct call
	_gameLoader->_preloadCallback = preloadCallback;
	_gameLoader->_savegameCallback = gameLoaderSavegameCallback;

	_aniMan = findScene(SC_COMMON)->getAniMan();
	_scene2 = nullptr;

	_movTable.reset(_aniMan->countMovements());

	_aniMan->setSpeed(1);

	PictureObject *pic = findScene(SC_INV)->findPictureObjectById(PIC_INV_MENU, 0);

	pic->setFlags(pic->_flags & 0xFFFB);

	// Not used in full game
	//_evalVersionPic = findScene(SC_COMMON)->findPictureObjectById(PIC_CMN_EVAL, 0);

	initMap();
	initCursors();

	setMusicAllowed(_gameLoader->_gameVar->getSubVarAsInt("MUSIC_ALLOWED"));

	if (scene == -1)
		return true;

	if (scene) {
		_gameLoader->loadScene(726);
		_gameLoader->setScene(726, TrubaLeft);

		if (scene != 726)
			_gameLoader->preloadScene(726, getSceneEntrance(scene));
	} else {
		if (_flgPlayIntro) {
			_gameLoader->loadScene(SC_INTRO1);
			_gameLoader->setScene(SC_INTRO1, TrubaUp);
		} else {
			if (g_ngi->isDemo() && g_ngi->getLanguage() == Common::RU_RUS) {
				_gameLoader->loadScene(SC_9);
				_gameLoader->setScene(SC_9, TrubaDown);
			} else {
				_gameLoader->loadScene(SC_1);
				_gameLoader->setScene(SC_1, TrubaLeft);
			}
		}
	}

	if (!_currentScene)
		return false;

	return true;
}

GameProject::GameProject() {
	_field_4 = 0;
	_field_10 = 12;
}

bool GameProject::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "GameProject::load()");

	_field_4 = 0;
	_field_10 = 12;

	if (g_ngi->getGameGID() == GID_MDREAM)
		g_ngi->_gameProjectVersion = 1;
	else
		g_ngi->_gameProjectVersion = file.readUint32LE();

	g_ngi->_pictureScale = file.readUint16LE();
	g_ngi->_scrollSpeed = file.readUint32LE();

	_headerFilename = file.readPascalString();

	debugC(1, kDebugLoading, "_gameProjectVersion = %d", g_ngi->_gameProjectVersion);
	debugC(1, kDebugLoading, "_pictureScale = %d", g_ngi->_pictureScale);
	debugC(1, kDebugLoading, "_scrollSpeed = %d", g_ngi->_scrollSpeed);
	debugC(1, kDebugLoading, "_headerFilename = %s", transCyrillic(_headerFilename));

	_sceneTagList.reset(new SceneTagList());

	_sceneTagList->load(file);

	if (g_ngi->_gameProjectVersion >= 3)
		_field_4 = file.readUint32LE();

	if (g_ngi->_gameProjectVersion >= 5) {
		file.readUint32LE();
		file.readUint32LE();
	}

	return true;
}

GameVar::GameVar() {
	_subVars = nullptr;
	_parentVarObj = nullptr;
	_nextVarObj = nullptr;
	_prevVarObj = nullptr;
	_firstChild = nullptr;
	_varType = 0;
	_value.floatValue = 0;

	_objtype = kObjTypeGameVar;
}

GameVar::~GameVar() {
	if (_varType == 2)
		free(_value.stringValue);

	if (_parentVarObj && !_prevVarObj ) {
		if (_parentVarObj->_subVars == this) {
			_parentVarObj->_subVars = _nextVarObj;
		} else if (_parentVarObj->_firstChild == this) {
			_parentVarObj->_firstChild = _nextVarObj;
		} else {
			_parentVarObj = nullptr;
		}
	}

	if (_prevVarObj)
		_prevVarObj->_nextVarObj = _nextVarObj;

	if (_nextVarObj)
		_nextVarObj->_prevVarObj = _prevVarObj;

	_prevVarObj = nullptr;
	_nextVarObj = nullptr;

	GameVar *s = _subVars;

	while (s) {
		delete s;
		s = _subVars;
	}

	s = _firstChild;

	while (s) {
		delete s;
		s = _firstChild;
	}
}

bool GameVar::load(MfcArchive &file) {
	_varName = file.readPascalString();
	_varType = file.readUint32LE();

	debugCN(6, kDebugLoading, "[%03d] ", file.getLevel());
	for (int i = 0; i < file.getLevel(); i++)
		debugCN(6, kDebugLoading, " ");

	debugCN(6, kDebugLoading, "<%s>: ", transCyrillic(_varName));

	switch (_varType) {
	case 0:
		_value.intValue = file.readUint32LE();
		debugC(6, kDebugLoading, "d --> %d", _value.intValue);
		break;
	case 1:
		_value.intValue = file.readUint32LE(); // FIXME
		debugC(6, kDebugLoading, "f --> %f", _value.floatValue);
		break;
	case 2: {
		Common::String str = file.readPascalString();
		_value.stringValue = (char *)calloc(str.size() + 1, 1);
		Common::strlcpy(_value.stringValue, str.c_str(), str.size() + 1);
		debugC(6, kDebugLoading, "s --> %s", _value.stringValue);
		}
		break;
	default:
		error("Unknown var type: %d (0x%x)", _varType, _varType);
	}

	file.incLevel();
	_parentVarObj = file.readClass<GameVar>();
	_prevVarObj = file.readClass<GameVar>();
	_nextVarObj = file.readClass<GameVar>();
	_firstChild = file.readClass<GameVar>();
	_subVars = file.readClass<GameVar>();
	file.decLevel();

	return true;
}

GameVar *GameVar::getSubVarByName(const Common::String &name) {
	GameVar *sv = nullptr;

	if (_subVars != nullptr) {
		sv = _subVars;
		for (;sv && scumm_stricmp(sv->_varName.c_str(), name.c_str()); sv = sv->_nextVarObj)
			;
	}
	return sv;
}

bool GameVar::setSubVarAsInt(const Common::String &name, int value) {
	GameVar *var = getSubVarByName(name);

	if (var) {
		if (var->_varType == 0) {
			var->_value.intValue = value;

			return true;
		}
		return false;
	}

	var = new GameVar();
	var->_varType = 0;
	var->_value.intValue = value;
	var->_varName = name;

	return addSubVar(var);
}

int GameVar::getSubVarAsInt(const Common::String &name) {
	GameVar *var = getSubVarByName(name);

	if (var)
		return var->_value.intValue;
	else
		return 0;
}

GameVar *GameVar::addSubVarAsInt(const Common::String &name, int value) {
	if (getSubVarByName(name)) {
		return nullptr;
	} else {
		GameVar *var = new GameVar();

		var->_varType = 0;
		var->_value.intValue = value;

		var->_varName = name;

		return (addSubVar(var) != 0) ? var : nullptr;
	}
}

bool GameVar::addSubVar(GameVar *subvar) {
	GameVar *var = _subVars;

	if (var) {
		for (GameVar *i = var->_nextVarObj; i; i = i->_nextVarObj)
			var = i;

		var->_nextVarObj = subvar;
		subvar->_prevVarObj = var;
		subvar->_parentVarObj = this;

		return true;
	} else {
		_subVars = subvar;
		subvar->_parentVarObj = this;

		return true;
	}

	return false;
}

int GameVar::getSubVarsCount() {
	int res;
	GameVar *sub = _subVars;

	for (res = 0; sub; res++)
		sub = sub->_nextVarObj;

	return res;
}

GameVar *GameVar::getSubVarByIndex(int idx) {
	GameVar *sub = _subVars;

	while (idx--) {
		sub = sub->_nextVarObj;

		if (!sub)
			return nullptr;
	}

	return sub;
}

// GameVar_getChildByAttrString (44CA40)
GameVar *GameVar::getChildByAttrString(const char *name, const char *value) {
	for (GameVar *child = _subVars; child; child = child->_nextVarObj) {
		GameVar *attr = child->getAttr(name);

		if (attr && attr->_varType == 2 && !scumm_stricmp(attr->_value.stringValue, value))
			return child;
	}

	return nullptr;
}

// GameVar_getChildByAttrInt (44CAA0)
GameVar *GameVar::getChildByAttrInt(const char *name, int value) {
	for (GameVar *child = _subVars; child; child = child->_nextVarObj) {
		GameVar *attr = child->getAttr(name);

		if (attr && attr->_value.intValue == value)
			return child;
	}

	return nullptr;
}

// GameVar_getAttr (44CCE0)
GameVar *GameVar::getAttr(const char *name) {
	for (GameVar *attr = _firstChild; attr; attr = attr->_nextVarObj) {
		if (!scumm_stricmp(attr->_varName.c_str(), name))
			return attr;
	}

	return nullptr;
}

// GameVar_getAttrAsInt (44CD20)
int GameVar::getAttrAsInt(const char *name) {
	GameVar *attr = getAttr(name);

	if (!attr || attr->_varType != 0)
		return 0;

	return attr->_value.intValue;
}

// GameVar_getAttrAsFloat (44CD40)
double GameVar::getAttrAsFloat(const char *name) {
	GameVar *attr = getAttr(name);

	if (!attr || attr->_varType != 1)
		return 0.0;

	return attr->_value.floatValue;
}

// GameVar_getAttrAsString (44CD70)
const char *GameVar::getAttrAsString(const char *name) {
	GameVar *attr = getAttr(name);

	if (!attr || attr->_varType != 2)
		return nullptr;

	return attr->_value.stringValue;
}

// GameVar_addAttr (44CD90)
bool GameVar::addAttr(GameVar *attr) {
	GameVar *last = _firstChild;

	if (last) {
		for (GameVar *i = last->_nextVarObj; i; i = i->_nextVarObj)
			last = i;

		last->_nextVarObj = attr;
		attr->_prevVarObj = last;
		attr->_parentVarObj = this;

		return true;
	}

	_firstChild = attr;
	attr->_parentVarObj = this;

	return true;
}

// GameVar_setAttrAsInt (44CDD0)
bool GameVar::setAttrAsInt(const char *name, int value) {
	GameVar *attr = getAttr(name);

	if (attr) {
		if (attr->_varType != 0)
			return false;

		attr->_value.intValue = value;

		return true;
	}

	attr = new GameVar();
	attr->_varType = 0;
	attr->_value.intValue = value;
	attr->_varName = name;

	if (addAttr(attr))
		return true;

	delete attr;

	return false;
}

// GameVar_setAttrAsString (44CED0)
bool GameVar::setAttrAsString(const char *name, const char *value) {
	GameVar *attr = getAttr(name);

	if (attr) {
		if (attr->_varType != 2)
			return false;

		free(attr->_value.stringValue);
		attr->_value.stringValue = scumm_strdup(value);

		return true;
	}

	attr = new GameVar();
	attr->_varType = 2;
	attr->_varName = name;
	attr->_value.stringValue = scumm_strdup(value);

	if (addAttr(attr))
		return true;

	delete attr;

	return false;
}

bool PicAniInfo::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "PicAniInfo::load()");

	type = file.readUint32LE();
	objectId = file.readSint16LE();
	padding6 = file.readUint16LE();
	copyId = file.readUint32LE();
	sceneId = file.readUint16LE();
	paddingE = file.readUint16LE();
	ox = file.readSint32LE();
	oy = file.readSint32LE();
	priority = file.readUint32LE();
	staticsId = file.readUint16LE();
	movementId = file.readUint16LE();
	curFrame = file.readUint16LE();
	flags = file.readUint16LE();
	objectFlags = file.readUint32LE();
	targetFrame = file.readUint32LE();

	return true;
}

} // End of namespace NGI
