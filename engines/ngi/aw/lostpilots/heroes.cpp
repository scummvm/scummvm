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

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// CSlugaLine_ctor (402400)
CSlugaLine::CSlugaLine() {
	_anchor.left = 0;
	_anchor.top = 0;
	_anchor.right = 0;
	_anchor.bottom = 0;
}

// CSlugaLine_vf5 (402550)
int CSlugaLine::serialize(GameVar *node, int save, int flag) {
	return CLine::serialize(node, save, flag);
}

// CSlugaLine_updateAnchor (402690)
void CSlugaLine::updateAnchor() {
	const WinRect bounds = _region.getBoundsRect();

	_anchor.left = bounds.left;
	_anchor.top = bounds.top - 60;
	_anchor.right = bounds.right;
	_anchor.bottom = bounds.top;
}

// CSlugaLine_vf13 (402570)
int CSlugaLine::postLoad() {
	CPhysicalObject::postLoad();
	updateAnchor();

	return 1;
}

// CSlugaLine_applyHeroScale (402700)
void CSlugaLine::applyHeroScale() {
	if (_hero && _hero->_body) {
		PhysMass mass;

		odeMassSetZero(&mass);
		odeMassSetParameters(&mass, (double)(_count + 1), 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
		odeBodySetMass(_hero->_body, &mass);
	}
}

// CSlugaLine_vf23 (402590)
int CSlugaLine::afterMove(int ms) {
	CLine::afterMove(ms);

	if (!_active)
		return 0;

	Common::Array<CGameObject *> found;

	updateAnchor();

	if (!Scene_findObjectsInRect(getCurrentScene(), _anchor, found, "CHero", _hero)) {
		_count = 0;
		_active = 0;
		applyHeroScale();

		return 0;
	}

	if (_count != (int)found.size()) {
		_count = found.size();
		applyHeroScale();
	}

	if ((CGameObject_getFlags(_hero) & 0x1000) && !found.empty()) {
		for (uint i = 0; i < found.size(); i++)
			static_cast<CPhysicalObject *>(found[i])->setSpeedX((float)_hero->_curState._speedX, _hero->_curState._speedDir,
					(int)(intptr_t)_body);
	}

	return found.size();
}

// CSlugaLine_vf24 (4027A0)
int CSlugaLine::onContact(CCollision *info) {
	if (!_active && _hero != info->_other && isKindOf(info->_other, "CHero"))
		_active = 1;

	return _active;
}

// CHeroShef_ctor (402A40)
CHeroShef::CHeroShef() {
	_bulletLeft._categoryBits = 1;
	_bulletLeft._collideBits = -3;
	_bulletRight._categoryBits = 1;
	_bulletRight._collideBits = -3;
	_heroFlags |= 0x80000;
	_field1008 = 38;
}

// CHeroShef_vf5 (402B80)
int CHeroShef::serialize(GameVar *node, int save, int flag) {
	CHero::serialize(node, save, flag);

	if (save)
		return 0;

	if (flag) {
		GameVar *start = findSubVar(node, "POINT", "m_ptBullStart");

		_bullStartX = start ? start->getAttrAsInt("x") : 0;
		_bullStartY = start ? start->getAttrAsInt("y") : 0;

		GameVar *left = findSubVar(node, "CShefBullet", "m_BulletLeft");

		if (left)
			_bulletLeft.serialize(left, 0, flag);

		GameVar *right = findSubVar(node, "CShefBullet", "m_BulletRight");

		if (right)
			return _bulletRight.serialize(right, 0, flag);
	}

	return 0;
}

// CHeroShef_vf6 (403260)
int CHeroShef::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd == 17) {
		if (cmd->_messageNum == 104) {
			shoot();
			return 1;
		}

		if (cmd->_messageNum == 106) {
			melee();
			return 1;
		}
	}

	return CHero::handleMessage(cmd, parId);
}

// CHeroShef_vf7 (4032A0)
int CHeroShef::onTick(int dt) {
	return 0;
}

// CHeroShef_vf31 (4032D0)
static int heroUseItem(CHero *hero, CAwInvItem *item) {
	const int id = StaticGameObject_getId(item);

	if (id == 335) {
		if (hero->_curHitpoints >= hero->_maxHitpoints)
			return 0;

		hero->_curHitpoints++;

		if (hero->_curHitpoints > hero->_maxHitpoints)
			hero->_curHitpoints = hero->_maxHitpoints;

		return 1;
	}

	if (id == 740 && !(hero->_heroFlags & 0x8000)) {
		hero->_heroFlags |= 0x8000;
		return 1;
	}

	return 0;
}

// CHeroShef_vf31 (4032D0), shared with CHeroSluga and CHeroKollega
int CHeroShef::useItem(CAwInvItem *item) {
	return heroUseItem(this, item);
}

int CHeroSluga::useItem(CAwInvItem *item) {
	return heroUseItem(this, item);
}

