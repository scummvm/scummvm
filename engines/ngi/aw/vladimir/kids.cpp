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

#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/attacks.h"
#include "ngi/aw/vladimir/kids.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeLoc1Enemy() {
	return new CLoc1Enemy();
}

// the class record (CreateObject 4076A0)
const ClassInfo kLoc1EnemyClass = {
	"CLoc1Enemy", 1856, 0x4076a0, &makeLoc1Enemy, "CShooterEnemy"
};

// rand_unit (40CB80): rand() of the original is the engine generator
static double randUnit() {
	return (double)g_ngi->_rnd.getRandomNumber(32767) * 0.00003051850947599719;
}

// rand_coin (40CBA0)
static bool randCoin() {
	return randUnit() < 0.5;
}

// CLoc1Enemy_calcPatrolRange (407340): the ledges of the levels, platform and range have the x of
// the left end at 0 and of the right end at 2
static void calcPatrolRange(int left, int top, int right, int bottom, int *platform, int *range) {
	const int center = (right + left) / 2;
	const int half = (right - left) / 2;
	CVladimirScene *scene = static_cast<CVladimirScene *>(getCurrentSceneEntry());
	const int sceneLeft = scene->_topLeftX;
	const int sceneRight = sceneLeft + 800;

	platform[0] = sceneLeft;
	platform[2] = sceneRight;

	if (scene->getId() == 401) {
		if (ABS(bottom - 780) >= 10) {
			if (ABS(bottom - 600) < 10) {
				if (center < 550) {
					platform[0] = sceneLeft;
					platform[2] = 550;
					goto done;
				}

				if (center > 650) {
					platform[0] = 650;
					platform[2] = sceneRight;
					goto done;
				}
			}

			if (ABS(bottom - 440) < 10) {
				if (center < 550) {
					platform[0] = sceneLeft;
					platform[2] = 550;
					goto done;
				}

				if (center > 650) {
					platform[0] = 650;
					platform[2] = sceneRight;
					goto done;
				}
			}

			if (ABS(bottom - 692) < 10) {
				if (center < 540 && center > 490) {
					platform[0] = 540;
					platform[2] = 490;
					goto done;
				}

				if (center < 675 && center > 625) {
					platform[0] = 625;
					platform[2] = 675;
					goto done;
				}
			}

			if (ABS(bottom - 510) < 10) {
				if (center < 450 && center > 400) {
					platform[0] = 400;
					platform[2] = 450;
					goto done;
				}

				if (center < 785 && center > 735) {
					platform[0] = 735;
					platform[2] = 785;
					goto done;
				}
			}
		}

		platform[0] = sceneLeft;
		platform[2] = sceneRight;
	} else if (ABS(bottom - 780) >= 10) {
		if (ABS(bottom - 600) < 10) {
			if (center < 550) {
				platform[0] = sceneLeft;
				platform[2] = 550;
				goto done;
			}

			if (center > 650) {
				platform[0] = 650;
				platform[2] = sceneRight;
				goto done;
			}
		}

		if (ABS(bottom - 435) < 10) {
			if (center < 500) {
				platform[0] = sceneLeft;
				platform[2] = 500;
				goto done;
			}

			if (center > 700) {
				platform[0] = 700;
				platform[2] = sceneRight;
				goto done;
			}
		}

		if (ABS(bottom - 680) >= 10 || center >= 550 || center <= 500) {
			if (ABS(bottom - 510) < 10) {
				if (center < 500 && center > 450) {
					platform[0] = 450;
					platform[2] = 500;
					goto done;
				}

				if (center < 755 && center > 705) {
					platform[0] = 705;
					platform[2] = 755;
					goto done;
				}
			}

			platform[0] = sceneLeft;
			platform[2] = sceneRight;
			goto done;
		}

		platform[0] = 550;
		platform[2] = 500;
	}

done:
	range[0] = platform[0] + half + 20;
	range[2] = platform[2] - half - 20;
}

const ClassInfo *CLoc1Enemy::getRuntimeClass() const {
	return &kLoc1EnemyClass;
}

// CLoc1Enemy_ctor (407740)
CLoc1Enemy::CLoc1Enemy() {
	memset(_debugText, 0, sizeof(_debugText));
}

