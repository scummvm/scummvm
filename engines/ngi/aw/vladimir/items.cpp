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
#include "ngi/aw/vladimir/items.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

template<class T>
static CSerializable *make() {
	return new T();
}

const ClassInfo kAwInvBonusClass = {
	"CAwInvBonus", 728, 0x47B450, &make<CAwInvBonus>, "CAwInvItem"
};

const ClassInfo kAwMovingKillerClass = {
	"CAwMovingKiller", 512, 0x487650, &make<CAwMovingKiller>, "CAwCylinderKiller"
};

// ---- CAwInvBonus ----

// CAwInvBonus_ctor (47B4E0)
CAwInvBonus::CAwInvBonus() {
}

// CAwInvBonus_copyCtor (47B560)
CAwInvBonus::CAwInvBonus(const CAwInvBonus &src) : CAwInvItem(src), _delay(src._delay), _maxDelay(src._maxDelay) {
	_vis.assign(src._vis);
}

const ClassInfo *CAwInvBonus::getRuntimeClass() const {
	return &kAwInvBonusClass;
}

// CAwInvBonus_getCharges (47B640)
int CAwInvBonus::getCharges() const {
	if (_delay <= 0)
		return 0;

	if (_delay == 30000)
		return 1;

	return _delay / 30000 + 1;
}

// CAwInvBonus_vf5 (47B670)
int CAwInvBonus::serialize(GameVar *node, int save, int flag) {
	CAwInvItem::serialize(node, save, flag);

	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_nMaxDelay", _maxDelay);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Vis", &_vis, flag, "CCounter");
		else
			Serializable_loadMember(node, "m_Vis", &_vis, flag);
	}

	return _maxDelay;
}

// CAwInvBonus_vf9 (47B7B0)
int CAwInvBonus::postLoadCounter() {
	return _vis.postLoad();
}

// CAwInvBonus_vf7 (47B7C0)
void CAwInvBonus::loadImages() {
	CAwInvItem::loadImages();
	_vis.load();
}

// CAwInvBonus_vf8 (47B7E0)
void CAwInvBonus::freeImages() {
	CAwInvItem::freeImages();
	_vis.unload();
}

// CAwInvBonus_vf6 (47B800)
int CAwInvBonus::startMove(void *surface, int x, int y) {
	const int result = CAwInvItem::startMove(surface, x, y);
	WinPoint zero;

	zero.x = 0;
	zero.y = 0;

	_vis._region._pos._z = 0;
	_vis._region._pos._x = (double)(x + 30);
	_vis._region._pos._y = (double)(y + 75);

	_vis.setProgress((float)((double)(_maxDelay - _delay) / (double)_maxDelay));
	_vis.draw(surface, &zero);

	return result;
}

// CAwInvBonus_decDelay (47B8A0)
void CAwInvBonus::decDelay(int ms) {
	_delay -= ms;

	if (_delay < 10000)
		warnTick();
}

// CAwInvBonus_isExpired (47B8D0)
bool CAwInvBonus::isExpired() const {
	return _delay <= 0;
}

// CAwInvBonus_warnTick (47B8E0): the original draws a random number for an empty function
void CAwInvBonus::warnTick() {
	g_ngi->_rnd.getRandomNumber(32767);
}

// CAwInvBonus_addDelay (47B910)
void CAwInvBonus::addDelay(const CAwInvBonus *other) {
	_delay += other->_delay;
	_maxDelay = _delay;
}

// ---- CAwMovingKiller ----

// 4876E0 (the IDB name is CSlugaLine_ctor)
CAwMovingKiller::CAwMovingKiller() {
}

// 487790 (the IDB name is CSlugaLine_ctorCopy)
CAwMovingKiller::CAwMovingKiller(const CAwMovingKiller &src) : CAwCylinderKiller(src), _idMoveLeft(src._idMoveLeft),
		_idMoveRight(src._idMoveRight), _rollingForce(src._rollingForce) {
}

const ClassInfo *CAwMovingKiller::getRuntimeClass() const {
	return &kAwMovingKillerClass;
}

// 487710 (the IDB name is CLoc3Sniper_clone)
CGameObject *CAwMovingKiller::clone() {
	return new CAwMovingKiller(*this);
}

// CAwMovingKiller_serialize (487870)
int CAwMovingKiller::serialize(GameVar *node, int save, int flag) {
	CAwContactKiller::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveLeft", _idMoveLeft);
	Serializable_int(node, save, "m_nIdMoveRight", _idMoveRight);
	Serializable_float(node, save, "m_fRollingForce", _rollingForce);

	return 0;
}

// CAwMovingKiller_postLoad (487950)
int CAwMovingKiller::postLoad() {
	if (!CAwContactKiller::postLoad())
		return 0;

	LPPoint force = getForce();

	if (force.x == 0.0) {
		force.x = (double)_rollingForce;
		setForce(force);
	}

	if (force.x > 0.0)
		startMovement(_idMoveRight);
	else if (force.x < 0.0)
		startMovement(_idMoveLeft);

	return 1;
}

// CAwMovingKiller_canHit (4879D0)
bool CAwMovingKiller::canHit(CGameObject *other) {
	CScene *scene = getCurrentScene();

	if (CVladimirScene_getLayer(scene, other) != CVladimirScene_getLayer(scene, this))
		return false;

	WinPoint pos;
	WinRect rect;

	getPosition(&pos);
	static_cast<CVisibleObject *>(other)->getRect(&rect);

	if (pos.y > rect.bottom)
		return false;

	WinPoint otherPos;

	other->getPosition(&otherPos);
	getRect(&rect);

	if (rect.bottom < otherPos.y)
		return true;

	const double velocity = odeBodyGetLinearVel(_body)[0];

	if (velocity < 0.0) {
		other->getPosition(&otherPos);
		getRect(&rect);

		if (rect.left > otherPos.x)
			return true;
	}

	if (odeBodyGetLinearVel(_body)[0] > 0.0) {
		getRect(&rect);
		other->getPosition(&otherPos);

		if (rect.right < otherPos.x)
			return true;
	}

	return false;
}

// MassiveBullet_dropJointsTo (45E150): the joints of the body that touch the other body
static int dropJointsTo(PhysBody *body, PhysBody *other) {
	int i = 0;

	while (i < odeBodyGetNumJoints(body)) {
		PhysJoint *joint = odeBodyGetJoint(body, i);

		if (odeJointGetBody(joint, 0) == other || odeJointGetBody(joint, 1) == other) {
			odeJointAttach(joint, nullptr, nullptr);
			i--;
		}

		i++;
	}

	return odeBodyGetNumJoints(body);
}

// CAwMovingKiller_onContact (487B00)
int CAwMovingKiller::onContact(CCollision *info) {
	CPhysicalObject *other = static_cast<CPhysicalObject *>(info->_other);
	const int category = other->_categoryBits;

	if (category == 2 || category == 4) {
		if (canHit(other))
			return CAwContactKiller::onContact(info);

		return dropJointsTo(_body, other->_body);
	}

	return category;
}

// CAwMovingKiller_onRemove (4877E0)
int CAwMovingKiller::onRemove() {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = 116;
	cmd->_param = _id;
	cmd->_excFlags |= 2;
	cmd->postMessage();

	return 1;
}

} // End of namespace Vladimir

} // End of namespace NGI
