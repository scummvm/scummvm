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
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/dobrynya/ui.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	ANI_DOBRYNYA = 377,
	ANI_BAR_HOR_1 = 6642,
	ANI_BAR_HOR_2 = 6662,
	PIC_SC65_LIGHT_LEFT = 6522,
	PIC_SC65_LIGHT_RIGHT = 6523,
	ANI_SC65_KOLYVAN = 6506,
	MV_SC65_KOLYVAN_START = 6507,
	ST_SC65_KOLYVAN = 6511,
	MV_SC65_KOLYVAN_STEP_FW = 6512,
	MV_SC65_KOLYVAN_STEP_BK = 6513,
	MV_SC65_KOLYVAN_LOOSE = 6514,
	MV_SC65_KOLYVAN_DIE = 6515,
	MV_SC65_KOLYVAN_BLOCK = 6517,
	MV_SC65_KOLYVAN_ATTACK = 6518,
	ST_DOB_SC65 = 6527,
	MV_DOB_SC65_ATTACK = 6528,
	MV_DOB_SC65_LOOSE = 6529,
	MV_DOB_SC65_DIE = 6530,
	MV_DOB_SC65_STEP_FW = 6532,
	MV_DOB_SC65_STEP_BK = 6533,
	MV_DOB_SC65_BLOCK = 6552,
	QU_SC65_RESTART = 6563,
	SND_65_003 = 7609,
	SND_65_020 = 7626,
	SND_65_035 = 8372,
	SND_65_036 = 8373,
	SND_65_037 = 8374,
	SND_65_038 = 8375
};

// the messages of the fight
enum {
	MSG_SC65_SKIP = 109,
	MSG_START_GAME = 5810,
	MSG_SC37_STOP_GAME = 5812,
	MSG_SC65_DOB_ATTACK = 6554,
	MSG_SC65_KOL_UNBLOCKED = 6555,
	MSG_SC65_KOL_UNLOOSED = 6556,
	MSG_SC65_KOL_ATTACK = 6558,
	MSG_SC65_WIN_GAME = 6553,
	MSG_SC65_DOB_UNBLOCKED = 6559,
	MSG_SC65_DOB_UNLOOSED = 6560,
	MSG_SC65_RESTART_GAME = 6561,
	MSG_SC65_DOB_REPEAT = 6562
};

// the flags of a fighter (+28)
enum {
	kFighterRunning = 1,
	kFighterHit = 2,
	kFighterBlocking = 4
};

// IntersectRect of the windows: an empty rectangle intersects nothing
struct Bounds {
	int _left;
	int _top;
	int _right;
	int _bottom;
};

bool boundsIntersect(const Bounds &a, const Bounds &b) {
	if (a._left >= a._right || a._top >= a._bottom || b._left >= b._right || b._top >= b._bottom)
		return false;

	return MAX(a._left, b._left) < MIN(a._right, b._right) && MAX(a._top, b._top) < MIN(a._bottom, b._bottom);
}

// the fighter of both sides: the fields are named by their use
class Fighter : public SceneObject {
public:
	int _startX = 0; // +8: 50 for Dobrynya, 500 for Kolyvan, never read
	AniObject *_ani = nullptr; // +12
	int _hp = 0; // +16
	int _maxHp = 0; // +20
	int _unused24 = 0; // +24: set to 0, never read
	int _flags = 0; // +28
	Fighter *_opponent = nullptr; // +32
	int _aniId = 0; // +36
	int _stepForwardId = 0; // +40: the movements
	int _stepBackId = 0; // +44
	int _attackId = 0; // +48
	int _blockId = 0; // +56
	int _looseId = 0; // +68
	int _dieId = 0; // +72
	int _staticIdle = 0; // +76: the statics before a movement
	int _staticBlock = 0; // +80
	int _staticLoose = 0; // +84
	int _pushX = 0; // +88: 100 for Dobrynya, -500 for Kolyvan, never read
	int _range = 300; // +92
	int _xOffset = 0; // +96
	int _counterReload = 0; // +100
	int _unused104 = 0; // +104: 10 for Kolyvan, never read
	int _chanceB = 0; // +108: kept between _minB and _maxB
	int _chanceA = 0; // +112: kept between _minA and _maxA
	int _maxA = 0; // +116
	int _minA = 0; // +120
	int _maxB = 0; // +124
	int _minB = 0; // +128
	int _hitDeltaB = 0; // +132
	int _hitDeltaA = 0; // +136
	int _recoverB = 0; // +140
	int _recoverA = 0; // +144
	int _counter = 0; // +148
	HudBar *_bar = nullptr; // +152
	int _sounds[3] = { 0, 0, 0 }; // +156