// CLoc1Enemy_ctorCopy (4078A0)
CLoc1Enemy::CLoc1Enemy(const CLoc1Enemy &src) : CShooterEnemy(src) {
	memset(_debugText, 0, sizeof(_debugText));

	_forcePatrolMax = src._forcePatrolMax;
	_forceGetoutMax = src._forceGetoutMax;
	_gotoHeroWaitMax = src._gotoHeroWaitMax;
	_arrowAttackDelayMax = src._arrowAttackDelayMax;
	_curHitpoints = _maxHitpoints;

	for (uint i = 0; i < src._attackDescIds.size(); i++)
		_attackDescIds.push_back(src._attackDescIds[i]);

	_direction = 0;
	_state = kBirth;
	_isMegaGiar = src._isMegaGiar;

	for (uint i = 0; i < src._aniIds.size(); i++)
		_aniIds.push_back(src._aniIds[i]);

	_aniIndex = src._aniIndex;
	_movePos = src._movePos;
}

// CLoc1Enemy_vf6 (407820)
CGameObject *CLoc1Enemy::clone() {
	return new CLoc1Enemy(*this);
}

// CLoc1Enemy_vf5 (407C50)
int CLoc1Enemy::serialize(GameVar *node, int save, int flag) {
	CCharacter::serialize(node, save, flag);

	Serializable_int(node, save, "m_nForceGetoutMax", _forceGetoutMax);
	Serializable_int(node, save, "m_nForcePatrolMax", _forcePatrolMax);
	Serializable_int(node, save, "m_nGotoHeroWaitMax", _gotoHeroWaitMax);
	Serializable_int(node, save, "m_nMaxHitpoints", _maxHitpoints);
	Serializable_int(node, save, "m_nArrowAttackDelayMax", _arrowAttackDelayMax);
	Serializable_int(node, save, "m_bIsMegaGiar", _isMegaGiar);

	if (save) {
		Serializable_setFloat(node, "m_fError", (double)(float)_error);
		Serializable_saveIntArray(node, "m_aAttackDescIds", _attackDescIds);
	} else {
		_error = (int)(int64)Serializable_getFloat(node, "m_fError");

		GameVar *ids = Serializable_findMember(node, "m_aAttackDescIds");

		if (ids) {
			for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
				_attackDescIds.push_back(Popovich::GameVar_getAttrInt(child, "nId"));
		}
	}

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aAttackDescs", _attackDescs, flag);
		else
			Serializable_loadArray(node, "m_aAttackDescs", _attackDescs, flag);
	}

	if (save) {
		Serializable_saveIntArray(node, "m_aAniIds", _aniIds);

		return 0;
	}

	GameVar *aniIds = Serializable_findMember(node, "m_aAniIds");

	if (aniIds) {
		for (GameVar *child = aniIds->_subVars; child; child = child->_nextVarObj)
			_aniIds.push_back(Popovich::GameVar_getAttrInt(child, "nId"));
	}

	return 0;
}

// CLoc1Enemy_vf14 (408440)
int CLoc1Enemy::postLoad() {
	if (_aniIds.size() > 0) {
		_aniIndex = randomRange((int)_aniIds.size() - 1, 0);
		_idVis = _aniIds[_aniIndex];

		const int count = (int)_moveIds.size();

		if (count > 1) {
			int pos = 1;

			while (_moveIds[pos]->_idName >= _moveIds[pos - 1]->_idName) {
				pos++;

				if (pos >= count)
					break;
			}

			if (pos < count)
				_movePos = pos;
		}
	}

	const int result = CShooterEnemy::postLoad();

	if (!result)
		return result;

	_curHitpoints = _maxHitpoints;
	_debugText[0][0] = 0;
	_debugText[1][0] = 0;
	_debugText[2][0] = 0;
	_debugText[3][0] = 0;

	CAwModalObject *entry = getCurrentSceneEntry();

	_scene = static_cast<CScene *>(entry);

	if (!entry)
		return 0;

	CVladimirScene *scene = static_cast<CVladimirScene *>(entry);

	_sceneLeft = scene->_topLeftX;
	_sceneRight = _sceneLeft + 800;
	_sceneGround = scene->_topLeftY;

	if (isKindOf(entry, "CVladimirScene")) {
		// guard: the animation index must be one of the ids
		if (_aniIndex < 0 || _aniIndex >= (int)_attackDescIds.size())
			return 0;

		CSerializable *desc = scene->findDataById(_attackDescIds[_aniIndex]);

		if (!desc || !isKindOf(desc, "CAttackDescription"))
			return 0;

		_attackDescs.push_back(desc);
	}

	return 1;
}

