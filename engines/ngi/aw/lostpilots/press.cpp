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

// CPress and CPressPart: the two jaws of a press and the controller

namespace NGI {

namespace Lostpilots {

// the scale of the physics world: 70 pixels per metre
static const double kPixelToMeter = 1.0 / 70.0;

// the message kind of the objects
enum {
	kMsgObject = 17
};

// ---- CPressPart ----

// PressPart_serialize (486CB0)
int CPressPart::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nMaxExtend", _maxExtend);
	Serializable_float(node, save, "m_fVelocity", _velocity);
	Serializable_int(node, save, "m_nIdSnd", _idSnd);
	Serializable_int(node, save, "m_nRasedX", _rasedX);
	Serializable_int(node, save, "m_fSliderOfs", _sliderOfs);

	return 0;
}

// PressPart_attachBody (486E10)
int CPressPart::attachBody(PhysWorld *world) {
	if (!CPhysicalObject::attachBody(world))
		return 0;

	_extendLength = (float)((double)_maxExtend * kPixelToMeter);
	_slider = odeJointCreateSlider(world, nullptr);
	odeJointAttach(_slider, _body, nullptr);
	odeJointSetSliderAxis(_slider, 1.0, 0.0, 0.0);

	LPPoint origin;

	Region_getOrigin(&_region, &origin);
	_sliderOfs = (float)(((double)_rasedX - origin.x) * kPixelToMeter);

	if (_maxExtend < 0) {
		odeJointSetSliderParam(_slider, kParamLoStop, (double)_sliderOfs + _extendLength);
		odeJointSetSliderParam(_slider, kParamHiStop, _sliderOfs);
	} else {
		odeJointSetSliderParam(_slider, kParamLoStop, _sliderOfs);
		odeJointSetSliderParam(_slider, kParamHiStop, (double)_sliderOfs + _extendLength);
	}

	odeJointSetSliderParam(_slider, kParamFMax, 100.0);

	if (_sliderOfs != 0.0f)
		extend();

	return 1;
}

// PressPart_extend (486F70)
void CPressPart::extend() {
	const double speed = fabs((double)_velocity);

	if (_maxExtend <= 0)
		odeJointSetSliderParam(_slider, kParamVel, -speed);
	else
		odeJointSetSliderParam(_slider, kParamVel, speed);
}

// PressPart_retract (486FC0)
void CPressPart::retract() {
	const double speed = fabs((double)_velocity);

	if (_maxExtend <= 0)
		odeJointSetSliderParam(_slider, kParamVel, speed);
	else
		odeJointSetSliderParam(_slider, kParamVel, -speed);

	if (_idSnd != 0)
		startSound(_idSnd, 0);
}

// PressPart_isExtended (487020)
bool CPressPart::isExtended() {
	return fabs(odeBodyGetLinearVel(_body)[0]) < 0.20000000298023224
		&& (int)_extendLength == (int)(odeJointGetSliderPosition(_slider) - _sliderOfs);
}

// PressPart_isRetracted (487080)
bool CPressPart::isRetracted() {
	return fabs(odeBodyGetLinearVel(_body)[0]) < 0.20000000298023224
		&& (int)(odeJointGetSliderPosition(_slider) - _sliderOfs) == 0;
}

// PressPart_onContact (4870D0)
int CPressPart::onContact(CCollision *info) {
	CPhysicalObject *other = static_cast<CPhysicalObject *>(info->_other);

	if (other->_categoryBits & 2) {
		const WinRect theirs = CVisibleObject_getRect(other);
		const WinRect mine = CVisibleObject_getRect(this);

		if ((theirs.top >= mine.top || theirs.bottom - mine.top >= 10) && (theirs.bottom <= mine.bottom || mine.bottom - theirs.top >= 10))
			_squeezedId = StaticGameObject_getId(other);
	}

	return 0;
}

// PressPart_update (4871A0)
int CPressPart::update(int ms) {
	CAnimatedObject::update(ms);
	_squeezedId = 0;

	return 0;
}

// ---- CPress ----

// Press_serialize (4872D0)
int CPress::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdLeftPart", _idLeftPart);
	Serializable_int(node, save, "m_nIdRightPart", _idRightPart);
	Serializable_int(node, save, "m_nIdLinkedPress", _idLinkedPress);
	Serializable_int(node, save, "m_nDelayExtended", _delayExtended);
	Serializable_int(node, save, "m_nDelayRaised", _delayRaised);

	return _delayRaised;
}

// Press_postLoad (487420)
int CPress::postLoad() {
	if (!CGameObject::postLoad())
		return 0;

	CGameObject *left = Scene_getChildById(getCurrentScene(), _idLeftPart);

	if (!left || !isKindOf(left, "CPressPart"))
		return 0;

	_leftPart = static_cast<CPressPart *>(left);

	CGameObject *right = Scene_getChildById(getCurrentScene(), _idRightPart);

	if (!right || !isKindOf(right, "CPressPart"))
		return 0;

	_rightPart = static_cast<CPressPart *>(right);

	return 1;
}

// Press_onMessage (4874A0)
int CPress::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 100 || StaticGameObject_getId(this) != (msg->_parentId & 0xFFFF))
		return 0;

	_trigger = 1;

	return 1;
}

// Press_update (4874E0)
int CPress::update(int ms) {
	const int squeezed = _leftPart->_squeezedId;

	if (squeezed != 0 && _rightPart->_squeezedId == squeezed) {
		CGameObject *victim = getCurrentScene()->findActiveObjectById(squeezed);

		if (victim && g_ngi->_gameVersion >= 200605) {
			// CPress_update (49A060): the hit goes through the message 17 / 103
			Command cmd;

			cmd._cmd = 17;
			cmd._messageNum = 103;
			cmd._auxParam = 10;
			cmd._invId = 5;
			victim->handleMessage(&cmd, 0);
		} else if (victim) {
			static_cast<CPhysicalObject *>(victim)->takeDamage(10, 5);
		}
	}

	if (_counter <= 0) {
		if (bothExtended()) {
			if ((_idLinkedPress != 0 && _trigger == 0) || (_trigger = 0, _counter = _delayExtended, _idLinkedPress != 0))
				postLinkedMessage();
		} else if (bothRetracted()) {
			_counter = _delayRaised;
		}
	} else {
		_counter -= ms;

		if (_counter <= 0) {
			if (bothExtended()) {
				_leftPart->retract();
				_rightPart->retract();
			} else if (bothRetracted()) {
				_leftPart->extend();
				_rightPart->extend();
			}
		}
	}

	return 0;
}

// Press_bothExtended (487600)
bool CPress::bothExtended() {
	return _leftPart->isExtended() && _rightPart->isExtended();
}

// Press_bothRetracted (487630)
bool CPress::bothRetracted() {
	return _leftPart->isRetracted() && _rightPart->isRetracted();
}

// Press_postLinkedMessage (487660)
void CPress::postLinkedMessage() {
	Command *cmd = new Command();

	cmd->_cmd = kMsgObject;
	cmd->_messageNum = 100;
	cmd->_parentId = (cmd->_parentId & ~0xFFFF) | (_idLinkedPress & 0xFFFF);
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

} // End of namespace Lostpilots

} // End of namespace NGI
