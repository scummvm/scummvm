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
#include "ngi/aw/vladimir/framework.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeKnyaz() {
	return new CHeroKnyazVladimir();
}

const ClassInfo kHeroKnyazVladimirClass = {
	"CHeroKnyazVladimir", 2224, 0x402fd0, &makeKnyaz, "CHero"
};

// a command of the hero to the scene: kind 17 with the message number
static Command *makeCommand(int messageNum) {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = messageNum;
	cmd->_excFlags |= 2;

	return cmd;
}

// CHeroKnyazVladimir_ctor (403070)
CHeroKnyazVladimir::CHeroKnyazVladimir() : _healthBar(nullptr) {
	_healthBar = static_cast<CAnimatedObject *>(createObject("CCounter"));
}

CHeroKnyazVladimir::~CHeroKnyazVladimir() {
	for (uint i = 0; i < _bonuses.size(); i++)
		delete _bonuses[i];

	for (uint i = 0; i < _attacks.size(); i++)
		delete _attacks[i];

	for (uint i = 0; i < _helperData.size(); i++)
		delete _helperData[i];

	for (uint i = 0; i < _secondaryMoveIds.size(); i++)
		delete _secondaryMoveIds[i];

	delete _healthBar;
}

const ClassInfo *CHeroKnyazVladimir::getRuntimeClass() const {
	return &kHeroKnyazVladimirClass;
}

// the attack description of the current attack index; guard: null when it is out of the array
CSerializable *CHeroKnyazVladimir::getAttack() const {
	if (_curAttackIndex < 0 || _curAttackIndex >= (int)_attacks.size())
		return nullptr;

	return _attacks[_curAttackIndex];
}

// the helper data of the current attack index, guard: zero data when the index is out of the array
const CHKVHelperData *CHeroKnyazVladimir::getHelper() const {
	static const CHKVHelperData none;

	if (_curAttackIndex < 0 || _curAttackIndex >= (int)_helperData.size())
		return &none;

	return static_cast<const CHKVHelperData *>(_helperData[_curAttackIndex]);
}

// the ids of an INTARRAY member, one child per id with the attribute nId
static void loadIntArray(GameVar *node, const char *member, Common::Array<int> &ids) {
	GameVar *array = Serializable_findMember(node, member);

	if (!array)
		return;

	for (GameVar *child = array->_subVars; child; child = child->_nextVarObj)
		ids.push_back(Serializable_getInt(child, "m_nId"));
}

// CHeroKnyazVladimir_vf5 (403420)
int CHeroKnyazVladimir::serialize(GameVar *node, int save, int flag) {
	CHero::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aSecondaryMoveIds", _secondaryMoveIds, flag);
		else
			Serializable_loadArray(node, "m_aSecondaryMoveIds", _secondaryMoveIds, flag);
	}

	Serializable_int(node, save, "m_dwJumpFlags", _jumpFlags);
	Serializable_int(node, save, "m_nIdSndJumpStart", _idSndJumpStart);
	Serializable_int(node, save, "m_nCurNumLives", _curNumLives);
	Serializable_int(node, save, "m_nMaxNumLives", _maxNumLives);
	Serializable_int(node, save, "m_nCurAttackIndex", _curAttackIndex);

	if (flag) {
		if (save) {
			Serializable_saveArray(node, "m_aBonuses", _bonuses, flag);
			Serializable_saveArray(node, "m_aAttacks", _attacks, flag);
			Serializable_saveArray(node, "m_aHelperData", _helperData, flag);

			// guard: the counter is made by the constructor
			if (_healthBar)
				Serializable_saveMember(node, "m_HealthBar", _healthBar, flag, "CCounter");

			Serializable_saveMember(node, "m_LivesPic", &_livesPic, flag, "CAwPicture");
			Serializable_saveMember(node, "m_Immortal", &_immortal, flag, "CAnimatedObject");
		} else {
			Serializable_loadArray(node, "m_aBonuses", _bonuses, flag);
			Serializable_loadArray(node, "m_aAttacks", _attacks, flag);
			Serializable_loadArray(node, "m_aHelperData", _helperData, flag);

			if (_healthBar)
				Serializable_loadMember(node, "m_HealthBar", _healthBar, flag);

			Serializable_loadMember(node, "m_LivesPic", &_livesPic, flag);
			Serializable_loadMember(node, "m_Immortal", &_immortal, flag);
		}
	}

	Serializable_int(node, save, "m_nIdLevelRestart", _idLevelRestart);
	Serializable_float(node, save, "m_fJumpVelX", _jumpVelX);
	Serializable_float(node, save, "m_fJumpVelY", _jumpVelY);
	Serializable_float(node, save, "m_fExtraJumpVelX", _extraJumpVelX);
	Serializable_float(node, save, "m_fExtraJumpVelY", _extraJumpVelY);
	Serializable_float(node, save, "m_fExtraJumpToGoForceRat", _extraJumpToGoForceRat);

	if (save)
		Serializable_saveIntArray(node, "m_aIdLooseSnds", _idLooseSnds);
	else
		loadIntArray(node, "m_aIdLooseSnds", _idLooseSnds);

	return 0;
}

