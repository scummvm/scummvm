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
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/framework.h"

namespace NGI {

namespace Lostpilots {

// CBullet_ctor (470070)
CBullet::CBullet() {
	_categoryBits = 128;
	_collideBits = -1;
}

// CBullet_copyCtor (47F510): the movements of the source are not copied
CBullet::CBullet(const CBullet &src) : CPhysicalObject(src), _bulletSpeedX(src._bulletSpeedX), _bulletSpeedY(src._bulletSpeedY),
		_startX(src._startX), _startY(src._startY), _state(src._state), _idMoveFly(src._idMoveFly),
		_idMoveExplode(src._idMoveExplode), _attackHitpoints(src._attackHitpoints), _idExplodeSnd(src._idExplodeSnd),
		_startOfsX(src._startOfsX), _startOfsY(src._startOfsY) {
}

// CBullet_dtor (47F5E0)
CBullet::~CBullet() {
	for (uint i = 0; i < _moveIds.size(); i++)
		delete _moveIds[i];
}

// CBullet_setSpeed (47F6A0)
void CBullet::setSpeed(int x, int y) {
	_bulletSpeedX = x;
	_bulletSpeedY = y;
}

// CBullet_getState (480240)
int CBullet::getState() const {
	return _state;
}

// CBullet_findMoveId (4802D0)
int CBullet::findMoveId(int key) const {
	for (uint i = 0; i < _moveIds.size(); i++) {
		const CMovementId *movement = static_cast<const CMovementId *>(_moveIds[i]);

		if (movement->_idName == key)
			return movement->_id;
	}

	return 0;
}

// CBullet_vf5 (470300)
int CBullet::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveFly", _idMoveFly);
	Serializable_int(node, save, "m_nIdMoveExplode", _idMoveExplode);

	if (flag) {
		if (save) {
			Serializable_savePoint(node, "m_ptSpeed", _bulletSpeedX, _bulletSpeedY);
		} else {
			GameVar *speed = findSubVar(node, "Point", "m_ptSpeed");

			_bulletSpeedX = speed ? speed->getAttrAsInt("x") : 0;
			_bulletSpeedY = speed ? speed->getAttrAsInt("y") : 0;
		}

		if (g_ngi->_gameVersion >= 200605) {
			if (save) {
				Serializable_savePoint(node, "m_ptStartOfs", _startOfsX, _startOfsY);
			} else {
				GameVar *offset = findSubVar(node, "Point", "m_ptStartOfs");

				if (offset) {
					_startOfsX = offset->getAttrAsInt("x");
					_startOfsY = offset->getAttrAsInt("y");
				}
			}
		}
	}

	Serializable_int(node, save, "m_nAttackHitpoints", _attackHitpoints);
	Serializable_int(node, save, "m_nIdExplodeSnd", _idExplodeSnd);

	if (flag && g_ngi->_gameVersion >= 200605) {
		if (save) {
			GameVar *array;

			Serializable_saveArrayBegin(array, "m_aMoveIds");

			for (uint i = 0; i < _moveIds.size(); i++)
				Serializable_saveArrayItem(array, _moveIds[i], save, flag);

			Popovich::GameVar_addSubVar(node, array);
		} else {
			Serializable_loadArray(node, "m_aMoveIds", _moveIds, flag);
		}
	}

	if (flag && !save) {
		int pos[2];

		getPosition(pos);
		_startX = pos[0];
		_startY = pos[1];
	}

