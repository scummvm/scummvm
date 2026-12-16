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

#include "common/textconsole.h"
#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/vladimir/pecheneg.h"
#include "ngi/aw/vladimir/framework.h"

// CEnemyCharacter and CAbstractPecheneg: the base of the Pechenegs

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

// the force that startMoveStatic and startMoveRole leave alone
static const double kKeepForce = 3.4028234663852886e38;

// the movement roles of CAbstractPecheneg_roleMovement
enum {
	kRoleWalkLeft = 1,
	kRoleWalkRight = 2,
	kRoleHitLeft = 6,
	kRoleHitRight = 7,
	kRoleDieLeft = 8,
	kRoleDieRight = 9,
	kRoleStatics = 12,
	kRoleCloseAttackLeft = 16,
	kRoleCloseAttackRight = 17,
	kRoleJumpPrepareLeft = 24,
	kRoleJumpLeft = 25,
	kRoleJumpEndLeft = 26,
	kRoleJumpPrepareRight = 29,
	kRoleJumpRight = 30,
	kRoleJumpEndRight = 31,
	kRoleRotateLeft = 100,
	kRoleRotateRight = 101
};

// rand_unit (40CB80)
double randUnit() {
	return (double)g_ngi->_rnd.getRandomNumber(32767) * 0.00003051850947599719;
}

// rand_coin (40CBA0)
bool randCoin() {
	return randUnit() < 0.5;
}

// the makers of the classes in pecheneg_shooter.cpp and pecheneg_walker.cpp
CSerializable *makeShooterPecheneg();
CSerializable *makePecheneg();
CSerializable *makeWalkerPecheneg();
CSerializable *makePechenegSotnik();
CSerializable *makePechenegGeneral();

static CSerializable *makeEnemyCharacter() {
	return new CEnemyCharacter();
}

static CSerializable *makeAbstractPecheneg() {
	return new CAbstractPecheneg();
}

const ClassInfo g_classInfosPecheneg[kPechenegClassCount] = {
	{ "CEnemyCharacter", 720, 0x405EB0, &makeEnemyCharacter, "CCharacter" },
	{ "CAbstractPecheneg", 2048, 0x40CBC0, &makeAbstractPecheneg, "CCharacter" },
	{ "CShooterPecheneg", 2080, 0x411010, &makeShooterPecheneg, "CAbstractPecheneg" },
	{ "CPecheneg", 2080, 0x409640, &makePecheneg, "CShooterPecheneg" },
	{ "CWalkerPecheneg", 2048, 0x4123F0, &makeWalkerPecheneg, "CAbstractPecheneg" },
	{ "CPechenegSotnik", 2048, 0x4097B0, &makePechenegSotnik, "CWalkerPecheneg" },
	{ "CPechenegGeneral", 2072, 0x409AA0, &makePechenegGeneral, "CWalkerPecheneg" }
};

// ---- CEnemyCharacter ----

// CEnemyCharacter_ctor (405F40)
CEnemyCharacter::CEnemyCharacter() {
}

// CEnemyCharacter_ctorCopy (406070)
CEnemyCharacter::CEnemyCharacter(const CEnemyCharacter &src) : CCharacter(src) {
	_enemyFlags = src._enemyFlags;
	_patrolX = src._patrolX;
	_patrolY = src._patrolY;
	_attackDescIds = src._attackDescIds;
	_curAttack = src._curAttack;
	_timer = src._timer;
}

const ClassInfo *CEnemyCharacter::getRuntimeClass() const {
	return findClassInfo("CEnemyCharacter");
}

// CEnemyCharacter_vf5 (4063E0)
int CEnemyCharacter::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);

	if (save) {
		Serializable_saveIntArray(node, "m_aAttackDescIds", _attackDescIds);

		return 0;
	}

	// guard: the original reads the child list of a missing node
	GameVar *ids = findSubVar(node, "INTARRAY", "m_aAttackDescIds");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_attackDescIds.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CEnemyCharacter_vf6 (405FF0)
