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
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/debugger.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/map.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/behavior.h"
#include "ngi/physics.h"
#include "ngi/sceneobjects.h"
#include "ngi/fullpipe/mobile/tremble.h"
#include "ngi/zcontroller.h"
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

class XMLProjectParser : public Common::XMLParser {
public:
	explicit XMLProjectParser(GameProject &project) : _project(project) {
		_project._sceneTagList.reset(new SceneTagList());
	}

	const SceneTag *startScene() const { return _startScene; }
	int width() const { return _width; }
	int height() const { return _height; }

private:
	GameProject &_project;
	Common::String _startName;
	SceneTag *_startScene = nullptr;
	int _width = 800;
	int _height = 600;

	CUSTOM_XML_PARSER(XMLProjectParser) {
		XML_KEY(PROJECT)
			XML_PROP(trueFullscreen, false) // TODO
			XML_PROP(pathPublishLogo, false) // TODO
			XML_PROP(pathProgressBGR, false) // TODO
			XML_PROP(pathProgress, false) // TODO
			XML_PROP(pathDevLogo, false) // TODO
			XML_PROP(minKoef, false) // TODO
			XML_PROP(maxKoef, false) // TODO
			XML_PROP(entrance, false) // TODO
			XML_PROP(create_waitscreen, false) // TODO
			XML_PROP(SPLASH, false) // TODO
			XML_PROP(title, false)
			XML_PROP(width, false)
			XML_PROP(height, false)
			XML_PROP(screenWidth, false)
			XML_PROP(screenHeight, false)
			XML_PROP(dbg_font, false)
			XML_PROP(start, true)
			XML_PROP(fullscreen, false)
			XML_PROP(adjust, false)
			XML_PROP(create_inv, false)
			XML_KEY(SCENE)
				XML_PROP(interruptQueue, false) // TODO
				XML_PROP(entrance, false) // TODO
				XML_PROP(id, true)
				XML_PROP(file, true)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_PROJECT(ParserNode *node) {
		_startName = node->values["start"];
		if (node->values.contains("create_inv")) {
			const char first = node->values["create_inv"].firstChar();
			_project._createInventory = first == '1' || first == 't' || first == 'T' || first == 'y' || first == 'Y';
		}
		if (node->values.contains("dbg_font"))
			_project._debugFont = node->values["dbg_font"];
		if (node->values.contains("create_waitscreen")) {
			const char first = node->values["create_waitscreen"].firstChar();
			_project._createWaitScreen = first == '1' || first == 't' || first == 'T' || first == 'y' || first == 'Y';
		}
		if (node->values.contains("width"))
			_width = atoi(node->values["width"].c_str());
		if (node->values.contains("height"))
			_height = atoi(node->values["height"].c_str());
		if (_width <= 0 || _width > 32767 || _height <= 0 || _height > 32767)
			return parserError("Invalid project dimensions");
		return true;
	}

	bool parserCallback_SCENE(ParserNode *node) {
		const Common::String &name = node->values["id"];
		uint32 id;
		if (!_project._objectIds.findId(name, id) || id > 0xffff)
			return parserError("Unknown project scene ID '" + name + "'");
		_project._sceneTagList->emplace_back();
		SceneTag &tag = _project._sceneTagList->back();
		tag._sceneId = static_cast<int16>(id);
		tag._tag = node->values["file"];
		if (name == _startName)
			_startScene = &tag;
		return true;
	}

	bool handleUnknownKey(ParserNode *node) override {
		const auto *parent = getParentNode(node);
		if (!parent)
			return false;
		if (!parent->ignore && (parent->name != "PROJECT" ||
				(node->name != "DIALOGCONTROLLER" && node->name != "CURSORCONTROLLER")))
			return false;
		if (node->name == "CURSOR" && parent->name == "CURSORCONTROLLER") {
			// CCursor::CCursor (F5150)
			GameProject::PointerSpec spec;
			spec.type = atoi(node->values.getValOrDefault("type", "0").c_str());
			spec.offsetX = atof(node->values.getValOrDefault("ofsX", "0").c_str());
			spec.offsetY = atof(node->values.getValOrDefault("ofsY", "0").c_str());
			spec.scene = node->values.getValOrDefault("scene");
			spec.picture = node->values.getValOrDefault("id");
			spec.move = node->values.getValOrDefault("move");
			_project._pointers.push_back(spec);
		}
		node->layout = _XMLkeys;
		node->ignore = true;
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

// CCommand::CCommand (10EDBC): nullptr without a failure for a command that is dropped
static Command *buildCommand(const Common::StringMap &values, Common::String &failure) {
	Common::ScopedPtr<Command> cmd(new Command());
	Common::String kind = values.getValOrDefault("cmd");
	kind.toUppercase();
	// A command whose "cmd" was renamed to "cmd_temp" is disabled in the data.
	if (kind.empty() && values.contains("cmd_temp"))
		return nullptr;
	cmd->_args = values;
	cmd->_excFlags = 2;
	cmd->_wait = boolValue(values, "wait");
	cmd->_param = atoi(values.getValOrDefault("copy").c_str());

	const char *idProperty = nullptr;
	if (kind == "SHOW" || kind == "1") {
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
	} else if (kind == "SETSCENE") {
		cmd->_cmd = kCmdSetScene;
		if (!readCommandId(values.getValOrDefault("scene"), cmd->_parentId))
			return failCommand(failure, "Unknown destination scene");
		idProperty = "entr";
	} else if (kind == "ADD_INV_ITEM" || kind == "REMOVE_INV_ITEM") {
		cmd->_cmd = kind == "ADD_INV_ITEM" ? kCmdAddInvItem : kCmdRemoveInvItem;
		if (!readCommandId(values.getValOrDefault("id"), cmd->_parentId)) {
			// ANI_INV_FIRECAN and ANI_INV_STOPPER are used by interactions but defined nowhere.
			warning("Dropping %s command with unknown item '%s'", kind.c_str(), values.getValOrDefault("id").c_str());
			return nullptr;
		}
	} else if (kind == "USER" && values.getValOrDefault("type") == "SET_LOGIC") {
		cmd->_cmd = kCmdSetLogic;
		cmd->_messageName = values.getValOrDefault("title");
		cmd->_messageNum = intValue(values, "state");
	} else if (kind == "USER" && values.getValOrDefault("type") == "MOVE_TO_STATIC") {
		cmd->_cmd = kCmdMoveToStatic;
		cmd->_auxParam = !values.contains("needShow") || boolValue(values, "needShow");
		if (!readCommandId(values.getValOrDefault("ani"), cmd->_parentId))
			return failCommand(failure, "Unknown object in MOVE_TO_STATIC");
		if (!values.getValOrDefault("static").empty())
			idProperty = "static";
	} else if (kind == "SET_STATIC" || kind == "25") {
		// CMessageQueue::ExecuteCmdStatic (10E514)
		cmd->_cmd = kCmdSetStatic;
		if (!readCommandId(values.getValOrDefault("ani"), cmd->_parentId))
			return failCommand(failure, "Unknown animation in SET_STATIC");
		cmd->_auxParam = values.contains("mirror") ? (int)boolValue(values, "mirror") : -1;
		idProperty = "stat";
	} else if (kind == "USER" || kind == "12" || kind == "SET_ACTIVE_INTERACTION") {
		cmd->_cmd = kCmdUser;
		cmd->_messageName = values.getValOrDefault("type", kind);
	} else if (kind == "START_MOVEMENT" || kind == "3") {
		cmd->_cmd = kCmdStartMovement;
		cmd->_mirror = boolValue(values, "mirror");
		cmd->_reverse = boolValue(values, "reverse");
		if (!readCommandId(values.getValOrDefault("ani"), cmd->_parentId))
			return failCommand(failure, "Unknown animation in START_MOVEMENT");
		idProperty = "mov";
	} else if (kind == "HIDE" || kind == "2") {
		cmd->_cmd = kCmdHide;
		if (!readCommandId(values.getValOrDefault("vis"), cmd->_parentId))
			return failCommand(failure, "Unknown object in HIDE");
	} else if (kind == "QUEUE" || kind == "24") {
		cmd->_cmd = kCmdQueue;
		idProperty = "id";
	} else if (kind == "SOUND" || kind == "7") {
		if (cmd->_wait)
			return failCommand(failure, "Waiting for an XML sound is not implemented");
		cmd->_cmd = kCmdSound;
		cmd->_param = boolValue(values, "cycled");
		cmd->_z = boolValue(values, "stop") ? 2 : 1;
		if (!readCommandId(values.getValOrDefault("id"), cmd->_messageNum))
			return failCommand(failure, "Unknown sound in SOUND");
	} else if (kind == "MESSAGE" || kind == "5") {
		cmd->_cmd = kCmdMessage;
		cmd->_messageName = values.getValOrDefault("msg");
		uint32 id;
		if (g_ngi->_gameProject->_objectIds.findId(cmd->_messageName, id))
			cmd->_messageNum = id;
	} else if (kind == "MOVETO" || kind == "13") {
		cmd->_cmd = kCmdMoveTo;
	} else if (kind == "PAUSE" || kind == "22") {
		cmd->_cmd = kCmdPause;
		cmd->_messageNum = MAX(0, atoi(values.getValOrDefault("delay").c_str()));
	} else {
		return failCommand(failure, "Unsupported XML command " + kind);
	}
	if (idProperty) {
		int16 id;
		if (!readCommandId(values.getValOrDefault(idProperty), id)) {
			// the data names movements that exist nowhere (MV_MAN6_PUSHBUTTON ...); the original uses id 0
			warning("Dropping %s command with unknown %s '%s'", kind.c_str(), idProperty, values.getValOrDefault(idProperty).c_str());
			return nullptr;
		}
		cmd->_messageNum = id;
	}
	return cmd.release();
}

class XMLSceneParser : public Common::XMLParser {
public:
	XMLSceneParser(const GameProject &project, Scene &scene, const char *locale, Inventory *inventory = nullptr)
		: _project(project), _scene(scene), _locale(locale), _inventory(inventory) {
		setAllowText();
	}

	~XMLSceneParser() override {
		for (Interact *action : _actions)
			delete action;
	}

	// CInteract::CInteract ends with the queue init and INTERACT_ENDED
	void registerInteractions() {
		for (uint i = 0; i < _actions.size(); i++) {
			Interact *action = _actions[i];
			MessageQueue *queue = action->_messageQueue;
			queue->_interruptState = _actionInterruptStates[i] >= 0 ? _actionInterruptStates[i] : queue->checkInterruptable();
			Command *ended = new Command(0, kCmdMessage, 0, 0, 0, 0, 0, 0, 0, 0);
			ended->_messageName = "INTERACT_ENDED";
			ended->_args["msg"] = "INTERACT_ENDED";
			ended->_args["param"] = action->_actionName;
			ended->_excFlags = 2;
			queue->addCommandToEnd(ended);
			getGameLoaderInteractionController()->addInteract(action);
		}
		_actions.clear();
		_actionInterruptStates.clear();
	}

private:
	Common::Array<Interact *> _actions;
	/** interrupt state of the action queue from its node (-1: decided by the commands) */
	Common::Array<int> _actionInterruptStates;
	const GameProject &_project;
	Scene &_scene;
	const char *_locale;
	/** inventory.xml: the INVENTORY node is kept as a tree for CInventory::Init */
	Inventory *_inventory;
	Common::Array<XmlNode *> _inventoryNodes;
	/** PHYSICS, PHYSOBJ, PHYSGROUND: the subtree is kept as XmlNode for their Init */
	Common::ScopedPtr<XmlNode> _physRoot;
	Common::Array<XmlNode *> _physNodes;
	int _physDepth = 0;
	/** the subtree of an object that loads itself from the XmlNode (D14) */
	XmlCapture _capture;
	uint _objectOrder = 0;
	bool _hasInitialStatics = false;
	int16 _initialStaticsId = 0;
	Interact *_interaction = nullptr;
	BehaviorAni *_behaviorAni = nullptr;
	MctlItem *_motionItem = nullptr;
	MctlGraph *_graph = nullptr;
	Common::Array<Common::Pair<int, int> > _linkEndpoints;

	Common::Path texturePath(const Common::String &resource, bool localized) const {
		const Common::String directory = localized ? Common::String::format("data/res_%s", _locale) : "data/res";
		return Common::Path(directory).join(resource + ".png");
	}

	void loadTexture(Texture &texture, const Common::String &resource, bool localized) {
		const Common::Path path = texturePath(resource, localized);
		if (g_ngi->_gameVersion >= 201509)
			texture.setPNG(path, _project._textureSizes.getValOrDefault(path)); // CPreloadManager loads it
		else
			texture.loadPNG(path, _project._textureSizes.getValOrDefault(path));
	}

	CUSTOM_XML_PARSER(XMLSceneParser) {
		XMLKeyLayout *commandLayout;
		XMLKeyLayout *polygonLayout, *parallelLayout, *ellipticLayout;
		XML_KEY(SCENE)
			XML_PROP(interruptQueue, false) // TODO
			XML_PROP(entrance, false) // TODO
			XML_PROP(id, true)
			XML_PROP(title, false)
			XML_PROP(width, false)
			XML_PROP(height, false)
			XML_PROP(hero, false)
			XML_PROP(drawOffset, false)
			XML_PROP(serializable, false)
			XML_PROP(waitscreen, false)
			XML_PROP(putPrev, false)
			XML_PROP(scrollX, false)
			XML_PROP(scrollY, false)
			XML_KEY(GUIMNGR)
			KEY_END()
			XML_KEY(MCTL_COMPOUND)
				XML_KEY(MCTL_ITEM)
					XML_PROP(ofsX, false)
					XML_PROP(ofsY, false)
					XML_PROP(ofsZ, false)
					XML_KEY(REACT_POLYGONAL)
						polygonLayout = layout.top();
						XML_PROP(centerX, false)
						XML_PROP(centerY, false)
						XML_KEY(REACT_POINT)
							XML_PROP(x, false)
							XML_PROP(y, false)
						KEY_END()
					KEY_END()
					XML_KEY(REACT_PARALLEL)
						parallelLayout = layout.top();
						XML_PROP(x1, false)
						XML_PROP(y1, false)
						XML_PROP(x2, false)
						XML_PROP(y2, false)
						XML_PROP(left, false)
						XML_PROP(right, false)
					KEY_END()
					XML_KEY(REACT_ELLIPTIC)
						ellipticLayout = layout.top();
						XML_PROP(centerX, false)
						XML_PROP(centerY, false)
						XML_PROP(radiusX, false)
						XML_PROP(radiusY, false)
					KEY_END()
					XML_KEY(MCTL_GRAPH)
						XML_KEY(GRAPH_NODE)
							XML_PROP(id, true)
							XML_PROP(x, false)
							XML_PROP(y, false)
							XML_PROP(z, false)
							XML_PROP(flags, false)
						KEY_END()
						XMLKeyLayout *nodeLayout = layout.top()->children["GRAPH_NODE"];
						XML_KEY(GRAPH_LINK)
							XML_PROP(flags, false)
							XML_PROP(length, false)
							XML_PROP(angle, false)
							XML_PROP(title, false)
							XML_KEY(MOVE)
								XML_PROP(id, true)
								XML_PROP(mirror, false)
							KEY_END()
							layout.top()->children["STAT"] = layout.top()->children["MOVE"];
							layout.top()->children["GRAPH_SRC"] = nodeLayout;
							layout.top()->children["GRAPH_DST"] = nodeLayout;
							layout.top()->children["REACT_PARALLEL"] = parallelLayout;
							layout.top()->children["REACT_POLYGONAL"] = polygonLayout;
							layout.top()->children["REACT_ELLIPTIC"] = ellipticLayout;
						KEY_END()
					KEY_END()
				KEY_END()
			KEY_END()
			XML_KEY(ADDPIC)
				XML_PROP(copy, false)
				XML_PROP(flags, false)
				XML_PROP(id, false)
				XML_PROP(scene, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
			KEY_END()
			XML_KEY(GRIDOBJECT)
				XML_PROP(serializable, false)
				XML_PROP(filter, false)
				XML_PROP(fitTo, false)
				XML_PROP(flags, false)
				XML_PROP(height, false)
				XML_PROP(hitAlpha, false)
				XML_PROP(id, false)
				XML_PROP(locale, false)
				XML_PROP(mirror, false)
				XML_PROP(rot, false)
				XML_PROP(title, false)
				XML_PROP(width, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
			KEY_END()
			XML_KEY(SELECTION)
				XML_PROP(copy, false)
				XML_PROP(filter, false)
				XML_PROP(fitTo, false)
				XML_PROP(flags, false)
				XML_PROP(hitAlpha, false)
				XML_PROP(id, false)
				XML_PROP(intensity, false)
				XML_PROP(locale, false)
				XML_PROP(mirror, false)
				XML_PROP(parent, false)
				XML_PROP(radius, false)
				XML_PROP(rot, false)
				XML_PROP(sigma, false)
				XML_PROP(title, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
			KEY_END()
			XML_KEY(MOVEANI)
				XML_PROP(filter, false)
				XML_PROP(fitTo, false)
				XML_PROP(flags, false)
				XML_PROP(hitAlpha, false)
				XML_PROP(id, false)
				XML_PROP(locale, false)
				XML_PROP(mirror, false)
				XML_PROP(movement, false)
				XML_PROP(rot, false)
				XML_PROP(static, false)
				XML_PROP(title, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
			KEY_END()
			XML_KEY(MOVELINEANI)
				XML_PROP(filter, false)
				XML_PROP(fitTo, false)
				XML_PROP(flags, false)
				XML_PROP(hitAlpha, false)
				XML_PROP(id, false)
				XML_PROP(locale, false)
				XML_PROP(mirror, false)
				XML_PROP(movement, false)
				XML_PROP(rot, false)
				XML_PROP(static, false)
				XML_PROP(title, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
			KEY_END()
			XML_KEY(PHYSOBJ)
				XML_PROP(catbits, false)
				XML_PROP(filter, false)
				XML_PROP(fitTo, false)
				XML_PROP(flags, false)
				XML_PROP(hitAlpha, false)
				XML_PROP(id, false)
				XML_PROP(locale, false)
				XML_PROP(maskbits, false)
				XML_PROP(material, false)
				XML_PROP(mirror, false)
				XML_PROP(physflags, false)
				XML_PROP(rot, false)
				XML_PROP(title, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
			KEY_END()
			XML_KEY(PHYSGROUND)
				XML_PROP(catbits, false)
				XML_PROP(filter, false)
				XML_PROP(fitTo, false)
				XML_PROP(flags, false)
				XML_PROP(hitAlpha, false)
				XML_PROP(id, false)
				XML_PROP(locale, false)
				XML_PROP(maskbits, false)
				XML_PROP(mirror, false)
				XML_PROP(rot, false)
				XML_PROP(title, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
			KEY_END()
			XML_KEY(PRELOAD)
				XML_KEY(ITEM)
					XML_PROP(ani, false)
					XML_PROP(move, false)
				KEY_END()
			KEY_END()
			XML_KEY(ZCONTROLLER)
				XML_KEY(ITEM)
					XML_PROP(IdScene, false)
					XML_PROP(id, false)
					XML_PROP(startY, false)
					XML_PROP(changeZ, false)
					XML_PROP(changeY, false)
				KEY_END()
			KEY_END()
			XML_KEY(MOTIONCONTROLLER)
				XML_KEY(GRID)
					XML_PROP(dir, false)
					XML_PROP(hero, false)
					XML_PROP(heroScene, false)
					XML_PROP(id, false)
					XML_PROP(pass, false)
					XML_PROP(sizeX, false)
					XML_PROP(sizeY, false)
					XML_PROP(startX, false)
					XML_PROP(startY, false)
					XML_PROP(static, false)
					XML_PROP(stepX, false)
					XML_PROP(stepY, false)
					XML_PROP(width, false)
				KEY_END()
			KEY_END()
			XML_KEY(PHYSICS)
			KEY_END()
			XML_KEY(ADDANI)
				XML_PROP(static, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
				XML_PROP(flags, false)
				XML_PROP(mirror, false)
				XML_PROP(id, true)
				XML_PROP(scene, true)
				XML_PROP(copy, false)
				XML_KEY(ROAMING_PARAMS)
					XML_PROP(flags, false)
					XML_PROP(id, false)
					XML_PROP(mirror, false)
					XML_PROP(static, false)
					XML_PROP(z, false)
				KEY_END()
			KEY_END()
			XML_KEY(ENTRANCE)
				XML_PROP(id, true)
				XML_PROP(scene, true)
				XML_PROP(queue, true)
			KEY_END()
			XML_KEY(SOUND)
				XML_PROP(id, true)
				XML_PROP(file, true)
				XML_PROP(title, false)
				XML_PROP(flags, false)
			KEY_END()
			XML_KEY(BEHAVIORCONTROLLER)
				XML_KEY(BHVR_ANI)
					XML_PROP(id, true)
					XML_PROP(scene, false)
					XML_PROP(flags, false)
					XML_KEY(BHVR_MOVE)
						XML_PROP(static, true)
						XML_PROP(id, false)
						XML_PROP(queue, false)
						XML_PROP(delay, false)
						XML_PROP(percent, false)
						XML_PROP(mirror, false)
						XML_PROP(enable, false)
						XML_PROP(reverse, false)
					KEY_END()
				KEY_END()
				XML_KEY(BHVR_SOUND)
					XML_PROP(id, true)
					XML_PROP(delay, false)
					XML_PROP(percent, false)
					XML_PROP(flags, false)
					XML_PROP(enable, false)
				KEY_END()
				layout.top()->children["BHVR_MUSIC"] = layout.top()->children["BHVR_SOUND"];
			KEY_END()
			XML_KEY(QUEUE)
				XML_PROP(id, true)
				XML_PROP(title, false)
				XML_KEY(COMMAND)
					XML_PROP(uninterruptable, false) // TODO
					XML_PROP(interupt_state, false) // TODO
					commandLayout = layout.top();
					XML_PROP(cmd, false)
					XML_PROP(cmd_temp, false)
					XML_PROP(interupt, false)
					XML_PROP(scroll, false)
					XML_PROP(param, false)
					XML_PROP(intersect, false)
					XML_PROP(achievementId, false)
					XML_PROP(procent, false)
					XML_PROP(item, false)
					XML_PROP(taskId, false)
					XML_PROP(check_closed, false)
					XML_PROP(where, false)
					XML_PROP(setHero, false)
					XML_PROP(startFrame, false)
					XML_PROP(int, false)
					XML_PROP(sc, false)
					XML_PROP(obj, false)
					XML_PROP(act, false)
					XML_PROP(scene, false)
					XML_PROP(entr, false)
					XML_PROP(needShow, false)
					XML_PROP(reverse, false)
					XML_PROP(wait, false)
					XML_PROP(id, false)
					XML_PROP(ani, false)
					XML_PROP(mov, false)
					XML_PROP(vis, false)
					XML_PROP(copy, false)
					XML_PROP(msg, false)
					XML_PROP(cycled, false)
					XML_PROP(stop, false)
					XML_PROP(delay, false)
					XML_PROP(x, false)
					XML_PROP(y, false)
					XML_PROP(z, false)
					XML_PROP(mirror, false)
					XML_PROP(static, false)
					XML_PROP(stat, false)
					XML_PROP(type, false)
					XML_PROP(state, false)
					XML_PROP(picId, false)
					XML_PROP(title, false)
				KEY_END()
			KEY_END()
			XML_KEY(PICTURE)
				XML_PROP(fitTo, false)
				XML_PROP(mirror, false)
				XML_PROP(rot, false)
				XML_PROP(scene, false)
				XML_PROP(visible, false)
				XML_PROP(texture, false)
				XML_PROP(hitAlpha, false)
				XML_PROP(filter, false)
				XML_PROP(serializable, false)
				XML_PROP(id, true)
				XML_PROP(title, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
				XML_PROP(flags, false)
				XML_PROP(locale, false)
			KEY_END()
			XML_KEY(OLDANI)
				XML_PROP(isUnlock, false) // TODO
				XML_PROP(hitAlpha, false)
				XML_PROP(fitTo, false)
				XML_PROP(filter, false)
				XML_PROP(mirror, false)
				XML_PROP(serializable, false)
				XML_PROP(id, true)
				XML_PROP(title, false)
				XML_PROP(x, false)
				XML_PROP(y, false)
				XML_PROP(z, false)
				XML_PROP(flags, false)
				XML_PROP(locale, false)
				XML_PROP(static, false)
				XML_KEY(STATICS)
					XML_PROP(delayRelative, false)
					XML_PROP(id, true)
					XML_PROP(title, false)
					XML_PROP(x, false)
					XML_PROP(y, false)
					XML_PROP(locale, false)
				KEY_END()
				XML_KEY(MOVEMENT)
					XML_PROP(dxt, false) // TODO
					XML_PROP(mirrorPrev, false)
					XML_PROP(mirrorNext, false)
					XML_PROP(id, true)
					XML_PROP(title, false)
					XML_PROP(x, false)
					XML_PROP(y, false)
					XML_PROP(z, false)
					XML_PROP(flags, false)
					XML_PROP(locale, false)
					XML_PROP(nIdPrev, true)
					XML_PROP(nIdNext, true)
					XML_PROP(nPrevStepX, false)
					XML_PROP(nPrevStepY, false)
					XML_PROP(nNextStepX, false)
					XML_PROP(nNextStepY, false)
					XML_PROP(dwLoopDelay, false)
					XML_PROP(link, false)
					XML_KEY(PHASE)
						layout.top()->children["COMMAND"] = commandLayout;
						XML_PROP(x, false)
						XML_PROP(y, false)
						XML_PROP(flags, false)
						XML_PROP(delay, false)
						XML_PROP(delayRelative, false)
						XML_PROP(sound, false)
						XML_PROP(cycled, false)
					KEY_END()
				KEY_END()
			KEY_END()
			layout.top()->children["ANI"] = layout.top()->children["OLDANI"];
		KEY_END()
		XML_KEY(INTERACTIONS)
		KEY_END()
		XML_KEY(INVENTORY)
			XML_PROP(x, false)
			XML_PROP(y, false)
			XML_PROP(w, false)
			XML_PROP(h, false)
			XML_PROP(interval, false)
			XML_PROP(cursorOfs, false)
			XML_PROP(mode, false)
			XML_PROP(fitTo, false)
			XML_PROP(waitscreen, false)
			XML_PROP(fontCounter, false)
			XML_PROP(fontText, false)
			XML_PROP(colorCounter, false)
			XML_PROP(colorText, false)
			XML_PROP(auto_combine, false)
			XML_PROP(clear_on_hide, false)
			XML_PROP(scene, false)
			XML_PROP(pic_item, false)
		KEY_END()
	} PARSER_END()

	bool parserCallback_SCENE(ParserNode *node) {
		int16 id;
		if (!readId(node->values["id"], id) || id != _scene._sceneId)
			return parserError("Scene ID does not match the project");
		if (node->values.contains("hero") && !node->values["hero"].empty() && !readId(node->values["hero"], _scene._heroId))
			return parserError("Unknown scene hero");
		_scene._sceneName = node->values.getValOrDefault("title");
		_scene._drawOffset = node->values.contains("drawOffset") ? atoi(node->values["drawOffset"].c_str()) : -1;
		_scene._putPrev = node->values.getValOrDefault("putPrev") == "true" || node->values.getValOrDefault("putPrev") == "1";
		if (node->values.contains("waitscreen"))
			_scene._waitscreen = node->values["waitscreen"] == "true" || node->values["waitscreen"] == "1";
		_scene._dims = Dims(atoi(node->values.getValOrDefault("width", Common::String::format("%d", g_ngi->gameWidth())).c_str()),
			atoi(node->values.getValOrDefault("height", Common::String::format("%d", g_ngi->_backgroundSurface.h)).c_str()));
		_scene._x = strtod(node->values.getValOrDefault("scrollX").c_str(), nullptr);
		_scene._y = strtod(node->values.getValOrDefault("scrollY").c_str(), nullptr);
		return true;
	}

	bool parserCallback_INTERACTIONS(ParserNode *) { return true; }

	bool parserCallback_INVENTORY(ParserNode *node) {
		if (_inventory) {
			// CInventory::Init reads the node of the document (CScene +76)
			_inventory->_xmlDocument.reset(new XmlNode());
			XmlNode *root = _inventory->_xmlDocument->append(node->name);
			copyAttributes(*root, *node);
			_inventoryNodes.clear();
			_inventoryNodes.push_back(root);
			return true;
		}
		Common::Rect area(atoi(node->values.getValOrDefault("w", "1024").c_str()),
			atoi(node->values.getValOrDefault("h", "100").c_str()));
		// CInventory::Init: "fitTo" moves the item area by the widescreen margin
		int x = intProperty(*node, "x");
		Common::StringTokenizer fitTo(node->values.getValOrDefault("fitTo"), " ");
		while (!fitTo.empty()) {
			const Common::String side = fitTo.nextToken();
			if (side == "left")
				x -= g_ngi->_wideOfs;
			else if (side == "right")
				x += g_ngi->_wideOfs;
		}
		area.translate(x, intProperty(*node, "y"));
		getGameLoaderInventory()->setItemArea(_scene._sceneId, area, atoi(node->values.getValOrDefault("interval", "10").c_str()));
		return true;
	}

	static void copyAttributes(XmlNode &target, const ParserNode &node) {
		for (const auto &attribute : node.values)
			target.appendAttr(attribute._key, attribute._value);
	}

	// The children of the INVENTORY node: kept as XmlNode for CInventory::Init
	void addInventoryNode(ParserNode *node) {
		if (!_inventory || node->depth < 1 || (uint)node->depth > _inventoryNodes.size())
			return;
		XmlNode *child = _inventoryNodes[node->depth - 1]->append(node->name);
		copyAttributes(*child, *node);
		_inventoryNodes.resize(node->depth);
		_inventoryNodes.push_back(child);
	}

	// CScene::SetXmlData ADDPIC: a picture of another scene; given attributes override on entry
	bool parserCallback_ADDPIC(ParserNode *node) {
		PicAniInfo ref;
		ref.type = 2;
		if (!readId(node->values["id"], ref.objectId) || !readId(node->values["scene"], ref.sceneId))
			return parserError("Unknown roaming picture or scene");
		ref.copyId = atoi(node->values.getValOrDefault("copy").c_str());
		ref.ox = atoi(node->values.getValOrDefault("x", "-1").c_str());
		ref.oy = atoi(node->values.getValOrDefault("y", "-1").c_str());
		ref.priority = atoi(node->values.getValOrDefault("z", "-1").c_str());
		ref.objectFlags = atoi(node->values.getValOrDefault("flags", "-1").c_str());
		_scene._roamingObjects.push_back(ref);
		return true;
	}

	bool parserCallback_GRIDOBJECT(ParserNode *node) {
		return startCapture(node);
	}

	// IObjectBuilder::CreateBaseObjects GRIDOBJECT: CGridObject(scene), Init, CScene::AddGameObject
	bool createGrid(const XmlNode &node) {
		Common::ScopedPtr<GridObject> grid(new GridObject(&_scene));
		grid->init(node);
		grid->_cnum = _objectOrder++;
		grid->setOXY2();
		_scene.addPicture(grid.release());
		return true;
	}

	// CSelection::Init: the object is kept (stub methods, sceneobjects.h), the subtree is skipped
	bool parserCallback_SELECTION(ParserNode *node) {
		Common::ScopedPtr<Selection> selection(new Selection(&_scene));
		if (!parseObject(*selection, *node))
			return false;
		_scene._selections.push_back(selection.release());
		warning("STUB: XML <SELECTION>");
		node->ignore = true;
		return true;
	}

	// IObjectBuilder::CreateBaseObjects MOVEANI / MOVELINEANI
	bool parserCallback_MOVEANI(ParserNode *node) {
		return addMoveAni(new MoveAniObject(&_scene), node, "MOVEANI");
	}

	bool parserCallback_MOVELINEANI(ParserNode *node) {
		return addMoveAni(new MoveLineAniObject(&_scene), node, "MOVELINEANI");
	}

	bool addMoveAni(MoveAniObject *animation, ParserNode *node, const char *name) {
		_scene.addAni(animation, true);
		if (!parseObject(*animation, *node))
			return false;
		animation->_sceneId = _scene._sceneId;
		warning("STUB: XML <%s>", name);
		node->ignore = true;
		return true;
	}

	// CScene::Init PHYSOBJ / PHYSGROUND of the scene itself: made by CScene::CreateObjects, which adds
	// them to the physics listener; the original has none yet at this point and fails
	bool parserCallback_PHYSOBJ(ParserNode *node) {
		return startPhysics(node);
	}

	bool parserCallback_PHYSGROUND(ParserNode *node) {
		return startPhysics(node);
	}

	// CScene::Init PHYSICS: the Box2D world of the scene and its objects, made when the node is closed
	bool parserCallback_PHYSICS(ParserNode *node) {
		if (!_scene._physListener)
			_scene._physListener.reset(new PhysListener(&_scene));
		return startPhysics(node);
	}

	bool startPhysics(ParserNode *node) {
		if (node->name != "PHYSICS" && !_scene._physListener)
			return parserError("<" + node->name + "> without <PHYSICS> before it");
		_physRoot.reset(new XmlNode());
		XmlNode *root = _physRoot->append(node->name);
		copyAttributes(*root, *node);
		_physNodes.clear();
		_physNodes.push_back(root);
		_physDepth = node->depth;
		return true;
	}

	bool addPhysicsNode(ParserNode *node) {
		if (!_physRoot || node->depth <= _physDepth || static_cast<uint>(node->depth - _physDepth) > _physNodes.size())
			return false;
		XmlNode *child = _physNodes[node->depth - _physDepth - 1]->append(node->name);
		copyAttributes(*child, *node);
		_physNodes.resize(node->depth - _physDepth);
		_physNodes.push_back(child);
		return true;
	}

	void finishPhysics(const XmlNode &root) {
		if (root.name() == "PHYSICS") {
			// CPhysListener::Init: the materials and the settings, then CScene::CreateObjects
			_scene._physListener->init(root);
			_scene._physListener->createObjects(root);
		} else {
			_scene._physListener->createObject(root);
		}
	}

	bool parserCallback_ROAMING_PARAMS(ParserNode *node) {
		warning("STUB: XML <ROAMING_PARAMS>");
		node->ignore = true;
		return true;
	}

	bool parserCallback_REACT_ELLIPTIC(ParserNode *node) {
		warning("STUB: XML <REACT_ELLIPTIC>");
		node->ignore = true;
		return true;
	}

	// CPreloadManager::AddItems: its ITEMs are read in parserCallback_ITEM
	bool parserCallback_PRELOAD(ParserNode *node) {
		return true;
	}

	// CZController::CZController
	bool parserCallback_ZCONTROLLER(ParserNode *node) {
		_scene._zController.reset(new ZController);
		return true;
	}

	// CScene::Init MOTIONCONTROLLER: the 8 direction grid controller (sceneobjects.h, stub)
	bool parserCallback_MOTIONCONTROLLER(ParserNode *node) {
		_scene._motion8Controller.reset(new Motion8Controller(&_scene, nullptr));
		warning("STUB: XML <MOTIONCONTROLLER>");
		node->ignore = true;
		return true;
	}

	// ITEM of ZCONTROLLER (CZController::CZController); the ITEM of PRELOAD is skipped with its parent
	bool parserCallback_ITEM(ParserNode *node) {
		if (getParentNode(node)->name == "PRELOAD") {
			// CPreloadManager::AddItems (11AB0C): the scene, the animation and the movement
			int16 aniId = 0;
			int16 movementId = 0;
			if (!readId(node->values["ani"], aniId) || !readId(node->values["move"], movementId))
				return parserError("Unknown preloaded movement " + node->values["ani"] + " " + node->values["move"]);
			if (g_ngi->_preloadManager)
				g_ngi->_preloadManager->addItem(static_cast<uint16>(_scene._sceneId), static_cast<uint16>(aniId), static_cast<uint16>(movementId));
			return true;
		}
		if (getParentNode(node)->name != "ZCONTROLLER") {
			warning("STUB: XML <ITEM>");
			node->ignore = true;
			return true;
		}
		int16 id;
		if (!readId(node->values["id"], id))
			return parserError("Unknown z controller object " + node->values["id"]);
		Scene *scene = &_scene;
		if (node->values.contains("IdScene") && !node->values["IdScene"].empty()) {
			// the other scene is loaded after this one, the item would have to wait for it
			warning("STUB/untested: ZCONTROLLER ITEM with IdScene=%s is skipped", node->values["IdScene"].c_str());
			return true;
		}
		GameObject *object = scene->findPictureObjectById(id, 0);
		if (!object)
			object = scene->findAniObjectById(id, 0);
		if (!object) {
			warning("ZCONTROLLER: object %s is not in the scene", node->values["id"].c_str());
			return true;
		}
		_scene._zController->addItem(object, intProperty(*node, "startY"), boolProperty(*node, "changeZ"), boolProperty(*node, "changeY"));
		return true;
	}

	bool parserCallback_GRID(ParserNode *node) {
		warning("STUB: XML <GRID>");
		node->ignore = true;
		return true;
	}

	bool parserCallback_ADDANI(ParserNode *node) {
		PicAniInfo ref;
		if (!readId(node->values["id"], ref.objectId) || !readId(node->values["scene"], ref.sceneId))
			return parserError("Unknown roaming animation or scene");
		ref.copyId = atoi(node->values.getValOrDefault("copy").c_str());
		ref.ox = atoi(node->values.getValOrDefault("x", "-1").c_str());
		ref.oy = atoi(node->values.getValOrDefault("y", "-1").c_str());
		ref.priority = atoi(node->values.getValOrDefault("z", "-1").c_str());
		ref.objectFlags = atoi(node->values.getValOrDefault("flags", "-1").c_str());
		ref.flags = node->values.contains("mirror") ? boolProperty(*node, "mirror") : -1;
		if (node->values.contains("static") && !readId(node->values["static"], ref.staticsId))
			return parserError("Unknown roaming static");
		_scene._roamingObjects.push_back(ref);
		return true;
	}

	bool parserCallback_ENTRANCE(ParserNode *node) {
		uint32 id = 0, scene = 0, queue = 0;
		if (!_project._objectIds.findId(node->values["id"], id) ||
			!_project._objectIds.findId(node->values["scene"], scene) ||
			!_project._objectIds.findId(node->values["queue"], queue))
			return parserError("Unknown ID in scene entrance");
		_scene._entrances.push_back(Entrance{(int32)scene, (int32)id, (int32)queue, 0});
		return true;
	}

	static int intProperty(const ParserNode &node, const char *key) {
		return atoi(node.values.getValOrDefault(key).c_str());
	}

	bool parserCallback_GUIMNGR(ParserNode *) {
		_scene._guiManager.reset(new GuiManager(_scene));
		return true;
	}

	bool parserCallback_MCTL_COMPOUND(ParserNode *) {
		_scene._motionController.reset(new MctlCompound());
		return true;
	}

	bool parserCallback_MCTL_ITEM(ParserNode *node) {
		_motionItem = new MctlItem();
		_scene._motionController->_motionControllers.push_back(_motionItem);
		_motionItem->_ofsX = intProperty(*node, "ofsX");
		_motionItem->_ofsY = intProperty(*node, "ofsY");
		_motionItem->_ofsZ = intProperty(*node, "ofsZ");
		return true;
	}

	bool parserCallback_MCTL_GRAPH(ParserNode *) {
		_graph = new MctlGraph();
		_motionItem->_motionControllerObj.reset(_graph);
		_linkEndpoints.clear();
		return true;
	}

	bool parserCallback_GRAPH_NODE(ParserNode *node) {
		const int id = intProperty(*node, "id");
		if (node->name == "GRAPH_SRC") {
			_linkEndpoints.back().first = id;
		} else if (node->name == "GRAPH_DST") {
			_linkEndpoints.back().second = id;
		} else {
			MovGraphNode *point = new MovGraphNode();
			_graph->_nodes.push_back(point);
			point->_id = id;
			point->_x = intProperty(*node, "x");
			point->_y = intProperty(*node, "y");
			point->_z = intProperty(*node, "z");
			point->_flags = intProperty(*node, "flags");
		}
		return true;
	}

	bool parserCallback_GRAPH_LINK(ParserNode *node) {
		MovGraphLink *link = new MovGraphLink();
		_graph->_links.push_back(link);
		_linkEndpoints.emplace_back(-1, -1);
		if (node->values.contains("flags"))
			link->_flags = intProperty(*node, "flags");
		link->_length = strtof(node->values.getValOrDefault("length").c_str(), nullptr);
		link->_angle = strtof(node->values.getValOrDefault("angle").c_str(), nullptr);
		link->_title = node->values.getValOrDefault("title");
		return true;
	}

	bool parserCallback_MOVE(ParserNode *node) {
		uint32 id;
		if (!readId(node->values["id"], id))
			return parserError("Unknown ID on motion graph link: " + node->values["id"]);
		MovGraphLink *link = _graph->_links.back();
		const bool move = node->name == "MOVE";
		(move ? link->_movementIds : link->_staticsIds).push_back(id);
		(move ? link->_movementMirrors : link->_staticsMirrors).push_back(boolProperty(*node, "mirror"));
		return true;
	}

	bool parserCallback_REACT_PARALLEL(ParserNode *node) {
		ReactParallel *region = new ReactParallel(intProperty(*node, "left"), intProperty(*node, "right"));
		region->setAnchorPoints(intProperty(*node, "x1"), intProperty(*node, "y1"), intProperty(*node, "x2"), intProperty(*node, "y2"));
		region->create();
		return setGraphRegion(node, region);
	}

	bool parserCallback_REACT_POLYGONAL(ParserNode *node) {
		return setGraphRegion(node, new ReactPolygonal(intProperty(*node, "centerX"), intProperty(*node, "centerY")));
	}

	bool setGraphRegion(ParserNode *node, MovGraphReact *region) {
		if (getParentNode(node)->name == "GRAPH_LINK") {
			MovGraphLink *link = _graph->_links.back();
			delete link->_movGraphReact;
			link->_movGraphReact = region;
		} else {
			_motionItem->_movGraphReactObj.reset(region);
		}
		return true;
	}

	bool parserCallback_REACT_POINT(ParserNode *node) {
		MovGraphReact *region = getParentNode(getParentNode(node))->name == "GRAPH_LINK" ?
				_graph->_links.back()->_movGraphReact : _motionItem->_movGraphReactObj.get();
		region->_points.push_back(Common::Point(intProperty(*node, "x"), intProperty(*node, "y")));
		return true;
	}

	bool parserCallback_PICTURE(ParserNode *node) {
		return startCapture(node);
	}

	// the object is made when its node closes: the subtree is an XmlNode then
	bool startCapture(ParserNode *node) {
		_capture.start(node->name, node->depth, node->values);
		node->layout = _XMLkeys; // the children come to handleUnknownKey
		return true;
	}

	bool finishCapture() {
		const XmlNode &root = _capture.root();
		bool result = true;
		if (root.name() == "PICTURE")
			result = createPicture(root);
		else if (root.name() == "GRIDOBJECT")
			result = createGrid(root);
		_capture.clear();
		return result;
	}

	// IObjectBuilder::CreateBaseObjects PICTURE: CPictureObject(scene), Init, CScene::AddGameObject
	bool createPicture(const XmlNode &node) {
		Common::ScopedPtr<PictureObject> picture(new PictureObject(&_scene));
		picture->init(node);
		picture->_cnum = _objectOrder++;
		picture->setOXY2();
		_scene.addPicture(picture.release());
		return true;
	}

	bool parserCallback_SOUND(ParserNode *node) {
		uint16 id;
		if (!readId(node->values["id"], id))
			return parserError("Unknown sound ID " + node->values["id"]);
		const int flags = atoi(node->values.getValOrDefault("flags").c_str());
		const bool speech = flags & Sound::kSpeech;
		Common::Path path(speech ? Common::String::format("data/res_%s", _locale) : "data/res");
		path = path.join(Common::String::format("Sounds/%08hu", static_cast<uint16>(_scene._sceneId)));
		if (speech)
			path = path.join("Talks");
		path = path.join(node->values["file"]);
		if (!SearchMan.hasFile(path))
			path = Common::Path("assets").join(path);
		if (!_scene._soundList)
			_scene._soundList.reset(new SoundList());
		_scene._soundList->addSound(id, path, flags);
		return true;
	}

	bool parserCallback_QUEUE(ParserNode *node) {
		Common::ScopedPtr<MessageQueue> queue(new MessageQueue());
		queue->_scene = &_scene;
		queue->_interruptState = -1; // CMessageQueue::Init: CheckInterruptable() at the first Run
		if (!readId(node->values["id"], queue->_queueId))
			return parserError("Unknown queue ID " + node->values["id"]);
		queue->_title = node->values.getValOrDefault("title");
		queue->_sceneKey = (uint16)queue->_queueId; // the ids go up to 65535
		_scene._messageQueues.push_back(queue.release());
		return true;
	}

	bool parserCallback_BEHAVIORCONTROLLER(ParserNode *) {
		_scene._behaviorController.reset(new BehaviorController());
		return true;
	}

	bool parserCallback_BHVR_SOUND(ParserNode *node) {
		BehaviorSound sound = {};
		// Some scenes keep an unfinished entry with an empty id: it never plays (percent 0).
		if (node->values.getValOrDefault("id").empty())
			return true;
		if (!readId(node->values["id"], sound._soundId))
			return parserError("Unknown behavior sound " + node->values["id"]);
		sound._delay = strtoul(node->values.getValOrDefault("delay").c_str(), nullptr, 10);
		sound._percent = strtoul(node->values.getValOrDefault("percent").c_str(), nullptr, 10);
		sound._loop = atoi(node->values.getValOrDefault("flags").c_str()) != 0;
		sound._enabled = !node->values.contains("enable") || boolProperty(*node, "enable");
		_scene._behaviorController->addSound(sound, node->name == "BHVR_MUSIC");
		return true;
	}

	bool parserCallback_BHVR_ANI(ParserNode *node) {
		int16 actorId;
		int16 sceneId = _scene._sceneId;
		if (!readId(node->values["id"], actorId) ||
				(node->values.contains("scene") && !readId(node->values["scene"], sceneId)))
			return parserError("Unknown actor or scene in BHVR_ANI");
		_behaviorAni = &_scene._behaviorController->addAni(actorId, sceneId, atoi(node->values.getValOrDefault("flags").c_str()));
		return true;
	}

	bool parserCallback_BHVR_MOVE(ParserNode *node) {
		// An empty static is an unfinished entry (id 0, percent 0): it never starts.
		int16 staticsId = 0;
		if (!node->values.getValOrDefault("static").empty() && !readId(node->values["static"], staticsId))
			return parserError("Unknown statics '" + node->values["static"] + "' in BHVR_MOVE");
		BehaviorMove &move = _behaviorAni->addMove(staticsId);
		if ((node->values.contains("id") && !readId(node->values["id"], move._movementId)) ||
				(node->values.contains("queue") && !readId(node->values["queue"], move._queueId)))
			return parserError("Unknown movement or queue in BHVR_MOVE");
		move._delay = atoi(node->values.getValOrDefault("delay").c_str());
		move._percent = atoi(node->values.getValOrDefault("percent").c_str());
		move._mirror = boolProperty(*node, "mirror");
		if (node->values.contains("enable") && !boolProperty(*node, "enable"))
			move._flags |= 1;
		return true;
	}

	static bool boolProperty(const ParserNode &node, const char *name) {
		const Common::String &value = node.values.getValOrDefault(name);
		return value == "1" || value == "true" || value == "yes";
	}

	bool parserCallback_COMMAND(ParserNode *node) {
		Common::String failure;
		Common::ScopedPtr<Command> cmd(buildCommand(node->values, failure));
		if (!failure.empty())
			return parserError(failure);
		if (!cmd)
			return true;
		if (getParentNode(node)->name == "INTERACTION")
			_interaction->_messageQueue->addCommandToEnd(cmd.release());
		else if (getParentNode(node)->name == "QUEUE")
			_scene._messageQueues.back()->addCommandToEnd(cmd.release());
		else {
			Movement &movement = *_scene._aniObjects.back()->_movements.back();
			movement._phases[movement._phases.size() - 2]->_command.reset(cmd.release());
		}
		return true;
	}

	bool parserCallback_OLDANI(ParserNode *node) {
		AniObject *animation = new AniObject();
		// addAni resets visibility and draw order, so read the XML fields afterwards.
		_scene.addAni(animation, true);
		if (!parseObject(*animation, *node))
			return false;

		const Common::String &statics = node->values.getValOrDefault("static");
		_hasInitialStatics = !statics.empty();
		if (_hasInitialStatics && !readId(statics, _initialStaticsId))
			return parserError("Unknown initial statics ID '" + statics + "'");

		if (boolProperty(*node, "mirror"))
			animation->_flags |= 8;
		animation->_sceneId = _scene._sceneId;
		animation->_oldAni = node->name == "OLDANI";
		return true;
	}

	bool parseObject(GameObject &object, ParserNode &node) {
		if (!readId(node.values["id"], object._id))
			return parserError("Unknown scene object ID '" + node.values["id"] + "'");

		object._title = node.values.getValOrDefault("title");
		object._x = strtod(node.values.getValOrDefault("x").c_str(), nullptr);
		object._y = strtod(node.values.getValOrDefault("y").c_str(), nullptr);
		object._z = strtod(node.values.getValOrDefault("z").c_str(), nullptr);
		object._objectFlags = strtoul(node.values.getValOrDefault("flags").c_str(), nullptr, 10);
		// XML bit 0 and NGI runtime bit 2 both mean visible.
		object._flags = (object._objectFlags & 1) ? 4 : 0;
		object._cnum = _objectOrder++;
		// CVisibleObject::Init: fitTo shifts by the CRender widescreen offsets (0 at the base size)
		object._rotation = strtof(node.values.getValOrDefault("rot").c_str(), nullptr);
		object._hitAlpha = atoi(node.values.getValOrDefault("hitAlpha", "128").c_str());
		object._filter = atoi(node.values.getValOrDefault("filter").c_str());
		return true;
	}

	bool parserCallback_STATICS(ParserNode *node) {
		Common::ScopedPtr<Statics> pose(new Statics());
		if (!readId(node->values["id"], pose->_staticsId))
			return parserError("Unknown statics ID '" + node->values["id"] + "'");

		pose->_delayRelative = intProperty(*node, "delayRelative");
		pose->_staticsName = node->values.getValOrDefault("title");
		// AniObject subtracts the anchor when drawing a pose. XML stores the texture offset.
		pose->_someX = -strtod(node->values.getValOrDefault("x").c_str(), nullptr);
		pose->_someY = -strtod(node->values.getValOrDefault("y").c_str(), nullptr);
		AniObject &object = *_scene._aniObjects.back();
		const Common::String resource = Common::String::format("%08hu/%08hu/%08hu",
			static_cast<uint16>(_scene._sceneId), static_cast<uint16>(object._id), static_cast<uint16>(pose->_staticsId));
		loadTexture(*pose, resource, isLocalized(*node));

		if (_hasInitialStatics ? pose->_staticsId == _initialStaticsId :
				(!object._statics || static_cast<uint16>(pose->_staticsId) < static_cast<uint16>(object._statics->_staticsId)))
			object._statics = pose.get();
		object._staticsList.push_back(pose.release());
		return true;
	}

	bool parserCallback_MOVEMENT(ParserNode *node) {
		AniObject &object = *_scene._aniObjects.back();
		int16 prevId = 0;
		int16 nextId = 0;
		if (!readId(node->values["nIdPrev"], prevId) || !readId(node->values["nIdNext"], nextId))
			return parserError("Unknown statics ID in movement '" + node->values["id"] + "'");

		Statics *previous = object.getStatic(prevId);
		Statics *next = object.getStatic(nextId);
		if (!previous || !next)
			return parserError("Missing statics for movement '" + node->values["id"] + "'");

		Common::ScopedPtr<Movement> movement(new Movement());
		if (!parseObject(*movement, *node))
			return false;

		movement->_prevStatic = previous;
		movement->_nextStatic = next;
		movement->_mirrorPrev = boolProperty(*node, "mirrorPrev");
		movement->_mirrorNext = boolProperty(*node, "mirrorNext");
		movement->_prevStepX = atoi(node->values.getValOrDefault("nPrevStepX").c_str());
		movement->_prevStepY = atoi(node->values.getValOrDefault("nPrevStepY").c_str());
		movement->_nextStepX = atoi(node->values.getValOrDefault("nNextStepX").c_str());
		movement->_nextStepY = atoi(node->values.getValOrDefault("nNextStepY").c_str());
		movement->_loopDelay = atoi(node->values.getValOrDefault("dwLoopDelay", "42").c_str());
		movement->_link = !node->values.contains("link") || boolProperty(*node, "link");

		// Movement owns its phases except for the terminal statics shared with the animation.
		movement->_phases.push_back(next);
		movement->_framePosOffsets.push_back(Common::Point(movement->_nextStepX, movement->_nextStepY));
		object._movements.push_back(movement.release());
		return true;
	}

	bool parserCallback_PHASE(ParserNode *node) {
		AniObject &animation = *_scene._aniObjects.back();
		Movement &movement = *animation._movements.back();
		const uint index = movement._phases.size() - 1;
		const uint16 movementId = static_cast<uint16>(movement._id);
		const Common::String resource = Common::String::format("%08hu/%08hu/%08hu/%08hu.%03u",
			static_cast<uint16>(_scene._sceneId), static_cast<uint16>(animation._id), movementId, movementId, index);
		Common::ScopedPtr<Phase> phase(new Phase());
		if (node->values.contains("sound") && !readId(node->values["sound"], phase->_soundId))
			return parserError("Unknown phase sound " + node->values["sound"]);
		phase->_loopSound = boolProperty(*node, "cycled");
		phase->_flags = atoi(node->values.getValOrDefault("flags").c_str());
		phase->_delayMs = atoi(node->values.getValOrDefault("delay").c_str());
		phase->_delayRelative = atoi(node->values.getValOrDefault("delayRelative").c_str());
		phase->_x = atoi(node->values.getValOrDefault("x").c_str());
		phase->_y = atoi(node->values.getValOrDefault("y").c_str());
		const Common::Path path = texturePath(resource, isLocalized(*getParentNode(node)));
		phase->setPNG(path, _project._textureSizes.getValOrDefault(path));

		movement._framePosOffsets.insert_at(index, Common::Point(phase->_x, phase->_y));
		movement._phases.insert_at(index, phase.release());
		return true;
	}

	bool closedKeyCallback(ParserNode *node) override {
		if (_capture.isRootClosing(node->depth) && node->name == _capture.root().name())
			return finishCapture();
		if (_physRoot && node->depth == _physDepth && (node->name == "PHYSICS" || node->name == "PHYSOBJ" || node->name == "PHYSGROUND")) {
			finishPhysics(_physRoot->first());
			_physRoot.reset();
			_physNodes.clear();
		}
		if (node->name == "MCTL_GRAPH") {
			// Links can precede their nodes. Only GRAPH_NODE defines the coordinates.
			uint i = 0;
			for (MovGraphLink *link : _graph->_links) {
				const auto &ids = _linkEndpoints[i++];
				link->_graphSrc = _graph->getNodeById(ids.first);
				link->_graphDst = _graph->getNodeById(ids.second);
				if (!link->_graphSrc || !link->_graphDst || !link->_movGraphReact)
					return parserError("Incomplete motion graph link");
			}
		}
		if (node->name == "MCTL_ITEM" && !_motionItem->_motionControllerObj)
			return parserError("Missing motion graph");
		if (node->name == "MOVEMENT")
			_scene._aniObjects.back()->_movements.back()->updateCurrDynamicPhase();
		if (node->name == "OLDANI" && !_scene._aniObjects.back()->_statics)
			return parserError("Missing initial statics for animation");
		if ((node->name == "OLDANI" || node->name == "ANI") && g_ngi->_gameVersion >= 201509 && _scene._aniObjects.back()->_statics) {
			// CAniObject::Init (F29FC): the XML x, y is the pivot, SetStatic adds the offset of the statics
			AniObject &animation = *_scene._aniObjects.back();
			const GameObject &stored = animation;
			animation.setPos(stored._x, stored._y);
		}
		return true;
	}

	template<typename T>
	bool readId(const Common::String &name, T &id) const {
		uint32 value;
		if (!_project._objectIds.findId(name, value) || value > 0xffff)
			return false;
		id = static_cast<T>(value);
		return true;
	}

	static bool isLocalized(const ParserNode &node) {
		return boolProperty(node, "locale");
	}

	bool handleUnknownKey(ParserNode *node) override {
		const ParserNode *parent = getParentNode(node);
		if (!parent)
			return false;
		if (_capture.add(node->name, node->depth, node->values)) {
			node->layout = _XMLkeys;
			return true;
		}
		if (addPhysicsNode(node)) {
			node->layout = _XMLkeys;
			return true;
		}
		addInventoryNode(node);
		if (parent->name == "OLDANI" && node->name == "HITREGION") {
			// CVisibleObject::Init: CHitregionObject::Init
			AniObject *animation = _scene._aniObjects.back();
			XmlNode region(node->name);
			copyAttributes(region, *node);
			animation->_hitregion = new HitregionObject(animation);
			animation->_hitregion->init(region);
			node->layout = _XMLkeys;
			return true;
		}
		if (parent->name == "INTERACTIONS") {
			node->layout = _XMLkeys;
			_interaction = nullptr;
			int16 sceneId = 0;
			if (node->name != "INTERACTION" || !readId(node->values.getValOrDefault("scene"), sceneId) || sceneId != _scene._sceneId)
				return true;
			Common::ScopedPtr<Interact> action(new Interact());
			if (!readId(node->values.getValOrDefault("object"), action->_objectId))
				return parserError("Unknown interaction object");
			action->_sceneId = sceneId;
			action->_actionName = node->values.getValOrDefault("id");
			// CInteract::CInteract: the hero is found in "heroScene", else in the scene of the interaction
			readId(node->values.getValOrDefault("hero"), action->_heroId);
			readId(node->values.getValOrDefault("heroScene"), action->_heroSceneId);
			readId(node->values.getValOrDefault("heroStatic"), action->_heroStaticId);
			action->_heroOffsetX = intProperty(*node, "x");
			action->_heroOffsetY = intProperty(*node, "y");
			action->_heroMirror = boolProperty(*node, "heroMirror");
			action->_copy = intProperty(*node, "copy");
			readId(node->values.getValOrDefault("static"), action->_objectStaticId);
			action->_cursor = node->values.contains("cursor") ? intProperty(*node, "cursor") : getGameLoaderInteractionController()->_cursor;
			action->_weight = action->_weightOriginal = intProperty(*node, "ves");
			action->_activity = action->_activityOriginal = strtof(node->values.getValOrDefault("act", "1.0").c_str(), nullptr);
			action->_importance = action->_importanceOriginal = strtof(node->values.getValOrDefault("importance", "0.0").c_str(), nullptr);
			action->_flags = intProperty(*node, "flags");
			const Common::String item = node->values.getValOrDefault("curor_obj_id");
			if (item == "ANY_OBJECT")
				action->_cursorObjectId = -2;
			else if (!item.empty() && item != "0")
				readId(item, action->_cursorObjectId);
			// CScene::AddInteractionQueue(node, interaction): the queue belongs to the scene
			action->_messageQueue = _scene.addInteractionQueue(action.get());
			_actionInterruptStates.push_back(node->values.contains("uninterruptable") ? intProperty(*node, "interupt_state") : -1);
			_interaction = action.release();
			_actions.push_back(_interaction);
			return true;
		}
		if (parent->name == "INTERACTION") {
			node->layout = _XMLkeys;
			if (_interaction && node->name == "DESCRIPTION")
				_interaction->_description = node->values.getValOrDefault("str");
			return !_interaction || node->name != "COMMAND" || parserCallback_COMMAND(node);
		}
		if (parent->name == "INVENTORY") {
			node->layout = _XMLkeys;
			if (node->name == "GUIMNGR")
				return parserCallback_GUIMNGR(node);
			if (node->name == "PICTURE")
				return parserCallback_PICTURE(node);
			if (node->name == "ITEM" && !_inventory) {
				InventoryPoolItem item = {};
				readId(node->values.getValOrDefault("visSel"), item.pictureObjectSelected);
				if (readId(node->values.getValOrDefault("id"), item.id) && readId(node->values.getValOrDefault("vis"), item.pictureObjectNormal))
					getGameLoaderInventory()->addPoolItem(item);
			}
		}
		if (node->depth == 2 && parent->name == "GUIMNGR" && _scene._guiManager)
			_scene._guiManager->createElement(node->name, node->values, _project._objectIds);
		// Scene nodes outside the supported object types are ignored for now.
		node->ignore = true;
		node->layout = _XMLkeys;
		return true;
	}

	bool textCallback(const Common::String &text) override { return true; }
};

} // End of anonymous namespace

// CCommand::CCommand (10EDBC) for the command of a PHASE
Command *createCommandFromXml(const XmlNode &node) {
	Common::StringMap values;
	for (uint i = 0; i < node.attrCount(); i++)
		values[node.attrName(i)] = node.attrValue(i);
	Common::String failure;
	Command *cmd = buildCommand(values, failure);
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

bool loadSceneXmlFile(const GameProject &project, Scene &scene, const Common::String &path) {
	Common::FSNode file(Common::Path(path, '/'));
	XMLSceneParser parser(project, scene, g_ngi->getResourceLocale());
	return parser.loadStream(file.createReadStream(), path) && parser.parse();
}

void SceneTag::loadSceneXML(const GameProject &project) {
	Common::ScopedPtr<Scene> scene(new Scene());
	scene->_sceneId = _sceneId;
	const Common::Path path = Common::Path("data/res").join(_tag);
	XMLSceneParser parser(project, *scene, g_ngi->getResourceLocale());
	if (!parser.loadStream(SearchMan.createReadStreamForMember(path), path.toString()) || !parser.parse()) {
		warning("Could not load Full Pipe scene %s", _tag.c_str());
		return;
	}

	// The file lists every scene, the parser picks the entries of this one.
	parser.close();
	if (!parser.loadFile("data/interactions.xml") || !parser.parse())
		return;
	parser.registerInteractions();
	// CStateManager::Init has resolved the loaded scenes already, this one is new
	if (g_ngi->_stateManager)
		g_ngi->_stateManager->resolveInteractions();

	debugC(1, kDebugXML, "Loaded Full Pipe scene %s with %u pictures and %u animations",
		_tag.c_str(), scene->_pictureObjects.size(), scene->_aniObjects.size());
	scene->addRoamingPictures(); // CScene::Init: CScene::AddRoamingObjects
	scene->updateLoadingTotal();
	scene->repopulateRenderables(); // CScene::Init
	delete _scene;
	_scene = scene.release();
	// exits.xml exists from the 2015 revision on (the original reads all scenes at once)
	if (g_ngi->_exitManager)
		g_ngi->_exitManager->init("data/exits.xml", _scene);
}

// CGame::CreateContent "create_waitscreen": scene id 1, its controller is kept in +120
static bool createWaitScreen(GameProject &project) {
	Common::ScopedPtr<Scene> scene(new Scene());
	scene->_sceneId = SC_LDR;
	XMLSceneParser parser(project, *scene, g_ngi->getResourceLocale());
	if (!parser.loadFile("data/res/sc_waitscreen.xml") || !parser.parse())
		return false;
	scene->repopulateRenderables(); // CWaitScreen::Init: CScene::Init
	project._sceneTagList->emplace_back();
	SceneTag &tag = project._sceneTagList->back();
	tag._sceneId = 1;
	tag._scene = scene.release();
	g_ngi->_waitScreen = tag._scene;
	new WaitScreenController(1);
	return true;
}

// CGame::CreateContent: the inventory is the scene 0, read from inventory.xml for create_inv
static bool createInventory(GameProject &project) {
	Common::ScopedPtr<Inventory> inventory(new Inventory());
	XMLSceneParser parser(project, *inventory, g_ngi->getResourceLocale(), inventory.get());
	if (!parser.loadFile("data/res/inventory.xml") || !parser.parse())
		return false;
	g_ngi->_inventory = inventory.release(); // the pictures of the buttons without a scene are in it
	if (g_ngi->_inventory->_guiManager)
		g_ngi->_inventory->_guiManager->load(project);
	g_ngi->_inventory->init();
	createSceneController(0); // CInventoryController: CGame::FindScene(0) is the inventory
	return true;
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
Common::Error GameLoader::openProject(const Common::Path &projectPath, const SceneTag *&start, int &width, int &height) {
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
	if (!project._objectIds.load("data/obj.h"))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the Full Pipe object IDs");

	XMLProjectParser parser(project);
	if (!parser.loadStream(SearchMan.createReadStreamForMember(projectPath), projectPath.toString()) || !parser.parse())
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the Full Pipe project");

	start = parser.startScene();
	if (!start)
		return Common::Error(Common::kNoGameDataFoundError, "Could not find the Full Pipe start scene");
	debugC(1, kDebugXML, "Loaded Full Pipe project, start scene %s (%hu)",
		start->_tag.c_str(), static_cast<uint16>(start->_sceneId));
	width = parser.width();
	height = parser.height();
	return Common::kNoError;
}

// CGame::CreateContent (FD88C): the debug font, then the progress units (obj.h, 2 per scene);
// the scenes load on demand, the inventory and the wait screen come with createControllers
void GameLoader::createContent() {
	if (g_ngi->_gameVersion >= 201509)
		g_ngi->debugger().init(_gameProject->_debugFont);
	g_ngi->incrementLoadingPercent(1);
	g_ngi->incrementLoadingPercent(1);
	for (uint i = 0; i < _gameProject->_sceneTagList->size(); i++)
		g_ngi->incrementLoadingPercent(2);
}

// CSplashScreenController::CreateControllers (1A6B8C): the rest, in this loader's order; its 61
// progress units (16 of 1, 9 of 5) go at the closest steps
Common::Error GameLoader::createControllers(const SceneTag *start, SplashScreenController *splash) {
	GameProject &project = *_gameProject;
	for (int i = 0; splash && i < 16; i++)
		splash->incPercent(1);
	if (splash)
		splash->incPercent(5);
	if (start->_sceneId == SC_INTRO1) {
		XMLWalkParser walkParser(project._walkData);
		if (!walkParser.loadFile("data/data.xml") || !walkParser.parse())
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the Full Pipe walking movements");
	}

	_gameVar = new GameVar();
	GameVar *states = _gameVar->addSubVarAsInt("OBJSTATES", 0);
	XMLObjectStateParser stateParser(*states);
	if (!stateParser.loadFile("data/objstates.xml") || !stateParser.parse())
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the object states");
	if (g_ngi->_gameVersion >= 201509) {
		// CStateManager::Init (objstates.xml), SetStartStates, SetActivity; GameVar stays the save store
		g_ngi->_stateManager.reset(new StateManager);
		if (!g_ngi->_stateManager->init("data/objstates.xml"))
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the object states");
		g_ngi->_stateManager->setStartStates();
		g_ngi->_stateManager->setActivity();
		if (splash) {
			splash->incPercent(5); // CStateManager::Init
			splash->incPercent(5); // SetStartStates, SetActivity
		}
	} else {
		g_ngi->setState(sO_EggCracker, g_ngi->getStateValue(sO_EggCracker, sO_DidNotCrackEgg));
	}
	XMLSceneDataParser sceneDataParser(*_gameVar);
	if (!sceneDataParser.loadFile("data/data.xml") || !sceneDataParser.parse())
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the scene data");
	if (g_ngi->_gameVersion >= 201509) {
		XMLPassageParser passageParser(_preloadItems, project._objectIds);
		if (!passageParser.loadFile("data/data.xml") || !passageParser.parse())
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the lift passages");
	}
	if (g_ngi->_gameVersion < 201509)
		g_ngi->lift_resetButtons(); // CStateManager::SetStartStates does it from 201509 on
	if (g_ngi->_gameVersion >= 201509) {
		// CGame::OnShow (FCE28): 3 units per scene, then 1, 1, 1, 1 and 5; the scenes load on demand here
		for (uint i = 0; i < project._sceneTagList->size(); i++)
			g_ngi->incrementLoadingPercent(3);
		for (int i = 0; i < 4; i++)
			g_ngi->incrementLoadingPercent(1);
		g_ngi->incrementLoadingPercent(5);
		if (splash) {
			splash->incPercent(5); // CStateManager::InitData, CGame::OnShow
			splash->incPercent(5); // CGame::LoadInteractions
		}
		setManSpeed(_gameVar, 4.0f); // CSplashScreenController::CreateControllers
	}
	if (project._createInventory && !createInventory(project))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the inventory");
	if (g_ngi->_gameVersion >= 201509 && project._createWaitScreen && !createWaitScreen(project))
		return Common::Error(Common::kNoGameDataFoundError, "Could not read the wait screen");
	_gameVar->addSubVarAsInt("CHAPTERS", 0);
	if (g_ngi->_gameVersion >= 201509) { // tasks.xml is known from the 2015 revision on
		g_ngi->_chapterManager.reset(new ChapterManager);
		if (!g_ngi->_chapterManager->init("data/chapter.xml"))
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the chapters");
		// CSplashScreenController::CreateControllers (1A6B8C): objhelpers.xml, objhints.xml
		g_ngi->_objHelperManager.reset(new ObjHelperManager);
		g_ngi->_objHelperManager->init("data/objhelpers.xml");
		g_ngi->_objHelperHint.reset(new ObjHelperHint);
		g_ngi->_objHelperHint->init("data/objhints.xml");
		if (splash)
			splash->incPercent(5); // hints, help, objhelpers, objhints, exits
		g_ngi->_taskManager.reset(new TaskManager);
		createSceneController(SC_NOTEBOOK); // CNotebookController
		if (!g_ngi->_taskManager->init("data/tasks.xml", project._objectIds))
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the tasks");
		g_ngi->_taskManager->onShow();
		g_ngi->_tutorialManager.reset(new TutorialManager);
		g_ngi->_tutorialManager->init("data/tutorials.xml");
		g_ngi->_catalogManager.reset(new CatalogManager);
		g_ngi->_catalogManager->init("data/catalog.xml");
		if (splash)
			splash->incPercent(5); // tasks, tutorials, chapter, catalog, map
		// CAchievementsManager::Init (after CCatalogManager::Init): achievements.xml
		g_ngi->_achievementsManager.reset(new AchievementsManager);
		g_ngi->_achievementsManager->init("data/achievements.xml");
		if (splash)
			splash->incPercent(5); // achievements
		createSceneController(SC_TUTORIAL); // CTutorialController
		createSceneController(SC_MAINMENU); // CMainMenu
		createSceneController(SC_CONFIRMATION); // CConfirmationDlg
		createSceneController(SC_OPTIONS); // CScOptionsController
		createSceneController(SC_TITLES); // CCreditsController
		createSceneController(SC_MAP); // CMapWindow
		g_ngi->_map.reset(new Map); // CMap, CMap::Reset
		g_ngi->_map->reset();
		g_ngi->_tremble.reset(new Tremble);
		if (!g_ngi->_tremble->init("data/tremble.xml", project._objectIds))
			return Common::Error(Common::kNoGameDataFoundError, "Could not read the tremble objects");
		g_ngi->_hintManager.reset(new HintManager);
		g_ngi->_hintManager->init("data/hints.xml");
		createSceneController(SC_HELP); // CHelpController
		g_ngi->_help.reset(new Help);
		g_ngi->_help->init("data/help.xml");
		g_ngi->_noActionLogger.reset(new NoActionLogger);
		g_ngi->_preloadManager->loadFonts(); // CPreloadManager::LoadFonts
		if (splash)
			splash->incPercent(5);
	}
	return Common::kNoError;
}

Common::Error GameLoader::loadXML(const Common::Path &projectPath, const SceneTag *&start, int &width, int &height) {
	Common::Error result = openProject(projectPath, start, width, height);
	if (result.getCode() != Common::kNoError)
		return result;
	createContent();
	return createControllers(start, nullptr);
}

} // End of namespace NGI
