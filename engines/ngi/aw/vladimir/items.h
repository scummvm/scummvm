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

#ifndef NGI_VLADIMIR_ITEMS_H
#define NGI_VLADIMIR_ITEMS_H

#include "ngi/aw/lostpilots/classes.h"
#include "ngi/aw/vladimir/hud.h"

// The inventory bonus and the rolling stone of vladimir.exe

namespace NGI {

namespace Vladimir {

extern const Lostpilots::ClassInfo kAwInvBonusClass;
extern const Lostpilots::ClassInfo kAwMovingKillerClass;

// CAwInvBonus (510D28, 728 bytes): a timed bonus in the inventory of the hero
class CAwInvBonus : public Lostpilots::CAwInvItem {
public:
	CCounter _vis;				// +56: the bar of the time left
	int _delay = 0;			// +720: the time left, 30000 is one charge
	int _maxDelay = 0;			// +724

	CAwInvBonus();				// CAwInvBonus_ctor (47B4E0)
	CAwInvBonus(const CAwInvBonus &src);	// CAwInvBonus_copyCtor (47B560)

	int getCharges() const;			// CAwInvBonus_getCharges (47B640)
	int postLoadCounter();				// CAwInvBonus_vf9 (47B7B0)
	void decDelay(int ms);			// CAwInvBonus_decDelay (47B8A0)
	bool isExpired() const;			// CAwInvBonus_isExpired (47B8D0)
	void warnTick();			// CAwInvBonus_warnTick (47B8E0)
	void addDelay(const CAwInvBonus *other);	// CAwInvBonus_addDelay (47B910)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// CAwInvBonus_vf5 (47B670)
	virtual void loadImages() override;				// CAwInvBonus_vf7 (47B7C0)
	virtual void freeImages() override;				// CAwInvBonus_vf8 (47B7E0)
	virtual int startMove(void *surface, int x, int y) override;	// CAwInvBonus_vf6 (47B800)
};

// CAwMovingKiller (511A30, 512 bytes): a stone that rolls over the level and hurts
class CAwMovingKiller : public Lostpilots::CAwCylinderKiller {
public:
	int _idMoveLeft = 0;			// +496
	int _idMoveRight = 0;			// +500
	float _rollingForce = 0;		// +504

	CAwMovingKiller();			// 4876E0 (the IDB name is CSlugaLine_ctor)
	CAwMovingKiller(const CAwMovingKiller &src);	// 487790 (the IDB name is CSlugaLine_ctorCopy)

	bool canHit(Lostpilots::CGameObject *other);	// CAwMovingKiller_canHit (4879D0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual Lostpilots::CGameObject *clone() override;			// 487710 (the IDB name is CLoc3Sniper_clone)
	virtual int serialize(GameVar *node, int save, int flag) override;	// CAwMovingKiller_serialize (487870)
	virtual int postLoad() override;					// CAwMovingKiller_postLoad (487950)
	virtual int onContact(Lostpilots::CCollision *info) override;		// CAwMovingKiller_onContact (487B00)
	virtual int onRemove() override;					// CAwMovingKiller_onRemove (4877E0)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
