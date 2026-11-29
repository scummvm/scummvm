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

#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/controllerhelpers.h"

namespace NGI {

Command *messageCommand(const char *name, int wait, int excFlags, const char *param) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	Command *command = new Command(0, kCmdMessage, id, 0, 0, 0, wait, 0, 0, 0);
	command->_messageName = name;
	command->_args["msg"] = name;
	if (param)
		command->_args["param"] = param;
	command->_excFlags |= excFlags;
	return command;
}

Command *movementCommand(int aniId, int movementId, int copyId, bool mirror) {
	Command *command = new Command(aniId, kCmdStartMovement, movementId, 0, 0, 0, 1, 0, 0, 0);
	command->_param = copyId;
	command->_mirror = mirror;
	command->_excFlags |= 2;
	return command;
}

Command *movementCommand(const AniObject *ani, int movementId) {
	return movementCommand(ani->_id, movementId, ani->_copyId);
}

Command *pauseCommand(int delay) {
	Command *command = new Command(0, kCmdPause, delay, 0, 0, 0, 1, 0, 0, 0);
	command->_excFlags |= 2;
	return command;
}

Command *hideCommand(int objectId, int copyId) {
	Command *command = new Command(objectId, kCmdHide, 0, 0, 0, 0, 0, 0, 0, 0);
	command->_param = copyId;
	command->_excFlags |= 2;
	return command;
}

Command *queueCommand(int queueId, const char *name, const char *interrupt) {
	Command *command = new Command(0, kCmdQueue, queueId, 0, 0, 0, 1, 0, 0, 0);
	command->_args["id"] = name;
	if (interrupt)
		command->_args["interupt"] = interrupt;
	command->_excFlags |= 2;
	return command;
}

void hideAction(Scene *scene, int objectId, int copyId) {
	AniObject *ani;
	do {
		ani = scene->findAniObjectById(objectId, copyId);
		if (ani) {
			ani->stopMovement();
			ani->_flags &= ~4;
		}
		copyId++;
	} while (ani);
}

Command *createMouseCommand(Scene *scene, float x, float y, int objectId) {
	Command *command = new Command(0, kCmdUser, 0, 0, 0, 0, 0, 0, 0, 0);
	command->_messageName = "MOUSE";
	command->_args["type"] = "MOUSE";
	command->_args["key"] = "100";
	command->_args["obj"] = Common::String::format("%d", objectId);
	command->_args["x"] = Common::String::format("%f", x - scene->_x);
	command->_args["y"] = Common::String::format("%f", y - scene->_y);
	command->_args["scroll_x"] = Common::String::format("%f", (float)scene->_x);
	command->_args["scroll_y"] = Common::String::format("%f", (float)scene->_y);
	command->_excFlags |= 2;
	return command;
}

int projectId(const char *name) {
	uint32 id = 0;
	if (!g_ngi->_gameProject->_objectIds.findId(name, id))
		warning("projectId: unknown object '%s'", name);
	return (int)id;
}

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

void setSaving(bool) {
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked while the arcade runs)");
}

void showHint() {
	warnOnce("CHintManager::ShowHint (the hint of the arcade is not shown)");
}

void hideHint() {
	warnOnce("CHintManager::HideHint (the hint of the arcade is not shown)");
}

void setHideHintCondition() {
	warnOnce("CHintManager::SetHideCondition (the hint of the arcade is not shown)");
}

void enableSound(int, bool) {
	warnOnce("CBehaviorController::EnableSound is not ported");
}

void blockActivatingCounter() {
	warnOnce("CAchievementsManager::BlockActivatingCounter is not ported");
}

void addActivatingCounter() {
	warnOnce("CAchievementsManager::AddActivatingCounter is not ported");
}

Interact *findInteractionUnderCursor() {
	warnOnce("CInteractionController::FindInteractionUnderCursor is not ported (D17)");
	return nullptr;
}

void runInteractionWithMouse(const char *, float, float) {
	warnOnce("CFPController::RunInteractionWithMouse is not ported (the tap of FPController::onTap starts the interactions by the object, not by the name)");
}

void setInteractionWeight(const char *, int) {
	warnOnce("CInteractionController::SetVes is not ported: the weights of the interactions are not changed");
}

int interactionCommandNum(const char *) {
	warnOnce("CInteractionController::FindInteraction by name is not ported (the number of the current command of the queue of an interaction)");
	return -1;
}

} // End of namespace NGI
