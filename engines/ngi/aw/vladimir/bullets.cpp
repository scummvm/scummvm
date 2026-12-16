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
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/polygon.h"
#include "ngi/aw/vladimir/bullets.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeGaussBullet() {
	return new CGaussBullet();
}

static CSerializable *makeSearchBullet() {
	return new CSearchBullet();
}

static CSerializable *makeMegaBullet() {
	return new CMegaBullet();
}

// the class records (CreateObject 480460, 480540, 480DA0)
const ClassInfo kBulletClasses[kBulletClassCount] = {
	{ "CGaussBullet", 536, 0x480460, &makeGaussBullet, "CBullet" },
	{ "CSearchBullet", 552, 0x480540, &makeSearchBullet, "CBullet" },
	{ "CMegaBullet", 568, 0x480da0, &makeMegaBullet, "CBullet" }
};

// ---- CGaussBullet ----

const ClassInfo *CGaussBullet::getRuntimeClass() const {
	return &kBulletClasses[0];
}

// CGaussBullet_explode (4804F0)
int CGaussBullet::explode(CGameObject *other) {
	if (!other || (CGameObject_getFlags(other) & 8))
		return CBullet::explode(nullptr);

	sendHit(other);

	return dropJointsTo(static_cast<CPhysicalObject *>(other)->_body);
}

// ---- the search of the target of CSearchBullet (480650) and CMegaBullet (481310) ----

// the nearest enemy in the cone of 45 degrees in front of the bullet, the speed then points to it;
// a fixed length of the speed is for the mega bullet, else the length of the speed is kept
static void findHomingTarget(int startX, int startY, int &speedX, int &speedY, double fixedLength, int &targetX, int &targetY) {
	targetX = -1;
	targetY = -1;

	if (!getCurrentSceneEntry())
		return;

	CScene *scene = getCurrentScene();

	const double sx = (double)startX - 200.0;
	const double sy = (double)startY - 200.0;
	const double vx = (double)speedX;
	const double vy = (double)speedY;
	double x1;
	double y1;
	double x2;
	double y2;

	rotatePoint(sx, sy, vx + sx, vy + sy, 0.7853981633974483, &x1, &y1);
	rotatePoint(sx, sy, vx + sx, vy + sy, -0.7853981633974483, &x2, &y2);

	const bool nearY1 = fabs(y1 - sy) < 0.1;
	const bool ltY1 = y1 < sy;
	const bool gtY1 = y1 > sy;
	const bool nearX1 = fabs(x1 - sx) < 0.1;
	const bool ltX1 = x1 < sx;
	const bool gtX1 = x1 > sx;
	const bool nearY2 = fabs(y2 - sy) < 0.1;
	const bool ltY2 = y2 < sy;
	const bool gtY2 = y2 > sy;
	const bool nearX2 = fabs(x2 - sx) < 0.1;
	const bool ltX2 = x2 < sx;
	const bool gtX2 = x2 > sx;

	double best = 3.402823466385289e38;
	int bestIndex = -1;
	const double slopeB = (y2 - sy) / (x2 - sx);
	const double slopeA = (y1 - sy) / (x1 - sx);

	for (uint i = 0; i < scene->_physObjects.size(); i++) {
		CPhysicalObject *object = scene->_physObjects[i];

		if (!isKindOf(object, "CCharacter") || isKindOf(object, "CHero") || object->_categoryBits != 4)
			continue;

		int pos[2];

		object->getPosition(pos);

		if (pos[0] < 200 || pos[1] < 200)
			continue;

		const double oy = (double)pos[1] - 200.0;
		const double ox = (double)pos[0] - 200.0;
		const double dx = ox - sx;
		const double dy = oy - sy;
		const bool left = ox < sx;
		const bool right = ox > sx;
		const bool v25 = nearY1 && ltX1 && ltY2 && nearX2 && oy < sy && left;
		const bool v9 = ltY1 && nearX1 && nearY2 && gtX2 && oy < sy && right;
		const bool v10 = gtY1 && nearX1 && nearY2 && ltX2 && oy > sy && left;
		const bool v11 = nearY1 && gtX1 && gtY2 && nearX2 && oy > sy && right;
		const bool v12 = gtY1 && ltX1 && ltY2 && ltX2 && left;
		const bool v13 = ltY1 && gtX1 && gtY2 && gtX2 && right;
		bool accept = v25 || v9 || v10 || v11;

		if (v12 || v13) {
			const double a = atan2(slopeB, 1.0);
			const double b = atan2(slopeA, 1.0);
			const double c = atan2(dy / dx, 1.0);

			if (a >= b) {
				if (!(a <= c || c <= b))
					accept = true;
			} else if (!(a >= c || c >= b)) {
				accept = true;
			}
		}

		if (!accept)
			continue;

		const double dist = sqrt(dy * dy + dx * dx);

		if (dist < best) {
			best = dist;
			bestIndex = i;
		}
	}

	if (bestIndex != -1) {
		int pos[2];

		scene->_physObjects[bestIndex]->getPosition(pos);

		targetX = pos[0];
		targetY = pos[1];

		const double tdx = (double)targetX - (sx + 200.0);
		const double tdy = (double)targetY - (sy + 200.0);
		const double length = fixedLength != 0.0 ? fixedLength : sqrt(vy * vy + vx * vx);
		const double ratio = fabs(length / sqrt(tdy * tdy + tdx * tdx));

		speedX = (int)(int64)(ratio * tdx);
		speedY = (int)(int64)(ratio * tdy);
	}
}

// ---- CSearchBullet ----

const ClassInfo *CSearchBullet::getRuntimeClass() const {
	return &kBulletClasses[1];
}