CGameObject *CEnemyCharacter::clone() {
	return new CEnemyCharacter(*this);
}

// CEnemyCharacter_vf7 (410B10), the message of every Pecheneg class
int CEnemyCharacter::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17 || msg->_messageNum != 103)
		return 0;

	takeDamage(msg->_auxParam, msg->_invId);

	return 1;
}

// CEnemyCharacter_vf14 (4066C0)
int CEnemyCharacter::postLoad() {
	if (!CCharacter::postLoad())
		return 0;

	CScene *scene = getCurrentScene();

	if (!scene || !isKindOf(scene, "CVladimirScene"))
		return 0;

	CVladimirScene *level = static_cast<CVladimirScene *>(scene);

	for (uint i = 0; i < _attackDescIds.size(); i++) {
		CSerializable *description = level->findDataById(_attackDescIds[i]);

		if (!description || !isKindOf(description, "CAttackDescription"))
			return 0;

		_attackDescs.push_back(description);
	}

	return 1;
}

// CEnemyCharacter_vf9 (406790)
int CEnemyCharacter::update(int ms) {
	CCharacter::update(ms);

	_timer -= ms;

	if (_enemyFlags & 0x20) {
		if (!hasMovement())
			removeFromProject();

		return 0;
	}

	if (isAttacking()) {
		if (!hasMovement()) {
			endAttack();

			return 0;
		}

		WinPoint pos;

		getPosition(&pos);

		// guard: the attack index is not tested
		if (_curAttack < 0 || _curAttack >= (int)_attackDescs.size())
			return 0;

		return CAttackDescription_attack(_attackDescs[_curAttack], getAttackFlags(&pos), &pos, getCurPhaseIndex());
	}

	if (canAttack())
		startAttack();

	return 0;
}

// CEnemyCharacter_vf23 (406870)
int CEnemyCharacter::afterMove(int ms) {
	if (!(_enemyFlags & 4))
		return CPhysicalObject::afterMove(ms);

	if (isAtPatrolTarget()) {
		stopWalking();

		return CPhysicalObject::afterMove(ms);
	}

	if (isPastPatrolTarget()) {
		startPatrolWalk();

		return CPhysicalObject::afterMove(ms);
	}

	int speed = _goForce;

	if (_enemyFlags & 1)
		speed = -speed;

	const double *vel = odeBodyGetLinearVel(_body);

	odeBodyAddForce(_body, ((double)speed - vel[0]) * 100.0, 0.0, 0.0);

	return CPhysicalObject::afterMove(ms);
}

// CEnemyCharacter_vf10 (406950): the circle of the patrol target is not drawn
int CEnemyCharacter::debugDraw(void *surface, WinPoint *offset) {
	CCharacter::debugDraw(surface, offset);

	WinPoint pos;

	getPosition(&pos);
	vrtLine(14446135, 0x5FFF5FFF, offset->x + pos.x, offset->y + pos.y, offset->x + _patrolX, offset->y + _patrolY);

	return 0;
}

// CEnemyCharacter_vf25 (406A00)
int CEnemyCharacter::takeDamage(int damage, int type) {
	_curHitpoints -= damage;

	if (_curHitpoints <= 0) {
		const int role = 8 | (~_enemyFlags & 1);

		_flags &= ~1;
		_enemyFlags = (_enemyFlags & ~0x24) | 0x20;
		setGravityMode(0);
		resetToStatics();
		playMovement(getMoveId(role, 0), 0);
	}

	return 1;
}

// CEnemyCharacter_vf32 (4FB030): pure in the original
int CEnemyCharacter::getAttackFlags(const WinPoint *pos) {
	return 0;
}

// CEnemyCharacter_vf33 (406BD0)
bool CEnemyCharacter::isAttacking() {
	return (_enemyFlags & 8) != 0;
}

// CEnemyCharacter_vf34 (4FB030): pure in the original
bool CEnemyCharacter::canAttack() {
	return false;
}

