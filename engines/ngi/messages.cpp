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

#include "common/algorithm.h"

#include "ngi/ngi.h"

#include "ngi/objects.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/movieplayer.h"
#include "ngi/movetoinfo.h"
#include "ngi/scene.h"
#include "ngi/scenecontroller.h"
#include "ngi/statics.h"
#include "ngi/gameloader.h"
#include "ngi/behavior.h"
#include "ngi/dialogcontroller.h"
#include "ngi/xmlnode.h"

namespace NGI {

// The queue whose command runs: the scene handlers look it up by id (getMessageQueueById)
static MessageQueue *s_executingQueue = nullptr;

// CIDList::FindId (1054D8)
static uint32 findId(const Common::String &name) {
	return g_ngi->_gameProject->_objectIds.find(name.c_str());
}

// The scene of a command: the parameter "scene" (FindScene), else the scene of the queue
static Scene *commandScene(Scene *queueScene, const Command *cmd) {
	Scene *scene = queueScene;
	const Common::String name = cmd->getParamString("scene", "");
	if (!name.empty())
		scene = g_ngi->findScene(findId(name));
	return scene;
}

Command::Command() {
	_freeWithQueue = 1;
	_messageNum = 0;
	_excFlags = 0;
	_parId = 0;
}

Command::Command(Command *src) : Message(*src) {
	_messageName = src->_messageName;
	_args = src->_args;
	_mirror = src->_mirror;
	_reverse = src->_reverse;
	_freeWithQueue = 1;
	_messageNum = src->_messageNum;
	_excFlags = src->_excFlags;
	_parId = src->_parId;
}

// CCommand::CCommand(CmdCommand, bool) (10CA08); the queue that gets it owns it (_excFlags 2)
Command::Command(int kind, bool wait) {
	_cmd = kind;
	_wait = wait;
	_freeWithQueue = 1;
	_messageNum = 0;
	_excFlags = 2;
	_parId = 0;
}

// CCommand::CCommand(CmdCommand) (10CA38)
Command::Command(int kind) {
	_cmd = kind;
	_wait = false;
	_freeWithQueue = 1;
	_messageNum = 0;
	_excFlags = 2;
	_parId = 0;
}

// CCommand::CCommand (10EDBC): the kind is the index, the names are compared in upper case
static const char *const kCommandNames[] = {
	"", "SHOW", "HIDE", "START_MOVEMENT", "TALK", "MESSAGE", "SETSCENE", "SOUND", "MOVIE", "START_SLIDING",
	"SET_VES_INTERACTION", "SET_ACTIVE_INTERACTION", "USER", "MOVETO", "ADD_INV_ITEM", "REMOVE_INV_ITEM", "FADE",
	"SET_IMPORTANCE_INTERACTION", "REMOVE_ALL_INV", "ENABLE_BHVR", "SET_FLAGS", "POP_SCENE", "PAUSE", "STOP_MOVEMENT",
	"QUEUE", "SET_STATIC"
};

// CCommand::CCommand(CXmlNode &) (10EDBC): "cmd" number or name, "wait", the rest are parameters
Command::Command(const XmlNode &node) {
	_freeWithQueue = 1;
	_messageNum = 0;
	_excFlags = 2;
	_parId = 0;
	_wait = node.attrBool("wait", false);
	int kind = node.attrInt("cmd", 0);
	if (kind == 0) {
		Common::String name = node.attrStr("cmd", "");
		name.toUppercase();
		for (int i = 1; i < static_cast<int>(ARRAYSIZE(kCommandNames)); i++) {
			if (name == kCommandNames[i]) {
				kind = i;
				break;
			}
		}
	}
	for (uint i = 0; i < node.attrCount(); i++) {
		const Common::String name = node.attrName(i);
		if (name != "cmd" && name != "wait" && !_args.contains(name))
			_args[name] = node.attrValue(i);
	}
	_cmd = commandKindFromOriginal(kind);
}

Command *Command::createClone() {
	return new Command(this);
}

// ExCommand_dropSpecial (46CE40)
void Command::dropSpecial() {
	if (g_ngi->usesEngine2000() && _x == 271 && _y == 214 && _z == 180 && _cmd == 5 && _parentId == 1163)
		_parentId = 0;
}

Command::Command(int parentId, int messageKind, int messageNum, int x, int y, int a7, int a8, int sceneClickX, int sceneClickY, int a11) :
	Message(parentId, messageKind, x, y, a7, a8, sceneClickX, sceneClickY, a11) {
	_freeWithQueue = 1;
	_messageNum = messageNum;
	_excFlags = 0;
	_parId = 0;
}

struct exDesc {
	byte num;
	const char *name;
} static const exTypes[] = {
	{ kCmdStartMovement, "START_MOVEMENT" },
	{ kCmdSetAniQueue, "SET_ANI_QUEUE" },
	{ kCmdSetSceneY, "SET_SCENE_Y" },
	{ kCmdSetSceneX, "SET_SCENE_X" },
	{ kCmdShow, "SHOW" },
	{ kCmdHide, "HIDE" },
	{ kCmdScrollScene, "SCROLL_SCENE" },
	{ kCmdStartAnimEx, "START_ANIM_EX" },
	{ kCmdShow2, "SHOW2" },
	{ kCmdMessage, "MESSAGE" },
	{ kCmdQueue, "QUEUE" },
	{ kCmdMoveToStatic, "MOVE_TO_STATIC" },
	{ kCmdStartSliding, "START_SLIDING" },
	{ kCmdPlayIdle, "PLAY_IDLE" },
	{ kCmdSetStatic, "SET_STATIC" },
	{ kCmdShowFromScene, "SHOW_FROM_SCENE" },
	{ kCmdSetFlags, "SET_FLAGS" },
	{ kCmdSound, "SOUND" },
	{ kCmdStartWalkTo, "START_WALK_TO" },
	{ kCmdDoSomeAnimation, "DO_SOME_ANIMATION" },
	{ kCmdDoSomeAnimation2, "DO_SOME_ANIMATION2" },
	{ kCmdObjectInteraction, "OBJECT_INTERACTION" },
	{ kCmdAddInvItem, "ADD_INV_ITEM" },
	{ kCmdRemoveInvItem, "REMOVE_INV_ITEM" },
	{ kCmdSetCursor, "SET_CURSOR" },
	{ kCmdDisableInput, "DISABLE_INPUT" },
	{ kCmdEnableInput, "ENABLE_INPUT" },
	{ kCmdUser, "USER" },
	{ kCmdPause, "PAUSE" },
	{ kCmdSetScene, "SET_SCENE" },
	{ kCmdMoveTo, "MOVETO" },
	{ kCmdNone, "" }
};

static const char *exCommandType2str(int type) {
	static char buf[10];

	for (int i = 0; exTypes[i].num != kCmdNone; i++)
		if (exTypes[i].num == type)
			return exTypes[i].name;

	snprintf(buf, 10, "%d", type);

	return buf;
}

bool Command::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Command::load()");

	_parentId = file.readSint16LE();
	_cmd = file.readUint32LE();
	_x = file.readSint32LE();
	_y = file.readSint32LE();
	_z = file.readUint32LE();
	_sceneClickX = file.readUint32LE();
	_sceneClickY = file.readUint32LE();
	_invId = file.readUint32LE();
	_wait = file.readUint32LE();
	_param = file.readUint32LE();
	_auxParam = file.readUint32LE();
	_oneShot = file.readUint32LE();
	_armed = file.readUint32LE();

	_messageNum = file.readUint32LE();

	// Command_load (40A0B0, 199705): the commands that start something do not wait for it
	if (g_ngi->usesEngine1997()) {
		if (_cmd >= 3 && _cmd <= 6)
			_wait = 0;
		else if (_cmd == 19)
			_wait = 1;
	}

	_freeWithQueue = 0;

	if (g_ngi->_gameProjectVersion >= 12) {
		_excFlags = file.readUint32LE();
		_parId = file.readUint32LE();
	}

	_objtype = kObjTypeExCommand;

	debugC(6, kDebugXML, "%% <COMMAND parent=%d cmd=%s x=%d y=%d f14=%d sceneX=%d sceneY=%d f20=%d f24=%d param=%d f2c=%d f30=%d f34=%d num=%d flags=%d parId=%d />",
			_parentId, exCommandType2str(_cmd), _x, _y, _z, _sceneClickX, _sceneClickY, _invId, _wait, _param, _auxParam,
			_oneShot, _armed, _messageNum, _excFlags, _parId);

	return true;
}

// CCommand::GetParamFloat (10CA86): strtod stored as a float
float Command::getParamFloat(const char *name, float defaultValue) const {
	if (!_args.contains(name))
		return defaultValue;
	return static_cast<float>(strtod(_args.getVal(name).c_str(), nullptr));
}

// CCommand::SetParamFloat (10F494)
void Command::setParamFloat(const char *name, float value) {
	_args[name] = Common::String::format("%f", value);
	if (g_ngi->_gameVersion >= 201501) // the Windows handlers read the fields
		return;
	if (!strcmp(name, "x"))
		_x = (int)value;
	else if (!strcmp(name, "y"))
		_y = (int)value;
	else if (!strcmp(name, "z"))
		_z = (int)value;
}

float Command::getPositionParam(const char *name, int field) const {
	return getParamFloat(name, static_cast<float>(field));
}

int Command::getParamInt(const char *name, int defaultValue) const {
	return _args.contains(name) ? atoi(_args.getVal(name).c_str()) : defaultValue;
}

// CCommand::SetParamInt (10F384)
void Command::setParamInt(const char *name, int value) {
	_args[name] = Common::String::format("%d", value);
	if (g_ngi->_gameVersion >= 201501) // the Windows handlers read the fields
		return;
	if (!strcmp(name, "x"))
		_x = value;
	else if (!strcmp(name, "y"))
		_y = value;
	else if (!strcmp(name, "z"))
		_z = value;
	else if (!strcmp(name, "copy"))
		_param = value;
}

// CCommand::SetObjectCopy (10F45C)
void Command::setObjectCopy(int copyId) {
	setParamInt("copy", copyId);
}

