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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"
#include "ngi/adv/dobrynya/ui.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	// consts begin
	SC_37 = 337,
	SC_41 = 341,
	MV_SC37_ZMEY2_RESSURECT = 1094,
	MV_SC37_ZMEY3_RESSURECT = 1095,
	QU_SC37_SC36 = 5525,
	ANI_SC37_ZMEY = 5529,
	MV_SC37_ZMEY3_TOATTACK = 5530,
	ST_SC37_ZMEY3 = 5766,
	ST_SC37_ZMEY3_ATTACK = 5767,
	MV_SC37_ZMEY2_TOATTACK = 5768,
	ST_SC37_ZMEY2 = 5769,
	ST_SC37_ZMEY2_ATTACK = 5770,
	MV_SC37_ZMEY1_TOATTACK = 5771,
	ST_SC37_ZMEY1 = 5772,
	ST_SC37_ZMEY1_ATTACK = 5773,
	MV_SC37_ZMEY3_FRATTACK = 5774,
	MV_SC37_ZMEY2_FRATTACK = 5775,
	MV_SC37_ZMEY1_FRATTACK = 5776,
	MV_SC37_ZMEY3_LOOSE = 5777,
	MV_SC37_ZMEY2_LOOSE = 5778,
	MV_SC37_ZMEY1_LOOSE = 5779,
	ANI_SC37_FIRE = 5785,
	MV_SC37_FIRE = 5786,
	ANI_SC37_DOB = 5789,
	MV_SC37_DOB_ATTACK = 5790,
	ST_SC37_DOB = 5791,
	MV_SC37_DOB_TOBLOCK = 5792,
	MV_SC37_DOB_FRBLOCK = 5794,
	MV_SC37_DOB_FW = 5795,
	ST_SC37_DOB_GO = 5796,
	MV_SC37_DOB_BK = 5797,
	MV_SC37_DOB_START = 5798,
	MV_SC37_DOB_DIE = 5800,
	MV_SC37_DOB_LOOSE = 5802,
	MSG_SC37_START_FIRE = 5804,
	MSG_SC37_DOB_ATTACK = 5805,
	MSG_SC37_ZMEY_UNBLOCKED = 5806,
	MSG_SC37_ZMEY_ATTACK = 5807,
	MSG_SC37_DOB_UNLOOSED = 5808,
	MSG_SC37_ZMEY_UNLOOSED = 5809,
	MSG_START_GAME = 5810,
	MSG_SC37_STOP_GAME = 5812,
	MSG_SC37_WIN_GAME = 5813,
	MSG_SC37_RESTART_GAME = 5814,
	ANI_BAR_HOR_1 = 6642,
	ANI_BAR_HOR_2 = 6662,
	SND_37_005 = 7345,
	SND_37_007 = 7347,
	SND_37_010 = 7350,
	SND_37_014 = 7354,
	SND_37_018 = 7358,
	SND_37_028 = 8385,
	SND_37_029 = 8386
	// consts end
};

enum {
	kCmdRemoveAllItems = 66,
	kMsgRButtonUp = 108,
	MSG_HELP = 109
};

// the flags of a fighter (+16)
enum {
	kFighterRunning = 1,
	kFighterHit = 2,
	kFighterBlocking = 4,
	kFighterHeadUp = 8,
	kFighterBreath = 0x20,
	kFighterEntering = 0x80
};

// 482B80: the movements, statics and sounds of the Zmey for its heads; the tables start at the
// indexes 1, 4, 7, 10, 13, 16, 19 and 22 and are indexed by the number of the heads (they overlap)
const int kHeadTable[26] = {
	0, 1081217024,
	MV_SC37_ZMEY1_TOATTACK, MV_SC37_ZMEY2_TOATTACK, MV_SC37_ZMEY3_TOATTACK,
	MV_SC37_ZMEY1_FRATTACK, MV_SC37_ZMEY2_FRATTACK, MV_SC37_ZMEY3_FRATTACK,
	MV_SC37_ZMEY1_FRATTACK, MV_SC37_ZMEY2_FRATTACK, MV_SC37_ZMEY3_FRATTACK,
	MV_SC37_ZMEY1_LOOSE, MV_SC37_ZMEY2_LOOSE, MV_SC37_ZMEY3_LOOSE,
	ST_SC37_ZMEY1, ST_SC37_ZMEY2, ST_SC37_ZMEY3,
	ST_SC37_ZMEY1_ATTACK, ST_SC37_ZMEY2_ATTACK, ST_SC37_ZMEY3_ATTACK,
	ST_SC37_ZMEY1_ATTACK, ST_SC37_ZMEY2_ATTACK, ST_SC37_ZMEY3_ATTACK,
	SND_37_018, SND_37_014, SND_37_010
};

