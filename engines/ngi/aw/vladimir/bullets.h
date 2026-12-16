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

#ifndef NGI_VLADIMIR_BULLETS_H
#define NGI_VLADIMIR_BULLETS_H

#include "ngi/aw/lostpilots/classes.h"

namespace NGI {

namespace Vladimir {

enum {
	kBulletClassCount = 3,
	kPathBulletClassCount = 4
};

// the class records of the bullets of the game, registry.cpp adds them to the table
extern const Lostpilots::ClassInfo kBulletClasses[kBulletClassCount];
extern const Lostpilots::ClassInfo kPathBulletClasses[kPathBulletClassCount];

// CGaussBullet (5110D4, 536 bytes): the bullet of the level 1 hero
class CGaussBullet : public Lostpilots::CBullet {
public:
	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int explode(Lostpilots::CGameObject *other);		// CGaussBullet_explode (4804F0)
};

// CSearchBullet (552 bytes): flies in the direction of the nearest enemy in front of it
class CSearchBullet : public Lostpilots::CBullet {
public:
	int _startX2 = 0;		// +536: the position at the post load
	int _startY2 = 0;		// +540
	int _targetX = -1;		// +544: the position of the enemy that was found
	int _targetY = -1;		// +548

	CSearchBullet();						// CSearchBullet_ctor (4805D0)

	void findTarget();						// CSearchBullet_findTarget (480650)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int postLoad();						// CSearchBullet_postLoad (480D60)
};

// CMegaBullet (568 bytes): the fire of the hero, it flies in one of 16 directions
class CMegaBullet : public Lostpilots::CBullet {
public:
	int _megaFlags = 0;		// +536: 1 fire movements, 2 searches a target
	int _startX2 = -1;		// +540: the position at the post load
	int _startY2 = -1;		// +544
	int _targetX = -1;		// +548: the position of the enemy that was found
	int _targetY = -1;		// +552
	int _idDirMove = -1;		// +556: the direction movement that runs
	int _idExplodeFire = 0;		// +560: m_nIdExplodeFire
	int _idCycledFire = 0;		// +564: m_nIdCycledFire

	CMegaBullet();							// CMegaBullet_ctor (480E30)

	void setFlags(int flags);					// CMegaBullet_setFlags (480FE0)
	void findTarget();						// CMegaBullet_findTarget (481310)
	int updateDirectionMovement();					// CMegaBullet_updateDirectionMovement (480FF0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CMegaBullet_serialize (480EF0)
	virtual int postLoad();						// CMegaBullet_postLoad (481980)
	virtual int explode(Lostpilots::CGameObject *other);		// CMegaBullet_explode (481A00)
	virtual int assign(void *src);				// CMegaBullet_assign (480EB0)
};

// CDxAnimatedBullet (5112A0, 1224 bytes): a bullet with two DirectDraw animations
class CDxAnimatedBullet : public Lostpilots::CBullet {
public:
	Lostpilots::CDxAnimatedObject _fly;		// +536
	Lostpilots::CDxAnimatedObject _explodeAni;	// +880

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int postLoad();						// CDxAnimatedBullet_postLoad (481C90)
	virtual int update(int ms);					// CDxAnimatedBullet_update (481CD0)
	virtual int explode(Lostpilots::CGameObject *other);		// CDxAnimatedBullet_explode (481D70)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset);	// CDxAnimatedBullet_draw (481DF0)
	virtual int load();						// CDxAnimatedBullet_vf17 (481C50)
	virtual int unload();						// CDxAnimatedBullet_vf18 (481C20)
	virtual int assign(void *src);				// CDxAnimatedBullet_assign (481C10)
};

// CPathBullet (608 bytes): flies straight, then in a swirl
class CPathBullet : public Lostpilots::CBullet {
public:
	int _excentrX = 0;		// +536: m_nExcentrX
	int _excentrY = 0;		// +540: m_nExcentrY
	int _distX = 0;			// +544: m_nDistX, the length of the straight part
	int _k = 0;			// +548: the scale of the swirl, from the start height
	int _straight = 0;		// +552: the straight part is running
	double _angle = 0.0;		// +560
	double _length = 0.0;		// +568: the length of the speed
	double _step = 0.0;		// +576: the step of the angle
	int _speedX = 0;		// +584: the speed at the post load
	int _speedY = 0;		// +588
	double _jitterY = 0.0;		// +592
	double _jitterX = 0.0;		// +600

	CPathBullet();							// CPathBullet_ctor (481ED0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CPathBullet_serialize (482030)
	virtual int postLoad();						// CPathBullet_postLoad (481F60)
	virtual int update(int ms);					// CPathBullet_update (482110)
	virtual int assign(void *src);				// CPathBullet_assign (481F20)
};

// CPathGoBullet (616 bytes): circles around its target
class CPathGoBullet : public CPathBullet {
public:
	Lostpilots::CGameObject *_target = nullptr;	// +608

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int postLoad();						// CPathGoBullet_postLoad (482400)
	virtual int update(int ms);					// CPathGoBullet_update (482490)
	virtual int assign(void *src);				// CPathGoBullet_assign (4823E0)
};

// CBullet9Side (1088 bytes): flies, then bursts into eight bullets
class CBullet9Side : public Lostpilots::CBullet {
public:
	int _dist = 0;			// +536: the flight distance
	int _distMin = 0;		// +540: m_nDistanceMin
	int _distMax = 0;		// +544: m_nDistanceMax
	int _armed = 0;			// +548
	Lostpilots::CBullet _bullet;	// +552: m_Bullet, the template of the eight bullets

	CBullet9Side();							// CBullet9Side_ctor (482670)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CBullet9Side_serialize (482790)
	virtual int postLoad();						// CBullet9Side_postLoad (4828D0)
	virtual int update(int ms);					// CBullet9Side_update (482920)
	virtual int assign(void *src);				// CBullet9Side_assign (482740)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