	return _idExplodeSnd;
}

// CBullet_vf18 (4704E0)
int CBullet::draw(void *screen, const WinPoint *offset) {
	return CPhysicalObject::draw(screen, offset);
}

// CBullet_vf9 (470500)
int CBullet::debugDraw(void *screen, WinPoint *offset) {
	return CPhysicalObject::debugDraw(screen, offset);
}

// CBullet_vf22 (470520)
int CBullet::attachBody(PhysWorld *world) {
	if (!CPhysicalObject::attachBody(world))
		return 0;

	odeBodySetGravityMode(_body, 0);
	_gravityOff = 1;

	return 1;
}

// CBullet_vf8 (470560)
int CBullet::update(int ms) {
	CPhysicalObject::update(ms);

	if (_state == 0) {
		if (isOutOfRange() == 0) {
			if (!hasMovement())
				return startMovement(_idMoveFly);

			return 1;
		}

		if (_state == 0) {
			explode(nullptr);
			return 0;
		}
	}

	if (!hasMovement()) {
		// GameObject_removeFromProject (4545A0), vladimir 45DEB0: also stops the queue sounds
		if (g_ngi->_gameVersion >= 200605) {
			removeFromProject();
		} else {
			Scene_removeChild(getCurrentScene(), this);
		}

		return 0;
	}

	return 1;
}

// CBullet_vf23 (4705D0)
int CBullet::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	if (_state == 0) {
		// the static FloatPoint of CBullet_vf23 (516AF8): the steering force, its z stays 0
		CFloatPoint force;

		force._x = (double)_bulletSpeedX * (1.0 / 70.0) - odeBodyGetLinearVel(_body)[0];
		force._y = (double)_bulletSpeedY * (1.0 / 70.0) - odeBodyGetLinearVel(_body)[1];
		force.scaleSelf(100.0);
		odeBodyAddForce(_body, force._x, force._y, force._z);
	}

	return 0;
}

// CBullet_vf24 (4706D0)
int CBullet::onContact(CCollision *info) {
	const int solid = CGameObject_getFlags(info->_other) & 1;

	if (solid && _state != 1)
		explode(info->_other);

	// CBullet_onContact (480160): the joints to the other body are dropped, its count is the result
	if (g_ngi->_gameVersion >= 200605 && solid)
		return dropJointsTo(static_cast<CPhysicalObject *>(info->_other)->_body);

	return solid;
}

// MassiveBullet_dropJointsTo (483570), 45E150: the joints of the body that touch the other body
int CBullet::dropJointsTo(PhysBody *other) {
	int i = 0;

	while (i < odeBodyGetNumJoints(_body)) {
		PhysJoint *joint = odeBodyGetJoint(_body, i);

		if (odeJointGetBody(joint, 0) == other || odeJointGetBody(joint, 1) == other) {
			odeJointAttach(joint, nullptr, nullptr);
			i--;
		}

		i++;
	}

	return odeBodyGetNumJoints(_body);
}

// CBullet_vf7 (480420)
int CBullet::handleMessage(Command *cmd, int parId) {
	if (g_ngi->_gameVersion < 200605)
		return CPhysicalObject::handleMessage(cmd, parId);

	if (cmd->_cmd != 17 || cmd->_messageNum != 103)
		return 0;

	removeFromProject();

	return 1;
}

// CBullet_vf30 (470700)
int CBullet::isOutOfRange() {
	const WinPoint size = getProject()->getScreenSize();
	int pos[2];

	getPosition(pos);

	if (size.x < ABS(_startX - pos[0]))
		return 1;

	return size.y >= ABS(_startY - pos[1]) ? 0 : 1;
}

// CBullet_sendHit (480310): the message 17 / 103 of the hit
int CBullet::sendHit(CGameObject *other) {
	if (!other)
		return 0;

	int pos[2];

	getPosition(pos);

	const int y = _bulletSpeedY > 0 ? CVisibleObject_getRect(this).bottom : CVisibleObject_getRect(this).top;

	return Vladimir::postHit(other, _attackHitpoints, 1, _id, pos[0], y, _bulletSpeedX, _bulletSpeedY);
}

// CBullet_explode (470790), 480250
int CBullet::explode(CGameObject *other) {
	sendHit(other);

	_state = 1;
	odeBodyAddForce(_body, 0.0, 0.0, 0.0);
	odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
	resetToStatics();
	playMovement(_idMoveExplode, 0);

	if (_idExplodeSnd)
		return startSound(_idExplodeSnd, 0);

	return _idExplodeSnd;
}

