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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/bears.h"
#include "ngi/aw/vladimir/framework.h"

// CLoc5Bear, CLoc5BearBullet9 and CLoc5BearProtected: the bears of the level 5

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeLoc5Bear() {
	return new CLoc5Bear();
}

static CSerializable *makeLoc5BearBullet9() {
	return new CLoc5BearBullet9();
}

static CSerializable *makeLoc5BearProtected() {
	return new CLoc5BearProtected();
}

// the class records (CreateObject 416D60, 417960 and 417D60)
const ClassInfo kLoc5BearClass = {
	"CLoc5Bear", 2120, 0x416d60, &makeLoc5Bear, "CPecheneg"
};

const ClassInfo kLoc5BearBullet9Class = {
	"CLoc5BearBullet9", 2120, 0x417960, &makeLoc5BearBullet9, "CLoc5Bear"
};

const ClassInfo kLoc5BearProtectedClass = {
	"CLoc5BearProtected", 2752, 0x417d60, &makeLoc5BearProtected, "CLoc5Bear"
};

// the movements of the arrow and of the alternative attack (CLoc5Bear_vf43 417860)
enum {
	kMoveArrowLeft = 5304,
	kMoveArrowRight = 5305,
	kSoundGuard = 5876
};

// the roles of the stand and of the walk (CLoc5Bear_vf34 4178B0, vf35 417910)
enum {
	kRoleStandLeft = 10,
	kRoleStandRight = 11,
	kRoleWalkLeft = 12,
	kRoleWalkRight = 13
};

// ---- CLoc5Bear ----

// CLoc5Bear_ctor (416DE0)
CLoc5Bear::CLoc5Bear() {
	CLoc5Bear::setDefaults();
}

// CLoc5Bear_copyCtor (416EB0)
CLoc5Bear::CLoc5Bear(const CLoc5Bear &src) : CPecheneg(src) {
	CLoc5Bear::setDefaults();

	_altDelayMax = src._altDelayMax;
	_altDelay = src._altDelayMax;
	_arrowDelayMax = src._arrowDelayMax;
	_arrowDelay = src._arrowDelayMax;
	_firstSloBall = src._firstSloBall;
	_secondSloBall = src._secondSloBall;
	_thridSloBall = src._thridSloBall;
	_model = src._model;
}

const ClassInfo *CLoc5Bear::getRuntimeClass() const {
	return &kLoc5BearClass;
}

// CLoc5Bear_clone (416E30)
CGameObject *CLoc5Bear::clone() {
	return new CLoc5Bear(*this);
}

// CLoc5Bear_vf32 (416F90)
int CLoc5Bear::setDefaults() {
	const int result = CShooterPecheneg::setDefaults();

	_model = kBearSimple;
	_altDelayMax = 660;
	_closeAttackRange = 75;
	_altAttack = 0;

	return result;
}

// CLoc5Bear_vf5 (417170)
int CLoc5Bear::serialize(GameVar *node, int save, int flag) {
	serializeAgain(node, save, flag);

	Serializable_int(node, save, "m_nAltAttackDelayMax", _altDelayMax);
	Serializable_int(node, save, "m_nArrowAttackDelayMax", _arrowDelayMax);

	if (flag) {
		Serializable_point(node, save, "m_ptFirstSloBall", _firstSloBall);
		Serializable_point(node, save, "m_ptSecondSloBall", _secondSloBall);
		Serializable_point(node, save, "m_ptThridSloBall", _thridSloBall);
	}

	Serializable_int(node, save, "m_nModel", _model);

	return 0;
}

// CLoc5Bear_vf14 (417440)
int CLoc5Bear::postLoad() {
	if (!CAbstractPecheneg::postLoad())
		return 0;

	_altDelay = _altDelayMax;

	return 1;
}

// CLoc5Bear_vf38 (416FF0)
int CLoc5Bear::chooseJump() {
	if (_model == kBearBullet9) {
		if (_heroInReach) {
			if (_place[kPlaceTerassa3] && _terraceFlag) {
				setJumpVector(6, -5);

				return 1;
			}

			if (_place[kPlaceTerassa2] && _boundSensor) {
				setJumpVector(4, -2);

				return 1;
			}
		}
	} else {
		if (_heroDown && _boundSensor) {
			setJumpVector(4, -2);

			return 1;
		}

		if (_place[kPlaceTerassa3] && _heroPlace[kPlaceTerassa3]) {
			setJumpVector(6, -5);

			return 1;
		}
	}

	return 0;
}

