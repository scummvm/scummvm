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

#include "math/utils.h"

#include "director/w3d/w3d.h"

namespace Director {

// In front of the camera, where a pixel of the sprite is one unit wide
static float getFilmDistance(const W3DNode &camera) {
	return camera.rect.height() / 2.0f / tanf(Math::deg2rad(camera.fieldOfView) / 2);
}

static float getPixelSize(const W3DNode &camera) {
	return camera.orthographic ? camera.orthoHeight / camera.rect.height() : 1;
}

static Math::Vector3d getFilmPoint(const W3DNode &camera, int x, int y) {
	const float size = getPixelSize(camera);
	return Math::Vector3d((x - (camera.rect.width() - 1) / 2.0f) * size, ((camera.rect.height() - 1) / 2.0f - y) * size, -getFilmDistance(camera));
}

Math::Vector3d W3DWorld::spriteToWorld(const W3DNode &camera, int x, int y) const {
	Math::Vector3d point = getFilmPoint(camera, x, y);
	getWorldTransform(camera).transform(&point, true);
	return point;
}

bool W3DWorld::worldToSprite(const W3DNode &camera, const Math::Vector3d &point, int &x, int &y) const {
	Math::Matrix4 view = getWorldTransform(camera);
	view.inverse();
	Math::Vector3d p = point;
	view.transform(&p, true);
	if (p.z() > -camera.hither || p.z() < -camera.yon)
		return false;

	const float scale = camera.orthographic ? 1 / getPixelSize(camera) : getFilmDistance(camera) / -p.z();
	const float left = floorf(camera.rect.width() / 2.0f + p.x() * scale), top = floorf(camera.rect.height() / 2.0f - p.y() * scale);
	if (!(left >= 0 && left < camera.rect.width() && top >= 0 && top < camera.rect.height()))
		return false;

	x = (int)left;
	y = (int)top;

	return true;
}

Common::Array<W3DPick> W3DWorld::pick(const W3DNode &camera, int x, int y) const {
	Math::Matrix4 matrix = getWorldTransform(camera);
	for (int col = 0; col < 3; col++) {
		const float length = Math::Vector3d(matrix(0, col), matrix(1, col), matrix(2, col)).getMagnitude();
		for (int row = 0; row < 3 && length != 0; row++)
			matrix(row, col) /= length;
	}

	Math::Vector3d target = getFilmPoint(camera, x, y);
	Math::Vector3d origin = camera.orthographic ? Math::Vector3d(target.x(), target.y(), 0) : Math::Vector3d();
	matrix.transform(&origin, true);
	matrix.transform(&target, true);
	const Common::SharedPtr<W3DNode> root = getRootNode(camera);
	return root ? pick(origin, target - origin, root.get()) : Common::Array<W3DPick>();
}

// Only the result is a float, like in Director: scripts steer with these distances
static double dotProduct(const Math::Vector3d &a, const Math::Vector3d &b) {
	return (double)a.z() * b.z() + (double)a.y() * b.y() + (double)a.x() * b.x();
}

static Math::Vector3d crossProduct(const Math::Vector3d &a, const Math::Vector3d &b, double bx) {
	return Math::Vector3d((double)a.y() * b.z() - (double)a.z() * b.y(), a.z() * bx - (double)a.x() * b.z(), (double)a.x() * b.y() - a.y() * bx);
}

// Each product is rounded, with every compiler
static Math::Vector3d getWorldPosition(const Math::Matrix4 &matrix, const Math::Vector3d &point) {
	Math::Vector3d result;
	for (int row = 0; row < 3; row++) {
		const float x = (double)matrix(row, 0) * point.x(), y = (double)matrix(row, 1) * point.y(), z = (double)matrix(row, 2) * point.z();
		result.setValue(row, x + y + z + matrix(row, 3));
	}
	return result;
}

// The front of the triangle a, b, c. The distance is only changed if there is a closer hit.
static bool hitTriangle(const Math::Vector3d *points, const Math::Vector3d &origin, const Math::Vector3d &direction, W3DPick &pick) {
	const Math::Vector3d edge1 = points[1] - points[0], edge2 = points[2] - points[0];
	const Math::Vector3d p = crossProduct(direction, edge2, (double)points[2].x() - points[0].x());
	const float determinant = dotProduct(edge1, p);
	if (!(determinant >= 1e-6f))
		return false;

	const Math::Vector3d s = origin - points[0], q = crossProduct(s, edge1, edge1.x());
	const float u = dotProduct(s, p), v = dotProduct(direction, q);
	const double inverse = 1.0 / determinant, height = dotProduct(edge2, q);
	const float distance = height * inverse;
	if (u < 0 || v < 0 || (double)u + v > determinant || height < 0 || distance >= pick.distance)
		return false;

	pick.u = u * inverse;
	pick.v = v * inverse;
	pick.distance = distance;
	for (int i = 0; i < 3; i++)
		pick.vertices[i] = points[i];
	return true;
}

// The parts are rounded, but not the first sum of the X coordinate
Math::Vector3d W3DPick::getPosition() const {
	Math::Vector3d result;
	const float rest = 1.0 - u - v;
	for (int i = 0; i < 3; i++) {
		const float first = (double)rest * vertices[0].getValue(i), second = (double)u * vertices[1].getValue(i), third = (double)v * vertices[2].getValue(i);
		const double sum = (double)first + second;
		result.setValue(i, (i ? (float)sum : sum) + third);
	}

	return result;
}

// Only what is below the root node is found, not the node itself
Common::Array<W3DPick> W3DWorld::pick(const Math::Vector3d &origin, Math::Vector3d direction, const W3DNode *root) const {
	Common::Array<W3DPick> result;
	const double length = sqrt(dotProduct(direction, direction));
	for (int i = 0; i < 3 && length != 0; i++)
		direction.setValue(i, direction.getValue(i) * (1.0 / length));

	for (auto &node : _nodes) {
		const int index = node->type == kW3DNodeModel ? find(_modelResources, node->resource, node->resourceIndex) : -1;
		if (index < 0 || (root ? node.get() == root || !isAncestor(*root, *node) : !isInWorld(*node)))
			continue;
		W3DModelResource &resource = *_modelResources[index];
		const Math::Matrix4 matrix = getWorldTransform(*node);

		resource.updateBounds();
		Math::Vector3d center = resource.boundingCenter;
		matrix.transform(&center, true);
		center -= origin;
		const float radius = getRadius(*node), along = Math::Vector3d::dotProduct(center, direction);
		if (center.getSquareMagnitude() > radius * radius && (along < 0 || center.getSquareMagnitude() - along * along > radius * radius))
			continue;

		W3DPick pick;
		pick.node = node;

		for (uint i = 0; i < resource.meshes.size(); i++) {
			const W3DMesh &mesh = resource.meshes[i];
			Common::Array<Math::Vector3d> positions = node->bonesPlayer.getPositions(mesh);
			for (auto &position : positions)
				position = getWorldPosition(matrix, position);

			for (uint j = 0; j < mesh.faces.size(); j++) {
				Math::Vector3d points[3];
				for (int k = 0; k < 3; k++)
					points[k] = positions[mesh.faces[j].vertices[k]];
				if (hitTriangle(points, origin, direction, pick)) {
					pick.mesh = i;
					pick.face = j;
				}
			}
		}

		if (pick.distance == std::numeric_limits<float>::max())
			continue;

		uint place = result.size();
		while (place > 0 && pick.distance < result[place - 1].distance)
			place--;
		result.insert_at(place, pick);
	}
	return result;
}

} // End of namespace Director
