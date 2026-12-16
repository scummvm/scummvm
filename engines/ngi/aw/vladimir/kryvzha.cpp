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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/vladimir/bosses.h"
#include "ngi/aw/vladimir/hero.h"
#include "ngi/aw/vladimir/framework.h"

// CKryvzha, CLoc8Kryvzha and CLoc9Kryvzha: the flying boss of the levels 8 to 10

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeKryvzha() {
	return new CKryvzha();
}

static CSerializable *makeLoc8Kryvzha() {
	return new CLoc8Kryvzha();
}

static CSerializable *makeLoc9Kryvzha() {
	return new CLoc9Kryvzha();
}

// the class records (CreateObject 413560, 415FA0 and 416650)
const ClassInfo kKryvzhaClass = {
	"CKryvzha", 2016, 0x413560, &makeKryvzha, "CCharacter"
};

const ClassInfo kLoc8KryvzhaClass = {
	"CLoc8Kryvzha", 2056, 0x415fa0, &makeLoc8Kryvzha, "CKryvzha"
};

const ClassInfo kLoc9KryvzhaClass = {
	"CLoc9Kryvzha", 2072, 0x416650, &makeLoc9Kryvzha, "CLoc8Kryvzha"
};

// the start of the fire of the ten directions and its speed (CKryvzha_vf32 415B70)
static const int kFirePos[10][2] = {
	{ 50, 50 }, { 350, 100 }, { 850, 100 }, { 1150, 50 }, { 100, 320 },
	{ 100, 390 }, { 100, 700 }, { 1100, 320 }, { 1100, 390 }, { 1100, 700 }
};

static const int kFireSpeed[10] = {
	10, 9, -8, -10, 6, 8, 7, -5, -9, -7
};

// the targets of the moves (CKryvzha_vf32 415B70): the floor, the ledges and the high ones
static const int kWaypoints[10][2] = {
	{ 250, 537 }, { 375, 537 }, { 550, 349 }, { 650, 349 }, { 840, 537 },
	{ 945, 537 }, { 250, 349 }, { 375, 349 }, { 840, 349 }, { 945, 349 }
};

// the ground of Terassa1, Terassa2, Terassa3, VozvNiz and VozvVerh (CKryvzha_vf9 414BE0)
static const int kTerraceGround[5] = {
	780, 590, 415, 680, 495
};

// the waypoints that pickTarget (415620) picks on the ledges: the hero on the right, on the left
static const int kLedges[2][5] = {
	{ 0, 1, 2, 6, 7 }, { 3, 4, 5, 8, 9 }
};

// the corners of CLoc8Kryvzha_chooseCorner (416280)
static const int kCorners[4][2] = {
	{ 600, 360 }, { 240, 525 }, { 250, 720 }, { 930, 720 }
};

// the movements of the attack of CKryvzha_startAttackFacing (414B40): flags 0x10, 0x20 and 0x40
// with the bit 1 (left) and the bit 2 (right)
static const int kAttackMoves[3][2] = {
	{ 5328, 5329 }, { 5324, 5326 }, { 5330, 5331 }
};

