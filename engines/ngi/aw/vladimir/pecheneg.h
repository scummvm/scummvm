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

#ifndef NGI_VLADIMIR_PECHENEG_H
#define NGI_VLADIMIR_PECHENEG_H

#include "common/array.h"

#include "ngi/aw/lostpilots/classes.h"

// The Pecheneg enemies of vladimir.exe: CEnemyCharacter, CAbstractPecheneg and its five classes

namespace NGI {

namespace Vladimir {

class CVladimirScene;

// The rows of g_classInfosPecheneg: the registry searches them before the lostpilots table
enum {
	kClassEnemyCharacter,
	kClassAbstractPecheneg,
	kClassShooterPecheneg,
	kClassPecheneg,
	kClassWalkerPecheneg,
	kClassPechenegSotnik,
	kClassPechenegGeneral,
	kPechenegClassCount
};

extern const Lostpilots::ClassInfo g_classInfosPecheneg[kPechenegClassCount];

// The state of CAbstractPecheneg (+840), the names of the debug text (CAbstractPecheneg_vf10)
enum PechenegState {
	kPechStop = 0,
	kPechBirth = 1,
	kPechPatrol = 2,
	kPechGetout = 3,
	kPechRotate = 4,
	kPechJumpPrepare = 5,
	kPechJump = 6,
	kPechJumpEnd = 7,
	kPechWait = 8,
	kPechWaitHero = 9,
	kPechAttackClose = 10,
	kPechAttackCloseEnd = 11,
	kPechAttackArrowBegin = 12,
	kPechAttackArrowPrepare = 13,
	kPechAttackArrow = 14,
	kPechAttackArrowEnd = 15,
	kPechDefence = 16,
	kPechRessurectBegin = 17,
	kPechRessurectBeginWaitK = 18,
	kPechRessurectBeginEvil = 19,
	kPechRessurectIdle = 20,
	kPechRessurectIdleWaitK = 21,
	kPechRessurectEndEvil = 22,
	kPechGoHeroBegin = 23,
	kPechGoHeroProcess = 24,
	kPechGoHeroEnd = 25,
	kPechDeadBegin = 26,
	kPechDeadEnd = 27,
	kPechLoose = 28
};

// The platform flags of the enemy (+704..+732) and of the hero (+736..+764)
enum PechenegPlace {
	kPlaceTerassa1 = 0,	// +704 / +736: the ground
	kPlaceTerassa2 = 1,
	kPlaceTerassa3 = 2,
	kPlaceVozvNiz = 3,
	kPlaceVozvVerh = 4,
	kPlaceLeft = 5,
	kPlaceRight = 6,
	kPlaceCenter = 7,
	kPlaceCount = 8
};

// base CCharacter, size 720, vtable 50D900, create 405EB0: a patrol enemy; the slots 32 and 34
// are pure in the original (the game data never makes one)
class CEnemyCharacter : public Lostpilots::CCharacter {
public:
	int _enemyFlags = 0;			// +644: 1 left, 2 right, 4 walking, 8 attacking, 0x20 dying
	Common::Array<int> _attackDescIds;	// +628
	Common::Array<Lostpilots::CSerializable *> _attackDescs; // +652: the CAttackDescription of the ids, not owned
	int _curAttack = 0;			// +668
	int _patrolX = 0;			// +672
	int _patrolY = 0;			// +676
	int _timer = 0;				// +680

	CEnemyCharacter();				// CEnemyCharacter_ctor (405F40)
	CEnemyCharacter(const CEnemyCharacter &src);	// CEnemyCharacter_ctorCopy (406070)

	void startPatrolWalk();				// CEnemyCharacter_startPatrolWalk (406AC0)
	bool isAtPatrolTarget();			// CEnemyCharacter_isAtPatrolTarget (406B30)
	bool isPastPatrolTarget();			// CEnemyCharacter_isPastPatrolTarget (406B60)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CEnemyCharacter_vf5 (4063E0)
	virtual Lostpilots::CGameObject *clone();	// CEnemyCharacter_vf6 (405FF0)
	virtual int handleMessage(Command *msg, int parId);	// CEnemyCharacter_vf7 (410B10)
	virtual int update(int ms);			// CEnemyCharacter_vf9 (406790)
	virtual int debugDraw(void *surface, Lostpilots::WinPoint *offset);	// CEnemyCharacter_vf10 (406950)
	virtual int postLoad();				// CEnemyCharacter_vf14 (4066C0)
	virtual int afterMove(int ms);			// CEnemyCharacter_vf23 (406870)
	virtual int takeDamage(int damage, int type);	// CEnemyCharacter_vf25 (406A00)