	// scene65_fighterCtor (41EFC0)
	Fighter() { setHp(0); }
	// scene65_fighterInit (41F100)
	bool init(Scene *scene) override;

	// scene65_fighterSetOpponent (41F0F0), scene65_fighterSetBar (41F160)
	void setOpponent(Fighter *opponent) { _opponent = opponent; }
	void setBar(HudBar *bar) { _bar = bar; }
	// scene65_fighterSetHp (41F170)
	void setHp(int hp);
	// scene65_fighterGetX (41F140)
	int getX() const;
	// scene65_fighterInRange (41F0B0)
	bool inRange() const;
	// scene65_fighterGetBounds (41F3D0), scene65_fighterOverlaps (41F4A0)
	Bounds getBounds() const;
	bool overlaps() const;
	// scene65_fighterIsSteppingForward (41F500)
	bool isSteppingForward() const;
	// scene65_fighterAddChanceA (41F190), scene65_fighterAddChanceB (41F1C0)
	void addChanceA(int delta);
	void addChanceB(int delta);

	// +44, +48: the counter reaction to the attack of the opponent and the recovery of the chances
	virtual void counterReact() {}
	virtual void recoverChances() {}
	// +52, +56: common_returnFalse (413160)
	virtual bool stepBack() { return false; }
	virtual bool stepForward() { return false; }
	// +60 scene65_fighterTakeHit (41F260)
	virtual bool takeHit();
	// +64 scene65_fighterReset (41F4E0)
	virtual void reset();
	// +68 scene65_fighterAttack (41F1F0)
	virtual void attack();

protected:
	// the movement of the animation is idle or one of the two steps
	bool isIdleOrStepping() const;
	// the animation has no queued movement (+164 is not above 0)
	bool isFree() const;
	// AniObject_setStatic and AniObject_startMovement with the next number of the queue list
	void setStatic(int staticsId);
	void startMovement(int movementId);
	// the message 5812 that ends the fight, posted when a fighter is down
	void postStopGame();
};

// scene65_fighterInit (41F100)
bool Fighter::init(Scene *scene) {
	_ani = scene->findAniObjectById(_aniId, -1);

	setHp(_maxHp);
	_counter = _counterReload;

	return true;
}

// scene65_fighterSetHp (41F170)
void Fighter::setHp(int hp) {
	_hp = hp;

	if (_bar)
		_bar->setValue(hp);
}

// scene65_fighterGetX (41F140)
int Fighter::getX() const {
	return _xOffset + _ani->getPos().x;
}

// scene65_fighterInRange (41F0B0)
bool Fighter::inRange() const {
	return ABS(_opponent->getX() - getX()) <= _range;
}

// scene65_fighterGetBounds (41F3D0)
Bounds Fighter::getBounds() const {
	const Movement *movement = _ani->currMovement();
	const Phase *phase = movement ? movement->_curPhase : _ani->currStatics();

	// guard: the original reads the dimensions without a test
	const Dims dims = phase ? phase->getDimensions() : Dims(0, 0);
	const Common::Point pos = _ani->getPos();
	Bounds bounds;

	bounds._left = pos.x - dims.x / 2;
	bounds._top = pos.y - dims.y / 2;
	bounds._right = pos.x + dims.x / 2;
	bounds._bottom = pos.y + dims.y / 2;

	return bounds;
}

// scene65_fighterOverlaps (41F4A0)
bool Fighter::overlaps() const {
	return boundsIntersect(_opponent->getBounds(), getBounds());
}

// scene65_fighterIsSteppingForward (41F500)
bool Fighter::isSteppingForward() const {
	const Movement *movement = _ani->currMovement();

	return movement && _stepForwardId == static_cast<uint16>(movement->_id);
}

// scene65_fighterAddChanceA (41F190)
void Fighter::addChanceA(int delta) {
	_chanceA += delta;

	if (_chanceA > _maxA)
		_chanceA = _maxA;

	if (_chanceA < _minA)
		_chanceA = _minA;
}

// scene65_fighterAddChanceB (41F1C0)
void Fighter::addChanceB(int delta) {
	_chanceB += delta;

	if (_chanceB > _maxB)
		_chanceB = _maxB;

	if (_chanceB < _minB)
		_chanceB = _minB;
}

