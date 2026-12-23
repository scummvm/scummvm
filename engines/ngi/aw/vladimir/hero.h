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

#ifndef NGI_VLADIMIR_HERO_H
#define NGI_VLADIMIR_HERO_H

#include "ngi/aw/lostpilots/classes.h"

namespace NGI {

namespace Vladimir {

extern const Lostpilots::ClassInfo kHeroClass;
extern const Lostpilots::ClassInfo kHeroKnyazVladimirClass;
extern const Lostpilots::ClassInfo kHKVHelperDataClass;
extern const Lostpilots::ClassInfo kImmortalPicClass;

// the rows of the four classes in the class table
enum {
	kHeroClassCount = 4
};

// CHKVHelperData (402AA0, 40 bytes): the jump offsets of one attack of a hero
class CHKVHelperData : public Lostpilots::CSerializable {
public:
	int _startJumpPhase = 0;		// +4
	Lostpilots::WinPoint _startJumpOffsLeft;	// +8
	Lostpilots::WinPoint _startJumpOffsRight;	// +16
	Lostpilots::WinPoint _startJumpOffs2Left;	// +24
	Lostpilots::WinPoint _startJumpOffs2Right;	// +32

	CHKVHelperData();						// CHKVHelperData_ctor (402B30)
	CHKVHelperData(const CHKVHelperData &src);			// CHKVHelperData_ctorCopy (402B70)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CHKVHelperData_vf5 (402BD0)
};

// CImmortalPic (406C40, 424 bytes): the shield effect of a hero that cannot be hurt
// the first movement is the one of CDxAnimatedObject, the second one is made from _idVisAlt
class CImmortalPic : public Lostpilots::CDxAnimatedObject {
public:
	int _idVisAlt = 0;			// +344
	int _idSnd = 0;			// +348
	int _active = 0;			// +352
	int _savedPhase = 0;			// +356
	int _difPhase = 0;			// +360
	Lostpilots::CDxMovement _movementAlt;	// +364

	CImmortalPic();							// CImmortalPic_ctor (406CD0)

	int setActive(int active);					// CImmortalPic_setActive (407140)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CImmortalPic_vf5 (406EF0)
	virtual int update(int ms);					// CImmortalPic_vf9 (406FD0)
	virtual int load();						// CImmortalPic_vf17 (406DC0)
	virtual int unload();						// CImmortalPic_vf18 (406ED0)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset);	// CImmortalPic_vf16 (407090)
};

// CHero (46CDA0, 640 bytes): the generic hero of vladimir, base of CHeroKnyazVladimir
// m_dwHeroFlags (+628) is CHeroBase::_heroFlags: 1 left, 2 right, 4 can jump, 8 moving,
// 0x10 in the air,
// 0x200 dead, 0x8000 invincible, 0x10000000 attacking, 0x20000000 turning, 0x40000000 attack made,
// 0x100000 to 0x2000000 bonuses
class CHero : public Lostpilots::CHeroBase {
public:
	int _idEndJumpSnd = 0;		// +624
	float _jumpToGoForce = 2.0f;		// +632: m_fJumptoGoForceRat

	CHero();							// CHero_ctor (46CDB0)

	bool canAct(int command);					// CHero_canAct (46D020)
	void setIdleStatics(int stop);					// CHero_setIdleStatics (46D430)
	void setForceX(double x);					// the x of the force, the old y, no z
	void endDialogIfTalking(int stopSound);				// CHero_endDialogIfTalking (46CC80)
	int getHeroFlags() const;					// CHero_getHeroFlags (46D480)
	void setHeroFlags(int flags);					// CHero_setHeroFlags (46D490)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CHero_vf5 (46CE10)
	virtual int handleMessage(Command *cmd, int parId);	// CHero_vf7 (46D090)
	virtual int update(int ms);					// CHero_vf9 (46D120)
	virtual int debugDraw(void *screen, Lostpilots::WinPoint *offset);	// CHero_vf10 (46D1E0)
	virtual int postLoad();						// CHero_vf14 (46D1A0)
	virtual int resetState();						// CHero_vf32 (46D350)
	virtual int goIdle();						// CHero_vf33 (46D410)
	virtual int copyState(Lostpilots::CHeroBase *src);			// CHero_vf34 (46CF00)