// CHeroKnyazVladimir_vf14 (404140)
int CHeroKnyazVladimir::postLoad() {
	// guard: the counter is made by the constructor
	if (_healthBar)
		_healthBar->postLoad();

	_immortal.postLoad();
	_keepInvincible = 1;

	return CHero::postLoad();
}

// CHeroKnyazVladimir_vf34 (404180)
int CHeroKnyazVladimir::copyState(CHeroBase *src) {
	CHero::copyState(src);

	if (isKindOf(src, getRuntimeClass()->name)) {
		CHeroKnyazVladimir *other = static_cast<CHeroKnyazVladimir *>(src);

		_jumpFlags = other->_jumpFlags;
		_idSndJumpStart = other->_idSndJumpStart;
		_curNumLives = other->_curNumLives;
		_maxNumLives = other->_maxNumLives;
	}

	return _maxNumLives;
}

// CHeroKnyazVladimir_vf35 (4041E0)
int CHeroKnyazVladimir::pickUp(CAwInvItem *item) {
	if (!isKindOf(item, "CAwInvBonus") || !canTakeBonus(item))
		return 0;

	if (CAwInvBonus_isExpired(item)) {
		applyBonus(item);
		return 1;
	}

	for (uint i = 0; i < _bonuses.size(); i++) {
		CAwInvItem *held = static_cast<CAwInvItem *>(_bonuses[i]);

		if (held->getId() == item->getId()) {
			startSound(5880, 0);
			CAwInvBonus_addDelay(held, item);

			return 1;
		}
	}

	// guard: the copy is null while CAwInvBonus is a stand-in
	CAwInvItem *copy = CAwInvBonus_copy(item);

	if (copy)
		_bonuses.push_back(copy);

	applyBonus(item);

	return 1;
}

// CHeroKnyazVladimir_vf47 (404450)
int CHeroKnyazVladimir::isInputBlocked(int command) {
	return (_heroFlags & 0x30000200) != 0;
}

// CHeroKnyazVladimir_vf39 (404470)
int CHeroKnyazVladimir::onKeyDown(int command) {
	CHero::onKeyDown(command);

	switch (command) {
	case 3:
		startAttack();
		break;
	case 4:
		if (!_jumpFlags)
			jump();

		break;
	case 33:
		_curHitpoints += 100;
		break;
	case 46:
		_curAttackIndex = _curAttackIndex == 0;
		break;
	default:
		break;
	}

	return command;
}

// CHeroKnyazVladimir_vf25 (404540)
int CHeroKnyazVladimir::takeDamage(int damage, int source) {
	if (_heroFlags & 0x8200) {
		_immortal.setActive(1);

		return 0;
	}

	_curHitpoints -= damage;

	if (_curHitpoints > 0) {
		// guard: the original takes the remainder of a division by the count
		if (!_idLooseSnds.empty())
			startSound(_idLooseSnds[g_ngi->_rnd.getRandomNumber(0x7FFF) % _idLooseSnds.size()], 0);

		return 1;
	}

	resetToStatics();
	_heroFlags = (_heroFlags & 0xEFFFFFE7) | 0x200;
	_jumpFlags = 0;
	odeBodySetLinearVel(_body, 0.0, odeBodyGetLinearVel(_body)[1], 0.0);
	_curState._force.x = 0.0;
	_curState._vel.x = 0.0;
	playMovement(getMoveId((_heroFlags & 1) ? 8 : 9, 0), 0);

	return 1;
}

