/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Manages an actor's position, rotation, and scale
// and hierarchy of actors in the scene (parents, children, etc).
//
#ifndef GK3_ENGINE_OBJECTMODEL_TRANSFORM_H
#define GK3_ENGINE_OBJECTMODEL_TRANSFORM_H

#include "gk3/Engine/ObjectModel/Component.h"

#include "common/array.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "math/matrix4.h"
#include "math/quat.h"
#include "math/vector3d.h"

namespace GK3 {

class Transform : public Component {
	TYPEINFO_SUB(Transform, Component);

public:
	enum class Space {
		Local, // This transform's local space
		World  // World space
	};

	Transform(Actor *owner);
	virtual ~Transform();

	// Local position/rotation/scale/axes accessors.
	const Math::Vector3d &GetPosition() const { return mLocalPosition; }
	void SetPosition(const Math::Vector3d &position);

	const Math::Quaternion &GetRotation() const { return mLocalRotation; }
	void SetRotation(const Math::Quaternion &rotation);

	const Math::Vector3d &GetScale() const { return mLocalScale; }
	void SetScale(const Math::Vector3d &scale);

	static Math::Vector3d RotateVector(const Math::Quaternion &rotation, Math::Vector3d vector) {
		rotation.transform(vector);
		return vector;
	}

	// NOTE: this is where we decide which axes correlate to forward/right/up in world space.
	Math::Vector3d GetForward() const { return RotateVector(mLocalRotation, MathUtil::Vector3UnitZ()); }
	Math::Vector3d GetRight() const { return RotateVector(mLocalRotation, MathUtil::Vector3UnitX()); }
	Math::Vector3d GetUp() const { return RotateVector(mLocalRotation, MathUtil::Vector3UnitY()); }

	Math::Vector3d GetWorldForward() const { return RotateVector(GetWorldRotation(), MathUtil::Vector3UnitZ()); }
	Math::Vector3d GetWorldRight() const { return RotateVector(GetWorldRotation(), MathUtil::Vector3UnitX()); }
	Math::Vector3d GetWorldUp() const { return RotateVector(GetWorldRotation(), MathUtil::Vector3UnitY()); }

	// World position/rotation/scale/axes accessors.
	Math::Vector3d GetWorldPosition() const;
	void SetWorldPosition(const Math::Vector3d &position);

	Math::Quaternion GetWorldRotation() const;
	void SetWorldRotation(const Math::Quaternion &rotation);

	Math::Vector3d GetWorldScale() const;

	// Parenting.
	void SetParent(Transform *parent);
	Transform *GetParent() const { return mParent; }
	const Common::Array<Transform *> &GetChildren() const { return mChildren; }

	// Transform matrices.
	const Math::Matrix4 &GetLocalToWorldMatrix() const;
	const Math::Matrix4 &GetWorldToLocalMatrix() const;

	// Transforms points/directions from local space to world space.
	Math::Vector3d LocalToWorldPoint(const Math::Vector3d &localPoint) const;
	Math::Vector3d LocalToWorldDirection(const Math::Vector3d &localDirection) const;
	Math::Quaternion LocalToWorldRotation(const Math::Quaternion &localRotation) const;

	// Transforms points/directions from world space to local space.
	Math::Vector3d WorldToLocalPoint(const Math::Vector3d &worldPoint) const;
	Math::Vector3d WorldToLocalDirection(const Math::Vector3d &worldDirection) const;
	// WorldToLocalRotation(...);

	// Changes position by some offset
	void Translate(const Math::Vector3d &offset);

	// Rotates about local space origin about an axis/angle defined in either local or world space.
	void Rotate(const Math::Vector3d &axis, float angle, Space space = Space::Local);
	void Rotate(const Math::Quaternion &rotation, Space space = Space::Local);

	// Rotates about an axis at a world point, by an angle.
	void RotateAround(const Math::Vector3d &worldPoint, const Math::Vector3d &axis, float angle);
	void RotateAround(const Math::Vector3d &worldPoint, const Math::Quaternion &rotation);

	virtual void SetDirty();

protected:
	// Local position, rotation, and scale. Relative to parent's position/rotation/scale.
	// Only equal to world position/rotation/scale if I have no parent.
	Math::Vector3d mLocalPosition;
	Math::Quaternion mLocalRotation;
	Math::Vector3d mLocalScale;

	// If we are a child of any other transform, parent is set.
	// If we have any children, they are in the children vector.
	Transform *mParent = nullptr;
	Common::Array<Transform *> mChildren;

private:
	// Our local-to-world matrix, and our world-to-local matrix.
	// World-to-local is just the inverse of local-to-world!
	mutable Math::Matrix4 mLocalToWorldMatrix = Math::Matrix4();
	mutable Math::Matrix4 mWorldToLocalMatrix = Math::Matrix4();

	// We only recalculate our matrices when we have to. This keeps track of that.
	mutable bool mLocalToWorldDirty = true;
	mutable bool mWorldToLocalDirty = true;
};

} // namespace GK3

#endif
