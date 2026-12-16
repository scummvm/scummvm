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
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/pecheneg.h"
#include "ngi/aw/vladimir/framework.h"

// CShooterPecheneg and CPecheneg: the Pechenegs with the crossbow

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

CSerializable *makeShooterPecheneg() {
	return new CShooterPecheneg();
}

CSerializable *makePecheneg() {
	return new CPecheneg();
}

// CShooterPecheneg_ctor (411090)
CShooterPecheneg::CShooterPecheneg() {
	CShooterPecheneg::setDefaults();
}

// CShooterPecheneg_ctorCopy (411160)
CShooterPecheneg::CShooterPecheneg(const CShooterPecheneg &src) : CAbstractPecheneg(src) {
	CShooterPecheneg::setDefaults();

	_arrowDelayMax = src._arrowDelayMax;
	_arrowDelay = src._arrowDelayMax;
}

const ClassInfo *CShooterPecheneg::getRuntimeClass() const {
	return findClassInfo("CShooterPecheneg");
}

// CAbstractPecheneg_serializeAttackDescs (412560)
int CShooterPecheneg::serialize(GameVar *node, int save, int flag) {
	return serializeAgain(node, save, flag);
}

// CShooterPecheneg_vf6 (4110E0)
CGameObject *CShooterPecheneg::clone() {
	return new CShooterPecheneg(*this);
}

// CShooterPecheneg_vf32 (4111E0)
int CShooterPecheneg::setDefaults() {
	_attackDescIndex = 1;
	_arrowDelayMax = 20;
	_arrowDelay = 20;
	_unusedReset = 0;
	_unusedSensor = 0;
	_arrowStarted = 0;

	return 0;
}

// CShooterPecheneg_vf43 (411210)
void CShooterPecheneg::startArrowPrepare() {
	stopMoving();

	if (_attackFlags & 0x10) {
		if (_attackFlags & 1)
			playMovement(10009, 0);	// MV_PECHENEG_ATTACK_LEFT_CROSSBOW

		if (_attackFlags & 2) {
			playMovement(10011, 0);	// MV_PECHENEG_ATTACK_RIGHT_CROSSBOW
			_state = kPechAttackArrowPrepare;

			return;
		}
	} else {
		if (_attackFlags & 0x20) {
			if (_attackFlags & 1)
				playMovement(10013, 0);	// MV_PECHENEG_ATTACK_UP_LEFT_CROSSBOW

			if (_attackFlags & 2)
				playMovement(10015, 0);	// MV_PECHENEG_ATTACK_UP_RIGHT_CROSSBOW
		}

		if (_attackFlags & 0x40) {
			if (_attackFlags & 1)
				playMovement(10017, 0);	// MV_PECHENEG_ATTACK_DOWN_LEFT_CROSSBOW

			if (_attackFlags & 2)
				playMovement(10019, 0);	// MV_PECHENEG_ATTACK_DOWN_RIGHT_CROSSBOW
		}
	}

	_state = kPechAttackArrowPrepare;
}

// CShooterPecheneg_vf44 (4112D0)
int CShooterPecheneg::pickStraightAttack() {
	_attackFlags = _isMegaPecheneg ? (_facing != 0) + 113 : (_facing != 0) + 17;

	if (_arrowStarted)
		startArrowPrepare();
	else
		startArrowBegin();

	return _attackFlags;
}

// CShooterPecheneg_vf45 (411340)
int CShooterPecheneg::pickDiagonalAttack() {
	_attackFlags = 0;

	if (_isMegaPecheneg) {
		_attackFlags = (_facing != 0) + 113;
	} else {
		if (_facing == 0) {
			if (_heroDown)
				_attackFlags = 65;

			if (_heroUp)
				_attackFlags = 33;
		}

		if (_facing == 1) {
			if (_heroDown)
				_attackFlags = 66;

			if (_heroUp)
				_attackFlags = 34;
		}
	}

	if (_attackFlags) {
		if (_arrowStarted)
			startArrowPrepare();
		else
			startArrowBegin();
	}

	return _attackFlags;
}

// CShooterPecheneg_startWaitHero (4113F0)
void CShooterPecheneg::startWaitHero() {
	_arrowDelay = randomRange(_arrowDelayMax + 5, _arrowDelayMax - 5);
	_state = kPechWaitHero;
	_waitFrames = randomRange(54, 6);
}

// CShooterPecheneg_vf42 (411430)
void CShooterPecheneg::startArrowBegin() {
	stopMoving();
	_arrowStarted = 1;

	if (_facing != 0)
		playMovement(10036, 0);	// MV_PECHENEG_CHANGE_SWORLD_TO_CROSSBOW_RIGHT
	else
		playMovement(10033, 0);	// MV_PECHENEG_CHANGE_SWORLD_TO_CROSSBOW_LEFT

	_prevState = _state;
	_state = kPechAttackArrowBegin;
}

