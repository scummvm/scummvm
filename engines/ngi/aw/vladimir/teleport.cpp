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
#include "ngi/aw/vladimir/bosses.h"
#include "ngi/aw/vladimir/framework.h"

// CRessurectFire and CEvilTeleportController: the effects of the boss Kurya

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeRessurectFire() {
	return new CRessurectFire();
}

static CSerializable *makeEvilTeleportController() {
	return new CEvilTeleportController();
}

// the class records (CreateObject 4133F0 and 40C4C0)
const ClassInfo kRessurectFireClass = {
	"CRessurectFire", 328, 0x4133f0, &makeRessurectFire, "CAnimatedObject"
};

const ClassInfo kEvilTeleportControllerClass = {
	"CEvilTeleportController", 608, 0x40c4c0, &makeEvilTeleportController, "CAnimatedObject"
};

// ---- CRessurectFire ----

// CRessurectFire_ctor (413490)
CRessurectFire::CRessurectFire() {
}

// CRessurectFire_copyCtor (413530)
CRessurectFire::CRessurectFire(const CRessurectFire &src) : CAnimatedObject(src) {
}

const ClassInfo *CRessurectFire::getRuntimeClass() const {
	return &kRessurectFireClass;
}

// CRessurectFire_clone (4134B0)
CGameObject *CRessurectFire::clone() {
	return new CRessurectFire(*this);
}

// ---- CEvilTeleportController ----

// CEvilTeleportController_ctor (40C550)
CEvilTeleportController::CEvilTeleportController() {
}

const ClassInfo *CEvilTeleportController::getRuntimeClass() const {
	return &kEvilTeleportControllerClass;
}

// CEvilTeleportController_vf5 (40C640)
int CEvilTeleportController::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nAttackHeroDelayMax", _attackHeroDelayMax);
	Serializable_int(node, save, "m_dwLinkedFireDoors", _linkedFireDoors);
	Serializable_float(node, save, "m_fAlphaVel", _alphaVel);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_rgnTeleport", &_rgnTeleport, flag, "CRegion");
		else
			Serializable_loadMember(node, "m_rgnTeleport", &_rgnTeleport, flag);
	}

	return 0;
}

// CEvilTeleportController_vf14 (40C8A0)
int CEvilTeleportController::postLoad() {
	_unusedReset = 0;
	_state = kClosed;
	_hurtDelay = _attackHeroDelayMax;
	_doorLeft = nullptr;
	_doorRight = nullptr;

	CScene *scene = getCurrentScene();

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *child = scene->_children[i];

		if (!isKindOf(child, "CDxAnimatedObject") || child->getId() != _linkedFireDoors)
			continue;

		if (child->_name == "DxEvilDoorLeft")
			_doorLeft = static_cast<CDxAnimatedObject *>(child);

		if (child->_name == "DxEvilDoorRight")
			_doorRight = static_cast<CDxAnimatedObject *>(child);
	}

	return _doorLeft && _doorRight;
}

// CEvilTeleportController_setAlpha (40C7C0)
void CEvilTeleportController::setAlpha(float alpha) {
	_alpha = alpha;

	if (_doorLeft)
		_doorLeft->setAlpha(alpha);

	if (_doorRight)
		_doorRight->setAlpha(alpha);
}

// CEvilTeleportController_setDoorsPos (40C850)
void CEvilTeleportController::setDoorsPos(int x, int y) {
	if (_doorLeft)
		_doorLeft->setPosition(x, y);

	if (_doorRight)
		_doorRight->setPosition(x, y);
}

// CEvilTeleportController_open (40C800)
void CEvilTeleportController::open(int x, int y) {
	setAlpha(0.0f);
	setDoorsPos(x, y);
	_state = kFadeIn;
}

// CEvilTeleportController_close (40C830)
void CEvilTeleportController::close() {
	setAlpha(1.0f);
	_state = kFadeOut;
}

// CEvilTeleportController_isFullyOpen (40C890)
bool CEvilTeleportController::isFullyOpen() const {
	return _state == kOpen;
}

// CEvilTeleportController_vf9 (40C9F0)
int CEvilTeleportController::update(int ms) {
	CScene *scene = getCurrentScene();
	CGameObject *hero = scene ? Scene_getCurrentHero(scene) : nullptr;

	switch (_state) {
	case kFadeIn:
		if (_alpha < 1.0f) {
			const double alpha = _alphaVel + _alpha;

			_alpha = alpha;

			if (alpha > 1.0)
				_alpha = 1.0f;

			setAlpha(_alpha);
		} else {
			_state = kOpen;
		}

		break;

	case kOpen:
		if (hero) {
			WinRect rect;

			static_cast<CVisibleObject *>(hero)->getRect(&rect);

			if (_rgnTeleport.intersectsRect(rect)) {
				if (--_hurtDelay <= 0) {
					static_cast<CPhysicalObject *>(hero)->takeDamage(1, 1);
					_hurtDelay = _attackHeroDelayMax;
				}

				break;
			}
		}

		_hurtDelay = _attackHeroDelayMax;
		break;

	case kFadeOut:
		if (_alpha > 0.0f) {
			const double alpha = _alpha - _alphaVel;

			_alpha = alpha;

			if (alpha < 0.0)
				_alpha = 0.0f;

			setAlpha(_alpha);
		} else {
			setPosition(10, 10);
			_state = kClosed;
		}

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
