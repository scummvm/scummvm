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
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/pecheneg.h"
#include "ngi/aw/vladimir/framework.h"

// CWalkerPecheneg, CPechenegSotnik and CPechenegGeneral: the Pechenegs with the sword

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

CSerializable *makeWalkerPecheneg() {
	return new CWalkerPecheneg();
}

CSerializable *makePechenegSotnik() {
	return new CPechenegSotnik();
}

CSerializable *makePechenegGeneral() {
	return new CPechenegGeneral();
}

// the states of the Sotnik and the General that a hit or a defence does not interrupt
static bool isBusyState(int state) {
	switch (state) {
	case kPechBirth:
	case kPechRotate:
	case kPechJumpPrepare:
	case kPechJump:
	case kPechJumpEnd:
	case kPechAttackClose:
	case kPechAttackCloseEnd:
	case kPechAttackArrowBegin:
	case kPechAttackArrowPrepare:
	case kPechAttackArrow:
	case kPechAttackArrowEnd:
	case kPechDeadBegin:
	case kPechDeadEnd:
	case kPechLoose:
		return true;

	default:
		return false;
	}
}

// ---- CWalkerPecheneg ----

// CWalkerPecheneg_ctor (412490)
CWalkerPecheneg::CWalkerPecheneg() {
}

// CWalkerPecheneg_ctorCopy (412530)
CWalkerPecheneg::CWalkerPecheneg(const CWalkerPecheneg &src) : CAbstractPecheneg(src) {
}

const ClassInfo *CWalkerPecheneg::getRuntimeClass() const {
	return findClassInfo("CWalkerPecheneg");
}

// CAbstractPecheneg_serializeAttackDescs (412560)
int CWalkerPecheneg::serialize(GameVar *node, int save, int flag) {
	return serializeAgain(node, save, flag);
}

// CWalkerPecheneg_vf6 (4124B0)
CGameObject *CWalkerPecheneg::clone() {
	return new CWalkerPecheneg(*this);
}

// CWalkerPecheneg_vf32 (412930)
int CWalkerPecheneg::setDefaults() {
	const int result = CAbstractPecheneg::setDefaults();

	_attackDescIndex = 0;

	return result;
}

// CWalkerPecheneg_tryJump (40B980), the slot of CWalkerPecheneg
int CWalkerPecheneg::tryJump() {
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

// CWalkerPecheneg_vf9 (4132D0)
int CWalkerPecheneg::update(int ms) {
	_tick--;

	if (!runStateMachine(ms) || (_atLimit && tryJump()))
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
		} else if (_canAttack) {
			startCloseAttack();
		} else if (_heroInReach && !_heroInFront && randUnit() < 0.03) {
			startRotate();
		}

		break;

	case kPechWait:
		if (!hasMovement()) {
			_guardFlag = 0;

			if (_canAttack)
				startCloseAttack();
			else
				startPatrolWalk();
		}

		break;

	default:
		_state = kPechStop;
		break;
	}

	return 0;
}