int headToAttack(int heads) { return kHeadTable[1 + heads]; }
int headFromAttack(int heads) { return kHeadTable[4 + heads]; }
int headAttack(int heads) { return kHeadTable[7 + heads]; }
int headLoose(int heads) { return kHeadTable[10 + heads]; }
int headStatic(int heads) { return kHeadTable[13 + heads]; }
int headAttackStatic(int heads) { return kHeadTable[16 + heads]; }
int headHitStatic(int heads) { return kHeadTable[19 + heads]; }
int headFireSound(int heads) { return kHeadTable[22 + heads]; }

// 494CC0: where the fire of a head starts from the Zmey (412850), the pair 0 is never set
const int kFireOffsets[7][2] = {
	{ 0, 0 }, { -267, -48 }, { -274, -50 }, { -270, -78 }, { -255, -10 }, { -267, -31 }, { -268, -70 }
};

struct Bounds {
	int _left;
	int _top;
	int _right;
	int _bottom;
};

// IntersectRect: the rectangles have something in common
bool boundsIntersect(const Bounds &a, const Bounds &b) {
	return MAX(a._left, b._left) < MIN(a._right, b._right) && MAX(a._top, b._top) < MIN(a._bottom, b._bottom);
}

// a message of the fight goes to the queue of the messages
void postMessage(int messageNum) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = messageNum;
	cmd->_excFlags |= 2;

	cmd->postMessage();
}

// the fighter, the base of the Zmey and of Dobrynya (vtable 482BE8, dword indexes of the original
// in the comments)
class Scene37Fighter : public SceneObject {
public:
	int _startX = 0; // [2]
	int _hitX = 0; // [3]
	int _flags = 0; // [4]
	AniObject *_ani = nullptr; // [5]
	int _sounds[3] = { 0, 0, 0 }; // [6..8]: the hit sounds, the third is the hp
	int _maxHp = 0; // [9]
	int _unused10 = 0; // [10]: set to 0, never read
	Scene37Fighter *_opponent = nullptr; // [11]
	int _aniId = 0; // [12]
	int _moveForward = 0; // [13]
	int _moveBack = 0; // [14]
	int _moveAttack = 0; // [15]
	int _moveStopBreath = 0; // [16]
	int _moveStartAttack = 0; // [17]
	int _moveToBlock = 0; // [18]
	int _moveFromBlock = 0; // [19]
	int _moveLoose = 0; // [20]
	int _moveDie = 0; // [21]
	int _staticIdle = 0; // [22]
	int _staticAttack = 0; // [23]
	int _staticHit = 0; // [24]
	int _pushX = 0; // [25]: 200 for Dobrynya, -1500 for the Zmey, never read
	int _homeX = 0; // [26]: the same x as _startX, never read
	int _offsetX = 0; // [27]
	int _waitReload = 0; // [28]: 20, the value of _wait after an action
	int _attackStep = 0; // [29]
	int _attackChance = 0; // [30]
	int _counterChance = 0; // [31]
	int _counterMax = 0; // [32]
	int _counterMin = 0; // [33]
	int _attackMax = 0; // [34]
	int _attackMin = 0; // [35]
	int _attackOnHit = 0; // [36]
	int _counterOnHit = 0; // [37]
	int _recoverAttack = 0; // [38]
	int _recoverCounter = 0; // [39]
	int _wait = 0; // [40]: set from _waitReload after every action, never read
	HudBar *_bar = nullptr; // [41]
	int _dead = 0; // [42]: Dobrynya has no hp left

	// scene37_fighterCtor (412D50)
	Scene37Fighter() { setHp(0); }

	int &hp() { return _sounds[2]; }

	// scene37_fighterSetOpponent (412E50), scene37_fighterSetBar (412EA0)
	void setOpponent(Scene37Fighter *opponent) { _opponent = opponent; }
	void setBar(HudBar *bar) { _bar = bar; }
	// scene37_fighterSetHp (412EB0)
	void setHp(int value);
	// scene37_fighterAddCounterChance (412ED0), scene37_fighterAddAttackChance (412F00)
	void addCounterChance(int value);
	void addAttackChance(int value);

	// scene37_fighterInit (412E60)
	bool init(Scene *scene) override;
	// scene37_fighterUpdate (413120)
	void update(int ms) override;

	// vtable +44: the opponent has attacked, +48: the chances recover, +52, +56: the steps
	virtual void counterReact() {}
	virtual void recoverChances() {}
	virtual bool moveBack() { return false; }
	virtual bool moveForward() { return false; }
	// vtable +60: the hit, +64: the new game, +68: the attack
	virtual bool takeHit();
	virtual void reset();
	virtual void attack();

	// scene37_fighterGetBounds (413170), scene37_fighterOverlapsOpponent (413240)
	Bounds getBounds() const;
	bool overlapsOpponent() const;

protected:
	// the animation is idle or on one of the steps
	bool isIdleOrStepping() const;
};