// CHeroKnyazVladimir_applyBonus (404660)
void CHeroKnyazVladimir::applyBonus(CAwInvItem *bonus) {
	startSound(5880, 0);

	const uint id = bonus->getId();

	if (id <= 633) {
		if (id == 633) {
			_heroFlags |= 0x2000000;
			return;
		}

		switch (id - 461) {
		case 0:
			_curHitpoints = (int)((double)_maxHitpoints * (double)0.3f + (double)_curHitpoints);
			break;
		case 1:
			startSound(5879, 1);
			_heroFlags |= 0x8000;
			break;
		case 2:
			_curNumLives++;
			break;
		case 4:
			_heroFlags |= 0x200000;
			break;
		case 5:
			_heroFlags |= 0x100000;
			break;
		case 6:
			_heroFlags |= 0x400000;
			break;
		default:
			break;
		}

		return;
	}

	if (id > 12001) {
		if (id == 12002)
			_curHitpoints = (int)((double)_maxHitpoints * 0.5 + (double)_curHitpoints);
		else if (id >= 12013 && id <= 12015)
			_curAttackIndex = 1;

		return;
	}

	switch (id) {
	case 12001:
		_heroFlags |= 0x1000000;
		break;
	case 6016:
		_curAttackIndex = 1;
		break;
	case 6666: {
		Command *cmd = makeCommand(100);

		cmd->_parentId = 6060;
		cmd->postMessage();
		break;
	}
	case 12000:
		_heroFlags |= 0x800000;
		break;
	default:
		break;
	}
}

// CHeroKnyazVladimir_isBonusApplicable (4048D0)
bool CHeroKnyazVladimir::isBonusApplicable(CAwInvItem *bonus) {
	const uint id = bonus->getId();

	if (id >= 0x1D1) {
		if (id <= 0x1D3)
			return isKindOf(getAttack(), "CRangedAttackDescription");

		if (id == 12000 && isKindOf(getAttack(), "CRangedAttackDescription"))
			return false;
	}

	return true;
}

// CHeroKnyazVladimir_canTakeBonus (404940)
int CHeroKnyazVladimir::canTakeBonus(CAwInvItem *bonus) {
	return 1;
}

// CHeroKnyazVladimir_removeBonus (404950)
void CHeroKnyazVladimir::removeBonus(CAwInvItem *bonus) {
	startSound(5881, 0);

	const uint id = bonus->getId();

	if (id <= 633) {
		if (id == 633) {
			_heroFlags &= ~0x2000000;
			return;
		}

		switch (id - 462) {
		case 0:
			sound_stopById(5879);
			_heroFlags &= ~0x8000;
			break;
		case 3:
			_heroFlags &= ~0x200000;
			break;
		case 4:
			// the original continues with the bit of the high jump of 12001
			_heroFlags &= ~0x100000;
			_heroFlags &= ~0x1000000;
			break;
		case 5:
			_heroFlags &= ~0x400000;
			break;
		default:
			break;
		}

		return;
	}

	if (id > 12001) {
		if (id >= 12013 && id <= 12015)
			_curAttackIndex = 0;

		return;
	}

	switch (id) {
	case 12001:
		_heroFlags &= ~0x1000000;
		break;
	case 6016:
		_curAttackIndex = 0;
		break;
	case 12000:
		_heroFlags &= ~0x800000;
		break;
	default:
		break;
	}
}

// the loop at the end of CHeroKnyazVladimir_vf9 (404A70)
void CHeroKnyazVladimir::updateBonuses(int ms) {
	for (int i = 0; i < (int)_bonuses.size(); i++) {
		CAwInvItem *bonus = static_cast<CAwInvItem *>(_bonuses[i]);

		if (!isBonusApplicable(bonus))
			continue;

		CAwInvBonus_decDelay(bonus, ms);

		if (CAwInvBonus_isExpired(bonus)) {
			_bonuses.remove_at(i);
			i--;

			removeBonus(bonus);
			delete bonus;
		}
	}
}