// a message of the boss to the scene
static void postMessage(int messageNum, int id) {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = messageNum;
	cmd->_param = id;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// hero_rangeOverlap (414090) of one terrace, the name of the terrace is not used
static void overlapRange(int from, int to, const WinRect &rect, int *range) {
	hero_rangeOverlap(from, to, rect.left, rect.top, rect.right, rect.bottom, 0, range);
}

// CDxAnimatedObject_assign (477330)
static void assignDxObject(CDxAnimatedObject &dst, const CDxAnimatedObject &src) {
	dst._id = src._id;
	dst._name = src._name;
	dst._flags = src._flags;
	dst._unusedId = src._unusedId;
	dst._region.setOrigin(src._region.getOrigin());
	dst._region._data = src._region._data;
	dst._region.updateBounds();
	dst._idVis = src._idVis;
	dst._visibleFlag = src._visibleFlag;
	dst._dxAniFlags = src._dxAniFlags;
}

// ---- CKryvzha ----

// CKryvzha_ctor (4135F0)
CKryvzha::CKryvzha() {
	_killer = static_cast<CPhysicalObject *>(createObject("CAwMovingKiller"));

	CKryvzha::setDefaults();
}

// CKryvzha_copyCtor (413730)
CKryvzha::CKryvzha(const CKryvzha &src) : CCharacter(src) {
	_killer = static_cast<CPhysicalObject *>(createObject("CAwMovingKiller"));

	CKryvzha::setDefaults();

	_attackDescIds = src._attackDescIds;

	// guard: the killer of the source is made by the ctor
	if (src._killer)
		_killerTemplate = src._killer->clone();

	assignDxObject(_telePic, src._telePic);
}

// CKryvzha_dtorBody (4139E0)
CKryvzha::~CKryvzha() {
	delete _killerTemplate;
	delete _killer;
}

const ClassInfo *CKryvzha::getRuntimeClass() const {
	return &kKryvzhaClass;
}

// CKryvzha_clone (4136B0)
CGameObject *CKryvzha::clone() {
	return new CKryvzha(*this);
}

// CKryvzha_vf5 (413B70)
int CKryvzha::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	if (save) {
		Serializable_saveIntArray(node, "m_aAttackDescIds", _attackDescIds);
	} else {
		GameVar *ids = findSubVar(node, "INTARRAY", "m_aAttackDescIds");

		if (ids) {
			for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
				_attackDescIds.push_back(child->getAttrAsInt("nId"));
		}
	}

	if (!flag)
		return 0;

	if (save) {
		Serializable_saveArray(node, "m_aAttackDescs", _attackDescs, flag);

		// guard: the killer is made by the ctor
		if (_killer)
			Serializable_saveMember(node, "m_Killer", _killer, flag, "CAwMovingKiller");

		Serializable_saveMember(node, "m_TelePic", &_telePic, flag, "CDxAnimatedObject");
	} else {
		Serializable_loadArray(node, "m_aAttackDescs", _attackDescs, flag);

		if (_killer)
			Serializable_loadMember(node, "m_Killer", _killer, flag);

		Serializable_loadMember(node, "m_TelePic", &_telePic, flag);
	}

	return 0;
}

// CKryvzha_vf32 (415B70)
int CKryvzha::setDefaults() {
	for (int i = 0; i < 10; i++) {
		_waypoint[i].x = kWaypoints[i][0];
		_waypoint[i].y = kWaypoints[i][1];
		_firePos[i].x = kFirePos[i][0];
		_firePos[i].y = kFirePos[i][1];
		_fireVel[i].x = kFireSpeed[i];
		_fireVel[i].y = 0;
	}

	_unusedParamB = 10;
	_unusedParamA = 0;
	_attackDelayMax = 50;
	_attackDelay = 50;
	_moveWait = 120;
	_moveWaitMax = 120;
	_curHitpoints = _maxHitpoints;
	_unusedIndex = -1;
	_levelTolerance = 10;
	_sameRowRange = 30;
	_facing = 0;
	_state = kStateIdle;
	_attackFlags = 0;
	_fireCount = 0;
	_fireWait = 90;
	_fireWaitMax = 90;
	_deathWaitMax = 30;

	return 0;
}

// CKryvzha_vf14 (415E30)
int CKryvzha::postLoad() {
	setDefaults();

	if (!CCharacter::postLoad())
		return 0;

	_scene = static_cast<CVladimirScene *>(getCurrentSceneEntry());

	if (!_scene)
		return 0;

	_sceneLeft = _scene->_topLeftX;
	_sceneRight = _sceneLeft + 800;

	for (uint i = 0; i < _attackDescIds.size(); i++) {
		CSerializable *description = _scene->findDataById(_attackDescIds[i]);

		if (!description || !isKindOf(description, "CAttackDescription"))
			return 0;

		_attackDescs.push_back(description);
	}

	if (_scene->getId() == 410)
		postMessage(639, _id);

	return 1;
}

// CKryvzha_vf16 (413B10)
int CKryvzha::draw(void *screen, const WinPoint *offset) {
	CCharacter::draw(screen, offset);

	WinPoint pos;

	getPosition(&pos);

	WinPoint at;

	at.x = offset->x + pos.x;
	at.y = offset->y + pos.y;

	return _telePic.draw(screen, &at);
}

// CKryvzha_vf17 (413AD0): CCharacter_vf17 (46CCF0) first
int CKryvzha::load() {
	if (CAnimatedObject::load())
		_aniCache = _ani;

	return _telePic.load();
}