// scene37_fighterSetHp (412EB0)
void Scene37Fighter::setHp(int value) {
	hp() = value;

	if (_bar)
		_bar->setValue(value);
}

// scene37_fighterAddCounterChance (412ED0)
void Scene37Fighter::addCounterChance(int value) {
	_counterChance += value;

	if (_counterChance > _counterMax)
		_counterChance = _counterMax;

	if (_counterChance < _counterMin)
		_counterChance = _counterMin;
}

// scene37_fighterAddAttackChance (412F00)
void Scene37Fighter::addAttackChance(int value) {
	_attackChance += value;

	if (_attackChance > _attackMax)
		_attackChance = _attackMax;

	if (_attackChance < _attackMin)
		_attackChance = _attackMin;
}

// scene37_fighterInit (412E60)
bool Scene37Fighter::init(Scene *scene) {
	_ani = scene->findAniObjectById(_aniId, -1);

	setHp(_maxHp);

	_wait = _waitReload;

	return true;
}

// scene37_fighterUpdate (413120)
void Scene37Fighter::update(int ms) {
	if (isIdleOrStepping())
		_hitX = _offsetX + _ani->getPos().x;
}

bool Scene37Fighter::isIdleOrStepping() const {
	Movement *movement = _ani->currMovement();

	return !movement || _moveForward == static_cast<uint16>(movement->_id) || _moveBack == static_cast<uint16>(movement->_id);
}

// scene37_fighterAttack (412F30)
void Scene37Fighter::attack() {
	if (!isIdleOrStepping())
		return;

	if ((_flags & kFighterBlocking) || (_flags & kFighterHit) || (_flags & kFighterHeadUp))
		return;

	const Common::Point pos = _ani->getPos();

	_ani->setStatic(static_cast<uint16>(_staticIdle));
	_ani->setPos(pos.x, pos.y);
	_ani->startMovement(_moveAttack, g_ngi->_globalMessageQueueList->compact(), -1);

	_opponent->counterReact();

	addCounterChance(_recoverCounter);
}

// scene37_fighterTakeHit (412FD0)
bool Scene37Fighter::takeHit() {
	addCounterChance(_counterOnHit);
	addAttackChance(_attackOnHit);

	if ((_flags & kFighterBlocking) || (_flags & kFighterHit))
		return false;

	setHp(hp() - 1);

	_flags |= kFighterHit;

	_ani->setStatic(static_cast<uint16>(_staticHit));

	if (hp() <= 0) {
		_ani->startMovement(_moveDie, g_ngi->_globalMessageQueueList->compact(), -1);

		postMessage(MSG_SC37_STOP_GAME);

		return true;
	}

	_ani->startMovement(_moveLoose, g_ngi->_globalMessageQueueList->compact(), -1);

	Popovich::sound_playById(_sounds[g_ngi->_rnd.getRandomNumber(32767) % 3], 0, 0, -1);

	return true;
}

// scene37_fighterReset (413280)
void Scene37Fighter::reset() {
	setHp(_maxHp);

	_flags = 1;
	_wait = _waitReload;
}

// scene37_fighterGetBounds (413170): the rectangle of the picture of the animation at its position
Bounds Scene37Fighter::getBounds() const {
	Movement *movement = _ani->currMovement();
	Phase *phase = movement ? movement->_curPhase : _ani->currStatics();
	const Common::Point pos = _ani->getPos();

	Bounds bounds;

	bounds._left = pos.x;
	bounds._top = pos.y;
	bounds._right = pos.x;
	bounds._bottom = pos.y;

	// guard: the original reads the size of the picture without a test
	if (!phase)
		return bounds;

	const Dims size = phase->getDimensions();

	bounds._left = pos.x - size.x / 2;
	bounds._top = pos.y - size.y / 2;
	bounds._right = pos.x + size.x / 2;
	bounds._bottom = pos.y + size.y / 2;

	return bounds;
}

// scene37_fighterOverlapsOpponent (413240)
bool Scene37Fighter::overlapsOpponent() const {
	return boundsIntersect(_opponent->getBounds(), getBounds());
}

// the fire that a head spits (vtable 482C80): it hits Dobrynya as long as it burns
class Scene37Fire : public SceneObject {
public:
	// scene37_fireCtor (413E70)
	Scene37Fire(AniObject *ani, Scene37Fighter *dob) : _ani(ani), _dob(dob) {}

	// scene37_fireHandleMessage (413EB0)
	bool handleMessage(Command *cmd) override;
	// scene37_fireUpdate (413ED0)
	void update(int ms) override;

private:
	// scene37_fireGetRect (413FA0)
	Bounds getRect() const;

