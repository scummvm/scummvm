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

// ---- CWalkerEnemy ----

// CWalkerEnemy_ctor (469C20)
CWalkerEnemy::CWalkerEnemy() {
	_categoryBits = 4;
	_collideBits = -7;
}

// CWalkerEnemy_vf5 (469CA0)
int CWalkerEnemy::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdItem1", _idItem1);
	Serializable_int(node, save, "m_nIdItem2", _idItem2);
	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);
	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);

	if (!_enemyFlags)
		_enemyFlags = 5;

	return _enemyFlags;
}

// CWalkerEnemy_vf6 (469E00)
int CWalkerEnemy::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17 && cmd->_messageNum == 103) {
		takeDamage(cmd->_auxParam, 1);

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

	WinRect area;

	area.left = left;
	area.top = top;
	area.right = right;
	area.bottom = bottom;

	return getCurrentScene()->findPhysObjectInRect(area, this, _attackHitpoints, 1, -1);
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

	Serializable_int(node, save, "m_nIdLeftItem", _idLeftItem);
	Serializable_int(node, save, "m_nIdRightItem", _idRightItem);
	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);
	Serializable_int(node, save, "m_nCheckDelay", _checkDelay);

	if (flag) {
		if (save) {
			Serializable_savePoint(node, "m_ptBullStart", _bullStartX, _bullStartY);
		} else {
			GameVar *point = findSubVar(node, "POINT", "m_ptBullStart");

			// guard: the node may be missing
			if (point) {
				_bullStartX = point->getAttrAsInt("x");
				_bullStartY = point->getAttrAsInt("y");
			}
		}
	}

	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);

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
		takeDamage(cmd->_auxParam, 1);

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
	const int clear = scene->regionOfObjects(from, pt.x, _categoryBits);

	if (clear && pass == 1)
		turnAround();

	return clear;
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

	if (!flag)
		return result;

	if (save) {
		Serializable_saveMember(node, "m_BulletLeft", &_bulletLeft, flag);
		Serializable_saveMember(node, "m_BulletRight", &_bulletRight, flag);

		return result;
	}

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

	if (!getCurrentScene()->findObjectsInRect(rect, &found, nullptr, nullptr))
		return nullptr;

	for (uint i = 0; i < found.size(); i++) {
		CGameObject *object = found[i];

		if ((static_cast<CPhysicalObject *>(object)->_categoryBits & 2) && (!mask || (mask & static_cast<CHeroBase *>(object)->_heroFlags)))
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

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_apRects", _rects, flag);
		else
			Serializable_loadArray(node, "m_apRects", _rects, flag);
	}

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

// ---- CChasingEnemy ----

// the flags of _enemyFlags that CChasingEnemy_vf9 prints (50F5F8) and their names (4634F0)
static const int kEnemyFlagValues[8] = { 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x40000000 };
static const char *const kEnemyFlagNames[8] = {
	"ENEMY_LEFT", "ENEMY_RIGHT", "ENEMY_WALKS", "ENEMY_ATTACKS", "ENEMY_LOOSES", "ENEMY_DIES", "ENEMY_DONTBEAT", "ENEMY_CHASING"
};

// CChasingEnemy_ctor (46B5A0)
CChasingEnemy::CChasingEnemy() {
	_categoryBits = 4;
	_collideBits = -7;
}

// CChasingEnemy_vf5 (46BA60)
int CChasingEnemy::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);
	Serializable_int(node, save, "m_nCheckDelay", _checkDelay);

	if (flag && save) {
		Serializable_saveArray(node, "m_aPathItems", _pathItems, flag);
		Serializable_saveMember(node, "m_SearchRects", &_searchRects, flag);
	} else if (flag) {
		Serializable_loadArray(node, "m_aPathItems", _pathItems, flag);

		GameVar *rects = findSubVar(node, Serializable_className("CSearchRects"), "m_SearchRects");

		if (rects)
			_searchRects.serialize(rects, 0, flag);
	}

	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);
	Serializable_int(node, save, "m_nScanLimits", _scanLimits);

	if (!_enemyFlags)
		setDefaults();

	if (!_scanLimits)
		_scanLimits = 400;

	if (!_checkDelay)
		_checkDelay = 500;

	return _checkDelay;
}

// CChasingEnemy_vf6 (46CA70)
int CChasingEnemy::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != 17)
		return 0;

	if (cmd->_messageNum != 100) {
		if (cmd->_messageNum == 103) {
			takeDamage(cmd->_auxParam, cmd->_invId);

			return 1;
		}

		if (cmd->_messageNum != 105)
			return 0;
	}

	activate(0);

	return 1;
}

// CChasingEnemy_vf8 (46C0F0)
int CChasingEnemy::update(int ms) {
	CCharacter::update(ms);

	if (_delay > 0)
		_delay -= ms;

	if (!(_enemyFlags & 0x130)) {
		if (!(_enemyFlags & 8)) {
			CGameObject *target = _chaseTarget;

			if (!target)
				target = _pathTarget;

			_curTarget = target;

			WinPoint pos;

			getPosition(&pos);

			// guard: the target may be missing
			if (target) {
				int movementId = 0;
				bool turn = false;

				if ((double)pos.x < target->_region.getOrigin()._x) {
					if (_enemyFlags & 1) {
						_enemyFlags = (_enemyFlags & ~3) | 2;
						resetToStatics();
						movementId = getMoveId(2, 0);
						turn = true;
					} else if (!hasMovement() && (_enemyFlags & 4)) {
						movementId = getMoveId(2, 0);
						turn = true;
					}
				} else if ((double)pos.x > _curTarget->_region.getOrigin()._x) {
					if (_enemyFlags & 2) {
						_enemyFlags = (_enemyFlags & ~3) | 1;
						resetToStatics();
						movementId = getMoveId(1, 0);
						turn = true;
					} else if (!hasMovement() && (_enemyFlags & 4)) {
						movementId = getMoveId(1, 0);
						turn = true;
					}
				}

				if (turn && movementId && (_enemyFlags & 4)) {
					setStaticsOfMovement(movementId);
					startMovement(movementId);
				}
			}

			if (!_chaseTarget) {
				getPosition(&pos);

				if (_curTarget && _curTarget->_region.hitTest(pos.x, pos.y))
					switchPathTarget();
			}

			if (_delay <= 0 || (_enemyFlags & 0x40000000) || _delay > _checkDelay) {
				_chaseTarget = findChaseTarget();

				if (_chaseTarget) {
					_enemyFlags |= 0x40000000;
				} else {
					_enemyFlags &= ~0x40000000;

					if (_delay <= 0)
						_delay = _checkDelay;
				}
			}
		}

		if (_chaseTarget || (_enemyFlags & 8)) {
			if (_enemyFlags & 8) {
				if (hasMovement()) {
					Command *cmd = _ani->currMovement()->_curPhase->getCommand();

					if (cmd && cmd->_cmd == 17 && cmd->_messageNum == 106 && _delay <= 0)
						strike();
				} else {
					_enemyFlags &= ~8;
				}
			} else if (canAttack()) {
				_enemyFlags &= ~4;

				if (hasMovement()) {
					const uint16 id = _ani->currMovement()->_id;

					if (id != (uint16)getMoveId(4, 0) && id != (uint16)getMoveId(5, 0))
						resetToStatics();
				} else {
					setStatics(getMoveId(((_enemyFlags & 1) == 0) | 0xA, 0));
				}

				if (_delay <= 0) {
					_enemyFlags |= 8;

					const int movementId = (_enemyFlags & 1) ? getMoveId(4, 0) : getMoveId(5, 0);

					setStaticsOfMovement(movementId);
					playMovement(movementId, 0);
				}
			} else {
				// guard: the chase target may be missing
				if (_chaseTolerance == -1 || !_chaseTarget
						|| ABS((int)(_chaseTarget->_region.getOrigin()._x - _curState._pos.x)) > _chaseTolerance) {
					_enemyFlags |= 0x40000004;

					if (!hasMovement()) {
						const int movementId = (_enemyFlags & 1) ? getMoveId(1, 0) : getMoveId(2, 0);

						setStaticsOfMovement(movementId);
						startMovement(movementId);
					}
				} else {
					_enemyFlags |= 0x40000000;
				}
			}
		} else {
			_enemyFlags |= 4;
		}

		return _enemyFlags;
	}

	if (_enemyFlags & 0x10) {
		if (_abortFrame != -1 && _curFrame > _abortFrame && findChaseTarget())
			resetToStatics();

		if (!hasMovement())
			_enemyFlags &= ~0x10;
	} else if (_enemyFlags & 0x20) {
		if (!hasMovement()) {
			onDeathEnd();
			removeFromProject();
		}
	}

	return _enemyFlags;
}

// CChasingEnemy_vf9 (46CAC0)
int CChasingEnemy::debugDraw(void *screen, WinPoint *offset) {
	CCharacter::debugDraw(screen, offset);

	WinRect rect = Region_getBoundsRect(this);
	const WinPoint topLeft = Region_getTopLeft(this);

	rect.left += offset->x;
	rect.right += offset->x;
	rect.top += offset->y;
	rect.bottom += offset->y;

	const int startX = offset->x + topLeft.x;
	const int startY = topLeft.y + offset->y;

	if (_enemyFlags & 1) {
		const int x = rect.left - _attackLimits;

		vrtLine(16711680, 0xFFFFFFFF, x, rect.top, x, rect.bottom);
	} else if (_enemyFlags & 2) {
		const int x = rect.right + _attackLimits;

		vrtLine(16711680, 0xFFFFFFFF, x, rect.top, x, rect.bottom);
	}

	if (_enemyFlags & 1) {
		const int x = rect.left - _scanLimits;

		vrtLine(16711680, 1073692671, x, rect.top, x, rect.bottom);
	} else if (_enemyFlags & 2) {
		const int x = rect.right + _scanLimits;

		vrtLine(16711680, 1073692671, x, rect.top, x, rect.bottom);
	}

	for (uint i = 0; i < _pathObjects.size(); i++) {
		int color = 255;

		if (i <= 3)
			color = (i < 2) ? 16711680 : 65280;

		WinPoint pos;

		static_cast<CPhysicalObject *>(_pathObjects[i])->getPosition(&pos);
		vrtLine(color, 0xFFFFFFFF, startX, startY, offset->x + pos.x, offset->y + pos.y);
	}

	drawText(Common::String::format("nCurHitpoints=%i", _curHitpoints).c_str(), rect.left, rect.top - 10);
	drawText(Common::String::format("nDelay=%i", _delay).c_str(), rect.left, rect.top - 20);

	Common::String flags;

	for (int i = 0; i < 8; i++) {
		if (kEnemyFlagValues[i] & _enemyFlags)
			flags += Common::String(kEnemyFlagNames[i]) + " ";
	}

	drawText(flags.c_str(), rect.left, rect.top - 30);
	_searchRects.debugDraw(screen, offset);

	return 0;
}

// CChasingEnemy_vf13 (46BF40)
int CChasingEnemy::postLoad() {
	const int result = CCharacter::postLoad();

	if (_enemyFlags & 0x40000000) {
		_chaseTarget = findChaseTarget();

		if (!_chaseTarget)
			_enemyFlags = (_enemyFlags & ~0x40000004) | 4;
	}

	for (uint i = 0; i < _pathItems.size(); i++)
		_pathObjects.push_back(Scene_getChildById(getCurrentScene(), CMovementId_getId(static_cast<CMovementId *>(_pathItems[i]))));

	// guard: the exe reads the path objects 2 and 3 unchecked
	if (_pathObjects.size() > 3 && _pathObjects[2] && _pathObjects[3]) {
		WinPoint pos;

		static_cast<CPhysicalObject *>(_pathObjects[2])->getPosition(&pos);
		_leftBound = pos.x;
		static_cast<CPhysicalObject *>(_pathObjects[3])->getPosition(&pos);
		_rightBound = pos.x;
	}

	startPathWalk();

	_searchRects._owner = this;

	for (uint i = 0; i < _searchRects._rects.size(); i++)
		static_cast<CSearchRect *>(_searchRects._rects[i])->_owner = this;

	return result;
}