// CHeroKnyazVladimir_vf9 (404A70)
int CHeroKnyazVladimir::update(int ms) {
	if (_heroFlags & 0x8000)
		_immortal.update(ms);

	if (_heroFlags & 0x200) {
		CCharacter::update(ms);

		if (hasMovement())
			return 0;

		// guard: the original reads the scene without a test
		CVladimirScene *scene = static_cast<CVladimirScene *>(getCurrentSceneEntry());

		if (--_curNumLives < 0) {
			if (!_looseDialogOpen) {
				if (scene)
					scene->openLooseDialog();

				_looseDialogOpen = 1;
			} else {
				Command *cmd = makeCommand(200);

				cmd->_auxParam = 1;

				if (scene)
					cmd->_parentId = scene->getId() & 0xFFFF;

				cmd->sendMessage();
				_curNumLives = _maxNumLives;
				_looseDialogOpen = 0;
			}
		} else {
			removeFromProject();

			const int lives = _curNumLives;

			if (scene)
				scene->respawnHero();

			_curNumLives = lives;
		}

		return 0;
	}

	if (_heroFlags & 0x10000000) {
		if (hasMovement()) {
			if (!(_heroFlags & 0x40000000)) {
				CSerializable *attack = getAttack();
				WinPoint pos;

				getPosition(&pos);

				if (attack && CAttackDescription_attack(attack, getAttackRole(), &pos, getCurPhaseIndex())) {
					if (!(_heroFlags & 0x800000))
						_heroFlags |= 0x40000000;
				}
			}
		} else {
			_heroFlags &= ~0x10000000;

			if (fabs(odeBodyGetLinearVel(_body)[1]) > 1.2) {
				_heroFlags &= ~0x10;
				jumpWhileMoving();
			}

			pollKeys();
		}
	} else if (!(_heroFlags & 0x10) || (_heroFlags & 0x400)) {
		_jumpFlags = 0;

		if ((_heroFlags & 0x20000000) && !hasMovement()) {
			_heroFlags &= ~0x20000000;
			pollKeys();
		}
	} else if (_jumpFlags == 0 && odeBodyGetLinearVel(_body)[1] > 1.2) {
		_jumpFlags = 2;
	} else {
		bool handled = false;

		if (_jumpFlags == 1) {
			const CHKVHelperData *helper = getHelper();

			if (!hasMovement() || getCurPhaseIndex() >= helper->_startJumpPhase) {
				if (fabs(odeBodyGetLinearVel(_body)[1]) <= 1.2) {
					const WinPoint offset = (_heroFlags & 1) ? helper->_startJumpOffsLeft : helper->_startJumpOffsRight;
					WinPoint pos;

					getPosition(&pos);
					moveBodyTo(pos.x + offset.x, pos.y + offset.y);
					_offX -= offset.x;
					_offY -= offset.y;
					jump();
				} else {
					resetToStatics();
					_heroFlags &= ~0x10;
					jumpWhileMoving();
				}

				handled = true;
			}
		}

		if (!handled && _jumpFlags == 4 && !hasMovement()) {
			_jumpFlags = 0;
			_heroFlags = (_heroFlags & 0xFFFFFFE3) | 4;
			pollKeys();
		}
	}

	updateBonuses(ms);

	return CHero::update(ms);
}

// CHeroKnyazVladimir_vf29 (404F30)
int CHeroKnyazVladimir::onRemove() {
	if (!(_heroFlags & 0x200) && getCurrentSceneEntry()) {
		if (this == Scene_getCurrentHero(getCurrentScene())) {
			Command *cmd = makeCommand(132);

			cmd->_param = _id;
			cmd->postMessage();
		}
	}

	return 1;
}

// CHeroKnyazVladimir_drawHud (404FF0)
void CHeroKnyazVladimir::drawHud(void *screen) {
	drawHealthBar(screen);
	drawLives(screen);

	int x = 0;

	for (uint i = 0; i < _bonuses.size(); i++) {
		CAwInvBonus_draw(static_cast<CAwInvItem *>(_bonuses[i]), screen, x, 0);
		x += 50;
	}
}

