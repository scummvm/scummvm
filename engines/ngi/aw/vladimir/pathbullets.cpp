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
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/bullets.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeDxAnimatedBullet() {
	return new CDxAnimatedBullet();
}

static CSerializable *makePathBullet() {
	return new CPathBullet();
}

static CSerializable *makePathGoBullet() {
	return new CPathGoBullet();
}

static CSerializable *makeBullet9Side() {
	return new CBullet9Side();
}

// the class records (CreateObject 481A90, 481E50, 4822F0, 4825D0)
const ClassInfo kPathBulletClasses[kPathBulletClassCount] = {
	{ "CDxAnimatedBullet", 1224, 0x481a90, &makeDxAnimatedBullet, "CBullet" },
	{ "CPathBullet", 608, 0x481e50, &makePathBullet, "CBullet" },
	{ "CPathGoBullet", 616, 0x4822f0, &makePathGoBullet, "CPathBullet" },
	{ "CBullet9Side", 1088, 0x4825d0, &makeBullet9Side, "CBullet" }
};

// ---- CDxAnimatedBullet ----

const ClassInfo *CDxAnimatedBullet::getRuntimeClass() const {
	return &kPathBulletClasses[0];
}

// CDxAnimatedBullet_assign (481C10)
int CDxAnimatedBullet::assign(void *src) {
	return CBullet::assign(src);
}

// CDxAnimatedBullet_vf18 (481C20)
int CDxAnimatedBullet::unload() {
	_fly.unload();

	return _explodeAni.unload();
}

// CDxAnimatedBullet_vf17 (481C50)
int CDxAnimatedBullet::load() {
	const int result = _fly.load();

	if (result)
		return _explodeAni.load();

	_explodeAni.load();

	return result;
}

// CDxAnimatedBullet_postLoad (481C90)
int CDxAnimatedBullet::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_fly.setIdVis(_idMoveFly);
	_explodeAni.setIdVis(_idMoveExplode);

	return load();
}

// CDxAnimatedBullet_update (481CD0)
int CDxAnimatedBullet::update(int ms) {
	CPhysicalObject::update(ms);

	if (_state == 0) {
		if (isOutOfRange() == 0) {
			if (_fly._dxAniFlags & 2)
				_fly.start(1);

			return _fly.update(ms);
		}

		if (_state == 0)
			return explode(nullptr);
	}

	_explodeAni.update(ms);

	if (_explodeAni._dxAniFlags & 2)
		removeFromProject();

	return 0;
}

// CDxAnimatedBullet_explode (481D70)
int CDxAnimatedBullet::explode(CGameObject *other) {
	sendHit(other);

	_state = 1;
	odeBodyAddForce(_body, 0.0, 0.0, 0.0);
	odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
	_fly.stop();
	_explodeAni.start(0);

	if (_idExplodeSnd)
		return startSound(_idExplodeSnd, 0);

	return _idExplodeSnd;
}

// CDxAnimatedBullet_draw (481DF0)
int CDxAnimatedBullet::draw(void *screen, const WinPoint *offset) {
	CDxAnimatedObject *member = _state ? &_explodeAni : &_fly;
	int pos[2];

	getPosition(pos);
	member->setPosition(pos[0], pos[1]);

	return member->draw(screen, offset);
}

// ---- CPathBullet ----

const ClassInfo *CPathBullet::getRuntimeClass() const {
	return &kPathBulletClasses[1];
}

// CPathBullet_ctor (481ED0)
CPathBullet::CPathBullet() {
}

// CPathBullet_assign (481F20)
int CPathBullet::assign(void *src) {
	CBullet::assign(src);

	const CPathBullet *source = static_cast<const CPathBullet *>(src);

	_excentrX = source->_excentrX;
	_excentrY = source->_excentrY;
	_distX = source->_distX;

	return 0;
}

// CPathBullet_serialize (482030)
int CPathBullet::serialize(GameVar *node, int save, int flag) {
	CBullet::serialize(node, save, flag);

	Serializable_int(node, save, "m_nExcentrX", _excentrX);
	Serializable_int(node, save, "m_nExcentrY", _excentrY);
	Serializable_int(node, save, "m_nDistX", _distX);

	return 0;
}

// CPathBullet_postLoad (481F60)
int CPathBullet::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	odeBodySetGravityMode(_body, 1);

	_speedX = _bulletSpeedX;
	_speedY = _bulletSpeedY;
	_angle = _bulletSpeedX <= 0 ? -1.0 : 0.0;
	_k = 564 * (780 - _startY);
	_step = 0.02;
	_straight = 1;
	_length = sqrt(pow((double)_bulletSpeedY, 2.0) + pow((double)_bulletSpeedX, 2.0));

	return 1;
}