bool Fighter::isIdleOrStepping() const {
	const Movement *movement = _ani->currMovement();

	return !movement || _stepForwardId == static_cast<uint16>(movement->_id) || _stepBackId == static_cast<uint16>(movement->_id);
}

bool Fighter::isFree() const {
	return _ani->_messageQueueId <= 0;
}

void Fighter::setStatic(int staticsId) {
	_ani->setStatic(static_cast<uint16>(staticsId));
}

void Fighter::startMovement(int movementId) {
	_ani->startMovement(movementId, g_ngi->_globalMessageQueueList->compact(), -1);
}

void Fighter::postStopGame() {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = MSG_SC37_STOP_GAME;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// scene65_fighterTakeHit (41F260)
bool Fighter::takeHit() {
	addChanceA(_hitDeltaA);
	addChanceB(_hitDeltaB);

	if ((_flags & kFighterBlocking) || (_flags & kFighterHit))
		return false;

	setHp(_hp - 1);
	_flags |= kFighterHit;
	setStatic(_staticLoose);

	if (_hp <= 0) {
		startMovement(_dieId);
		postStopGame();

		return true;
	}

	Popovich::sound_playById(_sounds[g_ngi->_rnd.getRandomNumber(32767) % 3], 0, 0, -1);
	startMovement(_looseId);

	return true;
}

// scene65_fighterReset (41F4E0)
void Fighter::reset() {
	setHp(_maxHp);
	_flags = kFighterRunning;
	_counter = _counterReload;
}

// scene65_fighterAttack (41F1F0)
void Fighter::attack() {
	if (!isIdleOrStepping() || (_flags & kFighterBlocking) || (_flags & kFighterHit))
		return;

	setStatic(_staticIdle);
	startMovement(_attackId);
	_opponent->counterReact();
	addChanceA(_recoverA);
}

// Dobrynya, the fighter of the player (41F520 to 41F8B0)
class DobFighter : public Fighter {
public:
	// scene65_dobInit (41F570)
	bool init(Scene *scene) override;
	// scene65_dobHandleMessage (41F610)
	bool handleMessage(Command *cmd) override;

	// scene65_dobStepBack (41F770), scene65_dobStepForward (41F7E0)
	bool stepBack() override;
	bool stepForward() override;
	// scene65_dobReset (41F860)
	void reset() override;

private:
	// scene65_dobBlock (41F710)
	void block();
	// scene65_dobOnLeftClick (41F880), scene65_dobOnRightClick (41F8B0)
	void onLeftClick();
	void onRightClick();
};

// scene65_dobInit (41F570)
bool DobFighter::init(Scene *scene) {
	_aniId = ANI_DOBRYNYA;
	_staticIdle = ST_DOB_SC65;
	_staticLoose = ST_DOB_SC65;
	_stepForwardId = MV_DOB_SC65_STEP_FW;
	_unused24 = 0;
	_xOffset = 0;
	_stepBackId = MV_DOB_SC65_STEP_BK;
	_attackId = MV_DOB_SC65_ATTACK;
	_blockId = MV_DOB_SC65_BLOCK;
	_looseId = MV_DOB_SC65_LOOSE;
	_dieId = MV_DOB_SC65_DIE;
	_maxHp = 9;
	_pushX = 100;
	_startX = 50;
	_counterReload = 20;
	_sounds[0] = SND_65_020;
	_sounds[1] = SND_65_035;
	_sounds[2] = SND_65_036;

	return Fighter::init(scene);
}

// scene65_dobHandleMessage (41F610)
bool DobFighter::handleMessage(Command *cmd) {
	const bool result = Fighter::handleMessage(cmd);
	const int message = cmd->_messageNum;

	if (_flags & kFighterRunning) {
		switch (message) {
		case kMsgLButtonDown:
			onLeftClick();
			return true;
		case kMsgRButtonDown2004:
			onRightClick();
			return true;
		case MSG_SC37_STOP_GAME:
			_flags = 0;
			stepBack();
			return true;
		case MSG_SC65_KOL_ATTACK:
			if (_opponent->overlaps())
				takeHit();

			return true;
		case MSG_SC65_DOB_UNBLOCKED:
			_flags &= ~kFighterBlocking;
			return true;
		case MSG_SC65_DOB_UNLOOSED:
			_flags &= ~kFighterHit;
			return true;
		default:
			break;
		}
	} else {
		if (message == MSG_START_GAME) {
			_flags |= kFighterRunning;
			return true;
		}

		if (message == MSG_SC65_RESTART_GAME) {
			reset();
			return true;
		}
	}

	return result;
}

// scene65_dobBlock (41F710)
void DobFighter::block() {
	if (!isIdleOrStepping() || (_flags & kFighterBlocking) || (_flags & kFighterHit))
		return;

	setStatic(_staticIdle);
	startMovement(_blockId);
	_flags |= kFighterBlocking;
}

// scene65_dobStepBack (41F770): not on the left edge
bool DobFighter::stepBack() {
	if (!isFree())
		return false;

	const Movement *movement = _ani->currMovement();

	if (movement && _stepForwardId != static_cast<uint16>(movement->_id))
		return false;

	if (getX() <= 100)
		return false;

	setStatic(_staticIdle);
	startMovement(_stepBackId);

	return true;
}

// scene65_dobStepForward (41F7E0)
bool DobFighter::stepForward() {
	if (overlaps())
		return false;

	if (!isFree())
		return false;

	const Movement *movement = _ani->currMovement();

	if (movement && _stepBackId != static_cast<uint16>(movement->_id))
		return false;

	if (inRange() || _opponent->isSteppingForward())
		return false;

	setStatic(_staticIdle);
	startMovement(_stepForwardId);

	return true;
}

// scene65_dobReset (41F860)
void DobFighter::reset() {
	_ani->stopMovement();

	Fighter::reset();
}

// scene65_dobOnLeftClick (41F880)
void DobFighter::onLeftClick() {
	if (isFree() && !stepForward())
		attack();
}

// scene65_dobOnRightClick (41F8B0)
void DobFighter::onRightClick() {
	if (!isFree())
		return;

	if (!inRange()) {
		stepBack();
		return;
	}

	if (g_ngi->_rnd.getRandomNumber(32767) % 2 != 0 || !stepBack())
		block();
}

// Kolyvan, the opponent (41F900 to 420020)
class KolFighter : public Fighter {
public:
	int _idle = 0; // +168: the AI waits while it is set
	int _closeCounter = 0; // +172
	int _farCounter = 0; // +176
	int _closeReload = 0; // +180
	int _farReload = 0; // +184

	// scene65_kolInit (41F950)
	bool init(Scene *scene) override;
	// scene65_kolHandleMessage (41FBA0)
	bool handleMessage(Command *cmd) override;
	// scene65_kolUpdate (41FA50)
	void update(int ms) override;

	// scene65_kolCounterReact (41FEA0), scene65_kolRecoverChances (41FED0)
	void counterReact() override;
	void recoverChances() override;
	// scene65_kolStepBack (41FF00), scene65_kolStepForward (41FF70)
	bool stepBack() override;
	bool stepForward() override;
	// scene65_kolTakeHit (41FD30)
	bool takeHit() override;
	// scene65_kolAttack (41FC90)
	void attack() override;

private:
	// scene65_kolBlock (41FCC0)
	void block();
	// scene65_kolRandomAction (41FFE0), scene65_kolRetreatOrBlock (420020)
	void randomAction();
	void retreatOrBlock();
};

// scene65_kolInit (41F950)
bool KolFighter::init(Scene *scene) {
	_staticIdle = ST_SC65_KOLYVAN;
	_staticBlock = ST_SC65_KOLYVAN;
	_staticLoose = ST_SC65_KOLYVAN;
	_unused24 = 0;
	_xOffset = 0;
	_counterReload = 0;
	_chanceB = 0;
	_chanceA = 0;
	_minA = 0;
	_idle = 0;
	_aniId = ANI_SC65_KOLYVAN;
	_farReload = 20;
	_farCounter = 20;
	_stepForwardId = MV_SC65_KOLYVAN_STEP_FW;
	_stepBackId = MV_SC65_KOLYVAN_STEP_BK;
	_attackId = MV_SC65_KOLYVAN_ATTACK;
	_blockId = MV_SC65_KOLYVAN_BLOCK;
	_looseId = MV_SC65_KOLYVAN_LOOSE;
	_dieId = MV_SC65_KOLYVAN_DIE;
	_maxHp = 9;
	_pushX = -500;
	_startX = 500;
	_unused104 = 10;
	_closeReload = 3;
	_closeCounter = 3;
	_maxA = 100;
	_maxB = 21;
	_minB = 1;
	_hitDeltaB = -1;
	_hitDeltaA = 1;
	_recoverB = 1;
	_recoverA = 1;
	_sounds[0] = SND_65_003;
	_sounds[1] = SND_65_037;
	_sounds[2] = SND_65_038;

	return Fighter::init(scene);
}

// scene65_kolHandleMessage (41FBA0)
bool KolFighter::handleMessage(Command *cmd) {
	const bool result = Fighter::handleMessage(cmd);
	const int message = cmd->_messageNum;

	if (_flags & kFighterRunning) {
		switch (message) {
		case MSG_SC65_KOL_UNBLOCKED:
			_flags &= ~(kFighterHit | kFighterBlocking);
			return true;
		case MSG_SC37_STOP_GAME:
			_flags = 0;
			return true;
		case MSG_SC65_DOB_ATTACK:
			if (_opponent->overlaps())
				takeHit();

			return true;
		case MSG_SC65_KOL_UNLOOSED:
			_flags &= ~(kFighterHit | 8);
			return true;
		case MSG_SC65_DOB_REPEAT:
			counterReact();
			return true;
		default:
			break;
		}
	} else {
		if (message == MSG_START_GAME) {
			_flags |= kFighterRunning;
			return true;
		}

		if (message == MSG_SC65_RESTART_GAME) {
			reset();
			return true;
		}
	}

	return result;
}

// scene65_kolUpdate (41FA50): the AI
void KolFighter::update(int ms) {
	if (_idle)
		return;

	if (!(_flags & kFighterRunning) || (_flags & 0xE))
		return;

	if (getX() > 1015 && ABS(_opponent->getX() - getX()) < 400) {
		attack();
		return;
	}

	if (inRange()) {
		if (overlaps()) {
			stepBack();
		} else if (_ani->currMovement() || _chanceB <= 5) {
			if (_closeCounter <= 0) {
				_closeCounter = _closeReload;
				randomAction();
			} else {
				_closeCounter--;
			}
		} else {
			retreatOrBlock();
			_chanceB -= 2;
		}

		return;
	}

	if (_farCounter <= 0) {
		if (static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * 0.00003051850947599719 >= 0.3)
			stepForward();
		else
			stepBack();

		_farCounter = _farReload;
	} else {
		_farCounter--;
	}
}

// scene65_kolCounterReact (41FEA0)
void KolFighter::counterReact() {
	addChanceB(1);

	if (!(_flags & kFighterBlocking) && inRange())
		block();
}

// scene65_kolRecoverChances (41FED0)
void KolFighter::recoverChances() {
	addChanceA(_recoverA);
	addChanceB(_recoverB);
}

// scene65_kolStepBack (41FF00): not on the right edge
bool KolFighter::stepBack() {
	if (!isFree())
		return false;

	const Movement *movement = _ani->currMovement();

	if (movement && _stepForwardId != static_cast<uint16>(movement->_id))
		return false;

	if (getX() >= 1000)
		return false;

	setStatic(_staticIdle);
	startMovement(_stepBackId);

	return true;
}

// scene65_kolStepForward (41FF70)
bool KolFighter::stepForward() {
	if (!isFree())
		return false;

	const Movement *movement = _ani->currMovement();

	if (movement && _stepBackId != static_cast<uint16>(movement->_id))
		return false;

	if (inRange() || _opponent->isSteppingForward())
		return false;

	setStatic(_staticIdle);
	startMovement(_stepForwardId);

	return true;
}

// scene65_kolTakeHit (41FD30): the animation stands where the fighter is
bool KolFighter::takeHit() {
	addChanceA(_hitDeltaA);
	addChanceB(_hitDeltaB);

	if ((_flags & kFighterBlocking) || (_flags & kFighterHit))
		return false;

	setHp(_hp - 1);
	_flags |= kFighterHit;

	const int x = getX();

	setStatic(_staticLoose);
	_ani->setPos(x, _ani->getPos().y);

	if (_hp <= 0) {
		startMovement(_dieId);
		postStopGame();

		return true;
	}

	startMovement(_looseId);
	Popovich::sound_playById(_sounds[g_ngi->_rnd.getRandomNumber(32767) % 3], 0, 0, -1);

	return true;
}

// scene65_kolAttack (41FC90)
void KolFighter::attack() {
	if (!isFree())
		return;

	Fighter::attack();
	_counter = _counterReload;
}

// scene65_kolBlock (41FCC0)
void KolFighter::block() {
	if (!isFree())
		return;

	const int x = getX();

	setStatic(_staticBlock);
	_ani->setPos(x, _ani->getPos().y);
	startMovement(_blockId);
	_flags = (_flags & ~8) | kFighterBlocking;
}

// scene65_kolRandomAction (41FFE0)
void KolFighter::randomAction() {
	if (!isFree())
		return;

	if (inRange()) {
		attack();
		return;
	}

	if (!stepForward())
		attack();
}

// scene65_kolRetreatOrBlock (420020)
void KolFighter::retreatOrBlock() {
	if (g_ngi->_rnd.getRandomNumber(32767) % 2 != 0) {
		block();
		return;
	}

	if (!stepBack())
		block();
}

// the camera follows the fighters (420100 to 420130)
class Camera : public SceneObject {
public:
	AniObject *_dobAni; // +8
	AniObject *_kolAni; // +12
	int _movementId; // +16

	// scene65_cameraCtor (420100)
	Camera(AniObject *dobAni, AniObject *kolAni, int movementId) : _dobAni(dobAni), _kolAni(kolAni), _movementId(movementId) {}
	// scene65_cameraUpdate (420080)
	void update(int ms) override;

private:
	// scene65_cameraGetTargetX (420130)
	int getTargetX() const;
};

// scene65_cameraUpdate (420080)
void Camera::update(int ms) {
	const Common::Rect &rc = g_ngi->_sceneRect;

	if (getTargetX() < rc.left + 300)
		g_ngi->_currentScene->_x = -400 - rc.left + getTargetX();

	if (getTargetX() > rc.right - 300)
		g_ngi->_currentScene->_x = 400 - rc.right + getTargetX();
}

// scene65_cameraGetTargetX (420130)
int Camera::getTargetX() const {
	const Movement *movement = _kolAni->currMovement();

	if (movement && _movementId == static_cast<uint16>(movement->_id))
		return _kolAni->getPosX();

	int x = (_kolAni->getPosX() + _dobAni->getPosX()) / 2;

	for (int i = x + 400; i < _dobAni->getPosX() + 50; i += 10)
		x += 10;

	return x;
}

// scene65_endFight (41EE90): the end movie, the credits and the menu, or the restart
void endFight(bool won) {
	if (won) {
		ModalVideoPlayer *player = new ModalVideoPlayer();
		Credits *credits = new Credits();
		Menu *menu = new Menu(1, 1);

		player->_parentObj = credits;
		credits->_parentObj = menu;

		playVideo(player, "movie10.avi");

		g_ngi->_modalObject = player;
	} else {
		g_dobAni->stopMovement();
		Popovich::Horse::runQueueCopy(QU_SC65_RESTART, 0);
	}
}

} // End of anonymous namespace