// CHeroKnyazVladimir_vf16 (405040)
int CHeroKnyazVladimir::draw(void *screen, const WinPoint *offset) {
	CCharacter::draw(screen, offset);

	if (_heroFlags & 0x8000) {
		WinPoint pos;

		getPosition(&pos);

		WinPoint at;

		at.x = offset->x + pos.x;
		at.y = offset->y + pos.y;

		return _immortal.draw(screen, &at);
	}

	return _heroFlags;
}

// CHeroKnyazVladimir_vf10 (4050B0)
int CHeroKnyazVladimir::debugDraw(void *screen, WinPoint *offset) {
	if (_heroFlags & 0x10000000) {
		CSerializable *attack = getAttack();

		if (attack)
			CAttackDescription_debugDraw(attack, screen, offset);
	}

	return CHero::debugDraw(screen, offset);
}

// CHeroKnyazVladimir_getAttackRole (4050F0)
int CHeroKnyazVladimir::getAttackRole() {
	int role = 0x12 - ((_heroFlags & 1) ? 1 : 0);

	if (_heroFlags & 0x200000)
		role |= 0x60;

	if (_heroFlags & 0x100000)
		role |= 0x100;

	if (_heroFlags & 0x400000)
		role |= 0x200;

	if (_heroFlags & 0x800000)
		role |= 0x3000;

	return role;
}

// CHeroKnyazVladimir_jump (405130)
void CHeroKnyazVladimir::jump() {
	if (!(_heroFlags & 4) || (_heroFlags & 0x20000000))
		return;

	const int phase = _jumpFlags;

	if (phase == 0) {
		resetToStatics();
		stop();

		if (_heroFlags & 1)
			playMovement(getMoveId(24, 0), 0);
		else if (_heroFlags & 2)
			playMovement(getMoveId(29, 0), 0);

		_jumpFlags = 1;
		_heroFlags |= 0x10;
		startSound(_idSndJumpStart, 0);

		return;
	}

	_flags &= ~0x100;
	_heroFlags = (_heroFlags & 0xFFFBAF1F) | 0x10;

	float vx = _jumpVelX == 0.0f ? (float)_jumpVel : _jumpVelX;
	float vy = _jumpVelY == 0.0f ? (float)_jumpVel : _jumpVelY;
	const float goForce = (float)_goForce;
	float force = (float)((double)goForce * (double)_jumpToGoForce);

	if (_heroFlags & 0x1000000) {
		vx = _extraJumpVelX == 0.0f ? vx + vx : _extraJumpVelX;
		force = _extraJumpToGoForceRat == 0.0f ? force + force : (float)((double)goForce * (double)_extraJumpToGoForceRat);
	}

	if (_heroFlags & 0x2000000)
		vy = _extraJumpVelY == 0.0f ? vy + vy : _extraJumpVelY;

	if (phase == 1)
		odeBodySetLinearVel(_body, -(double)vx, -(double)vy, 0.0);

	_jumpFlags = 2;

	if (_heroFlags & 1) {
		if (_heroFlags & 8) {
			setForceX(-(double)force);
			odeBodySetLinearVel(_body, -(double)vx, -(double)vy, 0.0);
			startAirMove(1);
		}
	} else if ((_heroFlags & 2) && (_heroFlags & 8)) {
		setForceX((double)force);
		odeBodySetLinearVel(_body, (double)vx, -(double)vy, 0.0);
		startAirMove(2);
	}

	if (!(_heroFlags & 8)) {
		odeBodySetLinearVel(_body, 0.0, -(double)vy, 0.0);
		setForceX(0.0);
	}
}

// CHeroKnyazVladimir_startAttack (405560)
void CHeroKnyazVladimir::startAttack() {
	if ((_heroFlags & 0x10000000) || _jumpFlags == 1 || _jumpFlags == 4)
		return;

	resetToStatics();

	if (!(_heroFlags & 0x10)) {
		stop();
		_heroFlags &= 0xDFFFFFF7;
	}

	_heroFlags = (_heroFlags & 0xAFFFFFFF) | 0x10000000;

	// guard: the original reads the attack without a test
	CSerializable *attack = getAttack();

	if (attack)
		playMovement(CAttackDescription_getMoveId(attack, getAttackRole()), 0);

	Command *cmd = makeCommand(119);

	cmd->_param = _curAttackIndex;
	cmd->postMessage();
}

