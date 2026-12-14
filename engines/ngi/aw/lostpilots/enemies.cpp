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

// ---- CShooterEnemy ----

// CShooterEnemy_ctor (46A790)
CShooterEnemy::CShooterEnemy() {
	_categoryBits = 4;
	_collideBits = -7;
}

// CShooterEnemy_vf5 (46A8D0)
int CShooterEnemy::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	if (save)
		return 0;

	_idLeftItem = Serializable_getInt(node, "m_nIdLeftItem");
	_idRightItem = Serializable_getInt(node, "m_nIdRightItem");
	_attackDelayMax = Serializable_getInt(node, "m_nAttackDelay");
	_checkDelay = Serializable_getInt(node, "m_nCheckDelay");

	if (flag) {
		GameVar *point = findSubVar(node, "POINT", "m_ptBullStart");

		// guard: the node may be missing
		if (point) {
			_bullStartX = point->getAttrAsInt("x");
			_bullStartY = point->getAttrAsInt("y");
		}
	}

	_delay = Serializable_getInt(node, "m_nDelay");
	_enemyFlags = Serializable_getInt(node, "m_dwEnemyFlags");

	if (!_enemyFlags)
		_enemyFlags = 5;

	if (!_checkDelay)
		_checkDelay = 500;

	_enemyFlags |= 0x80;

	return _enemyFlags;
}

// CWalkerEnemy_vf6 (469E00)
int CShooterEnemy::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17 && cmd->_messageNum == 103) {
		takeDamage(cmd->_param, 1);

		return 1;
	}

	return 0;
}

// CShooterEnemy_vf8 (46AC00)
int CShooterEnemy::update(int ms) {
	CCharacter::update(ms);

	if (_delay > 0)
		_delay -= ms;

	int result;

	if (_enemyFlags & 0x130) {
		result = _enemyFlags & 0x10;

		if (result) {
			result = hasMovement();

			if (!result) {
				_enemyFlags &= ~0x10;

				if (tryShoot())
					result = startAttack();
				else
					result = startPatrol();
			}
		}

		if (_enemyFlags & 0x20) {
			result = hasMovement();

			if (!result) {
				removeFromProject();

				return 0;
			}
		}
	} else if (_enemyFlags & 8) {
		if (_delay > 0 || hasMovement()) {
			result = hasMovement();

			if (result) {
				result = _delay;

				if (result <= 0) {
					Movement *movement = _ani->currMovement();
					const uint16 id = movement->_id;

					if (id == (uint16)getMoveId(4, 0) || id == (uint16)getMoveId(5, 0)) {
						Command *cmd = movement->_curPhase->getCommand();

						if (cmd && cmd->_cmd == 17 && cmd->_messageNum == 106) {
							fireBullet();
							result = _attackDelayMax;
							_delay = result;
						}
					}
				}
			}
		} else if (tryShoot()) {
			if (_enemyFlags & 1)
				return playMovement(getMoveId(4, 0), 0);

			result = _enemyFlags & 2;

			if (result)
				return playMovement(getMoveId(5, 0), 0);
		} else {
			return startPatrol();
		}
	} else {
		// guard: the target may be missing
		if (_target) {
			const WinPoint pos = CFloatPoint(_curState._pos.x, _curState._pos.y, _curState._pos.z).toIntPoint();

			if (_target->_region.hitTest(pos.x, pos.y)) {
				CGameObject *next = _limitLeft;

				if (_target == _limitLeft)
					next = _limitRight;

				_target = next;
				startWalk();
			}
		}

		result = _delay;

		if (result <= 0) {
			if (tryShoot())
				return startAttack();

			result = _checkDelay;
			_delay += result;
		}
	}

	return result;
}

// CShooterEnemy_vf9 (46B000)
int CShooterEnemy::debugDraw(void *screen, WinPoint *offset) {
	CCharacter::debugDraw(screen, offset);

	WinRect rect = Region_getBoundsRect(this);

	rect.left += offset->x;
	rect.top += offset->y;

	drawText(Common::String::format("nCurHitpoints=%i", _curHitpoints).c_str(), rect.left, rect.top - 10);
	drawText(Common::String::format("nDelay=%i", _delay).c_str(), rect.left, rect.top - 20);

	return 0;
}

// CShooterEnemy_vf13 (46B360)
int CShooterEnemy::postLoad() {
	const int result = CCharacter::postLoad();

	_limitLeft = Scene_getChildById(getCurrentScene(), _idLeftItem);
	_limitRight = Scene_getChildById(getCurrentScene(), _idRightItem);

	// guard: both limit objects must exist
	if (_limitLeft && _limitRight) {
		WinPoint posRight;
		WinPoint posLeft;

		static_cast<CPhysicalObject *>(_limitRight)->getPosition(&posRight);
		static_cast<CPhysicalObject *>(_limitLeft)->getPosition(&posLeft);

		if (posLeft.x > posRight.x)
			SWAP(_limitLeft, _limitRight);
	}

	// guard: the animation may be missing
	Movement *movement = _ani ? _ani->currMovement() : nullptr;

	if (_enemyFlags & 1) {
		if ((_enemyFlags & 4) && !movement)
			startMovement(getMoveId(1, 0));

		_target = _limitLeft;
	} else {
		if ((_enemyFlags & 4) && !movement)
			startMovement(getMoveId(2, 0));

		_target = _limitRight;
	}

	return result;
}