	virtual int getAttackFlags(const Lostpilots::WinPoint *pos);	// slot 32, pure in the original (4FB030)
	virtual bool isAttacking();			// CEnemyCharacter_vf33 (406BD0)
	virtual bool canAttack();			// slot 34, pure in the original (4FB030)
	virtual void startAttack();			// CEnemyCharacter_vf35 (406BE0)
	virtual void stopWalking();			// CEnemyCharacter_vf36 (406A80)
	virtual void endAttack();			// CEnemyCharacter_vf37 (406AA0)
};

// base CCharacter, size 2048, vtable 50DDD8, create 40CBC0: the state machine of the Pechenegs
class CAbstractPecheneg : public Lostpilots::CCharacter {
public:
	// the parameter block, set by setDefaults (40D0F0)
	int _walkForce = 0;			// +624: 3, the force of the patrol walk
	int _unusedParamA = 0;			// +628: 17, set by setDefaults only
	int _unusedParamB = 0;			// +632: 15, set by setDefaults only
	int _closeAttackRange = 0;		// +636: 5
	int _edgeMargin = 0;			// +640: 15, the margin of the platform span
	int _levelTolerance = 0;		// +644: 10, the tolerance of the platform rows (analyzeLevel)
	int _sameRowRange = 0;			// +648: 30
	int _deathDelay = 0;			// +652: 30, frames of the dead state
	int _isMegaPecheneg = 0;		// +656
	int _guardFlag = 0;			// +660: the next hit makes a sound and is ignored
	int _justRotated = 0;			// +664
	Lostpilots::CFloatPoint _jumpVector;	// +672: the speed of the jump
	int _place[kPlaceCount];		// +704..+732: where the enemy is
	int _heroPlace[kPlaceCount];		// +736..+764: where the hero is
	int _heroUp = 0;			// +768: the hero is above
	int _heroDown = 0;			// +772: the hero is below
	int _limitLeft = -1;			// +776
	int _limitRight = -1;			// +780
	int _sameRow = 0;			// +784
	int _heroInFront = 0;			// +788
	int _heroInReach = 0;			// +792
	int _jumpAllowed = 0;			// +796
	int _farEnough = 0;			// +800
	int _canAttack = 0;			// +804
	int _boundSensor = 0;			// +808
	int _jumpStartPhase = 0;		// +812: 2, the phase of the jump prepare that sets the speed
	int _terraceFlag = 0;			// +816
	int _onScreen = 0;			// +820
	int _outOfRange = 0;			// +824
	int _atLimit = 0;			// +828
	int _facing = 0;			// +832: 0 left, 1 right
	int _state = 0;				// +840
	int _prevState = 0;			// +844
	CVladimirScene *_scene = nullptr;	// +848
	int _sceneLeft = 0;			// +852
	int _sceneRight = 0;			// +856
	int _sceneTop = 0;			// +860
	int _sceneBottom = 0;			// +864
	int _spanFrom = -1;			// +868: the platform span the enemy stands on
	int _spanTo = -1;			// +876
	Lostpilots::WinRect _heroRect;		// +884..+896
	Lostpilots::WinPoint _heroPos;		// +900, +904
	Lostpilots::WinPoint _myPos;		// +908, +912
	Lostpilots::WinRect _myRect;		// +916..+928
	Common::Array<Lostpilots::CSerializable *> _attackDescs;	// +932: m_aAttackDescs
	Common::Array<int> _attackDescIds;	// +952
	int _attackFlags = 0;			// +972: the attack kind (movement and arrow selection)
	Lostpilots::CGameObject *_hero = nullptr;	// +976
	int _unusedReset = 0;			// +980: zeroed by setDefaults only
	int _attackDescIndex = 0;		// +984: the description of the close attack
	int _tick = 0;				// +988: counts down once per update
	int _deathTimer = 0;			// +996
	Common::Array<Lostpilots::CSerializable *> _helperData;	// +2028: CHKVHelperData, owned

	CAbstractPecheneg();				// CAbstractPecheneg_ctor (40CC40)
	CAbstractPecheneg(const CAbstractPecheneg &src);	// CAbstractPecheneg_ctorCopy (40CD80)
	~CAbstractPecheneg();				// CAbstractPecheneg_dtorBody (40D270)