// CShooterPecheneg_endWaiting (411490)
void CShooterPecheneg::endWaiting() {
	if (hasMovement())
		_ani->_animExFlag = 0;

	_state = kPechWait;
}

// CShooterPecheneg_vf40 (4114C0)
int CShooterPecheneg::senseStraight() {
	_straightSensor = _sameRow && _heroInFront && _arrowDelay <= 0;

	return _straightSensor;
}

// CShooterPecheneg_vf41 (411500)
int CShooterPecheneg::senseDiagonal() {
	_diagonalSensor = 0;

	if (_myPos.y == _heroPos.y || _straightSensor || !_heroInFront || _arrowDelay > 0)
		return 0;

	const double slope = fabs((double)(_myPos.x - _heroPos.x) / (double)(_myPos.y - _heroPos.y));

	_diagonalSensor = !(slope > 1.3 || slope < 0.7);

	return _diagonalSensor;
}

// CShooterPecheneg_chooseAttack (4115A0)
int CShooterPecheneg::chooseAttack() {
	if (randUnit() > 0.85)
		return 0;

	if (_straightSensor) {
		pickStraightAttack();

		return 1;
	}

	if (!_diagonalSensor)
		return 0;

	pickDiagonalAttack();

	return 1;
}

// CShooterPecheneg_chooseArrowAttack (4115F0)
int CShooterPecheneg::chooseArrowAttack() {
	if (_isMegaPecheneg) {
		startArrowPrepare();

		return 0;
	}

	if (_arrowDelay > 0)
		return _arrowDelay;

	_attackFlags = 0;

	if (_straightSensor)
		_attackFlags = (_facing != 0) + 17;

	if (_diagonalSensor) {
		if (_facing == 0) {
			if (_heroDown)
				_attackFlags = 65;

			if (_heroUp)
				_attackFlags = 33;
		}

		if (_facing == 1) {
			if (_heroDown)
				_attackFlags = 66;

			if (_heroUp)
				_attackFlags = 34;
		}
	}

	if (_attackFlags) {
		startArrowPrepare();

		return 0;
	}

	startWaitHero();

	return 0;
}

// CShooterPecheneg_vf38 (4116C0)
int CShooterPecheneg::chooseJump() {
	if (!_boundSensor)
		return 0;

	const int sceneId = getCurrentScene()->getId();

	randUnit();

	const bool quarter = randUnit() < 0.25;

	randUnit();

	if (_place[kPlaceVozvNiz] || _place[kPlaceVozvVerh]) {
		switch (sceneId) {
		case 403:
		case 404:
		case 405:
		case 407:
			setJumpVector(4, -2);

			return 1;

		case 406:
			setJumpVector(5, -3);

			return 1;

		default:
			break;
		}
	}

	if (_heroInReach) {
		switch (sceneId) {
		case 403:
		case 404:
			if (_terraceFlag)
				setJumpVector(7, -5);
			else
				setJumpVector(4, -2);

			return 1;

		case 405:
			if (_place[kPlaceTerassa3]) {
				if (_place[kPlaceLeft])
					setJumpVector(5, -3);
				else
					setJumpVector(6, -3);
			} else if (_terraceFlag) {
				if (_place[kPlaceLeft])
					setJumpVector(6, -5);
				else
					setJumpVector(7, -5);
			} else {
				setJumpVector(4, -2);
			}

			return 1;

		case 406:
			if (_place[kPlaceTerassa3] && !_heroPlace[kPlaceTerassa1] && !_heroPlace[kPlaceVozvNiz]) {
				setJumpVector(4, -2);

				return 1;
			}

			if (!_place[kPlaceTerassa2] || !_place[kPlaceCenter]) {
				setJumpVector(4, -2);

				return 1;
			}

			if ((_myPos.x < 600 && _facing == 0) || (_myPos.x > 600 && _facing == 1)) {
				setJumpVector(6, -3);

				return 1;
			}

			return 0;

		case 407:
			if (_place[kPlaceTerassa3] && randCoin()) {
				if (_place[kPlaceLeft])
					setJumpVector(6, -4);
				else
					setJumpVector(7, -4);
			} else {
				setJumpVector(4, -2);
			}

			return 1;

		default:
			break;
		}
	}

	if (_sameRow || !_terraceFlag)
		return 0;

	switch (sceneId) {
	case 403:
		if (!quarter)
			return 0;

		setJumpVector(7, -5);

		return 1;

	case 404:
		if (!quarter)
			return 0;

		setJumpVector(7, -4);

		return 1;

	case 405:
		if (!_place[kPlaceTerassa2] || !quarter)
			return 0;

		if (_place[kPlaceLeft] || (_place[kPlaceCenter] && _facing == 0))
			setJumpVector(6, -4);
		else
			setJumpVector(7, -5);

		return 1;

	case 406:
		if (!_place[kPlaceTerassa2] || !_place[kPlaceCenter]) {
			setJumpVector(6, -4);

			return 1;
		}

		if ((_myPos.x < 600 && _facing == 0) || (_myPos.x > 600 && _facing == 1)) {
			setJumpVector(6, -3);

			return 1;
		}

		return 0;

	case 407:
		if (!_place[kPlaceTerassa2])
			return 0;

		setJumpVector(6, -6);

		return 1;

	case 408:
		if (_heroInReach || !_heroInFront)
			return 0;

		if (_place[kPlaceTerassa3] && _heroPlace[kPlaceTerassa3]) {
			setJumpVector(5, -6);

			return 1;
		}

		if (_place[kPlaceTerassa2] && _heroPlace[kPlaceTerassa2]) {
			setJumpVector(10, -4);

			return 1;
		}

		if (!_place[kPlaceTerassa3] || !_heroPlace[kPlaceCenter]
				|| (!_heroPlace[kPlaceTerassa2] && !_heroPlace[kPlaceVozvVerh]))
			return 0;

		setJumpVector(4, -3);

		return 1;

	default:
		return 0;
	}
}