// CKryvzha_vf18 (413AF0)
int CKryvzha::unload() {
	CCharacter::unload();

	return _telePic.unload();
}

// CKryvzha_startPosoh (4140D0)
void CKryvzha::startPosoh() {
	setPosition(_target.x, _target.y);

	if (_heroPos.x >= _target.x) {
		_facing = 1;
		playMovement(5333, 0);	// MV_KRYVZHA_POSOH_RIGHT
	} else {
		_facing = 0;
		playMovement(5332, 0);	// MV_KRYVZHA_POSOH_LEFT
	}

	_state = kStateStrike;
	_telePic._dxAniFlags |= 1;
	_telePic._movement._curPhase = 0;
}

// CKryvzha_spawnFire (414200)
void CKryvzha::spawnFire(int x, int y, const CFloatPoint &velocity) {
	// guard: the template is only there in a clone of the boss
	if (!_killerTemplate)
		return;

	CPhysicalObject *fire = static_cast<CPhysicalObject *>(_killerTemplate->clone());

	fire->setPosition(x, y);

	LPPoint force;

	force.x = velocity._x;
	force.y = velocity._y;
	force.z = velocity._z;
	fire->setForce(force);

	getCurrentScene()->addChild(fire);
	_fireCount++;

	postMessage(130, fire->getId());
}

// CKryvzha_spawnFireDir (4142E0)
void CKryvzha::spawnFireDir(int index) {
	spawnFire(_firePos[index].x, _firePos[index].y, CFloatPoint(_fireVel[index]));
}

// the terraces of the boss and of the hero (CKryvzha_vf9 414BE0, chooseFirePattern 414320)
void CKryvzha::calcTerraces() {
	_ownRange[0] = -1;
	_ownRange[2] = -1;

	for (int i = 0; i < 5; i++)
		_ownTerrace[i] = ABS(_ownRect.bottom - kTerraceGround[i]) < _levelTolerance;

	if (_ownTerrace[0])
		overlapRange(_sceneLeft, _sceneRight, _ownRect, _ownRange);

	if (_ownTerrace[1]) {
		overlapRange(_sceneLeft, 400, _ownRect, _ownRange);
		overlapRange(575, 625, _ownRect, _ownRange);
		overlapRange(800, _sceneRight, _ownRect, _ownRange);
	}

	if (_ownTerrace[2]) {
		overlapRange(_sceneLeft, 400, _ownRect, _ownRange);
		overlapRange(500, 700, _ownRect, _ownRange);
		overlapRange(800, _sceneRight, _ownRect, _ownRange);
	}

	if (_ownTerrace[3])
		overlapRange(575, 625, _ownRect, _ownRange);

	if (_ownTerrace[4])
		overlapRange(575, 625, _ownRect, _ownRange);

	_heroRange[0] = -1;
	_heroRange[1] = -1;
	_heroRange[2] = -1;

	for (int i = 0; i < 5; i++)
		_heroTerrace[i] = ABS(_heroRect.bottom - kTerraceGround[i]) < _levelTolerance;

	// the original passes the rect of the boss here
	if (_heroTerrace[0]) {
		overlapRange(_sceneLeft, _sceneRight, _ownRect, _heroRange);
		_heroRange[1] = kTerraceGround[0];
	}

	if (_heroTerrace[1]) {
		overlapRange(_sceneLeft, 400, _heroRect, _heroRange);
		overlapRange(575, 625, _heroRect, _heroRange);
		overlapRange(800, _sceneRight, _heroRect, _heroRange);
		_heroRange[1] = kTerraceGround[1];
	}

	if (_heroTerrace[2]) {
		overlapRange(_sceneLeft, 400, _heroRect, _heroRange);
		overlapRange(500, 700, _heroRect, _heroRange);
		overlapRange(800, _sceneRight, _heroRect, _heroRange);
		_heroRange[1] = kTerraceGround[2];
	}

	if (_heroTerrace[3]) {
		overlapRange(575, 625, _heroRect, _heroRange);
		_heroRange[1] = kTerraceGround[3];
	}

	if (_heroTerrace[4]) {
		overlapRange(575, 625, _heroRect, _heroRange);
		_heroRange[1] = kTerraceGround[4];
	}
}

