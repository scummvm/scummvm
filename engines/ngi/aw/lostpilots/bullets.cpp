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

namespace NGI {

namespace Lostpilots {

// CBullet_ctor (470070)
CBullet::CBullet() {
	_categoryBits = 128;
	_collideBits = -1;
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
	}

	Serializable_int(node, save, "m_nAttackHitpoints", _attackHitpoints);
	Serializable_int(node, save, "m_nIdExplodeSnd", _idExplodeSnd);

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
		// GameObject_removeFromProject (4545A0)
		Scene_removeChild(getCurrentScene(), this);
		return 0;
	}

	return 1;
}

// CBullet_vf23 (4705D0)
int CBullet::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	if (_state == 0) {
		// the static FloatPoint dbl_516AF8, its z stays 0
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

	return solid;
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

// CBullet_explode (470790)
void CBullet::explode(CGameObject *other) {
	if (other) {
		Command cmd;
		int pos[2];

		getPosition(pos);
		cmd._cmd = 17;
		cmd._messageNum = 103;
		cmd._x = pos[0];
		cmd._y = _bulletSpeedY > 0 ? CVisibleObject_getRect(this).bottom : CVisibleObject_getRect(this).top;
		cmd._sceneClickX = _bulletSpeedX;
		cmd._sceneClickY = _bulletSpeedY;
		cmd._invId = 1;
		cmd._param = _id;
		cmd._auxParam = _attackHitpoints;
		other->handleMessage(&cmd, 0);
	}

	_state = 1;
	odeBodyAddForce(_body, 0.0, 0.0, 0.0);
	odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
	resetToStatics();
	playMovement(_idMoveExplode, 0);

	if (_idExplodeSnd)
		startSound(_idExplodeSnd, 0);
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

	_field4 = src->_field4;
	_flags = src->_flags;
	_id = src->_id;
	_name = src->_name;
	_field264 = src->_field264;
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