// CEnemyCharacter_vf35 (406BE0)
void CEnemyCharacter::startAttack() {
	stop();
	resetToStatics();

	// guard: the attack index is not tested
	if (_curAttack >= 0 && _curAttack < (int)_attackDescs.size())
		playMovement(CAttackDescription_getMoveId(_attackDescs[_curAttack], getAttackFlags(nullptr)), 0);

	_enemyFlags = (_enemyFlags & ~0xC) | 8;
}

// CEnemyCharacter_vf36 (406A80)
void CEnemyCharacter::stopWalking() {
	_enemyFlags &= ~4;
	resetToStatics();
	stop();
}

// CEnemyCharacter_vf37 (406AA0)
void CEnemyCharacter::endAttack() {
	_enemyFlags &= ~8;
	startPatrolWalk();
}

// CEnemyCharacter_startPatrolWalk (406AC0)
void CEnemyCharacter::startPatrolWalk() {
	WinPoint pos;

	_enemyFlags &= ~3;
	getPosition(&pos);

	const int direction = pos.x <= _patrolX ? 2 : 1;

	_enemyFlags |= direction;
	_enemyFlags |= 4;
	startMovement(getMoveId(direction, 0));
}

// CEnemyCharacter_isAtPatrolTarget (406B30)
bool CEnemyCharacter::isAtPatrolTarget() {
	WinPoint pos;

	getPosition(&pos);

	return abs(pos.x - _patrolX) < 10;
}

// CEnemyCharacter_isPastPatrolTarget (406B60)
bool CEnemyCharacter::isPastPatrolTarget() {
	WinPoint pos;

	getPosition(&pos);

	return (pos.x > _patrolX && (_enemyFlags & 2)) || (pos.x < _patrolX && (_enemyFlags & 1));
}

// ---- CAbstractPecheneg ----

// CAbstractPecheneg_ctor (40CC40)
CAbstractPecheneg::CAbstractPecheneg() {
	for (int i = 0; i < kPlaceCount; i++) {
		_place[i] = 0;
		_heroPlace[i] = 0;
	}

	CAbstractPecheneg::setDefaults();
}

// CAbstractPecheneg_ctorCopy (40CD80)
CAbstractPecheneg::CAbstractPecheneg(const CAbstractPecheneg &src) : CCharacter(src) {
	for (int i = 0; i < kPlaceCount; i++) {
		_place[i] = 0;
		_heroPlace[i] = 0;
	}

	CAbstractPecheneg::setDefaults();

	_walkForce = src._walkForce;
	_unusedParamA = src._unusedParamA;
	_unusedParamB = src._unusedParamB;
	_closeAttackRange = src._closeAttackRange;
	_edgeMargin = src._edgeMargin;
	_levelTolerance = src._levelTolerance;
	_sameRowRange = src._sameRowRange;
	_deathDelay = src._deathDelay;
	_isMegaPecheneg = src._isMegaPecheneg;
	_jumpStartPhase = src._jumpStartPhase;
	_tick = src._tick;
	_attackDescIds = src._attackDescIds;

	for (uint i = 0; i < src._helperData.size(); i++)
		_helperData.push_back(CHKVHelperData_clone(src._helperData[i]));
}

// CAbstractPecheneg_dtorBody (40D270)
CAbstractPecheneg::~CAbstractPecheneg() {
	for (uint i = 0; i < _helperData.size(); i++)
		delete _helperData[i];
}

const ClassInfo *CAbstractPecheneg::getRuntimeClass() const {
	return findClassInfo("CAbstractPecheneg");
}

// CAbstractPecheneg_vf6 (40CD00)
CGameObject *CAbstractPecheneg::clone() {
	return new CAbstractPecheneg(*this);
}

