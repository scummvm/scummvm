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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/messages.h"
#include "ngi/ngi32.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/polygon.h"
#include "ngi/aw/vladimir/bullets.h"
#include "ngi/aw/vladimir/attacks.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeAttackDescription() {
	return new CAttackDescription();
}

static CSerializable *makeCloseAttackDescription() {
	return new CCloseAttackDescription();
}

static CSerializable *makeRangedAttackDescription() {
	return new CRangedAttackDescription();
}

// the class records (GetRuntimeClass 49E4F0 and the next ones, CreateObject 49D880, 49D9A0, 49E490)
const ClassInfo kAttackClasses[kAttackClassCount] = {
	{ "CAttackDescription", 20, 0x49d880, &makeAttackDescription, "CStaticGameObject" },
	{ "CCloseAttackDescription", 96, 0x49d9a0, &makeCloseAttackDescription, "CAttackDescription" },
	{ "CRangedAttackDescription", 64, 0x49e490, &makeRangedAttackDescription, "CAttackDescription" }
};

// CAttackDescription slot 9 and 10, called by the scene
void CAttackDescription_vf9(CSerializable *description) {
	static_cast<CAttackDescription *>(description)->load();
}

void CAttackDescription_vf10(CSerializable *description) {
	static_cast<CAttackDescription *>(description)->unload();
}

const ClassInfo *CAttackDescription::getRuntimeClass() const {
	return &kAttackClasses[0];
}

// common_returnFalse_3args (49D990): the default of CAttackDescription_attack
int CAttackDescription::attack(int flags, WinPoint *pos, int phase) {
	return 0;
}

// MotionController_defReturn0_b (4FFA70)
int CAttackDescription::getMoveId(int flags) {
	return 0;
}

// nullsub_11 (4A1120)
int CAttackDescription::debugDraw(void *screen, WinPoint *offset) {
	return 0;
}

// common_returnTrue (4FBFF0)
int CAttackDescription::load() {
	return 1;
}

// nullsub_8 (4FD120)
void CAttackDescription::unload() {
}

// ---- CCloseAttackDescription ----

// CCloseAttackDescription_ctor (49DA30)
CCloseAttackDescription::CCloseAttackDescription() {
}

// CCloseAttackDescription_dtorBody (49DAB0)
CCloseAttackDescription::~CCloseAttackDescription() {
	for (uint i = 0; i < _leftPolys.size(); i++)
		delete _leftPolys[i];

	for (uint i = 0; i < _rightPolys.size(); i++)
		delete _rightPolys[i];

	delete _debugPoly;
}

const ClassInfo *CCloseAttackDescription::getRuntimeClass() const {
	return &kAttackClasses[1];
}

// CCloseAttackDescription_serialize (49DBB0)
int CCloseAttackDescription::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveLeft", _idMoveLeft);
	Serializable_int(node, save, "m_nIdMoveRight", _idMoveRight);
	Serializable_int(node, save, "m_nStartPhase", _startPhase);
	Serializable_int(node, save, "m_nAttackHitpoints", _attackHitpoints);
	Serializable_int(node, save, "m_dwTargetCatbits", _targetCatbits);
	Serializable_int(node, save, "m_dwSecondaryTargetCatbits", _secondaryCatbits);
	Serializable_int(node, save, "m_nSecondaryTargetAttackPhase", _secondaryPhase);
	Serializable_int(node, save, "m_nIdSound", _idSound);

	if (flag) {
		if (save) {
			Serializable_saveArray(node, "m_aLeftPolys", _leftPolys, flag);
			Serializable_saveArray(node, "m_aRightPolys", _rightPolys, flag);
		} else {
			Serializable_loadArray(node, "m_aLeftPolys", _leftPolys, flag);
			Serializable_loadArray(node, "m_aRightPolys", _rightPolys, flag);
		}
	}

	return 0;
}

// CCloseAttackDescription_getMoveId (49E0D0)
int CCloseAttackDescription::getMoveId(int flags) {
	return (flags & 1) ? _idMoveLeft : _idMoveRight;
}

// the original does not test the object, only objects of a scene with a body are in the rect
static CPhysicalObject *asPhysical(CGameObject *object) {
	if (!isKindOf(object, "CPhysicalObject"))
		return nullptr;

	return static_cast<CPhysicalObject *>(object);
}