// CChasingEnemy_vf23 (46C6A0)
int CChasingEnemy::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	if (!(_enemyFlags & 4) || (_enemyFlags & 0x130) || (_enemyFlags & 8)) {
		stop();

		return 0;
	}

	const CFloatPoint pos(_curState._pos.x, _curState._pos.y, _curState._pos.z);
	CFloatPoint direction;

	// guard: the targets may be missing
	if (_enemyFlags & 0x40000000) {
		if (_chaseTarget)
			direction = _chaseTarget->_region.getOrigin().sub(pos);

		if (_chaseTolerance != -1 && ABS((int)direction._x) < _chaseTolerance) {
			_enemyFlags &= ~4;
			resetToStatics();
			setStatics(getMoveId(((_enemyFlags & 1) == 0) | 0xA, 0));
		}
	} else if (_pathTarget) {
		direction = _pathTarget->_region.getOrigin().sub(pos);
	}

	direction.normalize();
	direction.scaleSelf((double)_goForce);

	const double *vel = odeBodyGetLinearVel(_body);
	CFloatPoint force = direction.sub(CFloatPoint(vel[0], vel[1], vel[2]));

	force.scaleSelf(100.0);
	odeBodyAddForce(_body, force._x, 0.0, 0.0);

	return 0;
}

// CChasingEnemy_vf26 (46C970)
int CChasingEnemy::takeDamage(int damage, int type) {
	if (_enemyFlags & 0x20)
		return 0;

	if (_scanLimits < 700)
		_scanLimits = 700;

	_curHitpoints -= damage;
	_delay = 1;
	resetToStatics();

	int movementId = damage;

	if (_curHitpoints <= 0) {
		_enemyFlags = (_enemyFlags & ~0x2C) | 0x20;

		if (_enemyFlags & 1)
			movementId = getMoveId(8, 0);
		else if (_enemyFlags & 2)
			movementId = getMoveId(9, 0);
	} else {
		_enemyFlags = (_enemyFlags & ~0x1C) | 0x10;

		if (_enemyFlags & 1)
			movementId = getMoveId(6, 0);
		else if (_enemyFlags & 2)
			movementId = getMoveId(7, 0);
	}

	setStaticsOfMovement(movementId);
	playMovement(movementId, 0);

	return 1;
}

// CChasingEnemy_vf31 (46CED0)
int CChasingEnemy::canAttack() {
	// guard: the chase target may be missing
	if (!_chaseTarget)
		return 0;

	WinRect rect = Region_getBoundsRect(this);

	rect.left -= _attackLimits;
	rect.right += _attackLimits;

	WinRect out;

	return intersectRect(Region_getBoundsRect(_chaseTarget), rect, &out);
}

// CChasingEnemy_vf32 (46CDC0)
int CChasingEnemy::strike() {
	WinRect rect;
	WinPoint pos;

	if (_enemyFlags & 1) {
		getRect(&rect);
		getPosition(&pos);
		WinRect area;

		area.left = rect.left - _attackLimits;
		area.top = rect.top;
		area.right = pos.x;
		area.bottom = rect.bottom;

		getCurrentScene()->findPhysObjectInRect(area, this, _attackHitpoints, 1, -1);
	} else if (_enemyFlags & 2) {
		getRect(&rect);
		getPosition(&pos);
		WinRect area;

		area.left = pos.x;
		area.top = rect.top;
		area.right = _attackLimits + rect.right;
		area.bottom = rect.bottom;

		getCurrentScene()->findPhysObjectInRect(area, this, _attackHitpoints, 1, -1);
	}

	_delay = _attackDelayMax;
	_enemyFlags &= ~8;

	return _enemyFlags;
}

// CChasingEnemy_vf33 (46D140)
CGameObject *CChasingEnemy::switchPathTarget() {
	// guard: the path objects may be missing
	if (_pathObjects.size() < 2)
		return nullptr;

	if (_pathTarget == _pathObjects[0])
		_pathTarget = _pathObjects[1];
	else if (_pathTarget == _pathObjects[1])
		_pathTarget = _pathObjects[0];

	return _pathObjects[1];
}

// CChasingEnemy_vf34 (46CF40)
CGameObject *CChasingEnemy::findChaseTarget() {
	if (!_chaseTarget && !isInActiveArea())
		return nullptr;

	CScene *scene = getCurrentScene();
	bool full = _curHitpoints == _maxHitpoints;
	CGameObject *result = reinterpret_cast<CGameObject *>(1);

	do {
		if (!full && !result)
			full = true;

		int direction = (_enemyFlags & 1) ? -1 : 1;
		WinPoint pos;

		getPosition(&pos);

		const int y = _checkOffsetY + pos.y;
		int x = pos.x;

		for (int i = 0; i < 2; i++) {
			int covered = 0;

			if (_scanLimits >= 0) {
				for (;;) {
					if (x < _leftBound && direction == -1)
						x = _leftBound;
					else if (x > _rightBound && direction == 1)
						x = _rightBound;

					CGameObject *object = scene->findObjectInCell(x, y, nullptr, this, 2);

					if (object) {
						int from[2];

						getPosition(&pos);
						from[0] = pos.x;
						getPosition(&pos);
						from[1] = _checkOffsetY + pos.y;

						if (!scene->regionOfObjects(from, x, _categoryBits))
							return nullptr;

						if (full || (static_cast<CHeroBase *>(object)->_heroFlags & 0x80000))
							return object;
					}

					if ((x != _leftBound || direction != -1) && (x != _rightBound || direction != 1)) {
						x += 50 * direction;
						covered += 50;

						if (covered <= _scanLimits)
							continue;
					}

					break;
				}
			}

			direction = -direction;
			getPosition(&pos);
			x = pos.x;
		}

		result = _searchRects.findNearest(full ? 0 : 0x80000);

		if (result)
			return result;
	} while (!full);

	return nullptr;
}

// CChasingEnemy_vf36 (4079C0)
void CChasingEnemy::setDefaults() {
	_enemyFlags = 5;
}

// CChasingEnemy_vf37 (46C060)
int CChasingEnemy::startPathWalk() {
	Movement *movement = _ani ? _ani->currMovement() : nullptr;

	// guard: the path objects may be missing
	if (_pathObjects.size() < 2)
		return _enemyFlags;

	int result = _enemyFlags;

	if (_enemyFlags & 1) {
		if (!movement && !(_enemyFlags & 0x100))
			result = startMovement(getMoveId(1, 0));

		_pathTarget = _pathObjects[0];
	} else {
		if (!movement && (_enemyFlags & 4) && !(_enemyFlags & 0x100))
			result = startMovement(getMoveId(2, 0));

		_pathTarget = _pathObjects[1];
	}

	return result;
}

// ---- CChasingEnemy copy ----

// CChasingEnemy_copyCtor (46B6C0)
CChasingEnemy::CChasingEnemy(const CChasingEnemy &src) : CCharacter(src) {
	_enemyFlags = src._enemyFlags;
	_attackDelayMax = src._attackDelayMax;
	_checkDelay = src._checkDelay;
	_delay = src._delay;
	_scanLimits = src._scanLimits;
	_curTarget = src._curTarget;
	_chaseTarget = src._chaseTarget;
	_pathTarget = src._pathTarget;

	for (uint i = 0; i < src._pathItems.size(); i++)
		_pathItems.push_back(new CMovementId(*static_cast<CMovementId *>(src._pathItems[i])));
}

// CChasingEnemy_clone (405A90)
CGameObject *CChasingEnemy::clone() {
	return new CChasingEnemy(*this);
}

// ---- CLoc1Rat ----

// the force of the walk of CLoc1Rat_vf23 (46A150 pattern): towards the target, x only
static void rodentSteer(const CFloatPoint &direction, PhysBody *body, int goForce) {
	CFloatPoint steer = direction;

	steer.normalize();
	steer.scaleSelf((double)goForce);

	const double *vel = odeBodyGetLinearVel(body);
	CFloatPoint force = steer.sub(CFloatPoint(vel[0], vel[1], vel[2]));

	force.scaleSelf(100.0);
	odeBodyAddForce(body, force._x, 0.0, 0.0);
}

// CLoc1Rat_ctor (405A60)
CLoc1Rat::CLoc1Rat() {
	_enemyFlags = 0x10000005;
	_abortFrame = -1;
}

// CLoc1Rat_vf5 (405B30)
int CLoc1Rat::serialize(GameVar *node, int save, int flag) {
	CChasingEnemy::serialize(node, save, flag);

	Serializable_int(node, save, "m_nScanDownLength", _scanDownLength);

	return _scanDownLength;
}

// CLoc1Rat_vf6 (408320)
int CLoc1Rat::handleMessage(Command *cmd, int parId) {
	if (_enemyFlags & 0x30000000)
		return 0;

	return CChasingEnemy::handleMessage(cmd, parId);
}

// CLoc1Rat_vf36 (405AF0)
void CLoc1Rat::setDefaults() {
	_enemyFlags = 0x10000005;
}

// CLoc1Rat_swapPatrolPoint (4063C0)
void CLoc1Rat::swapPatrolPoint() {
	// guard: the path objects may be missing
	if (_pathObjects.size() < 4)
		return;

	if (_pathTarget == _pathObjects[2])
		_pathTarget = _pathObjects[3];
	else if (_pathTarget == _pathObjects[3])
		_pathTarget = _pathObjects[2];
}

// CLoc1Rat_scanDown (4063F0)
int CLoc1Rat::scanDown() {
	WinPoint pos;

	getPosition(&pos);

	const int x = pos.x;
	int y = pos.y;

	if (_scanDownLength < 0)
		return 0;

	int covered = 0;

	for (;;) {
		y += 50;

		if (getCurrentScene()->findObjectInCell(x, y, nullptr, this, 2))
			return 1;

		covered += 50;

		if (covered > _scanDownLength)
			return 0;
	}
}

// CLoc1Rat_vf8 (405BA0)
int CLoc1Rat::update(int ms) {
	if (!(_enemyFlags & 0x30000000))
		return CChasingEnemy::update(ms);

	if (_enemyFlags & 0x20000000) {
		if ((_enemyFlags & 0x10000000) && !hasMovement()) {
			WinPoint pos;

			getPosition(&pos);
			moveBodyTo(_offX + pos.x, _offY + pos.y);
			_offX = 0;
			_offY = 0;
			resetToStatics();
			setGravityMode(1);
			odeBodySetLinearVel(_body, 0.0, 3.0, 0.0);
			_enemyFlags &= ~0x10000000;
			startMovement(getMoveId((_enemyFlags & 1) ? 20 : 23, 0));
		}

		return CPhysicalObject::update(ms);
	}

	// guard: the path target may be missing
	if (_pathTarget) {
		WinPoint pos;

		getPosition(&pos);

		if ((double)pos.x < _pathTarget->_region.getOrigin()._x && (_enemyFlags & 1)) {
			_enemyFlags = (_enemyFlags & ~3) | 2;
			resetToStatics();
			startMovement(getMoveId(22, 0));
		} else {
			getPosition(&pos);

			if ((double)pos.x > _pathTarget->_region.getOrigin()._x && (_enemyFlags & 2)) {
				_enemyFlags = (_enemyFlags & ~3) | 1;
				resetToStatics();
				startMovement(getMoveId(21, 0));
			}
		}

		const WinPoint here = CFloatPoint(_curState._pos.x, _curState._pos.y, _curState._pos.z).toIntPoint();

		if (_pathTarget->_region.hitTest(here.x, here.y))
			swapPatrolPoint();
	}

	if (scanDown()) {
		_enemyFlags = (_enemyFlags & ~0x20000004) | 0x20000000;
		setForce(LPPoint());
		odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
		resetToStatics();
		playMovement(getMoveId((_enemyFlags & 1) ? 24 : 25, 0), 0);
	}

	return CPhysicalObject::update(ms);
}

