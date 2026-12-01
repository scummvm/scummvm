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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/messagequeuebuilder.h"
#include "ngi/objects.h"
#include "ngi/scene.h"

namespace NGI {

static int projectId(const Common::String &name) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	return (int)id;
}

// CMessageQueueBuilder::CreateMessageQueue (ED740)
MessageQueue *MessageQueueBuilder::createMessageQueue(Scene *scene, bool deleteAfter) {
	if (!scene)
		return nullptr;
	_queue = new MessageQueue(scene, deleteAfter, 1);
	return _queue;
}

// CCommand::CCommand(kind, wait): the XML loader sets excFlags 2 for the commands of a queue
Command *MessageQueueBuilder::newCommand(int kind, bool wait) {
	Command *command = new Command();
	command->_cmd = kind;
	command->_wait = wait;
	command->_excFlags = 2;
	return command;
}

// the tail of every AddCmd*: push_back at -1, else CMessageQueue::AddCommand
void MessageQueueBuilder::place(Command *command, int position) {
	if (position == -1)
		_queue->addCommandToEnd(command);
	else
		_queue->addCommand(position, command);
}

void MessageQueueBuilder::setParamString(Command *command, const char *name, const Common::String &value) {
	command->_args[name] = value;
}

void MessageQueueBuilder::setParamBool(Command *command, const char *name, bool value) {
	command->_args[name] = value ? "1" : "0";
}

// CIDList::FindName, then SetParamString
void MessageQueueBuilder::setParamName(Command *command, const char *name, uint id) {
	Common::String value = g_ngi->_gameProject->_objectIds.findName(id);
	if (value.empty())
		warning("Name not found in ID list: %i", (int)id);
	command->_args[name] = value;
}

// CMessageQueueBuilder::AddCmdShowAni (ED84C)
void MessageQueueBuilder::addCmdShowAni(uint aniId, uint staticId, uint moveId, uint sceneId, Vector3 pos, int position, bool wait, bool mirror, int copy) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdShow, wait);
	command->setParamInt("aniId", aniId);
	command->setParamInt("copy", copy);
	setParamName(command, "static", staticId);
	command->setParamInt("moveId", moveId);
	setParamBool(command, "mirror", mirror);
	if (sceneId != 0)
		setParamName(command, "scene", sceneId);
	command->_x = -1;
	command->_y = -1;
	command->_z = -1;
	if (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f) {
		command->setParamFloat("x", pos.x);
		command->setParamFloat("y", pos.y);
		command->setParamFloat("z", pos.z);
	}
	command->_parentId = aniId;
	command->_messageNum = moveId;
	command->_auxParam = mirror;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdShowPic (ED9D8)
void MessageQueueBuilder::addCmdShowPic(uint objId, uint sceneId, Vector3 pos, int position, bool wait, int copy) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdShow, wait);
	command->setParamInt("objId", objId);
	command->setParamInt("copy", copy);
	if (sceneId != 0)
		setParamName(command, "scene", sceneId);
	command->_x = -1;
	command->_y = -1;
	command->_z = -1;
	if (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f) {
		command->setParamFloat("x", pos.x);
		command->setParamFloat("y", pos.y);
		command->setParamFloat("z", pos.z);
	}
	command->_parentId = objId;
	command->_messageNum = -1;
	command->_auxParam = -1;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdHide (EDB00)
void MessageQueueBuilder::addCmdHide(uint objId, uint sceneId, int position, bool wait, int copy) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdHide, wait);
	command->setParamInt("objId", objId);
	command->setParamInt("copy", copy);
	if (sceneId != 0)
		setParamName(command, "scene", sceneId);
	command->_parentId = objId;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdStartMove (EDBC0)
void MessageQueueBuilder::addCmdStartMove(uint aniId, uint moveId, bool cycled, bool mirror, bool reverse, int stopFrame, int startFrame, int position, bool wait, int copy) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdStartMovement, wait);
	command->setParamInt("aniId", aniId);
	command->setParamInt("copy", copy);
	command->setParamInt("moveId", moveId);
	setParamBool(command, "cycled", cycled);
	setParamBool(command, "reverse", reverse);
	setParamBool(command, "mirror", mirror);
	command->setParamInt("stopFrame", stopFrame);
	command->setParamInt("startFrame", startFrame);
	command->_parentId = aniId;
	command->_messageNum = moveId;
	command->_mirror = mirror;
	command->_reverse = reverse;
	command->_z = stopFrame;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdStartSliding (EDC9C)
