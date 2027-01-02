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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Math/MatrixUtil.h"
#include "math/angle.h"
#include "math/matrix4.h"
#include "math/vector3d.h"
#include "gk3/Engine/ObjectModel/Transform.h"

#include "gk3/Engine/Util/Log.h"

namespace GK3 {

TYPEINFO_INIT(Transform, Component, 2) {
	TYPEINFO_VAR(Transform, VariableType::Vector3, mLocalPosition);
	TYPEINFO_VAR(Transform, VariableType::Quaternion, mLocalRotation);
	TYPEINFO_VAR(Transform, VariableType::Vector3, mLocalScale);
}

Transform::Transform(Actor *owner) : Component(owner),
									 mLocalPosition(0.0f, 0.0f, 0.0f),
									 mLocalRotation(0.0f, 0.0f, 0.0f, 1.0f),
									 mLocalScale(1.0f, 1.0f, 1.0f) {
}

Transform::~Transform() {
	// Ensure that deleted actor doesn't stay a child of some actor.
	SetParent(nullptr);

	// If this actor is gone...what about all its children? For now, just unparent the child entirely.
	// Calling SetParent(nullptr) will remove from this list until it is empty.
	while (!mChildren.empty()) {
		mChildren.back()->SetParent(nullptr);
	}
}

void Transform::SetPosition(const Math::Vector3d &position) {
	mLocalPosition = position;
	SetDirty();
}

void Transform::SetRotation(const Math::Quaternion &rotation) {
	mLocalRotation = rotation;
	SetDirty();
}

void Transform::SetScale(const Math::Vector3d &scale) {
	mLocalScale = scale;
	SetDirty();
}

Math::Vector3d Transform::GetWorldPosition() const {
	if (mParent != nullptr) {
		return MatrixUtil::TransformPoint(mParent->GetLocalToWorldMatrix(), mLocalPosition);
	}
	return mLocalPosition;
}

void Transform::SetWorldPosition(const Math::Vector3d &position) {
	if (mParent != nullptr) {
		mLocalPosition = MatrixUtil::TransformPoint(mParent->GetWorldToLocalMatrix(), position);
	} else {
		mLocalPosition = position;
	}
	SetDirty();
}

Math::Quaternion Transform::GetWorldRotation() const {
	if (mParent != nullptr) {
		// If we have a parent, we must take their rotation and then apply ours relative to theirs.
		// Going up the chain, this ultimately gets us a combined rotation in world space.
		return mParent->GetWorldRotation() * mLocalRotation;
	}

	// With no parent, assumed to be in world space already.
	return mLocalRotation;
}

void Transform::SetWorldRotation(const Math::Quaternion &rotation) {
	if (mParent != nullptr) {
		// If we have a parent, we must convert the world space rotation to local space.
		// This can be done by multiplying with the inverse of the parent's rotation.
		mLocalRotation = mParent->GetWorldRotation().inverse() * rotation;
	} else {
		// With no parent our local rotation is already in world space.
		mLocalRotation = rotation;
	}
	SetDirty();
}

Math::Vector3d Transform::GetWorldScale() const {
	if (mParent != nullptr) {
		// This works, but gives incorrect results with non-uniform scale.
		// return mParent->GetWorldScale() * mLocalScale;

		// To deal with non-uniform scale effectively, we should extract scales directly from the columns of the world transform matrix.
		const Math::Matrix4 &localToWorldMatrix = GetLocalToWorldMatrix();
		return MatrixUtil::GetScale(localToWorldMatrix);
	}
	return mLocalScale;
}

void Transform::SetParent(Transform *parent) {
	// I can't be the child of a parent if the parent is my child...
	// In other words, disallow using a parent that is my child.
	Transform *parentAncestor = parent;
	while (parentAncestor != nullptr) {
		if (parentAncestor == this) {
			Logf("Cyclical transform hierarchy detected and avoided!");
			return;
		}
		parentAncestor = parentAncestor->mParent;
	}

	// Remove from existing parent.
	if (mParent != nullptr) {
		auto it = Common::find(mParent->mChildren.begin(), mParent->mChildren.end(), this);
		if (it != mParent->mChildren.end()) {
			mParent->mChildren.erase(it);
		}
		mParent = nullptr;
	}

	// TODO: The current logic keeps this transform's local position even though the parent changed.
	// TODO: So it's likely the transform will "snap" to a new world position on next render.
	// TODO: We could have an option to have an object keep its world position when changing a parent?

	// Attach to new parent. It could be null for "no parent".
	mParent = parent;
	if (mParent != nullptr) {
		mParent->mChildren.push_back(this);
	}

	// Changing parent requires recalculating matrices.
	SetDirty();
}

const Math::Matrix4 &Transform::GetLocalToWorldMatrix() const {
	if (mLocalToWorldDirty) {
		// Get translate/rotate/scale matrices.
		Math::Matrix4 translateMatrix = MatrixUtil::MakeTranslate(mLocalPosition);
		Math::Matrix4 rotateMatrix = MatrixUtil::MakeRotate(mLocalRotation);
		Math::Matrix4 scaleMatrix = MatrixUtil::MakeScale(mLocalScale);

		// Combine in order (Scale, Rotate, Translate) to generate world transform matrix.
		mLocalToWorldMatrix = translateMatrix * rotateMatrix * scaleMatrix;

		// If I'm a child, multiply parent transform into the mix.
		if (mParent != nullptr) {
			mLocalToWorldMatrix = mParent->GetLocalToWorldMatrix() * mLocalToWorldMatrix;
		}

		// The local to world matrix is no longer dirty.
		mLocalToWorldDirty = false;

		// The world to local matrix is calculated from the local to world matrix.
		// So, any update will dirty the world to local matrix!
		mWorldToLocalDirty = true;
	}
	return mLocalToWorldMatrix;
}

const Math::Matrix4 &Transform::GetWorldToLocalMatrix() const {
	if (mWorldToLocalDirty) {
		mWorldToLocalMatrix = GetLocalToWorldMatrix();
		mWorldToLocalMatrix.inverse();
		mWorldToLocalDirty = false;
	}
	return mWorldToLocalMatrix;
}

Math::Vector3d Transform::LocalToWorldPoint(const Math::Vector3d &localPoint) const {
	return MatrixUtil::TransformPoint(GetLocalToWorldMatrix(), localPoint);
}

Math::Vector3d Transform::LocalToWorldDirection(const Math::Vector3d &localDirection) const {
	// If there is scale applied to this transform or any parent, the scale will be applied to the transformed direction.
	// As a result, we should normalize before returning - this is meant to calculate a unit direction vector.
	Math::Vector3d direction = MatrixUtil::TransformVector(GetLocalToWorldMatrix(), localDirection);
	return MathUtil::Normalize(direction);
}

Math::Quaternion Transform::LocalToWorldRotation(const Math::Quaternion &localRotation) const {
	// This is basically the same code/idea that's in GetWorldPosition.
	// Take world rotation and then apply ours relative to that.
	return GetWorldRotation() * localRotation;
}

Math::Vector3d Transform::WorldToLocalPoint(const Math::Vector3d &worldPoint) const {
	return MatrixUtil::TransformPoint(GetWorldToLocalMatrix(), worldPoint);
}

Math::Vector3d Transform::WorldToLocalDirection(const Math::Vector3d &worldDirection) const {
	// As with LocalToWorldDirection, make sure result is unit length despite any scaling on intermediate transforms.
	Math::Vector3d direction = MatrixUtil::TransformVector(GetWorldToLocalMatrix(), worldDirection);
	return MathUtil::Normalize(direction);
}

void Transform::Translate(const Math::Vector3d &offset) {
	SetPosition(mLocalPosition + offset);
}

void Transform::Rotate(const Math::Vector3d &axis, float angle, Space space) {
	Rotate(Math::Quaternion(axis, Math::Angle::fromRadians(angle)), space);
}

void Transform::Rotate(const Math::Quaternion &rotation, Space space) {
	if (space == Space::Local) {
		// This takes our current local rotation and applies the passed in rotation on top of it.
		SetRotation(mLocalRotation * rotation);
	} else {
		// Apply the passed in rotation first (in world space) and then apply our existing rotation on top of it.
		SetWorldRotation(rotation * GetWorldRotation());
	}
}

void Transform::RotateAround(const Math::Vector3d &worldPoint, const Math::Vector3d &axis, float angle) {
	RotateAround(worldPoint, Math::Quaternion(axis, Math::Angle::fromRadians(angle)));
}

void Transform::RotateAround(const Math::Vector3d &worldPoint, const Math::Quaternion &rotation) {
	// HOW THIS WORKS: rotating a transform normally does not change the transform's position - we just rotate about the transform's origin.
	// To rotate about some other point, the transform's position must change during the rotation to keep positions the same relative to that point.
	// 1) Calc offset from rotation point.
	// 2) Rotate that offset by desired rotation.
	// 3) Move transform to point + offset.
	// 4) Rotate as you would normally.

	// Calculate world-space offset from point rotating around to current position.
	Math::Vector3d worldPos = GetWorldPosition();
	Math::Vector3d pointToPos = worldPos - worldPoint;

	// Rotate offset from rotation point to old world pos to get a new offset.
	// Adding that new offset to the rotation point gives us the object's new world space position.
	SetWorldPosition(worldPoint + Transform::RotateVector(rotation, pointToPos));

	// Actually rotate the transform.
	Rotate(rotation, Transform::Space::World);
}

void Transform::SetDirty() {
	mLocalToWorldDirty = true;
	mWorldToLocalDirty = true;

	for (auto &child : mChildren) {
		child->SetDirty();
	}
}

} // namespace GK3