// CAbstractPecheneg_vf32 (40D0F0)
int CAbstractPecheneg::setDefaults() {
	_curHitpoints = _maxHitpoints;
	_walkForce = 3;
	_unusedParamA = 17;
	_unusedParamB = 15;
	_closeAttackRange = 5;
	_edgeMargin = 15;
	_levelTolerance = 10;
	_sameRowRange = 30;
	_deathDelay = 30;
	_guardFlag = 0;
	_justRotated = 0;
	_jumpStartPhase = 2;
	_state = kPechBirth;
	_attackFlags = 0;
	_unusedReset = 0;
	_attackDescIndex = 1;

	return 0;
}

// CAbstractPecheneg_vf5 (40D380)
int CAbstractPecheneg::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	Serializable_int(node, save, "m_nCloseAttackRange", _closeAttackRange);
	Serializable_int(node, save, "m_bIsMegaPecheneg", _isMegaPecheneg);

	if (save) {
		Serializable_saveIntArray(node, "m_aAttackDescIds", _attackDescIds);
	} else {
		// guard: the original reads the child list of a missing node
		GameVar *ids = findSubVar(node, "INTARRAY", "m_aAttackDescIds");

		if (ids) {
			for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
				_attackDescIds.push_back(child->getAttrAsInt("nId"));
		}
	}

	if (flag) {
		if (save) {
			Serializable_saveArray(node, "m_aAttackDescs", _attackDescs, flag);
			Serializable_saveArray(node, "m_aHelperData", _helperData, flag);
		} else {
			Serializable_loadArray(node, "m_aAttackDescs", _attackDescs, flag);
			Serializable_loadArray(node, "m_aHelperData", _helperData, flag);
		}
	}

	return 0;
}

// CWalkerPecheneg_vf5 (412560) after the serialize above: the ids and the descriptions once more
int CAbstractPecheneg::serializeAgain(GameVar *node, int save, int flag) {
	CAbstractPecheneg::serialize(node, save, flag);

	if (save) {
		Serializable_saveIntArray(node, "m_aAttackDescIds", _attackDescIds);
	} else {
		GameVar *ids = findSubVar(node, "INTARRAY", "m_aAttackDescIds");

		if (ids) {
			for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
				_attackDescIds.push_back(child->getAttrAsInt("nId"));
		}
	}

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aAttackDescs", _attackDescs, flag);
		else
			Serializable_loadArray(node, "m_aAttackDescs", _attackDescs, flag);
	}

	return 0;
}

// CAbstractPecheneg_vf14 (40D180)
int CAbstractPecheneg::postLoad() {
	if (!CCharacter::postLoad())
		return 0;

	_scene = static_cast<CVladimirScene *>(getCurrentScene());

	if (!_scene)
		return 0;

	_sceneLeft = _scene->_topLeftX;
	_sceneRight = _sceneLeft + 800;
	_sceneTop = _scene->_topLeftY;
	_sceneBottom = _sceneTop + 600;

	for (uint i = 0; i < _attackDescIds.size(); i++) {
		CSerializable *description = _scene->findDataById(_attackDescIds[i]);

		if (!description || !isKindOf(description, "CAttackDescription"))
			return 0;

		_attackDescs.push_back(description);
	}

	return 1;
}

// CEnemyCharacter_vf7 (410B10)
int CAbstractPecheneg::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17 || msg->_messageNum != 103)
		return 0;

	takeDamage(msg->_auxParam, msg->_invId);

	return 1;
}

// CAbstractPecheneg_vf25 (40FD10)
int CAbstractPecheneg::takeDamage(int damage, int type) {
	if (_guardFlag) {
		startSound(5876, 0);	// SND_CMN_095
		_guardFlag = 0;

		return 0;
	}

	const bool onScreen = _myRect.right > 200 && _myRect.left < 1000;

	if (_state == kPechDeadBegin || _state == kPechDeadEnd || !onScreen)
		return 0;

	_curHitpoints -= damage;

	if (_curHitpoints > 0)
		startHit();
	else
		startDeath();

	return 1;
}

// CAbstractPecheneg_vf28 (4100D0)
int CAbstractPecheneg::onContact(CCollision *info) {
	if (_state == kPechJump && fabs(odeBodyGetLinearVel(_body)[1]) < 1.2) {
		sense();
		jumpEnd();
	}

	return 0;
}

