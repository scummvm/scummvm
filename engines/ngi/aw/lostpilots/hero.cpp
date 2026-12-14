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

// CHero_ctor (465960)
CHero::CHero() {
	for (int i = 0; i < 4; i++)
		_inv[i] = nullptr;

	_categoryBits = 2;
	_collideBits = -103;
}

// CHero_getInvItem (4684E0)
CAwInvItem *CHero::getInvItem(int slot) const {
	if (slot < 0)
		return nullptr;

	return _inv[slot];
}

// CHero_addInvItem (4683F0)
int CHero::addInvItem(const CAwInvItem *item) {
	int slot = 0;

	while (_inv[slot]) {
		if (++slot >= 4)
			return 0;
	}

	_inv[slot] = new CAwInvItem(*item);

	return 1;
}

// CHero_removeInvItem (468500)
int CHero::removeInvItem(int slot) {
	if (slot < 0 || !_inv[slot])
		return 0;

	delete _inv[slot];
	_inv[slot] = nullptr;

	for (int i = slot; i < 3; i++) {
		_inv[i] = _inv[i + 1];
		_inv[i + 1] = nullptr;
	}

	return 1;
}

// CHero_removeInvItemById (468580)
int CHero::removeInvItemById(const CAwInvItem *item) {
	for (int i = 0; i < 4; i++) {
		if (_inv[i] == item) {
			removeInvItem(i);
			return 1;
		}
	}

	return 0;
}

// CHero_cycleInvItem (4685B0)
int CHero::cycleInvItem(int step) {
	_curSlot += step;

	if (_curSlot > 3)
		_curSlot = 0;
	else if (_curSlot < 0)
		_curSlot = 3;

	return _curSlot;
}

int CHero_addInvItem(CHero *hero, CAwInvItem *item) {
	return hero->addInvItem(item);
}

int CHero_cycleInvItem(CHero *hero, int step) {
	return hero->cycleInvItem(step);
}

// CHero_getCurInvItem (4684D0)
CAwInvItem *CHero_getCurInvItem(CHero *hero) {
	return hero->getInvItem(hero->_curSlot);
}

int CHero_removeInvItemById(CHero *hero, CAwInvItem *item) {
	return hero->removeInvItemById(item);
}

CAwInvItem *CHero_getInvItem(CHero *hero, int slot) {
	return hero->getInvItem(slot);
}

int CHero_getCurSlot(CHero *hero) {
	return hero->_curSlot;
}

// CHero_vf5 (465E50)
int CHero::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	if (save)
		return 0;

	_idIconLive = Serializable_getInt(node, "m_nIdIconLive");
	_idIconDead = Serializable_getInt(node, "m_nIdIconDead");
	_idEndJumpSnd = Serializable_getInt(node, "m_nIdEndJumpSnd");
	_idEndFastJumpSnd = Serializable_getInt(node, "m_nIdEndFastJumpSnd");

	for (int i = 0; i < 4; i++) {
		delete _inv[i];
		_inv[i] = nullptr;
	}

	if (flag) {
		GameVar *items = findSubVar(node, "ARRAY", "m_aInventory");

		if (items) {
			int slot = 0;

			for (GameVar *child = items->_subVars; child && slot < 4; child = child->_nextVarObj) {
				CSerializable *object = Serializable_createByName(child->_varName.c_str());

				if (!object)
					continue;

				object->serialize(child, 0, flag);
				_inv[slot++] = static_cast<CAwInvItem *>(object);
			}
		}
	}

	_curSlot = Serializable_getInt(node, "m_iCurInvItem");
	_heroFlags = Serializable_getInt(node, "m_dwHeroFlags");

	if (flag) {
		GameVar *hud = findSubVar(node, "CAnimatedObject", "m_Nimb");

		if (hud)
			return _hud.serialize(hud, 0, flag);
	}

	return _heroFlags;
}

// CHero_vf6 (4664A0)
int CHero::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != 17)
		return 0;

	switch (cmd->_messageNum) {
	case 103:
		takeDamage(cmd->_auxParam, cmd->_invId);
		return 1;
	case 111:
		goIdle();
		return 1;
	default:
		return 0;
	}
}

// CHero_normalizeFlags (466580)
void CHero::normalizeFlags() {
	if (!(_flags & 0x100))
		return;

	if (_heroFlags & 0x10) {
		_flags &= ~0x100;
	} else {
		if (_flags & 0x10)
			_flags &= ~0x100;

		_flags = (_flags & ~0xFF) | (_flags & 0xF) | 0x10;
	}
}

// CHero_setIdleStatics (468640)
void CHero::setIdleStatics(int stop) {
	if (stop)
		goIdle();

	setStatics(getMoveId((_heroFlags & 1) ? 10 : 11, 0));
}