void MessageQueueBuilder::addCmdStartSliding(uint aniId, uint moveId, Vector2 step, bool cycled, bool mirror, int stopFrame, int position, bool wait, int copy) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdStartSliding (the queue cannot run START_SLIDING without the points)");
	Command *command = newCommand(kCmdStartSliding, wait);
	command->setParamInt("aniId", aniId);
	command->setParamInt("copy", copy);
	command->setParamInt("moveId", moveId);
	setParamBool(command, "cycled", cycled);
	setParamBool(command, "mirror", mirror);
	command->setParamInt("stopFrame", stopFrame);
	command->setParamFloat("stepX", step.x);
	command->setParamFloat("stepY", step.y);
	command->_parentId = aniId;
	command->_messageNum = moveId;
	command->_mirror = mirror;
	command->_z = stopFrame;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdTalk (EDD84)
void MessageQueueBuilder::addCmdTalk(uint dialogPartId, uint sceneId, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdTalk (the queue cannot run TALK)");
	Command *command = newCommand(kCmdNone, wait);
	setParamName(command, "dialogpart", dialogPartId);
	if (sceneId != 0)
		setParamName(command, "scene", sceneId);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdMessage (EDE4C)
void MessageQueueBuilder::addCmdMessage(uint sceneId, const Common::String &msg, const Common::String &param, int position, bool wait) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdMessage, wait);
	setParamName(command, "scene", sceneId);
	setParamString(command, "msg", msg);
	setParamString(command, "param", param);
	command->_messageName = msg;
	command->_messageNum = projectId(msg);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdSetScene (EDF2C)
void MessageQueueBuilder::addCmdSetScene(uint sceneId, uint entranceId, int push, int position, bool wait) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdSetScene, wait);
	setParamName(command, "scene", sceneId);
	if (entranceId != 0)
		setParamName(command, "entr", entranceId);
	command->setParamInt("push", push);
	command->_parentId = sceneId;
	command->_messageNum = entranceId;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdSound (EE004)
void MessageQueueBuilder::addCmdSound(uint soundId, bool cycled, bool stop, int position, bool wait) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdSound, wait);
	setParamName(command, "id", soundId);
	setParamBool(command, "cycled", cycled);
	setParamBool(command, "stop", stop);
	command->_param = cycled;
	command->_z = stop ? 2 : 1;
	command->_messageNum = soundId;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdSetVesInteraction (EE0C0)