// FloatPoint_fromIntPoint (45BDB0) on the jump vector
void CAbstractPecheneg::setJumpVector(int x, int y) {
	_jumpVector._x = x;
	_jumpVector._y = y;
	_jumpVector._z = 0;
}

// CAbstractPecheneg_turnOrRotate (40FBD0)
void CAbstractPecheneg::turnOrRotate(int facing) {
	if (_facing == facing)
		startPatrolWalk();
	else
		startRotate();
}

// CAbstractPecheneg_decideDirection (40FC00)
void CAbstractPecheneg::decideDirection() {
	if (_heroInFront) {
		_state = kPechPatrol;
		turnOrRotate(_facing);
	} else if (_atLimit) {
		steer();
	} else {
		const int outOfRange = _outOfRange;

		_state = kPechPatrol;

		if (outOfRange)
			turnOrRotate(_facing);
		else if (_heroInReach)
			turnOrRotate(_myPos.x < _heroPos.x);
		else
			turnOrRotate(!randCoin());
	}
}

// CAbstractPecheneg_startDeath (40FCA0)
void CAbstractPecheneg::startDeath() {
	stopMoving();

	const int role = _heroPos.x >= _myPos.x ? kRoleDieRight : kRoleDieLeft;

	playMovement(getMoveId(role, 0), 0);

	_state = kPechDeadBegin;
	_deathTimer = _deathDelay;
	_collideBits &= ~1;
	_categoryBits = 1;
}

// CAbstractPecheneg_setForceX (40FDC0)
void CAbstractPecheneg::setForceX(double x) {
	LPPoint force = getForce();

	force.x = x;
	setForce(force);
}

// CAbstractPecheneg_vf34 (40FE30)
void CAbstractPecheneg::stopMoving() {
	stop();
	setForceX(0.0);
	resetToStatics();
}

// CAbstractPecheneg_startMoveStatic (40FE50)
void CAbstractPecheneg::startMoveStatic(int leftId, int rightId, double force, int statics) {
	if (statics)
		setStatics(getMoveId(kRoleStatics, 0));

	if (_facing != 0) {
		if (force != kKeepForce)
			setForceX(force);

		startMovement(rightId);
	} else {
		if (force != kKeepForce)
			setForceX(-force);

		startMovement(leftId);
	}
}

// CAbstractPecheneg_startMoveRole (40FF00)
void CAbstractPecheneg::startMoveRole(int leftId, int rightId, double force, int statics) {
	if (statics)
		setStatics(getMoveId(kRoleStatics, 0));

	if (_facing != 0) {
		if (force != kKeepForce)
			setForceX(force);

		playMovement(rightId, 0);
	} else {
		if (force != kKeepForce)
			setForceX(-force);

		playMovement(leftId, 0);
	}
}

// CAbstractPecheneg_restoreState (40FFB0)
void CAbstractPecheneg::restoreState() {
	_state = _prevState;
}

// CAbstractPecheneg_startJumpPrepare (40FFC0)
void CAbstractPecheneg::startJumpPrepare() {
	stopMoving();

	if (_facing != 0) {
		playMovement(getMoveId(kRoleJumpPrepareRight, 0), 0);
	} else {
		playMovement(getMoveId(kRoleJumpPrepareLeft, 0), 0);
		_jumpVector._x = -_jumpVector._x;
	}

	_state = kPechJumpPrepare;
}

// CAbstractPecheneg_vf37 (410020)
void CAbstractPecheneg::startJump() {
	startMovement(getMoveId(_facing != 0 ? kRoleJumpRight : kRoleJumpLeft, 0));

	int x = 0;
	int y = 0;

	// guard: the original reads the first helper data without a test
	if (!_helperData.empty())
		CHKVHelperData_getJumpOffsets(_helperData[0], _facing, &x, &y);

	WinPoint pos;

	getPosition(&pos);
	moveBodyTo(pos.x + x, pos.y + y);

	_offX -= x;
	_offY -= y;
	_state = kPechJump;
}

