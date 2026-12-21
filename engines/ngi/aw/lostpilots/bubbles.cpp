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

// CBubblePlatform and CBubbleSource: the bubbles that carry the hero

namespace NGI {

namespace Lostpilots {

// ---- CBubblePlatform ----

// BubblePlatform_serialize (4850F0)
int CBubblePlatform::serialize(GameVar *node, int save, int flag) {
	CLine::serialize(node, save, flag);

	Serializable_int(node, save, "m_nTimeLeft", _timeLeft);
	Serializable_int(node, save, "m_nIdSndCycled", _idSndCycled);
	Serializable_int(node, save, "m_nIdSndStart", _idSndStart);
	Serializable_int(node, save, "m_nIdSndEnd", _idSndEnd);

	return _idSndEnd;
}

// BubblePlatform_attachBody (485200)
int CBubblePlatform::attachBody(PhysWorld *world) {
	if (!CLine::attachBody(world))
		return 0;

	_slider = odeJointCreateSlider(world, nullptr);
	odeJointAttach(_slider, _body, nullptr);
	odeJointSetSliderAxis(_slider, 0.0, 1.0, 0.0);
	odeJointSetSliderParam(_slider, kParamFMax, 1000.0);
	odeJointSetSliderParam(_slider, kParamVel, _curState._vel.y);

	return 1;
}

// BubblePlatform_postLoad (4852A0)
int CBubblePlatform::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_offY = 10;
	startSound(_idSndStart, 0);
	startSound(_idSndCycled, 1);

	return 1;
}

// BubblePlatform_restartSound (4852F0)
int CBubblePlatform::restartSound() {
	runQueue();

	return startSound(_idSndCycled, 1);
}

// BubblePlatform_update (485310)
int CBubblePlatform::update(int ms) {
	CLine::update(ms);
	_timeLeft -= ms;

	if (_timeLeft < 0) {
		runQueue();
		startSound(_idSndEnd, 0);
		removeFromProject();
	}

	return _timeLeft;
}

// ---- CBubbleSource ----

// BubbleSource_serialize (4854E0)
int CBubbleSource::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nMaxDelay", _maxDelay);
	Serializable_int(node, save, "m_nMinDelay", _minDelay);
	Serializable_int(node, save, "m_nCurDelay", _curDelay);
	Serializable_int(node, save, "m_dwStateFlags", _stateFlags);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Platform", &_platform, flag);
		else
			Serializable_loadMember(node, "m_Platform", &_platform, flag);
	}

	return 0;
}

// BubbleSource_update (485690)
int CBubbleSource::update(int ms) {
	CAnimatedObject::update(ms);

	if (_curDelay > 0) {
		_curDelay -= ms;

		return _curDelay;
	}

	if (_stateFlags & 1) {
		_stateFlags = (_stateFlags & ~3) | 2;
		_curDelay = _platform._timeLeft;
		Scene_addChild(getCurrentScene(), new CBubblePlatform(_platform));
	} else if (_stateFlags & 2) {
		_stateFlags = (_stateFlags & ~3) | 1;
		_curDelay = randomRange(_maxDelay, _minDelay);
	}

	return _curDelay;
}

// BubbleSource_drawDebug (4857B0)
int CBubbleSource::debugDraw(void *screen, WinPoint *offset) {
	CAnimatedObject::debugDraw(screen, offset);

	WinRect rc = _region.getBoundsRect();

	rc.left += offset->x;
	rc.top += offset->y;

	const Common::String text = Common::String::format("m_nCurDelay=%i", _curDelay);

	drawText(text.c_str(), rc.left, rc.top - 10);

	return 0;
}

} // End of namespace Lostpilots

} // End of namespace NGI