void MessageQueueBuilder::addCmdSetVesInteraction(const Common::String &interaction, uint sceneId, uint objId, int ves, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdSetVesInteraction (the queue cannot run this command)");
	Command *command = newCommand(kCmdNone, wait);
	setParamString(command, "int", interaction);
	setParamName(command, "scene", sceneId);
	setParamName(command, "obj", objId);
	command->setParamInt("ves", ves);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdSetImpInteraction (EE1B8)
void MessageQueueBuilder::addCmdSetImpInteraction(const Common::String &id, float impMax, float impMin, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdSetImpInteraction (the queue cannot run this command)");
	Command *command = newCommand(kCmdNone, wait);
	setParamString(command, "id", id);
	command->setParamFloat("impMax", impMax);
	command->setParamFloat("impMin", impMin);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdSetActiveInteraction (EE254)
void MessageQueueBuilder::addCmdSetActiveInteraction(const Common::String &interaction, uint sceneId, uint objId, float act, float add, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdSetActiveInteraction (the queue cannot run this command)");
	Command *command = newCommand(kCmdNone, wait);
	setParamString(command, "int", interaction);
	setParamName(command, "scene", sceneId);
	setParamName(command, "obj", objId);
	command->setParamFloat("act", act);
	command->setParamFloat("add", add);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdMovie (EE35C)
void MessageQueueBuilder::addCmdMovie(const Common::String &fileName, bool dontStretch, bool finalMovie, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdMovie (the queue cannot run MOVIE)");
	Command *command = newCommand(kCmdNone, wait);
	setParamString(command, "fname", fileName);
	setParamBool(command, "dontStretch", dontStretch);
	setParamBool(command, "finalMovie", finalMovie);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdAddInvItem (EE3F8)
void MessageQueueBuilder::addCmdAddInvItem(const Common::String &id, int position, bool wait) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdAddInvItem, wait);
	setParamString(command, "id", id);
	command->_parentId = projectId(id);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdRemoveInvItem (EE46C)
void MessageQueueBuilder::addCmdRemoveInvItem(const Common::String &id, int position, bool wait) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdRemoveInvItem, wait);
	setParamString(command, "id", id);
	command->_parentId = projectId(id);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdRemoveAllInvItems (EE4E0)
void MessageQueueBuilder::addCmdRemoveAllInvItems(int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdRemoveAllInvItems (the queue cannot run this command)");
	place(newCommand(kCmdNone, wait), position);
}

// CMessageQueueBuilder::AddCmdFade (EE528)
void MessageQueueBuilder::addCmdFade(int state, float alpha, int delayIn, int delayOut, int delayWait, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdFade (the queue cannot run FADE)");
	Command *command = newCommand(kCmdNone, wait);
	command->setParamInt("state", state);
	command->setParamFloat("alpha", alpha);
	command->setParamInt("delayin", delayIn);
	command->setParamInt("delayout", delayOut);
	command->setParamInt("delaywait", delayWait);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdEnableBhvrAni (EE5CC)
void MessageQueueBuilder::addCmdEnableBhvrAni(uint aniId, bool enable, uint moveId, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdEnableBhvrAni (the queue cannot run this command)");
	Command *command = newCommand(kCmdNone, wait);
	setParamName(command, "ani", aniId);
	setParamName(command, "move", moveId);
	setParamBool(command, "enable", enable);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdEnableBhvrSound (EE684)
void MessageQueueBuilder::addCmdEnableBhvrSound(uint soundId, bool enable, int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdEnableBhvrSound (the queue cannot run this command)");
	Command *command = newCommand(kCmdNone, wait);
	setParamName(command, "sound", soundId);
	setParamBool(command, "enable", enable);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdSetFlags (EE714)
void MessageQueueBuilder::addCmdSetFlags(uint sceneId, uint objId, int flags, int position, bool wait, int copy) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdSetFlags (the queue cannot run SET_FLAGS)");
	Command *command = newCommand(kCmdNone, wait);
	setParamName(command, "scene", sceneId);
	setParamName(command, "vis", objId);
	command->setParamInt("copy", copy);
	command->setParamInt("flags", flags);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdPopScene (EE7F8)
void MessageQueueBuilder::addCmdPopScene(int position, bool wait) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdPopScene (the queue cannot run POP_SCENE)");
	place(newCommand(kCmdNone, wait), position);
}

// CMessageQueueBuilder::AddCmdPause (EE840)
void MessageQueueBuilder::addCmdPause(float delay, int position, bool wait) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdPause, wait);
	command->setParamFloat("delay", delay);
	command->_messageNum = MAX(0, (int)delay);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdStopMovement (EE89C)
void MessageQueueBuilder::addCmdStopMovement(uint aniId, uint moveId, int position, bool wait, int copy) {
	if (!_queue)
		return;
	warning("STUB/untested: CMessageQueueBuilder::AddCmdStopMovement (the queue cannot run STOP_MOVEMENT)");
	Command *command = newCommand(kCmdNone, wait);
	command->setParamInt("aniId", aniId);
	setParamName(command, "mov", moveId);
	command->setParamInt("copy", copy);
	place(command, position);
}

// CMessageQueueBuilder::AddCmdQueue (EE93C)
void MessageQueueBuilder::addCmdQueue(uint queueId, uint sceneId, const Common::String &interrupt, int position, bool wait) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdQueue, wait);
	setParamName(command, "scene", sceneId);
	setParamName(command, "id", queueId);
	setParamString(command, "interupt", interrupt);
	command->_messageNum = queueId;
	place(command, position);
}

// CMessageQueueBuilder::AddCmdStatic (EEA04)
void MessageQueueBuilder::addCmdStatic(uint aniId, uint staticId, int position, bool wait, int copy) {
	if (!_queue)
		return;
	Command *command = newCommand(kCmdSetStatic, wait);
	command->setParamInt("aniId", aniId);
	setParamName(command, "stat", staticId);
	command->setParamInt("copy", copy);
	command->_parentId = aniId;
	command->_auxParam = -1;
	command->_messageNum = staticId;
	place(command, position);
}

} // End of namespace NGI