// CLoc1Enemy_vf30 (408720)
int CLoc1Enemy::getMoveId(int role, int reverse) {
	if (_movePos == 0)
		return CCharacter::getMoveId(role, reverse);

	int index = _movePos * _aniIndex;
	const int end = index + _movePos;

	for (; index < end; index++) {
		// guard: the block must be in the table
		if (index < 0 || index >= (int)_moveIds.size())
			return 0;

		if (reverse != 1) {
			if (_moveIds[index]->_idName == role)
				return _moveIds[index]->_id;
		} else if (_moveIds[index]->_id == role) {
			return _moveIds[index]->_idName;
		}
	}

	return 0;
}

// CLoc1Enemy_vf25 (4087C0)
int CLoc1Enemy::takeDamage(int damage, int type) {
	if (_state == kDeadBegin || _state == kDeadEnd)
		return 0;

	_curHitpoints -= damage;
	setForceX(0.0);
	resetToStatics();

	if (_curHitpoints > 0) {
		playMovement(getMoveId(_direction == 1 ? 6 : 7, 0), 0);

		_prevState = _state;
		_state = kHit;

		return 1;
	}

	playMovement(getMoveId(_direction == 1 ? 8 : 9, 0), 0);

	_state = kDeadBegin;
	_collideBits &= ~1;
	_deathTimer = 30;
	_categoryBits = 1;

	return 1;
}

// CLoc1Enemy_vf10 (4088B0)
int CLoc1Enemy::debugDraw(void *screen, WinPoint *offset) {
	CShooterEnemy::debugDraw(screen, offset);

	WinRect rect = Region_getBoundsRect(this);

	offsetRect(&rect, offset->x, offset->y);

	drawText(_debugText[0], rect.left, rect.top - 20);
	drawText(_debugText[1], rect.left, rect.top - 35);
	drawText(_debugText[2], rect.left, rect.top - 50);
	drawText(_debugText[3], rect.left, rect.top - 65);

	return 0;
}

// CLoc1Enemy_setForceX (408B10)
void CLoc1Enemy::setForceX(double x) {
	LPPoint force = getForce();

	force.x = x;
	setForce(force);
}

// CLoc1Enemy_isHeroInLine (408B80)
bool CLoc1Enemy::isHeroInLine(int x, int y, int unused) {
	int pos[2];

	getPosition(pos);

	if (pos[1] == y)
		return false;

	return (double)ABS((pos[0] - x) / (pos[1] - y)) <= 0.3;
}

// CLoc1Enemy_vf35 (408980)
int CLoc1Enemy::startPatrol() {
	int movement;

	_state = kPatrol;

	if (_direction == 1) {
		setForceX(-(double)_forcePatrolMax);
		movement = getMoveId(1, 0);
	} else {
		setForceX((double)_forcePatrolMax);
		movement = getMoveId(2, 0);
	}

	return startMovement(movement);
}

// CLoc1Enemy_startGetout (408A00)
void CLoc1Enemy::startGetout() {
	int movement;

	_state = kGetout;

	if (_direction == 1) {
		_direction = 2;
		setForceX((double)_forceGetoutMax);
		movement = getMoveId(2, 0);
	} else {
		const int force = -_forceGetoutMax;

		_direction = 1;
		setForceX((double)force);
		movement = getMoveId(1, 0);
	}

	startMovement(movement);
}

// CLoc1Enemy_startGotoHero (408A90)
void CLoc1Enemy::startGotoHero() {
	startPatrol();

	_state = kGotoHero;
}

// CLoc1Enemy_stopAndWait (408AB0)
void CLoc1Enemy::stopAndWait() {
	_state = kGotoHero;
	_direction = 0;
	setForceX(0.0);

	// the original tests the direction that it has just cleared
	if (_direction == 1) {
		setStaticsOfMovement(578);
		_waitCounter = _gotoHeroWaitMax;
	} else {
		setStaticsOfMovement(580);
		_waitCounter = _gotoHeroWaitMax;
	}
}

