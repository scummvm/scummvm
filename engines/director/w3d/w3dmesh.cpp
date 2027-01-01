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

#include "director/w3d/w3d.h"

namespace Director {

void W3DMeshSource::allocate(uint faceCount, uint vertexCount, uint normalCount, uint colorCount, const Common::Array<uint> &texCoordCounts) {
	positions.resize(vertexCount);
	normals.resize(MAX(normalCount, MAX(vertexCount, faceCount)));	// For generateNormals()
	colors.resize(colorCount);
	texCoords.resize(texCoordCounts.size());
	for (uint i = 0; i < texCoords.size(); i++)
		texCoords[i].resize(texCoordCounts[i]);

	faces.resize(faceCount);
	for (auto &face : faces)
		face.texCoords.resize(texCoords.size());
}

void W3DMeshSource::generateNormals(bool isSmooth) {
	if (positions.empty())
		return;

	Common::Array<Math::Vector3d> sums(positions.size());
	for (uint i = 0; i < faces.size(); i++) {
		const W3DFace &corners = faces[i].positions;
		Math::Vector3d normal = Math::Vector3d::crossProduct(positions[corners.vertices[1]] - positions[corners.vertices[0]],
			positions[corners.vertices[2]] - positions[corners.vertices[0]]);
		if (normal.getSquareMagnitude() == 0)
			normal.z() = 1;
		else
			normal.normalize();

		normals[i] = normal;
		for (int j = 0; j < 3; j++) {
			sums[corners.vertices[j]] += normal;
			faces[i].normals.vertices[j] = isSmooth ? corners.vertices[j] : i;
		}
	}

	for (uint i = 0; isSmooth && i < sums.size(); i++) {
		sums[i].normalize();
		normals[i] = sums[i];
	}
}

// Makes one mesh for each shader of the faces, in the order they are first used
void W3DMeshSource::build(Common::Array<W3DMesh> &meshes) {
	// Director only looks at the first face
	if (!faces.empty()) {
		const uint32 *corners = faces[0].positions.vertices;
		if (corners[0] == corners[1] || corners[0] == corners[2] || corners[1] == corners[2])
			return;
	}

	// The corners which use the same indexes share a vertex
	struct Vertex {
		Common::Array<uint32> indexes;	// Of the normal, the color and the texture coordinates
		uint32 number;
	};

	meshes.clear();
	shaders.clear();
	hasNewShaders = true;

	for (auto &face : faces) {
		bool isKnown = false;
		for (auto &it : shaders)
			isKnown = isKnown || it.equalsIgnoreCase(face.shader);
		if (!isKnown)
			shaders.push_back(face.shader);
	}

	for (auto &shader : shaders) {
		meshes.push_back(W3DMesh());
		W3DMesh &mesh = meshes.back();
		mesh.texCoords.resize(texCoords.size());

		// Director orders them by position, the ones used later first
		Common::Array<Common::Array<Vertex> > vertices(positions.size());
		for (int pass = 0; pass < 2; pass++) {
			for (auto &face : faces) {
				if (!face.shader.equalsIgnoreCase(shader))
					continue;

				W3DFace result;
				for (int j = 0; j < 3; j++) {
					Common::Array<uint32> indexes;
					indexes.push_back(face.normals.vertices[j]);
					indexes.push_back(face.colors.vertices[j]);
					for (auto &it : face.texCoords)
						indexes.push_back(it.vertices[j]);

					Common::Array<Vertex> &same = vertices[face.positions.vertices[j]];
					uint i = 0;
					while (i < same.size() && same[i].indexes != indexes)
						i++;
					if (i == same.size())
						same.insert_at(i = 0, Vertex{ indexes, 0 });
					result.vertices[j] = same[i].number;
				}

				if (pass)
					mesh.faces.push_back(result);
			}

			if (pass)
				break;

			for (uint i = 0; i < positions.size(); i++) {
				for (auto &it : vertices[i]) {
					it.number = mesh.positions.size();
					mesh.positions.push_back(positions[i]);
					mesh.normals.push_back(normals[it.indexes[0]]);

					if (!colors.empty())
						mesh.colors.push_back(colors[it.indexes[1]]);
					for (uint layer = 0; layer < texCoords.size(); layer++)
						mesh.texCoords[layer].push_back(texCoords[layer].empty() ? Math::Vector2d() : texCoords[layer][it.indexes[layer + 2]]);
				}
			}
		}
	}
}

} // End of namespace Director