// CSearchBullet_ctor (4805D0)
CSearchBullet::CSearchBullet() {
}

// CSearchBullet_findTarget (480650)
void CSearchBullet::findTarget() {
	findHomingTarget(_startX2, _startY2, _bulletSpeedX, _bulletSpeedY, 0.0, _targetX, _targetY);
}

// CSearchBullet_postLoad (480D60)
int CSearchBullet::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_startX2 = (int)(int64)_curState._pos.x;
	_startY2 = (int)(int64)_curState._pos.y;
	findTarget();

	return 1;
}

// ---- CMegaBullet ----

const ClassInfo *CMegaBullet::getRuntimeClass() const {
	return &kBulletClasses[2];
}

// CMegaBullet_ctor (480E30)
CMegaBullet::CMegaBullet() {
}

// CMegaBullet_setFlags (480FE0)
void CMegaBullet::setFlags(int flags) {
	_megaFlags = flags;
}

// CMegaBullet_assign (480EB0)
int CMegaBullet::assign(void *src) {
	CBullet::assign(src);

	const CSerializable *source = static_cast<const CSerializable *>(static_cast<const CBullet *>(src));

	if (isKindOf(source, "CMegaBullet")) {
		const CMegaBullet *mega = static_cast<const CMegaBullet *>(src);

		_idExplodeFire = mega->_idExplodeFire;
		_idCycledFire = mega->_idCycledFire;
	}

	return 0;
}

// CMegaBullet_serialize (480EF0)
int CMegaBullet::serialize(GameVar *node, int save, int flag) {
	CBullet::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdExplodeFire", _idExplodeFire);
	Serializable_int(node, save, "m_nIdCycledFire", _idCycledFire);

	if (!save && flag) {
		int pos[2];

		getPosition(pos);

		_startX = pos[0];
		_startY = pos[1];
	}

	return 0;
}

// CMegaBullet_findTarget (481310)
void CMegaBullet::findTarget() {
	findHomingTarget(_startX2, _startY2, _bulletSpeedX, _bulletSpeedY, 500.0, _targetX, _targetY);
}

// CMegaBullet_updateDirectionMovement (480FF0)
int CMegaBullet::updateDirectionMovement() {
	const double vx = (double)_bulletSpeedX;
	const double vy = (double)_bulletSpeedY;

	_idDirMove = -1;

	if (vx == 0.0)
		_idDirMove = vy <= 0.0 ? 120 : 180;

	if (vy == 0.0)
		_idDirMove = vx <= 0.0 ? 140 : 150;

	if (vx != 0.0 && vy != 0.0) {
		const double t = fabs(vy / vx);
		const bool b1 = t > 0.2679491924311227 && t <= 0.5773502691896257;
		const bool b2 = t > 0.5773502691896257 && t <= 1.0;
		const bool b3 = t > 1.0 && t <= 1.7320508075688772;
		const bool b4 = t > 1.7320508075688772 && t <= 3.732050807568877;
		const bool flat = t <= 0.2679491924311227;
		const bool big = t > 3.732050807568877;

		if (_bulletSpeedX > 0) {
			if (_bulletSpeedY > 0) {
				if (flat)
					_idDirMove = 150;

				if (b1)
					_idDirMove = 135;

				if (b2 || b3)
					_idDirMove = 130;

				if (b4)
					_idDirMove = 123;

				if (big)
					_idDirMove = 120;
			} else {
				if (flat)
					_idDirMove = 150;

				if (b1)
					_idDirMove = 159;

				if (b2 || b3)
					_idDirMove = 190;

				if (b4)
					_idDirMove = 189;

				if (big)
					_idDirMove = 180;
			}
		} else if (_bulletSpeedY >= 0) {
			if (flat)
				_idDirMove = 140;

			if (b1)
				_idDirMove = 114;

			if (b2 || b3)
				_idDirMove = 110;

			if (b4)
				_idDirMove = 112;

			if (big)
				_idDirMove = 120;
		} else {
			if (flat)
				_idDirMove = 140;

			if (b1)
				_idDirMove = 147;

			if (b2 || b3)
				_idDirMove = 170;

			if (b4)
				_idDirMove = 178;

			if (big)
				_idDirMove = 180;
		}
	}

	if (_idDirMove != -1) {
		if (_megaFlags & 1)
			_idDirMove += 100;

		return startMovement(findMoveId(_idDirMove));
	}

	return _idDirMove;
}

// CMegaBullet_postLoad (481980)
int CMegaBullet::postLoad() {
	if (_megaFlags & 1) {
		_idExplodeSnd = _idExplodeFire;
		_idCycledSnd = _idCycledFire;
	}

	if (!CPhysicalObject::postLoad())
		return 0;

	if (_megaFlags & 2) {
		_startX2 = (int)(int64)_curState._pos.x;
		_startY2 = (int)(int64)_curState._pos.y;
		findTarget();
	}

	updateDirectionMovement();

	return 1;
}

// CMegaBullet_explode (481A00)
int CMegaBullet::explode(CGameObject *other) {
	if (!(_megaFlags & 1))
		return CBullet::explode(other);

	int result;

	if (!other || (CGameObject_getFlags(other) & 8)) {
		result = CBullet::explode(other);
	} else {
		sendHit(other);
		result = dropJointsTo(static_cast<CPhysicalObject *>(other)->_body);
	}

	if (_megaFlags & 2) {
		result = _state;

		if (!result) {
			findTarget();

			return updateDirectionMovement();
		}
	}

	return result;
}

} // End of namespace Vladimir

} // End of namespace NGI