int CHeroKollega::useItem(CAwInvItem *item) {
	return heroUseItem(this, item);
}

// CHeroShef_vf32 (403360)
int CHeroShef::resetState() {
	CHero::resetState();
	_heroFlags |= 0x80000;

	return _heroFlags;
}

// CHeroShef_vf37 (403340)
int CHeroShef::onControlLost() {
	if (_heroFlags & 0x800) {
		_heroFlags &= ~8;
		return _heroFlags;
	}

	return goIdle();
}

// CHeroShef_vf34 (402D90)
void CHeroShef::onAction1() {
	if (_heroFlags & 0x50E0)
		return;

	goIdle();

	int role;

	if (_heroFlags & 1) {
		role = (g_ngi->_rnd.getRandomNumber(32767) & 1) == 0 ? 4 : 16;
	} else if (_heroFlags & 2) {
		role = (g_ngi->_rnd.getRandomNumber(32767) & 1) == 0 ? 5 : 17;
	} else {
		_heroFlags = (_heroFlags & ~0x40000) | 0x800;
		return;
	}

	playMovement(getMoveId(role, 0), 0);
}

// CHeroShef_vf35 (402E40)
void CHeroShef::onAction2() {
	if (_heroFlags & 0x50E0)
		return;

	goIdle();

	if (_heroFlags & 1) {
		playMovement(getMoveId(14, 0), 0);
	} else if (_heroFlags & 2) {
		playMovement(getMoveId(15, 0), 0);
	} else {
		_heroFlags = (_heroFlags & ~0x40000) | 0x800;
	}
}

// CHeroShef_shoot (402EB0)
void CHeroShef::shoot() {
	warning("STUB/untested: CHeroShef::shoot (402EB0)");
}

// CHeroShef_melee (4030D0)
void CHeroShef::melee() {
	warning("STUB/untested: CHeroShef::melee (4030D0)");
}

// CHeroKollega_ctor (4043A0)
CHeroKollega::CHeroKollega() {
	_field1000 = 0;
	_field1004 = -2;
	_field1008 = 38;
}

// CHeroKollega_vf5 (404410)
int CHeroKollega::serialize(GameVar *node, int save, int flag) {
	CHero::serialize(node, save, flag);

	if (save)
		return 0;

	_delayBeforeRun = Serializable_getInt(node, "m_nDelayBeforeRun");
	_extraForceRun = Serializable_getInt(node, "m_nExtraForceRun");
	_extraVelJump = Serializable_getInt(node, "m_nExtraVelJump");
	_jumpFlags = Serializable_getInt(node, "m_dwJumpFlags");
	_timeLeft = Serializable_getInt(node, "m_nTimeLeft");

	return _timeLeft;
}

// CHeroKollega_vf46 (404560)
int CHeroKollega::copyStateFrom(CHero *src) {
	CHeroKollega *other = dynamic_cast<CHeroKollega *>(src);

	if (!other)
		return 0;

	CHero::copyState(src);
	_timeLeft = other->_timeLeft;
	_jumpFlags = other->_jumpFlags;

	return _timeLeft;
}

// CHeroKollega_endAction (4045A0)
void CHeroKollega::endAction() {
	if (_flags & 0x10) {
		land();
		_heroFlags = (_heroFlags & 0xFFFBAF0F) | (_heroFlags & 0xB) | 4;
	}
}

// CHeroKollega_vf36 (405170)
int CHeroKollega::onAction1Up() {
	if (_heroFlags & 0x10)
		_field980 = 200;

	return _heroFlags & 0x10;
}

// CHeroKollega_vf44 (405280)
int CHeroKollega::land() {
	CHero::land();
	_heroFlags &= 0xCFFFFFFF;

	return _heroFlags;
}

// CHeroKollega_vf40 (4052A0)
int CHeroKollega::beginWalk(int direction) {
	const int result = CHero::beginWalk(direction);

	_timeLeft = _delayBeforeRun;
	_heroFlags = (_heroFlags & 0xEFFFFFFF) | 0x20000000;

	return result;
}

// CHeroKollega_vf41 (4052E0)
int CHeroKollega::stopWalk(int direction) {
	CHero::stopWalk(direction);
	_heroFlags &= 0xCFFFFFFF;

	return _heroFlags;
}

// CHeroKollega_vf42 (405310)
int CHeroKollega::startClimb(int direction) {
	if (!CHero::startClimb(direction))
		return 0;

	_heroFlags &= 0xCFFFFFFF;

	return 1;
}

// CHeroKollega_vf39 (405350)
int CHeroKollega::pushWall() {
	if (!CHero::pushWall())
		return 0;

	_heroFlags &= 0xCFFFFFFF;

	return 1;
}

// CHeroKollega_vf33 (4054A0)
int CHeroKollega::goIdle() {
	_heroFlags &= 0xCFFFFFFF;

	return CHero::goIdle();
}

} // End of namespace Lostpilots

} // End of namespace NGI
