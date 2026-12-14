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
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// ---- stand-in of the scene function (until CScene is ported) ----

// Scene_findPhysObjectInRect (44D8A0)
CGameObject *Scene_findPhysObjectInRect(CScene *scene, int left, int top, int right, int bottom, CGameObject *except, int type, int a7, int a8) {
	warning("STUB/untested: Scene_findPhysObjectInRect (44D8A0)");

	return nullptr;
}

// ---- CWalkerEnemy ----

// CWalkerEnemy_ctor (469C20)
CWalkerEnemy::CWalkerEnemy() {
	_categoryBits = 4;
	_collideBits = -7;
}

// CWalkerEnemy_vf5 (469CA0)
int CWalkerEnemy::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	if (save)
		return 0;

	_idItem1 = Serializable_getInt(node, "m_nIdItem1");
	_idItem2 = Serializable_getInt(node, "m_nIdItem2");
	_attackDelayMax = Serializable_getInt(node, "m_nAttackDelay");
	_delay = Serializable_getInt(node, "m_nDelay");
	_enemyFlags = Serializable_getInt(node, "m_dwEnemyFlags");

	if (!_enemyFlags)
		_enemyFlags = 5;

	return _enemyFlags;
}

// CWalkerEnemy_vf6 (469E00)
int CWalkerEnemy::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17 && cmd->_messageNum == 103) {
		takeDamage(cmd->_param, 1);

		return 1;
	}

	return 0;
}

// CWalkerEnemy_vf8 (469E30)
int CWalkerEnemy::update(int ms) {
	CCharacter::update(ms);

	if (_attackDelayMax > _delay)
		_delay += ms;

	if (_enemyFlags & 4) {
		if (_target) {
			const WinPoint pos = CFloatPoint(_curState._pos.x, _curState._pos.y, _curState._pos.z).toIntPoint();

			if (_target->_region.hitTest(pos.x, pos.y)) {
				if (_target == _limit1) {
					startMovement(getMoveId(2, 0));
					_target = _limit2;
					_enemyFlags = (_enemyFlags & ~1) | 2;
				} else {
					startMovement(getMoveId(1, 0));
					_target = _limit1;
					_enemyFlags = (_enemyFlags & ~2) | 1;
				}
			}
		}

		if (isObstacleAhead()) {
			if (!(_enemyFlags & 8) && _attackDelayMax <= _delay) {
				_enemyFlags = (_enemyFlags & ~0xC) | 8;
				setForce(LPPoint());
				odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
				resetToStatics();
			}
		}
	} else if (_enemyFlags & 8) {
		if (_attackDelayMax <= _delay) {
			if (_enemyFlags & 1) {
				_delay = 0;
				playMovement(getMoveId(4, 0), 0);
			} else if (_enemyFlags & 2) {
				_delay = 0;
				playMovement(getMoveId(5, 0), 0);
			}
		}

		if (hasMovement()) {
			if (!(_enemyFlags & 0x40)) {
				Movement *movement = _ani->currMovement();
				const uint16 id = movement->_id;

				if (id == (uint16)getMoveId(4, 0) || id == (uint16)getMoveId(5, 0)) {
					Command *cmd = movement->_curPhase->getCommand();

					if (cmd && cmd->_cmd == 17 && cmd->_messageNum == 106) {
						_enemyFlags |= 0x40;
						findTargetInFront();
					}
				}
			}
		}

		if (!hasMovement()) {
			_enemyFlags &= ~0x40;

			if (!isObstacleAhead()) {
				_enemyFlags = (_enemyFlags & ~8) | 4;

				if (_enemyFlags & 1)
					startMovement(getMoveId(1, 0));
				else if (_enemyFlags & 2)
					startMovement(getMoveId(2, 0));
			}
		}
	}

	const int result = _enemyFlags & 0x20;

	if (result && !hasMovement())
		removeFromProject();

	return result;
}

// CWalkerEnemy_vf9 (46A3D0)
int CWalkerEnemy::debugDraw(void *screen, WinPoint *offset) {
	WinRect rect = Region_getBoundsRect(this);
	const WinPoint topLeft = Region_getTopLeft(this);

	rect.top += offset->y;
	rect.bottom += offset->y;

	int x = offset->x + topLeft.x;

	if (_enemyFlags & 1)
		x -= _attackLimits;
	else if (_enemyFlags & 2)
		x += _attackLimits;

	vrtLine(16711680, 0xFFFFFFFF, x, rect.top, x, rect.bottom);

	return CPhysicalObject::debugDraw(screen, offset);
}