// the table of CommandKind: the kind of ours for the kind of the Android CCommand
int commandKindFromOriginal(int originalKind) {
	static const int kinds[] = {
		kCmdNone, kCmdShow, kCmdHide, kCmdStartMovement, kCmdTalk, kCmdMessage, kCmdSetScene, kCmdSound, kCmdMovie,
		kCmdStartSliding, kCmdSetVesInteraction, kCmdSetActiveInteraction, kCmdUser, kCmdMoveTo, kCmdAddInvItem,
		kCmdRemoveInvItem, kCmdFade, kCmdSetImpInteraction, kCmdRemoveAllInv, kCmdEnableBhvr, kCmdSetFlags, kCmdPopScene,
		kCmdPause, kCmdStopMovement, kCmdQueue, kCmdSetStatic
	};
	if (originalKind < 1 || originalKind >= static_cast<int>(ARRAYSIZE(kinds)))
		return kCmdNone;
	return kinds[originalKind];
}

// CCommand::GetParamBool (10CCC8)
bool Command::getParamBool(const char *name, bool defaultValue) const {
	if (!_args.contains(name))
		return defaultValue;
	const Common::String &value = _args.getVal(name);
	return value == "true" || value == "1" || value == "yes";
}

// CCommand::GetParamString (10CD74)
Common::String Command::getParamString(const char *name, const Common::String &defaultValue) const {
	return _args.contains(name) ? _args.getVal(name) : defaultValue;
}

// CCommand::GetParamVector2 (10CAE8)
Vector2 Command::getParamVector2(const char *name, const char *xSuffix, const char *ySuffix, float defaultX, float defaultY) const {
	Vector2 result;
	result.x = defaultX;
	result.y = defaultY;
	const Common::String xName = Common::String(name) + xSuffix;
	if (_args.contains(xName))
		result.x = static_cast<float>(strtod(_args.getVal(xName).c_str(), nullptr));
	const Common::String yName = Common::String(name) + ySuffix;
	if (_args.contains(yName))
		result.y = static_cast<float>(strtod(_args.getVal(yName).c_str(), nullptr));
	return result;
}

// CCommand::SetParamString (10F204)
void Command::setParamString(const char *name, const Common::String &value) {
	_args[name] = value;
}

// CCommand::SetParamBool (10FE7C)
void Command::setParamBool(const char *name, bool value) {
	_args[name] = value ? "1" : "0";
}

// CMessageQueueBuilder::AddCmdStartMove (EDBC0)
void Command::setMovementParams(int aniId, int moveId, int copy, bool cycled, bool mirror, bool reverse, int stopFrame, int startFrame) {
	if (g_ngi->_gameVersion < 201501) // the Windows handlers read the fields
		return;
	setParamInt("aniId", aniId);
	setParamInt("copy", copy);
	setParamInt("moveId", moveId);
	setParamBool("cycled", cycled);
	setParamBool("reverse", reverse);
	setParamBool("mirror", mirror);
	setParamInt("stopFrame", stopFrame);
	setParamInt("startFrame", startFrame);
}

// CMessageQueueBuilder::AddCmdStatic (EEA04): the statics by name
void Command::setStaticParams(int aniId, int staticId, int copy) {
	if (g_ngi->_gameVersion < 201501)
		return;
	setParamInt("aniId", aniId);
	setParamString("stat", g_ngi->_gameProject->_objectIds.findName(staticId));
	setParamInt("copy", copy);
}

// CMessageQueueBuilder::AddCmdHide (EDB00)
void Command::setHideParams(int objectId, int copy) {
	if (g_ngi->_gameVersion < 201501)
		return;
	setParamInt("objId", objectId);
	setParamInt("copy", copy);
}

int Command::dispatch() {
	int cnt = 0;
	for (MessageHandler *m = g_ngi->_messageHandlers; m; m = m->nextItem)
		cnt += m->callback(this);

	return cnt;
}

bool Command::handleMessage() {
	const int cnt = dispatch();

	// the queues of the Android build poll their commands, they are not told that one is done
	if (g_ngi->_gameVersion < 201501 && (_cmd == kCmdMessage || (_excFlags & 1))) {
		if (_parId) {
			MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(_parId);
			if (mq)
				mq->update();
		}
	}

	if (_excFlags & 2)
		delete this;

	return (cnt > 0);
}

void Command::sendMessage() {
	g_ngi->_exCommandList.push_back(this);

	processMessages();
}

void Command::postMessage() {
	g_ngi->_exCommandList.push_back(this);
}

void Command::handle() {
	if (g_ngi->_modalObject) {
		g_ngi->_modalObject->handleMessage(this);

		delete this;
	} else {
		postMessage();
	}
}

void Command::setf3c(int val) {
	if (val != -1)
		_freeWithQueue = val;

	_armed = 1;
}

void Command::firef34() {
	if (_armed) {
		if (_freeWithQueue >= _param) {
			_armed = 0;

			sendMessage();

			if (!_oneShot )
				setf3c(_auxParam);
		}
	}
}

ExCommand2::ExCommand2(int messageKind, int parentId, const PointList &points) : Command(parentId, messageKind, 0, 0, 0, 0, 1, 0, 0, 0) {
	_objtype = kObjTypeExCommand2;
	_points = points;
}

ExCommand2::ExCommand2(ExCommand2 *src) : Command(src), _points(src->_points) {}

ExCommand2 *ExCommand2::createClone() {
	return new ExCommand2(this);
}

Message::Message() {
	_cmd = kCmdNone;
	_parentId = 0;

	_x = 0;
	_y = 0;
	_z = 0;
	_sceneClickX = 0;
	_sceneClickY = 0;
	_invId = 0;
	_wait = 0;
	_param = 0;
	_auxParam = 0;
	_oneShot = 0;
	_armed = 0;
}

Message::Message(int parentId, int messageKind, int x, int y, int z, int a7, int sceneClickX, int sceneClickY, int a10) {
	_cmd = messageKind;
	_parentId = parentId;
	_x = x;
	_y = y;
	_z = z;
	_sceneClickX = sceneClickX;
	_sceneClickY = sceneClickY;
	_wait = a7;
	_invId = a10;
	_param = 0;
	_auxParam = 0;
	_oneShot = 0;
	_armed = 0;
}

ObjstateCommand::ObjstateCommand() {
	_value = 0;
	_objtype = kObjTypeObjstateCommand;
}

ObjstateCommand::ObjstateCommand(ObjstateCommand *src) : Command(src) {
	_value = src->_value;
	_objtype = kObjTypeObjstateCommand;

	_objCommandName = src->_objCommandName;
}

bool ObjstateCommand::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "ObjStateCommand::load()");

	_objtype = kObjTypeObjstateCommand;

	Command::load(file);

	_value = file.readUint32LE();

	_objCommandName = file.readPascalString();

	debugC(6, kDebugXML, "%% <COMMAND cmd=\"USER\" type=\"SET_LOGIC\" title=\"%s\" state=\"%d\" />", transCyrillic(_objCommandName.c_str()), _value);

	return true;
}

ObjstateCommand *ObjstateCommand::createClone() {
	return new ObjstateCommand(this);
}

static int s_lastQueueId = 0;

int newQueueId() {
	return ++s_lastQueueId;
}

MessageQueue::MessageQueue() {
	_field_14 = nullptr;
	_parId = 0;
	_id = 0;
	_listId = g_ngi->_gameVersion >= 201501 ? newQueueId() : 0;
	_isFinished = 0;
	_objectFlags = 0;
	_counter = 0;
	_field_38 = 0;
	_flag1 = 0;
}

MessageQueue::MessageQueue(int dataId) {
	_field_14 = nullptr;
	_parId = 0;
	_id = static_cast<int16>(dataId); // the Windows ids are words
	_listId = g_ngi->_globalMessageQueueList->compact();
	// a one-run queue made by the code: the scene deletes it after it stops
	_deleteAfter = g_ngi->_gameVersion >= 201501;
	_isFinished = 0;
	_objectFlags = 0;
	_counter = 0;
	_field_38 = 0;
	_flag1 = 0;
}

MessageQueue::MessageQueue(Scene *scene, bool deleteAfter, int interruptState) : GameObject(scene) {
	_classIds.push_back(6);
	_field_14 = nullptr;
	_parId = 0;
	_id = 0;
	_listId = g_ngi->_globalMessageQueueList->compact();
	_isFinished = 0;
	_objectFlags = 0;
	_counter = 0;
	_field_38 = 0;
	_flag1 = 0;
	_deleteAfter = deleteAfter;
	_interruptState = interruptState;
}

// CMessageQueue::CheckId (10C72A)
void MessageQueue::checkId(uint id) {
	if (id != 0 && _id == 0)
		_id = id;
}

// CMessageQueue::Init (10FFE0)
void MessageQueue::init(const XmlNode &node) {
	GameObject::init(node);
	_state = 0;
	_curIndex = -1;
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "COMMAND")
			continue;
		addCommandToEnd(new Command(node[i]));
	}
	_interruptState = checkInterruptable();
	if (node.checkAttr("uninterruptable"))
		_interruptState = node.attrInt("interupt_state", 0);
	_deleteAfter = false;
}

MessageQueue::MessageQueue(MessageQueue *src, int parId, int field_38) : GameObject(src->_scene) {
	_counter = 0;
	// CMessageQueue::CMessageQueue(CMessageQueue *) (110108)
	_classIds.push_back(6);
	_deleteAfter = src->_deleteAfter;
	_interruptState = src->_interruptState;
	_field_38 = (field_38 == 0);

	// MessageQueue_ctorCopy (46D300, 200008): without the copy flag it holds the commands of the other
	const bool share = g_ngi->usesEngine2000() && field_38 == 0;

	_sharesCommands = share;

	for (Common::List<Command *>::iterator it = src->_commands.begin(); it != src->_commands.end(); ++it) {
		if (share) {
			_commands.push_back(*it);
			continue;
		}

		Command *ex = (*it)->createClone();
		ex->_excFlags |= 2; // the queue owns its commands

		_commands.push_back(ex);
	}
	_field_14 = src->_field_14;

	if (g_ngi->_gameVersion >= 201501) {
		// state 0, index -1; the queue id (+12) and the flags (+8) are not copied
		_parId = 0;
		_listId = newQueueId();
		_id = 0;
		_objectFlags = 0;
		_title = src->_title;
		_interact = src->_interact; // +68 (110108)
		_isFinished = 0;
		_flag1 = 0;
		return;
	}

	if (parId)
		_parId = parId;
	else
		_parId = src->_parId;

	_listId = g_ngi->_globalMessageQueueList->compact();
	_id = src->_id;
	_objectFlags = src->_objectFlags & ~kInGlobalQueue;
	_title = "";

	g_ngi->_globalMessageQueueList->addMessageQueue(this);

	_isFinished = 0;
	_flag1 = 0;
}

