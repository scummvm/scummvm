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

#ifndef NGI_VLADIMIR_BOSSES_H
#define NGI_VLADIMIR_BOSSES_H

#include "common/array.h"

#include "ngi/aw/lostpilots/classes.h"
#include "ngi/aw/vladimir/pecheneg.h"

// The bosses of vladimir.exe: Kryvzha, Kurya with teleports and fire, clouds, armageddon

namespace NGI {

namespace Vladimir {

class CVladimirScene;

// the rows of the classes in the class table of the registry
enum {
	kBossClassCount = 11
};

// the class records (one per class, in the file of the class)
extern const Lostpilots::ClassInfo kKryvzhaClass;
extern const Lostpilots::ClassInfo kLoc8KryvzhaClass;
extern const Lostpilots::ClassInfo kLoc9KryvzhaClass;
extern const Lostpilots::ClassInfo kPechenegKuryaClass;
extern const Lostpilots::ClassInfo kEvilTeleportControllerClass;
extern const Lostpilots::ClassInfo kRessurectFireClass;
extern const Lostpilots::ClassInfo kCloudClass;
extern const Lostpilots::ClassInfo kArmageddonClass;

// base CCharacter, size 2016, vtable 50E054, create 413560: the boss Kryvzha
// _killer is a CAwMovingKiller in the original and a pointer here
class CKryvzha : public Lostpilots::CCharacter {
public:
	// the states of +1660
	enum State {
		kStateIdle = 0,
		kStateWait = 1,
		kStateMove = 2,
		kStateFire = 3,
		kStateStrike = 4,
		kStateAttack = 5,
		kStateAttackEnd = 6,
		kStateAttackWait = 7,
		kStateDead = 8,
		kStateDeadWait = 9
	};

	Common::Array<Lostpilots::CSerializable *> _attackDescs;	// +624: not owned
	Common::Array<int> _attackDescIds;	// +644
	Lostpilots::CPhysicalObject *_killer = nullptr;	// +664: embedded CAwMovingKiller (512 bytes)
	Lostpilots::CGameObject *_killerTemplate = nullptr;	// +1176: the clone of m_Killer that the fire is made from
	int _attackDelayMax = 0;		// +1180: 50
	int _attackDelay = 0;			// +1184: counts down
	int _moveWait = 0;			// +1188: counts down
	int _moveWaitMax = 0;			// +1192: 120
	int _fireWait = 0;			// +1196: counts down
	int _fireWaitMax = 0;			// +1200: 90
	int _deathWait = 0;			// +1204: counts down
	int _deathWaitMax = 0;			// +1208: 30
	Lostpilots::WinPoint _firePos[10];	// +1212: the start of the ten fire directions
	Lostpilots::WinPoint _fireVel[10];	// +1300: the speed of the ten fire directions
	Lostpilots::WinPoint _waypoint[10];	// +1388: the targets of the moves
	Lostpilots::WinPoint _target;		// +1468: the target of the move
	int _unusedParamA = 0;			// +1476: 0, set by setDefaults only
	int _unusedParamB = 0;			// +1480: 10, set by setDefaults only
	int _ownRange[3];			// +1484: the range of the terrace of the boss
	int _ownRangePad = 0;			// +1496: the fourth int of the own range block, unused
	int _heroRange[3];			// +1500: the range of the terrace of the hero
	int _heroRangePad = 0;			// +1512: the fourth int of the hero range block, unused
	Lostpilots::WinRect _heroRect;		// +1516
	Lostpilots::WinPoint _heroPos;		// +1532
	Lostpilots::WinPoint _ownPos;		// +1540
	Lostpilots::WinRect _ownRect;		// +1548
	int _unusedIndex = 0;			// +1564: -1, set by setDefaults only
	int _levelTolerance = 0;		// +1568: 10
	int _sameRowRange = 0;			// +1572: 30
	int _sceneLeft = 0;			// +1576
	int _sceneRight = 0;			// +1580
	int _ownTerrace[5];			// +1584: the terraces of the boss
	int _heroTerrace[5];			// +1604: the terraces of the hero
	int _heroAbove = 0;			// +1624
	int _heroBelow = 0;			// +1628
	int _sameRow = 0;			// +1632
	int _sameTerrace = 0;			// +1636
	int _facingHero = 0;			// +1640
	int _attackFlags = 0;			// +1644
	int _fireCount = 0;			// +1648: the fire in the air
	CVladimirScene *_scene = nullptr;	// +1656
	int _state = 0;				// +1660
	int _facing = 0;			// +1664: 0 left, 1 right
	Lostpilots::CDxAnimatedObject _telePic;	// +1672: the effect of the teleport