// CLoc1Enemy_vf36 (409570)
int CLoc1Enemy::startArrowAttack(int flags) {
	_attackMoveId = 0;
	setForceX(0.0);
	resetToStatics();

	if (_isMegaGiar)
		_attackMoveId = 114 - ((flags & 1) != 0);
	else
		_attackMoveId = flags;

	_prevState = _state;
	_state = kAttackArrowBegin;

	// guard: the scene gives the description at the post load
	if (_attackDescs.empty())
		return 0;

	return playMovement(static_cast<CAttackDescription *>(_attackDescs[0])->getMoveId(_attackMoveId), 0);
}

// the end of the cases 4 and 5 of CLoc1Enemy_vf9 (408BE0)
void CLoc1Enemy::arrowAttackStep() {
	// guard: the scene gives the description at the post load
	if (_attackDescs.empty())
		return;

	CAttackDescription *desc = static_cast<CAttackDescription *>(_attackDescs[0]);
	const int phase = getCurPhaseIndex();
	WinPoint pos;

	getPosition(&pos);

	if (desc->attack(_attackMoveId, &pos, phase))
		_state = kAttackArrow;
}

// the debug texts of CLoc1Enemy_vf9 (408BE0), the text of a buffer is cut at 255 bytes
static void setDebugText(char *buffer, const Common::String &text) {
	Common::strlcpy(buffer, text.c_str(), 255);
}