// CMessageQueue::~CMessageQueue (10C6CC)
MessageQueue::~MessageQueue() {
	for (Common::List<Command *>::iterator it = _commands.begin(); it != _commands.end(); ++it) {
		Command *ex = *it;

		// the 2015 queue owns every command, the Windows one only those with the flag
		if (g_ngi->usesEngine1997()) {
			// MessageQueue_dtor (40A800): a queue that shares frees only the owned commands
			if (ex && (!_sharesCommands || (ex->_excFlags & 2)))
				delete ex;
		} else if (g_ngi->usesEngine2000()) {
			// MessageQueue_dtor_ (46D680): a command that is not owned is the one of another queue
			if (ex && (!_sharesCommands || ex->_freeWithQueue)) {
				ex->dropSpecial();
				delete ex;
			}
		} else if (ex && (g_ngi->_gameVersion >= 201501 || (ex->_excFlags & 2))) {
			delete ex;
		}
	}

	if (_field_14)
		delete _field_14;

	if (_objectFlags & kInGlobalQueue) {
		g_ngi->_globalMessageQueueList->removeQueueById(_listId);
	}

	// CScene::RemoveQueue
	if (_scene && g_ngi->_gameVersion >= 201501)
		_scene->forgetQueue(this);

	if (!g_ngi->usesEngine1997())
		finish();
}

bool MessageQueue::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "MessageQueue::load()");

	_id = static_cast<int16>(file.readUint16LE());

	int count = file.readUint16LE();

	if (g_ngi->_gameProjectVersion >= 12)
		_title = file.readPascalString();

	for (int i = 0; i < count; i++) {
		Command *tmp;

		// MessageQueue_load (40A4A0, 199705): the commands follow each other without a class tag
		if (g_ngi->_gameProjectVersion >= 12) {
			tmp = file.readClass<Command>();
		} else {
			tmp = new Command();
			tmp->load(file);
		}

		// the commands of the file are not owned alone: a copy of the queue shares them
		if (!g_ngi->usesEngine1997())
			tmp->_excFlags |= 2;
		_commands.push_back(tmp);
	}

	_listId = -1;
	_field_14 = nullptr;
	_parId = 0;
	_isFinished = 0;

	return true;
}

// CMessageQueue::Stop (10C838): a2 is "silent", CGame::OnStopQueue is not called
void MessageQueue::stop(bool silent) {
	if (g_ngi->_gameVersion >= 201501) {
		const int index = _curIndex;
		_state = 0;
		if (index != -1) {
			// CMessageQueue::IsCommand(this, 9, 0) of the original has no effect
			if (isNeedSave() && !silent)
				g_ngi->onStopQueue();
			_curIndex = -1;
			debugC(2, kDebugInfo, "INFO t %u queue %d (%s) stops after the command %d", g_system->getMillis(), _listId, transCyrillic(_title), index);
			if (_deleteAfter && _scene)
				_scene->deleteObjAfter(this);
		}
		return;
	}

	// the Windows queue: emptied and finished
	_flag1 = 0;
	while (getCount())
		removeCommand(0, true);
	_counter = 0;
	_isFinished = 1;
}

// CMctrlMessageQueue::Interrupt (1AD848)
void MctrlMessageQueue::interrupt(bool silent) {
	if (_scene)
		_scene->message("MSG_RESETDEST", "", this);
	MessageQueue::interrupt(silent);
}

void MessageQueue::setObjectCopyAll(int copyId) {
	for (uint i = 0; i < getCount(); i++)
		getCommandByIndex(i)->setObjectCopy(copyId);
}

bool MessageQueue::canInterrupt() {
	if (g_ngi->_gameVersion >= 201501) {
		// CMessageQueue::CanInterrupt (10C7A0)
		if (_interruptState == 0)
			return true;
		if (_interruptState == 1)
			return !isCommand(kCmdStartMovement, true);
		return false;
	}
	if (_interruptState == 0)
		return true;
	if (_interruptState == 1)
		return getCommandNumByType(kCmdStartMovement) == -1;
	return false;
}

bool MessageQueue::run(AniObject *ani) {
	if (g_ngi->_gameVersion >= 201501) {
		// CScene::RunQueueWithAni / RunQueue: a queue without a scene takes the scene of the animation
		Scene *scene = _scene;
		if (!scene && ani) {
			for (int i = (int)g_ngi->_sceneStack.size() - 1; i >= 0 && !scene; i--) {
				const Scene *candidate = g_ngi->_sceneStack[i];
				if (Common::find(candidate->_aniObjects.begin(), candidate->_aniObjects.end(), ani) != candidate->_aniObjects.end() ||
						candidate->findRoamingObject(ani->getKey()) == ani)
					scene = g_ngi->_sceneStack[i];
			}
		}
		if (!scene)
			scene = g_ngi->getCurrentScene();
		if (!scene)
			return false;
		return ani ? scene->runQueueObject(this, ani, 4) : scene->runQueue(this);
	}
	if (checkGlobalExCommandList1() && checkGlobalExCommandList2()) {
		if (!(getFlags() & kInGlobalQueue)) {
			g_ngi->_globalMessageQueueList->addMessageQueue(this);
		}
		if (ani) {
			ani->setQueue(this);
		} else {
			next();
		}
		return true;
	}
	return false;
}

void MessageQueue::update() {
	if (g_ngi->usesEngine1997()) {
		update1997();
		return;
	}
	if (g_ngi->usesEngine2000()) {
		update2000();
		return;
	}
	if (g_ngi->_gameVersion >= 201501) {
		// the Android queues poll their commands (update(elapsed)); this is the Windows event
		return;
	}
	if (_counter > 0)
		_counter--;

	if (getCount()) {
		next();
	} else if (_counter == 0) {
		_isFinished = 1;
		finish();
	}
}

void MessageQueue::messageQueueCallback1(int par) {
	g_ngi->_game->messageQueueCallback1(this, par);
}

void MessageQueue::addCommandToFront(Command *ex) {
	_commands.push_front(ex);
}

void MessageQueue::addCommandToEnd(Command *ex) {
	_commands.push_back(ex);
}

void MessageQueue::addCommand(int pos, Command *ex) {
	Common::List<Command *>::iterator it = _commands.begin();

	// past the end the command is appended
	for (int i = pos; i > 0 && it != _commands.end(); i--)
		++it;

	_commands.insert(it, ex);
}

Command *MessageQueue::getCommandByIndex(uint idx) {
	if (idx >= getCount())
		return nullptr;

	Common::List<Command *>::iterator it = _commands.begin();

	while (idx) {
		++it;
		idx--;
	}

	return *it;
}

int MessageQueue::getCommandNumByType(int kind) {
	int index = 0;
	for (const Command *command : _commands) {
		if (command->_cmd == kind)
			return index;
		++index;
	}
	return -1;
}

void MessageQueue::removeCommand(uint idx, bool doFree) {
	if (idx >= getCount())
		return;

	Common::List<Command *>::iterator it = _commands.begin();

	while (idx) {
		++it;
		idx--;
	}

	if (doFree)
		delete *it;

	_commands.erase(it);
}

// CAniHandler::MergeQueue (1A8EC8): from 201501 copies of the commands, the source is destroyed
void MessageQueue::mergeQueue(MessageQueue *mq) {
	if (g_ngi->_gameVersion >= 201501) {
		for (Common::List<Command *>::iterator it = mq->_commands.begin(); it != mq->_commands.end(); ++it)
			_commands.push_back(new Command(*it));
		delete mq;
		return;
	}
	while (mq->_commands.size()) {
		_commands.push_back(mq->_commands.front());
		mq->_commands.pop_front();
	}
}

void MessageQueue::next() {
	if (g_ngi->usesEngine1997()) {
		next1997();
		return;
	}
	if (g_ngi->usesEngine2000()) {
		next2000();
		return;
	}
	if (g_ngi->_gameVersion >= 201501) {
		nextCommand();
		return;
	}
	if (getCount()) {
		if (!(_objectFlags & 4) && (_objectFlags & 1)) {
			messageQueueCallback1(16);
		}
		if (g_ngi->usesEngine2005())
			wrapDialogRun();
		Command *ex = _commands.front();

		_commands.pop_front();

		_counter++;
		ex->_parId = _listId;
		ex->_excFlags |= (ex->_wait == 0 ? 1 : 0) | (ex->_freeWithQueue != 0 ? 2 : 0);

		_objectFlags |= 4;
		ex->sendMessage();
	} else if (_counter <= 0) {
		_isFinished = 1;
		finish();
	}
}

// MessageQueue_next (40A990): the first command runs now, the game executes it
void MessageQueue::next1997() {
	if (_commands.empty())
		return;

	Command *cmd = _commands.front();
	// the queue can be collected while the command runs
	const bool shares = _sharesCommands;

	_commands.pop_front();
	_counter++;
	g_ngi->_game->executeQueueCommand(this, cmd);

	if (!shares || (cmd->_excFlags & 2))
		delete cmd;
}

// MessageQueue_update (40A8D0): the next command runs, or the queue ends and its parent goes on
void MessageQueue::update1997() {
	MessageQueue *queue = this;

	for (;;) {
		if (queue->_counter > 0)
			queue->_counter--;

		if (!queue->_commands.empty())
			break;

		if (queue->_counter)
			return;

		queue->_isFinished = 1;

		if (!queue->_parId)
			return;

		MessageQueue *parent = g_ngi->_globalMessageQueueList->getMessageQueueById(queue->_parId);

		// the original reads the parent without a test
		if (!parent)
			return;

		if (queue->_flag1) {
			parent->_counter--;

			if (parent->_counter || !parent->_commands.empty())
				return;
		}

		queue = parent;
	}

	queue->next1997();
}

// MessageQueue_next (46DAE0): the first command runs now, or the queue is finished
void MessageQueue::next2000() {
	if (!_commands.empty()) {
		Command *cmd = _commands.front();
		// the queue can be collected while the command runs
		const bool shares = _sharesCommands;

		_commands.pop_front();
		_counter++;
		g_ngi->_game->executeQueueCommand(this, cmd);

		if (!shares || cmd->_freeWithQueue == 1) {
			cmd->dropSpecial();
			delete cmd;
		}
		return;
	}

	if (_counter > 0)
		return;

	_isFinished = 1;
	finish();
}