// CLoc1Rat_vf23 (405ED0)
int CLoc1Rat::afterMove(int ms) {
	if (!(_enemyFlags & 0x30000000))
		return CChasingEnemy::afterMove(ms);

	if (!(_enemyFlags & 0x20000000) || (_enemyFlags & 0x10000000)) {
		// guard: the path target may be missing
		if (!(_enemyFlags & 0x20000000) && _pathTarget)
			rodentSteer(_pathTarget->_region.getOrigin().sub(CFloatPoint(_curState._pos.x, _curState._pos.y, _curState._pos.z)), _body, _goForce);
	} else if (odeBodyGetLinearVel(_body)[1] < 0.5) {
		if (_cycled) {
			resetToStatics();
			playMovement(getMoveId((_enemyFlags & 1) ? 26 : 27, 0), 0);
		} else if (!hasMovement()) {
			_enemyFlags = (_enemyFlags & ~0x20000000) | 4;

			// guard: the path objects may be missing
			if (!_pathObjects.empty())
				_pathTarget = _pathObjects[0];

			CChasingEnemy::update(ms);
			CChasingEnemy::update(ms);
		}
	}

	CPhysicalObject::afterMove(ms);

	return 0;
}

// CLoc1Rat_vf9 (406150)
int CLoc1Rat::debugDraw(void *screen, WinPoint *offset) {
	CChasingEnemy::debugDraw(screen, offset);

	Common::String text;

	if (_enemyFlags & 0x30000000) {
		if (_enemyFlags & 0x10000000)
			text = "ENEMY_UP ";

		if (_enemyFlags & 0x20000000)
			text += "ENEMY_FALLING";
	} else {
		text = "Works as CChasingEnemy";
	}

	const WinRect rect = Region_getBoundsRect(this);

	drawText(text.c_str(), offset->x + rect.left, rect.top + offset->y - 40);

	if (_enemyFlags & 0x10000000) {
		WinPoint pos;

		getPosition(&pos);

		const int x = offset->x + pos.x;
		const int y = offset->y + pos.y;

		vrtLine(16711680, 0xFFFFFFFF, x, y, x, y + _scanDownLength);
	}

	return 0;
}

// CLoc1Rat_vf13 (406290)
int CLoc1Rat::postLoad() {
	CChasingEnemy::postLoad();

	// guard: the path objects may be missing
	if (_pathObjects.size() > 1) {
		WinPoint pos;

		static_cast<CPhysicalObject *>(_pathObjects[0])->getPosition(&pos);
		_leftBound = pos.x;
		static_cast<CPhysicalObject *>(_pathObjects[1])->getPosition(&pos);
		_rightBound = pos.x;
	}

	setGravityMode((_enemyFlags & 0x10000000) ? 0 : 1);

	return 1;
}

// CLoc1Rat_vf37 (406320)
int CLoc1Rat::startPathWalk() {
	if (!(_enemyFlags & 0x30000000))
		return CChasingEnemy::startPathWalk();

	// guard: the path objects may be missing
	if (_enemyFlags & 0x20000000) {
		_pathTarget = nullptr;

		return _enemyFlags;
	}

	if (_pathObjects.size() < 4)
		return _enemyFlags;

	int result = 0;

	if (!(_enemyFlags & 1)) {
		if (_ani && !_ani->currMovement())
			result = startMovement(getMoveId(22, 0));

		_pathTarget = _pathObjects[3];
	} else {
		if (_ani && !_ani->currMovement())
			result = startMovement(getMoveId(21, 0));

		_pathTarget = _pathObjects[2];
	}

	return result;
}

// ---- CShooterEnemy copy ----

// CShooterEnemy_copyCtor (46A820)
CShooterEnemy::CShooterEnemy(const CShooterEnemy &src) : CCharacter(src) {
	_idLeftItem = src._idLeftItem;
	_idRightItem = src._idRightItem;
	_attackDelayMax = src._attackDelayMax;
	_checkDelay = src._checkDelay;
	_bullStartX = src._bullStartX;
	_bullStartY = src._bullStartY;
	_limitLeft = src._limitLeft;
	_limitRight = src._limitRight;
	_target = src._target;
	_delay = src._delay;
	_enemyFlags = src._enemyFlags;
}

// ---- CLoc2Nean ----

// CLoc2Nean_ctor (407420)
CLoc2Nean::CLoc2Nean() {
	_bulletLeft._collideBits = -5;
	_bulletRight._collideBits = -5;
	_enemyFlags &= ~0x80;
}

// CLoc2Nean_ctorCopy (407550)
CLoc2Nean::CLoc2Nean(const CLoc2Nean &src) : CShooterEnemy(src) {
	_bulletLeft.assign(const_cast<void *>(static_cast<const void *>(&src._bulletLeft)));
	_bulletRight.assign(const_cast<void *>(static_cast<const void *>(&src._bulletRight)));
}

// CLoc2Nean_clone (4074A0)
CGameObject *CLoc2Nean::clone() {
	return new CLoc2Nean(*this);
}

// CLoc2Nean_vf5 (407650)
int CLoc2Nean::serialize(GameVar *node, int save, int flag) {
	CShooterEnemy::serialize(node, save, flag);

	if (save && flag) {
		Serializable_saveMember(node, "m_BulletLeft", &_bulletLeft, flag);
		Serializable_saveMember(node, "m_BulletRight", &_bulletRight, flag);
	} else if (flag) {
		GameVar *left = findSubVar(node, Serializable_className("CLoc2GravityBullet"), "m_BulletLeft");

		if (left)
			_bulletLeft.serialize(left, 0, flag);

		GameVar *right = findSubVar(node, Serializable_className("CLoc2GravityBullet"), "m_BulletRight");

		if (right)
			_bulletRight.serialize(right, 0, flag);
	}

	_enemyFlags &= ~0x80;

	return _enemyFlags;
}

// CLoc2Nean_vf31 (407500)
int CLoc2Nean::loadBullets() {
	_bulletLeft.load();
	_bulletRight.load();

	return 1;
}