// CLoc1Enemy_vf9 (408BE0)
int CLoc1Enemy::update(int ms) {
	CCharacter::update(ms);

	if (!_scene)
		return 0;

	CGameObject *hero = _scene->getCurrentHero();

	if (!hero)
		return 0;

	const int debug = getProject()->_debugFlag;
	const WinRect myRect = CVisibleObject_getRect(this);
	int platform[3];
	int range[3];

	calcPatrolRange(myRect.left, myRect.top, myRect.right, myRect.bottom, platform, range);

	_patrolLeft = range[0];
	_patrolRight = range[2];

	int heroPos[2];

	hero->getPosition(heroPos);

	const int heroX = heroPos[0];
	const int heroY = heroPos[1];
	WinRect heroRect;

	CVisibleObject_getRect(hero, &heroRect);

	const float heroVelX = (float)static_cast<CPhysicalObject *>(hero)->getVelocity().x;
	int myPos[2];

	getPosition(myPos);

	const int myX = myPos[0];
	const int myY = myPos[1];
	const LPPoint force = getForce();
	const LPPoint vel = getVelocity();
	const bool sameLevel = ABS(myRect.bottom - heroRect.bottom) < 10;
	const bool onPlatform = sameLevel && heroX > platform[0] && heroX < platform[2];

	if (debug) {
		setDebugText(_debugText[2], Common::String::format("MG:(%i; %i)", _patrolLeft, _patrolRight));
		setDebugText(_debugText[0], Common::String::format("Hero (%i; %i), VelX:%g ", heroX, heroY, heroVelX));
		setDebugText(_debugText[1], Common::String::format("Platform:(%i,%i) My (%i, %i), ", platform[0], platform[2], myX, myY));
		Common::strlcat(_debugText[1], Common::String::format("Force (%.2f, %.2f, %.2f), Vel (%.2f, %.2f, %.2f)",
			force.x, force.y, force.z, vel.x, vel.y, vel.z).c_str(), 255);
		setDebugText(_debugText[3], Common::String::format("My(%i,%i %i,%i), Hero(%i,%i, %i,%i)",
			myRect.left, myRect.top, myRect.right, myRect.bottom,
			heroRect.left, heroRect.top, heroRect.right, heroRect.bottom));
		Common::strlcat(_debugText[3], sameLevel ? "__YES__" : "__NO__", 255);

		const char *name;

		switch (_state) {
		case kStop:
			name = "LOC1_STOP";
			break;
		case kBirth:
			name = "LOC1_BIRTH";
			break;
		case kPatrol:
			name = "LOC1_PATROL";
			break;
		case kGetout:
			name = "LOC1_GETOUT";
			break;
		case kGotoHero:
			name = "LOC1_GOTOHERO";
			break;
		case kAttackArrowBegin:
			name = "LOC1_ATTACK_ARROW_BEGIN";
			break;
		case kAttackArrow:
			name = "LOC1_ATTACK_ARROW";
			break;
		case kDeadBegin:
		case kDeadEnd:
			name = nullptr;
			break;
		default:
			name = "!!!UNKNOWN!!!";
			break;
		}

		if (_state == kDeadBegin)
			Common::strlcpy(_debugText[0], "DEAD_BEGIN", 255);
		else if (_state == kDeadEnd)
			Common::strlcpy(_debugText[0], "DEAD_END", 255);
		else
			Common::strlcat(_debugText[0], name, 255);

		const char *dirName;

		switch (_direction) {
		case 0:
			dirName = "_IDLE";
			break;
		case 1:
			dirName = "_LEFT";
			break;
		case 2:
			dirName = "_RIGHT";
			break;
		case 3:
			dirName = "_DOWN";
			break;
		case 4:
			dirName = "_UP";
			break;
		default:
			dirName = "!!!UNKNOWN!!!";
			break;
		}

		Common::strlcat(_debugText[0], dirName, 255);
	}

	switch (_state) {
	case kStop:
		if (myX >= _patrolLeft) {
			if (myX <= _patrolRight) {
				_direction = randCoin() ? 1 : 2;
				startPatrol();
			} else {
				_direction = 1;
				startPatrol();
				_state = kGetout;
			}
		} else {
			_direction = 2;
			startPatrol();
			_state = kGetout;
		}
		break;

	case kBirth:
		if (myX > _patrolLeft && myX < _patrolRight) {
			startPatrol();
			break;
		}

		if (!(myX < _patrolLeft) || _direction == 2) {
			if (myX > _patrolRight && _direction != 1) {
				_direction = 1;
				startPatrol();
				_state = kBirth;
			}
		} else {
			_direction = 2;
			startPatrol();
			_state = kBirth;
		}
		break;

	case kPatrol:
		if (myX < _patrolLeft || myX > _patrolRight) {
			startGetout();
			break;
		}

		if (!((_direction == 1 && myX > heroX) || (_direction == 2 && myX < heroX)))
			break;

		if (_attackDelay > 0) {
			if (onPlatform)
				startGotoHero();

			break;
		}

		if (!sameLevel || randUnit() >= 0.7) {
			if (isHeroInLine(heroX, heroY, 1)) {
				if (_direction == 1)
					startArrowAttack(heroY <= myY ? 33 : 65);
				else
					startArrowAttack(heroY <= myY ? 34 : 66);
			}

			break;
		}

		if (_direction != 1)
			startArrowAttack(18);
		else
			startArrowAttack(17);
		break;

	case kGetout:
		if (myX > _patrolLeft && myX < _patrolRight)
			startPatrol();
		break;

	case kGotoHero:
		if (myX < _patrolLeft || myX > _patrolRight) {
			startGetout();
		} else if (_direction) {
			if (onPlatform) {
				if (_direction == 1 && heroX - myX < -20) {
					_direction = 2;
					_attackDelay = 0;
				}

				if (_direction == 2 && heroX - myX > 20) {
					_direction = 1;
					_attackDelay = 0;
				}

				if (_attackDelay > 0) {
					arrowAttackStep();
				} else {
					if (_direction == 1 && heroX > myX)
						_direction = 2;

					if (_direction == 2 && heroX < myX)
						_direction = 1;

					_prevState = kGotoHero;

					if (_direction == 1)
						startArrowAttack(17);
					else
						startArrowAttack(18);
				}
			} else {
				stopAndWait();
			}
		} else {
			_waitCounter--;

			if (_waitCounter <= 0) {
				if (heroX <= myX) {
					if (heroX < myX)
						_direction = 1;
				} else {
					_direction = 2;
				}

				_attackDelay = 0;
				startPatrol();
			}
		}
		break;

	case kAttackArrowBegin:
		arrowAttackStep();
		break;

	case kAttackArrow:
		if (!hasMovement()) {
			_attackDelay = _arrowAttackDelayMax;
			stopAndWait();
		}
		break;

	case kDeadBegin:
		if (!hasMovement())
			_state = kDeadEnd;
		break;

	case kDeadEnd:
		_deathTimer--;

		if (_deathTimer < 0) {
			removeFromProject();

			return 0;
		}
		break;

	case kHit:
		if (hasMovement())
			break;

		_attackDelay = _arrowAttackDelayMax;

		if (_prevState == kGotoHero)
			startGotoHero();
		else
			startPatrol();
		break;

	default:
		_state = kStop;
		break;
	}

	_attackDelay--;

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
