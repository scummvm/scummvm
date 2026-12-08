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

#include "common/archive.h"
#include "common/compression/unzip.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/file.h"
#include "common/formats/xmlparser.h"
#include "common/fs.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/debugger.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/map.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/inventory.h"
#include "ngi/sceneobjects.h"
#include "ngi/fullpipe/mobile/tremble.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/detection.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/ngiarchive.h"
#include "ngi/objects.h"
#include "ngi/utils.h"
#include "ngi/xmlnode.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/catalog.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/notebook.h"
#include "ngi/fullpipe/mobile/statemanager.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/objhelper.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"
#include "ngi/fullpipe/mobile/splashscreen.h"
#include "ngi/fullpipe/mobile/waitscreen.h"
#include "ngi/preloadmanager.h"
#include "ngi/fullpipe/mobile/hintmanager.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/mobile/noactionlogger.h"

namespace NGI {

bool ObjectIdList::load(const Common::Path &path) {
	Common::File file;
	if (!file.open(path))
		return false;

	while (!file.eos() && !file.err()) {
		const Common::String line = file.readLine();
		if (!line.hasPrefix("#define"))
			continue;

		const char *name = line.c_str() + 7;
		while (*name == ' ' || *name == '\t')
			++name;
		const char *value = name;
		while (*value && *value != ' ' && *value != '\t')
			++value;
		if (name == value || !*value)
			continue;

		const Common::String symbol(name, value);
		if (!_ids.contains(symbol))
			_ids[symbol] = strtoul(value, nullptr, 10);
	}
	return !file.err();
}

bool ObjectIdList::findId(const Common::String &symbol, uint32 &id) const {
	const auto entry = _ids.find(symbol);
	if (entry == _ids.end())
		return false;
	id = entry->_value;
	return true;
}

// CIDList::FindId (1054D8): an unknown name gives 0 and a log line (sub_105008, level 4)
uint32 ObjectIdList::find(const char *symbol) const {
	uint32 id = 0;
	if (!findId(symbol, id))
		debugC(4, kDebugXML, "ID not found in ID list: %s", symbol);
	return id;
}

Common::String ObjectIdList::findName(uint32 id) const {
	// CIDList searches its symbol table in name order when IDs have aliases.
	Common::String name;
	for (const auto &entry : _ids) {
		if (entry._value == id && (name.empty() || entry._key < name))
			name = entry._key;
	}
	return name;
}

namespace {

class XMLWalkParser : public Common::XMLParser {
public:
	explicit XMLWalkParser(GameVar &walkData) : _walkData(walkData) {}

private:
	GameVar &_walkData;
	GameVar *_object = nullptr;
	GameVar *_ladder = nullptr;

	CUSTOM_XML_PARSER(XMLWalkParser) {
		XML_KEY(DATA)
		KEY_END()
	} PARSER_END()

	bool parserCallback_DATA(ParserNode *) { return true; }

	bool handleUnknownKey(ParserNode *node) override {
		const ParserNode *parent = getParentNode(node);
		if (!parent)
			return false;
		node->layout = parent->layout;
		node->ignore = parent->ignore;
		if (node->ignore || node->depth == 1)
			return true;

		if (node->depth == 2 && (node->name == "Test_walk" || node->name == "Test_Ladder")) {
			// One variable per object: ANI_MAN has Test_Ladder (CMctlLadder) and then Test_walk (CMctlGraph)
			GameVar *object = _walkData.getSubVarByName(parent->name);
			if (!object)
				object = _walkData.addSubVarAsInt(parent->name, 0);
			if (!object)
				return false;
			if (node->name == "Test_Ladder") {
				_ladder = object->addSubVarAsInt("Test_Ladder", 0);
				return _ladder != nullptr;
			}
			_object = object;
			return true;
		}
		if (node->depth == 3 && parent->name == "Test_Ladder") {
			GameVar *direction = _ladder->addSubVarAsInt(node->name, 0); // Up / Down
			if (!direction)
				return false;
			for (const auto &attr : node->values)
				direction->setSubVarAsInt(attr._key, atoi(attr._value.c_str()));
		}
		if (node->depth == 3 && parent->name == "Test_walk") {
			GameVar *direction = _object->addSubVarAsInt(node->name, 0);
			if (!direction)
				return false;
			for (const auto &attr : node->values)
				direction->setSubVarAsInt(attr._key, atoi(attr._value.c_str()));
		}
		node->ignore = true;
		return true;
	}
};

// data.xml PASSAGES (CLift::OnGo): kept as preload items of the Windows game
class XMLPassageParser : public Common::XMLParser {
public:
	XMLPassageParser(PreloadItems &items, const ObjectIdList &ids) : _items(items), _ids(ids) {}

private:
	PreloadItems &_items;
	const ObjectIdList &_ids;