// CLoc2Nean_vf32 (4077C0)
int CLoc2Nean::fireBullet() {
	CLoc2GravityBullet *bullet = nullptr;

	if (_enemyFlags & 1) {
		_bullStartX = -_bullStartX;
		bullet = new CLoc2GravityBullet(_bulletLeft);
	} else if (_enemyFlags & 2) {
		bullet = new CLoc2GravityBullet(_bulletRight);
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
	Scene_addChild(getCurrentScene(), bullet);

	_delay = _attackDelayMax;
	_bullStartX = ABS(_bullStartX);

	return _bullStartX;
}

// ---- CLoc2Knight ----

// CLoc2Knight_ctor (4079A0)
CLoc2Knight::CLoc2Knight() {
	_abortFrame = -1;
}

// CLoc2Knight_ctorCopy (407A60)
CLoc2Knight::CLoc2Knight(const CLoc2Knight &src) : CChasingEnemy(src) {
	_abortFrame = -1;
}

// CLoc2Knight_clone (4079D0)
CGameObject *CLoc2Knight::clone() {
	return new CLoc2Knight(*this);
}

// CLoc2Knight_vf31 (407A90)
int CLoc2Knight::canAttack() {
	if (!CChasingEnemy::canAttack())
		return 0;

	const WinRect target = CVisibleObject_getRect(static_cast<CVisibleObject *>(_chaseTarget));
	const WinRect self = CVisibleObject_getRect(this);

	return ABS(self.bottom - target.bottom) < 30;
}

// ---- CLoc2Mummy ----

// CLoc2Mummy_ctor (407B80)
CLoc2Mummy::CLoc2Mummy() {
	_enemyFlags = 0x10000001;
	_abortFrame = -1;
}

// CLoc2Mummy_ctorCopy (407C60)
CLoc2Mummy::CLoc2Mummy(const CLoc2Mummy &src) : CChasingEnemy(src), _seen(src._seen) {
	_abortFrame = -1;
}

// CLoc2Mummy_clone (407BD0)
CGameObject *CLoc2Mummy::clone() {
	return new CLoc2Mummy(*this);
}

// CLoc1Rat_vf6 (408320)
int CLoc2Mummy::handleMessage(Command *cmd, int parId) {
	if (_enemyFlags & 0x30000000)
		return 0;

	return CChasingEnemy::handleMessage(cmd, parId);
}

// CLoc2Mummy_vf36 (407C30)
void CLoc2Mummy::setDefaults() {
	_enemyFlags = 0x10000001;
}

// CLoc2Mummy_startGoingOut (408470)
void CLoc2Mummy::startGoingOut() {
	playMovement(getMoveId((_enemyFlags & 1) ? 20 : 21, 0), 0);
	_enemyFlags = (_enemyFlags & ~0x30000000) | 0x20000000;
}

// CLoc2Mummy_vf8 (407EB0)
int CLoc2Mummy::update(int ms) {
	if (!(_enemyFlags & 0x30000000))
		return CChasingEnemy::update(ms);

	if (_enemyFlags & 0x20000000) {
		if (hasMovement()) {
			return CAnimatedObject::update(ms);
		}

		_collideBits = -7;
		_categoryBits = 4;
		setGravityMode(1);
		_enemyFlags = (_enemyFlags & ~0x20000004) | 4;

		// guard: the path objects may be missing
		if (_pathObjects.size() < 2)
			return 0;

		int movementId;

		if (_enemyFlags & 1) {
			_pathTarget = _pathObjects[0];
			movementId = getMoveId(1, 0);
		} else {
			_pathTarget = _pathObjects[1];
			movementId = getMoveId(2, 0);
		}

		const int result = startMovement(movementId);

		_chaseTarget = nullptr;
		_curTarget = _pathTarget;

		return result;
	}

	const WinRect rect = CVisibleObject_getRect(this);
	CGameObject *seen = getCurrentScene()->findObjectInRowOfCells(rect, nullptr, this, 2);

	if (seen)
		_chaseTarget = seen;

	if (_chaseTarget) {
		bool known = false;

		for (uint i = 0; i < _seen.size(); i++) {
			if (_seen[i] == _chaseTarget) {
				known = true;

				break;
			}
		}

		if (!known)
			_seen.push_back(_chaseTarget);

		_chaseTarget = nullptr;
	}

	uint count = _pathObjects.size();

	for (uint j = 4; j < count; ++j) {
		for (uint k = 0; k < _seen.size(); k++) {
			WinPoint pathPos;
			WinPoint selfPos;
			WinPoint seenPos;

			static_cast<CPhysicalObject *>(_pathObjects[j])->getPosition(&pathPos);
			getPosition(&selfPos);

			if (pathPos.x > selfPos.x) {
				static_cast<CPhysicalObject *>(_seen[k])->getPosition(&seenPos);

				if (seenPos.x > pathPos.x) {
					startGoingOut();

					break;
				}
			}

			getPosition(&selfPos);

			if (pathPos.x < selfPos.x) {
				static_cast<CPhysicalObject *>(_seen[k])->getPosition(&seenPos);

				if (seenPos.x < pathPos.x) {
					startGoingOut();

					break;
				}
			}
		}

		if (_enemyFlags & 0x20000000)
			break;

		count = _pathObjects.size();
	}

	return count;
}

// CLoc2Mummy_vf23 (4081A0)
int CLoc2Mummy::afterMove(int ms) {
	if (_enemyFlags & 0x30000000)
		return CPhysicalObject::afterMove(ms);

	return CChasingEnemy::afterMove(ms);
}

// CLoc2Mummy_vf9 (4081D0)
int CLoc2Mummy::debugDraw(void *screen, WinPoint *offset) {
	CChasingEnemy::debugDraw(screen, offset);

	Common::String text;

	if (_enemyFlags & 0x30000000) {
		if (_enemyFlags & 0x10000000)
			text = "ENEMY_WAITING ";

		if (_enemyFlags & 0x20000000)
			text += "ENEMY_GOINGOUT";
	} else {
		text = "Works as CChasingEnemy";
	}

	const WinRect rect = Region_getBoundsRect(this);

	drawText(text.c_str(), offset->x + rect.left, rect.top + offset->y - 40);
	drawText(Common::String::format("m_ptVisOfs.x = %d, m_ptVisOfs.y = %d", _offX, _offY).c_str(), offset->x + rect.left, rect.top + offset->y - 50);

	return 0;
}

// CLoc2Mummy_vf13 (408350)
int CLoc2Mummy::postLoad() {
	CChasingEnemy::postLoad();

	_collideBits = (_enemyFlags & 0x30000000) ? 0 : -7;
	setGravityMode(0);

	return 1;
}

// CLoc2Mummy_vf37 (4083B0)
int CLoc2Mummy::startPathWalk() {
	if (!(_enemyFlags & 0x30000000))
		return CChasingEnemy::startPathWalk();

	if (!(_enemyFlags & 0x10000000))
		return _enemyFlags;

	_enemyFlags &= ~3;

	// guard: the path object may be missing
	if (_pathObjects.size() < 5)
		return _enemyFlags;

	WinPoint pos;

	static_cast<CPhysicalObject *>(_pathObjects[4])->getPosition(&pos);

	int movementId;

	if (pos.x >= Region_getTopLeft(this).x) {
		_enemyFlags |= 2;
		movementId = getMoveId(23, 0);
	} else {
		_enemyFlags |= 1;
		movementId = getMoveId(22, 0);
	}

	setStatics(movementId);

	return 0;
}

// ---- CLoc3Sniper ----

// the bullet of the snipers (CLoc3Sniper_vf32 409460, the same code as CLoc1Guard_vf32)
static int shootBullet(CShooterEnemy *self, CBullet &left, CBullet &right, bool attach) {
	CBullet *bullet = nullptr;

	if (self->_enemyFlags & 1) {
		self->_bullStartX = -self->_bullStartX;
		bullet = new CBullet(left);
	} else if (self->_enemyFlags & 2) {
		bullet = new CBullet(right);
	}

	// guard: the exe needs one of the two facing flags
	if (!bullet)
		return 0;

	WinPoint pos;

	self->getPosition(&pos);
	bullet->setPosition(pos.x + self->_bullStartX, pos.y + self->_bullStartY);
	bullet->getPosition(&pos);
	bullet->_startX = pos.x;
	bullet->_startY = pos.y;
	bullet->getPosition(&pos);
	bullet->_region.setPos(pos.x, pos.y);

	if (attach)
		bullet->attachBody(getCurrentScene()->_world);

	Scene_addChild(getCurrentScene(), bullet);

	self->_bullStartX = ABS(self->_bullStartX);

	return self->_bullStartX;
}

// CLoc3Sniper_ctor (408EB0)
CLoc3Sniper::CLoc3Sniper() {
	_bulletLeft._collideBits = -5;
	_bulletRight._collideBits = -5;
}

// CLoc3Sniper_ctorCopy (408FB0)
CLoc3Sniper::CLoc3Sniper(const CLoc3Sniper &src) : CShooterEnemy(src) {
	_rayHeight = src._rayHeight;
	_bulletLeft.assign(const_cast<void *>(static_cast<const void *>(&src._bulletLeft)));
	_bulletRight.assign(const_cast<void *>(static_cast<const void *>(&src._bulletRight)));
}

// CLoc3Sniper_clone (408F30)
CGameObject *CLoc3Sniper::clone() {
	return new CLoc3Sniper(*this);
}

// CLoc3Sniper_vf5 (4090C0)
int CLoc3Sniper::serialize(GameVar *node, int save, int flag) {
	CShooterEnemy::serialize(node, save, flag);

	if (save && flag) {
		Serializable_saveMember(node, "m_BulletLeft", &_bulletLeft, flag);
		Serializable_saveMember(node, "m_BulletRight", &_bulletRight, flag);
	} else if (flag) {
		GameVar *left = findSubVar(node, Serializable_className("CBullet"), "m_BulletLeft");

		if (left)
			_bulletLeft.serialize(left, 0, flag);

		GameVar *right = findSubVar(node, Serializable_className("CBullet"), "m_BulletRight");

		if (right)
			_bulletRight.serialize(right, 0, flag);
	}

	if (!_rayHeight)
		_rayHeight = 45;

	return _rayHeight;
}

// the ray box of the snipers (CLoc3Sniper_buildRay 409670, CLoc4Sniper_buildRay 40DB50)
static void buildRayBox(CPhysicalObject *self) {
	static const double kHalfPixelToMeter = 0.5 / 70.0;
	static const double kPixelToMeter = 1.0 / 70.0;
	LPRect r;

	Region_getWorldPointRect(CGameObject_getRegion(self), &r);
	odeGeomSetPosition(self->_geom, (r.left + r.right) * kHalfPixelToMeter, (r.top + r.bottom) * kHalfPixelToMeter, 0.0);
	odeGeomBoxSetLengths(self->_geom, (r.right - r.left) * kPixelToMeter, (r.bottom - r.top) * kPixelToMeter, 1.0);
}

// CLoc3Sniper_buildRay (409670)
void CLoc3Sniper::buildRay() {
	buildRayBox(this);
}

// CLoc3Sniper_isAttackable (409980)
bool CLoc3Sniper::isAttackable() {
	if (_enemyFlags & 0x20)
		return false;

	if (_enemyFlags & 0x40000000)
		return true;

	if (!(_enemyFlags & 0x30000000))
		return false;

	if (!(_enemyFlags & 0x10000000)) {
		if (hasMovement())
			return _ani->currMovement()->_curFrame < 6;

		return false;
	}

	if (!hasMovement())
		return true;

	return _ani->currMovement()->_curFrame > 3;
}

// CLoc3Sniper_vf8 (409240)
int CLoc3Sniper::update(int ms) {
	if (_enemyFlags & 0x30000000) {
		if (!hasMovement() && !(_enemyFlags & 0x20)) {
			CFloatRect rect = _region._data;

			if (_enemyFlags & 0x10000000) {
				_enemyFlags |= 0x40000000;
				rect._top -= (double)_rayHeight;
				setStatics(getMoveId((_enemyFlags & 1) ? 10 : 11, 0));
			} else if (_enemyFlags & 0x20000000) {
				startPatrol();
				_enemyFlags |= 0x80000000;
				rect._top = (double)_rayHeight + rect._top;
			}

			_region._data = rect;
			buildRay();
			_enemyFlags &= ~0x30000000;
		}

		return CAnimatedObject::update(ms);
	}

	if (!(_enemyFlags & 0x20)) {
		if ((_enemyFlags & 0x130) && !hasMovement() && (_enemyFlags & 2))
			setStatics(getMoveId(11, 0));

		if ((_enemyFlags & 8) && _delay > 0 && _attackDelayMax - _delay > 500 && !hasMovement())
			startPatrol();
	}

	return CShooterEnemy::update(ms);
}

// CLoc3Sniper_vf32 (409460)
int CLoc3Sniper::fireBullet() {
	return shootBullet(this, _bulletLeft, _bulletRight, true);
}

// CLoc3Sniper_vf33 (4095B0)
int CLoc3Sniper::startAttack() {
	const int result = _delay;

	if (_enemyFlags & 0x40000000) {
		if (_delay <= 0)
			return CShooterEnemy::startAttack();

		return startPatrol();
	}

	if (_delay <= 0) {
		CShooterEnemy::startAttack();
		_enemyFlags = (_enemyFlags & 0x2FFFFFFF) | 0x10000000;
		playMovement(getMoveId(20, 0), 0);
	}

	return result;
}

// CLoc3Sniper_vf34 (409620)
int CLoc3Sniper::startPatrol() {
	_enemyFlags = (_enemyFlags & 0x1FFFFFFF) | 0x20000000;
	setStatics(getMoveId(22, 0));

	return playMovement(getMoveId(21, 0), 0);
}

// CLoc3Sniper_vf26 (409870)
int CLoc3Sniper::takeDamage(int damage, int type) {
	if (!isAttackable())
		return 0;

	if (_enemyFlags & 0x30000000) {
		if (_enemyFlags & 0x10000000) {
			CFloatRect rect = _region._data;

			rect._top -= (double)_rayHeight;
			_region._data = rect;
			buildRay();
		}

		_enemyFlags = (_enemyFlags & 0x8FFFFFFF) | 0x40000000;
	}

	if (_enemyFlags & 2)
		setStatics(getMoveId(10, 0));

	return CShooterEnemy::takeDamage(damage, type);
}

// CLoc3Sniper_vf9 (409A00)
int CLoc3Sniper::debugDraw(void *screen, WinPoint *offset) {
	CShooterEnemy::debugDraw(screen, offset);

	if (isAttackable()) {
		const WinRect rect = Region_getBoundsRect(this);

		drawText("Attackable", offset->x + rect.left, rect.top + offset->y - 30);
	}

	return 0;
}

// ---- CLoc3Bomb ----

// the ids of the movements of an array of CMovementId
static int movementIdAt(const Common::Array<CSerializable *> &array, uint index) {
	// guard: the array may be too short
	if (index >= array.size())
		return 0;

	return CMovementId_getId(static_cast<CMovementId *>(array[index]));
}

// CLoc3Bomb_ctor (409B00)
CLoc3Bomb::CLoc3Bomb() {
	_categoryBits = 128;
	_collideBits = 10;
}

// CLoc3Bomb_ctorCopy (409B90)
CLoc3Bomb::CLoc3Bomb(const CLoc3Bomb &src) : CPhysicalObject(src) {
	_explodes = src._explodes;
	_attackHitpoints = src._attackHitpoints;

	for (uint i = 0; i < src._movementIds.size(); i++)
		_movementIds.push_back(new CMovementId(*static_cast<CMovementId *>(src._movementIds[i])));

	_vel = src._vel;
}

// CLoc3Bomb_vf5 (409ED0)
int CLoc3Bomb::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nAttackHitpoints", _attackHitpoints);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_apMovementIds", _movementIds, flag);
		else
			Serializable_loadArray(node, "m_apMovementIds", _movementIds, flag);
	}

	Serializable_int(node, save, "m_bExplodes", _explodes);
	Serializable_float(node, save, "m_fVel", _vel);

	return 0;
}

// CLoc3Bomber_setDirection (40A810)
void CLoc3Bomb::setDirection(double dir) {
	_vel = dir;

	if (dir <= 0.0)
		playMovement(movementIdAt(_movementIds, 0), 0);
	else
		playMovement(movementIdAt(_movementIds, 1), 0);
}

// CLoc3Bomb_vf8 (40A3B0)
int CLoc3Bomb::update(int ms) {
	CPhysicalObject::update(ms);

	if (_explodes) {
		if (!hasMovement())
			removeFromProject();
	}

	return _explodes;
}

// CLoc3Bomb_vf23 (40A3E0)
int CLoc3Bomb::afterMove(int ms) {
	if (_explodes != 1) {
		CPhysicalObject::afterMove(ms);

		const double *vel = odeBodyGetLinearVel(_body);

		odeBodySetLinearVel(_body, _vel, vel[1], 0.0);
	}

	return 0;
}

// CLoc3Bomb_vf24 (40A260)
int CLoc3Bomb::onContact(CCollision *info) {
	if (_explodes == 1)
		return 0;

	Command cmd;

	cmd._cmd = 17;
	cmd._sceneClickX = 0;
	cmd._sceneClickY = 10;
	cmd._invId = 1;
	cmd._param = _id;
	cmd._auxParam = _attackHitpoints;
	cmd._messageNum = 103;
	cmd._excFlags = 0;

	// guard: the other object may be missing
	if (info && info->_other)
		info->_other->handleMessage(&cmd, 0);

	_explodes = 1;
	odeBodyAddForce(_body, 0.0, 0.0, 0.0);
	odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
	setGravityMode(0);
	_flags &= ~1;
	resetToStatics();

	if (_vel <= 0.0)
		playMovement(movementIdAt(_movementIds, 2), 0);
	else
		playMovement(movementIdAt(_movementIds, 3), 0);

	return 0;
}