// CShefBullet_vf30 (4028E0)
int CShefBullet::isOutOfRange() {
	int pos[2];

	getPosition(pos);

	WinPoint start;

	start.x = _startX;
	start.y = _startY;

	WinPoint cur;

	cur.x = pos[0];
	cur.y = pos[1];

	if (dist2d(start, cur) < 300.0)
		return 0;

	const WinRect &view = getCurrentScene()->_scroll;
	const bool startIn = _startX >= view.left && _startX < view.right && _startY >= view.top && _startY < view.bottom;

	if (startIn) {
		if (pos[0] >= view.left && pos[0] < view.right && pos[1] >= view.top && pos[1] < view.bottom)
			return 0;
	}

	return 1;
}

// CBullet_vf29 (470190): the whole state of another bullet, for the clones of the shooters
int CBullet::assign(void *srcPtr) {
	const CBullet *src = static_cast<const CBullet *>(srcPtr);

	if (g_ngi->_gameVersion >= 200605) {
		// CBullet_assign (47F6C0): the animation is not shared, the movements are copied
		_unusedType = src->_unusedType;
		_flags = src->_flags;
		_id = src->_id;
		_name = src->_name;
		_unusedId = src->_unusedId;
		_region.setOrigin(src->_region.getOrigin());
		_region._data = src->_region._data;
		_region.updateBounds();
		_idVis = src->_idVis;
		_idCycledSnd = src->_idCycledSnd;
		_ani = nullptr;
		_curState.assign(src->_curState);
		_categoryBits = src->_categoryBits;
		_collideBits = src->_collideBits;
		_body = src->_body;
		_geom = src->_geom;
		_plane = src->_plane;
		_state = src->_state;
		_idMoveExplode = src->_idMoveExplode;
		_idMoveFly = src->_idMoveFly;
		_bulletSpeedX = src->_bulletSpeedX;
		_bulletSpeedY = src->_bulletSpeedY;
		_startX = src->_startX;
		_startY = src->_startY;
		_startOfsX = src->_startOfsX;
		_startOfsY = src->_startOfsY;
		_attackHitpoints = src->_attackHitpoints;
		_idExplodeSnd = src->_idExplodeSnd;

		// the original only empties the array of the old movements
		_moveIds.clear();

		for (uint i = 0; i < src->_moveIds.size(); i++) {
			const CMovementId *from = static_cast<const CMovementId *>(src->_moveIds[i]);
			CMovementId *movement = new CMovementId(*from);

			movement->_id = from->_id;
			movement->_idName = from->_idName;
			_moveIds.push_back(movement);
		}

		return src->_moveIds.size();
	}

	_unusedType = src->_unusedType;
	_flags = src->_flags;
	_id = src->_id;
	_name = src->_name;
	_unusedId = src->_unusedId;
	_region.setOrigin(src->_region.getOrigin());
	_region._data = src->_region._data;
	_region.updateBounds();
	_idVis = src->_idVis;
	_ani = src->_ani;
	_curState = src->_curState;
	_categoryBits = src->_categoryBits;
	_collideBits = src->_collideBits;
	_body = src->_body;
	_geom = src->_geom;
	_plane = src->_plane;
	_state = src->_state;
	_idMoveExplode = src->_idMoveExplode;
	_idMoveFly = src->_idMoveFly;
	_bulletSpeedX = src->_bulletSpeedX;
	_bulletSpeedY = src->_bulletSpeedY;
	_startX = src->_startX;
	_startY = src->_startY;
	_attackHitpoints = src->_attackHitpoints;
	_idExplodeSnd = src->_idExplodeSnd;

	return _idExplodeSnd;
}

} // End of namespace Lostpilots

} // End of namespace NGI