	CUSTOM_XML_PARSER(XMLPassageParser) {
		XML_KEY(DATA)
		KEY_END()
	} PARSER_END()

	bool parserCallback_DATA(ParserNode *) { return true; }

	bool handleUnknownKey(ParserNode *node) override {
		const ParserNode *parent = getParentNode(node);
		node->layout = _XMLkeys;
		if (!parent)
			return false;
		if (node->name == "PASSAGE" && parent->name == "PASSAGES") {
			uint32 source = 0;
			uint32 button = 0;
			uint32 destination = 0;
			uint32 hint = 0;
			if (_ids.findId(node->values.getValOrDefault("srcScene"), source) && _ids.findId(node->values.getValOrDefault("srcHint"), button) &&
					_ids.findId(node->values.getValOrDefault("destScene"), destination) && _ids.findId(node->values.getValOrDefault("destHint"), hint)) {
				PreloadItem item;
				item.preloadId1 = source;
				item.preloadId2 = button;
				item.sceneId = destination;
				item.param = hint;
				_items.push_back(item);
			} else {
				warning("Unknown id in PASSAGE %s -> %s", node->values.getValOrDefault("srcScene").c_str(), node->values.getValOrDefault("destScene").c_str());
			}
			return true;
		}
		// everything but the PASSAGES of data.xml is read by XMLSceneDataParser
		node->ignore = node->name != "PASSAGES";
		return true;
	}
};

// data.xml: per-scene data (flies, cursors, scroll borders), in the Windows variable layout
class XMLSceneDataParser : public Common::XMLParser {
public:
	explicit XMLSceneDataParser(GameVar &root) : _root(root) {}

private:
	GameVar &_root;
	GameVar *_scene = nullptr;
	GameVar *_group = nullptr;
	Common::String _section;
	/** the node ANI_MAN: the movement lists that CUtils::SetManSpeed speeds up */
	bool _isMan = false;

	CUSTOM_XML_PARSER(XMLSceneDataParser) {
		XML_KEY(DATA)
		KEY_END()
	} PARSER_END()

	bool parserCallback_DATA(ParserNode *) { return true; }

	static GameVar *addVar(GameVar &parent, const Common::String &name, int value) {
		GameVar *var = new GameVar();
		var->_varType = 0;
		var->_value.intValue = value;
		var->_varName = name;
		parent.addSubVar(var);
		return var;
	}

	static GameVar *findOrAddVar(GameVar &parent, const Common::String &name) {
		GameVar *var = parent.getSubVarByName(name);
		return var ? var : addVar(parent, name, 0);
	}

	bool handleUnknownKey(ParserNode *node) override {
		const ParserNode *parent = getParentNode(node);
		if (!parent)
			return false;
		node->layout = parent->layout;
		node->ignore = parent->ignore;
		if (node->ignore || node->depth == 0)
			return true;

		if (node->depth == 1) {
			_isMan = node->name == "ANI_MAN";
			if (!_isMan && !node->name.hasPrefix("SC_")) {
				node->ignore = true;
				return true;
			}
			_scene = findOrAddVar(_root, node->name);
			return true;
		}
		if (node->depth == 2) {
			_section = node->name;
			if (_isMan)
				node->ignore = _section != "SpeedUp" && _section != "SpeedUpDouble" && _section != "SpeedUpHalf";
			else
				node->ignore = _section != "FLIES" && _section != "CURSORS" && _section != "BORDER";
			return true;
		}
		if (node->depth == 3) {
			if (_isMan) {
				addVar(*findOrAddVar(*_scene, _section), node->name, atoi(node->values.getValOrDefault("id").c_str()));
				return true;
			}
			if (_section == "FLIES") {
				const bool region = node->name == "FlyIdleRegion";
				if (!region && node->name != "FlyPoints") {
					node->ignore = true;
					return true;
				}
				_group = findOrAddVar(*findOrAddVar(*_scene, sO_Fliers), region ? "flyIdleRegion" : "flyIdlePath");
			} else if (_section == "CURSORS") {
				if (node->name == "CURSOR")
					addVar(*findOrAddVar(*_scene, "CURSORS"), node->values.getValOrDefault("id"), atoi(node->values.getValOrDefault("type").c_str()));
			} else {
				GameVar *border = addVar(*findOrAddVar(*_scene, "BORDER"), node->name, 0);
				addVar(*border, "x", atoi(node->values.getValOrDefault("x").c_str()));
				addVar(*border, "y", atoi(node->values.getValOrDefault("y").c_str()));
			}
			return true;
		}
		if (node->depth == 4 && _section == "FLIES" && node->name == "POINT" && _group) {
			GameVar *point = addVar(*_group, "POINT", 0);
			addVar(*point, "x", atoi(node->values.getValOrDefault("x").c_str()));
			addVar(*point, "y", atoi(node->values.getValOrDefault("y").c_str()));
			return true;
		}
		node->ignore = true;
		return true;
	}
};

class XMLObjectStateParser : public Common::XMLParser {
public:
	explicit XMLObjectStateParser(GameVar &states) : _states(states) {}

private:
	GameVar &_states;
	GameVar *_values = nullptr;
	CUSTOM_XML_PARSER(XMLObjectStateParser) {
		XML_KEY(OBJSTATES)
		KEY_END()
	} PARSER_END()