// CHeroKnyazVladimir_vf50 (405680)
int CHeroKnyazVladimir::startAirMove(int direction) {
	if ((_heroFlags & 0x10000000) || _jumpFlags != 2)
		return direction;

	const CHKVHelperData *helper = getHelper();

	if (direction == 1) {
		if (!hasMovement() || _curMoveId != getMoveId(24, 0)) {
			playMovement(getMoveId(25, 0), 0);
			_offX = helper->_startJumpOffs2Left.x;
			_offY = helper->_startJumpOffs2Left.y;
		}
	} else if (direction == 2) {
		if (!hasMovement() || _curMoveId != getMoveId(29, 0)) {
			playMovement(getMoveId(30, 0), 0);
			_offX = helper->_startJumpOffs2Right.x;
			_offY = helper->_startJumpOffs2Right.y;
		}
	}

	return direction;
}

// CHeroKnyazVladimir_pollKeys (405780)
void CHeroKnyazVladimir::pollKeys() {
	if (hero_isCommandDown(1))
		startMove(9);
	else if (hero_isCommandDown(2))
		startMove(10);

	if (hero_isCommandDown(3))
		startAttack();
	else if (hero_isCommandDown(4))
		jump();
}

// CHeroKnyazVladimir_vf40 (4057F0)
int CHeroKnyazVladimir::stopMoving() {
	if ((_heroFlags & 0x10) && fabs(odeBodyGetLinearVel(_body)[1]) > 1.2)
		return 0;

	stop();

	const int flags = _heroFlags;

	if (flags & 0x10000000) {
		_jumpFlags = 0;
		_heroFlags = (flags & 0xFFFFFFE3) | 4;

		return 0;
	}

	if (_jumpFlags != 2)
		return 0;

	const int x = _offX;
	const int y = _offY;

	_jumpFlags = 4;

	if (flags & 1)
		playMovement(getMoveId(26, 0), 0);
	else if (flags & 2)
		playMovement(getMoveId(31, 0), 0);

	_offX = x;
	_offY = y;

	return 0;
}

// CHeroKnyazVladimir_getBonusValue (4058B0)
int CHeroKnyazVladimir::getBonusValue(int id) {
	for (uint i = 0; i < _bonuses.size(); i++) {
		CAwInvItem *bonus = static_cast<CAwInvItem *>(_bonuses[i]);

		if (bonus->getId() == id)
			return CAwInvBonus_getCharges(bonus);
	}

	return 0;
}

// CHeroKnyazVladimir_vf51 (405900)
int CHeroKnyazVladimir::jumpWhileMoving() {
	const int flags = _heroFlags;

	if (!(flags & 0x10)) {
		_heroFlags = flags | 0x10;
		_jumpFlags = 2;
		resetToStatics();
		startAirMove(_heroFlags & 3);
		jump();
	}

	return flags;
}

// CHeroKnyazVladimir_vf45 (405950)
int CHeroKnyazVladimir::enterMove(int direction) {
	if (direction == 9) {
		if (_heroFlags & 2) {
			startTurn(11, 3, 1);
			return 0;
		}

		startWalk(12, 1, -_goForce, 9);

		return 0;
	}

	if (_heroFlags & 1) {
		startTurn(10, 4, 2);
		return 0;
	}

	startWalk(13, 2, _goForce, direction);

	return 0;
}

// CHeroKnyazVladimir_startTurn (4059C0)
void CHeroKnyazVladimir::startTurn(int statics, int movement, int flags) {
	resetToStatics();
	stop();
	setStatics(getMoveId(statics, 0));
	playMovement(getMoveId(movement, 0), 0);
	_heroFlags = (_heroFlags & ~3) | flags | 0x20000000;
}