// CAbstractPecheneg_jumpEnd (410120)
void CAbstractPecheneg::jumpEnd() {
	const int offX = _offX;
	const int offY = _offY;

	stopMoving();
	startMoveRole(getMoveId(kRoleJumpEndLeft, 0), getMoveId(kRoleJumpEndRight, 0), kKeepForce, 0);

	_offX = offX;
	_offY = offY;
	_state = kPechJumpEnd;
}

// CAbstractPecheneg_vf35 (410180)
void CAbstractPecheneg::startPatrolWalk() {
	startMoveStatic(getMoveId(kRoleWalkLeft, 0), getMoveId(kRoleWalkRight, 0), (double)_walkForce, 1);
	_state = kPechPatrol;
}

// CAbstractPecheneg_vf36 (4101C0)
void CAbstractPecheneg::steer() {
	const LPPoint force = getForce();

	if (!_onScreen) {
		if (_myRect.left < _sceneLeft) {
			if (_facing == 1 && force.x > 0.0)
				return;

			_facing = 1;
		}

		if (_myRect.right > _sceneRight) {
			if (_facing == 0 && force.x < 0.0)
				return;

			_facing = 0;
		}

		startMoveStatic(getMoveId(kRoleWalkLeft, 0), getMoveId(kRoleWalkRight, 0), (double)_walkForce, 1);
		_state = kPechGetout;
	} else if (!_justRotated) {
		_state = kPechGetout;
		startRotate();
	} else {
		if (_myRect.left < _sceneLeft) {
			if (_facing == 1)
				return;

			_facing = 1;
		}

		if (_myRect.right > _sceneRight) {
			if (_facing == 0)
				return;

			_facing = 0;
		}

		_justRotated = 0;
		startMoveStatic(getMoveId(kRoleWalkLeft, 0), getMoveId(kRoleWalkRight, 0), (double)_walkForce, 1);
	}
}

// CAbstractPecheneg_startCloseAttack (410350)
void CAbstractPecheneg::startCloseAttack() {
	stopMoving();

	if (_facing != 0) {
		_attackFlags = 18;
		playMovement(getMoveId(kRoleCloseAttackRight, 0), 0);
	} else {
		_attackFlags = 17;
		playMovement(getMoveId(kRoleCloseAttackLeft, 0), 0);
	}

	if (_attackFlags)
		_state = kPechAttackClose;
}

// CAbstractPecheneg_startRotate (4103C0)
void CAbstractPecheneg::startRotate() {
	_prevState = _state;
	_state = kPechRotate;
	_justRotated = 1;
	stopMoving();

	if (_facing != 0) {
		rotateRight();
		_facing = 0;
	} else {
		rotateLeft();
		_facing = 1;
	}
}

// CAbstractPecheneg_rotateRight (410420)
void CAbstractPecheneg::rotateRight() {
	stopMoving();
	playMovement(getMoveId(kRoleRotateRight, 0), 0);
}

// CAbstractPecheneg_rotateLeft (410450)
void CAbstractPecheneg::rotateLeft() {
	stopMoving();
	playMovement(getMoveId(kRoleRotateLeft, 0), 0);
}

// CAbstractPecheneg_startHit (410480)
void CAbstractPecheneg::startHit() {
	stopMoving();
	playMovement(getMoveId(_facing != 0 ? kRoleHitRight : kRoleHitLeft, 0), 0);
	_state = kPechLoose;
}

