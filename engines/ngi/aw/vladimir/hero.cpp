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
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/vladimir/hero.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

// no CreateObject in the original (CHero_initRuntimeClass 46CDA0), only the derived heroes are made
static CSerializable *makeNone() {
	return nullptr;
}

const ClassInfo kHeroClass = {
	"CHero", 640, 0x46cda0, &makeNone, "CCharacter"
};

// the force with the given x, the y of the old one and no z (FloatPoint_ctor2)
static void setForceX(CHero *hero, double x) {
	LPPoint force;

	force.x = x;
	force.y = hero->getForce().y;
	force.z = 0.0;
	hero->setForce(force);
}

// CHero_ctor (46CDB0)
CHero::CHero() {
	_heroFlags = 6;
}

const ClassInfo *CHero::getRuntimeClass() const {
	return &kHeroClass;
}

// CHero_getHeroFlags (46D480)
int CHero::getHeroFlags() const {
	return _heroFlags;
}

// CHero_setHeroFlags (46D490)
void CHero::setHeroFlags(int flags) {
	_heroFlags = flags;
}

// CHero_vf5 (46CE10)
int CHero::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwHeroFlags", _heroFlags);
	Serializable_int(node, save, "m_nIdEndJumpSnd", _idEndJumpSnd);
	Serializable_float(node, save, "m_fJumptoGoForceRat", _jumpToGoForce);

	if (_jumpToGoForce == 0.0f)
		_jumpToGoForce = 2.0f;

	return 0;
}

// CHero_vf34 (46CF00)
int CHero::copyState(CHeroBase *src) {
	CHero *other = static_cast<CHero *>(src);

	_heroFlags = other->_heroFlags;
	_idEndJumpSnd = other->_idEndJumpSnd;
	_jumpToGoForce = other->_jumpToGoForce;
	_curHitpoints = other->_curHitpoints;
	_gravityOff = other->_gravityOff;
	_categoryBits = other->_categoryBits;
	_collideBits = other->_collideBits;
	_flags = other->_flags;
	_curState._vel = other->_curState._vel;
	_curState._force = other->_curState._force;
	_curStaticsId = other->_curStaticsId;
	_curMoveId = other->_curMoveId;
	_cycled = other->_cycled;

	return _cycled;
}

// CHero_canAct (46D020)
bool CHero::canAct(int command) {
	CScene *scene = getCurrentScene();

	// guard: the original reads the scene without a test
	if (scene && Scene_getCurrentHero(scene) != this) {
		if (Scene_getCurrentHero(getCurrentScene()))
			return false;
	}

	if (getProject()->_lockFlag || isInputBlocked(command))
		return false;

	endDialogIfTalking(0);

	return !isTalking();
}

// CHero_endDialogIfTalking (46CC80)
void CHero::endDialogIfTalking(int stopSound) {
	if (isTalking() && dialogFlag0Clear())
		endDialogLine(stopSound);
}

// CHero_vf7 (46D090)
int CHero::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != 17)
		return 0;

	switch (cmd->_messageNum) {
	case 36:
		if (canAct(cmd->_param))
			onKeyDown(cmd->_param);

		return 1;
	case 37:
		if (canAct(cmd->_param))
			onKeyUp(cmd->_param);

		return 1;
	case 103:
		takeDamage(cmd->_auxParam, cmd->_invId);
		return 1;
	default:
		return 0;
	}
}

// CHero_vf9 (46D120)
int CHero::update(int ms) {
	if (_flags & 0x10) {
		if ((_heroFlags & 4) || (_heroFlags & 0x5E00))
			brake();
		else
			stopMoving();
	} else if (checkLanding()) {
		jumpWhileMoving();
	}

	return CCharacter::update(ms);
}

// CHero_vf10 (46D1E0)
int CHero::debugDraw(void *screen, WinPoint *offset) {
	WinRect rc = _region.getBoundsRect();

	offsetRect(&rc, offset->x, offset->y);

	drawText(Common::String::format("nCurHitpoints=%i", _curHitpoints).c_str(), rc.left, rc.top - 10);
	drawText(Common::String::format("m_ptVisOfs.x = %d, m_ptVisOfs.y = %d", _offX, _offY).c_str(), rc.left, rc.top - 20);
	drawText(Common::String::format("vSpeed = %f", _curState._vel.y).c_str(), rc.left, rc.top - 30);
	drawText(Common::String::format("hSpeed = %f", _curState._vel.x).c_str(), rc.left, rc.top - 40);

	return CCharacter::debugDraw(screen, offset);
}

// CHero_vf14 (46D1A0)
int CHero::postLoad() {
	if (!CCharacter::postLoad())
		return 0;

	setStatics(_idBaseStatics);
	_offX = 0;
	_offY = 0;
	setIdleStatics(0);

	return 1;
}

// CHero_vf32 (46D350)
int CHero::resetState() {
	_heroFlags = 6;
	_flags |= 1;
	_curHitpoints = _maxHitpoints;
	setForce(LPPoint());
	setVelState(LPPoint());
	_gravityOff = 0;
	_curStaticsId = _idBaseStatics;
	_cycled = 0;
	_curMoveId = 0;
	_categoryBits = 2;

	return 0;
}