// slot 39 of the bear is CWalkerPecheneg_vf39 (40B980)
int CLoc5Bear::tryJump() {
	if (_heroInReach) {
		if (_heroInFront)
			return 0;
	} else if (chooseJump()) {
		startJumpPrepare();

		return 1;
	}

	steer();

	return 1;
}

// CLoc5Bear_vf41 (417820)
int CLoc5Bear::senseDiagonal() {
	if (_heroInFront && _heroDown && _altDelay <= 0) {
		_diagonalSensor = 1;

		return 1;
	}

	_diagonalSensor = 0;

	return 0;
}

// CLoc5Bear_vf45 (4177D0)
int CLoc5Bear::pickDiagonalAttack() {
	_attackFlags = 0;

	if (!_facing)
		_attackFlags = 113;

	if (_facing == 1)
		_attackFlags = 114;

	if (_attackFlags) {
		_altAttack = 1;
		startArrowBegin();
	}

	return _attackFlags;
}

// CLoc5Bear_vf43 (417860)
void CLoc5Bear::startArrowPrepare() {
	stopMoving();

	if (_attackFlags & 1)
		playMovement(kMoveArrowLeft, 0);

	if (_attackFlags & 2)
		playMovement(kMoveArrowRight, 0);

	_state = kPechAttackArrowPrepare;
}

// CLoc5Bear_vf34 (4178B0)
void CLoc5Bear::stopMoving() {
	if (_state != kPechJump && _state != kPechJumpPrepare) {
		if (!_facing)
			setStatics(getMoveId(kRoleStandLeft, 0));
		else
			setStatics(getMoveId(kRoleStandRight, 0));
	}

	CAbstractPecheneg::stopMoving();
}

// CLoc5Bear_vf35 (417910)
void CLoc5Bear::startPatrolWalk() {
	if (_facing)
		setStatics(getMoveId(kRoleWalkRight, 0));
	else
		setStatics(getMoveId(kRoleWalkLeft, 0));

	CAbstractPecheneg::startPatrolWalk();
}

// CLoc5Bear_vf9 (417470)
int CLoc5Bear::update(int ms) {
	_arrowDelay--;
	_tick--;
	_altDelay--;

	if (!runStateMachine(ms))
		return 0;

	const bool atRight = _myRect.right > 924 && _facing == 1;
	const bool atLeft = _myRect.left < 276 && !_facing;

	if ((!_atLimit && !atLeft && !atRight) || !tryJump()) {
		senseStraight();
		senseDiagonal();

		switch (_state) {
		case kPechStop:
			if (_canAttack)
				startCloseAttack();
			else
				startPatrolWalk();

			break;

		case kPechPatrol:
			if (_justRotated) {
				_justRotated = 0;
				startPatrolWalk();

				break;
			}

			if (_canAttack) {
				startCloseAttack();

				return 0;
			}

			if (_model == kBearProtected) {
				if (_heroInFront || ((!_sameRow || _place[kPlaceTerassa2]) && !_heroInReach))
					return 0;
			} else if (_model == kBearBullet9) {
				if (!_heroInReach || _heroInFront || _arrowDelay >= 0) {
					chooseAttack();

					return 0;
				}
			} else if ((!_heroInReach || _heroInFront || (_arrowDelay >= 0 && _tick >= 0))
					&& (chooseAttack() || !_sameRow || _heroInFront || randUnit() >= 0.5)) {
				return 0;
			}

			startRotate();
			break;

		case kPechAttackArrowBegin:
			startArrowPrepare();
			break;

		case kPechAttackArrowPrepare:
			runAttack(_altAttack ? 2 : 0);
			break;

		case kPechAttackArrow:
			if (!hasMovement())
				startWaitHero();

			break;

		case kPechAttackArrowEnd:
			if (!hasMovement())
				startPatrolWalk();

			break;

		default:
			_state = kPechStop;
			break;
		}
	}

	return 0;
}