// CLoc3Bomb_vf29 (40A440)
int CLoc3Bomb::assign(void *srcPtr) {
	const CLoc3Bomb *src = static_cast<const CLoc3Bomb *>(srcPtr);

	_unusedType = src->_unusedType;
	_flags = src->_flags;
	_id = src->_id;
	_name = src->_name;
	_unusedId = src->_unusedId;
	_region.setOrigin(src->_region.getOrigin());
	_region._data = src->_region._data;
	_region.updateBounds();
	_idVis = src->_idVis;
	// the exe copies the animation pointer m_pAni (+320): not shared here, it is made again by load
	_curState = src->_curState;
	_categoryBits = src->_categoryBits;
	_collideBits = src->_collideBits;
	_body = src->_body;
	_geom = src->_geom;
	_plane = src->_plane;
	_explodes = src->_explodes;
	_attackHitpoints = src->_attackHitpoints;
	_vel = src->_vel;

	for (uint i = 0; i < src->_movementIds.size(); i++)
		_movementIds.push_back(new CMovementId(*static_cast<CMovementId *>(src->_movementIds[i])));

	return _movementIds.size();
}

// CLoc3Bomb_vf9 (40A780)
int CLoc3Bomb::debugDraw(void *screen, WinPoint *offset) {
	CPhysicalObject::debugDraw(screen, offset);

	const WinRect rect = Region_getBoundsRect(this);

	drawText("", offset->x + rect.left, rect.top + offset->y - 30);
	drawText("", offset->x + rect.left, rect.top + offset->y - 40);

	return 0;
}

// ---- CLoc3Bomber ----

// CLoc3Bomber_ctor (40A8E0)
CLoc3Bomber::CLoc3Bomber() {
	_categoryBits = 4;
	_collideBits = -135;
	_gravityOff = 1;
}

// CLoc3Bomber_ctorCopy (40AA40)
CLoc3Bomber::CLoc3Bomber(const CLoc3Bomber &src) : CPhysicalObject(src) {
	_bomb.assign(const_cast<void *>(static_cast<const void *>(&src._bomb)));
	_bombOffsetX = src._bombOffsetX;
	_bombOffsetY = src._bombOffsetY;
	_enemyFlags = src._enemyFlags;
	_leftUp = src._leftUp;
	_rightDn = src._rightDn;
	_attackDelayMax = src._attackDelayMax;
	_delay = src._delay;
	_hitPoints = src._hitPoints;
	_idLeftUpItem = src._idLeftUpItem;
	_idRightDnItem = src._idRightDnItem;
	_forceHorz = src._forceHorz;
	_forceVert = src._forceVert;

	for (uint i = 0; i < src._movementIds.size(); i++)
		_movementIds.push_back(new CMovementId(*static_cast<CMovementId *>(src._movementIds[i])));
}

// CLoc3Bomber_clone (40A9C0)
CGameObject *CLoc3Bomber::clone() {
	return new CLoc3Bomber(*this);
}

// CLoc3Bomber_vf5 (40AE10)
int CLoc3Bomber::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nHitPoints", _hitPoints);
	Serializable_int(node, save, "m_nForceHorz", _forceHorz);
	Serializable_int(node, save, "m_nForceVert", _forceVert);
	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);
	Serializable_int(node, save, "m_nIdLeftUpItem", _idLeftUpItem);
	Serializable_int(node, save, "m_nIdRightDnItem", _idRightDnItem);

	if (flag && save) {
		Serializable_saveArray(node, "m_apMovementIds", _movementIds, flag);
		Serializable_savePoint(node, "m_ptBombOffset", _bombOffsetX, _bombOffsetY);
		Serializable_saveMember(node, "m_Bomb", &_bomb, flag);

		Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);
		Serializable_int(node, save, "m_nDelay", _delay);
	} else if (flag) {
		Serializable_loadArray(node, "m_apMovementIds", _movementIds, flag);

		GameVar *offset = findSubVar(node, "POINT", "m_ptBombOffset");

		// guard: the node may be missing
		if (offset) {
			_bombOffsetX = offset->getAttrAsInt("x");
			_bombOffsetY = offset->getAttrAsInt("y");
		}

		GameVar *bomb = findSubVar(node, Serializable_className("CLoc3Bomb"), "m_Bomb");

		if (bomb)
			_bomb.serialize(bomb, 0, flag);

		Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);
		Serializable_int(node, save, "m_nDelay", _delay);
	} else {
		Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);
		Serializable_int(node, save, "m_nDelay", _delay);
	}

	if (!_enemyFlags)
		_enemyFlags = 0x10000001;

	return _enemyFlags;
}

// CLoc3Bomber_vf13 (40B400)
int CLoc3Bomber::postLoad() {
	_gravityOff = 1;
	CPhysicalObject::postLoad();
	_leftUp = Scene_getChildById(getCurrentScene(), _idLeftUpItem);
	_rightDn = Scene_getChildById(getCurrentScene(), _idRightDnItem);

	if (_ani && !_ani->currMovement()) {
		if (_enemyFlags & 1)
			startMovement(movementIdAt(_movementIds, 1));
		else
			startMovement(movementIdAt(_movementIds, 2));
	}

	return 1;
}

// CLoc3Bomber_setState (40B4B0)
void CLoc3Bomber::setState(int mask, int value) {
	_enemyFlags = value | (_enemyFlags & ~mask);

	const int frame = hasMovement() ? _ani->currMovement()->_curFrame : 0;

	resetToStatics();

	if (mask == 2) {
		if (_enemyFlags & 8)
			playMovement(movementIdAt(_movementIds, 4), 0);
		else if (_enemyFlags & 0x10)
			playMovement(movementIdAt(_movementIds, 6), 0);
		else if (_enemyFlags & 0x20)
			playMovement(movementIdAt(_movementIds, 8), 0);
		else
			startMovement(movementIdAt(_movementIds, 1));
	} else {
		if (_enemyFlags & 8)
			playMovement(movementIdAt(_movementIds, 5), 0);
		else if (_enemyFlags & 0x10)
			playMovement(movementIdAt(_movementIds, 7), 0);
		else if (_enemyFlags & 0x20)
			playMovement(movementIdAt(_movementIds, 9), 0);
		else
			startMovement(movementIdAt(_movementIds, 2));
	}

	setFrame(frame);

	if (mask == 1)
		_offX -= 35;

	odeBodySetLinearVel(_body, 0.0, odeBodyGetLinearVel(_body)[1], 0.0);
}

// CLoc3Bomber_vf8 (40B630)
int CLoc3Bomber::update(int ms) {
	CPhysicalObject::update(ms);

	if (_delay > 0) {
		_delay -= ms;
	} else if (!(_enemyFlags & 0x138)) {
		_enemyFlags |= 8;
		resetToStatics();

		if (_enemyFlags & 1) {
			playMovement(movementIdAt(_movementIds, 4), 0);
		} else {
			playMovement(movementIdAt(_movementIds, 5), 0);
			_offX -= 35;
		}
	}

	if (_enemyFlags & 8) {
		if (hasMovement()) {
			if (_delay <= 0) {
				Command *cmd = _ani->currMovement()->_curPhase->getCommand();

				if (cmd && cmd->_cmd == 17 && cmd->_messageNum == 106) {
					dropBomb();
					_delay = _attackDelayMax;
				}
			}
		} else {
			_enemyFlags &= ~8;

			if (_enemyFlags & 1) {
				startMovement(movementIdAt(_movementIds, 1));
			} else {
				startMovement(movementIdAt(_movementIds, 2));
				_offX -= 35;
			}
		}
	}

	// guard: the limit objects may be missing
	if (_leftUp && _rightDn) {
		if ((_enemyFlags & 1) && _region.getOrigin()._x < _leftUp->_region.getOrigin()._x) {
			setState(1, 2);
		} else if (_enemyFlags & 2) {
			if (_region.getOrigin()._x > _rightDn->_region.getOrigin()._x)
				setState(2, 1);
		}

		if ((_enemyFlags & 0x10000000) && _region.getOrigin()._y < _leftUp->_region.getOrigin()._y) {
			_enemyFlags = (_enemyFlags & 0xCFFFFFFF) | 0x20000000;
			odeBodySetLinearVel(_body, odeBodyGetLinearVel(_body)[0], 0.0, 0.0);
		} else if (_enemyFlags & 0x20000000) {
			if (_region.getOrigin()._y > _rightDn->_region.getOrigin()._y) {
				_enemyFlags = (_enemyFlags & 0xCFFFFFFF) | 0x10000000;
				odeBodySetLinearVel(_body, odeBodyGetLinearVel(_body)[0], 0.0, 0.0);
			}
		}
	}

	if ((_enemyFlags & 0x130) && !hasMovement()) {
		if (_enemyFlags & 0x10) {
			_enemyFlags &= ~0x10;

			if (!(_enemyFlags & 1)) {
				startMovement(movementIdAt(_movementIds, 2));
				_offX -= 35;
			} else {
				startMovement(movementIdAt(_movementIds, 1));
			}
		} else if (_enemyFlags & 0x20) {
			removeFromProject();
		}
	}

	return 0;
}

// CLoc3Bomber_vf23 (40BA80)
int CLoc3Bomber::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	LPPoint force;

	force.x = (_enemyFlags & 1) ? -(double)_forceHorz : (double)_forceHorz;
	force.y = (_enemyFlags & 0x10000000) ? -(double)_forceVert : (double)_forceVert;
	force.z = 0.0;
	setForce(force);

	return 0;
}

// CLoc3Bomber_vf6 (40BB40)
int CLoc3Bomber::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17 && cmd->_messageNum == 103)
		return takeDamage(cmd->_auxParam, 1);

	return 0;
}

// CLoc3Bomber_vf26 (40BB70)
int CLoc3Bomber::takeDamage(int damage, int type) {
	if (_enemyFlags & 0x130)
		return 0;

	_enemyFlags &= ~8;
	_delay = _attackDelayMax;
	_hitPoints -= damage;
	resetToStatics();

	if (_hitPoints > 0) {
		_enemyFlags |= 0x10;

		if (_enemyFlags & 1) {
			playMovement(movementIdAt(_movementIds, 6), 0);

			return 1;
		}

		playMovement(movementIdAt(_movementIds, 7), 0);
	} else {
		_enemyFlags |= 0x20;

		if (_enemyFlags & 1) {
			playMovement(movementIdAt(_movementIds, 8), 0);

			return 1;
		}

		playMovement(movementIdAt(_movementIds, 9), 0);
	}

	_offX -= 35;

	return 1;
}

// CLoc3Bomber_vf29 (40BC60)
int CLoc3Bomber::dropBomb() {
	CLoc3Bomb *bomb = new CLoc3Bomb(_bomb);
	WinPoint pos;

	getPosition(&pos);

	int x;

	if (_enemyFlags & 1)
		x = pos.x - 35 - _bombOffsetX;
	else
		x = pos.x + _bombOffsetX;

	bomb->setPosition(x, pos.y + _bombOffsetY);
	bomb->getPosition(&pos);
	bomb->_region.setPos(pos.x, pos.y);

	const double *vel = odeBodyGetLinearVel(_body);
	LPPoint velocity;

	velocity.x = vel[0];
	velocity.y = vel[1];
	velocity.z = 0.0;
	bomb->setVelState(velocity);
	bomb->setDirection(odeBodyGetLinearVel(_body)[0]);
	Scene_addChild(getCurrentScene(), bomb);

	return 0;
}

// CLoc3Bomber_vf9 (40BDB0)
int CLoc3Bomber::debugDraw(void *screen, WinPoint *offset) {
	CPhysicalObject::debugDraw(screen, offset);

	const WinRect rect = Region_getBoundsRect(this);

	drawText("", offset->x + rect.left, rect.top + offset->y - 10);

	return 0;
}

// ---- CLoc3Robot ----

// CLoc3Robot_ctor (40C7B0)
CLoc3Robot::CLoc3Robot() {
	_abortFrame = 4;
	_chaseTolerance = -1;
}

// CLoc3Robot_vf26 (40CEA0)
int CLoc3Robot::takeDamage(int damage, int type) {
	if (!CChasingEnemy::takeDamage(damage, type))
		return 0;

	_enemyFlags &= 0x7FFFFFFF;

	return 1;
}

