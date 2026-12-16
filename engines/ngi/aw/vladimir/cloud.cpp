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
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/vladimir/bosses.h"
#include "ngi/aw/vladimir/framework.h"

// CCloud: the cloud platform of vladimir

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeCloud() {
	return new CCloud();
}

// the class record (CreateObject 4169D0)
const ClassInfo kCloudClass = {
	"CCloud", 560, 0x4169d0, &makeCloud, "CFloatingPlatform"
};

// CCloud_ctor (416A70)
CCloud::CCloud() {
}

const ClassInfo *CCloud::getRuntimeClass() const {
	return &kCloudClass;
}

// CCloud_vf5 (416AC0)
int CCloud::serialize(GameVar *node, int save, int flag) {
	CFloatingPlatform::serialize(node, save, flag);

	Serializable_int(node, save, "m_nLeftX", _leftLimit);
	Serializable_int(node, save, "m_nRightX", _rightLimit);

	return _rightLimit;
}

// CCloud_vf14 (416B60)
int CCloud::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_floatForce = ABS(_floatForce);

	if (_curState._force.x == 0.0)
		_curState._force.x = _floatForce;

	createLine();

	return 1;
}

// CCloud_vf9 (416BC0)
int CCloud::update(int ms) {
	CPhysicalObject::update(ms);

	WinPoint pos;

	getPosition(&pos);

	if (_curState._force.x > 0.0 && pos.x > _rightLimit)
		_curState._force.x = -_floatForce;
	else if (_curState._force.x < 0.0 && pos.x < _leftLimit)
		_curState._force.x = _floatForce;

	_timer -= ms;

	return _timer;
}

// CCloud_vf23 (416C70)
int CCloud::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	carryRider(CFloatPoint(_curState._force.x, _curState._force.y, _curState._force.z));

	return 0;
}

// CCloud_vf31 (416D30)
int CCloud::createLine() {
	CFloatingPlatform::createLine();

	if (_line) {
		_line->_categoryBits = 16;
		_line->_collideBits = -133;
	}

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