	AniObject *_ani; // +16
	Scene37Fighter *_dob; // +20
};

// scene37_fireHandleMessage (413EB0)
bool Scene37Fire::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == MSG_SC37_RESTART_GAME)
		return true;

	return result;
}

// scene37_fireUpdate (413ED0)
void Scene37Fire::update(int ms) {
	if (_ani->_flags & 4) {
		if (boundsIntersect(getRect(), _dob->getBounds()))
			postMessage(MSG_SC37_ZMEY_ATTACK);
	}

	if (!_ani->currMovement() && (_ani->_flags & 4))
		_ani->hide();
}

// scene37_fireGetRect (413FA0): the column of the fire from the top of the screen to its bottom
Bounds Scene37Fire::getRect() const {
	Movement *movement = _ani->currMovement();
	Phase *phase = movement ? movement->_curPhase : _ani->currStatics();
	const Common::Point pos = _ani->getPos();

	Bounds bounds;

	bounds._left = pos.x;
	bounds._top = 0;
	bounds._right = pos.x;
	bounds._bottom = g_ngi->_sceneRect.bottom;

	// guard: the original reads the size of the picture without a test
	if (!phase)
		return bounds;

	const Dims size = phase->getDimensions();

	bounds._left = pos.x - size.x / 2;
	bounds._right = pos.x + size.x / 2;

	return bounds;
}

// the Zmey Gorynych (vtable 482C30, 0xCC bytes)
class Scene37Zmey : public Scene37Fighter {
public:
	int _fireAniId = 0; // [43]
	AniObject *_fire[3] = { nullptr, nullptr, nullptr }; // [44..46]
	int _heads = 0; // [47]
	int _resurrectTimer = 0; // [48]
	int _state = 0; // [49]: 0 waits, 1 breathes fire, 2 stops breathing, 3 dead
	int _timer = 0; // [50]

	// scene37_zmeyCtor (4132A0)
	Scene37Zmey() {}

	// scene37_zmeyInit (4132F0)
	bool init(Scene *scene) override;
	// scene37_zmeyHandleMessage (4139F0)
	bool handleMessage(Command *cmd) override;
	// scene37_zmeyUpdate (413650)
	void update(int ms) override;

	// scene37_zmeyCounterReact (413D50), scene37_zmeyRecoverChances (413DA0)
	void counterReact() override;
	void recoverChances() override;
	// scene37_zmeyTakeHit (413B50), scene37_zmeyReset (413DC0), scene37_zmeyAttack (413890)
	bool takeHit() override;
	void reset() override;
	void attack() override;

private:
	// scene37_zmeyStartAttack (413AE0), scene37_zmeyStopBreath (413C20), scene37_zmeySpitFire (413C70)
	void startAttack();
	void stopBreath();
	void spitFire();
	// scene37_zmeyResurrectHead (4138D0)
	void resurrectHead();
	// the movements and statics of the heads that are there (482B84 to 482BCC)
	void loadHeads();
};

// the rand of the C runtime
int crtRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// the tables 482B84 to 482BCC for the heads that are there
void Scene37Zmey::loadHeads() {
	_moveAttack = headToAttack(hp());
	_moveStopBreath = headFromAttack(hp());
	_moveStartAttack = headAttack(hp());
	_moveLoose = headLoose(hp());
	_staticIdle = headStatic(hp());
	_staticAttack = headAttackStatic(hp());
	_staticHit = headHitStatic(hp());
}

// scene37_zmeyInit (4132F0)
bool Scene37Zmey::init(Scene *scene) {
	_aniId = ANI_SC37_ZMEY;
	_moveAttack = MV_SC37_ZMEY3_TOATTACK;
	_moveStopBreath = MV_SC37_ZMEY3_FRATTACK;
	_moveStartAttack = MV_SC37_ZMEY3_FRATTACK;
	_staticAttack = ST_SC37_ZMEY3_ATTACK;
	_staticHit = ST_SC37_ZMEY3_ATTACK;
	_homeX = 500;
	_startX = 500;
	_attackMin = 30;
	_recoverAttack = 30;
	_moveLoose = MV_SC37_ZMEY3_LOOSE;
	_moveDie = MV_SC37_ZMEY1_LOOSE;
	_staticIdle = ST_SC37_ZMEY3;
	_fireAniId = ANI_SC37_FIRE;
	_timer = 700;
	_state = 0;
	_resurrectTimer = 21001;
	_heads = 3;
	_maxHp = 3;
	_unused10 = 0;
	_pushX = -1500;
	_offsetX = 0;
	_waitReload = 20;
	_attackStep = 10;
	_attackChance = 0;
	_counterChance = 0;
	_counterMax = 70;
	_counterMin = 0;
	_attackMax = 200;
	_attackOnHit = -80;
	_counterOnHit = 80;
	_recoverCounter = 50;

	AniObject *fire = scene->findAniObjectById(ANI_SC37_FIRE, -1);

	if (fire) {
		for (int i = 0; i < 3; i++) {
			_fire[i] = new AniObject(fire);

			scene->addStaticAni(_fire[i], true);

			sceneObjects().push_back(new Scene37Fire(_fire[i], _opponent));
		}
	}

	_sounds[0] = 0;
	_sounds[1] = 0;
	hp() = 0;

	return Scene37Fighter::init(scene);
}