// CLoc3Robot_vf8 (40C810)
int CLoc3Robot::update(int ms) {
	CCharacter::update(ms);

	if (_enemyFlags & 0x130) {
		if (_enemyFlags & 0x10) {
			if (_curFrame > _abortFrame && findChaseTarget())
				resetToStatics();

			if (!hasMovement())
				_enemyFlags &= ~0x10;
		} else if (_enemyFlags & 0x20) {
			if (!hasMovement()) {
				onDeathEnd();
				removeFromProject();
			}
		}

		return _enemyFlags;
	}

	if (_delay > 0)
		_delay -= ms;

	if (!(_enemyFlags & 8)) {
		_curTarget = _chaseTarget ? _chaseTarget : _pathTarget;

		WinPoint pos;

		getPosition(&pos);

		// guard: the target may be missing
		if (_curTarget) {
			if ((double)pos.x < _curTarget->_region.getOrigin()._x) {
				if (_enemyFlags & 1) {
					_enemyFlags = (_enemyFlags & ~3) | 2;
					resetToStatics();

					if (_enemyFlags & 0x80000000) {
						_enemyFlags &= 0x7FFFFFFF;
						playMovement(getMoveId(63, 0), 0);
					} else {
						startMovement(getMoveId(2, 0));
					}
				}

				if (!hasMovement() && (_enemyFlags & 4)) {
					if (!(_enemyFlags & 0x80000000)) {
						startMovement(getMoveId(2, 0));
					} else {
						_enemyFlags &= 0x7FFFFFFF;
						playMovement(getMoveId(63, 0), 0);
					}
				}
			} else {
				getPosition(&pos);

				if ((double)pos.x > _curTarget->_region.getOrigin()._x) {
					if (_enemyFlags & 2) {
						_enemyFlags = (_enemyFlags & ~3) | 1;
						resetToStatics();

						if (_enemyFlags & 0x80000000) {
							_enemyFlags &= 0x7FFFFFFF;
							playMovement(getMoveId(62, 0), 0);
						} else {
							startMovement(getMoveId(1, 0));
						}
					}

					if (!hasMovement() && (_enemyFlags & 4)) {
						if (!(_enemyFlags & 0x80000000)) {
							startMovement(getMoveId(1, 0));
						} else {
							_enemyFlags &= 0x7FFFFFFF;
							playMovement(getMoveId(62, 0), 0);
						}
					}
				}
			}
		}

		if (!_chaseTarget) {
			getPosition(&pos);

			if (_curTarget && _curTarget->_region.hitTest(pos.x, pos.y))
				switchPathTarget();
		}

		_enemyFlags &= ~0x40000000;
		_chaseTarget = findChaseTarget();
	}

	if (!_chaseTarget && !(_enemyFlags & 8)) {
		_enemyFlags |= 4;

		return _enemyFlags;
	}

	_enemyFlags &= ~4;

	if (_enemyFlags & 8) {
		if (!hasMovement())
			return playMovement(getMoveId((_enemyFlags & 1) ? 4 : 5, 0), 0);

		Command *cmd = _ani->currMovement()->_curPhase->getCommand();

		if (cmd && cmd->_cmd == 17 && cmd->_messageNum == 106 && _delay <= 0)
			return strike();

		return _enemyFlags;
	}

	if (canAttack()) {
		if (!hasMovement()) {
			setStatics(getMoveId(((_enemyFlags & 1) == 0) | 0xA, 0));
		} else {
			const uint16 id = _ani->currMovement()->_id;

			if (id != (uint16)getMoveId(4, 0) && id != (uint16)getMoveId(5, 0))
				resetToStatics();
		}

		if (_delay <= 0) {
			_enemyFlags |= 8;

			if (!(_enemyFlags & 0x80000000)) {
				_enemyFlags |= 0x80000000;

				return playMovement(getMoveId((_enemyFlags & 1) ? 60 : 61, 0), 0);
			}

			return playMovement(getMoveId((_enemyFlags & 1) ? 4 : 5, 0), 0);
		}

		return _delay;
	}

	_enemyFlags |= 0x40000004;

	if (hasMovement())
		return 1;

	if (_enemyFlags & 0x80000000) {
		_enemyFlags &= 0x7FFFFFFF;

		return playMovement(getMoveId((_enemyFlags & 1) ? 62 : 63, 0), 0);
	}

	return startMovement(getMoveId((_enemyFlags & 1) ? 1 : 2, 0));
}

// ---- CLoc4Sniper ----

// the ray rectangles of the snipers of location 4 (left 5148C8, right 514898, down 514870)
struct RayBox {
	double left;
	double top;
	double right;
	double bottom;
};

// set by the constructors of CLoc4Sniper and CLoc5Rocketer
static RayBox g_rayLeft;
static RayBox g_rayRight;
static RayBox g_rayDown;

static CFloatRect rayRect(const RayBox &box) {
	return CFloatRect(box.left, box.top, box.right, box.bottom);
}

// CLoc4Sniper_ctor (40D2F0)
CLoc4Sniper::CLoc4Sniper() {
	_bulletLeft._collideBits = -5;
	_bulletRight._collideBits = -5;
	g_rayLeft = { -84.0, 25.0, 32.0, 68.0 };
	g_rayRight = { -54.0, 25.0, 72.0, 68.0 };
	g_rayDown = { -54.0, -65.0, 52.0, 68.0 };
}

// CLoc4Sniper_ctorCopy (40D4F0)
CLoc4Sniper::CLoc4Sniper(const CLoc4Sniper &src) : CShooterEnemy(src) {
	_bulletLeft.assign(const_cast<void *>(static_cast<const void *>(&src._bulletLeft)));
	_bulletRight.assign(const_cast<void *>(static_cast<const void *>(&src._bulletRight)));
}

// CLoc4Sniper_clone (40D470)
CGameObject *CLoc4Sniper::clone() {
	return new CLoc4Sniper(*this);
}

// CLoc1Guard_vf5 (405710)
int CLoc4Sniper::serialize(GameVar *node, int save, int flag) {
	const int result = CShooterEnemy::serialize(node, save, flag);

	if (!flag)
		return result;

	if (save) {
		Serializable_saveMember(node, "m_BulletLeft", &_bulletLeft, flag);
		Serializable_saveMember(node, "m_BulletRight", &_bulletRight, flag);

		return result;
	}

	GameVar *left = findSubVar(node, Serializable_className("CBullet"), "m_BulletLeft");

	if (left)
		_bulletLeft.serialize(left, 0, flag);

	GameVar *right = findSubVar(node, Serializable_className("CBullet"), "m_BulletRight");

	if (right)
		_bulletRight.serialize(right, 0, flag);

	return result;
}

// CLoc4Sniper_buildRay (40DB50)
void CLoc4Sniper::buildRay() {
	buildRayBox(this);
}

// CLoc4Sniper_vf8 (40D5F0)
int CLoc4Sniper::update(int ms) {
	if (_enemyFlags & 0x30000000) {
		if (!hasMovement()) {
			if (_enemyFlags & 0x130) {
				if (_enemyFlags & 0x20) {
					removeFromProject();

					return 0;
				}
			} else {
				if (_enemyFlags & 0x10000000) {
					_region._data = (_enemyFlags & 1) ? rayRect(g_rayLeft) : rayRect(g_rayRight);
					_enemyFlags |= 0x40000000;
				} else {
					startPatrol();
					_region._data = rayRect(g_rayDown);
					_enemyFlags |= 0x80000000;
				}

				buildRay();
				_enemyFlags &= 0xCFFFFFFF;
			}
		}

		return CAnimatedObject::update(ms);
	}

	if (!(_enemyFlags & 0x130)) {
		if ((_enemyFlags & 8) && _delay > 0 && _attackDelayMax - _delay > 500 && !hasMovement()) {
			startPatrol();

			return CShooterEnemy::update(ms);
		}

		if (!(_enemyFlags & 4) && (_enemyFlags & 0x80000000) && !hasMovement()) {
			_enemyFlags |= 4;
			startWalk();
		}
	}

	return CShooterEnemy::update(ms);
}

// CLoc4Sniper_vf9 (40D770)
int CLoc4Sniper::debugDraw(void *screen, WinPoint *offset) {
	CShooterEnemy::debugDraw(screen, offset);

	const CFloatRect &box = _region._data;
	const WinRect rect = CVisibleObject_getRect(this);

	drawText(Common::String::format("left=%f,right=%f,top=%f,bottom=%f", box._left, box._right, box._top, box._bottom).c_str(),
			offset->x + rect.left, rect.top + offset->y - 30);

	return 0;
}

// CLoc4Sniper_vf32 (40D870)
int CLoc4Sniper::fireBullet() {
	return shootBullet(this, _bulletLeft, _bulletRight, true);
}

// CLoc4Sniper_vf33 (40D9C0)
int CLoc4Sniper::startAttack() {
	if (!(_enemyFlags & 0x40000000) || (_enemyFlags & 0x130)) {
		const int result = _delay;

		if (result <= 0) {
			CShooterEnemy::startAttack();
			_enemyFlags = (_enemyFlags & 0x2FFFFFFF) | 0x10000000;
			playMovement(getMoveId((_enemyFlags & 1) ? 20 : 21, 0), 0);
		}

		return result;
	}

	if (_delay <= 0)
		return CShooterEnemy::startAttack();

	return startPatrol();
}

// CLoc4Sniper_vf34 (40DA50)
int CLoc4Sniper::startPatrol() {
	if (_enemyFlags & 0x80000000) {
		if (!(_enemyFlags & 0x130)) {
			_enemyFlags |= 4;
			startWalk();
		}

		return _enemyFlags;
	}

	_enemyFlags = (_enemyFlags & 0x1FFFFFFF) | 0x20000000;

	return playMovement(getMoveId((_enemyFlags & 1) ? 22 : 23, 0), 0);
}

// CLoc4Sniper_vf26 (40DAC0)
int CLoc4Sniper::takeDamage(int damage, int type) {
	const int result = CShooterEnemy::takeDamage(damage, type);

	if (result && !(_enemyFlags & 0x20)) {
		if (_enemyFlags & 0x40000000)
			_enemyFlags &= 0xBFFFFFFF;
		else if (_enemyFlags & 0x30000000)
			_enemyFlags &= 0xCFFFFFFF;

		_enemyFlags |= 0x80000000;
		_region._data = rayRect(g_rayDown);
		buildRay();
	}

	return result;
}

// ---- CLoc4Doberman ----

// the depth below the feet where the doberman and the jumper look for a ledge to grab (514864)
static int g_ledgeReach = 36;

// CLoc4Doberman_ctor (40DDE0)
CLoc4Doberman::CLoc4Doberman() {
	_abortFrame = 2;
	g_ledgeReach = 36;
}

// CLoc4Doberman_ctorCopy (40DEB0)
CLoc4Doberman::CLoc4Doberman(const CLoc4Doberman &src) : CChasingEnemy(src) {
	_jumpPhase = src._jumpPhase;
	_abortFrame = -1;
	g_ledgeReach = 36;
}

// CLoc4Doberman_clone (40DE20)
CGameObject *CLoc4Doberman::clone() {
	return new CLoc4Doberman(*this);
}

// CLoc4Doberman_vf5 (40DF00)
int CLoc4Doberman::serialize(GameVar *node, int save, int flag) {
	CChasingEnemy::serialize(node, save, flag);

	Serializable_int(node, save, "m_cJumpPhase", _jumpPhase);
	Serializable_float(node, save, "m_fMinFlyingSpeed", _minFlyingSpeed);

	if (_minFlyingSpeed == 0.0)
		_minFlyingSpeed = 4.0f;

	return 0;
}

// CLoc4Doberman_vf13 (40DFC0)
int CLoc4Doberman::postLoad() {
	if (!CChasingEnemy::postLoad())
		return 0;

	_collideBits |= 0x10;

	return 1;
}

// CLoc4Doberman_vf21 (40E840)
int CLoc4Doberman::activate(int invId) {
	_enemyFlags &= ~0x100;

	return 1;
}

// CLoc4Doberman_vf23 (40E770)
int CLoc4Doberman::afterMove(int ms) {
	return CPhysicalObject::afterMove(ms);
}