// CHero_vf33 (4685F0)
int CHero::goIdle() {
	stopTalking();
	stop();
	resetToStatics();
	_heroFlags &= ~0x2008;

	if (_heroFlags & 0x50E0)
		_heroFlags = (_heroFlags & ~0xFF) | ((_heroFlags & 0x1F) | 0x20);
	else
		setIdleStatics(0);

	return _heroFlags;
}

// CHero_vf37 (4693D0)
int CHero::onControlLost() {
	return goIdle();
}

// CHero_vf43 (4694A0)
int CHero::standIdle() {
	setIdleStatics(0);
	return 0;
}

// CHero_vf30 (469430)
int CHero::startTalkMovement() {
	return startMovement(getMoveId((_heroFlags & 1) ? 90 : 91, 0));
}

// CHero_endDialogIfTalking (469470)
void CHero::endDialogIfTalking(int stopSound) {
	if (isTalking() && dialogFlag0Clear())
		endDialogLine(stopSound);
}

// CHero_vf17 (468AA0)
int CHero::unload() {
	_hud.unload();
	return CVisibleObject::unload();
}

// CHero_vf16 (468A20)
int CHero::load() {
	if (!CAnimatedObject::load())
		return 0;

	CRepository *repo = getProject()->_currentRepo;

	if (!_iconLive)
		_iconLive = Repository_getTexture(repo, _idIconLive);

	if (!_iconDead)
		_iconDead = Repository_getTexture(repo, _idIconDead);

	_hud.load();

	return 1;
}

// CHero_vf13 (469350)
int CHero::postLoad() {
	CCharacter::postLoad();
	_hud.postLoad();

	if (_heroFlags & 0x50E0) {
		resetToStatics();
		setStaticsOfMovement(3);
		_offX = 0;
		_offY = 0;
	} else {
		setStatics(_idBaseStatics);
		_offX = 0;
		_offY = 0;
		setIdleStatics(0);
	}

	return 1;
}

// CHero_vf41 (468CA0)
int CHero::stopWalk(int direction) {
	_heroFlags &= ~8;

	LPPoint force = getForce();

	force.x = 0.0;
	setForce(force);
	setStatics(getMoveId(direction == 9 ? 10 : 11, 0));

	return 0;
}

// CHero_vf40 (468B10)
int CHero::beginWalk(int direction) {
	_heroFlags &= ~3;

	if (_heroFlags & 0x2000)
		_heroFlags &= ~0x2000;

	_heroFlags |= direction;

	LPPoint force = getForce();

	if (direction == 9) {
		setStatics(getMoveId(10, 0));
		force.x = -(double)_goForce;
		setForce(force);

		return startMovement(getMoveId(1, 0));
	}

	setStatics(getMoveId(11, 0));
	force.x = (double)_goForce;
	setForce(force);

	return startMovement(getMoveId(2, 0));
}

// CHero_vf39 (468990)
int CHero::pushWall() {
	if (!(_heroFlags & 8) || (_heroFlags & 0x2000) || !(_heroFlags & 4) || (_heroFlags & 0x5E00))
		return 0;

	resetToStatics();

	const int oldFlags = _heroFlags;

	_heroFlags |= 0x2000;

	if (oldFlags & 1) {
		startMovement(getMoveId(34, 0));
		return 1;
	}

	if (_heroFlags & 2)
		startMovement(getMoveId(35, 0));

	return 1;
}

// CHero_vf45 (468900)
int CHero::startAirMove(int direction) {
	if (direction != 1 && direction != 2)
		return direction - 2;

	resetToStatics();

	const bool fast = (_heroFlags & 0x40000) != 0;
	int role;

	if (direction == 1)
		role = fast ? 82 : 80;
	else
		role = fast ? 83 : 81;

	return startMovement(getMoveId(role, 0));
}

// CHero_vf44 (468830)
int CHero::land() {
	resetToStatics();

	const bool fast = (_heroFlags & 0x40000) != 0;

	if (fast) {
		if (_idEndJumpSnd)
			startSound(_idEndFastJumpSnd, 0);
	} else if (_idEndJumpSnd) {
		startSound(_idEndJumpSnd, 0);
	}

	if (_heroFlags & 1)
		return startMovement(getMoveId(fast ? 86 : 84, 0));

	if (_heroFlags & 2)
		return startMovement(getMoveId(fast ? 87 : 85, 0));

	return 0;
}

// CHero_getStateMovementId (469000)
int CHero::getStateMovementId(int state) {
	static const int roles[] = { 50, 52, 54, 56, 58, 0, 60 };

	if (state < 1 || state > 7 || state == 6)
		return 0;

	return getMoveId(roles[state - 1] + ((_heroFlags & 1) ? 0 : 1), 0);
}