// the state 13 of CLoc5Bear_vf9 (417470): description 2 is the alternative attack
void CLoc5Bear::runAttack(int index) {
	// guard: the original reads the description without a test
	if ((int)_attackDescs.size() <= index)
		return;

	WinPoint pos;

	getPosition(&pos);

	if (!CAttackDescription_attack(_attackDescs[index], _attackFlags, &pos, getCurPhaseIndex()))
		return;

	_state = kPechAttackArrow;

	if (index == 2)
		_altDelay = _altDelayMax;
	else
		_arrowDelay = _arrowDelayMax;
}

// ---- CLoc5BearBullet9 ----

// CLoc5BearBullet9_ctor (4179F0)
CLoc5BearBullet9::CLoc5BearBullet9() {
	CLoc5BearBullet9::setDefaults();
}

// CLoc5BearBullet9_copyCtor (417AC0)
CLoc5BearBullet9::CLoc5BearBullet9(const CLoc5BearBullet9 &src) : CLoc5Bear(src) {
}

const ClassInfo *CLoc5BearBullet9::getRuntimeClass() const {
	return &kLoc5BearBullet9Class;
}

// CLoc5BearBullet9_clone (417A40)
CGameObject *CLoc5BearBullet9::clone() {
	return new CLoc5BearBullet9(*this);
}

// CLoc5BearBullet9_vf32 (417AF0)
int CLoc5BearBullet9::setDefaults() {
	const int result = CLoc5Bear::setDefaults();

	_model = kBearBullet9;

	return result;
}

// CLoc5BearBullet9_vf9 (417B10)
int CLoc5BearBullet9::update(int ms) {
	_arrowDelay--;
	_tick--;
	_altDelay--;

	if (!runStateMachine(ms))
		return 0;

	const bool atRight = _myRect.right > 924 && _facing == 1;
	const bool atLeft = _myRect.left < 276 && !_facing;

	if ((!_atLimit && !atLeft && !atRight) || !tryJump()) {
		_straightSensor = _myPos.x > 500 && _myPos.x < 700 && _arrowDelay < 0;
		_diagonalSensor = 0;

		switch (_state) {
		case kPechStop:
			if (_canAttack)
				startCloseAttack();
			else
				startPatrolWalk();

			break;

		case kPechPatrol:
			if (_justRotated) {
				_justRotated = 0;
				startPatrolWalk();
			} else if (_canAttack) {
				startCloseAttack();
			} else if (!_heroInReach || _heroInFront || _arrowDelay >= 0) {
				chooseAttack();
			} else {
				startRotate();
			}

			break;

		case kPechAttackArrowBegin:
			startArrowPrepare();
			break;

		case kPechAttackArrowPrepare:
			// guard: the original reads the description without a test
			if (!_attackDescs.empty()) {
				WinPoint pos;

				getPosition(&pos);

				if (CAttackDescription_attack(_attackDescs[0], _attackFlags, &pos, getCurPhaseIndex()))
					_state = kPechAttackArrow;
			}

			break;

		case kPechAttackArrow:
			if (!hasMovement()) {
				_arrowDelay = _arrowDelayMax;
				_altDelay = _altDelayMax;
				startPatrolWalk();
			}

			break;

		default:
			_state = kPechStop;
			break;
		}
	}

	return 0;
}

// ---- CLoc5BearProtected ----

// CLoc5BearProtected_ctor (417E00)
CLoc5BearProtected::CLoc5BearProtected() {
}

// CLoc5BearProtected_copyCtor (417ED0)
CLoc5BearProtected::CLoc5BearProtected(const CLoc5BearProtected &src) : CLoc5Bear(src) {
	_pathGoBullet.assign(const_cast<CPathGoBullet *>(&src._pathGoBullet));
	_bulletDelayMax = src._bulletDelayMax;
}

const ClassInfo *CLoc5BearProtected::getRuntimeClass() const {
	return &kLoc5BearProtectedClass;
}

// CLoc5BearProtected_clone (417E50)
CGameObject *CLoc5BearProtected::clone() {
	return new CLoc5BearProtected(*this);
}