// CCloseAttackDescription_attack (49E0F0)
int CCloseAttackDescription::attack(int flags, WinPoint *pos, int phase) {
	int result = 0;
	const bool secondary = _secondaryCatbits != 0 && phase == _secondaryPhase;

	delete _debugPoly;
	_debugPoly = nullptr;

	if (phase < _startPhase)
		return result;

	const uint index = phase - _startPhase;
	CSerializable *entry;

	if ((flags & 1) && index < _leftPolys.size())
		entry = _leftPolys[index];
	else if ((flags & 2) && index < _rightPolys.size())
		entry = _rightPolys[index];
	else
		return 0;

	CFloatPolygon *poly = static_cast<CFloatPolygon *>(entry);

	// guard: the polygon of the phase must be there
	if (!poly)
		return 0;

	poly->offset(*pos);

	Common::Array<CGameObject *> list;

	if (getCurrentSceneEntry()) {
		const WinRect rect = poly->_bounds.toRect();

		if (getCurrentScene()->findObjectsInRect(rect, &list, nullptr, nullptr)) {
			int best = 0;
			int bestDist = 2000;

			for (uint i = 0; i < list.size(); i++) {
				CPhysicalObject *object = asPhysical(list[i]);

				// guard: only the objects with a category have bits
				if (!object)
					continue;

				if (((secondary ? _secondaryCatbits : _targetCatbits) & object->_categoryBits) == 0)
					continue;

				const CFloatRect bounds(CVisibleObject_getRect(object));

				if (!poly->intersectsRect(bounds))
					continue;

				result = !secondary;

				if ((flags & 0x2000) || secondary) {
					hit(object);
				} else {
					int pt[2];

					object->getPosition(pt);

					WinPoint objectPos;

					objectPos.x = pt[0];
					objectPos.y = pt[1];

					const int dist = (int)(int64)dist2d(*pos, objectPos);

					if (dist < bestDist) {
						bestDist = dist;
						best = i;
					}
				}
			}

			if (!(flags & 0x2000) && result)
				hit(list[best]);
		}
	}

	if (getProject()->_debugFlag)
		_debugPoly = new CFloatPolygon(*poly);

	WinPoint back;

	back.x = -pos->x;
	back.y = -pos->y;

	poly->offset(back);

	return result;
}

// CCloseAttackDescription_hit (49E3D0)
void CCloseAttackDescription::hit(CGameObject *target) {
	Command cmd(target->getId(), 17, 103, 0, 0, 0, 1, 0, 0, 0);

	cmd._auxParam = _attackHitpoints;

	// guard: the target of a hit is an animated object
	CAnimatedObject *animated = isKindOf(target, "CAnimatedObject") ? static_cast<CAnimatedObject *>(target) : nullptr;

	// guard: a bullet deletes itself on the message; the original reads the freed object,
	// the port keeps its values
	const int x = animated ? (int)animated->_region._pos._x : 0;
	const int y = animated ? (int)animated->_region._pos._y : 0;
	const int queueId = animated ? animated->_queueId : 0;

	if (target->handleMessage(&cmd, 0) && animated) {
		CScene *scene = getCurrentScene();
		int volume = 0;
		int pan = 0;

		Scene_clampToViewport(scene, x, y, &volume, &pan);
		Scene_playSoundInQueue(scene, _idSound, 0, queueId, volume, pan);
	}
}

// CFloatPolygon_debugDraw (45B7E0)
static void debugDrawPolygon(const CFloatPolygon *poly, const WinPoint *offset) {
	for (uint i = 0; i + 1 < poly->_points.size(); i++) {
		const CFloatPoint *a = static_cast<const CFloatPoint *>(poly->_points[i]);
		const CFloatPoint *b = static_cast<const CFloatPoint *>(poly->_points[i + 1]);

		vrtLine(16711680, 0xFFFFFFFF, (int)(int64)((double)offset->x + a->_x), (int)(int64)((double)offset->y + a->_y),
				(int)(int64)((double)offset->x + b->_x), (int)(int64)((double)offset->y + b->_y));
	}
}

// CCloseAttackDescription_debugDraw (49E470)
int CCloseAttackDescription::debugDraw(void *screen, WinPoint *offset) {
	if (_debugPoly)
		debugDrawPolygon(_debugPoly, offset);

	return 0;
}

// ---- CRangedAttackDescription ----

