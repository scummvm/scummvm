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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_PHYSICSXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_PHYSICSXTRA_H

#include "math/vector3d.h"

#include "director/castmember/xtra.h"

namespace Director {

class W3DWorld;
struct DynamicsWorld;

namespace PhysicsXtra {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
void b_constraintDesc(int nargs);

} // End of namespace PhysicsXtra

// "Physics" cast member (D11+), it moves the models of a shockwave3d member
class PhysicsXtraCastMember : public XtraCastMember {
public:
	PhysicsXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	~PhysicsXtraCastMember() { destroy(); }

	// The copy is not initialized
	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new PhysicsXtraCastMember(cast, castId, *this)); }

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Symbol getMethod(const Common::String &methodName) override;

	void init(const Common::SharedPtr<W3DWorld> &models, const Math::Vector3d &scalingFactor, bool isAutomatic, float timeStep, int subSteps);
	void destroy();

	Common::SharedPtr<DynamicsWorld> _world;	// nullptr if it is not initialized
	float _timeStep = 1 / 60.0f;
	int _subSteps = 5;
	bool _isAutomatic = false;	// The time since the last simulate() is used
	uint32 _lastTime = 0;
};

} // End of namespace Director

#endif