	CKryvzha();					// CKryvzha_ctor (4135F0)
	CKryvzha(const CKryvzha &src);			// CKryvzha_copyCtor (413730)
	~CKryvzha();					// CKryvzha_dtorBody (4139E0)

	void startPosoh();				// CKryvzha_startPosoh (4140D0)
	void spawnFire(int x, int y, const Lostpilots::CFloatPoint &velocity);	// CKryvzha_spawnFire (414200)
	void spawnFireDir(int index);			// CKryvzha_spawnFireDir (4142E0)
	void calcTerraces();				// the terrace block of CKryvzha_vf9 and chooseFirePattern
	void chooseFirePattern();			// CKryvzha_chooseFirePattern (414320)
	void startAttackMoves();			// the movements of CKryvzha_startAttackFacing (414B40)
	void startAttackFacing();			// CKryvzha_startAttackFacing (414B40)
	void startAttackByKeys();			// CKryvzha_startAttackByKeys (414B70)
	void pickTarget();				// CKryvzha_pickTarget (415620)
	void startMoveToTarget();			// CKryvzha_startMoveToTarget (416110)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CKryvzha_vf5 (413B70)
	virtual Lostpilots::CGameObject *clone();	// CKryvzha_clone (4136B0)
	virtual int handleMessage(Command *msg, int parId);	// CKryvzha_vf7 (4159B0)
	virtual int update(int ms);			// CKryvzha_vf9 (414BE0)
	virtual int postLoad();				// CKryvzha_vf14 (415E30)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset);	// CKryvzha_vf16 (413B10)
	virtual int load();				// CKryvzha_vf17 (413AD0)
	virtual int unload();				// CKryvzha_vf18 (413AF0)
	virtual int takeDamage(int damage, int type);	// CKryvzha_vf25 (415A00)
	virtual int setDefaults();			// CKryvzha_vf32 (415B70)
};

// base CKryvzha, size 2056, vtable 50E0E0, create 415FA0: the scripted boss of the level 8
class CLoc8Kryvzha : public CKryvzha {
public:
	int _waitCount = 0;			// +2016: counts down in the wait state
	int _waitMax = 0;			// +2020: 18
	Lostpilots::WinPoint _corner[4];	// +2024: the four corners of chooseCorner

	CLoc8Kryvzha();					// CLoc8Kryvzha_ctor (416040)
	CLoc8Kryvzha(const CLoc8Kryvzha &src);		// CLoc8Kryvzha_copyCtor (4160E0)

	void enterWait();				// CLoc8Kryvzha_enterWait (416170)
	void startFly();				// CLoc8Kryvzha_startFly (416190)
	void startMoveToHeroSide();			// CLoc8Kryvzha_startMoveToHeroSide (4161E0)
	void chooseCorner();				// CLoc8Kryvzha_chooseCorner (416280)
	void moveTo(int x, int y);			// CLoc8Kryvzha_moveTo (416550)
	void moveToAndStart(int x, int y);		// CLoc8Kryvzha_moveToAndStart (416570)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual Lostpilots::CGameObject *clone();	// CLoc8Kryvzha_clone (416060)
	virtual int handleMessage(Command *msg, int parId);	// CLoc8Kryvzha_vf7 (4165D0)
	virtual int update(int ms);			// CLoc8Kryvzha_vf9 (416370)
	virtual int postLoad();				// CLoc8Kryvzha_vf14 (4165A0)
};

// base CLoc8Kryvzha, size 2072, vtable 50E164, create 416650: flies to a point and away
class CLoc9Kryvzha : public CLoc8Kryvzha {
public:
	Lostpilots::WinPoint _teleportPoint;	// +2056
	int _phase = 0;				// +2064
	int _timer = 0;				// +2068

