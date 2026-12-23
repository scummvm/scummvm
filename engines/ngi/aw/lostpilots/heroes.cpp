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
#include "ngi/statics.h"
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

// CSlugaLine_dtorBody (4024F0): the hero gets the own mass back
CSlugaLine::~CSlugaLine() {
	_count = 0;
	applyHeroScale();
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

	if (!getCurrentScene()->findObjectsInRect(_anchor, &found, "CHero", _hero)) {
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
	_ladderGripHeight = 38;
}

// CHeroShef_vf5 (402B80)
int CHeroShef::serialize(GameVar *node, int save, int flag) {
	CHero::serialize(node, save, flag);

	if (flag && save) {
		Serializable_savePoint(node, "m_ptBullStart", _bullStartX, _bullStartY);
		Serializable_saveMember(node, "m_BulletLeft", &_bulletLeft, flag);
		Serializable_saveMember(node, "m_BulletRight", &_bulletRight, flag);
	} else if (flag) {
		GameVar *start = findSubVar(node, "POINT", "m_ptBullStart");

		_bullStartX = start ? start->getAttrAsInt("x") : 0;
		_bullStartY = start ? start->getAttrAsInt("y") : 0;

		GameVar *left = findSubVar(node, Serializable_className("CShefBullet"), "m_BulletLeft");

		if (left)
			_bulletLeft.serialize(left, 0, flag);

		GameVar *right = findSubVar(node, Serializable_className("CShefBullet"), "m_BulletRight");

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

// the id of the movement that the AniObject runs, 0 without one (+36 -> +14 of the exe)
static int currentMovementId(AniObject *ani) {
	Movement *movement = ani ? ani->currMovement() : nullptr;

	return movement ? movement->_id : 0;
}

// CHeroShef_shoot (402EB0)
void CHeroShef::shoot() {
	const int movement = currentMovementId(_ani);
	CShefBullet *bullet;
	int pos[2];
	int heroPos[2];

	getPosition(heroPos);

	if (movement == getMoveId(14, 0)) {
		bullet = new CShefBullet(_bulletLeft);
		pos[0] = heroPos[0] - _bullStartX;
		pos[1] = _bullStartY + heroPos[1];
	} else if (movement == getMoveId(15, 0)) {
		bullet = new CShefBullet(_bulletRight);
		pos[0] = _bullStartX + heroPos[0];
		pos[1] = _bullStartY + heroPos[1];
	} else {
		return;
	}

	CScene *scene = getCurrentScene();

	getPosition(heroPos);

	if (scene->regionOfObjects(pos, heroPos[0], _categoryBits) != 1) {
		delete bullet;
		return;
	}

	bullet->setPosition(pos[0], pos[1]);

	if (!bullet->_ani)
		bullet->createAni(0); // CHeroShef_setDefaultState (4032B0): the argument is not used

	int bulletPos[2];

	bullet->getPosition(bulletPos);
	bullet->_startX = bulletPos[0];
	bullet->_startY = bulletPos[1];
	bullet->getPosition(bulletPos);
	bullet->_region.setPos(bulletPos[0], bulletPos[1]);
	bullet->attachBody(getCurrentScene()->_world);
	Scene_addChild(getCurrentScene(), bullet);
}

// CHeroShef_melee (4030D0)
void CHeroShef::melee() {
	const int movement = currentMovementId(_ani);
	WinRect rect;
	bool set = false;
	int pos[2];

	getPosition(pos);

	if (movement == getMoveId(4, 0) || movement == getMoveId(16, 0)) {
		const WinRect me = CVisibleObject_getRect(this);

		rect.left = me.left - _attackLimits;
		rect.top = me.top;
		rect.right = pos[0];
		rect.bottom = me.bottom;
		set = true;
	}

	if (movement == getMoveId(5, 0) || movement == getMoveId(17, 0)) {
		const WinRect me = CVisibleObject_getRect(this);

		rect.left = pos[0];
		rect.top = me.top;
		rect.right = me.right + _attackLimits;
		rect.bottom = me.bottom;
		set = true;
	}

	// guard: the exe passes an unset rectangle for any other movement
	if (!set)
		return;

	getCurrentScene()->collectObjectsInRect(rect, this, "CPhysicalObject", _attackHitpoints, 6, 4, 0);
}

// CHeroKollega_ctor (4043A0)
CHeroKollega::CHeroKollega() {
	_idleOffX = 0;
	_idleOffY = -2;
	_ladderGripHeight = 38;
}

// CHeroKollega_vf5 (404410)
int CHeroKollega::serialize(GameVar *node, int save, int flag) {
	CHero::serialize(node, save, flag);

	Serializable_int(node, save, "m_nDelayBeforeRun", _delayBeforeRun);
	Serializable_int(node, save, "m_nExtraForceRun", _extraForceRun);
	Serializable_int(node, save, "m_nExtraVelJump", _extraVelJump);
	Serializable_int(node, save, "m_dwJumpFlags", _jumpFlags);
	Serializable_int(node, save, "m_nTimeLeft", _timeLeft);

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
		_jumpPushMs = 200;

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

// CHeroKollega_vf8 (4045D0)
int CHeroKollega::update(int ms) {
	if (_timeLeft > 0)
		_timeLeft -= ms;

	if ((_heroFlags & 0x20000000) && _timeLeft <= 0) {
		_heroFlags &= 0xDFFFFFFF;

		if (!(_heroFlags & 0x7EF0)) {
			_heroFlags |= 0x10000000;
			resetToStatics();
			startMovement(getMoveId((_heroFlags & 1) ? 40 : 41, 0));
		}
	}

	if (_heroFlags & 0x40000000) {
		const int id = currentMovementId(_ani);

		if (!hasMovement() || (getMoveId(id, 1) != 42 && getMoveId(id, 1) != 43))
			_heroFlags &= ~0x40000000;
	}

	if (!(_heroFlags & 0x10) || (_heroFlags & 0x40000400)) {
		_jumpFlags = 0;
		return CHero::update(ms);
	}

	const double vy = odeBodyGetLinearVel(_body)[1];

	if (!_jumpFlags && vy > 1.2) {
		_jumpFlags = 4;
		return CHero::update(ms);
	}

	if (_jumpFlags & 1) {
		const double v = odeBodyGetLinearVel(_body)[1] * 70.0;

		if ((int)(int64)(v + (v < 0.0 ? -0.5 : 0.5)) >= 0) {
			_jumpFlags = (_jumpFlags & 0xFC) | 2;
			endAction();
		}

		return CHero::update(ms);
	}

	if (_jumpFlags & 2) {
		resetToStatics();

		if (_heroFlags & 1)
			playMovement(getMoveId(26, 0), 0);
		else if (_heroFlags & 2)
			playMovement(getMoveId(31, 0), 0);

		_jumpFlags = (_jumpFlags & 0xF9) | 4;

		return CHero::update(ms);
	}

	if ((_jumpFlags & 4) && !hasMovement()) {
		if (_heroFlags & 0x40000) {
			if (_heroFlags & 1)
				startMovement(getMoveId(82, 0));
			else if (_heroFlags & 2)
				startMovement(getMoveId(83, 0));
		} else {
			if (_heroFlags & 1)
				startMovement(getMoveId(27, 0));
			else if (_heroFlags & 2)
				startMovement(getMoveId(32, 0));
		}
	}

	return CHero::update(ms);
}

// CHeroKollega_vf23 (4048D0)
int CHeroKollega::afterMove(int ms) {
	if (_heroFlags & 0x100) {
		if (_jumpPushMs >= 200 || (_flags & 0x20)) {
			_heroFlags &= ~0x100;
			_jumpPushMs = 0;
		} else {
			odeBodyAddForce(_body, 0.0, -(double)_jumpForce, 0.0);
			_jumpPushMs += ms;
		}
	}

	if (_heroFlags & 0x10000000) {
		if (_heroFlags & 1)
			odeBodyAddForce(_body, -(double)_extraForceRun, 0.0, 0.0);
		else
			odeBodyAddForce(_body, (double)_extraForceRun, 0.0, 0.0);
	}

	return CHero::afterMove(ms);
}

// CHeroKollega_vf9 (4049C0)
int CHeroKollega::debugDraw(void *screen, WinPoint *offset) {
	const int result = CHero::debugDraw(screen, offset);

	if (_heroFlags & 0x40000000) {
		WinRect rc = _region.getBoundsRect();

		rc.left += offset->x;
		rc.right += offset->x;
		rc.top += offset->y;
		rc.bottom += offset->y;
		rc.left += 10;
		rc.top += 10;
		rc.right -= 10;
		rc.bottom -= 10;

		const int dx = (_heroFlags & 1) ? rc.left - rc.right : rc.right - rc.left;
		const int dy = rc.top - rc.bottom;

		rc.left += dx;
		rc.right += dx;
		rc.top += dy;
		rc.bottom += dy;

		vrtLine(14474240, 0xFFFFFFFF, rc.left, rc.top, rc.right, rc.top);
		vrtLine(14474240, 0xFFFFFFFF, rc.left, rc.top, rc.left, rc.bottom);
		vrtLine(14474240, 0xFFFFFFFF, rc.left, rc.bottom, rc.right, rc.bottom);
		vrtLine(14474240, 0xFFFFFFFF, rc.right, rc.bottom, rc.right, rc.top);
	}

	return result;
}

// CHeroKollega_vf34 (404AF0)
void CHeroKollega::onAction1() {
	if (!(_heroFlags & 4) && !(_heroFlags & 0x50E0))
		return;

	_flags &= ~0x100;
	_collideBits |= 8;
	_heroFlags = (_heroFlags & 0xFFFBAE0F) | 0x110;

	const bool boost = (_heroFlags & 0x10000000) != 0;
	const double v = (double)(boost ? _jumpVel + _extraVelJump : _jumpVel);

	odeBodySetGravityMode(_body, 1);
	_jumpPushMs = 0;
	resetToStatics();

	LPPoint force = getForce();

	if (_heroFlags & 1) {
		if (_heroFlags & 8) {
			force.x = boost ? (double)(_goForce + _extraForceRun) * -2.0 : (double)_goForce * -2.0;
			setForce(force);
			odeBodySetLinearVel(_body, -v, -v, 0.0);
		} else {
			odeBodySetLinearVel(_body, 0.0, -(double)_jumpVel, 0.0);
			force.x = 0.0;
			setForce(force);
		}

		startMovement(getMoveId(25, 0));
	} else if (_heroFlags & 2) {
		if (_heroFlags & 8) {
			if (boost) {
				const int f = _goForce + _extraForceRun;

				force.x = (double)f + (double)f;
				setForce(force);
				odeBodySetLinearVel(_body, v, -v, 0.0);
			} else {
				force.x = (double)_goForce + (double)_goForce;
				setForce(force);
				odeBodySetLinearVel(_body, (double)_jumpVel, -(double)_jumpVel, 0.0);
			}
		} else {
			odeBodySetLinearVel(_body, 0.0, -(double)_jumpVel, 0.0);
			force.x = 0.0;
			setForce(force);
		}

		startMovement(getMoveId(30, 0));
	}

	_jumpFlags = 1;
	_heroFlags &= 0xCFFFFFFF;
	_timeLeft = 0;
	startSound(5899, 0);
}

// CHeroKollega_vf35 (4050A0)
void CHeroKollega::onAction2() {
	if (_heroFlags & 0x40007E00)
		return;

	if (_heroFlags & 0x50E0)
		startJump(_heroFlags & 3);

	_heroFlags = (_heroFlags & 0x8FFFFFF7) | 0x40000000;
	setForce(LPPoint());
	resetToStatics();
	playMovement(getMoveId((_heroFlags & 1) ? 42 : 43, 0), 0);
}

// CHeroKollega_vf6 (405190)
int CHeroKollega::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != 17 || cmd->_messageNum != 108)
		return CHero::handleMessage(cmd, parId);

	WinRect rc = _region.getBoundsRect();

	rc.left += 10;
	rc.top += 10;
	rc.right -= 10;
	rc.bottom -= 10;

	const int dx = (_heroFlags & 1) ? rc.left - rc.right : rc.right - rc.left;
	const int dy = rc.top - rc.bottom;

	rc.left += dx;
	rc.right += dx;
	rc.top += dy;
	rc.bottom += dy;

	CGameObject *target = getCurrentScene()->findObjectInRowOfCells(rc, "CDestructableObject", this, -1);

	if (target)
		static_cast<CDestructableObject *>(target)->destroy();

	return 1;
}

// CHeroKollega_vf45 (405380)
int CHeroKollega::startAirMove(int direction) {
	if (!_jumpFlags)
		return CHero::startAirMove(direction);

	int role = 0;

	if (direction == 1) {
		if (_jumpFlags & 1)
			role = 25;
		else if (_jumpFlags & 4)
			role = 27;
		else if (_jumpFlags & 2)
			role = 26;
	} else if (direction == 2) {
		if (_jumpFlags & 1)
			role = 30;
		else if (_jumpFlags & 4)
			role = 32;
		else if (_jumpFlags & 2)
			role = 31;
	}

	if (!role)
		return _jumpFlags;

	resetToStatics();

	return startMovement(getMoveId(role, 0));
}

// CHeroSluga_ctor (403410)
CHeroSluga::CHeroSluga() {
	_heroFlags |= 0x20000000;
	_idleOffX = 9;
	_idleOffY = 4;
	_ladderGripHeight = 38;
	_boxes[0] = CFloatRect(-42.0, -48.0, 45.0, 46.0);
	_boxes[1] = CFloatRect(-42.0, -33.0, 45.0, 46.0);
	_boxes[2] = CFloatRect(-42.0, -48.0, 45.0, 12.0);
	_boxes[3] = CFloatRect(-20.0, -48.0, 20.0, 46.0);
	_boxes[4] = CFloatRect(-42.0, -41.0, 45.0, 5.0);
	_boxes[5] = CFloatRect(-20.0, -41.0, 20.0, 39.0);
}

// CHeroSluga_vf5 (403A80)
int CHeroSluga::serialize(GameVar *node, int save, int flag) {
	CHero::serialize(node, save, flag);

	if (!flag)
		return 0;

	if (save) {
		Serializable_saveMember(node, "m_Line", &_lineTemplate, flag);

		return 0;
	}

	GameVar *line = findSubVar(node, Serializable_className("CSlugaLine"), "m_Line");

	if (line)
		return _lineTemplate.serialize(line, 0, flag);

	return 0;
}

// CHeroSluga_useNormalBoxes (4040E0)
void CHeroSluga::useNormalBoxes() {
	_region._data = _boxes[1];
	_region.updateBounds();

	for (int i = 0; i < 2; i++) {
		_geoms[i]->_data = _boxes[4 + i];
		_geoms[i]->updateBounds();
	}

	_ladderGripHeight = 38;
	updateGeoms();
}

// CHeroSluga_useLineBoxes (404200)
void CHeroSluga::useLineBoxes() {
	_region._data = _boxes[0];
	_region.updateBounds();

	for (int i = 0; i < 2; i++) {
		_geoms[i]->_data = _boxes[2 + i];
		_geoms[i]->updateBounds();
	}

	_ladderGripHeight = 29;
	updateGeoms();
}

// CHeroSluga_vf13 (403B50)
int CHeroSluga::postLoad() {
	CHero::postLoad();

	if (_heroFlags & 0x10000000)
		useLineBoxes();
	else
		useNormalBoxes();

	return 1;
}

// CHeroSluga_setIdleMovement (403E20)
void CHeroSluga::setIdleMovement() {
	if (!(_heroFlags & 8)) {
		setIdleStatics(0);
		return;
	}

	startMovement(getMoveId((_heroFlags & 1) ? 1 : 2, 0));
}

// CHeroSluga_spawnLine (403E70)
void CHeroSluga::spawnLine() {
	_line = new CSlugaLine(_lineTemplate);

	int pos[2];

	getPosition(pos);
	_line->setPosition(pos[0], pos[1] - 32);
	_line->getPosition(pos);
	_line->_region.setPos(pos[0], pos[1]);
	_line->attachBody(getCurrentScene()->_world);
	_line->_categoryBits = 24;
	_line->_collideBits = -5;
	_line->_hero = this;
	Scene_addChild(getCurrentScene(), _line);
}

// CHeroSluga_canMove (403FE0)
bool CHeroSluga::canMove(int a, int b, int c) {
	if (_heroFlags & 0x50E0)
		return true;

	int v = b;

	if (a && b)
		v = 0;

	const bool line = (_heroFlags & 0x10000000) != 0;

	if (line || !v)
		return (line && (v < 0 || a)) || (!line && v && !a) || ((_heroFlags & 1) && a < 0) || ((_heroFlags & 2) && a > 0);

	if (_heroFlags & 1)
		return c - CVisibleObject_getRect(this).left >= 25;

	return CVisibleObject_getRect(this).right - c >= 25;
}

// CHeroSluga_vf6 (403B80)
int CHeroSluga::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != 17)
		return 0;

	switch (cmd->_messageNum) {
	case 103:
		if (cmd->_invId == 1 && !canMove(cmd->_sceneClickX, cmd->_sceneClickY, cmd->_x))
			return 0;

		return takeDamage(cmd->_auxParam, cmd->_invId);
	case 111:
		if ((_heroFlags & 0x10000000) && _line) {
			_line->removeFromProject();
			_line = nullptr;
		}

		goIdle();
		return 0;
	case 112:
		if (!(_heroFlags & 0x10000000) || _line)
			return 0;

		spawnLine();
		return 0;
	case 200:
		// guard: the hero may be deleted before the line, whose destructor reads it
		if (_line)
			_line->_hero = nullptr;

		_line = nullptr;
		_heroFlags = (_heroFlags & 0xCFFFFFFF) | 0x20000000;
		return 0;
	default:
		return CHero::handleMessage(cmd, parId);
	}
}