// scene37_zmeyHandleMessage (4139F0)
bool Scene37Zmey::handleMessage(Command *cmd) {
	bool result = SceneObject::handleMessage(cmd);
	const int message = cmd->_messageNum;

	if (!(_flags & kFighterRunning)) {
		if (message == MSG_START_GAME) {
			_flags |= kFighterRunning;

			return true;
		}

		if (message == MSG_SC37_RESTART_GAME) {
			reset();

			return true;
		}

		return result;
	}

	switch (message) {
	case MSG_SC37_START_FIRE:
		_flags |= kFighterBreath;
		_wait = _waitReload;
		result = true;
		break;

	case MSG_SC37_DOB_ATTACK:
		if (!_opponent->overlapsOpponent())
			return true;

		takeHit();
		result = true;
		break;

	case MSG_SC37_ZMEY_UNBLOCKED:
		_flags &= ~(kFighterHit | kFighterBlocking);
		result = true;
		break;

	case MSG_SC37_ZMEY_UNLOOSED:
		_flags &= ~(kFighterHit | kFighterHeadUp);
		result = true;
		break;

	case MSG_SC37_STOP_GAME:
		_flags &= ~kFighterRunning;
		result = true;
		break;

	default:
		break;
	}

	return result;
}

// scene37_zmeyUpdate (413650)
void Scene37Zmey::update(int ms) {
	Scene37Fighter::update(ms);

	if (_heads < 3)
		_resurrectTimer -= ms;

	_timer -= ms;

	if (_timer > 0)
		return;

	// the patch 1.01 (413960) runs the state machine only while no movement plays
	if (_ani->currMovement())
		return;

	switch (_state) {
	case 0:
		_ani->setStatic(static_cast<uint16>(_staticIdle));

		if (_opponent->_dead)
			return;

		if (_opponent->_flags & kFighterEntering) {
			attack();
			_wait = _waitReload;
			return;
		}

		if (_heads < 3 && _resurrectTimer <= 0 && (_flags & kFighterRunning)) {
			resurrectHead();
			return;
		}

		if (_flags & kFighterHeadUp) {
			if (_ani->currMovement()) {
				_wait = _waitReload;
				return;
			}

			if (crtRand() < 0x7FFF * _counterChance / 100) {
				startAttack();
				_wait = _waitReload;
				return;
			}
		} else {
			if (!(_flags & kFighterBlocking) && !(_flags & kFighterHit) && crtRand() < 0x7FFF * _attackChance / 100) {
				attack();
				_wait = _waitReload;
				return;
			}

			if (crtRand() < 0x7FFF * _counterChance / 100) {
				addAttackChance(_attackStep);
				_wait = _waitReload;
				return;
			}
		}

		addAttackChance(_attackStep);
		addCounterChance(-_attackStep);

		_wait = _waitReload;
		break;

	case 1:
		if (_flags & kFighterBreath)
			spitFire();

		_state = 2;
		_timer = 1900;
		break;

	case 2:
		stopBreath();

		_state = 0;
		_timer = rand_range(1300, 1400);
		break;

	default:
		break;
	}
}

// scene37_zmeyAttack (413890)
void Scene37Zmey::attack() {
	if (_ani->_messageQueueId > 0)
		return;

	Scene37Fighter::attack();

	_state = 1;
	_flags |= kFighterHeadUp;
	_timer = 700;
}

// scene37_zmeyResurrectHead (4138D0)
void Scene37Zmey::resurrectHead() {
	if (!isIdleOrStepping())
		return;

	if ((_flags & kFighterBlocking) || (_flags & kFighterHit))
		return;

	if (_heads == 1)
		_ani->startMovement(MV_SC37_ZMEY2_RESSURECT, g_ngi->_globalMessageQueueList->compact(), -1);
	else
		_ani->startMovement(MV_SC37_ZMEY3_RESSURECT, g_ngi->_globalMessageQueueList->compact(), -1);

	_opponent->counterReact();

	addCounterChance(_recoverCounter);

	_flags |= kFighterHeadUp;
	_state = 1;
	_timer = 1000;

	_resurrectTimer = rand_range(14000, 21000);
	_heads++;

	setHp(hp() + 1);

	loadHeads();
}