	virtual int onKeyUp(int command);				// CHero_vf38 (46D4A0)
	virtual int onKeyDown(int command);				// CHero_vf39 (46D4D0)
	virtual int stopMoving();					// CHero_vf40 (46D500)
	virtual int brake();						// CHero_vf41 (46D580)
	virtual int stopAndMove(int direction);				// CHero_vf42 (46D7D0)
	virtual int startMove(int direction);				// CHero_vf43 (46D800)
	virtual int stopMove(int direction);				// CHero_vf44 (46DA10)
	virtual int enterMove(int direction);				// CHero_vf45 (46D590)
	virtual int stopRun(int direction);				// CHero_vf46 (46D710)
	virtual int isInputBlocked(int command);			// CHero_vf47 (4FFA70)
	virtual int checkLanding();					// CHero_vf48 (46DC80)
	virtual int endJump();						// CHero_vf49 (46DCE0)
	virtual int startAirMove(int direction);			// CHero_vf50 (46DD40)
	virtual int jumpWhileMoving();					// CHero_vf51 (46DB10)
};

// CHeroKnyazVladimir (402FD0, 2224 bytes): the heroes of the levels
// (Alyosha, the brothers, Dobrynya, Vladimir, Boyan); offsets of the original in the comments
class CHeroKnyazVladimir : public CHero {
public:
	int _keepInvincible = 0;			// +640: set by postLoad, cleared by setInvincible
	int _idSndJumpStart = 0;		// +644
	int _jumpFlags = 0;			// +648: 0 none, 1 start, 2 air, 4 landing
	int _curNumLives = 1;			// +652
	int _maxNumLives = 1;			// +656
	int _curAttackIndex = 0;		// +660
	int _idLevelRestart = 0;		// +664
	float _jumpVelX = 0.0f;		// +668
	float _jumpVelY = 0.0f;		// +672
	float _extraJumpVelX = 0.0f;		// +676
	float _extraJumpVelY = 0.0f;		// +680
	float _extraJumpToGoForceRat = 0.0f;	// +684
	Common::Array<Lostpilots::CSerializable *> _bonuses;		// +688: CAwInvBonus
	Common::Array<Lostpilots::CSerializable *> _attacks;		// +708: CAttackDescription
	Common::Array<Lostpilots::CSerializable *> _helperData;	// +728: CHKVHelperData
	Common::Array<Lostpilots::CSerializable *> _secondaryMoveIds;	// +748: CMovementId
	Lostpilots::CAnimatedObject *_healthBar;			// +768: CCounter
	Lostpilots::CAwPicture _livesPic;				// +1432
	Common::Array<int> _idLooseSnds;				// +1768
	CImmortalPic _immortal;					// +1792
	int _looseDialogOpen = 0;		// +2216: the dialog of the lost game was opened

	CHeroKnyazVladimir();						// CHeroKnyazVladimir_ctor (403070)
	~CHeroKnyazVladimir();

	Lostpilots::CSerializable *getAttack() const;				// the attack of _curAttackIndex, null out of the array
	const CHKVHelperData *getHelper() const;			// the helper data of _curAttackIndex
	void applyBonus(Lostpilots::CAwInvItem *bonus);			// CHeroKnyazVladimir_applyBonus (404660)
	bool isBonusApplicable(Lostpilots::CAwInvItem *bonus);		// CHeroKnyazVladimir_isBonusApplicable (4048D0)
	int canTakeBonus(Lostpilots::CAwInvItem *bonus);		// CHeroKnyazVladimir_canTakeBonus (404940)
	void removeBonus(Lostpilots::CAwInvItem *bonus);		// CHeroKnyazVladimir_removeBonus (404950)
	void drawHud(void *screen);					// CHeroKnyazVladimir_drawHud (404FF0)
	int getAttackRole();						// CHeroKnyazVladimir_getAttackRole (4050F0)
	void jump();							// CHeroKnyazVladimir_jump (405130)
	void startAttack();					// CHeroKnyazVladimir_startAttack (405560)
	void updateBonuses(int ms);					// the loop at the end of CHeroKnyazVladimir_vf9
	void pollKeys();						// CHeroKnyazVladimir_pollKeys (405780)
	int getBonusValue(int id);					// CHeroKnyazVladimir_getBonusValue (4058B0)
	void startTurn(int statics, int movement, int flags);		// CHeroKnyazVladimir_startTurn (4059C0)
	void startWalk(int statics, int movement, int force, int flags);	// CHeroKnyazVladimir_startWalk (405A20)
	void drawHealthBar(void *screen);				// CHeroKnyazVladimir_drawHealthBar (405C80)
	void drawLives(void *screen);					// CHeroKnyazVladimir_drawLives (405D30)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CHeroKnyazVladimir_vf5 (403420)
	virtual int update(int ms);					// CHeroKnyazVladimir_vf9 (404A70)
	virtual int debugDraw(void *screen, Lostpilots::WinPoint *offset);	// CHeroKnyazVladimir_vf10 (4050B0)
	virtual int postLoad();						// CHeroKnyazVladimir_vf14 (404140)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset);	// CHeroKnyazVladimir_vf16 (405040)
	virtual int load();						// CHeroKnyazVladimir_vf17 (405B90)
	virtual int unload();						// CHeroKnyazVladimir_vf18 (405C20)
	virtual int onRemove();						// CHeroKnyazVladimir_vf29 (404F30)
	virtual int getMoveId(int role, int reverse);		// CHeroKnyazVladimir_vf30 (405AF0)
	virtual int takeDamage(int damage, int source);			// CHeroKnyazVladimir_vf25 (404540)
	virtual int resetState();						// CHeroKnyazVladimir_vf32 (405D90)
	virtual int copyState(Lostpilots::CHeroBase *src);			// CHeroKnyazVladimir_vf34 (404180)
	virtual int pickUp(Lostpilots::CAwInvItem *item);		// CHeroKnyazVladimir_vf35 (4041E0)
	virtual int setInvincible(int on);				// CHeroKnyazVladimir_vf37 (405E20)

	virtual int onKeyDown(int command);				// CHeroKnyazVladimir_vf39 (404470)
	virtual int stopMoving();					// CHeroKnyazVladimir_vf40 (4057F0)
	virtual int stopAndMove(int direction);				// nullsub_1 (405E10)
	virtual int enterMove(int direction);				// CHeroKnyazVladimir_vf45 (405950)
	virtual int isInputBlocked(int command);			// CHeroKnyazVladimir_vf47 (404450)
	virtual int startAirMove(int direction);			// CHeroKnyazVladimir_vf50 (405680)
	virtual int jumpWhileMoving();					// CHeroKnyazVladimir_vf51 (405900)
};

// hero_isCommandDown (405760): the game command n is held
bool hero_isCommandDown(int command);
// hero_rangeOverlap (414090) and range_overlap (40D8E0)
int hero_rangeOverlap(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int *a8);
int range_overlap(int a1, int a2, int a3, int a4);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