// CKryvzha_chooseFirePattern (414320)
void CKryvzha::chooseFirePattern() {
	calcTerraces();

	if (_heroTerrace[0]) {
		uint pattern = randomRange(4, 0);

		if (pattern >= 4)
			pattern = 0;

		switch (pattern) {
		case 0:
			spawnFireDir(3);
			spawnFireDir(4);
			break;

		case 1:
			spawnFireDir(0);
			spawnFireDir(7);
			break;

		case 2:
			spawnFireDir(1);
			spawnFireDir(8);
			break;

		default:
			spawnFireDir(2);
			spawnFireDir(5);
			break;
		}

		return;
	}

	if (_heroTerrace[1]) {
		uint pattern = randomRange(3, 0);

		if (pattern > 2)
			pattern = 0;

		if (pattern == 0) {
			spawnFireDir(4);
			spawnFireDir(7);
		} else if (pattern == 1) {
			spawnFireDir(6);
			spawnFireDir(9);
		} else {
			spawnFireDir(0);
			spawnFireDir(1);
			spawnFireDir(2);
			spawnFireDir(3);
		}

		return;
	}

	if (!_heroTerrace[2]) {
		spawnFireDir(0);
		spawnFireDir(9);
		spawnFireDir(7);
		spawnFireDir(5);

		return;
	}

	uint pattern = randomRange(3, 0);

	if (pattern > 2)
		pattern = 0;

	if (_heroPos.x < 420) {
		if (pattern == 0) {
			spawnFireDir(1);
			spawnFireDir(3);
			spawnFireDir(5);
		} else {
			if (pattern == 1) {
				spawnFireDir(2);
				spawnFireDir(8);
			} else {
				spawnFireDir(6);
			}

			spawnFireDir(9);
		}
	}

	if (_heroPos.x >= 420 && _heroPos.x <= 760) {
		if (pattern == 0) {
			spawnFireDir(4);
			spawnFireDir(7);
		} else if (pattern == 1) {
			spawnFireDir(5);
			spawnFireDir(8);
		} else {
			spawnFireDir(6);
			spawnFireDir(9);
		}
	}

	if (_heroPos.x > 760) {
		if (pattern == 0) {
			spawnFireDir(0);
			spawnFireDir(2);
			spawnFireDir(8);
		} else if (pattern == 1) {
			spawnFireDir(1);
			spawnFireDir(5);
			spawnFireDir(6);
		} else {
			spawnFireDir(6);
			spawnFireDir(9);
		}
	}
}

// the movements of the attack flags: 0x10, 0x20 and 0x40 with the bits 1 and 2 (414B40, 414B70)
void CKryvzha::startAttackMoves() {
	for (int i = 0; i < 3; i++) {
		if (_attackFlags & (0x10 << i)) {
			if (_attackFlags & 1)
				playMovement(kAttackMoves[i][0], 0);

			if (_attackFlags & 2)
				playMovement(kAttackMoves[i][1], 0);
		}
	}

	_state = kStateAttack;
}

// CKryvzha_startAttackFacing (414B40)
void CKryvzha::startAttackFacing() {
	_attackFlags = (_facing != 0) + 17;

	startAttackMoves();
}

// CKryvzha_startAttackByKeys (414B70)
void CKryvzha::startAttackByKeys() {
	_attackFlags = 0;

	if (_facing == 0) {
		if (_heroBelow)
			_attackFlags = 65;

		if (_heroAbove)
			_attackFlags = 33;
	} else {
		if (_heroBelow)
			_attackFlags = 66;

		if (_heroAbove)
			_attackFlags = 34;
	}

	if (_attackFlags)
		startAttackMoves();
}

// CKryvzha_startMoveToTarget (416110)
void CKryvzha::startMoveToTarget() {
	if (_facing)
		playMovement(5333, 0);	// MV_KRYVZHA_POSOH_RIGHT
	else
		playMovement(5332, 0);	// MV_KRYVZHA_POSOH_LEFT

	_state = kStateMove;
	_moveWait = _moveWaitMax;
	_telePic._dxAniFlags |= 1;
	_telePic._movement._curPhase = 0;
}