// CShooterEnemy_vf16 (46B340)
int CShooterEnemy::load() {
	if (CAnimatedObject::load())
		return loadBullets();

	return 0;
}

// CShooterEnemy_vf23 (46AE70)
int CShooterEnemy::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	// guard: the target may be missing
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

// CShooterEnemy_vf26 (46AB30)
int CShooterEnemy::takeDamage(int damage, int type) {
	if (_enemyFlags & 0x20)
		return 0;

	_curHitpoints -= damage;
	resetToStatics();
	odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);

	if (_curHitpoints <= 0) {
		_enemyFlags = (_enemyFlags & ~0x2C) | 0x20;

		if (_enemyFlags & 1)
			playMovement(getMoveId(8, 0), 0);
		else if (_enemyFlags & 2)
			playMovement(getMoveId(9, 0), 0);
	} else {
		_enemyFlags = (_enemyFlags & ~0x1C) | 0x10;

		if (_enemyFlags & 1)
			playMovement(getMoveId(6, 0), 0);
		else if (_enemyFlags & 2)
			playMovement(getMoveId(7, 0), 0);
	}

	return 1;
}

// CLoc1Guard_vf31 (405670)
int CShooterEnemy::loadBullets() {
	return 1;
}

// nullsub_2 (403E10)
int CShooterEnemy::fireBullet() {
	return 0;
}

// CShooterEnemy_vf33 (46B470)
int CShooterEnemy::startAttack() {
	_enemyFlags = (_enemyFlags & ~0xC) | 8;
	stop();
	resetToStatics();

	return 0;
}

// CShooterEnemy_vf34 (46B4A0)
int CShooterEnemy::startPatrol() {
	_enemyFlags = (_enemyFlags & ~0xC) | 4;
	startWalk();

	return 0;
}

// CShooterEnemy_startWalk (46B4C0)
void CShooterEnemy::startWalk() {
	if (_target == _limitRight) {
		startMovement(getMoveId(2, 0));
		_enemyFlags = (_enemyFlags & ~3) | 2;
	} else {
		startMovement(getMoveId(1, 0));
		_enemyFlags = (_enemyFlags & ~3) | 1;
	}
}

// CShooterEnemy_turnAround (46B310)
void CShooterEnemy::turnAround() {
	if (_enemyFlags & 1)
		_enemyFlags = (_enemyFlags & ~3) | 2;
	else
		_enemyFlags = (_enemyFlags & ~3) | 1;
}

// CShooterEnemy_tryShoot (46B0C0)
int CShooterEnemy::tryShoot() {
	if (!isInActiveArea())
		return 0;

	CScene *scene = getCurrentScene();
	int pass = 0;
	int direction = (_enemyFlags & 1) ? -1 : 1;
	WinPoint pt;

	for (;;) {
		WinPoint pos;

		getPosition(&pos);
		pt.x = _checkOffsetX + pos.x;
		getPosition(&pos);
		pt.y = _checkOffsetY + pos.y;

		int covered = 0;
		int limit = _attackLimits;
		bool found = false;

		if (limit >= 0) {
			for (;;) {
				pt.x += 50 * direction;

				if (scene->findObjectInCell(pt.x, pt.y, nullptr, this, 2)) {
					found = true;

					break;
				}

				if ((_enemyFlags & 0x80) && covered == limit) {
					const WinRect &view = scene->_scroll;

					if (pt.x >= view.left && pt.x < view.right && pt.y >= view.top && pt.y < view.bottom) {
						getPosition(&pos);

						if (pos.x >= view.left && pos.x < view.right && pos.y >= view.top && pos.y < view.bottom)
							limit += 50;
					}
				}

				covered += 50;

				if (covered > limit)
					break;
			}
		}

		if (found)
			break;

		direction = -direction;

		if (++pass >= 2)
			return 0;
	}

	WinPoint pos;
	int from[2];

	getPosition(&pos);
	from[0] = _checkOffsetX + pos.x;
	getPosition(&pos);
	from[1] = _checkOffsetY + pos.y;

	// Scene_isRayClear (44BDE0): 1 when no object of the category blocks the ray
	const bool hit = Scene_regionOfObjects(scene, from, pt.x, _categoryBits) != 1;

	if (hit && pass == 1)
		turnAround();

	return hit;
}

// ---- CLoc1Guard ----

// CLoc1Guard_ctor (405600)
CLoc1Guard::CLoc1Guard() {
	_bulletLeft._collideBits = -5;
	_bulletRight._collideBits = -5;
}