// scene65_initScene (41EB50)
void scene65_initScene(Scene *scene) {
	sceneObjects().push_back(new Blink(PIC_SC65_LIGHT_LEFT));
	sceneObjects().push_back(new Blink(PIC_SC65_LIGHT_RIGHT));

	// the camera gets the animations before the two fighters find them
	AniObject *kolAni = scene->findAniObjectById(ANI_SC65_KOLYVAN, -1);
	AniObject *dobAni = scene->findAniObjectById(ANI_DOBRYNYA, -1);

	sceneObjects().push_back(new Camera(dobAni, kolAni, MV_SC65_KOLYVAN_START));

	KolFighter *kolyvan = new KolFighter();
	DobFighter *dobrynya = new DobFighter();

	kolyvan->setOpponent(dobrynya);
	dobrynya->setOpponent(kolyvan);

	sceneObjects().push_back(kolyvan);
	sceneObjects().push_back(dobrynya);

	HudBar *kolBar = new HudBar(ANI_BAR_HOR_2, 613, 50, 0);

	kolyvan->setBar(kolBar);

	HudBar *dobBar = new HudBar(ANI_BAR_HOR_1, 187, 50, 0);

	dobrynya->setBar(dobBar);

	sceneObjects().push_back(kolBar);
	sceneObjects().push_back(dobBar);
	sceneObjects().push_back(new Hint(2));
}

// sceneHandler65 (41EAE0)
int sceneHandler65(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_SC65_SKIP || cmd->_messageNum == MSG_SC65_WIN_GAME)
		endFight(true);
	else if (cmd->_messageNum == MSG_SC65_RESTART_GAME)
		endFight(false);

	return 0;
}

} // End of namespace Dobrynya

} // End of namespace NGI