// CKryvzha_pickTarget (415620)
void CKryvzha::pickTarget() {
	const bool heroLeft = _heroPos.x < 600;

	if (_heroRect.bottom > 640) {
		if (_heroPos.x >= 600)
			_target = randCoin() ? _waypoint[6] : _waypoint[7];
		else
			_target = randCoin() ? _waypoint[8] : _waypoint[9];
	}

	if (_heroRect.bottom < 640 && _heroRect.bottom > 460)
		_target = _waypoint[kLedges[heroLeft][MIN((int)randomRange(5, 0), 4)]];

	if (_heroRect.bottom >= 460) {
		startMoveToTarget();

		return;
	}

	_target = _waypoint[kLedges[heroLeft][MIN((int)randomRange(5, 0), 4)]];
	startMoveToTarget();
}

// CKryvzha_vf7 (4159B0)
int CKryvzha::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum != 103) {
		if (msg->_messageNum == 116 && msg->_param == 12021 && _state == kStateFire)
			_fireCount--;

		return 0;
	}

	takeDamage(msg->_auxParam, msg->_invId);

	return 1;
}

// CKryvzha_vf25 (415A00)
int CKryvzha::takeDamage(int damage, int type) {
	WinPoint pos;

	getPosition(&pos);

	if (_state == kStateDead || _state == kStateDeadWait || pos.x < 200)
		return 0;

	_curHitpoints -= damage;

	if (_curHitpoints > 0) {
		if (_state == kStateIdle)
			pickTarget();

		return 1;
	}

	playMovement(getMoveId(_heroPos.x >= _ownPos.x ? 9 : 8, 0), 0);

	_state = kStateDead;
	_deathWait = _deathWaitMax;

	// guard: the original reads the scene without a test
	if (_scene && _scene->getId() == 410)
		postMessage(640, _id);

	return 1;
}

// CKryvzha_vf9 (414BE0)
int CKryvzha::update(int ms) {
	CCharacter::update(ms);
	_telePic.update(ms);

	if (_telePic._movement._curPhase == (int)_telePic._movement._phases.size() - 1)
		_telePic._dxAniFlags &= ~1;

	if (!_scene)
		return 0;

	CGameObject *hero = Scene_getCurrentHero(_scene);

	if (!hero)
		return 0;

	hero->getPosition(&_heroPos);
	getPosition(&_ownPos);
	static_cast<CVisibleObject *>(hero)->getRect(&_heroRect);
	getRect(&_ownRect);

	calcTerraces();

	_sameRow = ABS(_heroPos.y - _ownPos.y) < _sameRowRange;
	_heroAbove = _ownPos.y > _heroPos.y && !_sameRow;
	_heroBelow = _ownPos.y < _heroPos.y && !_sameRow;
	_facingHero = (!_facing && _ownPos.x > _heroPos.x) || (_facing == 1 && _ownPos.x < _heroPos.x);
	_sameTerrace = (_ownTerrace[0] && _heroTerrace[0]) || (_ownTerrace[1] && _heroTerrace[1])
		|| (_ownTerrace[2] && _heroTerrace[2]) || (_ownTerrace[3] && _heroTerrace[3])
		|| (_ownTerrace[4] && _heroTerrace[4]);

	bool onScreen = false;
	bool inLine = false;
	bool diagonal = false;

	if (_ownPos.x > 200 && _ownPos.x < 1000) {
		onScreen = true;
		inLine = _sameRow && _facingHero;
	}

	if ((_heroAbove || _heroBelow) && _facingHero && _ownPos.y != _heroPos.y) {
		const int ratio = (_ownPos.x - _heroPos.x) / (_ownPos.y - _heroPos.y);

		diagonal = (double)ABS((int)(int64)(1.0 - (double)ABS(ratio))) < 0.15;
	}

	switch (_state) {
	case kStateIdle:
		if (onScreen) {
			if (--_attackDelay < 0) {
				if (inLine) {
					startAttackFacing();
					_attackDelay = _attackDelayMax;

					return 0;
				}

				if (diagonal) {
					startAttackByKeys();
					_attackDelay = _attackDelayMax;

					return 0;
				}
			}

			if (--_moveWait >= 0)
				return 0;
		}

		pickTarget();
		break;

	case kStateMove:
		if (!hasMovement()) {
			setPosition(10, 10);
			chooseFirePattern();
			_state = kStateFire;
			_fireWait = _fireWaitMax;
		}

		break;

	case kStateFire:
		if (_fireWait-- < 0 || _fireCount <= 0)
			startPosoh();

		break;

	case kStateStrike:
	case kStateAttackEnd:
	case kStateAttackWait:
		if (!hasMovement())
			_state = kStateIdle;

		break;

	case kStateAttack:
		// guard: the original reads the first description without a test
		if (!_attackDescs.empty()) {
			const int phase = getCurPhaseIndex();
			WinPoint pos;

			getPosition(&pos);

			if (CAttackDescription_attack(_attackDescs[0], _attackFlags, &pos, phase))
				_state = kStateAttackWait;
		}

		break;

	case kStateDead:
		if (!hasMovement()) {
			_state = kStateDeadWait;
			_deathWait = _deathWaitMax;
		}

		break;

	case kStateDeadWait:
		if (_deathWait-- < 0)
			removeFromProject();

		break;

	default:
		_state = kStateIdle;
		break;
	}

	return 0;
}

