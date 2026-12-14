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
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

// CAwBalance: the seesaw of two platforms, a lever and the lamps

namespace NGI {

namespace Lostpilots {

// the scale of the physics world: 70 pixels per metre
static const double kPixelToMeter = 1.0 / 70.0;

// dbl_4F8378: the travel of the platform in metres
static const double kBalanceTravel = 1.4285714285714286;

// the body of a scene object
static PhysBody *bodyOf(CPhysicalObject *object) {
	return object->_body;
}

// the hinge between two bodies, its anchor in metres
static void createHinge(PhysBody *first, PhysBody *second, double x, double y) {
	PhysJoint *joint = odeJointCreateHinge(getCurrentScene()->_world, nullptr);

	odeJointAttach(joint, first, second);
	odeJointSetHingeAnchor(joint, x, y, 0.0);
	odeJointSetHingeAxis(joint, 0.0, 0.0, 1.0);
}

// the limit of the slider: -1 or +1 with the data parameters, else the travel around the middle
static double sliderLimit(int sliderParams, float middle, double offset, PhysGeom *geom, double fixed) {
	if (sliderParams != 0)
		return fixed;

	return ((double)middle + offset) - odeGeomGetPosition(geom)[1];
}

// CAwBalance_vf5 (473520)
int CAwBalance::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdLeftPlatform", _idLeftPlatform);
	Serializable_int(node, save, "m_nIdRightPlatform", _idRightPlatform);
	Serializable_int(node, save, "m_nIdLever", _idLever);
	Serializable_int(node, save, "m_nIdLeft", _idLeft);
	Serializable_int(node, save, "m_nIdRight", _idRight);
	Serializable_float(node, save, "m_fBalanceFriction", _balanceFriction);
	Serializable_float(node, save, "m_fK", _k);
	Serializable_float(node, save, "m_fMass", _mass);
	Serializable_float(node, save, "m_fMinSpeed", _minSpeed);
	Serializable_float(node, save, "m_fStopERP", _stopERP);
	Serializable_float(node, save, "m_fStopCFM", _stopCFM);
	Serializable_int(node, save, "m_bSliderParamsUsed", _sliderParamsUsed);
	Serializable_int(node, save, "m_dwBalanceFlags", _balanceFlags);

	if (flag) {
		if (save) {
			Serializable_saveMember(node, "m_BlLight", &_blLight, flag);
			Serializable_saveMember(node, "m_Arrow", &_arrow, flag);
			Serializable_saveArray(node, "m_aLamps", _lamps, flag);
		} else {
			Serializable_loadMember(node, "m_BlLight", &_blLight, flag);
			Serializable_loadMember(node, "m_Arrow", &_arrow, flag);
			Serializable_loadArray(node, "m_aLamps", _lamps, flag);
		}
	}

	Serializable_int(node, save, "m_nIdSnd", _idSnd);

	if (_balanceFriction == 0.0f)
		_balanceFriction = 0.99f;

	if (_mass == 0.0f)
		_mass = 1.0f;

