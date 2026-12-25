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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/ui.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

// ---- CZController ----

// CZController_serialize (4A0870)
int CZController::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	if (save) {
		Serializable_saveIntArray(node, "m_aIdBasicObjs", _idBasicObjs);

		return 0;
	}

	GameVar *ids = findSubVar(node, "INTARRAY", "m_aIdBasicObjs");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_idBasicObjs.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CZController_postLoad (4A0B20)
int CZController::postLoad() {
	_scene = getCurrentScene();

	for (uint i = 0; i < _idBasicObjs.size(); i++)
		_objects.push_back(Scene_getChildById(_scene, _idBasicObjs[i]));

	return 1;
}

// CZController_update (4A0D10)
int CZController::update(int dt) {
	// guard: the original reads the scene without a test
	if (!_scene)
		return 0;

	for (uint i = 0; i < _scene->_physObjects.size(); i++) {
		CGameObject *object = _scene->_physObjects[i];

		for (uint j = 0; j < _objects.size(); j++) {
			CGameObject *basic = _objects[j];

			// guard: an id that postLoad did not find
			if (!basic)
				continue;

			if (CVladimirScene_getLayer(_scene, object) >= CVladimirScene_getLayer(_scene, basic)) {
				if (object->_region.getZ() > basic->_region.getZ())
					continue;

				object->_region.setZ(basic->_region.getZ() + 5);
			} else {
				if (object->_region.getZ() < basic->_region.getZ())
					continue;

				object->_region.setZ(basic->_region.getZ() - 5);
			}
		}
	}

	return 0;
}

// ---- CSheduledCommand ----

// CSheduledCommand_serialize (49EE80)
int CSheduledCommand::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (flag) {
		if (save) {
			saveEvent(node, "m_Command", &_command);
		} else {
			GameVar *eventNode = findSubVar(node, "EXCOMMAND", "m_Command");

			if (eventNode)
				ExCommand_initFromXml(&_command, eventNode);
		}
	}

	Serializable_int(node, save, "m_nStateToSend", _stateToSend);

	return _stateToSend;
}

// CSheduledCommand_post (49EF50)
void CSheduledCommand::post() {
	_command._excFlags &= ~2;
	_command.postMessage();
}

} // End of namespace Vladimir

} // End of namespace NGI