	bool checkSpan(int from, int to);		// CAbstractPecheneg_checkHeroSpan (40D940)
	bool isHeroSpanOverlapping(int from, int to);	// CAbstractPecheneg_isSpanOverlapping (40E680)
	void analyzeLevel();				// CAbstractPecheneg_analyzeLevel (40D990)
	void analyzeHeroLevel();			// CAbstractPecheneg_analyzeHeroLevel (40E6A0)
	void setJumpVector(int x, int y);		// FloatPoint_fromIntPoint (45BDB0) on +672
	void turnOrRotate(int facing);			// CAbstractPecheneg_turnOrRotate (40FBD0)
	void decideDirection();				// CAbstractPecheneg_decideDirection (40FC00)
	void startDeath();				// CAbstractPecheneg_startDeath (40FCA0)
	void setForceX(double x);			// CAbstractPecheneg_setForceX (40FDC0)
	void startMoveStatic(int leftId, int rightId, double force, int statics);	// CAbstractPecheneg_startMoveStatic (40FE50)
	void startMoveRole(int leftId, int rightId, double force, int statics);	// CAbstractPecheneg_startMoveRole (40FF00)
	void restoreState();				// CAbstractPecheneg_restoreState (40FFB0)
	void startJumpPrepare();			// CAbstractPecheneg_startJumpPrepare (40FFC0)
	void jumpEnd();					// CAbstractPecheneg_jumpEnd (410120)
	void startCloseAttack();			// CAbstractPecheneg_startCloseAttack (410350)
	void startRotate();				// CAbstractPecheneg_startRotate (4103C0)
	void rotateRight();				// CAbstractPecheneg_rotateRight (410420)
	void rotateLeft();				// CAbstractPecheneg_rotateLeft (410450)
	void startHit();				// CAbstractPecheneg_startHit (410480)
	void calcJumpAllowed();				// CAbstractPecheneg_calcJumpAllowed (4104C0)
	void calcSameRow();				// CAbstractPecheneg_calcSameRow (410700)
	void calcHeroInFront();				// CAbstractPecheneg_calcHeroInFront (410730)
	void calcHeroInReach();				// CAbstractPecheneg_calcHeroInReach (410780)
	void calcFarEnough();				// CAbstractPecheneg_calcFarEnough (4107C0)
	void calcCanAttack();				// CAbstractPecheneg_calcCanAttack (410860)
	void calcBoundSensor();				// CAbstractPecheneg_calcBoundSensor (4108F0)
	void calcTerraceFlag();				// CAbstractPecheneg_calcTerraceFlag (410940)
	void calcOnScreen();				// CAbstractPecheneg_calcOnScreen (4109E0)
	void calcOutOfRange();				// CAbstractPecheneg_calcOutOfRange (410A40)
	void calcAtLimit();				// CAbstractPecheneg_calcAtLimit (410A90)
	int runStateMachine(int ms);			// CAbstractPecheneg_runStateMachine (410CD0)

	// CAbstractPecheneg_serializeAttackDescs (412560): the serialize of the classes below (40D380)
	int serializeAgain(GameVar *node, int save, int flag);

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CAbstractPecheneg_vf5 (40D380)
	virtual Lostpilots::CGameObject *clone();	// CAbstractPecheneg_vf6 (40CD00)
	virtual int handleMessage(Command *msg, int parId);	// CEnemyCharacter_vf7 (410B10)
	virtual int postLoad();				// CAbstractPecheneg_vf14 (40D180)
	virtual int takeDamage(int damage, int type);	// CAbstractPecheneg_vf25 (40FD10)
	virtual int onContact(Lostpilots::CCollision *info);	// CAbstractPecheneg_vf28 (4100D0)

	virtual int setDefaults();			// CAbstractPecheneg_vf32 (40D0F0)
	virtual int sense();				// CAbstractPecheneg_vf33 (410B40)
	virtual void stopMoving();			// CAbstractPecheneg_vf34 (40FE30)
	virtual void startPatrolWalk();			// CAbstractPecheneg_vf35 (410180)
	virtual void steer();				// CAbstractPecheneg_vf36 (4101C0)
	virtual void startJump();			// CAbstractPecheneg_vf37 (410020)
	virtual int chooseJump();			// slot 38, pure in the original (4FB030)
	virtual int tryJump();				// slot 39: CWalkerPecheneg_vf39 (40B980), CShooterPecheneg_vf39 (412020)
};

// base CAbstractPecheneg, size 2080, vtable 50DE80, create 411010: the bow shooter
class CShooterPecheneg : public CAbstractPecheneg {
public:
	int _arrowStarted = 0;			// +2048: 1 after the ranged attack began
	int _straightSensor = 0;		// +2052
	int _diagonalSensor = 0;		// +2056
	int _unusedSensor = 0;			// +2060: zeroed by setDefaults only
	int _waitFrames = 0;			// +2064: counts down in WAIT_HERO
	int _arrowDelayMax = 0;			// +2068: 20
	int _arrowDelay = 0;			// +2072: counts down once per update

	CShooterPecheneg();				// CShooterPecheneg_ctor (411090)
	CShooterPecheneg(const CShooterPecheneg &src);	// CShooterPecheneg_ctorCopy (411160)