// CWalkerEnemy_vf13 (46A2E0)
int CWalkerEnemy::postLoad() {
	_limit1 = Scene_getChildById(getCurrentScene(), _idItem1);
	_limit2 = Scene_getChildById(getCurrentScene(), _idItem2);

	// guard: both limit objects must exist
	if (_limit1 && _limit2) {
		WinPoint pos1;
		WinPoint pos2;

		static_cast<CPhysicalObject *>(_limit2)->getPosition(&pos2);
		static_cast<CPhysicalObject *>(_limit1)->getPosition(&pos1);

		if (pos1.x > pos2.x)
			SWAP(_limit1, _limit2);
	}

	CCharacter::postLoad();

	// guard: the animation may be missing
	Movement *movement = _ani ? _ani->currMovement() : nullptr;

	if (_enemyFlags & 1) {
		if (!movement)
			startMovement(getMoveId(1, 0));

		_target = _limit1;
	} else {
		if (!movement)
			startMovement(getMoveId(2, 0));

		_target = _limit2;
	}

	return 1;
}

// CWalkerEnemy_vf23 (46A150)
int CWalkerEnemy::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	if ((_enemyFlags & 4) && _target) {
		CFloatPoint direction = _target->_region.getOrigin().sub(CFloatPoint(_curState._pos.x, _curState._pos.y, _curState._pos.z));

		direction.normalize();
		direction.scaleSelf((double)_goForce);

		const double *vel = odeBodyGetLinearVel(_body);
		CFloatPoint force = direction.sub(CFloatPoint(vel[0], vel[1], vel[2]));

		force.scaleSelf(100.0);
		odeBodyAddForce(_body, force._x, 0.0, 0.0);
	}

	return 0;
}

// CWalkerEnemy_vf26 (46A560)
int CWalkerEnemy::takeDamage(int damage, int type) {
	if (_enemyFlags & 0x20)
		return 0;

	_curHitpoints -= damage;
	_delay = 1;
	resetToStatics();

	if (_curHitpoints <= 0) {
		_enemyFlags = (_enemyFlags & ~0x2C) | 0x20;

		if (_enemyFlags & 1)
			playMovement(getMoveId(8, 0), 0);
		else if (_enemyFlags & 2)
			playMovement(getMoveId(9, 0), 0);
	} else if (_enemyFlags & 1) {
		playMovement(getMoveId(6, 0), 0);
	} else if (_enemyFlags & 2) {
		playMovement(getMoveId(7, 0), 0);
	}

	return 1;
}

// CWalkerEnemy_isObstacleAhead (46A490)
bool CWalkerEnemy::isObstacleAhead() {
	WinPoint pos;

	getPosition(&pos);

	const int y = _checkOffsetY + pos.y;
	int x;

	if (_enemyFlags & 1)
		x = pos.x - _checkOffsetX - _attackLimits;
	else
		x = _attackLimits + _checkOffsetX + pos.x;

	return getCurrentScene()->findObjectInCell(x, y, nullptr, this, 2) != nullptr;
}

// CWalkerEnemy_findTargetInFront (46A620)
CGameObject *CWalkerEnemy::findTargetInFront() {
	WinRect rect;
	WinPoint pos;
	int left;
	int top;
	int right;
	int bottom;

	if (_enemyFlags & 1) {
		getRect(&rect);
		bottom = rect.bottom;
		getPosition(&pos);
		right = pos.x;
		top = rect.top;
		left = rect.left - _attackLimits;
	} else if (_enemyFlags & 2) {
		getRect(&rect);
		bottom = rect.bottom;
		right = _attackLimits + rect.right;
		top = rect.top;
		getPosition(&pos);
		left = pos.x;
	} else {
		// the exe passes uninitialised stack here; guard
		return nullptr;
	}

	return Scene_findPhysObjectInRect(getCurrentScene(), left, top, right, bottom, this, _attackHitpoints, 1, -1);
}

} // End of namespace Lostpilots

} // End of namespace NGI
