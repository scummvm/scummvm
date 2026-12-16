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

#ifndef NGI_VLADIMIR_ATTACKS_H
#define NGI_VLADIMIR_ATTACKS_H

#include "ngi/aw/lostpilots/classes.h"

namespace NGI {

namespace Vladimir {

class CFloatPolygon;

enum {
	kAttackClassCount = 3
};

// the class records of the attack descriptions, registry.cpp adds them to the table
extern const Lostpilots::ClassInfo kAttackClasses[kAttackClassCount];

// CAttackDescription (512F04, 20 bytes): what an enemy does when it attacks
class CAttackDescription : public Lostpilots::CStaticGameObject {
public:
	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	// slot 6: the attack at the position in the phase of the movement, true when it was made
	virtual int attack(int flags, Lostpilots::WinPoint *pos, int phase);	// common_returnFalse_3args (49D990)
	// slot 7: the movement of the attack for the direction and the kind in the flags
	virtual int getMoveId(int flags);				// MotionController_defReturn0_b (4FFA70)
	// slot 8
	virtual int debugDraw(void *screen, Lostpilots::WinPoint *offset);	// nullsub_11 (4A1120)
	// slot 9: the load of the scene, false when a part is missing
	virtual int load();						// common_returnTrue (4FBFF0)
	// slot 10: the unload of the scene
	virtual void unload();						// nullsub_8 (4FD120)
};

// CCloseAttackDescription (512F30, 96 bytes): a blow, the polygons of the phases hit objects
class CCloseAttackDescription : public CAttackDescription {
public:
	int _idMoveLeft = 0;			// +20: m_nIdMoveLeft
	int _idMoveRight = 0;			// +24: m_nIdMoveRight
	int _startPhase = 0;			// +28: m_nStartPhase
	Common::Array<Lostpilots::CSerializable *> _leftPolys;	// +32: m_aLeftPolys, CFloatPolygon
	Common::Array<Lostpilots::CSerializable *> _rightPolys;	// +52: m_aRightPolys
	int _attackHitpoints = 0;		// +72: m_nAttackHitpoints
	int _targetCatbits = 0;			// +76: m_dwTargetCatbits
	CFloatPolygon *_debugPoly = nullptr;	// +80: the polygon of the last attack, in the debug mode
	int _idSound = 0;			// +84: m_nIdSound
	int _secondaryCatbits = 0;		// +88: m_dwSecondaryTargetCatbits
	int _secondaryPhase = 0;		// +92: m_nSecondaryTargetAttackPhase

	CCloseAttackDescription();					// CCloseAttackDescription_ctor (49DA30)
	~CCloseAttackDescription();					// CCloseAttackDescription_dtorBody (49DAB0)

	void hit(Lostpilots::CGameObject *target);			// CCloseAttackDescription_hit (49E3D0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CCloseAttackDescription_serialize (49DBB0)
	virtual int attack(int flags, Lostpilots::WinPoint *pos, int phase);	// CCloseAttackDescription_attack (49E0F0)
	virtual int getMoveId(int flags);				// CCloseAttackDescription_getMoveId (49E0D0)
	virtual int debugDraw(void *screen, Lostpilots::WinPoint *offset);	// CCloseAttackDescription_debugDraw (49E470)
};

// CRangedAttackDescription (512F70, 64 bytes): a shot, the bullets are copies of the templates
class CRangedAttackDescription : public CAttackDescription {
public:
	int _shootPhase = 0;			// +20: m_nShootPhase
	Common::Array<int> _movements;		// +24: m_aMovements
	Common::Array<Lostpilots::CSerializable *> _bullets;	// +44: m_aBullets, the templates

	CRangedAttackDescription();					// CRangedAttackDescription_ctor (49E530)
	~CRangedAttackDescription();					// CRangedAttackDescription_dtorBody (49E590)

	bool isShootPhase(int phase) const;				// CRangedAttackDescription_isShootPhase (49EC50)
	Lostpilots::CSerializable *cloneBullet(int index);		// CRangedAttackDescription_cloneBullet (49EC70)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CRangedAttackDescription_serialize (49E650)
	virtual int attack(int flags, Lostpilots::WinPoint *pos, int phase);	// CRangedAttackDescription_attack (49EA00)
	virtual int getMoveId(int flags);				// CRangedAttackDescription_getMoveId (49EBD0)
	virtual int load();						// CRangedAttackDescription_vf9 (49ECA0)
	virtual void unload();						// CRangedAttackDescription_unload (49ECE0)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