// CHero_vf33 (46D410)
int CHero::goIdle() {
	stopTalking();
	stop();
	resetToStatics();

	return 0;
}

// CHero_setIdleStatics (46D430)
void CHero::setIdleStatics(int stop) {
	if (stop)
		goIdle();

	setStatics(getMoveId((_heroFlags & 1) ? 10 : 11, 0));
}

// CHero_vf38 (46D4A0)
int CHero::onKeyUp(int command) {
	if (command == 1 || command == 2)
		stopMove(command);

	return command;
}

// CHero_vf39 (46D4D0)
int CHero::onKeyDown(int command) {
	if (command == 1)
		return startMove(9);

	if (command == 2)
		return startMove(10);

	return command;
}

// CHero_vf40 (46D500)
int CHero::stopMoving() {
	int result = _heroFlags;

	if (_heroFlags & 8) {
		if (_heroFlags & 1)
			enterMove(9);

		result = _heroFlags & 2;

		if (result)
			result = enterMove(10);
	} else if (_heroFlags & 0x10) {
		result = endJump();
	} else {
		setIdleStatics(0);
	}

	_heroFlags = (_heroFlags & 0xFFFBAF0B) | 4;

	return result;
}

// CHero_vf41 (46D580)
int CHero::brake() {
	dampHorizontalSpeed(2.0f, 0.5f);

	return 0;
}

// CHero_vf42 (46D7D0)
int CHero::stopAndMove(int direction) {
	_heroFlags = (_heroFlags & 0xFFFFFFEB) | 4;
	resetToStatics();

	return enterMove(direction);
}

// CHero_vf43 (46D800)
int CHero::startMove(int direction) {
	if ((_heroFlags & 4) && !(_heroFlags & 0x10))
		return enterMove(direction);

	int result = _heroFlags & 0x10;

	if (!result)
		return result;

	bool moving = !(_flags & 0x10);

	if (!moving) {
		const double vx = odeBodyGetLinearVel(_body)[0];
		const double half = vx < 0.0 ? -0.5 : 0.5;

		moving = (uint32)(int64)(vx + half) != 0;
	}

	if (!moving)
		return stopAndMove(direction);

	_heroFlags = direction | (_heroFlags & ~3);

	const double force = (double)_goForce * _jumpToGoForce;

	setForceX(this, direction == 9 ? -force : force);

	return startAirMove(direction & ~8);
}

// CHero_vf44 (46DA10)
int CHero::stopMove(int direction) {
	if ((_heroFlags & 8) && (_heroFlags & direction)) {
		if (_heroFlags & 0x5E00) {
			_heroFlags &= ~8;
		} else if (_heroFlags & 0x10) {
			_heroFlags &= ~8;
			setForceX(this, 0.0);
		} else {
			stopRun(direction | 8);
		}
	}

	return 0;
}

// CHero_vf45 (46D590)
int CHero::enterMove(int direction) {
	_heroFlags = direction | (_heroFlags & ~3);

	const double force = (double)_goForce;

	if (direction == 9) {
		setStatics(getMoveId(10, 0));
		setForceX(this, -force);

		return startMovement(getMoveId(1, 0));
	}

	setStatics(getMoveId(11, 0));
	setForceX(this, force);

	return startMovement(getMoveId(2, 0));
}

// CHero_vf46 (46D710)
int CHero::stopRun(int direction) {
	_heroFlags &= ~8;
	setForceX(this, 0.0);
	setStatics(getMoveId(direction == 9 ? 10 : 11, 0));

	return 0;
}

// CHero_vf47 (4FFA70)
int CHero::isInputBlocked(int command) {
	return 0;
}

// CHero_vf48 (46DC80)
int CHero::checkLanding() {
	if ((_heroFlags & 4) && fabs(odeBodyGetLinearVel(_body)[1]) > 1.2) {
		_heroFlags &= ~4;

		if (!(_heroFlags & 0x5E00) && !(_heroFlags & 0x10))
			return 1;
	}

	return 0;
}

// CHero_vf49 (46DCE0)
int CHero::endJump() {
	resetToStatics();

	if (_idEndJumpSnd)
		startSound(_idEndJumpSnd, 0);

	if (_heroFlags & 1)
		return playMovement(getMoveId(84, 0), 0);

	if (_heroFlags & 2)
		return playMovement(getMoveId(85, 0), 0);

	return 0;
}

// CHero_vf50 (46DD40)
int CHero::startAirMove(int direction) {
	resetToStatics();

	if (direction == 1)
		return startMovement(getMoveId(80, 0));

	if (direction == 2)
		return startMovement(getMoveId(81, 0));

	return direction;
}

// CHero_vf51 (46DB10)
int CHero::jumpWhileMoving() {
	_heroFlags |= 0x10;

	if (!(_heroFlags & 8))
		return _heroFlags;

	const double force = (double)_goForce * _jumpToGoForce;

	if (_heroFlags & 1) {
		setForceX(this, -force);

		return startAirMove(1);
	}

	setForceX(this, force);

	return startAirMove(2);
}

} // End of namespace Vladimir

} // End of namespace NGI
