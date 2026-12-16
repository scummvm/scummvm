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

	Serializable_int(node, save, "m_nIdIconLive", _idIconLive);
	Serializable_int(node, save, "m_nIdIconDead", _idIconDead);
	Serializable_int(node, save, "m_nIdEndJumpSnd", _idEndJumpSnd);
	Serializable_int(node, save, "m_nIdEndFastJumpSnd", _idEndFastJumpSnd);

	if (!save) {
		for (int i = 0; i < 4; i++) {
			delete _inv[i];
			_inv[i] = nullptr;
		}
	}

	if (flag && save) {
		GameVar *array;

		Serializable_saveArrayBegin(array, "m_aInventory");

		for (int i = 0; i < 4; i++)
			Serializable_saveArrayItem(array, _inv[i], save, flag);

		node->addSubVar(array);
	} else if (flag) {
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

	Serializable_int(node, save, "m_iCurInvItem", _curSlot);
	Serializable_int(node, save, "m_dwHeroFlags", _heroFlags);

	if (flag && save) {
		Serializable_saveMember(node, "m_Nimb", &_hud, flag, "CAnimatedObject");
	} else if (flag) {
		GameVar *hud = findSubVar(node, Serializable_className("CAnimatedObject"), "m_Nimb");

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
	case 36:
		onKeyDown(cmd->_param);
		return 1;
	case 37:
		onKeyUp(cmd->_param);
		return 1;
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
		return playMovement(getMoveId(fast ? 86 : 84, 0), 0);

	if (_heroFlags & 2)
		return playMovement(getMoveId(fast ? 87 : 85, 0), 0);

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
	_jumpPushMs = 0;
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
int CHero::copyState(CHeroBase *base) {
	CHero *src = static_cast<CHero *>(base);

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

// scene_findLadderAt (4680E0)
static CGameObject *findLadderAt(int x, int y) {
	CScene *scene = getCurrentScene();

	return scene ? Scene_findObjectAtPoint2(scene, x, y, "CLadder", nullptr) : nullptr;
}

// CHero_findLadderAtHero (468120)
CGameObject *CHero::findLadderAtHero() {
	CScene *scene = getCurrentScene();

	if (!scene)
		return nullptr;

	int pos[2];

	getPosition(pos);

	CGameObject *ladder = Scene_findObjectAtPoint2(scene, pos[0], CVisibleObject_getRect(this).top, "CLadder", nullptr);

	if (ladder)
		return ladder;

	getPosition(pos);

	return Scene_findObjectAtPoint2(scene, pos[0], CVisibleObject_getRect(this).bottom, "CLadder", nullptr);
}

// CHero_ladderInDirection (468000)
bool CHero::ladderInDirection() {
	int pos[2];
	int y;

	if (_heroFlags & 0x80) {
		y = CVisibleObject_getRect(this).bottom + 1;
	} else if (_heroFlags & 0x40) {
		y = CVisibleObject_getRect(this).bottom - _ladderGripHeight;
	} else {
		const int top = CVisibleObject_getRect(this).top;

		getPosition(pos);

		if (findLadderAt(pos[0], top)) {
			const int bottom = CVisibleObject_getRect(this).bottom;

			getPosition(pos);

			if (findLadderAt(pos[0], bottom))
				return false;
		}

		return true;
	}

	getPosition(pos);

	return findLadderAt(pos[0], y) == nullptr;
}

// CHero_calcClimbSpeed (467130)
int CHero::calcClimbSpeed(CGameObject *ladder, int down) {
	if (!ladder)
		return 0;

	int pos[2];

	getPosition(pos);

	const float f = (float)((double)(ladder->_region.getBoundsRect().bottom - pos[1]) * 0.0049999999);
	const int count = getMovementFrameCount(getMoveId(down == 1 ? 19 : 3, 0));
	const int whole = (int)(int64)f;
	int frame = (int)(int64)((f - (double)whole) * (double)count);

	if (frame > count - 1)
		frame = count - 1;
	else if (frame < 0)
		frame = 0;

	return frame;
}

// CHero_vf42 (468D60)
int CHero::startClimb(int direction) {
	const bool busy = (_heroFlags & 0x50E0) != 0;
	CGameObject *ladder = nullptr;
	int pos[2];

	if (direction == 64) {
		const int top = CVisibleObject_getRect(this).top;

		getPosition(pos);
		ladder = findLadderAt(pos[0], top);

		if (!ladder) {
			getPosition(pos);
			ladder = findLadderAt(pos[0], pos[1]);
		}

		if (!ladder && busy)
			ladder = findLadderAtHero();
	} else if (direction == 128) {
		const int bottom = CVisibleObject_getRect(this).bottom;

		getPosition(pos);
		ladder = findLadderAt(pos[0], bottom);

		if (!ladder && busy)
			ladder = findLadderAtHero();
	} else {
		return 0;
	}

	if (!ladder)
		return 0;

	_heroFlags &= 0xFFFB8F0F;
	stop();
	odeBodySetGravityMode(_body, 0);

	int heroPos[2];
	int ladderPos[2];

	getPosition(heroPos);
	ladder->getPosition(ladderPos);
	// the exe passes the hero y with the ladder call; the hero is moved to the x of the ladder (I)
	moveBodyTo(ladderPos[0], heroPos[1]);
	resetToStatics();

	int frame;

	if (direction == 64) {
		_heroFlags |= 0x40;
		_collideBits = (_collideBits & 0xFFFFFFE7) | 0x10;
		startMovement(getMoveId(3, 0));
		frame = calcClimbSpeed(ladder, 0);
	} else {
		_collideBits &= 0xFFFFFFE7;

		const CFloatRect self = _region.getWorldPointRect();
		const CFloatRect other = ladder->_region.getWorldPointRect();

		if (self._top < other._top && ladderInDirection() && !busy) {
			_heroFlags |= 0x4000;
			playMovement(getMoveId(70, 0), 0);
			return 1;
		}

		_heroFlags |= 0x80;
		startMovement(getMoveId(19, 0));
		frame = calcClimbSpeed(ladder, 1);
	}

	setFrame(frame);

	return 1;
}

// CHero_isActionLocked (4671F0)
bool CHero::isActionLocked(int key) {
	if ((_heroFlags & 0x400) && (!hasMovement() || _curFrame > 4)) {
		resetToStatics();
		_heroFlags &= ~0x400;

		return false;
	}

	if (key == 1 || key == 2)
		return false;

	return (_heroFlags & 0x5E00) != 0;
}

// CHero_startJump (468690)
void CHero::startJump(int state) {
	_collideBits |= 8;
	_heroFlags = (_heroFlags & 0xFFFFAF00) | (_heroFlags & 8) | 0x10;
	odeBodySetGravityMode(_body, 1);
	resetToStatics();

	LPPoint force = getForce();

	if (state == 1) {
		_heroFlags |= 9;
		force.x = (double)_goForce * -2.0;
		setForce(force);
		startAirMove(1);
	} else {
		_heroFlags |= 0xA;
		force.x = (double)_goForce + (double)_goForce;
		setForce(force);
		startAirMove(2);
	}

	standIdle();
}

// CHero_setCommandState (467250)
void CHero::setCommandState(int state) {
	if (_heroFlags & 0x5E00) {
		_heroFlags = (_heroFlags & ~3) | state;
		return;
	}

	if (_heroFlags & 0x50E0) {
		startJump(state & ~8);
		return;
	}

	if ((_heroFlags & 4) && !(_heroFlags & 0x10)) {
		beginWalk(state);
		return;
	}

	if (!(_heroFlags & 0x10))
		return;

	bool moving = true;

	if (_flags & 0x10) {
		double vx = odeBodyGetLinearVel(_body)[0];

		moving = (uint32)(int64)(vx + (vx < 0.0 ? -0.5 : 0.5)) != 0;
	}

	if (!moving) {
		_heroFlags = (_heroFlags & 0xFFFFFFEB) | 4;
		resetToStatics();
		beginWalk(state);
		return;
	}

	_heroFlags = state | (_heroFlags & ~3);

	LPPoint force = getForce();

	force.x = state == 9 ? (double)_goForce * -2.0 : (double)_goForce + (double)_goForce;
	setForce(force);
	startAirMove(state & ~8);
}

// CHero_onKeyDown (4674D0)
void CHero::onKeyDown(int key) {
	if (Scene_getCurrentHero(getCurrentScene()) != this)
		return;

	if (isActionLocked(key) || getProject()->_lockFlag)
		return;

	endDialogIfTalking(0);

	if (isTalking())
		return;

	bool removed = false;

	switch (key) {
	case 1:
		setCommandState(9);
		return;
	case 2:
		setCommandState(10);
		return;
	case 3:
		startClimb(64);
		return;
	case 4:
		startClimb(128);
		return;
	case 5:
		onAction1();
		return;
	case 6:
		onAction2();
		return;
	case 7: {
		CAwInvItem *item = getInvItem(_curSlot);

		if (!item)
			return;

		if (item->_itemFlags & 1) {
			if (!useItem(getInvItem(_curSlot)))
				return;

			removeInvItem(_curSlot);
			removed = true;
		} else {
			int pos[2];

			getPosition(pos);

			if (!getCurrentScene()->findPathBlocker(pos[0], pos[1], StaticGameObject_getId(this), StaticGameObject_getId(item)))
				return;

			removeInvItem(_curSlot);
			return;
		}
		break;
	}
	case 8: {
		int pos[2];

		getPosition(pos);
		getCurrentScene()->findPathBlocker(pos[0], pos[1], StaticGameObject_getId(this), 0);
		return;
	}
	case 12:
		cycleInvItem(1);
		removed = true;
		break;
	case 33:
		_curHitpoints += 100;
		return;
	case 38:
		removeInvItem(_curSlot);
		return;
	default:
		return;
	}

	if (removed) {
		Popovich::PSound *sound = sound_findById(getProject()->_idEnterMenuSnd);

		if (sound)
			sound->play(0, 0, -1, -1, -1);
	}
}

// CHero_onKeyUp (467730)
void CHero::onKeyUp(int key) {
	if (getProject()->_lockFlag || Scene_getCurrentHero(getCurrentScene()) != this)
		return;

	endDialogIfTalking(0);

	if (isTalking())
		return;

	switch (key) {
	case 1:
	case 2: {
		const int dir = key == 1 ? 1 : 2;

		if (!(_heroFlags & 8) || !(_heroFlags & dir))
			return;

		if (_heroFlags & 0x5E00) {
			_heroFlags &= ~8;
		} else if (_heroFlags & 0x50E0) {
			_heroFlags &= ~8;
		} else if (_heroFlags & 0x10) {
			_heroFlags &= ~8;

			LPPoint force = getForce();

			force.x = 0.0;
			setForce(force);
		} else {
			stopWalk(key == 1 ? 9 : 10);
		}

		if (_heroFlags & 0x2000)
			_heroFlags &= ~0x2000;

		return;
	}
	case 3:
		if (_heroFlags & 0x40) {
			_heroFlags = (_heroFlags & ~0xFF) | ((_heroFlags & 0x9F) | 0x20);

			LPPoint force = getForce();

			force.y = 0.0;
			setForce(force);
			odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
			resetToStatics();
		}
		return;
	case 4:
		if (!(_heroFlags & 0x80)) {
			if (_heroFlags & 0x4000)
				_heroFlags |= 0x20;
		} else {
			_heroFlags = (_heroFlags & ~0xFF) | ((_heroFlags & 0x5F) | 0x20);

			LPPoint force = getForce();

			force.y = 0.0;
			setForce(force);
			odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
			resetToStatics();
		}
		return;
	case 5:
		onAction1Up();
		return;
	default:
		return;
	}
}

// CHero_vf8 (4665C0)
int CHero::update(int ms) {
	if (_heroFlags & 0x8000)
		_hud.update(ms);

	normalizeFlags();

	const int objFlags = _flags;
	int fl = _heroFlags;

	if (!(objFlags & 0x10)) {
		if ((fl & 4) && fabs(odeBodyGetLinearVel(_body)[1]) > 1.2) {
			_heroFlags &= ~4;

			fl = _heroFlags;

			if (!(fl & 0x5EE0) && !(fl & 0x10)) {
				_heroFlags = (fl & ~0xFF) | ((fl & 0xFF) | 0x10);

				if (fl & 8) {
					LPPoint force = getForce();

					if (fl & 1) {
						force.x = (double)_goForce * -2.0;
						setForce(force);
						startAirMove(1);
					} else {
						force.x = (double)_goForce + (double)_goForce;
						setForce(force);
						startAirMove(2);
					}
				}
			}
		}
	} else {
		bool damp = true;

		if ((fl & 4) || (fl & 0x5E00)) {
			bool trigger = false;

			if (objFlags & 0x40) {
				if (fl & 1)
					trigger = true;
			} else if (!(objFlags & 0x80)) {
				if (fl & 0x2000) {
					resetToStatics();
					beginWalk((_heroFlags & 1) ? 9 : 10);
				}
			} else if (fl & 2) {
				trigger = true;
			}

			if (trigger)
				pushWall();
		} else {
			if (fl & 0x50E0) {
				if (fl & 0x40)
					return objFlags;

				odeBodySetGravityMode(_body, 1);
				_collideBits |= 8;
				resetToStatics();
			}

			const int cur = _heroFlags;

			if (_heroFlags & 8) {
				if (cur & 1)
					beginWalk(9);

				if (_heroFlags & 2)
					beginWalk(10);
			} else if (cur & 0x10) {
				land();
			} else {
				setIdleStatics(0);
			}

			_heroFlags = (_heroFlags & 0xFFFBAF0B) | 4;
			damp = false;
		}

		if (damp && fabs(getForce().x) < 0.001) {
			const double *v = odeBodyGetLinearVel(_body);
			double vx = v[0];
			double newX;
			float dirF;

			memcpy(&dirF, &_curState._speedDir, sizeof(float));

			if (_flags & 0x1000) {
				if (fabs(fabs(vx) - fabs((double)dirF)) >= 2.0)
					newX = vx * 0.5 + dirF;
				else
					newX = dirF;
			} else if (fabs(vx) >= 2.0) {
				newX = vx * 0.5;
			} else {
				newX = 0.0;
			}

			const double *cur = odeBodyGetLinearVel(_body);

			odeBodySetLinearVel(_body, newX, cur[1], cur[2]);
		}
	}

	if ((_heroFlags & 0x50E0) && ladderInDirection()) {
		CGameObject *ladder = findLadderAtHero();
		int pos[2];
		const int top = CVisibleObject_getRect(this).top;

		getPosition(pos);

		const int state = _heroFlags;

		if (findLadderAt(pos[0], top) || (state & 0x1000) || !(state & 0x40)) {
			if (!(_heroFlags & 0x1000) || hasMovement()) {
				if (!(_heroFlags & 0x4000) || hasMovement()) {
					const int rectTop = CVisibleObject_getRect(this).top;

					getPosition(pos);

					if (findLadderAt(pos[0], rectTop)) {
						_collideBits |= 8;
						_heroFlags = (_heroFlags & 0xFFFFAF1B) | 4;
						odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
						odeBodySetGravityMode(_body, 1);
						standIdle();
					} else if (odeBodyGetLinearVel(_body)[0] != 0.0) {
						_collideBits |= 8;
						_heroFlags = (_heroFlags & 0xFFFFAF0C) | 0x10;
						odeBodySetGravityMode(_body, 1);
						resetToStatics();
					}
				} else {
					if (ladder) {
						int ladderPos[2];

						ladder->getPosition(ladderPos);
						moveBodyTo(ladderPos[0], _offY + _region.getTopLeft().y);
					}

					_offX = 0;
					_offY = 0;

					if (!(_heroFlags & 0x20)) {
						_heroFlags |= 0x80;
						startMovement(getMoveId(19, 0));
						setFrame(calcClimbSpeed(ladder, 1));
					}

					_heroFlags &= ~0x4000;
				}
			} else {
				if (ladder) {
					const CFloatRect world = ladder->_region.getWorldPointRect();
					int ladderPos[2];
					int heroPos[2];

					getPosition(heroPos);

					const int dy = CVisibleObject_getRect(this).bottom - heroPos[1];

					ladder->getPosition(ladderPos);
					moveBodyTo(ladderPos[0], (int)(int64)(world._top - (double)dy));
				}

				_offX = _idleOffX;
				_offY = _idleOffY;
				setIdleStatics(0);
				_collideBits |= 8;
				odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
				odeBodySetGravityMode(_body, 1);
				_heroFlags &= 0xFFFFAF1F;
				standIdle();
			}
		} else {
			_heroFlags = (state & 0xFFFFBF1F) | 0x1000;
			setForce(LPPoint());
			odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
			resetToStatics();

			if (ladder) {
				const CFloatRect world = ladder->_region.getWorldPointRect();
				const WinRect r = CVisibleObject_getRect(this);
				const int half = (r.bottom - r.top) / 2;
				int ladderPos[2];

				ladder->getPosition(ladderPos);
				moveBodyTo(ladderPos[0], (int)(int64)(world._top - (double)half + (double)_ladderGripHeight));
			}

			playMovement(getMoveId(18, 0), 0);
		}
	}

	CCharacter::update(ms);

	if ((_heroFlags & 0x400) && (!hasMovement() || ((_heroFlags & 8) && _curFrame > 4))) {
		resetToStatics();
		_heroFlags &= ~0x400;

		const int cur = _heroFlags;

		if (cur & 0x10) {
			startAirMove(cur & 3);

			if (_heroFlags & 8) {
				LPPoint force = getForce();

				if (_heroFlags & 1)
					force.x = (double)_goForce * -2.0;
				else
					force.x = (double)_goForce + (double)_goForce;

				setForce(force);
			}
		} else {
			_heroFlags |= 4;

			if (cur & 8)
				beginWalk((cur & 1) ? 9 : 10);
			else
				setIdleStatics(0);
		}
	}

	if ((_heroFlags & 0x800) && !hasMovement()) {
		_heroFlags &= ~0x800;

		const int cur = _heroFlags;

		if (cur & 8)
			beginWalk((cur & 1) ? 9 : 10);
		else
			setIdleStatics(0);
	}

	if (_heroFlags & 0x200) {
		if (!hasMovement()) {
			// GameObject_removeFromProject (4545A0)
			Scene_removeChild(getCurrentScene(), this);

			CAwDialog *dialog;

			if (getCurrentScene()->countActiveObjects())
				dialog = new CAwDlgRestartQuerry(_name);
			else
				dialog = new CAwDlgRestart();

			dialog->open(1, nullptr);
			getProject()->pushModal(dialog, 1);
		}
	}

	return _heroFlags;
}

// CHero_vf9 (4681B0)
int CHero::debugDraw(void *screen, WinPoint *offset) {
	WinRect rc = _region.getBoundsRect();

	rc.left += offset->x;
	rc.right += offset->x;
	rc.top += offset->y;
	rc.bottom += offset->y;

	drawText(Common::String::format("nCurHitpoints=%i", _curHitpoints).c_str(), rc.left, rc.top - 10);
	drawText(Common::String::format("m_ptVisOfs.x = %d, m_ptVisOfs.y = %d", _offX, _offY).c_str(), rc.left, rc.top - 20);
	drawText(Common::String::format("vSpeed = %f", _curState._vel.y).c_str(), rc.left, rc.top - 30);
	drawText(Common::String::format("hSpeed = %f", _curState._vel.x).c_str(), rc.left, rc.top - 40);

	return CCharacter::debugDraw(screen, offset);
}

// CHero_vf18 (4682E0)
int CHero::draw(void *screen, const WinPoint *offset) {
	CPhysicalObject::draw(screen, offset);

	if (_heroFlags & 0x8000) {
		const WinPoint origin = _hud._region.getOrigin().toIntPoint();
		int pos[2];

		getPosition(pos);
		_hud.setPosition(origin.x + pos[0], origin.y + pos[1]);
		_hud.draw(screen, offset);

		int hudPos[2];

		getPosition(pos);
		_hud.getPosition(hudPos);
		// the exe subtracts the hero position again (CPoint_subtract) (I)
		_hud.setPosition(hudPos[0] - pos[0], hudPos[1] - pos[1]);
	}

	return _heroFlags;
}

// CHero_drawIcon (468AC0)
void CHero_drawIcon(CHero *hero, int x, int y, int flag) {
	if (flag && hero->_iconLive) {
		hero->_iconLive->renderAt(x, y);
		return;
	}

	if (hero->_iconDead)
		hero->_iconDead->renderAt(x, y);
}

} // End of namespace Lostpilots

} // End of namespace NGI