// MessageQueue_update (46D940): the next command runs, or the queue ends and its parent goes on
void MessageQueue::update2000() {
	MessageQueue *queue = this;
	GlobalMessageQueueList *list = g_ngi->_globalMessageQueueList.get();

	for (;;) {
		if (queue->_counter > 0)
			queue->_counter--;

		if (!queue->_commands.empty())
			break;

		if (queue->_counter)
			return;

		queue->_isFinished = 1;

		if (!queue->_parId)
			return;

		MessageQueue *parent = list->getMessageQueueById(queue->_parId);

		queue->_parId = 0;

		if (!parent)
			return;

		if (queue->_flag1) {
			parent->_counter--;

			if (parent->_counter || !parent->_commands.empty())
				return;
		} else if (list->_deleteParent) {
			delete parent;
			return;
		}

		queue = parent;
	}

	queue->next2000();
}

// CMessageQueue::Next (10F690)
void MessageQueue::nextCommand() {
	_curIndex++;
	int index = _curIndex;
	// the waiting commands, mask 0x282673 of the original
	for (;; index++) {
		if (index >= (int)getCount())
			break;
		if (_curIndex == -1)
			return;
		Command *cmd = getCommandByIndex(index);
		execute(cmd);
		if (_curIndex == -1)
			return;
		if (cmd->_wait) {
			switch (cmd->_cmd) {
			case kCmdStartMovement:
			case kCmdTalk:
			case kCmdMovie:
			case kCmdFade:
			case kCmdStartSliding:
			case kCmdUser:
			case kCmdPause:
			case kCmdMoveTo:
			case kCmdQueue:
			case kCmdSound:
				_state = 2;
				_curIndex = index;
				return;
			default:
				break;
			}
		}
	}
	stop(false);
}

// CMessageQueue::Run (10F6F4)
void MessageQueue::run(int interruptState) {
	_state = 1;
	if (interruptState != 4)
		_interruptState = interruptState;
	if (isNeedSave())
		g_ngi->onStartQueue(_id, _scene->_sceneId);
	_curIndex = -1;
	debugC(2, kDebugInfo, "INFO t %u queue %d (%s) runs in scene %d, interrupt state %d, %d commands", g_system->getMillis(), _listId, transCyrillic(_title), _scene ? _scene->_sceneId : 0, _interruptState,
		(int)getCount());
	nextCommand();
}

// CMessageQueue::Execute (10F59C): the queue polls (Update), the executors do not report back
void MessageQueue::execute(Command *cmd) {
	MessageQueue *outer = s_executingQueue;
	if (g_ngi->_gameVersion < 201501) {
		// the Windows scene code finds the queue of a command by this number (getMessageQueueById)
		cmd->_parId = _listId;
		s_executingQueue = this;
	}
	switch (cmd->_cmd) {
	case kCmdSetFlags:
		executeCmdSetFlags(cmd);
		break;
	case kCmdPause:
		executeCmdPause(cmd);
		break;
	case kCmdMoveTo:
		executeCmdMoveTo(cmd);
		break;
	case kCmdMessage:
		executeCmdMsg(cmd);
		break;
	case kCmdSetScene:
		executeCmdSetSc(cmd);
		break;
	case kCmdSound:
		executeCmdSnd(cmd);
		break;
	case kCmdSetVesInteraction:
		executeCmdSetVesInteraction(cmd);
		break;
	case kCmdSetActiveInteraction:
		executeCmdSetActiveInteraction(cmd);
		break;
	case kCmdSetImpInteraction:
		executeCmdSetImpInteraction(cmd);
		break;
	case kCmdUser:
		executeUserCmd(cmd);
		break;
	case kCmdAddInvItem:
		executeCmdAddInvItem(cmd);
		break;
	case kCmdRemoveInvItem:
		executeCmdRemoveInvItem(cmd);
		break;
	case kCmdRemoveAllInv:
		executeCmdRemoveAllInv(cmd);
		break;
	case kCmdPopScene:
		executeCmdPopScene(cmd);
		break;
	case kCmdQueue:
		executeCmdQueue(cmd);
		break;
	case kCmdShow:
		executeCmdShow(cmd);
		break;
	case kCmdHide:
		executeCmdHide(cmd);
		break;
	case kCmdStartMovement:
		executeCmdStartMove(cmd);
		break;
	case kCmdStartSliding:
		executeCmdStartSliding(cmd);
		break;
	case kCmdSetStatic:
		executeCmdStatic(cmd);
		break;
	case kCmdStopMovement:
		executeCmdStopMovement(cmd);
		break;
	case kCmdEnableBhvr:
		executeCmdEnableBhvr(cmd);
		break;
	case kCmdTalk:
		executeCmdTalk(cmd);
		break;
	case kCmdMovie:
		executeCmdMovie(cmd);
		break;
	case kCmdFade:
		executeCmdFade(cmd);
		break;
	default:
		// kind 0 and the Windows kinds: the original does nothing
		break;
	}
	s_executingQueue = outer;
}

// CMessageQueue::ExecuteCmdPause (10F574)
void MessageQueue::executeCmdPause(Command *cmd) {
	cmd->setParamFloat("timer", cmd->getParamFloat("delay", 0.0f));
}

// The object of a MOVETO command: "obj" (a name) else "objId", with the copy "copy"
static VisibleObject *moveToObject(Scene *scene, const Command *cmd) {
	if (!scene)
		return nullptr;
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(cmd->_args.getValOrDefault("obj"), id);
	const int copy = cmd->getParamInt("copy", 0);
	VisibleObject *object = scene->findVisibleObject(id, copy);
	if (!object)
		object = scene->findVisibleObject(cmd->getParamInt("objId", 0), copy);
	return object;
}

// CMessageQueue::ExecuteCmdMoveTo (10E84C): the original crashes on a missing object
void MessageQueue::executeCmdMoveTo(Command *cmd) {
	VisibleObject *object = moveToObject(_scene, cmd);
	if (!object) {
		warning("Can't find VisibleObject for CMD_MOVETO");
		return;
	}
	const Vector2 offset = cmd->getParamVector2("offset", "X", "Y", 0.0f, 0.0f);
	const Vector2 center = cmd->getParamVector2("center", "X", "Y", 0.0f, 0.0f);
	MoveToInfo *info = new MoveToInfo(cmd->getParamInt("step", 21), offset.x, offset.y, center.x, center.y);
	const float time = cmd->getParamFloat("time", 0.0f);
	static const char *const kItems[][4] = {
		{ "crtX", "endX", "velX", "accX" },
		{ "crtY", "endY", "velY", "accY" },
		{ "crtZ", "endZ", "velZ", "accZ" },
		{ "crtRo", "endRo", "velRo", "accRo" },
		{ "crtPhi", "endPhi", "velPhi", "accPhi" },
		{ "sclX", "sclEndX", "sclVelX", "sclAccX" },
		{ "sclY", "sclEndY", "sclVelY", "sclAccY" },
		{ "rot", "rotEnd", "rotVel", "rotAcc" }
	};
	for (uint i = 0; i < ARRAYSIZE(kItems); i++)
		info->addItem(kItems[i][0], time, 0.0f, cmd->getParamFloat(kItems[i][1], 0.0f), cmd->getParamFloat(kItems[i][2], 0.0f),
			cmd->getParamFloat(kItems[i][3], 0.0f));
	object->moveTo(info);
}

// CMessageQueue::UpdateCmdMoveTo (10FAF0): waits while the object is moving
void MessageQueue::updateCmdMoveTo(Command *cmd) {
	VisibleObject *object = moveToObject(_scene, cmd);
	if (!object || !(object->_objectFlags & 4))
		nextCommand();
}

// The animation of ExecuteCmdStartMove and the like: "ani" and the copy, else "aniId"
static AniObject *commandAni(Scene *scene, uint32 id, int copy, const Command *cmd) {
	AniObject *ani = scene->findAniObjectById(id, copy);
	if (!ani)
		ani = scene->findAniObjectById(cmd->getParamInt("aniId", 0), copy);
	return ani;
}

// CMessageQueue::ExecuteCmdQueue (10E390): "interupt" 0 ... 3, else the queue state (4)
void MessageQueue::executeCmdQueue(Command *cmd) {
	Scene *scene = commandScene(_scene, cmd);
	const uint32 id = findId(cmd->getParamString("id", ""));
	const Common::String interrupt = cmd->getParamString("interupt", "");
	int state = 4;
	if (interrupt == "always")
		state = 0;
	else if (interrupt == "nomove")
		state = 1;
	else if (interrupt == "never")
		state = 2;
	else if (interrupt == "background")
		state = 3;
	if (scene)
		scene->runQueue(id, state, cmd->getParamBool("setHero", false));
}

// CMessageQueue::ExecuteCmdMsg (10D780): "scene" is a name, else a number, else the current scene
void MessageQueue::executeCmdMsg(Command *cmd) {
	uint32 id = findId(cmd->getParamString("scene", ""));
	if (id == 0) {
		const Scene *current = g_ngi->getCurrentScene();
		id = cmd->getParamInt("scene", current ? current->_sceneId : 0);
	}
	Scene *scene = g_ngi->findScene(id);
	if (scene)
		scene->message(cmd->getParamString("msg", ""), cmd->getParamString("param", ""), this);
	else
		warning("Error during CMD_MESSAGE, scene not found.");
}

// CMessageQueue::ExecuteCmdSetSc (10D908): CGame::SetScene is the pending scene
void MessageQueue::executeCmdSetSc(Command *cmd) {
	const uint32 id = findId(cmd->getParamString("scene", ""));
	uint32 entrance = 0;
	const Common::String entranceName = cmd->getParamString("entr", "");
	if (!entranceName.empty())
		entrance = findId(entranceName);
	if (cmd->getParamInt("push", 0))
		g_ngi->pushScene(id);
	else
		g_ngi->_gameLoader->preloadScene(id, entrance);
}