// CWalkerPecheneg_vf38 (412950)
int CWalkerPecheneg::chooseJump() {
	if (!_boundSensor)
		return 0;

	const int sceneId = getCurrentScene()->getId();
	const bool third = randUnit() < 0.3333333333333333;
	const bool quarter = randUnit() < 0.25;

	randUnit();

	if (_place[kPlaceVozvNiz] || _place[kPlaceVozvVerh]) {
		switch (sceneId) {
		case 403:
		case 404:
		case 407:
			setJumpVector(4, -2);

			return 1;

		case 405:
			if (_place[kPlaceVozvVerh] && _heroPlace[kPlaceTerassa1]
					&& ((_place[kPlaceLeft] && _facing == 0) || (_place[kPlaceRight] && _facing == 1)))
				setJumpVector(6, -5);
			else
				setJumpVector(4, -2);

			return 1;

		case 406:
			setJumpVector(5, -3);

			return 1;

		default:
			break;
		}
	}

	if (_heroDown) {
		switch (sceneId) {
		case 403:
		case 404:
			if (third)
				break;

			setJumpVector(4, -2);

			return 1;

		case 405:
			if (third)
				break;

			if (!_place[kPlaceTerassa3]) {
				setJumpVector(4, -2);
			} else if (_place[kPlaceLeft]) {
				setJumpVector(5, -3);
			} else {
				setJumpVector(6, -3);
			}

			return 1;

		case 406:
			if (!_place[kPlaceTerassa3]) {
				setJumpVector(4, -2);
			} else if (_heroPlace[kPlaceTerassa1] || _heroPlace[kPlaceVozvNiz]) {
				setJumpVector(4, -2);
			} else if (_place[kPlaceCenter] && _heroPlace[kPlaceTerassa2]
					&& ((_heroPlace[kPlaceLeft] && _facing == 0) || (_heroPlace[kPlaceRight] && _facing == 1))) {
				setJumpVector(5, -3);
			} else {
				setJumpVector(4, -2);
			}

			return 1;

		case 407:
			if (!_place[kPlaceTerassa3]) {
				if (!_place[kPlaceTerassa2])
					break;

				setJumpVector(4, -2);

				return 1;
			}

			if (_heroPlace[kPlaceTerassa1] || _heroPlace[kPlaceVozvNiz]) {
				if (_place[kPlaceLeft])
					setJumpVector(6, -4);
				else
					setJumpVector(7, -4);

				return 1;
			}

			if (_heroPlace[kPlaceTerassa2] || _heroPlace[kPlaceVozvVerh]) {
				setJumpVector(4, -2);

				return 1;
			}

			break;

		default:
			break;
		}
	}

	if (_heroInReach || !_terraceFlag)
		return 0;

	switch (sceneId) {
	case 403:
		if (!_jumpAllowed && !quarter)
			return 0;

		setJumpVector(7, -5);

		return 1;

	case 404:
		if ((!_jumpAllowed || !_heroInFront) && !quarter)
			return 0;

		setJumpVector(7, -4);

		return 1;

	case 405:
		if (!_place[kPlaceTerassa2] || ((!_jumpAllowed || !_heroInFront) && !quarter))
			return 0;

		if (_place[kPlaceLeft] || (_place[kPlaceCenter] && _facing == 0))
			setJumpVector(6, -4);
		else
			setJumpVector(7, -5);

		return 1;

	case 406:
		if (!_jumpAllowed && !quarter)
			return 0;

		setJumpVector(6, -4);

		return 1;

	case 407:
		if (!_jumpAllowed && !quarter)
			return 0;

		setJumpVector(6, -6);

		return 1;

	case 408:
		if (!_heroInFront)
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

// ---- CPechenegSotnik ----

// CPechenegSotnik_ctor (409840)
CPechenegSotnik::CPechenegSotnik() {
}

// CPechenegSotnik_ctorCopy (4098E0)
CPechenegSotnik::CPechenegSotnik(const CPechenegSotnik &src) : CWalkerPecheneg(src) {
}

const ClassInfo *CPechenegSotnik::getRuntimeClass() const {
	return findClassInfo("CPechenegSotnik");
}

// CPechenegSotnik_vf6 (409860)
CGameObject *CPechenegSotnik::clone() {
	return new CPechenegSotnik(*this);
}

// CPechenegSotnik_vf7 (409910)
int CPechenegSotnik::handleMessage(Command *msg, int parId) {
	const int result = CAbstractPecheneg::handleMessage(msg, parId);

	if (msg->_cmd == 17 && msg->_messageNum == 119) {
		tryDefend();

		return 1;
	}

	return result;
}

// CPechenegSotnik_tryDefend (409940)
void CPechenegSotnik::tryDefend() {
	if (!_heroInReach || isBusyState(_state))
		return;

	// guard: the hero is not tested
	if (!_hero)
		return;

	const int heroFlags = static_cast<CHeroBase *>(_hero)->_heroFlags;
	const bool left = _facing == 0;
	int a;
	int b;

	if (heroFlags & 1) {
		if (_facing == 0)
			return;

		a = _myRect.right;
		b = _heroRect.left;
	} else {
		if (_facing != 0)
			return;

		a = _heroRect.right;
		b = _myRect.left;
	}

	if (abs(a - b) <= 140 && randUnit() >= 0.33) {
		stopMoving();
		_guardFlag = 1;

		if (left) {
			setStatics(10088);		// ST_SOTNIK_LEFT
			playMovement(10231, 0);			// MV_SOTNIK_DEFENCE_LEFT
		} else {
			setStatics(10090);		// ST_SOTNIK_RIGHT
			playMovement(10232, 0);			// MV_SOTNIK_DEFENCE_RIGHT
		}

		_state = kPechWait;
	}
}

// ---- CPechenegGeneral ----

// CPechenegGeneral_ctor (409B30)
CPechenegGeneral::CPechenegGeneral() {
}

// CPechenegGeneral_ctorCopy (409BF0)
CPechenegGeneral::CPechenegGeneral(const CPechenegGeneral &src) : CWalkerPecheneg(src) {
}

const ClassInfo *CPechenegGeneral::getRuntimeClass() const {
	return findClassInfo("CPechenegGeneral");
}

// CPechenegGeneral_vf6 (409B50)
CGameObject *CPechenegGeneral::clone() {
	return new CPechenegGeneral(*this);
}

// CPechenegGeneral_vf32 (409BD0)
int CPechenegGeneral::setDefaults() {
	const int result = CWalkerPecheneg::setDefaults();

	_levelTolerance = 3;

	return result;
}

// CPechenegGeneral_vf7 (409C20)
int CPechenegGeneral::handleMessage(Command *msg, int parId) {
	const int result = CAbstractPecheneg::handleMessage(msg, parId);

	if (msg->_cmd == 17 && msg->_messageNum == 119) {
		if (msg->_param == 1)
			reactToAttack();

		return 1;
	}

	return result;
}

// CPechenegGeneral_reactToAttack (409C60)
void CPechenegGeneral::reactToAttack() {
	// guard: the hero is not tested before the state, the original reads it
	if (!_sameRow || !_hero)
		return;

	const int heroFlags = static_cast<CHeroBase *>(_hero)->_heroFlags;

	if (heroFlags & 1) {
		if (_facing == 0)
			return;
	} else if (_facing != 0) {
		return;
	}

	if (isBusyState(_state))
		return;

	int a;
	int b;

	if (_facing != 0) {
		a = _myRect.right;
		b = _heroRect.left;
	} else {
		a = _heroRect.right;
		b = _myRect.left;
	}

	_defenceTime = (int)((double)abs(a - b) * 0.0015151515151515152 * 15.5);
	_state = kPechDefence;
}

// CPechenegGeneral_isXInRange (40ACF0)
bool CPechenegGeneral::isXInRange(int from, int to) {
	const int left = _myRect.left;
	const int right = _myRect.right;

	return (left > from && left < to) || (right > from && right < to) || (left < from && right > to);
}

// CPechenegGeneral_calcJumpSpots (40AD60)
int CPechenegGeneral::calcJumpSpots() {
	_jumpSpotMid = 0;
	_jumpSpotLeft = 0;
	_jumpSpotRight = 0;
	_jumpSpot = 0;

	const bool lower = _place[kPlaceTerassa1] || _place[kPlaceVozvNiz];
	const bool upper = _place[kPlaceTerassa2] || _place[kPlaceVozvVerh];

	switch (_scene->getId()) {
	case 405:
		_jumpSpotLeft = (lower && isXInRange(475, 485)) || (upper && isXInRange(500, 510));
		_jumpSpotRight = (lower && isXInRange(620, 630)) || (upper && isXInRange(640, 650));
		break;

	case 406:
		_jumpSpotMid = (lower && isXInRange(552, 568)) || (upper && isXInRange(562, 578));
		break;

	case 407:
		_jumpSpotLeft = (lower && isXInRange(344, 356)) || (upper && isXInRange(419, 431));
		_jumpSpotRight = (lower && isXInRange(844, 856)) || (upper && isXInRange(769, 780));
		// the original goes on with the test of 408
		// fall through

	case 408:
		_jumpSpotMid = (lower && isXInRange(571, 591)) || (upper && isXInRange(599, 611));
		break;

	default:
		_jumpSpot = 0;
		break;
	}

	if (_jumpSpotMid || _jumpSpotLeft || _jumpSpotRight) {
		_jumpSpot = 1;

		return 1;
	}

	_jumpSpot = 0;

	return 0;
}

// CPechenegGeneral_vf38 (409D40): the labels are those of the decompile
int CPechenegGeneral::chooseJump() {
	const int sceneId = getCurrentScene()->getId();
	bool quarter;
	bool half;
	int nearVozv;

	switch (sceneId) {
	case 403:
	case 404:
	case 409:
	case 410:
		return CWalkerPecheneg::chooseJump();

	default:
		break;
	}

	randUnit();
	quarter = randUnit() < 0.25;
	half = randUnit() < 0.5;

	if (_jumpSpot && _heroUp && sceneId >= 405) {
		if (sceneId <= 407) {
			if (_place[kPlaceTerassa1]) {
				setJumpVector(0, -6);

				return 1;
			}

			if (_place[kPlaceTerassa2]
					&& ((_heroPlace[kPlaceLeft] && _jumpSpotLeft) || (_heroPlace[kPlaceRight] && _jumpSpotRight)))
				goto label26;
		} else if (sceneId == 408 && (_place[kPlaceTerassa1] || (_place[kPlaceTerassa2] && _place[kPlaceCenter]))) {
			setJumpVector(0, -6);

			return 1;
		}
	}

	if (!_boundSensor)
		return 0;

	nearVozv = _place[kPlaceVozvNiz];

	if (nearVozv == 0 && !_place[kPlaceVozvVerh])
		goto label70;

	switch (sceneId) {
	case 405:
		if (_heroUp) {
			if (nearVozv) {
label26:
				setJumpVector(0, -6);

				return 1;
			}

			if (_facing == 0 && _place[kPlaceLeft] && _heroPlace[kPlaceLeft]) {
				setJumpVector(4, -7);

				return 1;
			}

			if (_facing == 1 && _place[kPlaceRight] && _heroPlace[kPlaceRight]) {
				setJumpVector(4, -7);

				return 1;
			}

label70:
			if (!_heroInReach && _terraceFlag) {
				switch (sceneId) {
				case 405:
					if (!_place[kPlaceTerassa2])
						break;

					if (_heroUp) {
						if (_place[kPlaceLeft] || _place[kPlaceRight]) {
							setJumpVector(7, -5);

							return 1;
						}

						if (_place[kPlaceCenter])
							return 0;
					}

					if (!half)
						break;

					setJumpVector(7, -5);

					return 1;

				case 406:
					if (!_jumpAllowed && !quarter)
						break;

					setJumpVector(6, -4);

					return 1;

				case 407:
					if (!_place[kPlaceTerassa2] || (!_jumpAllowed && !quarter))
						break;

					setJumpVector(6, -6);

					return 1;

				case 408:
					if (!_heroInFront)
						break;

					if (_place[kPlaceTerassa3] && _heroPlace[kPlaceTerassa3]) {
						if (_place[kPlaceLeft])
							setJumpVector(6, -6);
						else
							setJumpVector(8, -6);

						return 1;
					}

					if (_place[kPlaceTerassa2] && _heroPlace[kPlaceTerassa2]) {
						setJumpVector(10, -4);

						return 1;
					}

					if (_place[kPlaceTerassa3] && _heroPlace[kPlaceCenter]
							&& (_heroPlace[kPlaceTerassa2] || _heroPlace[kPlaceVozvVerh])) {
						setJumpVector(5, -5);

						return 1;
					}

					break;

				default:
					break;
				}
			}

			switch (sceneId) {
			case 405:
				if (_heroDown) {
					if (!_place[kPlaceTerassa3])
						goto label65;

					if (_place[kPlaceLeft])
						setJumpVector(5, -3);
					else
						setJumpVector(6, -3);

					return 1;
				}

				if (!_heroPlace[kPlaceTerassa3] || !_place[kPlaceTerassa3])
					return 0;

				if (_place[kPlaceLeft])
					setJumpVector(5, -3);
				else
					setJumpVector(6, -3);

				return 1;

			case 406:
				if (!_place[kPlaceTerassa3]) {
					setJumpVector(4, -2);

					return 1;
				}

				if (_heroPlace[kPlaceTerassa1] || _heroPlace[kPlaceVozvNiz]) {
					setJumpVector(4, -2);

					return 1;
				}

				if (_place[kPlaceCenter] && _heroPlace[kPlaceTerassa2]
						&& ((_heroPlace[kPlaceLeft] && _facing == 0) || (_heroPlace[kPlaceRight] && _facing == 1))) {
					setJumpVector(5, -3);

					return 1;
				}

				if (!_place[kPlaceTerassa2] || !_place[kPlaceCenter])
					return 0;

				if ((_myPos.x < 600 && _facing == 0) || (_myPos.x > 600 && _facing == 1)) {
					setJumpVector(6, -3);

					return 1;
				}

				return 0;

			case 407:
				if (!_heroDown)
					return 0;

				if (!_place[kPlaceTerassa3]) {
					if (!_place[kPlaceTerassa2])
						return 0;

					setJumpVector(4, -2);

					return 1;
				}

				if (_heroPlace[kPlaceTerassa1] || _heroPlace[kPlaceVozvNiz]) {
					if (_place[kPlaceLeft])
						setJumpVector(6, -4);
					else
						setJumpVector(7, -4);

					return 1;
				}

				if (!_heroPlace[kPlaceTerassa2] && !_heroPlace[kPlaceVozvVerh])
					return 0;

				goto label144;

			case 408:
				setJumpVector(4, -2);

				return 1;

			default:
				return 0;
			}
		}

		if (_place[kPlaceVozvVerh] && _heroPlace[kPlaceTerassa1]
				&& ((_place[kPlaceLeft] && _facing == 0) || (_place[kPlaceRight] && _facing == 1))) {
			setJumpVector(6, -5);

			return 1;
		}

label144:
		setJumpVector(4, -2);

		return 1;

	case 406:
		if (!_heroUp) {
			setJumpVector(4, -2);

			return 1;
		}

		if (_place[kPlaceCenter] || (_place[kPlaceTerassa2] && _place[kPlaceLeft])) {
			setJumpVector(0, -6);

			return 1;
		}

		if (_place[kPlaceRight] && _place[kPlaceTerassa2] && _facing == 1) {
			setJumpVector(4, -6);

			return 1;
		}

		goto label70;

	case 407:
		if (!_heroUp) {
label65:
			setJumpVector(4, -2);

			return 1;
		}

		if (nearVozv) {
			setJumpVector(0, -6);

			return 1;
		}

		if (!_place[kPlaceVozvVerh])
			goto label70;

		if ((_place[kPlaceLeft] && _heroPlace[kPlaceLeft] && _facing == 0)
				|| (_place[kPlaceRight] && _heroPlace[kPlaceRight] && _facing == 1))
			setJumpVector(5, -6);
		else
			setJumpVector(4, -2);

		return 1;

	case 408:
		if (_heroUp)
			setJumpVector(0, -6);
		else
			setJumpVector(4, -2);

		return 1;

	default:
		goto label70;
	}
}

// CPechenegGeneral_vf39 (40AC60)
int CPechenegGeneral::tryJump() {
	switch (_state) {
	case kPechStop:
	case kPechRotate:
	case kPechJumpPrepare:
	case kPechJump:
	case kPechJumpEnd:
	case kPechAttackClose:
	case kPechAttackCloseEnd:
	case kPechAttackArrowBegin:
	case kPechAttackArrowPrepare:
	case kPechAttackArrow:
	case kPechAttackArrowEnd:
	case kPechDefence:
	case kPechDeadBegin:
	case kPechDeadEnd:
	case kPechLoose:
		return 0;

	default:
		return CWalkerPecheneg::tryJump();
	}
}

// CPechenegGeneral_vf9 (40AFD0)
int CPechenegGeneral::update(int ms) {
	_tick--;

	int result = runStateMachine(ms);

	if (!result || (_atLimit && tryJump()))
		return result;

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
		} else if (!_jumpAllowed || _heroInFront || randUnit() >= 0.3) {
			if (_canAttack) {
				startCloseAttack();
			} else if (calcJumpSpots() && chooseJump()) {
				startJumpPrepare();
			}
		} else {
			startRotate();
		}

		break;

	case kPechWait:
		if (hasMovement())
			return result;

		_guardFlag = 0;

		if (_canAttack)
			startCloseAttack();
		else
			startPatrolWalk();

		break;

	case kPechDefence:
		if (--_defenceTime < 0) {
			startCloseAttack();
			_defenceTime = 1000;
		}

		return result;

	default:
		_state = kPechStop;
		break;
	}

	return result;
}

} // End of namespace Vladimir

} // End of namespace NGI
