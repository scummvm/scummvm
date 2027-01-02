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

#ifndef MAGICTURN_CAMERA_H
#define MAGICTURN_CAMERA_H

#include "common/array.h"
#include "common/rect.h"

#include "math/plane.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

#include "magicturn/object.h"

namespace MagicTurn {

/** The point of view of a frame */
class Camera {
public:
	static const float kFieldOfView; // Horizontal, in radians

	/** Copy the position and the orientation of an object */
	void update(const Object &object) { _object = object; }

	const Object &getObject() const { return _object; }
	const Math::Vector3d &getPosition() const { return _object.position; }

	Math::Vector3d worldToCamera(const Math::Vector3d &point) const { return _object.toObjectSpace(point - _object.position); }

	/** Project a point, which must be in front of the camera */
	Math::Vector2d worldToScreen(const Math::Vector3d &point) const;

	/** Get the distance between the camera and the projection plane, in pixels */
	static float getFocalLength();

	/** Returns false if all the points are outside the same plane of the frustum */
	bool isVisible(const Common::Array<Math::Vector3d> &points) const;

private:
	Object _object;
};

/**
 * The volume seen by the camera through a rectangle of the screen
 *
 * The tests are conservative: what is near an edge of the frustum can be reported as inside when it is not.
 */
class Frustum {
public:
	Frustum(const Camera &camera, const Common::Rect &rect, float nearClipPlane = 0.1f);

	bool isInside(const Math::Vector3d *points, uint count) const;
	bool isSphereInside(const Math::Vector3d &center, float radius) const;

	/** Clip a convex polygon against all the planes */
	void clipPolygon(Common::Array<Math::Vector3d> &polygon) const;

private:
	enum {
		kPlaneCount = 5
	};

	Math::Plane _planes[kPlaneCount]; // The normals point to the inside
};

} // End of namespace MagicTurn

#endif // MAGICTURN_CAMERA_H