// ---- CLoc8Kryvzha ----

// CLoc8Kryvzha_ctor (416040)
CLoc8Kryvzha::CLoc8Kryvzha() {
}

// CLoc8Kryvzha_copyCtor (4160E0)
CLoc8Kryvzha::CLoc8Kryvzha(const CLoc8Kryvzha &src) : CKryvzha(src) {
}

const ClassInfo *CLoc8Kryvzha::getRuntimeClass() const {
	return &kLoc8KryvzhaClass;
}

// CLoc8Kryvzha_clone (416060)
CGameObject *CLoc8Kryvzha::clone() {
	return new CLoc8Kryvzha(*this);
}

// CLoc8Kryvzha_vf14 (4165A0)
int CLoc8Kryvzha::postLoad() {
	if (!CKryvzha::postLoad())
		return 0;

	_waitCount = 18;
	_waitMax = 18;

	return 1;
}

// CLoc8Kryvzha_enterWait (416170)
void CLoc8Kryvzha::enterWait() {
	_state = kStateWait;
	_waitCount = _waitMax;
}

// CLoc8Kryvzha_startFly (416190)
void CLoc8Kryvzha::startFly() {
	if (_facing)
		playMovement(5333, 0);	// MV_KRYVZHA_POSOH_RIGHT
	else
		playMovement(5332, 0);	// MV_KRYVZHA_POSOH_LEFT

	_state = kStateStrike;
	startSound(5946, 0);
}

// CLoc8Kryvzha_startMoveToHeroSide (4161E0)
void CLoc8Kryvzha::startMoveToHeroSide() {
	setPosition(_target.x, _target.y);

	CGameObject *hero = Scene_getCurrentHero(getCurrentScene());
	WinPoint pos;

	pos.x = 0;
	pos.y = 0;

	// guard: the original reads the hero without a test
	if (hero)
		hero->getPosition(&pos);

	// both sides play the same movement
	if (pos.x >= _target.x)
		_facing = 1;
	else
		_facing = 0;

	playMovement(5332, 0);	// MV_KRYVZHA_POSOH_LEFT

	_state = kStateStrike;
	_telePic._dxAniFlags |= 1;
	_telePic._movement._curPhase = 0;
}

// CLoc8Kryvzha_chooseCorner (416280)
void CLoc8Kryvzha::chooseCorner() {
	for (int i = 0; i < 4; i++) {
		_corner[i].x = kCorners[i][0];
		_corner[i].y = kCorners[i][1];
	}

	CGameObject *hero = Scene_getCurrentHero(getCurrentScene());
	WinPoint pos;

	pos.x = 0;
	pos.y = 0;

	// guard: the original reads the hero without a test
	if (hero)
		hero->getPosition(&pos);

	if (pos.x <= 600) {
		if (randCoin())
			moveToAndStart(_corner[0].x, _corner[0].y);
		else
			moveToAndStart(_corner[3].x, _corner[3].y);
	} else if (randCoin()) {
		moveToAndStart(_corner[1].x, _corner[1].y);
	} else {
		moveToAndStart(_corner[2].x, _corner[2].y);
	}
}

