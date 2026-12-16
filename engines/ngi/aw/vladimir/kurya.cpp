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
#include "ngi/aw/vladimir/bosses.h"
#include "ngi/aw/vladimir/framework.h"

// CPechenegKurya: the boss of the level 4, he teleports and comes back to life

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makePechenegKurya() {
	return new CPechenegKurya();
}

// the class record (CreateObject 40B170)
const ClassInfo kPechenegKuryaClass = {
	"CPechenegKurya", 2152, 0x40b170, &makePechenegKurya, "CWalkerPecheneg"
};

// the places where Kurya appears again (CPechenegKurya_vf32 40B670)
static const int kAppearSpots[5][2] = {
	{ 300, 360 }, { 940, 360 }, { 885, 525 }, { 400, 720 }, { 650, 720 }
};

// the movement roles of the death and the ids of the objects of the level
enum {
	kRoleDieLeft = 8,
	kRoleDieRight = 9,
	kIdTeleportB = 12024,
	kIdTeleportA = 12025,
	kIdResurrectFire = 12026
};

// a message of the boss to the scene
static void postMessage(int messageNum, int id) {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = messageNum;
	cmd->_param = id;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// CPechenegKurya_ctor (40B200)
CPechenegKurya::CPechenegKurya() {
	CPechenegKurya::setDefaults();
}

// CPechenegKurya_ctorCopy (40B310)
CPechenegKurya::CPechenegKurya(const CPechenegKurya &src) : CWalkerPecheneg(src) {
	CPechenegKurya::setDefaults();

	_lifeCount = src._lifeCount;
	_resurrections = src._resurrections;
	_lifeWait = src._lifeCount;
	_portalCountMax = src._portalCountMax;
	_goHeroX = src._goHeroX;
	_afterResurrection = src._afterResurrection;
}

const ClassInfo *CPechenegKurya::getRuntimeClass() const {
	return &kPechenegKuryaClass;
}

// CPechenegKurya_vf6 (40B260)
CGameObject *CPechenegKurya::clone() {
	return new CPechenegKurya(*this);
}

// CPechenegKurya_vf32 (40B670)
int CPechenegKurya::setDefaults() {
	_lifeCount = 1;
	_lifeWait = 1;
	_attackDescIndex = 0;
	_resurrections = 3;
	_closeAttackRange = 45;
	_portalCountMax = 10;
	_afterResurrection = 0;

	for (int i = 0; i < 5; i++) {
		_spot[i].x = kAppearSpots[i][0];
		_spot[i].y = kAppearSpots[i][1];
	}

	return 0;
}

// CPechenegKurya_findTeleportA (40B3C0)
void CPechenegKurya::findTeleportA() {
	_teleportA = nullptr;

	CScene *scene = getCurrentScene();

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (isKindOf(child, "CEvilTeleportController") && child->getId() == kIdTeleportA) {
			_teleportA = static_cast<CEvilTeleportController *>(child);

			break;
		}
	}
}

// CPechenegKurya_findResurrectFire (40B430)
void CPechenegKurya::findResurrectFire() {
	_fire = nullptr;

	CScene *scene = getCurrentScene();

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (isKindOf(child, "CRessurectFire") && child->getId() == kIdResurrectFire) {
			_fire = static_cast<CAnimatedObject *>(child);

			break;
		}
	}
}

// CPechenegKurya_findTeleportB (40B4A0)
void CPechenegKurya::findTeleportB() {
	_goHeroX = -1;
	_teleportB = nullptr;

	CScene *scene = getCurrentScene();

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (isKindOf(child, "CEvilTeleportController") && child->getId() == kIdTeleportB) {
			_teleportB = static_cast<CEvilTeleportController *>(child);
			_goHeroX = _teleportB->_rgnTeleport.getTopLeft().x;

			break;
		}
	}
}

// CPechenegKurya_findKryvzha (40B540)
void CPechenegKurya::findKryvzha() {
	_kryvzha = nullptr;

	CScene *scene = getCurrentScene();

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (isKindOf(child, "CLoc8Kryvzha")) {
			_kryvzha = static_cast<CLoc8Kryvzha *>(child);

			break;
		}
	}
}

// CPechenegKurya_vf14 (40B5A0)
int CPechenegKurya::postLoad() {
	if (!CAbstractPecheneg::postLoad())
		return 0;

	findResurrectFire();
	findKryvzha();
	findTeleportA();
	findTeleportB();

	_resurrectionsLeft = _resurrections;

	postMessage(639, _id);

	return 1;
}

// CPechenegKurya_startGoHero (40B710)
void CPechenegKurya::startGoHero() {
	if (_myPos.x < _goHeroX && !_facing) {
		startRotate();

		return;
	}

	if (_myPos.x > _goHeroX && _facing == 1) {
		startRotate();

		return;
	}

	_state = kPechGoHeroBegin;
}

// CPechenegKurya_startTeleportOut (40B750)
void CPechenegKurya::startTeleportOut() {
	_state = kPechGoHeroProcess;
	stopMoving();
	setPosition(10, 10);
	chooseTeleportSpot();
	_portalCount = _portalCountMax;

	// guard: the portal is found by the scene
	if (_teleportA)
		_teleportA->open(_targetX, _targetY);
}