// CHero_vf32 (469120)
int CHero::resetState() {
	_heroFlags = 6;
	_flags |= 1;
	_field980 = 0;
	_curHitpoints = _maxHitpoints;

	for (int i = 0; i < 4; i++) {
		delete _inv[i];
		_inv[i] = nullptr;
	}

	_curSlot = 0;
	setForce(LPPoint());
	setVelState(LPPoint());
	_gravityOff = 0;
	_curMoveId = 0;
	_curStaticsId = _idBaseStatics;
	_cycled = 0;
	_categoryBits = 2;
	_collideBits = -103;

	return 0;
}

// CHero_vf31 (4545F0)
int CHero::useItem(CAwInvItem *item) {
	return 0;
}

// CHero_vf38 (465BA0)
int CHero::copyState(CHero *src) {
	for (int i = 0; i < 4; i++) {
		delete _inv[i];
		_inv[i] = src->_inv[i] ? new CAwInvItem(*src->_inv[i]) : nullptr;
	}

	_heroFlags = src->_heroFlags;
	_curHitpoints = src->_curHitpoints;
	_gravityOff = src->_gravityOff;
	_categoryBits = src->_categoryBits;
	_collideBits = src->_collideBits;
	_flags = src->_flags;
	_curState._vel = src->_curState._vel;
	_curState._force = src->_curState._force;
	_curMoveId = src->_curMoveId;
	_curStaticsId = src->_curStaticsId;
	_cycled = src->_cycled;

	return _cycled;
}

// CHero_checkFastFall (467F30)
void CHero::checkFastFall() {
	if (!(_heroFlags & 0x40000) && odeBodyGetLinearVel(_body)[1] > 12.5) {
		_heroFlags |= 0x40000;
		resetToStatics();

		if (_heroFlags & 1)
			playMovement(getMoveId(82, 0), 0);
		else if (_heroFlags & 2)
			playMovement(getMoveId(83, 0), 0);
	}
}

// CHero_vf23 (467CE0)
int CHero::afterMove(int ms) {
	if (_heroFlags & 0x10000) {
		odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
		return 0;
	}

	if (_heroFlags & 0x40) {
		// FloatPoint (0, -m_nLadderForce, 0) minus the velocity, scaled by 10
		odeBodyAddForce(_body, (0.0 - _curState._vel.x) * 10.0, (-(double)_ladderForce - _curState._vel.y) * 10.0,
				(0.0 - _curState._vel.z) * 10.0);
	} else if (_heroFlags & 0x80) {
		odeBodyAddForce(_body, (0.0 - _curState._vel.x) * 10.0, ((double)_ladderForce - _curState._vel.y) * 10.0,
				(0.0 - _curState._vel.z) * 10.0);
	} else if (_heroFlags & 0x10) {
		checkFastFall();
	}

	return CPhysicalObject::afterMove(ms);
}

// CHero_vf24 (4693E0)
int CHero::onContact(CCollision *info) {
	if ((_flags & 0x10) && odeBodyGetLinearVel(_body)[1] > 12.5 && (CGameObject_getFlags(info->_other) & 3) == 1)
		takeDamage(1, 3);

	return 0;
}

// CHero_vf26 (467B10)
int CHero::takeDamage(int damage, int type) {
	endDialogIfTalking(0);

	if (isTalking())
		return 0;

	if (_heroFlags & 0x600)
		return 0;

	if ((_heroFlags & 0x8000) && damage <= _maxHitpoints) {
		_heroFlags &= ~0x8000;
		return 1;
	}

	_curHitpoints -= damage;
	goIdle();
	_heroFlags &= ~0x800;

	if (_heroFlags & 0x50E0) {
		if (_heroFlags & 0x1000) {
			update(0);
		} else {
			if (_heroFlags & 0x4000)
				update(0);
			else
				_heroFlags |= 0x10;

			_collideBits |= 8;
			_heroFlags &= 0xFFFFAF1F;
			odeBodySetGravityMode(_body, 1);
		}
	}

	if (_curHitpoints <= 0) {
		_heroFlags = (_heroFlags & 0xFFFFDFEF) | 0x200;

		int state = type;

		if (type == 4) {
			_heroFlags |= 0x10000;
		} else if (type == 5 || type == 8) {
			_heroFlags |= 0x10000;
			_flags &= ~1;
			state = type != 5 ? 5 : 1;
		}

		playMovement(getStateMovementId(state), 0);
	} else {
		_heroFlags |= 0x400;

		if (type != 3) {
			if (_heroFlags & 1)
				playMovement(getMoveId(6, 0), 0);
			else if (_heroFlags & 2)
				playMovement(getMoveId(7, 0), 0);
		}
	}

	return 1;
}

} // End of namespace Lostpilots

} // End of namespace NGI