	CLoc9Kryvzha();					// CLoc9Kryvzha_ctor (4166E0)
	CLoc9Kryvzha(const CLoc9Kryvzha &src);		// CLoc9Kryvzha_copyCtor (416780)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CLoc9Kryvzha_vf5 (4167D0)
	virtual Lostpilots::CGameObject *clone();	// CLoc9Kryvzha_clone (416700)
	virtual int update(int ms);			// CLoc9Kryvzha_vf9 (4168C0)
	virtual int postLoad();				// CLoc9Kryvzha_vf14 (4168A0)
};

// base CAnimatedObject, size 328, vtable 50E000, create 4133F0: the fire of the resurrection
class CRessurectFire : public Lostpilots::CAnimatedObject {
public:
	CRessurectFire();				// CRessurectFire_ctor (413490)
	CRessurectFire(const CRessurectFire &src);	// CRessurectFire_copyCtor (413530)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual Lostpilots::CGameObject *clone();	// CRessurectFire_clone (4134B0)
};

// base CAnimatedObject, size 608, vtable 50DD68, create 40C4C0: the portal of Kurya
class CEvilTeleportController : public Lostpilots::CAnimatedObject {
public:
	enum State {
		kClosed = 0,
		kFadeIn = 1,
		kOpen = 2,
		kFadeOut = 3
	};

	Lostpilots::CRegion _rgnTeleport;	// +328: the area that hurts the hero
	int _linkedFireDoors = 0;		// +568: the id of the two doors
	int _unusedReset = 0;			// +572: zeroed by postLoad only
	int _state = 0;				// +576
	Lostpilots::CDxAnimatedObject *_doorLeft = nullptr;	// +580: DxEvilDoorLeft
	Lostpilots::CDxAnimatedObject *_doorRight = nullptr;	// +584: DxEvilDoorRight
	int _hurtDelay = 0;			// +588: counts down while the hero stands in the portal
	int _attackHeroDelayMax = 10;		// +592
	float _alphaVel = 0.001f;		// +596
	float _alpha = 0.0f;			// +600

	CEvilTeleportController();			// CEvilTeleportController_ctor (40C550)

	void setAlpha(float alpha);			// CEvilTeleportController_setAlpha (40C7C0)
	void open(int x, int y);			// CEvilTeleportController_open (40C800)
	void close();					// CEvilTeleportController_close (40C830)
	void setDoorsPos(int x, int y);			// CEvilTeleportController_setDoorsPos (40C850)
	bool isFullyOpen() const;			// CEvilTeleportController_isFullyOpen (40C890)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CEvilTeleportController_vf5 (40C640)
	virtual int update(int ms);			// CEvilTeleportController_vf9 (40C9F0)
	virtual int postLoad();				// CEvilTeleportController_vf14 (40C8A0)
};

// base CWalkerPecheneg, size 2152, vtable 50DCC8, create 40B170: the boss Kurya
class CPechenegKurya : public CWalkerPecheneg {
public:
	Lostpilots::WinPoint _spot[5];		// +2056: the places where Kurya appears (chooseAppearSpot)
	CLoc8Kryvzha *_kryvzha = nullptr;	// +2096
	CEvilTeleportController *_teleportA = nullptr;	// +2100: id 12025
	CEvilTeleportController *_teleportB = nullptr;	// +2104: id 12024
	Lostpilots::CAnimatedObject *_fire = nullptr;	// +2108: the CRessurectFire, id 12026
	int _targetX = 0;			// +2112: the end of the teleport
	int _targetY = 0;			// +2116
	int _portalCount = 0;			// +2120
	int _portalCountMax = 0;		// +2124: 10
	int _resurrections = 0;			// +2128: 3
	int _resurrectionsLeft = 0;		// +2132
	int _lifeCount = 0;			// +2136: 1
	int _lifeWait = 0;			// +2140
	int _goHeroX = 0;			// +2144: the x of the teleport B
	int _afterResurrection = 0;		// +2148

	CPechenegKurya();				// CPechenegKurya_ctor (40B200)
	CPechenegKurya(const CPechenegKurya &src);	// CPechenegKurya_ctorCopy (40B310)