// CMessageQueue::ExecuteCmdSnd (10DA24): CSoundManager::Stop (125202) or Play (1253E8)
void MessageQueue::executeCmdSnd(Command *cmd) {
	const uint32 id = findId(cmd->getParamString("id", ""));
	const bool cycled = cmd->getParamBool("cycled", false);
	if (cmd->getParamBool("stop", false))
		g_ngi->_soundManager.stop(id);
	else
		g_ngi->_soundManager.play(id, cycled, -1.0f, -1.0f, 0);
}

// CMessageQueue::ExecuteCmdSetVesInteraction (10DACC)
void MessageQueue::executeCmdSetVesInteraction(Command *cmd) {
	const Common::String name = cmd->getParamString("int", "");
	const uint32 sceneId = findId(cmd->getParamString("sc", ""));
	const uint32 objectId = findId(cmd->getParamString("obj", ""));
	getGameLoaderInteractionController()->setVes(name, sceneId, objectId, cmd->getParamInt("ves", 1));
}

// PP_Split (EBF98) at a space: an empty text has no part, else every part, the empty ones too
static void splitAtSpace(const Common::String &text, Common::Array<Common::String> &parts) {
	if (text.empty())
		return;
	uint start = 0;
	for (uint i = 0; i < text.size(); i++) {
		if (text[i] == ' ') {
			parts.push_back(text.substr(start, i - start));
			start = i + 1;
		}
	}
	parts.push_back(text.substr(start));
}

// CMessageQueue::ExecuteCmdSetImpInteraction (10DBF0): the n-th interaction gets max - n * step
void MessageQueue::executeCmdSetImpInteraction(Command *cmd) {
	const Common::String ids = cmd->getParamString("id", "");
	if (ids.empty())
		return;
	Common::Array<Common::String> names;
	splitAtSpace(ids, names);
	const float impMax = cmd->getParamFloat("impMax", 1.0f);
	const float step = (impMax - cmd->getParamFloat("impMin", 0.0f)) / static_cast<float>(names.size() + 1);
	for (uint n = 0; n < names.size(); n++) {
		Interact *interaction = getGameLoaderInteractionController()->findInteractionByName(names[n]);
		if (interaction)
			interaction->_importance = impMax - step * static_cast<float>(n);
	}
}

// CMessageQueue::ExecuteCmdSetActiveInteraction (10DD28)
void MessageQueue::executeCmdSetActiveInteraction(Command *cmd) {
	const Common::String name = cmd->getParamString("int", "");
	const uint32 sceneId = findId(cmd->getParamString("sc", ""));
	const uint32 objectId = findId(cmd->getParamString("obj", ""));
	const float act = cmd->getParamFloat("act", 1.0f);
	const float add = cmd->getParamFloat("add", 0.0f);
	getGameLoaderInteractionController()->setActive(name, sceneId, objectId, act, add);
}

// The scene of ExecuteUserCmd (10E68C) and UpdateUserCmd (10FA14): "sc", then "sceneInStack"
static Scene *userCommandScene(const Command *cmd, Scene *queueScene) {
	Scene *scene = nullptr;
	const Common::String name = cmd->getParamString("sc", "");
	if (!name.empty())
		scene = g_ngi->findScene(findId(name));
	int sceneInStack = cmd->getParamInt("sceneInStack", -1);
	if (static_cast<int>(g_ngi->_sceneStack.size()) <= sceneInStack)
		sceneInStack = static_cast<int>(g_ngi->_sceneStack.size()) - 1;
	if (sceneInStack >= 0 && static_cast<int>(g_ngi->_sceneStack.size()) > sceneInStack)
		scene = g_ngi->getSceneInStack(sceneInStack);
	if (!scene)
		scene = queueScene;
	// D191: the original reads the scene of the queue without a check
	if (!scene)
		warning("userCommandScene: the queue has no scene");
	return scene;
}

// CMessageQueue::ExecuteUserCmd (10E68C)
void MessageQueue::executeUserCmd(Command *cmd) {
	Scene *scene = userCommandScene(cmd, _scene);
	if (scene && scene->_controller)
		scene->_controller->executeUserCmd(cmd, this);
}

// CMessageQueue::ExecuteCmdAddInvItem (10DF08)
void MessageQueue::executeCmdAddInvItem(Command *cmd) {
	if (g_ngi->_inventory)
		g_ngi->_inventory->addItem(cmd->getParamString("id", ""), 1);
}

// CMessageQueue::ExecuteCmdRemoveInvItem (10DF68)
void MessageQueue::executeCmdRemoveInvItem(Command *cmd) {
	if (g_ngi->_inventory)
		g_ngi->_inventory->removeItem(cmd->getParamString("id", ""), -1);
}

// CMessageQueue::ExecuteCmdRemoveAllInv (10C81A)
void MessageQueue::executeCmdRemoveAllInv(Command *) {
	if (g_ngi->_inventory)
		g_ngi->_inventory->removeAllItems();
}

// CMessageQueue::ExecuteCmdSetFlags (10E14C): the flags word (+8) is replaced as a whole
void MessageQueue::executeCmdSetFlags(Command *cmd) {
	Scene *scene = commandScene(_scene, cmd);
	if (!scene)
		return;
	VisibleObject *object = scene->findVisibleObject(findId(cmd->getParamString("vis", "")), cmd->getParamInt("copy", 0));
	if (!object)
		return;
	// bit 0 of the original flags is the visible bit 4 of _flags (D85)
	const int current = (object->_objectFlags & ~1) | ((object->_flags & 4) ? 1 : 0);
	object->_objectFlags = cmd->getParamInt("flags", current);
	if (object->_objectFlags & 1)
		object->_flags |= 4;
	else
		object->_flags &= ~4;
}

// CMessageQueue::ExecuteCmdTalk (10D678): CDialogController::Say unless the part is said already
void MessageQueue::executeCmdTalk(Command *cmd) {
	Scene *scene = _scene;
	const Common::String sceneName = cmd->getParamString("scene", "");
	if (!sceneName.empty())
		scene = g_ngi->findScene(findId(sceneName));
	// as the original: the default -1 asks for GetSceneInStack(0xFFFFFFFF), which gives no scene
	const int sceneInStack = cmd->getParamInt("sceneInStack", -1);
	if (sceneInStack <= 0 && static_cast<int>(g_ngi->_sceneStack.size()) > sceneInStack)
		scene = g_ngi->getSceneInStack(static_cast<uint>(sceneInStack));
	const uint32 id = findId(cmd->getParamString("dialogpart", ""));
	if (id != g_ngi->dialogController().getCurTalkId())
		g_ngi->dialogController().say(id, scene);
}

// CMessageQueue::UpdateCmdTalk (10F918): the queue goes on when the part is said
void MessageQueue::updateCmdTalk(Command *cmd) {
	if (!g_ngi->dialogController().isTalked(findId(cmd->getParamString("dialogpart", ""))))
		nextCommand();
}

// CMessageQueue::ExecuteCmdMovie (10DE64): CMoviePlayer::PlayMovie, the final movie sets CGame +28
void MessageQueue::executeCmdMovie(Command *cmd) {
	const Common::String name = cmd->getParamString("fname", "");
	const bool dontStretch = cmd->getParamBool("dontStretch", false);
	const bool finalMovie = cmd->getParamBool("finalMovie", false);
	g_ngi->moviePlayer().playMovie(name, dontStretch);
	if (finalMovie)
		g_ngi->_sceneSetting = true;
}

// CMessageQueue::UpdateCmdMovie (10F9FC): the queue goes on when the movie is over
void MessageQueue::updateCmdMovie(Command *) {
	if (!g_ngi->moviePlayer().isPlaying())
		nextCommand();
}

// CMessageQueue::ExecuteCmdFade (10CC48): the alpha stays unless the command gives one
void MessageQueue::executeCmdFade(Command *cmd) {
	const int state = cmd->getParamInt("state", 0);
	const float alpha = cmd->getParamFloat("alpha", g_ngi->_fader.getAlpha());
	const int delayIn = cmd->getParamInt("delayin", 0);
	const int delayOut = cmd->getParamInt("delayout", 0);
	const int delayWait = cmd->getParamInt("delaywait", 0);
	g_ngi->_fader.setFadeParams(state, alpha, delayIn, delayOut, delayWait);
}

// CMessageQueue::UpdateCmdFade (10FBAC): the queue goes on when the fader left the state
void MessageQueue::updateCmdFade(Command *cmd) {
	if (cmd->getParamInt("state", 0) != g_ngi->_fader.getState())
		nextCommand();
}

// CMessageQueue::ExecuteCmdPopScene (10C82C)
void MessageQueue::executeCmdPopScene(Command *) {
	g_ngi->popScene();
}

// The object of ExecuteCmdShow: "ani" or "aniId", else "pic" or "objId"
static VisibleObject *showObject(Scene *scene, const Command *cmd, bool byAni) {
	const int copy = cmd->getParamInt("copy", 0);
	const Common::String ani = cmd->getParamString("ani", "");
	VisibleObject *object = nullptr;
	if (byAni) {
		uint32 id = findId(ani);
		object = scene->findVisibleObject(id, copy);
		if (!object) {
			if (cmd->getParamInt("aniId", 0) == 0 ||
					(id = cmd->getParamInt("aniId", 0), (object = scene->findVisibleObject(id, copy)) == nullptr)) {
				if (copy == 0)
					object = scene->findVisibleObjectAnyCopy(id);
			}
		}
		return object;
	}
	object = scene->findVisibleObject(findId(cmd->getParamString("pic", "")), copy);
	if (!object)
		object = scene->findVisibleObject(cmd->getParamInt("objId", 0), copy);
	return object;
}