// CPechenegKurya_finishTeleport (40B7B0)
void CPechenegKurya::finishTeleport() {
	setPosition(_targetX, _targetY);

	// guard: the portal is found by the scene
	if (_teleportA)
		_teleportA->close();

	startPatrolWalk();
}

// CPechenegKurya_vf38 (40B7E0)
int CPechenegKurya::chooseJump() {
	if (!_boundSensor)
		return 0;

	if (!_heroInReach && _heroInFront && _terraceFlag) {
		if (_place[kPlaceTerassa3] && _heroPlace[kPlaceTerassa3]) {
			setJumpVector(5, -6);

			return 1;
		}

		if (_place[kPlaceTerassa2] && _heroPlace[kPlaceTerassa2]) {
			setJumpVector(10, -4);

			return 1;
		}

		if (_place[kPlaceTerassa3] && _heroPlace[kPlaceCenter]
				&& (_heroPlace[kPlaceTerassa2] || _heroPlace[kPlaceVozvVerh])) {
			setJumpVector(4, -3);

			return 1;
		}
	}

	if ((_afterResurrection || _heroPlace[kPlaceTerassa1]) && (_place[kPlaceTerassa2] || _place[kPlaceTerassa3])) {
		setJumpVector(4, -2);

		return 1;
	}

	return 0;
}

// CPechenegKurya_vf9 (40B9D0)
int CPechenegKurya::update(int ms) {
	_tick--;

	if (!_kryvzha)
		findKryvzha();

	if (!_teleportA)
		findTeleportA();

	if (!_teleportB)
		findTeleportB();

	if (!_fire)
		findResurrectFire();

	if (_state < kPechRessurectBegin || _state > kPechGoHeroProcess) {
		if (!runStateMachine(ms))
			return 0;
	} else {
		CCharacter::update(ms);
		sense();
	}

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
		} else if (!_atLimit || !tryJump()) {
			if ((_sameRow || _jumpAllowed) && !_heroInFront)
				startRotate();
			else if (_canAttack)
				startCloseAttack();
			else if (_place[kPlaceTerassa1] && _heroRect.bottom < 620 && _afterResurrection)
				startGoHero();
		}

		break;

	case kPechWait:
		if (hasMovement())
			return 0;

		if (_canAttack)
			startCloseAttack();
		else
			startPatrolWalk();

		break;

	case kPechRessurectBegin:
		if (!hasMovement()) {
			// guard: the boss Kryvzha is found by the scene
			if (_kryvzha)
				_kryvzha->chooseCorner();

			_state = kPechRessurectBeginWaitK;
		}

		break;

	case kPechRessurectBeginWaitK:
	case kPechRessurectIdleWaitK:
		break;

	case kPechRessurectBeginEvil:
		// guard: the fire is found by the scene
		if (_fire && !_fire->hasMovement()) {
			_fire->setPosition(1100, 400);
			setPosition(100, 100);
			setGravityMode(0);
			_lifeWait = _lifeCount;
			_state = kPechRessurectIdle;
		}

		break;

	case kPechRessurectIdle:
		if (--_lifeWait < 0) {
			// guard: the boss Kryvzha is found by the scene
			if (_kryvzha)
				_kryvzha->moveTo(10, 10);

			if (_resurrectionsLeft - 1 == _resurrections && _teleportB)
				_teleportB->open(403, 700);

			_state = kPechRessurectIdleWaitK;
		}

		break;

	case kPechRessurectEndEvil:
		if (_fire && !_fire->hasMovement()) {
			_fire->setPosition(1100, 400);
			setGravityMode(1);

			if (_kryvzha)
				_kryvzha->moveTo(10, 10);

			postMessage(639, _id);
			startPatrolWalk();
		}

		break;

	case kPechGoHeroBegin:
		if (_heroInReach || _jumpAllowed || _heroRect.bottom > 620)
			startPatrolWalk();

		if (_place[kPlaceTerassa1] && ABS(_myPos.x - _goHeroX) < 10)
			startTeleportOut();

		break;

	case kPechGoHeroProcess:
		if (_teleportA && _teleportA->isFullyOpen())
			finishTeleport();

		break;

	case kPechGoHeroEnd:
		_state = kPechPatrol;
		break;

	default:
		_state = kPechStop;
		break;
	}

	return 0;
}