	bool parserCallback_OBJSTATES(ParserNode *) { return true; }
	bool handleUnknownKey(ParserNode *node) override {
		node->layout = _XMLkeys;
		if (node->depth == 1 && node->name == "OBJECT") {
			GameVar *object = _states.addSubVarAsInt(node->values.getValOrDefault("title"), 0);
			_values = object ? object->addSubVarAsInt("ENUMSTATES", 0) : nullptr;
		} else if (node->depth == 2 && node->name == "STATE" && _values) {
			_values->setSubVarAsInt(node->values.getValOrDefault("title"), atoi(node->values.getValOrDefault("num").c_str()));
		} else {
			node->ignore = true;
		}
		return true;
	}
};

class XMLTextureSizeParser : public Common::XMLParser {
public:
	explicit XMLTextureSizeParser(GameProject &project) : _project(project) {}

	void loadSizes() {
		if (!read("tex_data_main.xml"))
			return;
		Common::Array<Common::Path> files;
		files.swap(_files);
		for (const Common::Path &path : files)
			read(path);
	}

private:
	GameProject &_project;
	Common::Array<Common::Path> _files;

	bool read(const Common::Path &name) {
		const Common::Path path = Common::Path("data").join(name);
		close();
		return loadFile(path) && parse();
	}

	CUSTOM_XML_PARSER(XMLTextureSizeParser) {
		XML_KEY(FILES)
			XML_KEY(FLIE)
				XML_PROP(path, true)
			KEY_END()
		KEY_END()
		XML_KEY(TEX_DATA)
			XML_KEY(DATA)
				XML_PROP(path, true)
				XML_PROP(w, true)
				XML_PROP(h, true)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_FILES(ParserNode *) { return true; }
	bool parserCallback_TEX_DATA(ParserNode *) { return true; }

	bool parserCallback_FLIE(ParserNode *node) {
		_files.push_back(Common::Path(node->values["path"], '\\'));
		return true;
	}

	bool parserCallback_DATA(ParserNode *node) {
		const Common::Path path = Common::Path("data").join(Common::Path(node->values["path"], '\\'));
		if (!_project._textureSizes.contains(path))
			_project._textureSizes[path] = Dims(atoi(node->values["w"].c_str()), atoi(node->values["h"].c_str()));
		return true;
	}
};

static bool intFlag(const Common::String &value) {
	return value == "1" || value == "true" || value == "yes";
}

static int intValue(const Common::StringMap &values, const char *key) {
	return atoi(values.getValOrDefault(key).c_str());
}

static bool boolValue(const Common::StringMap &values, const char *key) {
	return intFlag(values.getValOrDefault(key));
}

template<typename T>
static bool readCommandId(const Common::String &name, T &id) {
	uint32 value;
	if (!g_ngi->_gameProject->_objectIds.findId(name, value) || value > 0xffff)
		return false;
	id = static_cast<T>(value);
	return true;
}

static Command *failCommand(Common::String &failure, const Common::String &text) {
	failure = text;
	return nullptr;
}

// CCommand::CCommand (10EDBC): the kind is the index, the names are compared in upper case
static const char *const kCommandNames[] = {
	"", "SHOW", "HIDE", "START_MOVEMENT", "TALK", "MESSAGE", "SETSCENE", "SOUND", "MOVIE", "START_SLIDING",
	"SET_VES_INTERACTION", "SET_ACTIVE_INTERACTION", "USER", "MOVETO", "ADD_INV_ITEM", "REMOVE_INV_ITEM", "FADE",
	"SET_IMPORTANCE_INTERACTION", "REMOVE_ALL_INV", "ENABLE_BHVR", "SET_FLAGS", "POP_SCENE", "PAUSE", "STOP_MOVEMENT",
	"QUEUE", "SET_STATIC"
};

enum {
	kOrigShow = 1,
	kOrigHide = 2,
	kOrigStartMovement = 3,
	kOrigMessage = 5,
	kOrigSetScene = 6,
	kOrigSound = 7,
	kOrigSetActiveInteraction = 11,
	kOrigUser = 12,
	kOrigMoveTo = 13,
	kOrigAddInvItem = 14,
	kOrigRemoveInvItem = 15,
	kOrigPause = 22,
	kOrigQueue = 24,
	kOrigSetStatic = 25,
	kOrigKinds = 26
};

// CCommand::CCommand (10EDBC): nullptr without a failure for a command that is dropped
static Command *buildCommand(const XmlNode &node, Common::String &failure) {
	Common::ScopedPtr<Command> cmd(new Command());
	const bool wait = node.attrBool("wait", false);
	int origKind = node.attrInt("cmd", 0);
	Common::String kindName = node.attrStr("cmd", "");
	if (origKind == 0) {
		kindName.toUppercase();
		for (int i = 1; i < kOrigKinds; i++) {
			if (kindName == kCommandNames[i])
				origKind = i;
		}
	}
	// A command whose "cmd" was renamed to "cmd_temp" is disabled in the data.
	if (origKind == 0 && kindName.empty() && node.checkAttr("cmd_temp"))
		return nullptr;
	// every attribute but cmd and wait is a named parameter
	Common::StringMap values;
	for (uint i = 0; i < node.attrCount(); i++) {
		const Common::String name = node.attrName(i);
		if (name != "cmd" && name != "wait")
			values[name] = node.attrValue(i);
	}
	cmd->_args = values;
	cmd->_excFlags = 2;
	cmd->_wait = wait;
	cmd->_param = atoi(values.getValOrDefault("copy").c_str());

	const char *idProperty = nullptr;
	if (origKind == kOrigShow) {
		cmd->_cmd = kCmdShow;
		if (!readCommandId(values.getValOrDefault("ani"), cmd->_parentId))
			return failCommand(failure, "Unknown animation in SHOW");
		cmd->_messageNum = -1;
		if (!values.getValOrDefault("mov").empty())
			idProperty = "mov";
		cmd->_x = atoi(values.getValOrDefault("x", "-1").c_str());
		cmd->_y = atoi(values.getValOrDefault("y", "-1").c_str());
		cmd->_z = atoi(values.getValOrDefault("z", "-1").c_str());
		cmd->_auxParam = values.contains("mirror") ? (int)boolValue(values, "mirror") : -1;
	} else if (origKind == kOrigSetScene) {
		cmd->_cmd = kCmdSetScene;
		if (!readCommandId(values.getValOrDefault("scene"), cmd->_parentId))
			return failCommand(failure, "Unknown destination scene");
		idProperty = "entr";
	} else if (origKind == kOrigAddInvItem || origKind == kOrigRemoveInvItem) {
		cmd->_cmd = origKind == kOrigAddInvItem ? kCmdAddInvItem : kCmdRemoveInvItem;
		if (!readCommandId(values.getValOrDefault("id"), cmd->_parentId)) {
			// ANI_INV_FIRECAN and ANI_INV_STOPPER are used by interactions but defined nowhere.
			warning("Dropping %s command with unknown item '%s'", kCommandNames[origKind], values.getValOrDefault("id").c_str());
			return nullptr;
		}
	} else if (origKind == kOrigUser && values.getValOrDefault("type") == "SET_LOGIC") {
		cmd->_cmd = kCmdSetLogic;
		cmd->_messageName = values.getValOrDefault("title");
		cmd->_messageNum = intValue(values, "state");
	} else if (origKind == kOrigUser && values.getValOrDefault("type") == "MOVE_TO_STATIC") {
		cmd->_cmd = kCmdMoveToStatic;
		cmd->_auxParam = !values.contains("needShow") || boolValue(values, "needShow");
		if (!readCommandId(values.getValOrDefault("ani"), cmd->_parentId))
			return failCommand(failure, "Unknown object in MOVE_TO_STATIC");
		if (!values.getValOrDefault("static").empty())
			idProperty = "static";
	} else if (origKind == kOrigSetStatic) {
		// CMessageQueue::ExecuteCmdStatic (10E514)
		cmd->_cmd = kCmdSetStatic;
		if (!readCommandId(values.getValOrDefault("ani"), cmd->_parentId))
			return failCommand(failure, "Unknown animation in SET_STATIC");
		cmd->_auxParam = values.contains("mirror") ? (int)boolValue(values, "mirror") : -1;
		idProperty = "stat";
	} else if (origKind == kOrigUser || origKind == kOrigSetActiveInteraction) {
		cmd->_cmd = kCmdUser;
		cmd->_messageName = values.getValOrDefault("type", kCommandNames[origKind]);
	} else if (origKind == kOrigStartMovement) {
		cmd->_cmd = kCmdStartMovement;
		cmd->_mirror = boolValue(values, "mirror");
		cmd->_reverse = boolValue(values, "reverse");
		if (!readCommandId(values.getValOrDefault("ani"), cmd->_parentId))
			return failCommand(failure, "Unknown animation in START_MOVEMENT");
		idProperty = "mov";
	} else if (origKind == kOrigHide) {
		cmd->_cmd = kCmdHide;
		if (!readCommandId(values.getValOrDefault("vis"), cmd->_parentId))
			return failCommand(failure, "Unknown object in HIDE");
	} else if (origKind == kOrigQueue) {
		cmd->_cmd = kCmdQueue;
		idProperty = "id";
	} else if (origKind == kOrigSound) {
		if (cmd->_wait)
			return failCommand(failure, "Waiting for an XML sound is not implemented");
		cmd->_cmd = kCmdSound;
		cmd->_param = boolValue(values, "cycled");
		cmd->_z = boolValue(values, "stop") ? 2 : 1;
		if (!readCommandId(values.getValOrDefault("id"), cmd->_messageNum))
			return failCommand(failure, "Unknown sound in SOUND");
	} else if (origKind == kOrigMessage) {
		cmd->_cmd = kCmdMessage;
		cmd->_messageName = values.getValOrDefault("msg");
		uint32 id;
		if (g_ngi->_gameProject->_objectIds.findId(cmd->_messageName, id))
			cmd->_messageNum = id;
	} else if (origKind == kOrigMoveTo) {
		cmd->_cmd = kCmdMoveTo;
	} else if (origKind == kOrigPause) {
		cmd->_cmd = kCmdPause;
		cmd->_messageNum = MAX(0, atoi(values.getValOrDefault("delay").c_str()));
	} else {
		return failCommand(failure, "Unsupported XML command " + kindName);
	}
	if (idProperty) {
		int16 id;
		if (!readCommandId(values.getValOrDefault(idProperty), id)) {
			// the data names movements that exist nowhere (MV_MAN6_PUSHBUTTON ...); the original uses id 0
			warning("Dropping %s command with unknown %s '%s'", kCommandNames[origKind], idProperty, values.getValOrDefault(idProperty).c_str());
			return nullptr;
		}
		cmd->_messageNum = id;
	}
	return cmd.release();
}

} // End of anonymous namespace

GameProject::~GameProject() {
	delete _document;
}

// CGame::LoadInteractions (FE778): each INTERACTION goes to the scene of its attribute
bool GameProject::loadInteractions(const Common::Path &path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document)
		return false;
	const XmlNode &root = document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		const XmlNode &node = root[i];
		if (node.name() != "INTERACTION")
			continue;
		if (Scene *scene = g_ngi->findScene(_objectIds.find(node.attrStr("scene", ""))))
			getGameLoaderInteractionController()->addInteract(node, scene);
	}
	return true;
}