// CMessageQueue::ExecuteCmdShow (10CE00): SetStatic of the movement, SetPos (slot 80), visible
void MessageQueue::executeCmdShow(Command *cmd) {
	Scene *scene = commandScene(_scene, cmd);
	const bool byAni = !cmd->getParamString("ani", "").empty() || cmd->getParamInt("aniId", 0) != 0;
	VisibleObject *object = scene ? showObject(scene, cmd, byAni) : nullptr;
	if (!object) {
		warning("Can't find the object of CMD_SHOW");
		return;
	}
	// the original sets the statics only for a command that names an animation
	if (byAni && object->_objtype == kObjTypeStaticANIObject) {
		AniObject *ani = static_cast<AniObject *>(object);
		const bool mirror = cmd->getParamBool("mirror", (ani->_flags & 8) != 0);
		uint32 staticId = findId(cmd->getParamString("static", ""));
		uint32 moveId = findId(cmd->getParamString("mov", ""));
		if (moveId == 0)
			moveId = cmd->getParamInt("moveId", 0);
		if (moveId != 0) {
			Movement *movement = ani->getMovement(moveId);
			if (movement)
				staticId = movement->_prevStaticId;
		}
		if (staticId != 0)
			ani->setStatic(staticId, mirror);
		else
			ani->_flags = (ani->_flags & ~8) | (mirror ? 8 : 0);
	}
	// the default position is GetX, GetY (EEAD8, EEADC): the stored top left
	const float x = cmd->getParamFloat("x", object->_x);
	const float y = cmd->getParamFloat("y", object->_y);
	float z = cmd->getParamFloat("z", object->_z);
	if (z < -1000.0f)
		z = object->_z;
	if (object->_objtype == kObjTypeStaticANIObject && static_cast<AniObject *>(object)->_oldAni) {
		static_cast<AniObject *>(object)->setOldAniPos(x, y, z); // COldAniObject::SetPos (161924)
	} else {
		object->_z = z;
		object->setTopLeftF(x, y); // CVisibleObject::SetPos (EEACC)
	}
	// the visible bit of the flags (+8 bit 0) is also bit 4 of _flags (D85)
	object->_objectFlags |= 1;
	object->_flags |= 4;
}

// CMessageQueue::ExecuteCmdHide (10D184)
void MessageQueue::executeCmdHide(Command *cmd) {
	Scene *scene = commandScene(_scene, cmd);
	if (!scene)
		return;
	const int copy = cmd->getParamInt("copy", 0);
	uint32 id = findId(cmd->getParamString("vis", ""));
	VisibleObject *object = scene->findVisibleObject(id, copy);
	if (!object) {
		if (cmd->getParamInt("objId", 0) == 0 ||
				(id = cmd->getParamInt("objId", 0), (object = _scene->findVisibleObject(id, copy)) == nullptr)) {
			if (copy == 0)
				object = _scene->findVisibleObjectAnyCopy(id);
		}
	}
	if (!object) {
		warning("Can't find the object of CMD_HIDE");
		return;
	}
	object->_objectFlags &= ~1;
	object->_flags &= ~4;
}

// CMessageQueue::ExecuteCmdStartMove (10D2C0): CAniObject::StartMovement (F0D46), no queue id
void MessageQueue::executeCmdStartMove(Command *cmd) {
	Scene *scene = _scene;
	if (!scene)
		return;
	const uint32 aniId = findId(cmd->getParamString("ani", ""));
	uint32 moveId = findId(cmd->getParamString("mov", ""));
	if (moveId == 0)
		moveId = cmd->getParamInt("moveId", 0);
	const bool cycled = cmd->getParamBool("cycled", false);
	const bool mirror = cmd->getParamBool("mirror", false);
	const bool reverse = cmd->getParamBool("reverse", false);
	const int copy = cmd->getParamInt("copy", 0);
	const int stopFrame = cmd->getParamInt("stopFrame", -1);
	const int startFrame = cmd->getParamInt("startFrame", -1);
	if (copy == -1) {
		for (int n = 0; AniObject *ani = scene->findAniObjectById(aniId, n); n++)
			ani->startMovement(moveId, 0, stopFrame, mirror, cycled, reverse, startFrame, false);
		return;
	}
	AniObject *ani = commandAni(scene, aniId, copy, cmd);
	if (ani)
		ani->startMovement(moveId, 0, stopFrame, mirror, cycled, reverse, startFrame, false);
	else
		warning("Can't find the animation of CMD_START_MOVEMENT");
}

// CMessageQueue::ExecuteCmdStartSliding (10D49C)
void MessageQueue::executeCmdStartSliding(Command *cmd) {
	Scene *scene = _scene;
	if (!scene)
		return;
	const uint32 aniId = findId(cmd->getParamString("ani", ""));
	const int copy = cmd->getParamInt("copy", 0);
	uint32 moveId = findId(cmd->getParamString("mov", ""));
	if (moveId == 0)
		moveId = cmd->getParamInt("moveId", 0);
	const int stopFrame = cmd->getParamInt("stopFrame", -1);
	const bool cycled = cmd->getParamBool("cycled", false);
	const bool mirror = cmd->getParamBool("mirror", false);
	const float stepX = cmd->getParamFloat("stepX", 0.0f);
	const float stepY = cmd->getParamFloat("stepY", 0.0f);
	if (copy == -1) {
		for (int n = 0; AniObject *ani = scene->findAniObjectById(aniId, n); n++)
			ani->startSliding(moveId, cycled, stopFrame, mirror, stepX, stepY);
		return;
	}
	AniObject *ani = commandAni(scene, aniId, copy, cmd);
	if (ani)
		ani->startSliding(moveId, cycled, stopFrame, mirror, stepX, stepY);
	else
		warning("Can't find the animation of CMD_START_SLIDING");
}

// CMessageQueue::ExecuteCmdStopMovement (10E248): CAniObject::StopMovement(id) (EEB6A)
void MessageQueue::executeCmdStopMovement(Command *cmd) {
	Scene *scene = _scene;
	if (!scene)
		return;
	const uint32 aniId = findId(cmd->getParamString("ani", ""));
	const uint32 moveId = findId(cmd->getParamString("mov", ""));
	const int copy = cmd->getParamInt("copy", 0);
	if (copy == -1) {
		for (int n = 0; AniObject *ani = scene->findAniObjectById(aniId, n); n++)
			ani->stopMovementById(moveId);
		return;
	}
	AniObject *ani = commandAni(scene, aniId, copy, cmd);
	if (ani)
		ani->stopMovementById(moveId);
	else
		warning("Can't find the animation of CMD_STOP_MOVEMENT");
}

// CMessageQueue::ExecuteCmdStatic (10E514): SetStatic (slot 140), the mirror stays by default
void MessageQueue::executeCmdStatic(Command *cmd) {
	Scene *scene = _scene;
	if (!scene)
		return;
	const uint32 aniId = findId(cmd->getParamString("ani", ""));
	const uint32 staticId = findId(cmd->getParamString("stat", ""));
	const int copy = cmd->getParamInt("copy", 0);
	if (copy == -1) {
		for (int n = 0; AniObject *ani = scene->findAniObjectById(aniId, n); n++)
			ani->setStatic(staticId, cmd->getParamBool("mirror", (ani->_flags & 8) != 0));
		return;
	}
	AniObject *ani = commandAni(scene, aniId, copy, cmd);
	if (ani)
		ani->setStatic(staticId, cmd->getParamBool("mirror", (ani->_flags & 8) != 0));
	else
		warning("Can't find the animation of CMD_STATIC");
}

// CMessageQueue::ExecuteCmdEnableBhvr (10DFD0): the behavior controller of the scene of the queue
void MessageQueue::executeCmdEnableBhvr(Command *cmd) {
	const bool enable = cmd->getParamBool("enable", false);
	const Common::String ani = cmd->getParamString("ani", "");
	if (!_scene || !_scene->_behaviorController)
		return;
	if (!ani.empty()) {
		_scene->_behaviorController->enableAni(findId(ani), findId(cmd->getParamString("move", "")), enable);
	} else {
		const Common::String sound = cmd->getParamString("sound", "");
		if (!sound.empty())
			_scene->_behaviorController->enableSound(findId(sound), enable);
	}
}

// CMessageQueue::Update (10FD44): only a queue that waits (state 2) polls its current command
void MessageQueue::update(uint32 elapsed) {
	if (_state != 2)
		return;
	Command *cmd = getCommandByIndex(_curIndex);
	switch (cmd->_cmd) {
	case kCmdStartMovement:
		updateCmdStartMove(cmd);
		break;
	case kCmdTalk:
		updateCmdTalk(cmd);
		break;
	case kCmdMovie:
		updateCmdMovie(cmd);
		break;
	case kCmdFade:
		updateCmdFade(cmd);
		break;
	case kCmdSound:
		updateCmdSnd(cmd);
		break;
	case kCmdStartSliding:
		updateCmdStartSliding(cmd);
		break;
	case kCmdUser:
		updateUserCmd(cmd, elapsed);
		break;
	case kCmdPause:
		updateCmdPause(cmd, elapsed);
		break;
	case kCmdMoveTo:
		updateCmdMoveTo(cmd);
		break;
	case kCmdQueue:
		updateCmdQueue(cmd);
		break;
	default:
		break;
	}
}

// CMessageQueue::UpdateCmdStartMove (10F740): the original crashes on a missing object
void MessageQueue::updateCmdStartMove(Command *cmd) {
	Scene *scene = _scene;
	if (!scene) {
		nextCommand();
		return;
	}
	const uint32 id = findId(cmd->getParamString("ani", ""));
	const int copy = cmd->getParamInt("copy", 0);
	if (copy == -1) {
		for (int n = 0;; n++) {
			AniObject *ani = scene->findAniObjectById(id, n);
			if (!ani)
				break;
			if (!ani->currMovement()) {
				nextCommand();
				return;
			}
		}
		return;
	}
	AniObject *ani = commandAni(scene, id, copy, cmd);
	if (!ani || !ani->currMovement())
		nextCommand();
}

// CMessageQueue::UpdateCmdStartSliding (10F81C)
void MessageQueue::updateCmdStartSliding(Command *cmd) {
	Scene *scene = _scene;
	AniObject *ani = scene ? commandAni(scene, findId(cmd->getParamString("ani", "")), cmd->getParamInt("copy", 0), cmd) : nullptr;
	if (!ani || ani->isSlidingEnd(cmd->getParamFloat("endX", 0.0f), cmd->getParamFloat("endY", 0.0f))) {
		if (ani)
			ani->stopMovement();
		nextCommand();
	}
}

// CMessageQueue::UpdateCmdQueue (10FBD8): the queue that the command started is stopped
void MessageQueue::updateCmdQueue(Command *cmd) {
	Scene *scene = commandScene(_scene, cmd);
	MessageQueue *other = scene ? scene->findMessageQueue(findId(cmd->getParamString("id", ""))) : nullptr;
	if (!other || other->_state == 0)
		nextCommand();
}

// CMessageQueue::UpdateCmdPause (10FCF8)
void MessageQueue::updateCmdPause(Command *cmd, uint32 elapsed) {
	const float timer = cmd->getParamFloat("timer", 0.0f) - (float)elapsed;
	if (timer <= 0.0f)
		nextCommand();
	else
		cmd->setParamFloat("timer", timer);
}