// CLoc5BearProtected_vf32 (418200)
int CLoc5BearProtected::setDefaults() {
	const int result = CLoc5Bear::setDefaults();

	_model = kBearProtected;

	return result;
}

// CLoc5BearProtected_vf5 (417FB0)
int CLoc5BearProtected::serialize(GameVar *node, int save, int flag) {
	CLoc5Bear::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_PathGoBullet", &_pathGoBullet, flag, "CPathGoBullet");
		else
			Serializable_loadMember(node, "m_PathGoBullet", &_pathGoBullet, flag);
	}

	Serializable_int(node, save, "m_nBulletDelayMax", _bulletDelayMax);
	Serializable_int(node, save, "m_nCountBulletMax", _countBulletMax);

	return 0;
}

// CLoc5BearProtected_vf14 (418380)
int CLoc5BearProtected::postLoad() {
	if (!CLoc5Bear::postLoad())
		return 0;

	_countBulletMax = 5;
	_bulletDelayMax = 110;
	spawnBullet();

	return 1;
}

// CLoc5BearProtected_canFire (418220)
bool CLoc5BearProtected::canFire() {
	int count = 0;
	CScene *scene = getCurrentScene();

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (isKindOf(child, "CPathGoBullet") && static_cast<CPathGoBullet *>(child)->_target == this)
			count++;
	}

	return _bulletDelay <= 0 && count <= _countBulletMax;
}

// CLoc5BearProtected_spawnBullet (4182A0)
void CLoc5BearProtected::spawnBullet() {
	WinPoint pos;

	getPosition(&pos);

	CPathGoBullet *bullet = static_cast<CPathGoBullet *>(createObject(_pathGoBullet.getRuntimeClass()->name));

	// guard: the class of the template must be known
	if (!bullet)
		return;

	bullet->assign(&_pathGoBullet);
	bullet->setPosition(pos.x, pos.y);
	bullet->_startX = pos.x;
	bullet->_startY = pos.y;
	bullet->_region.setPos(pos.x, pos.y);

	LPPoint force;

	force.x = 0;
	force.y = 0;
	force.z = 0;
	bullet->setForce(force);

	bullet->_target = this;
	getCurrentScene()->addChild(bullet);

	_bulletDelay = _bulletDelayMax;
}

// CLoc5BearProtected_vf25 (4180F0)
int CLoc5BearProtected::takeDamage(int damage, int type) {
	if (_guardFlag) {
		startSound(kSoundGuard, 0);
		_guardFlag = 0;

		return 0;
	}

	const bool onScreen = _myRect.right > 200 && _myRect.left < 1000;

	if (_state == kPechDeadBegin || _state == kPechDeadEnd || !onScreen)
		return 0;

	_curHitpoints -= damage;

	if (_curHitpoints > 0) {
		startHit();

		return 1;
	}

	CScene *scene = getCurrentScene();

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (isKindOf(child, "CPathGoBullet")) {
			CPathGoBullet *bullet = static_cast<CPathGoBullet *>(child);

			if (bullet->_target == this && !bullet->getState())
				bullet->explode(nullptr);
		}
	}

	startDeath();

	return 1;
}

// CLoc5BearProtected_vf9 (4183B0)
int CLoc5BearProtected::update(int ms) {
	_arrowDelay--;
	_tick--;
	_bulletDelay--;
	_altDelay--;
	_straightSensor = 0;
	_diagonalSensor = 0;

	if (!runStateMachine(ms))
		return 0;

	const bool atRight = _myRect.right > 924 && _facing == 1;
	const bool atLeft = _myRect.left < 276 && !_facing;

	if ((_atLimit || atLeft || atRight) && tryJump())
		return 0;

	switch (_state) {
	case kPechStop:
		if (_canAttack)
			startCloseAttack();
		else
			startPatrolWalk();

		break;

	case kPechPatrol:
		if (_justRotated) {
			_justRotated = 0;
			startPatrolWalk();

			break;
		}

		if (canFire())
			spawnBullet();

		if (_canAttack)
			startCloseAttack();
		else if (!_heroInFront && ((_sameRow && !_place[kPlaceTerassa2]) || _heroInReach))
			startRotate();

		break;

	default:
		_state = kPechStop;
		break;
	}

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