// CLoc4Doberman_vf26 (40E780)
int CLoc4Doberman::takeDamage(int damage, int type) {
	if (!CChasingEnemy::takeDamage(damage, type))
		return 0;

	setGravityMode(1);

	if (hasMovement()) {
		_jumpPhase = 0;
		setForce(LPPoint());
		_chaseTarget = nullptr;
	}

	return 1;
}

// CLoc4Doberman_vf31 (40E9F0)
int CLoc4Doberman::canAttack() {
	return CChasingEnemy::canAttack();
}

// CLoc4Doberman_vf37 (40E860)
int CLoc4Doberman::startPathWalk() {
	if (!_curMoveId) {
		if (_enemyFlags & 1) {
			if (!_jumpPhase)
				startMovement(getMoveId(1, 0));
		} else if (!_jumpPhase) {
			startMovement(getMoveId(2, 0));
		}
	}

	return _curMoveId;
}

// CLoc4Doberman_isTargetInReach (40E970)
bool CLoc4Doberman::isTargetInReach(CGameObject *target) {
	if (!target || !(target->_flags & 1) || !(static_cast<CPhysicalObject *>(target)->_collideBits & _categoryBits))
		return false;

	const WinRect rect = CVisibleObject_getRect(static_cast<CVisibleObject *>(target));

	return rect.right - rect.left >= rect.bottom - rect.top;
}

// CLoc4Doberman_findTarget (40E8B0)
CGameObject *CLoc4Doberman::findTarget() {
	if (odeBodyGetLinearVel(_body)[1] <= 0.0)
		return nullptr;

	int x = 0;

	for (int i = 0; i < 2; i++) {
		const int y = g_ledgeReach + CVisibleObject_getRect(this).bottom;

		if (i == 0) {
			WinPoint pos;

			getPosition(&pos);
			x = pos.x;
		} else {
			x = CVisibleObject_getRect(this).left;
		}

		CGameObject *target = getCurrentScene()->findObjectInCell(x, y, nullptr, nullptr, 8);

		if (isTargetInReach(target))
			return target;
	}

	return nullptr;
}

// CLoc4Doberman_jump (40E250)
void CLoc4Doberman::jump() {
	WinPoint pos;

	if (_jumpPhase == 1) {
		if (hasMovement())
			return;

		getPosition(&pos);
		moveBodyTo(_offX + pos.x, _offY + pos.y);
		_offX = 0;
		_offY = 0;

		if (_enemyFlags & 1) {
			const double speed = -(double)_jumpVel;

			odeBodySetLinearVel(_body, speed, speed, 0.0);
			startMovement(getMoveId(25, 0));
		} else if (_enemyFlags & 2) {
			odeBodySetLinearVel(_body, (double)_jumpVel, -(double)_jumpVel, 0.0);
			startMovement(getMoveId(30, 0));
		}

		_jumpPhase = 2;
	} else if (_jumpPhase == 2) {
		const float vy = (float)odeBodyGetLinearVel(_body)[1];

		if (odeBodyGetLinearVel(_body)[1] < 0.0 && _minFlyingSpeed > fabs(vy))
			odeBodySetLinearVel(_body, odeBodyGetLinearVel(_body)[0], -(double)vy, 0.0);

		CGameObject *target = findTarget();

		if (target || (_flags & 0x10)) {
			setForce(LPPoint());
			setGravityMode(0);
			odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
			resetToStatics();

			if (target) {
				getPosition(&pos);

				const int lift = pos.y - CVisibleObject_getRect(this).bottom;
				const int y = CVisibleObject_getRect(this).top + lift - g_ledgeReach;

				getPosition(&pos);
				moveBodyTo(pos.x, y);
				playMovement(getMoveId((_enemyFlags & 1) ? 28 : 33, 0), 0);
			} else {
				_offX = 0;
				_offY = 0;
			}

			_jumpPhase = 3;
		}
	} else if (_jumpPhase == 3) {
		if (hasMovement())
			return;

		if (_offX && _offY) {
			getPosition(&pos);
			moveBodyTo(_offX + pos.x, _offY + pos.y);
			_offX = 0;
			_offY = 0;
		}

		setGravityMode(1);

		if (canAttack()) {
			// guard: the chase target may be missing
			if (_chaseTarget) {
				WinPoint targetPos;

				_enemyFlags &= ~3;
				static_cast<CPhysicalObject *>(_chaseTarget)->getPosition(&targetPos);
				getPosition(&pos);
				_enemyFlags |= (targetPos.x >= pos.x) ? 2 : 1;
			}

			_enemyFlags |= 8;
			playMovement(getMoveId((_enemyFlags & 1) ? 4 : 5, 0), 0);
			_jumpPhase = 0;
		} else if (_enemyFlags & 1) {
			if (getMoveId(1, 0)) {
				startMovement(getMoveId(1, 0));
				_jumpPhase = 0;

				return;
			}

			setStaticsOfMovement(getMoveId(4, 0));
			_offX = 0;
			_offY = 0;
			_jumpPhase = 0;
		} else {
			if (getMoveId(1, 0)) {
				startMovement(getMoveId(2, 0));
				_jumpPhase = 0;

				return;
			}

			setStaticsOfMovement(getMoveId(5, 0));
			_offX = 0;
			_offY = 0;
			_jumpPhase = 0;
		}
	}
}

// CLoc4Doberman_vf8 (40DFF0)
int CLoc4Doberman::update(int ms) {
	if (_delay > 0)
		_delay -= ms;

	if (_enemyFlags & 0x130) {
		if (_enemyFlags & 0x10) {
			if (_curFrame > _abortFrame && findChaseTarget())
				resetToStatics();

			if (!hasMovement()) {
				_enemyFlags &= ~0x10;

				if (!(_enemyFlags & 0x20))
					startMovement(getMoveId((_enemyFlags & 1) ? 1 : 2, 0));
			}
		} else if ((_enemyFlags & 0x20) && !hasMovement()) {
			removeFromProject();

			return 0;
		}

		return CCharacter::update(ms);
	}

	if (_jumpPhase) {
		jump();

		return CCharacter::update(ms);
	}

	if (!(_enemyFlags & 8)) {
		_chaseTarget = findChaseTarget();

		if (_chaseTarget) {
			WinPoint targetPos;
			WinPoint pos;

			_enemyFlags &= ~3;
			resetToStatics();
			static_cast<CPhysicalObject *>(_chaseTarget)->getPosition(&targetPos);
			getPosition(&pos);

			int movementId;

			if (targetPos.x >= pos.x) {
				_enemyFlags |= 2;
				movementId = getMoveId(29, 0);
			} else {
				_enemyFlags |= 1;
				movementId = getMoveId(24, 0);
			}

			playMovement(movementId, 0);
			_jumpPhase = 1;
		}

		return CCharacter::update(ms);
	}

	if (hasMovement()) {
		Command *cmd = _ani->currMovement()->_curPhase->getCommand();

		if (cmd && cmd->_cmd == 17 && cmd->_messageNum == 106 && _delay <= 0)
			strike();

		_enemyFlags |= 8;
	} else {
		startMovement(getMoveId((_enemyFlags & 1) ? 1 : 2, 0));
		_enemyFlags &= ~8;
	}

	return CCharacter::update(ms);
}

// ---- CLoc4Prisoner ----

// CLoc4Prisoner_ctor (40EE90)
CLoc4Prisoner::CLoc4Prisoner() {
	_abortFrame = 4;
}

// CLoc4Prisoner_ctorCopy (40EF90)
CLoc4Prisoner::CLoc4Prisoner(const CLoc4Prisoner &src) : CChasingEnemy(src) {
	_abortFrame = 4;
}

// CLoc4Prisoner_clone (40EF10)
CGameObject *CLoc4Prisoner::clone() {
	return new CLoc4Prisoner(*this);
}

// CLoc4Prisoner_vf5 (40F0D0)
int CLoc4Prisoner::serialize(GameVar *node, int save, int flag) {
	CChasingEnemy::serialize(node, save, flag);

	if (!flag)
		return 0;

	if (save) {
		Serializable_saveMember(node, "m_Nimb", &_nimb, flag);
		Serializable_saveArray(node, "m_aInventory", _inventory, flag);

		return 0;
	}

	GameVar *nimb = findSubVar(node, Serializable_className("CAnimatedObject"), "m_Nimb");

	if (nimb)
		_nimb.serialize(nimb, 0, flag);

	Serializable_loadArray(node, "m_aInventory", _inventory, flag);

	return 0;
}

// CLoc4Prisoner_vf16 (40F440)
int CLoc4Prisoner::load() {
	_nimb.load();

	return CAnimatedObject::load();
}

// CLoc4Prisoner_vf17 (40F460)
int CLoc4Prisoner::unload() {
	for (uint i = 0; i < _inventory.size(); i++)
		static_cast<CAwInvItem *>(_inventory[i])->freeImages();

	_nimb.unload();

	return 0;
}

// CLoc4Prisoner_vf13 (40F4B0)
int CLoc4Prisoner::postLoad() {
	for (uint i = 0; i < _inventory.size(); i++)
		static_cast<CAwInvItem *>(_inventory[i])->loadImages();

	_nimb.postLoad();

	return CChasingEnemy::postLoad();
}

// CLoc4Prisoner_vf18 (40F500)
int CLoc4Prisoner::draw(void *screen, const WinPoint *offset) {
	CPhysicalObject::draw(screen, offset);

	WinRect rect = Region_getBoundsRect(this);

	rect.left += offset->x;
	rect.top += offset->y;

	if (_enemyFlags & 0x80) {
		const WinPoint origin = _nimb._region.getOrigin().toIntPoint();
		WinPoint pos;
		WinPoint nimbPos;

		getPosition(&pos);
		_nimb.setPosition(pos.x + origin.x, pos.y + origin.y);
		_nimb.draw(screen, offset);
		getPosition(&pos);
		_nimb.getPosition(&nimbPos);
		_nimb.setPosition(nimbPos.x - pos.x, nimbPos.y - pos.y);
	}

	for (uint i = 0; i < _inventory.size(); i++)
		static_cast<CAwInvItem *>(_inventory[i])->startMove(screen, (int)i * 20 + rect.left, rect.top - 40);

	return _inventory.size();
}

// CLoc4Prisoner_vf8 (40F690)
int CLoc4Prisoner::update(int ms) {
	updateLinked();

	if (_enemyFlags & 0x80)
		_nimb.update(ms);

	return CChasingEnemy::update(ms);
}

// CLoc4Prisoner_vf26 (40F6D0)
int CLoc4Prisoner::takeDamage(int damage, int type) {
	int result;

	if (_enemyFlags & 0x80) {
		_enemyFlags &= ~0x80;
		result = 0;
		_delay = 0;
	} else {
		result = CChasingEnemy::takeDamage(damage, type);
	}

	// the exe calls the hero's empty slot 7 here after rand
	if (!(_enemyFlags & 0x20) && type == 6 && g_ngi->_rnd.getRandomNumber(32767) > 0x3FFF)
		Scene_getCurrentHero(getCurrentScene());

	return result;
}

// CLoc4Prisoner_vf32 (40F750)
int CLoc4Prisoner::strike() {
	// the exe calls an empty slot with the object that is found; the rest is CChasingEnemy_vf32
	return CChasingEnemy::strike();
}

// CLoc4Prisoner_vf35 (40F870)
int CLoc4Prisoner::onDeathEnd() {
	for (uint i = 0; i < _inventory.size(); i++) {
		WinPoint pos;

		getPosition(&pos);
		static_cast<CAwInvItem *>(_inventory[i])->setIconPos(pos.x, pos.y);
	}

	return _inventory.size();
}

// CLoc4Prisoner_updateLinked (40F8D0)
void CLoc4Prisoner::updateLinked() {
	for (uint i = 0; i < _inventory.size(); ++i) {
		CAwInvItem *item = static_cast<CAwInvItem *>(_inventory[i]);
		const int id = item->getId();

		if (id == 335) {
			if (_curHitpoints < _maxHitpoints) {
				_curHitpoints++;
				delete item;
				_inventory.remove_at(i);
			}
		} else if (id == 740) {
			if (!(_enemyFlags & 0x80)) {
				_enemyFlags |= 0x80;
				delete item;
				_inventory.remove_at(i);
			}
		}
	}
}