// CCommand::CCommand (10EDBC): nullptr for a command that is dropped
Command *createCommandFromXml(const XmlNode &node) {
	Common::String failure;
	Command *cmd = buildCommand(node, failure);
	if (!failure.empty())
		error("%s", failure.c_str());
	return cmd;
}

const char *NGIEngine::getResourceLocale() const {
	Common::Language language = Common::parseLanguage(ConfMan.get("language"));
	if (language == Common::UNK_LANG)
		language = Common::parseLanguageFromLocale(g_system->getSystemLanguage().c_str());

	switch (language) {
	case Common::DE_DEU:
		return "de";
	case Common::RU_RUS:
		return "ru";
	default:
		return "en";
	}
}

// CGame::CreateContent (FD88C): ParseFile and CScene::CScene (12137C); the parse is not checked,
// a scene without a document fails in initScene
void SceneTag::createScene() {
	const Common::Path path = Common::Path("data/res").join(_tag);
	XmlNode *document = loadXmlDocument(SearchMan.createReadStreamForMember(path), path.toString());
	_scene = new Scene(_sceneId, document);
}

// CScene::Init (123748) of the shell: a step of the loop of CGame::OnShow
void SceneTag::initScene(const GameProject &project) {
	const uint32 start = g_system->getMillis(true); // not through the event recorder
	Scene *scene = _scene;
	// CScene +76: the document, then CScene::Init walks it
	const bool loaded = scene->_xmlDocument && _sceneId == static_cast<int16>(project._objectIds.find(scene->_xmlDocument->first().attrStr("id", "")));
	if (!loaded) {
		warning("Could not load Full Pipe scene %s", _tag.c_str());
		delete _scene;
		_scene = nullptr;
		return;
	}
	scene->initFromDocument();
	_initialized = true;

	debugC(1, kDebugXML, "Loaded Full Pipe scene %s with %u pictures and %u animations",
		_tag.c_str(), scene->_pictureObjects.size(), scene->_aniObjects.size());
	debug(1, "LOADTIME %s %u ms", _tag.c_str(), g_system->getMillis(true) - start);
}