// scene37_zmeyHandleMessage (4139F0) sets the flags, the attack and the fire follow
// scene37_zmeyStartAttack (413AE0)
void Scene37Zmey::startAttack() {
	if (_ani->_messageQueueId > 0)
		return;

	const Common::Point pos = _ani->getPos();

	_ani->setStatic(static_cast<uint16>(_staticAttack));
	_ani->setPos(pos.x, pos.y);
	_ani->startMovement(_moveStartAttack, g_ngi->_globalMessageQueueList->compact(), -1);

	_flags = (_flags & ~(kFighterBlocking | kFighterHeadUp)) | kFighterBlocking;
}

// scene37_zmeyTakeHit (413B50)
bool Scene37Zmey::takeHit() {
	if (!Scene37Fighter::takeHit())
		return false;

	// the patch 1.01 (413E60) also clears the head up flag
	_flags &= ~(kFighterBreath | kFighterHeadUp);

	if (hp() <= 0) {
		_state = 3;

		return true;
	}

	loadHeads();

	_heads--;
	_resurrectTimer = static_cast<int>(static_cast<int64>(static_cast<double>(crtRand()) * 0.000030518509 * 7001.0 + 14000.0));

	return true;
}

// scene37_zmeyStopBreath (413C20)
void Scene37Zmey::stopBreath() {
	if (_ani->_messageQueueId > 0)
		return;

	if (!(_flags & kFighterHeadUp))
		return;

	_ani->setStatic(static_cast<uint16>(_staticAttack));
	_ani->startMovement(_moveStopBreath, g_ngi->_globalMessageQueueList->compact(), -1);

	_flags &= ~kFighterHeadUp;
}

// scene37_zmeySpitFire (413C70): every head spits a fire from its place
void Scene37Zmey::spitFire() {
	const Common::Point pos = _ani->getPos();
	int x = pos.x;

	if (hp() > 0) {
		for (int i = 0; i < hp(); i++) {
			if ((_opponent->_flags & kFighterEntering) && g_ngi->_sceneRect.right < 1920)
				x = g_ngi->_sceneRect.right;

			const int place = hp() + i;

			_fire[i]->show1(x + kFireOffsets[place][0], pos.y + kFireOffsets[place][1], MV_SC37_FIRE, 0);
			_fire[i]->startMovement(MV_SC37_FIRE, g_ngi->_globalMessageQueueList->compact(), -1);

			Popovich::sound_playById(headFireSound(hp()), 0, 0, -1);
		}
	}

	_flags &= ~kFighterBreath;
}

// scene37_zmeyCounterReact (413D50): the Dobrynya attack is answered with a chance
void Scene37Zmey::counterReact() {
	const int value = crtRand();

	if (value < 0x7FFF * _counterChance / 100 && !(_flags & kFighterBlocking)) {
		if (_opponent->overlapsOpponent())
			startAttack();
	}
}

// scene37_zmeyRecoverChances (413DA0)
void Scene37Zmey::recoverChances() {
	addCounterChance(_recoverCounter);
	addAttackChance(_recoverAttack);
}

// scene37_zmeyReset (413DC0)
void Scene37Zmey::reset() {
	_ani->stopMovement();
	_ani->show1(2227, 270, MV_SC37_ZMEY3_TOATTACK, 0);

	Scene37Fighter::reset();

	loadHeads();

	_attackStep = 10;
	_attackChance = 0;
	_counterChance = 0;
}

// Dobrynya (vtable 482CAC, 0xB4 bytes)
class Scene37Dob : public Scene37Fighter {
public:
	int _countdown = 0; // [44]

	// scene37_dobCtor (414010)
	Scene37Dob() {}

	// scene37_dobInit (414060)
	bool init(Scene *scene) override;
	// scene37_dobHandleMessage (414270)
	bool handleMessage(Command *cmd) override;
	// scene37_dobUpdate (414110)
	void update(int ms) override;

	// scene37_dobMoveBack (4144F0), scene37_dobMoveForward (414540)
	bool moveBack() override;
	bool moveForward() override;
	// scene37_dobTakeHit (414430), scene37_dobReset (414570)
	bool takeHit() override;
	void reset() override;

private:
	// scene37_dobBlock (414350), scene37_dobUnblock (4143F0)
	void block();
	void unblock();
};