// CLoc4Prisoner_vf21 (40F9C0)
int CLoc4Prisoner::activate(int invId) {
	_enemyFlags &= ~0x100;
	resetToStatics();

	return 1;
}

// ---- CLoc4VisCntrl ----

// CLoc4VisCntrl_vf5 (4104C0)
int CLoc4VisCntrl::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	if (save) {
		Serializable_saveIntArray(node, "m_nObjectIds", _objectIds);

		return 0;
	}

	GameVar *ids = findSubVar(node, "IntArray", "m_nObjectIds");

	// guard: the node may be missing
	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_objectIds.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CLoc4VisCntrl_vf13 (410750)
int CLoc4VisCntrl::postLoad() {
	_idVis.resize(_objectIds.size());

	for (uint i = 0; i < _objectIds.size(); i++) {
		CGameObject *child = Scene_getChildById(getCurrentScene(), _objectIds[i]);

		if (child && isKindOf(child, "CVisibleObject"))
			_idVis[i] = VisibleObject_getIdVis(static_cast<CVisibleObject *>(child));
		else
			_idVis[i] = 0;
	}

	return 0;
}

// CLoc4VisCntrl_vf6 (410950)
int CLoc4VisCntrl::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != 17 || cmd->_messageNum != 36 || cmd->_param != 42)
		return 0;

	for (uint i = 0; i < _objectIds.size(); i++) {
		CGameObject *child = Scene_getChildById(getCurrentScene(), _objectIds[i]);

		if (child && isKindOf(child, "CVisibleObject") && i < _idVis.size()) {
			CVisibleObject *visible = static_cast<CVisibleObject *>(child);

			if (_idVis[i] == VisibleObject_getIdVis(visible))
				VisibleObject_setIdVis(visible, 0);
			else
				VisibleObject_setIdVis(visible, _idVis[i]);
		}
	}

	return 1;
}

// ---- CLoc5Rocketer ----

// CLoc5Rocketer_ctor (410B30)
CLoc5Rocketer::CLoc5Rocketer() {
	g_rayLeft = { -52.0, -38.0, 64.0, 58.0 };
	g_rayRight = g_rayLeft;
	g_rayDown = g_rayLeft;
}

// CLoc5Rocketer_ctorCopy (410D10): the CShooterEnemy part goes to a temporary that is destroyed
CLoc5Rocketer::CLoc5Rocketer(const CLoc5Rocketer &src) : CLoc4Sniper() {
	_rocketLeft.assign(const_cast<void *>(static_cast<const void *>(&src._rocketLeft)));
	_rocketRight.assign(const_cast<void *>(static_cast<const void *>(&src._rocketRight)));
}

// CLoc5Rocketer_clone (410C60)
CGameObject *CLoc5Rocketer::clone() {
	return new CLoc5Rocketer(*this);
}

// CLoc5Rocketer_vf5 (410E40)
int CLoc5Rocketer::serialize(GameVar *node, int save, int flag) {
	const int result = CShooterEnemy::serialize(node, save, flag);

	if (!flag)
		return result;

	if (save) {
		Serializable_saveMember(node, "m_BulletLeft", &_rocketLeft, flag);
		Serializable_saveMember(node, "m_BulletRight", &_rocketRight, flag);

		return result;
	}

	GameVar *left = findSubVar(node, Serializable_className("CVolumeBullet"), "m_BulletLeft");

	if (left)
		_rocketLeft.serialize(left, 0, flag);

	GameVar *right = findSubVar(node, Serializable_className("CVolumeBullet"), "m_BulletRight");

	if (right)
		_rocketRight.serialize(right, 0, flag);

	return result;
}

// CLoc5Rocketer_vf31 (410CC0)
int CLoc5Rocketer::loadBullets() {
	_rocketLeft.load();
	_rocketRight.load();

	return 1;
}

// CLoc5Rocketer_vf32 (410FB0)
int CLoc5Rocketer::fireBullet() {
	CVolumeBullet *bullet = nullptr;

	if (_enemyFlags & 1) {
		_bullStartX = -_bullStartX;
		bullet = new CVolumeBullet(_rocketLeft);
	} else if (_enemyFlags & 2) {
		bullet = new CVolumeBullet(_rocketRight);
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
	Scene_addChild(getCurrentScene(), bullet);

	_delay = _attackDelayMax;
	_bullStartX = ABS(_bullStartX);

	return _bullStartX;
}

// ---- CLoc5Sceleton ----

// CLoc5Sceleton_ctor (411190)
CLoc5Sceleton::CLoc5Sceleton() {
	_abortFrame = -1;
}

// CLoc5Sceleton_ctorCopy (411230)
CLoc5Sceleton::CLoc5Sceleton(const CLoc5Sceleton &src) : CChasingEnemy(src) {
	_abortFrame = -1;
}

// CLoc5Sceleton_clone (4111B0)
CGameObject *CLoc5Sceleton::clone() {
	return new CLoc5Sceleton(*this);
}

// CLoc5Sceleton_vf6 (411270)
int CLoc5Sceleton::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17 && cmd->_messageNum == 103 && cmd->_invId == 1)
		return 1;

	return CChasingEnemy::handleMessage(cmd, parId);
}

// ---- CLoc5Jumper ----

// CLoc5Jumper_ctor (411330)
CLoc5Jumper::CLoc5Jumper() {
	g_ledgeReach = 35;
	_abortFrame = 2;
}

// ---- CLoc5DelaySwitch ----

// CLoc5DelaySwitch_ctor (411420)
CLoc5DelaySwitch::CLoc5DelaySwitch() {
}

// CLoc5DelaySwitch_vf5 (411510)
int CLoc5DelaySwitch::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_bActivated", _activated);

	if (flag && save) {
		saveEvent(node, "m_Event", &_event);
	} else if (flag) {
		GameVar *event = findSubVar(node, "EXCOMMAND", "m_Event");

		if (event)
			ExCommand_initFromXml(&_event, event);
	}

	return _activated;
}

// CLoc5DelaySwitch_vf13 (411630)
int CLoc5DelaySwitch::postLoad() {
	_countdown = _delay;

	return 1;
}

// CLoc5DelaySwitch_vf6 (411660)
int CLoc5DelaySwitch::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17 && (cmd->_messageNum == 100 || cmd->_messageNum == 105)) {
		_activated = 1;

		return 1;
	}

	return 0;
}

// CLoc5DelaySwitch_vf8 (4116A0)
int CLoc5DelaySwitch::update(int ms) {
	if (_activated) {
		if (_countdown <= 0) {
			_event._excFlags &= ~2;
			getCurrentScene()->handleMessage(&_event, 0);
			_activated = 0;
			_countdown = _delay;

			return _countdown;
		}

		_countdown -= ms;

		return _countdown;
	}

	return _activated;
}

// ---- CLoc5TetrisController ----

// CLoc5TetrisController_vf5 (4118D0)
int CLoc5TetrisController::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nMaxStackHeight", _maxStackHeight);

	if (save) {
		Serializable_saveIntArray(node, "m_anSourceIds", _sourceIds);

		return 0;
	}

	GameVar *ids = findSubVar(node, "IntArray", "m_anSourceIds");

	// guard: the node may be missing
	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_sourceIds.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CLoc5TetrisController_vf13 (411B90)
int CLoc5TetrisController::postLoad() {
	_heights.clear();
	_heights.resize(_sourceIds.size());

	for (uint i = 0; i < _heights.size(); i++)
		_heights[i] = 0;

	return 1;
}

// CLoc5TetrisController_vf6 (411D40)
int CLoc5TetrisController::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17 && _id == (uint16)cmd->_parentId) {
		if (cmd->_messageNum == 100) {
			pickNextPiece();

			return 1;
		}

		if (cmd->_messageNum == 106) {
			spawnPiece();
			pickNextPiece();

			return 1;
		}
	}

	return 0;
}

// CLoc5TetrisController_postPieceCommand (411EF0)
void CLoc5TetrisController::postPieceCommand(int flag) {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = 100;

	// guard: the index of the piece may be out of the array
	if ((uint)_current < _sourceIds.size())
		cmd->_parentId = (uint16)_sourceIds[_current];

	cmd->_invId = flag ? _id : 0;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// CLoc5TetrisController_spawnPiece (411EE0)
void CLoc5TetrisController::spawnPiece() {
	postPieceCommand(0);
}

// CLoc5TetrisController_pickNextPiece (411D90)
void CLoc5TetrisController::pickNextPiece() {
	const int count = _heights.size();

	if (count <= 0)
		return;

	int checked = 0;

	for (; checked < count; checked++) {
		if (_heights[checked] < _maxStackHeight)
			break;

		if (checked == count - 1)
			return;
	}

	// rand() twice, the first value only decides a sign that never happens
	for (;;) {
		const int last = (int)_sourceIds.size() - 1;

		g_ngi->_rnd.getRandomNumber(32767);
		_current = (int)((double)g_ngi->_rnd.getRandomNumber(32767) * (double)last * 0.000030518509 + 0.5);

		// guard: the index must be inside the stacks
		if (_current < 0 || _current >= count)
			_current = 0;

		const int index = _current;

		_heights[index]++;

		if (!index || ABS(_heights[index - 1] - _heights[index]) <= 2) {
			if (last == index || ABS(_heights[index + 1] - _heights[index]) <= 2) {
				if (_heights[index] <= _maxStackHeight)
					break;
			}
		}

		_heights[index]--;
	}

	postPieceCommand(1);
}

// ---- CLoc5PairedShooterController ----

// CLoc5PairedShooterController_vf5 (412080)
int CLoc5PairedShooterController::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdFirst", _idFirst);
	Serializable_int(node, save, "m_nIdSecond", _idSecond);
	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);

	return _attackDelayMax;
}

// CLoc5PairedShooterController_fireNext (4121C0)
void CLoc5PairedShooterController::fireNext() {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = 100;
	cmd->_parentId = (cmd->_parentId & ~0xFFFF) | (uint16)_idFirst;
	cmd->_invId = 50;

	Command *copy = new Command(cmd);

	cmd->postMessage();
	copy->postMessage();
}

// CLoc5PairedShooterController_vf8 (412160)
int CLoc5PairedShooterController::update(int ms) {
	if (_countdown <= 0) {
		fireNext();

		const int second = _idSecond;

		_idSecond = _idFirst;
		_idFirst = second;
		_countdown = _attackDelayMax;

		return second;
	}

	_countdown -= ms;

	return _countdown;
}

// ---- CLoc5FinalTrigger ----

// CLoc5FinalTrigger_vf5 (412400)
int CLoc5FinalTrigger::serialize(GameVar *node, int save, int flag) {
	CDialogTrigger::serialize(node, save, flag);

	Serializable_string(node, save, "m_sOutroAviName", _outroAviName);

	return 0;
}

// CLoc5FinalTrigger_vf6 (412470)
int CLoc5FinalTrigger::handleMessage(Command *msg, int parId) {
	if (msg == &_event) {
		Command *cmd = new Command();

		cmd->_cmd = 17;
		cmd->_messageNum = 200;
		cmd->_parentId = (cmd->_parentId & ~0xFFFF) | (uint16)getCurrentScene()->getId();
		cmd->_excFlags |= 2;
		cmd->postMessage();

		return 1;
	}

	if (msg->_messageNum == 200 && _movie) {
		getProject()->enterScene(10100);
		getProject()->enterScene(6426);

		return 1;
	}

	return CDialogTrigger::handleMessage(msg, parId);
}

// CLoc5FinalTrigger_vf8 (412570)
int CLoc5FinalTrigger::update(int ms) {
	const int state = _dialog->_playing;

	if (state == 1) {
		_dialog->update();

		return 0;
	}

	if (state == 2) {
		getProject()->_lockFlag = 0;
		_movie = new CMoviePlayer(_outroAviName, 1);
		_event._excFlags &= ~2;
		_movie->_onEnd = &_event;
		getProject()->pushModal(_movie, 0);
	}

	return CHeroTrigger::update(ms);
}

} // End of namespace Lostpilots

} // End of namespace NGI