// CMessageQueue::UpdateCmdSnd (10F984): CSoundManager::IsPlayed
void MessageQueue::updateCmdSnd(Command *cmd) {
	if (!g_ngi->_soundManager.isPlayed(findId(cmd->getParamString("id", "")), 0))
		nextCommand();
}

// CMessageQueue::UpdateUserCmd (10FA14)
void MessageQueue::updateUserCmd(Command *cmd, uint32 elapsed) {
	Scene *scene = userCommandScene(cmd, _scene);
	if (!scene || !scene->_controller || !scene->_controller->updateUserCmd(cmd, elapsed))
		nextCommand();
}

void MessageQueue::pause() {
	_state = 3;
}

// CMessageQueue::Resume (10F728): the current command is executed again
void MessageQueue::resume() {
	_state = 0;
	if (_curIndex != -1) {
		_curIndex--;
		nextCommand();
	}
}

// CMessageQueue::FinishNow (10FCBC): the commands that do not wait run, then the queue stops
void MessageQueue::finishNow() {
	if (_state == 0)
		return;
	for (int index = _curIndex + 1; index < (int)getCount(); index++) {
		Command *cmd = getCommandByIndex(index);
		if (!cmd->_wait)
			execute(cmd);
	}
	stop(false);
}

// CMessageQueue::TryInterrupt (10FDCA): a queue that cannot be interrupted stops the TALK it is at
void MessageQueue::tryInterrupt() {
	if (_state == 0)
		return;
	if (canInterrupt()) {
		debugC(1, kDebugInfo, "INFO t %u queue %d (scene %d) is interrupted (TryInterrupt, state %d)", g_system->getMillis(), _listId, _scene ? _scene->_sceneId : 0, _interruptState);
		interrupt(false);
	} else if (getCount() != 1 && getCurCommand() && getCurCommand()->_cmd == kCmdTalk) {
		g_ngi->dialogController().stopCurrent();
		update(0);
	}
}

// CMessageQueue::IsNeedSave (10C7C4)
bool MessageQueue::isNeedSave() {
	if (_interruptState == 1)
		return isCommand(kCmdStartMovement, true);
	if (_interruptState == 3)
		return false;
	return _interruptState != 0;
}

// CMessageQueue::SetIntState (10C88A)
void MessageQueue::setIntState(int state) {
	const bool needed = isNeedSave();
	_interruptState = state;
	if (_curIndex != -1 && needed != isNeedSave()) {
		if (needed)
			g_ngi->onStopQueue();
		else
			g_ngi->onStartQueue(_id, _scene ? _scene->_sceneId : 0);
	}
}

// CMessageQueue::GetCurCommand (164888)
Command *MessageQueue::getCurCommand() {
	return _curIndex == -1 ? nullptr : getCommandByIndex(_curIndex);
}

// CMessageQueue::IsCommand (10C76E)
bool MessageQueue::isCommand(int kind, bool fromCurrent) {
	for (int index = fromCurrent ? MAX(_curIndex, 0) : 0; index < (int)getCount(); index++) {
		if (getCommandByIndex(index)->_cmd == kind)
			return true;
	}
	return false;
}

// CMessageQueue::CheckInterruptable (10C73A)
bool MessageQueue::checkInterruptable() {
	for (uint i = 0; i < getCount(); i++) {
		const Command *cmd = getCommandByIndex(i);
		if (cmd->_wait && cmd->_cmd != kCmdSound)
			return false;
	}
	return true;
}

bool MessageQueue::checkGlobalExCommandList1() {
	Command *ex, *ex1;

	for (uint i = 0; i < getCount(); i++) {
		ex = getCommandByIndex(i);

		if (ex->_cmd != kCmdStartMovement && ex->_cmd != kCmdStartSliding && ex->_cmd != kCmdShow && ex->_cmd != kCmdShowFromScene)
			continue;

		for (Common::List<Command *>::iterator it = g_ngi->_exCommandList.begin(); it != g_ngi->_exCommandList.end(); it++) {
			ex1 = *it;

			if (ex1->_cmd != kCmdStartMovement && ex1->_cmd != kCmdStartSliding && ex1->_cmd != kCmdShow && ex1->_cmd != kCmdShowFromScene)
				continue;

			if (ex1->_parentId != ex->_parentId)
				continue;

			if (ex1->_param != ex->_param && ex1->_param != -1 && ex->_param != -1)
				continue;

			MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(ex1->_parId);

			if (mq) {
				if (mq->getFlags() & 1)
					return false;
			}
		}
	}
	return true;
}

bool MessageQueue::checkGlobalExCommandList2() {
	Command *ex, *ex1;

	for (uint i = 0; i < getCount(); i++) {
		ex = getCommandByIndex(i);

		if (ex->_cmd != kCmdStartMovement && ex->_cmd != kCmdStartSliding && ex->_cmd != kCmdShow && ex->_cmd != kCmdShowFromScene)
			continue;

		for (Common::List<Command *>::iterator it = g_ngi->_exCommandList.begin(); it != g_ngi->_exCommandList.end();) {
			ex1 = *it;

			if (ex1->_cmd != kCmdStartMovement && ex1->_cmd != kCmdStartSliding && ex1->_cmd != kCmdShow && ex1->_cmd != kCmdShowFromScene) {
				it++;
				continue;
			}

			if (ex1->_parentId != ex->_parentId) {
				it++;
				continue;
			}

			if (ex1->_param != ex->_param && ex1->_param != -1 && ex->_param != -1) {
				it++;
				continue;
			}

			MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(ex1->_parId);

			if (mq) {
				if (mq->getFlags() & 1)
					return false;

				delete mq;
			}

			it = g_ngi->_exCommandList.erase(it);

			if (ex1->_excFlags & 2) {
				delete ex1;
			}
		}
	}
	return true;
}

void MessageQueue::finish() {
	if (!_parId)
		return;

	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(_parId);

	_parId = 0;

	if (!mq)
		return;

	if (!_flag1) {
		// MessageQueue_next (46DAE0): the parent goes at once when the list deletes parents
		if (g_ngi->usesEngine2000() && g_ngi->_globalMessageQueueList->_deleteParent)
			delete mq;
		else
			mq->update();
		return;
	}

	mq->_counter--;

	if (!mq->_counter && !mq->_commands.size())
		mq->update();
}

void MessageQueue::setObjectCopy(int key1, int key2) {
	for (uint i = 0; i < getCount(); i++) {
		Command *ex = getCommandByIndex(i);
		int k = ex->_cmd;
		if ((k == kCmdStartMovement || k == kCmdStartSliding || k == kCmdShow || k == kCmdHide || k == kCmdSetAniQueue || k == kCmdQueue || k == kCmdMoveToStatic || k == kCmdSetStatic || k == kCmdObjectInteraction)
					&& ex->_param == key1)
			ex->_param = key2;
	}
}

int MessageQueue::calcDuration(AniObject *obj) {
	int res = 0;
	Command *ex;
	Movement *mov;

	for (uint i = 0; i < getCount(); i++) {
		ex = getCommandByIndex(i);
		if (ex->_parentId == obj->_id) {
			if (ex->_cmd == kCmdStartMovement || ex->_cmd == kCmdStartSliding) {
				if ((mov = obj->getMovement(ex->_messageNum)) != nullptr) {
					if (ex->_z >= 1)
						res += ex->_z;
					else
						res += mov->calcDuration();
				}
			}
		}
	}

	return res;
}

void MessageQueue::setObjectCopyForId(int objId, int oldCopyId, int newCopyId) {
	for (uint i = 0; i < getCount(); i++) {
		Command *ex = getCommandByIndex(i);
		int k = ex->_cmd;

		if ((k == kCmdStartMovement || k == kCmdStartSliding || k == kCmdShow || k == kCmdHide || k == kCmdSetAniQueue || k == kCmdQueue || k == kCmdMoveToStatic || k == kCmdSetStatic || k == kCmdObjectInteraction)
			 && ex->_param == oldCopyId
			 && ex->_parentId == objId)
			ex->_param = newCopyId;
	}
}

// MessageQueue::activateExCommandsByKind (406360): the exe tests the first command every time
int MessageQueue::activateExCommandsByKind(int kind) {
	int res = 0;

	for (uint i = 0; i < getCount(); i++) {
		Command *ex = getCommandByIndex(0);

		if (ex->_cmd == kind) {
			ex->_cmd = kCmdNone;
			ex->_excFlags |= 1;

			res++;
		}
	}

	return res;
}

MessageQueue *GlobalMessageQueueList::getMessageQueueById(int id) {
	if (g_ngi->_gameVersion >= 201501) {
		// the queues belong to their scenes (CScene +212 / +236), ids are never reused
		if (id <= 0 || !g_ngi->_gameProject || !g_ngi->_gameProject->_sceneTagList)
			return nullptr;
		for (SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
			if (tag._scene) {
				if (MessageQueue *queue = tag._scene->findQueueById(id))
					return queue;
			}
		}
		return nullptr;
	}
	for (Common::Array<MessageQueue *>::iterator s = begin(); s != end(); ++s) {
		if ((*s)->_listId == id)
			return *s;
	}

	return nullptr;
}

void GlobalMessageQueueList::deleteQueueById(int id) {
	for (uint i = 0; i < size(); i++)
		if (_storage[i]->_listId == id) {
			delete remove_at(i);
			disableQueueById(id);
			return;
		}
}

void GlobalMessageQueueList::removeQueueById(int id) {
	for (uint i = 0; i < size(); i++)
		if (_storage[i]->_listId == id) {
			_storage[i]->_objectFlags &= ~kInGlobalQueue;
			remove_at(i);

			disableQueueById(id);
			return;
		}
}

// GlobalMessageQueueList_deleteAllById (403F60)
void GlobalMessageQueueList::deleteAllById(int dataId) {
	for (uint i = 0; i < size();) {
		MessageQueue *queue = _storage[i];

		if (static_cast<uint16>(queue->_id) != dataId) {
			i++;
			continue;
		}

		exCommandList_removeByParId(queue->_listId);
		remove_at(i);
		delete queue;
	}
}

