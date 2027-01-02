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

#include "common/scummsys.h"

#include "magicturn/camera.h"
#include "magicturn/gfx.h"

namespace MagicTurn {

const float Camera::kFieldOfView = 0.92f;

float Camera::getFocalLength() {
	return Renderer::kOriginalWidth / 2 / tanf(kFieldOfView / 2.0f);
}

Math::Vector2d Camera::worldToScreen(const Math::Vector3d &point) const {
	const Math::Vector3d cameraPoint = worldToCamera(point);
	const float scale = getFocalLength() / cameraPoint.z();
	return Math::Vector2d(Renderer::kOriginalWidth / 2 + cameraPoint.x() * scale, Renderer::kOriginalHeight / 2 + cameraPoint.y() * scale);
}

bool Camera::isVisible(const Common::Array<Math::Vector3d> &points) const {
	const Frustum frustum(*this, Common::Rect(Renderer::kOriginalWidth, Renderer::kOriginalHeight));
	return frustum.isInside(points.data(), points.size());
}

Frustum::Frustum(const Camera &camera, const Common::Rect &rect, float nearClipPlane) {
	const float focalLength = Camera::getFocalLength();
	const float left = (rect.left - Renderer::kOriginalWidth / 2) / focalLength;
	const float right = (rect.right - Renderer::kOriginalWidth / 2) / focalLength;
	const float top = (rect.top - Renderer::kOriginalHeight / 2) / focalLength;
	const float bottom = (rect.bottom - Renderer::kOriginalHeight / 2) / focalLength;

	Math::Vector3d normals[kPlaneCount];
	normals[0].set(0.0f, 0.0f, 1.0f);
	normals[1].set(1.0f, 0.0f, -left);
	normals[2].set(-1.0f, 0.0f, right);
	normals[3].set(0.0f, 1.0f, -top);
	normals[4].set(0.0f, -1.0f, bottom);
	for (int i = 0; i < kPlaneCount; i++) {
		normals[i].normalize();
		const Math::Vector3d normal = camera.getObject().toWorldSpace(normals[i]);
		_planes[i] = Math::Plane(normal, -Math::Vector3d::dotProduct(normal, camera.getPosition()));
	}
	_planes[0]._d -= nearClipPlane;
}

bool Frustum::isInside(const Math::Vector3d *points, uint count) const {
	for (const Math::Plane &plane : _planes) {
		uint outside = 0;
		while (outside < count && plane.getSignedDistance(points[outside]) < 0.0f)
			outside++;
		if (outside == count)
			return false;
	}
	return true;
}

bool Frustum::isSphereInside(const Math::Vector3d &center, float radius) const {
	for (const Math::Plane &plane : _planes) {
		if (plane.getSignedDistance(center) < -radius)
			return false;
	}
	return true;
}

void Frustum::clipPolygon(Common::Array<Math::Vector3d> &polygon) const {
	for (const Math::Plane &plane : _planes) {
		Common::Array<Math::Vector3d> result;
		for (uint i = 0; i < polygon.size(); i++) {
			const Math::Vector3d &start = polygon[i];
			const Math::Vector3d &end = polygon[(i + 1) % polygon.size()];
			const float startDistance = plane.getSignedDistance(start);
			const float endDistance = plane.getSignedDistance(end);
			if (startDistance >= 0.0f)
				result.push_back(start);
			if ((startDistance >= 0.0f) != (endDistance >= 0.0f))
				result.push_back(start + (end - start) * (startDistance / (startDistance - endDistance)));
		}
		polygon = result;
	}
}

} // End of namespace MagicTurn