	return 0;
}

// CAwBalance_vf8 (473C90)
int CAwBalance::update(int ms) {
	WinPoint pos;

	_leftPlatform->getPosition(&pos);
	_leftDelta = _centerY - pos.y;
	_rightPlatform->getPosition(&pos);

	const double leftForce = (double)_leftDelta * _k;

	_rightDelta = _centerY - pos.y;
	_leftPlatform->setForce(LPPoint{0.0, leftForce, 0.0});
	_rightPlatform->setForce(LPPoint{0.0, (double)_rightDelta * _k, 0.0});

	if (_balanceFlags & 1)
		_blLight.update(ms);

	updateLeverFrame();
	updateContacts();

	return CPhysicalObject::update(ms);
}

// CAwBalance_dampPlatform (473DD0)
void CAwBalance::dampPlatform(CPhysicalObject *platform) {
	const double vy = odeBodyGetLinearVel(bodyOf(platform))[1];

	if (_minSpeed > fabs(vy))
		odeBodySetLinearVel(bodyOf(platform), 0.0, 0.0, 0.0);
	else
		odeBodySetLinearVel(bodyOf(platform), 0.0, _balanceFriction * vy, 0.0);
}

// CAwBalance_updateSound (473E50)
void CAwBalance::updateSound() {
	const double speed = fabs(odeBodyGetLinearVel(bodyOf(_leftPlatform))[1]);
	const bool slow = speed <= 0.1;

	if (_balanceFlags & 1) {
		if (slow) {
			_balanceFlags &= ~1;
			runQueue();
		}
	} else if (!slow) {
		startSound(_idSnd, 1);
		_balanceFlags |= 1;
	}
}

// CAwBalance_vf23 (473EC0)
int CAwBalance::afterMove(int ms) {
	dampPlatform(_leftPlatform);
	dampPlatform(_rightPlatform);
	updateSound();

	return CPhysicalObject::afterMove(ms);
}

// CAwBalance_setPlatformMass (473F00)
void CAwBalance::setPlatformMass(PhysBody *body) {
	PhysMass m;

	odeBodySetGravityMode(body, 0);
	odeMassSetZero(&m);
	odeMassSetParameters(&m, (double)_mass, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
	odeBodySetMass(body, &m);
}

// CAwBalance_setJointParams (473F90)
void CAwBalance::setJointParams(PhysJoint *joint) {
	odeJointSetSliderParam(joint, kParamStopERP, _stopERP);
	odeJointSetSliderParam(joint, kParamStopCFM, _stopCFM);
	odeJointSetSliderParam(joint, kParamBounce, 0.0);
}

// CAwBalance_vf13 (473FE0)
int CAwBalance::postLoad() {
	CScene *scene = getCurrentScene();

	_leftPlatform = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _idLeftPlatform));
	setPlatformMass(bodyOf(_leftPlatform));
	_rightPlatform = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _idRightPlatform));
	setPlatformMass(bodyOf(_rightPlatform));
	_lever = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _idLever));
	setPlatformMass(bodyOf(_lever));
	_left = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _idLeft));
	setPlatformMass(bodyOf(_left));
	_right = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _idRight));
	setPlatformMass(bodyOf(_right));

	WinPoint pos;

	_leftPlatform->getPosition(&pos);
	createHinge(bodyOf(_leftPlatform), bodyOf(_left), pos.x * kPixelToMeter, pos.y * kPixelToMeter);

	_lever->getPosition(&pos);
	createHinge(bodyOf(_lever), nullptr, pos.x * kPixelToMeter, pos.y * kPixelToMeter);

	_rightPlatform->getPosition(&pos);
	createHinge(bodyOf(_rightPlatform), bodyOf(_right), pos.x * kPixelToMeter, pos.y * kPixelToMeter);

	_left->getPosition(&pos);
	createHinge(bodyOf(_left), bodyOf(_lever), pos.x * kPixelToMeter, CVisibleObject_getRect(_left).top * kPixelToMeter);

	_right->getPosition(&pos);
	createHinge(bodyOf(_right), bodyOf(_lever), pos.x * kPixelToMeter, CVisibleObject_getRect(_right).top * kPixelToMeter);

	_leftSlider = odeJointCreateSlider(getCurrentScene()->_world, nullptr);
	odeJointAttach(_leftSlider, bodyOf(_leftPlatform), nullptr);
	odeJointSetSliderAxis(_leftSlider, 0.0, 1.0, 0.0);

	PhysJoint *rightSlider = odeJointCreateSlider(getCurrentScene()->_world, nullptr);

	odeJointAttach(rightSlider, bodyOf(_rightPlatform), nullptr);
	odeJointSetSliderAxis(rightSlider, 0.0, 1.0, 0.0);

	PhysGeom *leftGeom = _leftPlatform->_geom;
	PhysGeom *rightGeom = _rightPlatform->_geom;
	const float middle = (float)((odeGeomGetPosition(rightGeom)[1] + odeGeomGetPosition(leftGeom)[1]) * 0.5);

	odeJointSetSliderParam(_leftSlider, kParamLoStop, sliderLimit(_sliderParamsUsed, middle, -kBalanceTravel, leftGeom, -1.0));
	odeJointSetSliderParam(_leftSlider, kParamHiStop, sliderLimit(_sliderParamsUsed, middle, kBalanceTravel, leftGeom, 1.0));
	setJointParams(_leftSlider);

	if (_sliderParamsUsed != 0) {
		odeJointSetSliderParam(rightSlider, kParamLoStop, -1.0);
		odeJointSetSliderParam(rightSlider, kParamHiStop, 1.0);
		setJointParams(rightSlider);
	}

	const double scaled = (double)middle * 70.0;

	_centerY = (int)(int64)(scaled + (scaled < 0.0 ? -0.5 : 0.5));
	_blLight.postLoad();
	_arrow.postLoad();

	return CAnimatedObject::postLoad();
}

// CAwBalance_vf9 (474620)
int CAwBalance::debugDraw(void *screen, WinPoint *offset) {
	if (_leftPlatform) {
		WinPoint pos;

		_leftPlatform->getPosition(&pos);

		const Common::String text = Common::String::format("m_fK = %f", (double)_k);

		drawText(text.c_str(), pos.x + offset->x, offset->y + _centerY);
	}

	return CPhysicalObject::debugDraw(screen, offset);
}

// CAwBalance_vf16 (4746A0)
int CAwBalance::load() {
	_blLight.load();
	_arrow.load();

	for (uint i = 0; i < _lamps.size(); i++)
		static_cast<CAnimatedObject *>(_lamps[i])->load();

	return CAnimatedObject::load();
}

// CAwBalance_vf17 (474700)
int CAwBalance::unload() {
	CVisibleObject::unload();
	_blLight.unload();
	_arrow.unload();

	for (uint i = 0; i < _lamps.size(); i++)
		static_cast<CAnimatedObject *>(_lamps[i])->unload();

	return _lamps.size();
}

// CAwBalance_vf18 (474750)
int CAwBalance::draw(void *screen, const WinPoint *offset) {
	CPhysicalObject::draw(screen, offset);

	if (_balanceFlags & 1)
		_blLight.draw(screen, offset);

	_arrow.draw(screen, offset);

	for (int i = 0; i < _litLamps; i++)
		static_cast<CAnimatedObject *>(_lamps[i])->draw(screen, offset);

	return _litLamps;
}

// CAwBalance_updateLeverFrame (4747D0)
void CAwBalance::updateLeverFrame() {
	const double frame = fabs((100.0 - odeJointGetSliderPosition(_leftSlider) * 70.0) * 0.005 * 6.0);

	_arrow.setFrame((int)(int64)frame);
}

// CAwBalance_updateContacts (474810)
void CAwBalance::updateContacts() {
	WinRect rect = CVisibleObject_getRect(_leftPlatform);

	rect.top -= 45;
	_litLamps = Scene_raycastCount(getCurrentScene(), rect, "CHero");

	rect = CVisibleObject_getRect(_rightPlatform);
	rect.top -= 45;
	_litLamps += Scene_raycastCount(getCurrentScene(), rect, "CHero");

	if (_litLamps > (int)_lamps.size())
		_litLamps = _lamps.size();
}

} // End of namespace Lostpilots

} // End of namespace NGI