// CAbstractPecheneg_vf33 (410B40)
int CAbstractPecheneg::sense() {
	_atLimit = 0;

	if (!_scene)
		return 0;

	_hero = Scene_getCurrentHero(_scene);

	if (!_hero)
		return 0;

	WinPoint pos;

	_hero->getPosition(&pos);
	_heroPos = pos;
	getPosition(&pos);
	_myPos = pos;

	static_cast<CVisibleObject *>(_hero)->getRect(&_heroRect);
	getRect(&_myRect);

	analyzeLevel();
	analyzeHeroLevel();
	calcSameRow();

	const int myBottom = _myRect.bottom;
	const int heroBottom = _heroRect.bottom;

	_heroUp = myBottom > heroBottom && myBottom - heroBottom > 15 && !_sameRow;
	_heroDown = myBottom < heroBottom && heroBottom - myBottom > 15 && !_sameRow;

	calcHeroInFront();
	calcHeroInReach();
	calcFarEnough();
	calcCanAttack();
	calcOutOfRange();
	calcBoundSensor();
	calcTerraceFlag();
	calcOnScreen();
	calcAtLimit();
	calcJumpAllowed();

	return 1;
}

// CAbstractPecheneg_vf38 (4FB030): pure in the original
int CAbstractPecheneg::chooseJump() {
	return 0;
}

// CAbstractPecheneg_vf39: pure in the original
int CAbstractPecheneg::tryJump() {
	return 0;
}

// CAbstractPecheneg_runStateMachine (410CD0): 1 when the class has to go on with its own states
int CAbstractPecheneg::runStateMachine(int ms) {
	CCharacter::update(ms);

	if (_curHitpoints <= 0 && _state != kPechDeadBegin && _state != kPechDeadEnd) {
		startDeath();

		return 0;
	}

	if (!sense())
		return 0;

	if (!_onScreen && _state != kPechDeadBegin && _state != kPechDeadEnd) {
		steer();

		return 0;
	}

	switch (_state) {
	case kPechJumpPrepare:
	case kPechJump:
	case kPechAttackClose:
	case kPechAttackCloseEnd:
	case kPechRessurectBegin:
	case kPechRessurectBeginWaitK:
	case kPechRessurectBeginEvil:
	case kPechRessurectIdle:
	case kPechRessurectIdleWaitK:
	case kPechRessurectEndEvil:
	case kPechGoHeroProcess:
	case kPechGoHeroEnd:
	case kPechDeadBegin:
	case kPechDeadEnd:
		break;
	default:
		if (fabs(odeBodyGetLinearVel(_body)[1]) > 1.2)
			startJump();

		break;
	}

	switch (_state) {
	case kPechBirth:
		steer();
		return 0;

	case kPechGetout:
		if (_justRotated)
			steer();
		else if (!_atLimit)
			startPatrolWalk();

		return 0;

	case kPechRotate:
		if (!hasMovement())
			restoreState();

		return 0;

	case kPechJumpPrepare:
		if (getCurPhaseIndex() == _jumpStartPhase)
			odeBodySetLinearVel(_body, _jumpVector._x, _jumpVector._y, 0.0);

		if (!hasMovement())
			startJump();

		return 0;

	case kPechJumpEnd:
		if (!hasMovement())
			decideDirection();

		return 0;

	case kPechAttackClose:
		if (!hasMovement()) {
			_state = kPechStop;

			return 0;
		}

		{
			const int phase = getCurPhaseIndex();

			// guard: the index of the description is not tested
			if (phase != -1 && phase != -2 && _attackDescIndex >= 0 && _attackDescIndex < (int)_attackDescs.size()) {
				WinPoint pos;

				getPosition(&pos);

				if (CAttackDescription_attack(_attackDescs[_attackDescIndex], _attackFlags, &pos, phase))
					_state = kPechAttackCloseEnd;
			}
		}

		return 0;

	case kPechAttackCloseEnd:
		if (!hasMovement())
			_state = kPechStop;

		return 0;

	case kPechDeadBegin:
		if (!hasMovement())
			_state = kPechDeadEnd;

		return 0;

	case kPechDeadEnd:
		if (--_deathTimer < 0)
			removeFromProject();

		return 0;

	case kPechLoose:
		if (!hasMovement())
			turnOrRotate(_facing);

		return 0;

	default:
		return 1;
	}
}

} // End of namespace Vladimir

} // End of namespace NGI
