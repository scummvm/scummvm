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
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

// CPump and CPumpEx: the pumps that switch the water pools

namespace NGI {

namespace Lostpilots {

// the message kind of the objects
enum {
	kMsgObject = 17
};

// the message to an object: the target in the low word of the parent, the flags 3
static Command *makeObjectMessage(int messageNum, int target, int param) {
	Command *cmd = new Command(0, kMsgObject, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	cmd->_parentId = (cmd->_parentId & ~0xFFFF) | (target & 0xFFFF);

	if (param)
		cmd->_param = param;

	return cmd;
}

// ---- CPump ----

// CPump_vf5 (476810)
int CPump::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdSwPool", _idSwPool);
	Serializable_int(node, save, "m_bReverse", _reverse);
	Serializable_int(node, save, "m_nIdSndSwitching", _idSndSwitching);
	Serializable_int(node, save, "m_nIdSndCycledOut", _idSndCycledOut);
	Serializable_int(node, save, "m_nIdSndCycledIn", _idSndCycledIn);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aMoveIds", _moveIds, flag);
		else
			Serializable_loadArray(node, "m_aMoveIds", _moveIds, flag);
	}

	Serializable_int(node, save, "m_nCurState", _curStateId);

	_collideBits = -7;

	if (save != 1 && _reverse != 0 && _curStateId == 0)
		_curStateId = 3;

	return _curStateId;
}

// CPump_vf6 (476C70)
int CPump::handleMessage(Command *msg, int parId) {
	if (msg->_cmd == kMsgObject) {
		if (msg->_messageNum == 103) {
			activate(0);

			return 1;
		}

		if (msg->_messageNum == 107) {
			onPush(msg->_param);

			return 1;
		}
	}

	return 0;
}

// CPump_vf21 (476CB0)
int CPump::activate(int invId) {
	makeObjectMessage(100, _idSwPool, 0)->postMessage();
	stepState();

	return 1;
}

// CPump_vf8 (476D50)
int CPump::update(int ms) {
	if (_curStateId != 0) {
		if (_curStateId == 2 && !hasMovement())
			startMovement(getMoveId(5, 0));
	} else if (!hasMovement()) {
		startMovement(getMoveId(4, 0));
	}

	return CPhysicalObject::update(ms);
}

// CPump_getMoveId (476DA0)
int CPump::getMoveId(int role, int reverse) {
	if (reverse != 1) {
		for (uint i = 0; i < _moveIds.size(); i++) {
			CMovementId *movement = static_cast<CMovementId *>(_moveIds[i]);

			if (movement->_idName == role)
				return CMovementId_getId(movement);
		}

		return 0;
	}

	for (uint i = 0; i < _moveIds.size(); i++) {
		CMovementId *movement = static_cast<CMovementId *>(_moveIds[i]);

		if (CMovementId_getId(movement) == role)
			return movement->_idName;
	}

	return 0;
}

// CPump_vf29 (476E30)
int CPump::onPush(int flags) {
	if ((flags & 1) == 0 && (flags & 2) == 0)
		return 0;

	if (_curStateId != 0 && _curStateId != 2)
		return 0;

	stepState();

	return 1;
}

// CPump_nextState (476E70)
int CPump::nextState() {
	int state;

	if (_reverse != 0) {
		state = _curStateId - 1;

		if (state < 0)
			return 3;
	} else {
		state = _curStateId + 1;

		if (state > 3)
			return 0;
	}

	return state;
}

// CPump_stepState (476EA0)
void CPump::stepState() {
	runQueue();
	startSound(_idSndSwitching, 0);

	if (_curStateId == 1)
		startSound(_idSndCycledIn, 1);
	else if (_curStateId == 3)
		startSound(_idSndCycledOut, 1);

	_curStateId = nextState();
	resetToStatics();
	playMovement(getMoveId(_curStateId, 0), 0);
}

// CPump_vf13 (476F20)
int CPump::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	runQueue();

	if (_curStateId != 0) {
		if (_curStateId == 2)
			startSound(_idSndCycledOut, 1);
	} else {
		startSound(_idSndCycledIn, 1);
	}

	return 1;
}

// ---- CPumpEx ----

// CPumpEx_vf5 (4770F0)
int CPumpEx::serialize(GameVar *node, int save, int flag) {
	CPump::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdSwPool2", _idSwPool2);

	if (save) {
		Serializable_saveIntArray(node, "m_anIdEffectedPumps", _idEffectedPumps);

		return 0;
	}

	// guard: the original reads the child list of a missing node
	GameVar *ids = findSubVar(node, "INTARRAY", "m_anIdEffectedPumps");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_idEffectedPumps.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CPumpEx_vf13 (4773B0)
int CPumpEx::postLoad() {
	if (!CPump::postLoad())
		return 0;

	for (uint i = 0; i < _idEffectedPumps.size(); i++)
		_effectedPumps.push_back(Scene_getChildById(getCurrentScene(), _idEffectedPumps[i]));

	return 1;
}

// CPumpEx_stepEffected (477720): the pump is switched from outside
static int stepEffected(CPumpEx *pump) {
	if (pump->_curStateId != 0 && pump->_curStateId != 2)
		return 0;

	Command *first = makeObjectMessage(107, pump->_idSwPool, 16);
	Command *second = makeObjectMessage(107, pump->_idSwPool2, 16);

	first->postMessage();
	second->postMessage();
	pump->stepState();

	return 1;
}

// CPumpEx_vf21 (4775A0)
int CPumpEx::activate(int invId) {
	for (uint i = 0; i < _effectedPumps.size(); i++) {
		// guard: the original steps the pump without a test
		if (_effectedPumps[i])
			stepEffected(static_cast<CPumpEx *>(_effectedPumps[i]));
	}

	int first;
	int second;

	switch (_curStateId) {
	case 0:
	case 2:
		first = 16;
		second = 16;
		break;

	case 1:
		first = 8;
		second = 4;
		break;

	case 3:
		first = 4;
		second = 8;
		break;

	default:
		return 0;
	}

	Command *poolMessage = makeObjectMessage(107, _idSwPool, first);
	Command *pool2Message = makeObjectMessage(107, _idSwPool2, second);

	poolMessage->postMessage();
	pool2Message->postMessage();
	stepState();

	return 1;
}

// CPumpEx_vf29 (477840)
int CPumpEx::onPush(int flags) {
	if (!CPump::onPush(flags))
		return 0;

	Command *poolMessage = makeObjectMessage(107, _idSwPool, 16);
	Command *pool2Message = makeObjectMessage(107, _idSwPool2, 16);

	poolMessage->postMessage();
	pool2Message->postMessage();

	return 1;
}

} // End of namespace Lostpilots

} // End of namespace NGI