// CGame::CreateContent (FD88C), create_waitscreen: CWaitScreen::CWaitScreen (128510); no file, none
static void createWaitScreen() {
	XmlNode *document = loadXmlDocument(Common::Path("data/res/sc_waitscreen.xml"));
	if (document)
		g_ngi->_waitScreen.reset(new WaitScreen(document));
}

// CGame::CreateContent (FD88C), create_inv: CInventory::CInventory (108CC8); no file, none
static void createInventory() {
	XmlNode *document = loadXmlDocument(Common::Path("data/res/inventory.xml"));
	if (document)
		g_ngi->_inventory = new Inventory(document);
}

// CUtils::SetManSpeed (14FD94): the hero is the ANI_MAN of SC_COMMON
static void setManSpeed(GameVar *gameVar, float speed) {
	Scene *common = g_ngi->findScene(SC_COMMON);
	AniObject *hero = common ? common->findAniObjectById(ANI_MAN, 0) : nullptr;
	GameVar *data = gameVar->getSubVarByName("ANI_MAN");
	if (!hero || !data)
		return;
	static const char *const lists[] = { "SpeedUp", "SpeedUpDouble", "SpeedUpHalf" };
	for (int i = 0; i < 3; i++) {
		const GameVar *list = data->getSubVarByName(lists[i]);
		if (!list)
			continue;
		for (const GameVar *item = list->_subVars; item; item = item->_nextVarObj) {
			Movement *movement = hero->getMovement(item->_value.intValue);
			if (!movement)
				continue;
			movement->_loopDelay = i == 0 ? (int)(83.0f / speed) : (i == 1 ? 20 : 41);
		}
	}
}