void GlobalMessageQueueList::disableQueueById(int id) {
	// GlobalMessageQueueList_compact (40AC50): the 1997 list never clears the parent ids
	if (g_ngi->usesEngine1997())
		return;

	for (Common::Array<MessageQueue *>::iterator s = begin(); s != end(); ++s) {
		if ((*s)->_parId == id)
			(*s)->_parId = 0;
	}
}

int GlobalMessageQueueList::compact() {
	if (g_ngi->_gameVersion >= 201501)
		return newQueueId();

	Common::Array<bool> useList(size() + 2);

	for (uint i = 0; i < size();) {
		if (_storage[i]->_isFinished) {
			disableQueueById(_storage[i]->_listId);
			delete remove_at(i);
		} else {
			if ((uint)_storage[i]->_listId < size() + 2)
				useList[_storage[i]->_listId] = true;
			i++;
		}
	}

	uint i;

	for (i = 1; i < size() + 2; i++) {
		if (!useList[i])
			break;
	}

	return i;
}

void GlobalMessageQueueList::addMessageQueue(MessageQueue *msg) {
	if ((msg->getFlags() & kInGlobalQueue) == 0) {
		msg->setFlags(msg->getFlags() | kInGlobalQueue);
		push_back(msg);
	} else {
		warning("Trying to add a MessageQueue already in the queue");
	}
}

void GlobalMessageQueueList::clear() {
	for (iterator it = begin(); it != end(); ++it) {
		// The MessageQueue destructor will try to remove itself from the global
		// queue if it thinks it is in the global queue, which will break the
		// iteration over the list
		(*it)->_objectFlags &= ~kInGlobalQueue;
		(*it)->_parId = 0;
	}
	Common::for_each(begin(), end(), Common::DefaultDeleter<MessageQueue>());
	Common::Array<MessageQueue *>::clear();
}

void clearGlobalMessageQueueList() {
	g_ngi->_globalMessageQueueList->clear();
}

void clearGlobalMessageQueueList1() {
	clearMessages();

	// 201509: queues stay with their scenes (CGame::DoSetScene); stopAllQueues stops them
	if (g_ngi->_gameVersion >= 201501)
		return;

	g_ngi->_globalMessageQueueList->clear();
}

// exCommandList_removeByParId (4328E0)
int exCommandList_removeByParId(int parId) {
	int count = 0;

	for (Common::List<Command *>::iterator it = g_ngi->_exCommandList.begin(); it != g_ngi->_exCommandList.end();) {
		Command *ex = *it;

		if (ex->_parId != parId) {
			++it;
			continue;
		}

		it = g_ngi->_exCommandList.erase(it);

		if (ex->_excFlags & 2)
			delete ex;

		count++;
	}

	return count;
}

// exCommandList_removeByCmdAndNum (432940)
int exCommandList_removeByCmdAndNum(int cmd, int messageNum) {
	int count = 0;

	for (Common::List<Command *>::iterator it = g_ngi->_exCommandList.begin(); it != g_ngi->_exCommandList.end();) {
		Command *ex = *it;

		if (ex->_cmd != cmd || ex->_messageNum != messageNum) {
			++it;
			continue;
		}

		it = g_ngi->_exCommandList.erase(it);

		if (ex->_excFlags & 2)
			delete ex;

		count++;
	}

	return count;
}

void clearMessages() {
	while (g_ngi->_exCommandList.size()) {
		Command *ex = g_ngi->_exCommandList.front();

		g_ngi->_exCommandList.pop_front();

		if (ex->_excFlags & 2)
			delete ex;
	}
}

bool removeMessageHandler(int16 id, int pos) {
	if (g_ngi->_messageHandlers) {
		MessageHandler *curItem = g_ngi->_messageHandlers;
		MessageHandler *prevItem = nullptr;
		int curPos = 0;

		while (id != curItem->id) {
			prevItem = curItem;
			curItem = curItem->nextItem;
			curPos++;

			if (!curItem)
				return false;
		}

		if (pos == -1 || curPos == pos) {
			if (prevItem) {
				prevItem->nextItem = curItem->nextItem;
				updateMessageHandlerIndex(prevItem->nextItem, -1);
			} else {
				// removeMessageHandler (41E800): the head leaves
				g_ngi->_messageHandlers = curItem->nextItem;
			}

			delete curItem;

			return true;
		}
	}

	return false;
}

void updateMessageHandlerIndex(MessageHandler *msg, int offset) {
	for (; msg; msg = msg->nextItem)
		msg->index += offset;
}

void addMessageHandler(int (*callback)(Command *), int16 id) {
	if (getMessageHandlerById(id))
		return;

	MessageHandler *curItem = g_ngi->_messageHandlers;

	if (!curItem) {
		// addMessageHandler (41E780): an empty list gets the head (no loader fills it)
		if (g_ngi->usesEngine2006())
			addMessageHandlerByIndex(callback, 0, id);

		return;
	}

	int index = 0;
	for (MessageHandler *i = g_ngi->_messageHandlers->nextItem; i; i = i->nextItem) {
		curItem = i;
		index++;
	}

	allocMessageHandler(curItem, id, callback, index);

	if (curItem)
		updateMessageHandlerIndex(curItem->nextItem->nextItem, 1);
}

MessageHandler *getMessageHandlerById(int16 id) {
	MessageHandler *curItem = g_ngi->_messageHandlers;

	if (!curItem)
		return nullptr;

	while (id != curItem->id) {
		curItem = curItem->nextItem;

		if (!curItem)
			return nullptr;
	}

	return curItem;
}

bool allocMessageHandler(MessageHandler *where, int16 id, int (*callback)(Command *), int index) {
	MessageHandler *msg = new MessageHandler;

	if (where) {
		msg->nextItem = where->nextItem;
		where->nextItem = msg;
		msg->id = id;
		msg->callback = callback;
		msg->index = index;
	} else {
		msg->nextItem = nullptr;
		msg->id = id;
		msg->callback = callback;
		msg->index = 0;

		g_ngi->_messageHandlers = msg;
	}

	return true;
}

int getMessageHandlersCount() {
	int result;
	MessageHandler *curItem = g_ngi->_messageHandlers;

	for (result = 0; curItem; result++)
		curItem = curItem->nextItem;

	return result;
}

bool addMessageHandlerByIndex(int (*callback)(Command *), int index, int16 id) {
	if (getMessageHandlerById(id))
		return false;

	if (index) {
		MessageHandler *curItem = g_ngi->_messageHandlers;

		for (int i = index - 1; i > 0; i--)
			if (curItem)
				curItem = curItem->nextItem;

		if (!curItem)
			return false;

		bool res = allocMessageHandler(curItem, id, callback, index);

		if (res)
			updateMessageHandlerIndex(curItem->nextItem->nextItem, 1);

		return res;
	} else {
		MessageHandler *newItem = new MessageHandler;

		newItem->nextItem = g_ngi->_messageHandlers;
		newItem->id = id;
		newItem->callback = callback;
		newItem->index = 0;

		updateMessageHandlerIndex(g_ngi->_messageHandlers, 1);
		g_ngi->_messageHandlers = newItem;

		return true;
	}
}

bool insertMessageHandler(int (*callback)(Command *), int index, int16 id) {
	if (getMessageHandlerById(id))
		return false;

	MessageHandler *curItem = g_ngi->_messageHandlers;

	for (int i = index; i > 0; i--)
		if (curItem)
			curItem = curItem->nextItem;

	bool res = allocMessageHandler(curItem, id, callback, index + 1);
	if (curItem)
		updateMessageHandlerIndex(curItem->nextItem->nextItem, 1);

	return res;
}

void clearMessageHandlers() {
	MessageHandler *curItem;
	MessageHandler *nextItem;

	curItem = g_ngi->_messageHandlers;
	if (curItem) {
		do {
			nextItem = curItem->nextItem;

			delete curItem;

			curItem = nextItem;
		} while (nextItem);

		g_ngi->_messageHandlers = nullptr;
	}
}

void processMessages() {
	if (!g_ngi->_isProcessingMessages) {
		g_ngi->_isProcessingMessages = true;

		while (g_ngi->_exCommandList.size()) {
			Command *ex = g_ngi->_exCommandList.front();
			g_ngi->_exCommandList.pop_front();
			ex->handleMessage();
		}
		g_ngi->_isProcessingMessages = false;
	}
}

void updateGlobalMessageQueue(int id, int objid) {
	MessageQueue *m = g_ngi->_globalMessageQueueList->getMessageQueueById(id);
	if (m) {
		m->update();
	}
}

bool runQueue(int queueId, int flags) {
	if (g_ngi->_gameVersion >= 201501) {
		// CScene::RunQueue(scene, id, 4, 0): own interrupt state, not the Windows flags
		return g_ngi->_currentScene && g_ngi->_currentScene->runQueue(queueId, 4);
	}

	MessageQueue *mq = g_ngi->_currentScene->findMessageQueue(queueId);

	if (!mq)
		return false;

	MessageQueue *nmq = new MessageQueue(mq, 0, 0);

	nmq->_objectFlags |= flags;

	if (!nmq->run(nullptr)) {
		g_ngi->_globalMessageQueueList->deleteQueueById(nmq->_listId);
		return false;
	}

	return true;
}

bool runQueueByIdWithAni(AniObject *obj, int queueId, int flags, Scene *scene) {
	if (g_ngi->_gameVersion >= 201501) {
		// CScene::RunQueueByIdWithAni (12263E): kBehaviorQueue (8) is interrupt state 3
		Scene *where = scene ? scene : g_ngi->_currentScene;
		return where && where->runQueueWithAni(queueId, obj, flags == kBehaviorQueue ? 3 : 4);
	}

	MessageQueue *mq = (scene ? scene : g_ngi->_currentScene)->findMessageQueue(queueId);

	if (!mq)
		return false;

	MessageQueue *nmq = new MessageQueue(mq, 0, 0);

	nmq->_objectFlags |= flags;

	if (!nmq->run(obj)) {
		g_ngi->_globalMessageQueueList->deleteQueueById(nmq->_listId);
		return false;
	}

	return true;
}

void postExCommand(int parentId, int keyCode, int x, int y, int f14, int f20) {
	Command *ex = new Command(parentId, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);

	ex->_param = keyCode;
	ex->_excFlags |= 3;
	ex->_x = x;
	ex->_y = y;
	ex->_invId = f20;
	ex->_z = f14 & 0xFFFF;

	ex->postMessage();
}

} // End of namespace NGI
