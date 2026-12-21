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
#include "ngi/messages.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

static Common::Array<SceneObject *> *g_sceneObjects = nullptr;

Common::Array<SceneObject *> &sceneObjects() {
	if (!g_sceneObjects)
		g_sceneObjects = new Common::Array<SceneObject *>();

	return *g_sceneObjects;
}

void sceneObjects_destroy() {
	delete g_sceneObjects;
	g_sceneObjects = nullptr;
}

enum {
	MSG_LBUTTONDOWN = 29,
	MSG_LBUTTONUP = 30,
	MSG_UPDATE = 33,
	MSG_RBUTTONDOWN = 38,
	MSG_RBUTTONUP = 108,
	MSG_DEPTHSORT_ON = 1188,
	MSG_DEPTHSORT_OFF = 1189
};

// sceneObject_initDefault (4184B0)
bool SceneObject::init(Scene *scene) {
	return true;
}

// sceneObject_handleMessage (407A60)
bool SceneObject::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_LBUTTONDOWN:
		onLeftDown();
		return true;
	case MSG_LBUTTONUP:
		onLeftUp();
		return true;
	case MSG_UPDATE:
		update(cmd->_param);
		return true;
	case MSG_RBUTTONDOWN:
		onRightDown();
		return true;
	case MSG_RBUTTONUP:
		onRightUp();
		return true;
	default:
		return false;
	}
}

// sceneObject_unregister (407B40)
void SceneObject::release(bool deleteObject) {
	for (uint i = 0; i < sceneObjects().size(); i++) {
		if (sceneObjects()[i] == this) {
			sceneObjects().remove_at(i);
			break;
		}
	}

	if (deleteObject)
		delete this;
}

// sceneObjects_clear (404230)
void sceneObjects_clear() {
	while (sceneObjects().size() > 0) {
		SceneObject *object = sceneObjects()[0];

		delete object;
		sceneObjects().remove_at(0);
	}
}

// sceneObjects_render (40B560)
void sceneObjects_render() {
	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->render();
}

// sceneObject_removeAndDelete (41D1A0)
void sceneObject_removeAndDelete(SceneObject *object) {
	for (uint i = 0; i < sceneObjects().size(); i++) {
		if (sceneObjects()[i] == object) {
			sceneObjects().remove_at(i);
			delete object;
			return;
		}
	}
}

// depthList_handleMessage (4081B0): calls the base handler 407A60, not the virtual one
bool sceneObject_handleMessage2(SceneObject *object, int *depthSort, Command *cmd) {
	if (object->SceneObject::handleMessage(cmd))
		return true;

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == MSG_DEPTHSORT_ON) {
		*depthSort = 1;
		return true;
	}

	if (cmd->_messageNum != MSG_DEPTHSORT_OFF)
		return false;

	*depthSort = 0;
	return true;
}

// sceneHandler_forwardOnly (4153D0)
int sceneHandler_forwardOnly(Command *cmd) {
	if (cmd->_cmd == kCmdMessage) {
		for (uint i = 0; i < sceneObjects().size(); i++)
			sceneObjects()[i]->handleMessage(cmd);
	}

	return 0;
}

// sceneCursorCallback_default (412910)
int sceneCursorCallback_default(int *cursor, int objectId, CObject *arg3) {
	*cursor = 0;

	return 0;
}

} // End of namespace Dobrynya

} // End of namespace NGI