// CGame::Create: the archives and the project file, what CGame::CreateContent reads of it later
Common::Error GameLoader::openProject(const Common::Path &projectPath, int &width, int &height) {
	// XML projects may ship in zip containers (APK and OBB), later entries win: added in reverse order
	const auto &files = g_ngi->_gameDescription->desc.filesDescriptions;
	const Common::FSNode gameDirectory(ConfMan.getPath("path"));
	int fileCount = 0;
	while (fileCount < (int)ARRAYSIZE(files) && files[fileCount].fileName)
		fileCount++;
	for (int i = fileCount - 1; i >= 0; i--) {
		Common::String name(files[i].fileName);
		name.toLowercase();
		if (!name.hasSuffix(".apk") && !name.hasSuffix(".obb"))
			continue;
		Common::Archive *archive = Common::makeZipArchive(gameDirectory.getChild(files[i].fileName));
		if (!archive)
			return Common::Error(Common::kNoGameDataFoundError, Common::String::format("Could not open the game archive %s", files[i].fileName));
		SearchMan.add(Common::String("ngi-") + files[i].fileName, archive);
	}

	_gameProject.reset(new GameProject());
	GameProject &project = *_gameProject;
	g_ngi->_gameProject = _gameProject.get(); // the controllers find their scenes while the data loads
	if (g_ngi->_gameVersion >= 201509) {
		g_ngi->_preloadManager.reset(new PreloadManager); // before the scenes
		g_ngi->_exitManager.reset(new ExitManager); // before the scenes
	}
	XMLTextureSizeParser(project).loadSizes();

	delete project._document;
	project._document = loadXmlDocument(SearchMan.createReadStreamForMember(projectPath), projectPath.toString());
	if (!project._document)
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the Full Pipe project");
	project.initFromDocument(project._document->child("PROJECT"));
	width = project._width;
	height = project._height;
	return Common::kNoError;
}

// CGame::CreateContent (FD88C): the debug font, obj.h, the children of PROJECT with the scene
// shells, the inventory and the wait screen
Common::Error GameLoader::createContent() {
	GameProject &project = *_gameProject;
	const XmlNode &node = project._document->child("PROJECT");
	project._createInventory = node.attrBool("create_inv", true);
	project._createWaitScreen = node.attrBool("create_waitscreen", true);
	project._debugFont = node.attrStr("dbg_font", "");
	if (g_ngi->_gameVersion >= 201509)
		g_ngi->debugger().init(project._debugFont);
	g_ngi->incrementLoadingPercent(1);
	if (!project._objectIds.load("data/obj.h"))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the Full Pipe object IDs");
	g_ngi->incrementLoadingPercent(1);
	project.createContent(node);
	if (g_ngi->_gameVersion >= 201509) {
		// after start and entrance; their controllers and Init come later
		if (project._createInventory)
			createInventory();
		if (project._createWaitScreen)
			createWaitScreen();
	}
	return Common::kNoError;
}

// CGame::Create (FDD50): the attributes of PROJECT; the window is the platform's (initScreen)
void GameProject::initFromDocument(const XmlNode &project) {
	_sceneTagList.reset(new SceneTagList());
	_width = project.attrInt("width", 800);
	_height = project.attrInt("height", 600);
	_screenWidth = project.attrInt("screenWidth", 0);
	_screenHeight = project.attrInt("screenHeight", 0);
	_fullscreen = project.attrBool("fullscreen", false);
	_trueFullscreen = project.attrBool("trueFullscreen", false);
	_adjust = Common::String(project.attrStr("adjust", "")) == "width" ? 1 : 2;
	_maxKoef = project.attrFloat("maxKoef", 2.0f);
	_minKoef = project.attrFloat("minKoef", 0.0f);
	_title = project.attrStr("title", "");
}

