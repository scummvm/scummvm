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

#include "magicturn/collision.h"

namespace MagicTurn {

bool intersectsCube(const Math::Vector3d *vertices, int vertexCount, const Math::Vector3d &center, float halfSize) {
	// Clip the polygon against the faces of the cube, each of them can add a vertex
	const int kFaceCount = 6;
	const int kMaxVertexCount = 6 + kFaceCount;
	Math::Vector3d polygon[kMaxVertexCount];
	int count = vertexCount;
	assert(count + kFaceCount <= kMaxVertexCount);
	for (int i = 0; i < count; i++)
		polygon[i] = vertices[i];

	for (int face = 0; face < kFaceCount && count > 0; face++) {
		const int axis = face / 2;
		const float sign = face % 2 ? -1.0f : 1.0f;
		const float limit = center.getValue(axis) - sign * halfSize;

		Math::Vector3d result[kMaxVertexCount];
		int resultCount = 0;
		Math::Vector3d previous = polygon[count - 1];
		float previousDepth = (previous.getValue(axis) - limit) * sign;
		for (int i = 0; i < count; i++) {
			const float depth = (polygon[i].getValue(axis) - limit) * sign;
			if ((depth >= 0.0f) != (previousDepth >= 0.0f) && resultCount < kMaxVertexCount)
				result[resultCount++] = previous + (polygon[i] - previous) * (previousDepth / (previousDepth - depth));
			if (depth >= 0.0f && resultCount < kMaxVertexCount)
				result[resultCount++] = polygon[i];
			previous = polygon[i];
			previousDepth = depth;
		}

		count = resultCount;
		for (int i = 0; i < count; i++)
			polygon[i] = result[i];
	}
	return count > 0;
}

} // End of namespace MagicTurn