// CPechenegKurya_startResurrection (40BF00)
void CPechenegKurya::startResurrection() {
	_afterResurrection = 1;
	stopMoving();

	if (_heroPos.x >= _myPos.x) {
		_facing = 1;
		playMovement(getMoveId(kRoleDieRight, 0), 0);
	} else {
		_facing = 0;
		playMovement(getMoveId(kRoleDieLeft, 0), 0);
	}

	CAwModalObject *scene = getCurrentSceneEntry();

	if (scene) {
		Command cmd;

		cmd._param = _id;
		cmd._cmd = 17;
		cmd._messageNum = 640;
		cmd._excFlags &= ~2;
		scene->handleMessage(&cmd, 0);
	}

	const int left = _resurrections--;

	if (left <= 0) {
		_deathTimer = _deathDelay;
		_state = kPechDeadBegin;
		_collideBits &= ~1;
		_categoryBits = 1;

		// guard: the boss Kryvzha is found by the scene
		if (_kryvzha)
			_kryvzha->moveToAndStart(-100, -100);
	} else {
		if (left == 1)
			postMessage(133, _id);

		_state = kPechRessurectBegin;
		_curHitpoints = _maxHitpoints;
	}
}

// CPechenegKurya_vf25 (40C0B0)
int CPechenegKurya::takeDamage(int damage, int type) {
	switch (_state) {
	case kPechRessurectBegin:
	case kPechRessurectBeginWaitK:
	case kPechRessurectBeginEvil:
	case kPechRessurectIdle:
	case kPechRessurectIdleWaitK:
	case kPechRessurectEndEvil:
	case kPechDeadBegin:
	case kPechDeadEnd:
		return 0;

	default:
		break;
	}

	_curHitpoints -= damage;

	if (_curHitpoints <= 0)
		startResurrection();

	return 1;
}

// CPechenegKurya_calcTeleportTarget (40C130)
void CPechenegKurya::calcTeleportTarget(int a2, int a3) {
	if (a3 == -1) {
		if (_heroPos.x <= a2) {
			_facing = 0;
			_targetX = _heroRect.right + 70;
		} else {
			_facing = 1;
			_targetX = _heroRect.left - 40;
		}

		return;
	}

	if (_heroPos.x <= a2) {
		_facing = 0;
		_targetX = a3 + a2;
	} else {
		_facing = 1;
		_targetX = a2 - a3;
	}
}

// CPechenegKurya_chooseTeleportSpot (40C1C0)
void CPechenegKurya::chooseTeleportSpot() {
	_targetX = 300;
	_targetY = 360;

	if (_heroPlace[kPlaceTerassa3]) {
		_targetY = 360;

		if (_heroPlace[kPlaceLeft])
			calcTeleportTarget(325, -1);

		if (_heroPlace[kPlaceCenter])
			calcTeleportTarget(605, 10);

		if (_heroPlace[kPlaceRight])
			calcTeleportTarget(905, -1);
	}

	if (_heroPlace[kPlaceTerassa2] || _heroPlace[kPlaceVozvVerh]) {
		_targetY = 540;

		if (_heroPlace[kPlaceLeft])
			calcTeleportTarget(275, -1);

		if (_heroPlace[kPlaceCenter])
			calcTeleportTarget(592, 15);

		if (_heroPlace[kPlaceRight])
			calcTeleportTarget(911, -1);
	}

	if (_heroPlace[kPlaceTerassa1] || _heroPlace[kPlaceVozvNiz]) {
		_targetY = 720;
		calcTeleportTarget(600, -1);
	}
}

// CPechenegKurya_chooseAppearSpot (40C2D0)
void CPechenegKurya::chooseAppearSpot() {
	CGameObject *hero = Scene_getCurrentHero(getCurrentScene());
	WinPoint pos;

	pos.x = 0;
	pos.y = 0;

	// guard: the original reads the hero without a test
	if (hero)
		hero->getPosition(&pos);

	if (pos.x <= 600) {
		_facing = 0;
		setStatics(5258);

		if (randCoin()) {
			if (randCoin())
				setPosition(_spot[1].x, _spot[1].y);
			else
				setPosition(_spot[2].x, _spot[2].y);
		} else {
			setPosition(_spot[4].x, _spot[4].y);
		}
	} else {
		_facing = 1;
		setStatics(5260);

		if (randCoin())
			setPosition(_spot[0].x, _spot[0].y);
		else
			setPosition(_spot[3].x, _spot[3].y);
	}
}

// CPechenegKurya_vf7 (40C3C0)
int CPechenegKurya::handleMessage(Command *msg, int parId) {
	const int result = CAbstractPecheneg::handleMessage(msg, parId);

	if (msg->_cmd != 17)
		return result;

	if (msg->_messageNum == 103) {
		takeDamage(msg->_auxParam, msg->_invId);

		return 1;
	}

	if (msg->_messageNum != 121)
		return result;

	if (_state == kPechRessurectBeginWaitK) {
		WinPoint pos;

		getPosition(&pos);

		// guard: the fire is found by the scene
		if (_fire) {
			_fire->setPosition(pos.x, pos.y);
			_fire->playMovement(611, 0);
		}

		_state = kPechRessurectBeginEvil;
	} else if (_state == kPechRessurectIdleWaitK) {
		chooseAppearSpot();

		WinPoint pos;

		getPosition(&pos);

		if (_fire) {
			_fire->setPosition(pos.x, pos.y);
			_fire->playMovement(611, 0);
		}

		_state = kPechRessurectEndEvil;
	}

	return result;
}

} // End of namespace Vladimir

} // End of namespace NGI