// CGame::CreateContent (FD88C): the children of PROJECT, then start and entrance
void GameProject::createContent(const XmlNode &project) {
	for (uint i = 0; i < project.childCount(); i++) {
		const XmlNode &node = project[i];
		if (node.name() == "SCENE") {
			_sceneTagList->emplace_back();
			SceneTag &tag = _sceneTagList->back();
			tag._sceneId = static_cast<int16>(_objectIds.find(node.attrStr("id", "")));
			tag._tag = node.attrStr("file", "");
			tag.createScene();
			g_ngi->incrementLoadingPercent(2);
		} else if (node.name() == "CURSORCONTROLLER") {
			g_ngi->_inputController->create(node);
		} else if (node.name() == "DIALOGCONTROLLER") {
			g_ngi->dialogController().init(node);
		} else if (node.name() == "INTERACTIONCONTROLLER") {
			getGameLoaderInteractionController()->create(node);
			g_ngi->incrementLoadingPercent(3);
		}
	}
	if (project.checkAttr("start")) {
		_startSceneId = _objectIds.find(project.attrStr("start", ""));
		const char *entrance = project.attrStr("entrance", "");
		_startEntranceId = *entrance ? _objectIds.find(entrance) : 0;
	} else {
		// the first scene of the map, ordered by id
		_startSceneId = 0;
		_startEntranceId = 0;
		bool first = true;
		for (const SceneTag &tag : *_sceneTagList) {
			if (first || tag._sceneId < _startSceneId)
				_startSceneId = tag._sceneId;
			first = false;
		}
	}
}

// CSplashScreenController::CreateControllers (1A6B8C): the controllers in its order, -1 is a unit,
// 0 and 1 are the inventory and the wait screen
static void createSceneControllers(SplashScreenController *splash) {
	static const int order[] = {
		-1, SC_DBGMENU, SC_COMMON, SC_CATALOG,
		-1, SC_INV, SC_1, SC_2,
		-1, SC_3, SC_4, SC_5,
		-1, SC_6, SC_7, SC_8,
		-1, SC_9, SC_10, SC_11,
		-1, SC_12, SC_13, SC_14, SC_15,
		-1, SC_16, SC_17, SC_18, SC_19, SC_20,
		-1, SC_21, SC_22, SC_23, SC_23_MINI, SC_24,
		-1, SC_25, SC_26, SC_27, SC_28, SC_29,
		-1, SC_30, SC_31, SC_32, SC_33, SC_34,
		-1, SC_35, SC_36, SC_37, SC_38,
		-1, SC_FINAL1, SC_FINAL2, SC_FINAL3, SC_FINAL4,
		-1, SC_INTRO1, SC_INTRO2, SC_MAINMENU, SC_SAVELOAD,
		-1, SC_YESNO, SC_MAP, SC_TEST, SC_TITLES, 0,
		-1,
		1, SC_HELP, SC_NOTEBOOK, SC_TUTORIAL, SC_CHAPTER,
		-1, SC_LIFT, SC_REVIEW, SC_UPSELL, SC_CONFIRMATION, SC_OPTIONS, SC_FB_FRIENDS, SC_INFO
	};
	for (int sceneId : order) {
		if (sceneId < 0) {
			if (splash)
				splash->incPercent(1);
		} else {
			createSceneController(sceneId);
		}
	}
	if (splash)
		splash->incPercent(5);
}

// CGame::OnShow (FCE28)
Common::Error GameLoader::onShow() {
	GameProject &project = *_gameProject;
	for (SceneTag &tag : *project._sceneTagList) {
		if (tag._scene)
			tag.initScene(project);
		g_ngi->incrementLoadingPercent(3);
	}
	g_ngi->_inputController->initPointers(); // CCursorController::Init (F556C)
	g_ngi->incrementLoadingPercent(1);
	if (g_ngi->_inventory)
		g_ngi->_inventory->init(); // CInventory::Init (10B408)
	g_ngi->incrementLoadingPercent(1);
	if (g_ngi->_waitScreen)
		g_ngi->_waitScreen->init(); // CWaitScreen::Init (128622)
	g_ngi->incrementLoadingPercent(1);
	_interactionController->init(); // the list is empty here, only the quest files are read
	g_ngi->incrementLoadingPercent(1);
	g_ngi->_preloadManager->startGame();
	if (g_ngi->_inventory)
		g_ngi->_inventory->onShow();
	g_ngi->incrementLoadingPercent(5);
	return Common::kNoError;
}

