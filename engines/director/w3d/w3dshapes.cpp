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
#include "math/utils.h"

#include "director/w3d/w3d.h"

namespace Director {

// Adds a grid of (cols + 1) * (rows + 1) vertices. The vertices of a line
// follow each other, "point" gets the column and the row as 0..1.
template<typename T>
static void addGrid(Common::Array<W3DMesh> &meshes, uint lines, uint count, bool isBack, bool isPlane, const T &point) {
	W3DMesh mesh;
	mesh.texCoords.resize(1);

	for (uint line = 0; line <= lines; line++) {
		for (uint i = 0; i <= count; i++) {
			Math::Vector3d position, normal;
			Math::Vector2d coords;
			point((float)line / lines, (float)i / count, position, normal, coords);

			if (isBack) {
				normal = -normal;
				coords.setX(1 - coords.getX());
			}

			mesh.positions.push_back(position);
			mesh.normals.push_back(normal);
			mesh.texCoords[0].push_back(Math::Vector2d(CLIP(coords.getX(), 0.0001f, 0.9999f), CLIP(coords.getY(), 0.0001f, 0.9999f)));
		}
	}

	for (uint line = 0; line < lines; line++) {
		for (uint i = 0; i < count; i++) {
			uint32 a = line * (count + 1) + i, b = a + count + 1;
			W3DFace faces[2] = { { { b, a + 1, a } }, { { b, b + 1, a + 1 } } };
			if (isPlane) {
				W3DFace planeFaces[2] = { { { b + 1, a, a + 1 } }, { { b, a, b + 1 } } };
				faces[0] = planeFaces[0];
				faces[1] = planeFaces[1];
			}

			for (auto &face : faces) {
				// The poles of a sphere, and the middle of a cap
				const Math::Vector3d *p[3];
				for (int j = 0; j < 3; j++)
					p[j] = &mesh.positions[face.vertices[j]];
				if (!isPlane && (p[0]->getDistanceTo(*p[1]) < 1e-6f || p[1]->getDistanceTo(*p[2]) < 1e-6f || p[2]->getDistanceTo(*p[0]) < 1e-6f))
					continue;
				if (isBack)
					SWAP(face.vertices[1], face.vertices[2]);

				mesh.faces.push_back(face);
			}
		}
	}

	meshes.push_back(mesh);
}

void W3DModelResource::build() {
	if (!isGenerated())
		return;

	if (type == kW3DResourceMesh) {
		source.build(meshes);
	} else if (type == kW3DResourceExtruder) {
		meshes.clear();
		buildGlyphs();
	} else {
		meshes.clear();
		for (int side = 0; side < 2; side++)
			if (sides & (1 << side))
				buildSide(side == 1);
	}

	hasNewBounds = true;
	updateBounds();
}

void W3DModelResource::updateBounds() {
	if (!hasNewBounds)
		return;
	hasNewBounds = false;

	// The sphere around the middle of the bounding box
	Math::Vector3d low, high;
	bool isFirst = true;
	for (auto &mesh : meshes) {
		for (auto &p : mesh.positions) {
			for (int i = 0; i < 3; i++) {
				low.setValue(i, isFirst ? p.getValue(i) : MIN(low.getValue(i), p.getValue(i)));
				high.setValue(i, isFirst ? p.getValue(i) : MAX(high.getValue(i), p.getValue(i)));
			}

			isFirst = false;
		}
	}

	boundingCenter = (low + high) * 0.5f;
	boundingRadius = 0;
	for (auto &mesh : meshes)
		for (auto &p : mesh.positions)
			boundingRadius = MAX(boundingRadius, p.getDistanceTo(boundingCenter));
}

void W3DModelResource::buildSide(bool isBack) {
	const uint resolutionCount = (uint)resolution;

	// A closed shape ends exactly where it starts
	auto getAngle = [this](float x) {
		return Math::deg2rad<float>(x == 1 && endAngle - startAngle == 360 ? startAngle : startAngle + (endAngle - startAngle) * x);
	};

	switch (type) {
	case kW3DResourcePlane:
		addGrid(meshes, (uint)lengthVertices - 1, (uint)widthVertices - 1, isBack, true,
				[&](float y, float x, Math::Vector3d &position, Math::Vector3d &normal, Math::Vector2d &coords) {
			position.set((0.5f - x) * width, (y - 0.5f) * length, 0);
			normal.set(0, 0, -1);
			coords = Math::Vector2d(x, y);
		});
		break;

	case kW3DResourceBox: {
		// Of each side: where the picture on it begins, and its directions
		static const struct {
			int8 origin[3], right[3], up[3];
		} boxSides[kW3DBoxSides] = {
			{ {  1, -1, -1 }, { -1, 0,  0 }, { 0, 1, 0 } },		// Front
			{ {  1, -1,  1 }, {  0, 0, -1 }, { 0, 1, 0 } },		// Right
			{ { -1, -1,  1 }, {  1, 0,  0 }, { 0, 1, 0 } },		// Back
			{ { -1, -1, -1 }, {  0, 0,  1 }, { 0, 1, 0 } },		// Left
			{ {  1,  1, -1 }, { -1, 0,  0 }, { 0, 0, 1 } },		// Top
			{ { -1, -1, -1 }, {  1, 0,  0 }, { 0, 0, 1 } }		// Bottom
		};

		const float size[3] = { width, height, length };

		// widthVertices and heightVertices are swapped in Director
		const uint counts[3] = { (uint)heightVertices, (uint)widthVertices, (uint)lengthVertices };

		for (int i = 0; i < kW3DBoxSides; i++) {
			if (!boxSide[i])
				continue;

			const int8 *origin = boxSides[i].origin, *right = boxSides[i].right, *up = boxSides[i].up;
			const Math::Vector3d normalOut = Math::Vector3d::crossProduct(Math::Vector3d(right[0], right[1], right[2]), Math::Vector3d(up[0], up[1], up[2]));
			addGrid(meshes, counts[up[1] ? 1 : 2] - 1, counts[right[0] ? 0 : 2] - 1, isBack, true,
					[&](float y, float x, Math::Vector3d &position, Math::Vector3d &normal, Math::Vector2d &coords) {
				for (int j = 0; j < 3; j++)
					position.setValue(j, (origin[j] * 0.5f + right[j] * x + up[j] * y) * size[j]);
				normal = normalOut;
				coords = Math::Vector2d(x, y);
			});
		}
		break;
	}

	case kW3DResourceSphere: {
		const uint cols = resolutionCount + 3;
		addGrid(meshes, cols, numRings, isBack, false,
				[&](float x, float y, Math::Vector3d &position, Math::Vector3d &normal, Math::Vector2d &coords) {
			// The poles are exactly on the axis, their faces are left out
			const bool isPole = y == 0 || y == 1;
			const float angle = getAngle(x);
			const float ring = isPole ? 0 : sinf(y * (float)M_PI);
			normal.set(-sinf(angle) * ring, cosf(y * (float)M_PI), cosf(angle) * ring);

			position = normal * radius;
			coords = Math::Vector2d(1 - x, 1 - y);
		});
		break;
	}

	case kW3DResourceCylinder: {
		const uint cols = resolutionCount + 2;
		addGrid(meshes, cols, (uint)numSegments, isBack, false,
				[&](float x, float y, Math::Vector3d &position, Math::Vector3d &normal, Math::Vector2d &coords) {
			const float angle = getAngle(x);
			const float r = topRadius + (bottomRadius - topRadius) * y;
			position.set(-sinf(angle) * r, (0.5f - y) * height, cosf(angle) * r);

			normal.set(-sinf(angle) * height, bottomRadius - topRadius, cosf(angle) * height);
			normal.normalize();
			coords = Math::Vector2d(1 - x, 1 - y);
		});

		for (int cap = 0; cap < 2; cap++) {
			const bool isBottom = cap == 1;
			if (!(isBottom ? bottomCap : topCap))
				continue;

			addGrid(meshes, cols, 1, isBack != isBottom, false,
					[&](float x, float y, Math::Vector3d &position, Math::Vector3d &normal, Math::Vector2d &coords) {
				const float angle = getAngle(x);
				const float r = isBottom ? bottomRadius : topRadius;
				position.set(-sinf(angle) * r * y, height * (isBottom ? -0.5f : 0.5f), cosf(angle) * r * y);
				normal.set(0, 1, 0);
				coords = Math::Vector2d(1 - x, 1 - y);
			});
		}
		break;
	}

	default:
		break;
	}
}

} // End of namespace Director