// CRangedAttackDescription_ctor (49E530)
CRangedAttackDescription::CRangedAttackDescription() {
}

// CRangedAttackDescription_dtorBody (49E590)
CRangedAttackDescription::~CRangedAttackDescription() {
	for (uint i = 0; i < _bullets.size(); i++)
		delete _bullets[i];
}

const ClassInfo *CRangedAttackDescription::getRuntimeClass() const {
	return &kAttackClasses[2];
}

// CRangedAttackDescription_serialize (49E650)
int CRangedAttackDescription::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nShootPhase", _shootPhase);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aBullets", _bullets, flag);
		else
			Serializable_loadArray(node, "m_aBullets", _bullets, flag);
	}

	if (save) {
		Serializable_saveIntArray(node, "m_aMovements", _movements);

		return 0;
	}

	GameVar *ids = Serializable_findMember(node, "m_aMovements");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_movements.push_back(Popovich::GameVar_getAttrInt(child, "nId"));
	}

	return 0;
}

// CRangedAttackDescription_isShootPhase (49EC50)
bool CRangedAttackDescription::isShootPhase(int phase) const {
	return phase == _shootPhase;
}

// CRangedAttackDescription_cloneBullet (49EC70)
CSerializable *CRangedAttackDescription::cloneBullet(int index) {
	// guard: the index of a template must be in the array
	if (index < 0 || (uint)index >= _bullets.size())
		return nullptr;

	CBullet *source = static_cast<CBullet *>(_bullets[index]);
	CBullet *bullet = static_cast<CBullet *>(createObject(source->getRuntimeClass()->name));

	// guard: the class of the template must be known
	if (bullet)
		bullet->assign(source);

	return bullet;
}

// CRangedAttackDescription_attack (49EA00)
int CRangedAttackDescription::attack(int flags, WinPoint *pos, int phase) {
	if (!isShootPhase(phase))
		return 0;

	Common::Array<CSerializable *> clones;
	int base = 0;

	if (flags & 2)
		base = 3;

	if (flags & 0x10)
		clones.push_back(cloneBullet(base));

	if (flags & 0x20)
		clones.push_back(cloneBullet(base + 1));

	if (flags & 0x40)
		clones.push_back(cloneBullet(base + 2));

	for (uint i = 0; i < clones.size(); i++) {
		CBullet *bullet = static_cast<CBullet *>(clones[i]);

		// guard: the template of the clone was not there
		if (!bullet)
			continue;

		const int x = pos->x + bullet->_startOfsX;
		const int y = pos->y + bullet->_startOfsY;

		bullet->setPosition(x, y);
		bullet->_startX = x;
		bullet->_startY = y;
		bullet->_region.setPos(x, y);

		if (isKindOf(bullet, "CMegaBullet")) {
			int mode = 0;

			if (flags & 0x100)
				mode = 1;

			if (flags & 0x200)
				mode |= 2;

			static_cast<CMegaBullet *>(bullet)->setFlags(mode);
		}

		getCurrentScene()->addChild(bullet);
	}

	return 1;
}

// guard: the six movements must be there
static int movementAt(const Common::Array<int> &movements, uint index) {
	return index < movements.size() ? movements[index] : 0;
}

// CRangedAttackDescription_getMoveId (49EBD0)
int CRangedAttackDescription::getMoveId(int flags) {
	if (!(flags & 0x10)) {
		if (flags & 0x20) {
			if (flags & 1)
				return movementAt(_movements, 2);

			if (flags & 2)
				return movementAt(_movements, 3);
		} else if (flags & 0x40) {
			if (flags & 1)
				return movementAt(_movements, 4);

			if (flags & 2)
				return movementAt(_movements, 5);
		}
	}

	return movementAt(_movements, (flags & 1) ? 0 : 1);
}

// CRangedAttackDescription_vf9 (49ECA0): every template is loaded, also after one that failed
int CRangedAttackDescription::load() {
	int result = 1;

	for (uint i = 0; i < _bullets.size(); i++) {
		if (!static_cast<CBullet *>(_bullets[i])->load())
			result = 0;
	}

	return result;
}

// CRangedAttackDescription_unload (49ECE0)
void CRangedAttackDescription::unload() {
	for (uint i = 0; i < _bullets.size(); i++)
		static_cast<CBullet *>(_bullets[i])->unload();
}

} // End of namespace Vladimir

} // End of namespace NGI