// CSplashScreenController::CreateControllers (1A6B8C): after the controllers
Common::Error GameLoader::createControllers(SplashScreenController *splash) {
	GameProject &project = *_gameProject;
	const bool xml2015 = g_ngi->_gameVersion >= 201509;
	if (xml2015)
		createSceneControllers(splash);

	// CStateManager::InitData (19F814): data.xml
	if (project._startSceneId == SC_INTRO1) {
		XMLWalkParser walkParser(project._walkData);
		if (!walkParser.loadFile("data/data.xml") || !walkParser.parse())
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the Full Pipe walking movements");
	}

	_gameVar = new GameVar();
	GameVar *states = _gameVar->addSubVarAsInt("OBJSTATES", 0);
	XMLObjectStateParser stateParser(*states);
	if (!stateParser.loadFile("data/objstates.xml") || !stateParser.parse())
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the object states");
	if (!xml2015)
		g_ngi->setState(sO_EggCracker, g_ngi->getStateValue(sO_EggCracker, sO_DidNotCrackEgg));
	XMLSceneDataParser sceneDataParser(*_gameVar);
	if (!sceneDataParser.loadFile("data/data.xml") || !sceneDataParser.parse())
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the scene data");
	if (xml2015) {
		XMLPassageParser passageParser(_preloadItems, project._objectIds);
		if (!passageParser.loadFile("data/data.xml") || !passageParser.parse())
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the lift passages");
	} else {
		g_ngi->lift_resetButtons(); // CStateManager::SetStartStates does it from 201509 on
	}

	if (!xml2015) {
		// before 201509 the inventory is made, initialised and given its controller here
		if (project._createInventory) {
			createInventory();
			if (!g_ngi->_inventory)
				return Common::Error(Common::kNoGameDataFoundError, "Could not read the inventory");
			g_ngi->_inventory->init();
			createSceneController(0);
		}
		_gameVar->addSubVarAsInt("CHAPTERS", 0);
		return Common::kNoError;
	}

	Common::Error result = onShow();
	if (result.getCode() != Common::kNoError)
		return result;
	if (splash)
		splash->incPercent(5);
	// CGame::LoadInteractions (FE778): every scene is initialised, the interactions find their heroes
	if (!project.loadInteractions(Common::Path("data/interactions.xml")))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the interactions");
	if (splash)
		splash->incPercent(5);
	// CStateManager::Init (objstates.xml), SetStartStates, SetActivity; GameVar stays the save store
	g_ngi->_stateManager.reset(new StateManager);
	if (!g_ngi->_stateManager->init("data/objstates.xml"))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the object states");
	if (splash)
		splash->incPercent(5);
	g_ngi->_stateManager->setStartStates();
	g_ngi->_stateManager->setActivity();
	if (splash)
		splash->incPercent(5);
	_gameVar->addSubVarAsInt("CHAPTERS", 0);

	g_ngi->_hintManager.reset(new HintManager);
	g_ngi->_hintManager->init("data/hints.xml");
	g_ngi->_help.reset(new Help);
	g_ngi->_help->init("data/help.xml");
	g_ngi->_objHelperManager.reset(new ObjHelperManager);
	g_ngi->_objHelperManager->init("data/objhelpers.xml");
	g_ngi->_objHelperHint.reset(new ObjHelperHint);
	g_ngi->_objHelperHint->init("data/objhints.xml");
	g_ngi->_exitManager->init("data/exits.xml"); // CExitManager::Init: the exits of all scenes
	if (splash)
		splash->incPercent(5);
	g_ngi->_chapterManager.reset(new ChapterManager); // a CSingleton: CTask::Init finds it before its Init
	g_ngi->_taskManager.reset(new TaskManager);
	if (!g_ngi->_taskManager->init("data/tasks.xml", project._objectIds))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the tasks");
	g_ngi->_tutorialManager.reset(new TutorialManager);
	g_ngi->_tutorialManager->init("data/tutorials.xml");
	if (!g_ngi->_chapterManager->init("data/chapter.xml"))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the chapters");
	g_ngi->_catalogManager.reset(new CatalogManager);
	g_ngi->_catalogManager->init("data/catalog.xml");
	g_ngi->_map.reset(new Map); // CMap, CMap::Reset
	g_ngi->_map->reset();
	g_ngi->_tremble.reset(new Tremble);
	if (!g_ngi->_tremble->init("data/tremble.xml", project._objectIds))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the tremble objects");
	g_ngi->_noActionLogger.reset(new NoActionLogger);
	if (splash)
		splash->incPercent(5);
	// CAchievementsManager::Init (after CCatalogManager::Init): achievements.xml
	g_ngi->_achievementsManager.reset(new AchievementsManager);
	g_ngi->_achievementsManager->init("data/achievements.xml");
	createSceneController(SC_ACHIEVEMENTS); // CAchievementsController
	createSceneController(SC_ACHIEVEMENT); // CAchievementController
	if (splash)
		splash->incPercent(5);
	g_ngi->_preloadManager->loadFonts(); // CPreloadManager::LoadFonts
	if (splash)
		splash->incPercent(5);
	setManSpeed(_gameVar, 4.0f); // CUtils::SetManSpeed
	return Common::kNoError;
}

} // End of namespace NGI