// CShooterPecheneg_vf39 (412020)
int CShooterPecheneg::tryJump() {
	if (_heroInReach && _heroInFront)
		return 0;

	if (chooseJump())
		startJumpPrepare();
	else
		steer();

	return 1;
}

// CShooterPecheneg_vf9 (412070)
int CShooterPecheneg::update(int ms) {
	_tick--;
	_arrowDelay--;

	int result = runStateMachine(ms);

	if (!result || (_atLimit && tryJump()))
		return result;

	senseStraight();
	senseDiagonal();

	switch (_state) {
	case kPechStop:
		if (!_canAttack)
			startPatrolWalk();
		else
			startCloseAttack();

		break;

	case kPechPatrol:
		if (_justRotated) {
			_justRotated = 0;
			startPatrolWalk();
		} else if (_heroInReach && _heroInFront && _arrowDelay > 0) {
			endWaiting();
		} else if (!_sameRow || _outOfRange || _heroInFront || (_arrowDelay >= 0 && _tick >= 0) || randUnit() >= 0.02) {
			if (_canAttack)
				startCloseAttack();
			else
				chooseAttack();
		} else {
			startRotate();
		}

		break;

	case kPechWait:
		if (hasMovement()) {
			if (_canAttack) {
				startCloseAttack();
			} else if (!chooseAttack() && (!_heroInReach || !_heroInFront)) {
				startPatrolWalk();
			}
		} else {
			stopMoving();
			setStatics(getMoveId(_facing != 0 ? 102 : 103, 0));
		}

		break;

	case kPechWaitHero:
		if (_waitFrames-- >= 0) {
			if (_canAttack)
				startCloseAttack();
			else
				chooseAttack();
		} else {
			if (_arrowStarted) {
				setForceX(0.0);
				playMovement(_facing != 0 ? 10042 : 10039, 0);	// MV_PECHENEG_CHANGE_CROSSBOW_TO_SWORLD_*
				_state = kPechAttackArrowEnd;
			}

			// the original sets the state to WAIT in both cases
			_state = kPechWait;
		}

		break;

	case kPechAttackArrowBegin:
		if (!hasMovement())
			chooseArrowAttack();

		break;

	case kPechAttackArrowPrepare:
		// guard: the description is not tested
		if (!_attackDescs.empty()) {
			WinPoint pos;

			getPosition(&pos);

			if (CAttackDescription_attack(_attackDescs[0], _attackFlags, &pos, getCurPhaseIndex()))
				_state = kPechAttackArrow;
		}

		break;

	case kPechAttackArrow:
		if (!hasMovement())
			startWaitHero();

		break;

	case kPechAttackArrowEnd:
		if (!hasMovement()) {
			if (_prevState == kPechWait)
				endWaiting();
			else
				startPatrolWalk();
		}

		break;

	default:
		_state = kPechStop;
		break;
	}

	return result;
}

// ---- CPecheneg ----

// CPecheneg_ctor (4096E0)
CPecheneg::CPecheneg() {
}

// CPecheneg_ctorCopy (409780)
CPecheneg::CPecheneg(const CPecheneg &src) : CShooterPecheneg(src) {
}

const ClassInfo *CPecheneg::getRuntimeClass() const {
	return findClassInfo("CPecheneg");
}

// CPecheneg_vf6 (409700)
CGameObject *CPecheneg::clone() {
	return new CPecheneg(*this);
}

} // End of namespace Vladimir

} // End of namespace NGI