// CHeroSluga_vf8 (4037D0)
int CHeroSluga::update(int ms) {
	CHero::update(ms);

	if (_heroFlags & 0x400076E0) {
		if (_line) {
			_line->removeFromProject();
			_line = nullptr;
		}
	} else if ((_heroFlags & 0x10000000) && !_line) {
		spawnLine();
	}

	return _heroFlags;
}

// CHeroSluga_vf23 (403830)
int CHeroSluga::afterMove(int ms) {
	CHero::afterMove(ms);

	const int fl = _heroFlags;
	const double vy = odeBodyGetLinearVel(_body)[1];

	if (!(fl & 0x600)) {
		if ((fl & 0x50E0) || !(fl & 0x10000000)) {
			if (fl & 0x40000000) {
				_heroFlags &= 0xBFFFFFFF;

				int down = -1;

				if (_heroFlags & 0x40) {
					startMovement(getMoveId(3, 0));
					down = 0;
				} else if (_heroFlags & 0x80) {
					startMovement(getMoveId(19, 0));
					down = 1;
				}

				if (down >= 0)
					setFrame(calcClimbSpeed(findLadderAtHero(), down));

				useLineBoxes();
			}
		} else {
			if (vy > 1.2 && (_heroFlags & 0x40000000) != 0x40000000) {
				resetToStatics();
				startMovement(getMoveId(24, 0));
				_heroFlags |= 0x40000000;
				useNormalBoxes();
			} else if (vy < 1.2) {
				if (_heroFlags & 0x40000000) {
					useLineBoxes();
					_heroFlags &= ~0x40000000;
					setIdleStatics(0);

					if (_heroFlags & 8) {
						if (_heroFlags & 1)
							beginWalk(9);

						if (_heroFlags & 2)
							beginWalk(10);
					}
				}
			}

			if (_heroFlags & 0x40000000) {
				if (!hasMovement())
					startMovement(getMoveId(24, 0));

				odeBodyAddForce(_body, 0.0, vy * vy * -3.0, 0.0);
			}
		}
	}

	if (_line) {
		int pos[2];

		getPosition(pos);
		_line->setPosition(pos[0], pos[1] - 32);
		_line->getPosition(pos);
		_line->moveBodyTo(pos[0], pos[1]);
		odeBodySetLinearVel(_line->_body, 0.0, 0.0, 0.0);
	}

	return 0;
}

