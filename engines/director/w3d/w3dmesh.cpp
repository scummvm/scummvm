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

	struct VertexHash {
		uint operator()(const Common::Array<uint32> &key) const {
			uint hash = 0;
			for (uint32 it : key)
				hash = hash * 31 + it;
			return hash;
		}
	};

	meshes.clear();
	shaders.clear();
	hasNewShaders = true;
	Common::Array<Common::HashMap<Common::Array<uint32>, uint32, VertexHash> > vertices;	// Which are already there
	for (auto &face : faces) {
		uint index = 0;
		while (index < shaders.size() && !shaders[index].equalsIgnoreCase(face.shader))
			index++;
		if (index == shaders.size()) {
			shaders.push_back(face.shader);
			meshes.push_back(W3DMesh());
			meshes[index].texCoords.resize(texCoords.size());
			vertices.resize(shaders.size());
		}

		W3DMesh &mesh = meshes[index];
		W3DFace result;
		for (int j = 0; j < 3; j++) {
			Common::Array<uint32> key;
			key.push_back(face.positions.vertices[j]);
			key.push_back(face.normals.vertices[j]);
			key.push_back(face.colors.vertices[j]);
			for (auto &it : face.texCoords)
				key.push_back(it.vertices[j]);

			if (!vertices[index].contains(key)) {
				vertices[index][key] = mesh.positions.size();
				mesh.positions.push_back(positions[key[0]]);
				mesh.normals.push_back(normals[key[1]]);
				if (!colors.empty())
					mesh.colors.push_back(colors[key[2]]);
				for (uint i = 0; i < texCoords.size(); i++)
					mesh.texCoords[i].push_back(key[i + 3] < texCoords[i].size() ? texCoords[i][key[i + 3]] : Math::Vector2d());
			}
			result.vertices[j] = vertices[index][key];
		}
		mesh.faces.push_back(result);
	}
}

} // End of namespace Director