// scene37_dobInit (414060)
bool Scene37Dob::init(Scene *scene) {
	_staticIdle = ST_SC37_DOB;
	_staticHit = ST_SC37_DOB;
	_aniId = ANI_SC37_DOB;
	_flags |= kFighterEntering;
	_moveForward = MV_SC37_DOB_FW;
	_unused10 = 0;
	_offsetX = 0;
	_dead = 0;
	_moveBack = MV_SC37_DOB_BK;
	_moveAttack = MV_SC37_DOB_ATTACK;
	_moveToBlock = MV_SC37_DOB_TOBLOCK;
	_moveFromBlock = MV_SC37_DOB_FRBLOCK;
	_moveLoose = MV_SC37_DOB_LOOSE;
	_moveDie = MV_SC37_DOB_DIE;
	_maxHp = 9;
	_homeX = 50;
	_pushX = 200;
	_startX = 50;
	_waitReload = 20;
	_sounds[0] = SND_37_005;
	_sounds[1] = SND_37_028;
	_sounds[2] = SND_37_029;
	_countdown = 120;

	return Scene37Fighter::init(scene);
}

// scene37_dobHandleMessage (414270)
bool Scene37Dob::handleMessage(Command *cmd) {
	bool result = SceneObject::handleMessage(cmd);
	const int message = cmd->_messageNum;

	if (_flags & kFighterRunning) {
		switch (message) {
		case MSG_SC37_ZMEY_ATTACK:
			takeHit();
			return true;

		case kMsgLButtonDown:
			attack();
			return true;

		case kMsgRButtonDown2004:
			block();
			return true;

		case kMsgRButtonUp:
			unblock();
			return true;

		case MSG_SC37_DOB_UNLOOSED:
			_flags &= ~kFighterHit;
			return true;

		case MSG_SC37_STOP_GAME:
			_flags &= ~kFighterRunning;
			return true;

		default:
			break;
		}

		return result;
	}

	if (message == MSG_START_GAME) {
		_flags |= kFighterRunning;

		return true;
	}

	if (message == MSG_SC37_RESTART_GAME) {
		reset();

		return true;
	}

	return result;
}

// scene37_dobUpdate (414110)
void Scene37Dob::update(int ms) {
	if (_dead) {
		const int old = _countdown;

		_countdown = old - 1;

		if (old <= 0) {
			postMessage(MSG_SC37_RESTART_GAME);

			_dead = 0;

			reset();
		}

		return;
	}

	if ((_flags & kFighterBlocking) || !(_flags & kFighterEntering))
		return;

	if (_ani->_messageQueueId <= 0) {
		const Common::Point pos = _ani->getPos();

		_ani->setStatic(static_cast<uint16>(_staticIdle));
		_ani->setPos(pos.x, 419);

		moveForward();
	}

	if (_ani->getPos().x >= 1820) {
		_flags &= ~kFighterEntering;

		_ani->stopMovement();
		_ani->setStatic(static_cast<uint16>(_staticIdle));
	}
}

// scene37_dobBlock (414350)
void Scene37Dob::block() {
	if (!isIdleOrStepping())
		return;

	if ((_flags & kFighterBlocking) || (_flags & kFighterHit))
		return;

	const Common::Point pos = _ani->getPos();

	_ani->setStatic(static_cast<uint16>(_staticIdle));
	_ani->setPos(pos.x, pos.y);
	_ani->startMovement(_moveToBlock, g_ngi->_globalMessageQueueList->compact(), -1);

	Popovich::sound_playById(SND_37_007, 0, 0, -1);

	_flags |= kFighterBlocking;
}

// scene37_dobUnblock (4143F0)
void Scene37Dob::unblock() {
	if (!(_flags & kFighterBlocking))
		return;

	_ani->stopMovement();
	_ani->startMovement(_moveFromBlock, g_ngi->_globalMessageQueueList->compact(), -1);

	_flags &= ~kFighterBlocking;
}

// scene37_dobTakeHit (414430)
bool Scene37Dob::takeHit() {
	if ((_flags & kFighterBlocking) || (_flags & kFighterHit))
		return false;

	setHp(hp() - 1);

	_flags |= kFighterHit;

	_ani->setStatic(static_cast<uint16>(_staticHit));

	if (hp() <= 0) {
		_dead = 1;
		_countdown = 120;

		_ani->startMovement(_moveDie, g_ngi->_globalMessageQueueList->compact(), -1);
	} else {
		_ani->startMovement(_moveLoose, g_ngi->_globalMessageQueueList->compact(), -1);

		Popovich::sound_playById(_sounds[crtRand() % 3], 0, 0, -1);
	}

	return true;
}

// scene37_dobMoveBack (4144F0)
bool Scene37Dob::moveBack() {
	Movement *movement = _ani->currMovement();

	if (movement && _moveForward != static_cast<uint16>(movement->_id))
		return false;

	if (_hitX <= 100)
		return false;

	_ani->setStatic(static_cast<uint16>(_staticIdle));
	_ani->startMovement(_moveBack, g_ngi->_globalMessageQueueList->compact(), -1);

	return true;
}

// scene37_dobMoveForward (414540)
bool Scene37Dob::moveForward() {
	_ani->setStatic(ST_SC37_DOB_GO);
	_ani->startMovement(_moveForward, g_ngi->_globalMessageQueueList->compact(), -1);

	return true;
}