// CHeroSluga_vf29 (403CF0)
int CHeroSluga::getMoveId(int role, int reverse) {
	if (reverse == 1)
		return CCharacter::getMoveId(role, reverse);

	if ((_heroFlags & 0x40000000) && !(_heroFlags & 0x600))
		return CCharacter::getMoveId(24, reverse);

	if (_heroFlags & 0x10000000) {
		switch (role) {
		case 10:
			return CCharacter::getMoveId(22, reverse);
		case 11:
			return CCharacter::getMoveId(23, reverse);
		case 1:
			return CCharacter::getMoveId(20, reverse);
		case 2:
			return CCharacter::getMoveId(21, reverse);
		default:
			break;
		}
	}

	return CCharacter::getMoveId(role, reverse);
}

// CHeroSluga_vf34 (403D90)
void CHeroSluga::onAction1() {
	if (_heroFlags & 0x50E0)
		return;

	if (_heroFlags & 0x10000000) {
		_heroFlags = (_heroFlags & 0x8FFFFFFF) | 0x20000000;
		setIdleMovement();

		if (_line) {
			_line->removeFromProject();
			_line = nullptr;
		}

		useNormalBoxes();
	} else {
		_heroFlags = (_heroFlags & 0xCFFFFFFF) | 0x10000000;
		setIdleMovement();

		if (!_line)
			spawnLine();

		useLineBoxes();
	}
}

// CHeroSluga_vf44 (403FA0)
int CHeroSluga::land() {
	if (!(_heroFlags & 0x10000000))
		return CHero::land();

	if (_idEndJumpSnd)
		startSound(_idEndJumpSnd, 0);

	resetToStatics();
	setIdleStatics(0);

	return 0;
}

// CHeroSluga_vf42 (4042C0)
int CHeroSluga::startClimb(int direction) {
	if (!CHero::startClimb(direction))
		return 0;

	useLineBoxes();

	return 1;
}

// CHeroSluga_vf43 (4042F0)
int CHeroSluga::standIdle() {
	const int result = CHero::standIdle();

	if (!(_heroFlags & 0x10000000))
		useNormalBoxes();

	return result;
}

} // End of namespace Lostpilots

} // End of namespace NGI