// CHeroKnyazVladimir_startWalk (405A20)
void CHeroKnyazVladimir::startWalk(int statics, int movement, int force, int flags) {
	setStatics(getMoveId(statics, 0));
	setForceX((double)force);
	startMovement(getMoveId(movement, 0));
	_heroFlags = flags | (_heroFlags & 0xDFFFFFFC);
}

// CHeroKnyazVladimir_vf30 (405AF0)
int CHeroKnyazVladimir::getMoveId(int role, int reverse) {
	if (!_curAttackIndex)
		return CCharacter::getMoveId(role, reverse);

	for (uint i = 0; i < _secondaryMoveIds.size(); i++) {
		const CMovementId *entry = static_cast<const CMovementId *>(_secondaryMoveIds[i]);

		if (reverse != 1) {
			if (entry->_idName == role)
				return entry->_id;
		} else if (entry->_id == role) {
			return entry->_idName;
		}
	}

	return 0;
}

// CHeroKnyazVladimir_vf17 (405B90): the shield only for the hero of the level
int CHeroKnyazVladimir::load() {
	if (!CCharacter::load())
		return 0;

	// guard: the counter is made by the constructor
	if (_healthBar)
		_healthBar->load();

	_livesPic.load();

	// guard: the original reads the hero id from any current scene, also the common one
	CSerializable *scene = getCurrentSceneEntry();

	if (isKindOf(scene, "CVladimirScene") && static_cast<CVladimirScene *>(scene)->_idHero == getId())
		_immortal.load();

	for (uint i = 0; i < _bonuses.size(); i++)
		static_cast<CAwInvItem *>(_bonuses[i])->loadImages();

	return 1;
}

// CHeroKnyazVladimir_vf18 (405C20)
int CHeroKnyazVladimir::unload() {
	CCharacter::unload();

	// guard: the counter is made by the constructor
	if (_healthBar)
		_healthBar->unload();

	_livesPic.unload();
	_immortal.unload();

	for (uint i = 0; i < _bonuses.size(); i++)
		CAwInvBonus_unload(static_cast<CAwInvItem *>(_bonuses[i]));

	return 0;
}

// CHeroKnyazVladimir_drawHealthBar (405C80)
void CHeroKnyazVladimir::drawHealthBar(void *screen) {
	float fraction = (float)((double)_curHitpoints / (double)_maxHitpoints);
	int x = 0;

	// guard: the counter is made by the constructor
	if (!_healthBar)
		return;

	while (fraction > 0.0) {
		const float progress = fraction < 1.0 ? (float)(1.0 - fraction) : 0.0f;
		WinPoint at;

		CCounter_setProgress(_healthBar, progress);

		at.x = x;
		at.y = 0;
		_healthBar->draw(screen, &at);

		x += 50;
		fraction = (float)((double)fraction - 1.0);
	}
}

// CHeroKnyazVladimir_drawLives (405D30)
void CHeroKnyazVladimir::drawLives(void *screen) {
	WinPoint at;

	at.x = 15;
	at.y = 0;

	for (int i = 0; i < _curNumLives; i++) {
		_livesPic.draw(screen, &at);
		at.x += 10;
	}
}

// CHeroKnyazVladimir_vf32 (405D90)
int CHeroKnyazVladimir::resetState() {
	CHero::resetState();

	_jumpFlags = 0;
	_curAttackIndex = 0;

	for (uint i = 0; i < _bonuses.size(); i++)
		delete _bonuses[i];

	_bonuses.clear();
	_curNumLives = _maxNumLives;

	return _maxNumLives;
}

// CHeroKnyazVladimir_vf37 (405E20)
int CHeroKnyazVladimir::setInvincible(int on) {
	if (on) {
		_heroFlags |= 0x8000;

		return _heroFlags;
	}

	for (uint i = 0; i < _bonuses.size(); i++) {
		if (static_cast<CAwInvItem *>(_bonuses[i])->getId() == 462 && _keepInvincible) {
			_keepInvincible = 0;

			return 0;
		}
	}

	_keepInvincible = 0;
	_heroFlags &= ~0x8000;

	return _heroFlags;
}

// nullsub_1 (405E10)
int CHeroKnyazVladimir::stopAndMove(int direction) {
	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