// scene37_dobReset (414570)
void Scene37Dob::reset() {
	_dead = 0;
	_countdown = 120;

	_ani->stopMovement();
	_ani->show1(50, 419, MV_SC37_DOB_START, 0);

	Scene37Fighter::reset();

	_flags |= kFighterEntering;

	_ani->setStatic(static_cast<uint16>(_staticIdle));
}

// the camera that follows Dobrynya while he comes in (vtable 482CF4)
class Scene37Camera : public SceneObject {
public:
	// scene37_cameraCtor (4145F0)
	Scene37Camera(Scene37Fighter *dob, AniObject *zmey) : _dob(dob), _zmey(zmey) {}

	// scene37_cameraHandleMessage (4146B0)
	bool handleMessage(Command *cmd) override;
	// scene37_cameraUpdate (4146E0)
	void update(int ms) override;

	// scene37_cameraGetTargetX (414730, vtable +48): the middle between Dobrynya and the Zmey
	// FIXME: Unused method
	// int getTargetX() const;

private:
	// scene37_cameraScrollHome (414630)
	void scrollHome();

	Scene37Fighter *_dob; // +8
	AniObject *_zmey; // +12
};

// scene37_cameraScrollHome (414630)
void Scene37Camera::scrollHome() {
	Command *cmd = new Command();

	cmd->_x = 0;
	cmd->_y = 0;
	cmd->_cmd = kCmdScrollScene;
	cmd->_messageNum = 0;
	cmd->_excFlags |= 2;

	cmd->postMessage();
}

// scene37_cameraHandleMessage (4146B0)
bool Scene37Camera::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == MSG_SC37_RESTART_GAME) {
		scrollHome();

		return true;
	}

	return result;
}

// scene37_cameraUpdate (4146E0)
void Scene37Camera::update(int ms) {
	if (!(_dob->_flags & kFighterEntering)) {
		g_ngi->_currentScene->_x = 2400;

		return;
	}

	Movement *movement = _dob->_ani->currMovement();

	if (movement && static_cast<uint16>(movement->_id) == MV_SC37_DOB_FW)
		g_ngi->_currentScene->_x = -90 - g_ngi->_sceneRect.left + _dob->_ani->getPosX();
}

// scene37_cameraGetTargetX (414730)
// FIXME: Unused method
#if 0
int Scene37Camera::getTargetX() const {
	int x = (_dob->_ani->getPos().x + _zmey->getPosX()) / 2;

	for (int i = x + 400; i < _dob->_ani->getPos().x + 50; i += 10)
		x += 10;

	return x;
}
#endif

// scene37_endFight (412C00): the win, the movie goes on with the scene 41
void scene37_endFight(bool win) {
	if (!win) {
		g_dobAni->stopMovement();

		runQueueByIdWithAni(nullptr, QU_SC37_SC36, 0);

		return;
	}

	Command *remove = new Command(0, kCmdRemoveAllItems, 0, 0, 0, 0, 1, 0, 0, 0);

	remove->_excFlags |= 3;
	remove->handle();

	ModalVideoPlayer *player = new ModalVideoPlayer();

	player->_parentObj = nullptr;

	Command *end = new Command();

	end->_cmd = kCmdMessage;
	end->_messageNum = kMsgPreloadScene;
	end->_parentId = SC_37;
	end->_param = SC_41;
	end->_excFlags = 2;

	player->_endCommand = end;

	playVideo(player, "movie06.avi");

	g_ngi->_modalObject = player;
}

} // End of anonymous namespace

// sceneHandler37 (412920)
int sceneHandler37(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_HELP || cmd->_messageNum == MSG_SC37_WIN_GAME)
		scene37_endFight(true);

	return 0;
}

// scene37_initScene (412970)
void scene37_initScene(Scene *scene) {
	Scene37Zmey *zmey = new Scene37Zmey();
	Scene37Dob *dob = new Scene37Dob();

	zmey->setOpponent(dob);
	dob->setOpponent(zmey);

	sceneObjects().push_back(zmey);
	sceneObjects().push_back(dob);
	sceneObjects().push_back(new Scene37Camera(dob, scene->findAniObjectById(ANI_SC37_ZMEY, -1)));

	HudBar *zmeyBar = new HudBar(ANI_BAR_HOR_2, 613, 50, 0);

	zmey->setBar(zmeyBar);

	HudBar *dobBar = new HudBar(ANI_BAR_HOR_1, 187, 50, 0);

	dob->setBar(dobBar);

	sceneObjects().push_back(zmeyBar);
	sceneObjects().push_back(dobBar);
	sceneObjects().push_back(new Hint(2));
}

} // End of namespace Dobrynya

} // End of namespace NGI