// CLoc8Kryvzha_moveTo (416550)
void CLoc8Kryvzha::moveTo(int x, int y) {
	_target.x = x;
	_target.y = y;
	startMoveToTarget();
}

// CLoc8Kryvzha_moveToAndStart (416570)
void CLoc8Kryvzha::moveToAndStart(int x, int y) {
	_target.x = x;
	_target.y = y;
	setPosition(x, y);
	startMoveToHeroSide();
}

// CLoc8Kryvzha_vf7 (4165D0)
int CLoc8Kryvzha::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 103)
		return 1;

	if (msg->_messageNum == 122) {
		_state = kStateStrike;

		return 1;
	}

	if (msg->_messageNum != 120)
		return 0;

	if (msg->_param == 0)
		moveTo(10, 10);
	else if (msg->_param == 1)
		chooseCorner();
	else if (msg->_param == 2)
		removeFromProject();

	return 1;
}

// CLoc8Kryvzha_vf9 (416370)
int CLoc8Kryvzha::update(int ms) {
	CCharacter::update(ms);
	_telePic.update(ms);

	if (_telePic._movement._curPhase == (int)_telePic._movement._phases.size() - 1)
		_telePic._dxAniFlags &= ~1;

	if (!_scene)
		return 0;

	switch (_state) {
	case kStateWait:
		if (_waitCount-- == 0) {
			Command *cmd = new Command();

			cmd->_cmd = 17;
			cmd->_messageNum = 121;
			cmd->_excFlags |= 2;
			cmd->postMessage();
		}

		break;

	case kStateMove:
		if (!hasMovement()) {
			setPosition(_target.x, _target.y);
			_state = kStateIdle;
			enterWait();
		}

		break;

	case kStateFire:
		startMoveToHeroSide();
		break;

	case kStateStrike:
		if (!hasMovement()) {
			if (_facing)
				playMovement(5333, 0);	// MV_KRYVZHA_POSOH_RIGHT
			else
				playMovement(5332, 0);	// MV_KRYVZHA_POSOH_LEFT

			enterWait();
		}

		break;

	default:
		_state = kStateIdle;
		break;
	}

	return 0;
}

// ---- CLoc9Kryvzha ----

// CLoc9Kryvzha_ctor (4166E0)
CLoc9Kryvzha::CLoc9Kryvzha() {
}

// CLoc9Kryvzha_copyCtor (416780)
CLoc9Kryvzha::CLoc9Kryvzha(const CLoc9Kryvzha &src) : CLoc8Kryvzha(src) {
	_teleportPoint = src._teleportPoint;
}

const ClassInfo *CLoc9Kryvzha::getRuntimeClass() const {
	return &kLoc9KryvzhaClass;
}

// CLoc9Kryvzha_clone (416700)
CGameObject *CLoc9Kryvzha::clone() {
	return new CLoc9Kryvzha(*this);
}

// CLoc9Kryvzha_vf5 (4167D0)
int CLoc9Kryvzha::serialize(GameVar *node, int save, int flag) {
	CKryvzha::serialize(node, save, flag);

	if (flag)
		Serializable_point(node, save, "m_ptTeleportPoint", _teleportPoint);

	return 0;
}

// CLoc9Kryvzha_vf14 (4168A0)
int CLoc9Kryvzha::postLoad() {
	if (!CLoc8Kryvzha::postLoad())
		return 0;

	_phase = 0;

	return 1;
}

// CLoc9Kryvzha_vf9 (4168C0)
int CLoc9Kryvzha::update(int ms) {
	CCharacter::update(ms);
	_telePic.update(ms);

	if (_telePic._movement._curPhase == (int)_telePic._movement._phases.size() - 1)
		_telePic._dxAniFlags &= ~1;

	if (_timer > 0) {
		_timer -= ms;

		return 0;
	}

	switch (_phase) {
	case 0:
		moveToAndStart(_teleportPoint.x, _teleportPoint.y);
		_phase = 1;
		break;

	case 1:
		if (!hasMovement()) {
			startFly();
			_timer = 2000;
			_phase = 2;
		}

		break;

	case 2:
		if (!hasMovement()) {
			moveTo(-10, -10);
			_phase = 3;
		}

		if (!hasMovement())
			removeFromProject();

		break;

	case 3:
		if (!hasMovement())
			removeFromProject();

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