	void findTeleportA();				// CPechenegKurya_findTeleportA (40B3C0)
	void findResurrectFire();			// CPechenegKurya_findResurrectFire (40B430)
	void findTeleportB();				// CPechenegKurya_findTeleportB (40B4A0)
	void findKryvzha();				// CPechenegKurya_findKryvzha (40B540)
	void startGoHero();				// CPechenegKurya_startGoHero (40B710)
	void startTeleportOut();			// CPechenegKurya_startTeleportOut (40B750)
	void finishTeleport();				// CPechenegKurya_finishTeleport (40B7B0)
	void startResurrection();			// CPechenegKurya_startResurrection (40BF00)
	void calcTeleportTarget(int a2, int a3);	// CPechenegKurya_calcTeleportTarget (40C130)
	void chooseTeleportSpot();			// CPechenegKurya_chooseTeleportSpot (40C1C0)
	void chooseAppearSpot();			// CPechenegKurya_chooseAppearSpot (40C2D0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual Lostpilots::CGameObject *clone();	// CPechenegKurya_vf6 (40B260)
	virtual int handleMessage(Command *msg, int parId);	// CPechenegKurya_vf7 (40C3C0)
	virtual int update(int ms);			// CPechenegKurya_vf9 (40B9D0)
	virtual int postLoad();				// CPechenegKurya_vf14 (40B5A0)
	virtual int takeDamage(int damage, int type);	// CPechenegKurya_vf25 (40C0B0)
	virtual int setDefaults();			// CPechenegKurya_vf32 (40B670)
	virtual int chooseJump();			// CPechenegKurya_vf38 (40B7E0)
};

// base CFloatingPlatform, size 560, vtable 50E1E8, create 4169D0: a cloud between two limits
class CCloud : public Lostpilots::CFloatingPlatform {
public:
	int _leftLimit = 0;			// +552
	int _rightLimit = 0;			// +556

	CCloud();					// CCloud_ctor (416A70)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CCloud_vf5 (416AC0)
	virtual int update(int ms);			// CCloud_vf9 (416BC0)
	virtual int postLoad();				// CCloud_vf14 (416B60)
	virtual int afterMove(int ms);			// CCloud_vf23 (416C70)
	virtual int createLine();				// CCloud_vf31 (416D30)
};

// base CDxAnimatedObject, size 464, vtable 50E674, create 41A330: the rain of fire particles
class CArmageddon : public Lostpilots::CDxAnimatedObject {
public:
	// one of the particles (28 bytes), the array is at +440
	struct Particle {
		int _x;			// +0
		int _y;			// +4
		float _speed;		// +8: the vertical speed
		float _acceleration;	// +12
		int _phase;		// +16: the phase of the movement, -1 when the explosion has ended
		int _ground;		// +20: the y where it explodes
		int _exploding;		// +24
	};

	int _idVisAlt = 0;			// +344: the movement of the explosion
	Lostpilots::CDxMovement _movementAlt;	// +348
	int _num = 0;				// +404: the number of the particles
	Lostpilots::WinPoint _maxOfs;	// +408
	Lostpilots::WinPoint _startPos;	// +416
	float _maxSpeed = 0.0f;		// +424
	float _minSpeed = 0.0f;		// +428
	float _maxAcc = 0.0f;			// +432
	float _minAcc = 0.0f;			// +436
	Common::Array<Particle> _particles;	// +440

	CArmageddon();					// CArmageddon_ctor (41A3D0)

	bool anyParticleAlive() const;			// CArmageddon_anyParticleAlive (41AA00)
	int start();					// CArmageddon_start (41ADC0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CArmageddon_vf5 (41A530)
	virtual int handleMessage(Command *msg, int parId);	// CArmageddon_vf7 (41A9D0)
	virtual int update(int ms);			// CArmageddon_vf9 (41AA40)
	virtual int postLoad();				// CArmageddon_vf14 (41A810)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset);	// CArmageddon_vf16 (41ACD0)
	virtual int load();				// CArmageddon_vf17 (41ABA0)
	virtual int unload();				// CArmageddon_vf18 (41ACB0)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