// CPathBullet_update (482110)
int CPathBullet::update(int ms) {
	if (_state)
		return CBullet::update(ms);

	if (_straight) {
		int pos[2];

		getPosition(pos);

		if (ABS(_startX - pos[0]) >= _distX)
			_straight = 0;

		return CBullet::update(ms);
	}

	const int v9 = _excentrX * _k;
	const int v10 = _excentrY * _k;

	_jitterX = (double)randomRange(v9 / 4, -(v9 / 4));
	_jitterY = (double)randomRange(v10 / 4, -(v10 / 4));
	_angle = _step + _angle;

	double x;
	double y;

	if (_speedX > 0) {
		x = cos(_angle) * ((double)v10 + _jitterY);
		y = sin(_angle) * ((double)v9 + _jitterX);

		if (x < 0.0)
			x = 0.0;
	} else {
		x = sin(_angle) * ((double)v9 + _jitterX);
		y = cos(_angle) * ((double)v10 + _jitterY);

		if (x > 0.0)
			x = 0.0;
	}

	const double ratio = fabs(_length / sqrt(pow(y, 2.0) + pow(x, 2.0)));

	_bulletSpeedX = (int)(int64)(ratio * x);
	_bulletSpeedY = (int)(int64)(ratio * y);

	return CBullet::update(ms);
}

// ---- CPathGoBullet ----

const ClassInfo *CPathGoBullet::getRuntimeClass() const {
	return &kPathBulletClasses[2];
}

// CPathGoBullet_assign (4823E0)
int CPathGoBullet::assign(void *src) {
	CPathBullet::assign(src);

	_target = static_cast<const CPathGoBullet *>(src)->_target;

	return 0;
}

// CPathGoBullet_postLoad (482400)
int CPathGoBullet::postLoad() {
	if (!CPathBullet::postLoad())
		return 0;

	odeBodySetGravityMode(_body, 0);

	_step = 0.2;
	_k = 80;

	if (!_target)
		removeFromProject();

	_length = sqrt(pow((double)_speedY, 2.0) + pow((double)_speedX, 2.0));

	return 1;
}

// CPathGoBullet_update (482490)
int CPathGoBullet::update(int ms) {
	if (_state)
		return CPathBullet::update(ms);

	if (!_target) {
		removeFromProject();

		// guard: the original goes on with the target that is not there
		return 0;
	}

	stop();

	if ((double)_bulletSpeedX > 0.0)
		_angle = _angle - _step;
	else
		_angle = _step + _angle;

	const double radius = (double)_k;
	const double dx = sin(_angle) * radius;
	const double dy = cos(_angle) * radius;
	int targetPos[2];
	int pos[2];

	_target->getPosition(targetPos);
	getPosition(pos);

	const int offsetX = targetPos[0] - pos[0];
	const int offsetY = targetPos[1] - pos[1];
	const int x = (int)(int64)((double)(pos[0] + offsetX) + dx);
	const int y = (int)(int64)((double)(pos[1] + offsetY) + dy);

	setPosition(x, y);

	return CBullet::update(ms);
}

// ---- CBullet9Side ----

const ClassInfo *CBullet9Side::getRuntimeClass() const {
	return &kPathBulletClasses[3];
}

// CBullet9Side_ctor (482670)
CBullet9Side::CBullet9Side() {
}

// CBullet9Side_assign (482740)
int CBullet9Side::assign(void *src) {
	CBullet::assign(src);

	const CBullet9Side *source = static_cast<const CBullet9Side *>(src);

	_distMax = source->_distMax;
	_distMin = source->_distMin;

	return _bullet.assign(const_cast<CBullet *>(&source->_bullet));
}

// CBullet9Side_serialize (482790)
int CBullet9Side::serialize(GameVar *node, int save, int flag) {
	CBullet::serialize(node, save, flag);

	Serializable_int(node, save, "m_nDistanceMin", _distMin);
	Serializable_int(node, save, "m_nDistanceMax", _distMax);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Bullet", &_bullet, flag, "CBullet");
		else
			Serializable_loadMember(node, "m_Bullet", &_bullet, flag);
	}

	return 0;
}

// CBullet9Side_postLoad (4828D0)
int CBullet9Side::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_dist = randomRange(_distMax, _distMin);
	odeBodySetGravityMode(_body, 0);
	_armed = 1;

	return 1;
}

// the eight directions of the burst
static const double kBurstDirections[8][2] = {
	{ 100.0, 0.0 }, { 70.71, 70.71 }, { 0.0, 100.0 }, { -70.71, 70.71 },
	{ -100.0, 0.0 }, { -70.71, -70.71 }, { 0.0, -100.0 }, { 70.71, -70.71 }
};

// CBullet9Side_update (482920)
int CBullet9Side::update(int ms) {
	if (_state)
		return CBullet::update(ms);

	if (_armed) {
		int pos[2];

		getPosition(pos);

		if (ABS(_startX - pos[0]) >= _dist)
			_armed = 0;

		return CBullet::update(ms);
	}

	int pos[2];

	getPosition(pos);

	for (int i = 0; i < 8; i++) {
		CBullet *bullet = static_cast<CBullet *>(createObject(_bullet.getRuntimeClass()->name));

		// guard: the class of the template must be known
		if (!bullet)
			continue;

		bullet->assign(&_bullet);
		bullet->setPosition(pos[0], pos[1]);
		bullet->_startX = pos[0];
		bullet->_startY = pos[1];
		bullet->_region.setPos(pos[0], pos[1]);

		const WinPoint speed = CFloatPoint(kBurstDirections[i][0], kBurstDirections[i][1]).toIntPoint();

		bullet->setSpeed(speed.x, speed.y);
		getCurrentScene()->addChild(bullet);
	}

	removeFromProject();

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