// CLoc1Guard_vf5 (405710)
int CLoc1Guard::serialize(GameVar *node, int save, int flag) {
	const int result = CShooterEnemy::serialize(node, save, flag);

	if (save || !flag)
		return result;

	GameVar *left = findSubVar(node, Serializable_className("CBullet"), "m_BulletLeft");

	if (left)
		_bulletLeft.serialize(left, 0, flag);

	GameVar *right = findSubVar(node, Serializable_className("CBullet"), "m_BulletRight");

	if (right)
		_bulletRight.serialize(right, 0, flag);

	return result;
}

// CLoc1Guard_vf32 (405880)
int CLoc1Guard::fireBullet() {
	CBullet *bullet = nullptr;

	if (_enemyFlags & 1) {
		_bullStartX = -_bullStartX;
		bullet = new CBullet(_bulletLeft);
	} else if (_enemyFlags & 2) {
		bullet = new CBullet(_bulletRight);
	}

	// guard: the exe needs one of the two facing flags
	if (!bullet)
		return 0;

	WinPoint pos;

	getPosition(&pos);
	bullet->setPosition(pos.x + _bullStartX, pos.y + _bullStartY);
	bullet->getPosition(&pos);
	bullet->_startX = pos.x;
	bullet->_startY = pos.y;
	bullet->getPosition(&pos);
	bullet->_region.setPos(pos.x, pos.y);
	bullet->attachBody(getCurrentScene()->_world);
	Scene_addChild(getCurrentScene(), bullet);

	_bullStartX = ABS(_bullStartX);

	return _bullStartX;
}

// ---- CSearchRect, CSearchRects ----

// CSearchRect_vf5 (46D300)
int CSearchRect::serialize(GameVar *node, int save, int flag) {
	return CFloatRect::serialize(node, save, flag);
}

// CSearchRect_findNearest (46D320)
CGameObject *CSearchRect::findNearest(int mask) {
	Common::Array<CGameObject *> found;
	Common::Array<CGameObject *> candidates;
	const WinRect rect = toRect();

	if (!Scene_findObjectsInRect(getCurrentScene(), rect, found, nullptr, nullptr))
		return nullptr;

	for (uint i = 0; i < found.size(); i++) {
		CGameObject *object = found[i];

		if ((static_cast<CPhysicalObject *>(object)->_categoryBits & 2) && (!mask || (mask & static_cast<CHero *>(object)->_heroFlags)))
			candidates.push_back(object);
	}

	if (candidates.empty())
		return nullptr;

	if (candidates.size() == 1)
		return candidates[0];

	// guard: the owner may be missing
	if (!_owner)
		return candidates[0];

	uint best = 0;
	double bestDistance = 1000.0;

	for (uint i = 0; i < candidates.size(); i++) {
		WinPoint pos;
		WinPoint ownerPos;

		static_cast<CPhysicalObject *>(candidates[i])->getPosition(&pos);
		static_cast<CPhysicalObject *>(_owner)->getPosition(&ownerPos);

		const double distance = dist2d(pos, ownerPos);

		if (distance < bestDistance) {
			bestDistance = distance;
			best = i;
		}
	}

	return candidates[best];
}

// CSearchRects_vf5 (46D620)
int CSearchRects::serialize(GameVar *node, int save, int flag) {
	const int result = CSerializable::serialize(node, save, flag);

	if (flag && !save)
		Serializable_loadArray(node, "m_apRects", _rects, flag);

	return result;
}

// CSearchRects_findNearest (46D9C0)
CGameObject *CSearchRects::findNearest(int mask) {
	CGameObject *best = nullptr;
	double bestDistance = 0.0;

	for (uint i = 0; i < _rects.size(); i++) {
		CGameObject *nearest = static_cast<CSearchRect *>(_rects[i])->findNearest(mask);

		if (nearest) {
			WinPoint ownerPos;
			WinPoint pos;

			// guard: the owner may be missing
			if (_owner)
				static_cast<CPhysicalObject *>(_owner)->getPosition(&ownerPos);
			else
				ownerPos = WinPoint();

			static_cast<CPhysicalObject *>(nearest)->getPosition(&pos);

			const double distance = dist2d(pos, ownerPos);

			if (!best || distance < bestDistance) {
				bestDistance = distance;
				best = nearest;
			}
		}
	}

	return best;
}

// CSearchRects_debugDraw (46D8A0)
void CSearchRects::debugDraw(void *screen, const WinPoint *offset) {
	for (uint i = 0; i < _rects.size(); i++) {
		const CSearchRect *rect = static_cast<CSearchRect *>(_rects[i]);
		const int left = (int)rect->_left + offset->x;
		const int top = (int)rect->_top + offset->y;
		const int right = (int)rect->_right + offset->x;
		const int bottom = (int)rect->_bottom + offset->y;

		vrtLine(11184720, 0xFFFFFFFF, left, top, right, top);
		vrtLine(11184720, 0xFFFFFFFF, right, top, right, bottom);
		vrtLine(11184720, 0xFFFFFFFF, right, bottom, left, bottom);
		vrtLine(11184720, 0xFFFFFFFF, left, bottom, left, top);
	}
}

} // End of namespace Lostpilots

} // End of namespace NGI