	void startWaitHero();				// CShooterPecheneg_startWaitHero (4113F0)
	void endWaiting();				// CShooterPecheneg_endWaiting (411490)
	int chooseAttack();				// CShooterPecheneg_chooseAttack (4115A0)
	int chooseArrowAttack();			// CShooterPecheneg_chooseArrowAttack (4115F0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CAbstractPecheneg_serializeAttackDescs (412560)
	virtual Lostpilots::CGameObject *clone();	// CShooterPecheneg_vf6 (4110E0)
	virtual int update(int ms);			// CShooterPecheneg_vf9 (412070)
	virtual int setDefaults();			// CShooterPecheneg_vf32 (4111E0)
	virtual int chooseJump();			// CShooterPecheneg_vf38 (4116C0)
	virtual int tryJump();				// CShooterPecheneg_vf39 (412020)

	virtual int senseStraight();			// CShooterPecheneg_vf40 (4114C0)
	virtual int senseDiagonal();			// CShooterPecheneg_vf41 (411500)
	virtual void startArrowBegin();			// CShooterPecheneg_vf42 (411430)
	virtual void startArrowPrepare();		// CShooterPecheneg_vf43 (411210)
	virtual int pickStraightAttack();		// CShooterPecheneg_vf44 (4112D0)
	virtual int pickDiagonalAttack();		// CShooterPecheneg_vf45 (411340)
};

// base CShooterPecheneg, size 2080, vtable 50DAA8, create 409640 (CLoc5Bear derives from it)
class CPecheneg : public CShooterPecheneg {
public:
	CPecheneg();					// CPecheneg_ctor (4096E0)
	CPecheneg(const CPecheneg &src);		// CPecheneg_ctorCopy (409780)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual Lostpilots::CGameObject *clone();	// CPecheneg_vf6 (409700)
};

// base CAbstractPecheneg, size 2048, vtable 50DF50, create 4123F0: the sword walker
class CWalkerPecheneg : public CAbstractPecheneg {
public:
	CWalkerPecheneg();				// CWalkerPecheneg_ctor (412490)
	CWalkerPecheneg(const CWalkerPecheneg &src);	// CWalkerPecheneg_ctorCopy (412530)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CAbstractPecheneg_serializeAttackDescs (412560)
	virtual Lostpilots::CGameObject *clone();	// CWalkerPecheneg_vf6 (4124B0)
	virtual int update(int ms);			// CWalkerPecheneg_vf9 (4132D0)
	virtual int setDefaults();			// CWalkerPecheneg_vf32 (412930)
	virtual int chooseJump();			// CWalkerPecheneg_vf38 (412950)
	virtual int tryJump();				// CWalkerPecheneg_vf39 (40B980)
};

// base CWalkerPecheneg, size 2048, vtable 50DB60, create 4097B0: defends against the hero attack
class CPechenegSotnik : public CWalkerPecheneg {
public:
	CPechenegSotnik();				// CPechenegSotnik_ctor (409840)
	CPechenegSotnik(const CPechenegSotnik &src);	// CPechenegSotnik_ctorCopy (4098E0)

	void tryDefend();				// CPechenegSotnik_tryDefend (409940)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual Lostpilots::CGameObject *clone();	// CPechenegSotnik_vf6 (409860)
	virtual int handleMessage(Command *msg, int parId);	// CPechenegSotnik_vf7 (409910)
};

// base CWalkerPecheneg, size 2072, vtable 50DC08, create 409AA0: the general
class CPechenegGeneral : public CWalkerPecheneg {
public:
	int _defenceTime = 0;			// +2048
	int _jumpSpot = 0;			// +2052: any jump spot
	int _jumpSpotMid = 0;			// +2056
	int _jumpSpotLeft = 0;			// +2060
	int _jumpSpotRight = 0;			// +2064

	CPechenegGeneral();				// CPechenegGeneral_ctor (409B30)
	CPechenegGeneral(const CPechenegGeneral &src);	// CPechenegGeneral_ctorCopy (409BF0)

	void reactToAttack();				// CPechenegGeneral_reactToAttack (409C60)
	bool isXInRange(int from, int to);		// CPechenegGeneral_isXInRange (40ACF0)
	int calcJumpSpots();				// CPechenegGeneral_calcJumpSpots (40AD60)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual Lostpilots::CGameObject *clone();	// CPechenegGeneral_vf6 (409B50)
	virtual int handleMessage(Command *msg, int parId);	// CPechenegGeneral_vf7 (409C20)
	virtual int update(int ms);			// CPechenegGeneral_vf9 (40AFD0)
	virtual int setDefaults();			// CPechenegGeneral_vf32 (409BD0)
	virtual int chooseJump();			// CPechenegGeneral_vf38 (409D40)
	virtual int tryJump();				// CPechenegGeneral_vf39 (40AC60)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
