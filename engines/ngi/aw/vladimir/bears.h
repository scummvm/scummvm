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

#ifndef NGI_VLADIMIR_BEARS_H
#define NGI_VLADIMIR_BEARS_H

#include "ngi/aw/lostpilots/classes.h"
#include "ngi/aw/vladimir/bullets.h"
#include "ngi/aw/vladimir/pecheneg.h"

// The bears of the level 5 of vladimir.exe: the archer, the one with the ball and the protected one

namespace NGI {

namespace Vladimir {

extern const Lostpilots::ClassInfo kLoc5BearClass;
extern const Lostpilots::ClassInfo kLoc5BearBullet9Class;
extern const Lostpilots::ClassInfo kLoc5BearProtectedClass;

// the values of _model
enum BearModel {
	kBearProtected = 10237,
	kBearBullet9 = 10238,
	kBearSimple = 10239
};

// base CPecheneg, size 2120, vtable 50E26C, create 416D60: the bear, _model is what it throws
class CLoc5Bear : public CPecheneg {
public:
	int _model = 0;			// +2080
	int _altDelay = 0;			// +2084: counts down to the next alternative attack
	int _altDelayMax = 0;			// +2088: 660
	int _altAttack = 0;			// +2092: the alternative attack runs
	Lostpilots::WinPoint _firstSloBall;	// +2096
	Lostpilots::WinPoint _secondSloBall;	// +2104
	Lostpilots::WinPoint _thridSloBall;	// +2112

	CLoc5Bear();					// CLoc5Bear_ctor (416DE0)
	CLoc5Bear(const CLoc5Bear &src);		// CLoc5Bear_copyCtor (416EB0)

	void runAttack(int index);			// the state 13 of CLoc5Bear_vf9 (417470)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CLoc5Bear_vf5 (417170)
	virtual Lostpilots::CGameObject *clone();	// CLoc5Bear_clone (416E30)
	virtual int update(int ms);			// CLoc5Bear_vf9 (417470)
	virtual int postLoad();				// CLoc5Bear_vf14 (417440)
	virtual void stopMoving();			// CLoc5Bear_vf34 (4178B0)
	virtual void startPatrolWalk();			// CLoc5Bear_vf35 (417910)
	virtual int setDefaults();			// CLoc5Bear_vf32 (416F90)
	virtual int chooseJump();			// CLoc5Bear_vf38 (416FF0)
	virtual int tryJump();				// slot 39: CWalkerPecheneg_vf39 (40B980)
	virtual int senseDiagonal();			// CLoc5Bear_vf41 (417820)
	virtual void startArrowPrepare();		// CLoc5Bear_vf43 (417860)
	virtual int pickDiagonalAttack();		// CLoc5Bear_vf45 (4177D0)
};

// base CLoc5Bear, size 2120, vtable 50E324, create 417960: the bear that shoots nine bullets
class CLoc5BearBullet9 : public CLoc5Bear {
public:
	CLoc5BearBullet9();				// CLoc5BearBullet9_ctor (4179F0)
	CLoc5BearBullet9(const CLoc5BearBullet9 &src);	// CLoc5BearBullet9_copyCtor (417AC0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual Lostpilots::CGameObject *clone();	// CLoc5BearBullet9_clone (417A40)
	virtual int update(int ms);			// CLoc5BearBullet9_vf9 (417B10)
	virtual int setDefaults();			// CLoc5BearBullet9_vf32 (417AF0)
};

// base CLoc5Bear, size 2752, vtable 50E3DC, create 417D60: the bear with the bullets around it
class CLoc5BearProtected : public CLoc5Bear {
public:
	CPathGoBullet _pathGoBullet;		// +2120: the template of the bullets
	int _countBulletMax = 0;		// +2736: 5
	int _bulletDelay = 0;			// +2740: counts down
	int _bulletDelayMax = 0;		// +2744: 110

	CLoc5BearProtected();				// CLoc5BearProtected_ctor (417E00)
	CLoc5BearProtected(const CLoc5BearProtected &src);	// CLoc5BearProtected_copyCtor (417ED0)

	bool canFire();					// CLoc5BearProtected_canFire (418220)
	void spawnBullet();				// CLoc5BearProtected_spawnBullet (4182A0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CLoc5BearProtected_vf5 (417FB0)
	virtual Lostpilots::CGameObject *clone();	// CLoc5BearProtected_clone (417E50)
	virtual int update(int ms);			// CLoc5BearProtected_vf9 (4183B0)
	virtual int postLoad();				// CLoc5BearProtected_vf14 (418380)
	virtual int takeDamage(int damage, int type);	// CLoc5BearProtected_vf25 (4180F0)
	virtual int setDefaults();			// CLoc5BearProtected_vf32 (418200)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
