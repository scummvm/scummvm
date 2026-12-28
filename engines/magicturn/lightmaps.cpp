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

#include "common/textconsole.h"

#include "magicturn/lightmaps.h"
#include "magicturn/materialmanager.h"

namespace MagicTurn {

static const int kTextureDataSize = 0x8020;

LightMaps::LightMaps(const Model &house, Renderer &gfx) : _gfx(gfx) {
	const int kNameSize = 32;
	if (!_textureFile.open("lightmps.tex"))
		error("Could not open lightmps.tex");
	_textures.resize(_textureFile.size() / kTextureDataSize);

	const Common::Array<Model::Node> &nodes = house.getNodes();
	const Color white = {255, 255, 255, 255};
	_colors.resize(house.getPositions().size(), white);
	_texCoords.resize(house.getPositions().size());
	_patches.resize(nodes.size());

	Common::File file;
	if (!file.open("lightmps.inf"))
		error("Could not open lightmps.inf");
	while (file.pos() < file.size()) {
		const Common::String name = file.readString(0, kNameSize);
		uint node = 0;
		while (node < nodes.size() && !nodes[node].name.equalsIgnoreCase(name))
			node++;
		if (node == nodes.size())
			error("Unknown node %s in lightmps.inf", name.c_str());
		loadNode(house, node, file);
	}
}

/** The vertices of a mesh are contiguous */
static uint32 findFirstVertex(const Model &model, const Model::Mesh &mesh) {
	uint32 firstVertex = model.getPositions().size();
	for (int i = 0; i < mesh.batchCount; i++) {
		const Model::Batch &batch = model.getBatches()[mesh.firstBatch + i];
		for (int j = 0; j < batch.indexCount; j++)
			firstVertex = MIN<uint32>(firstVertex, batch.firstVertex + model.getIndices()[batch.firstIndex + j]);
	}
	return firstVertex;
}

void LightMaps::loadNode(const Model &house, int nodeNumber, Common::SeekableReadStream &stream) {
	const Model::Node &node = house.getNodes()[nodeNumber];
	const uint levelCount = stream.readUint32LE();
	for (uint level = 0; level < levelCount; level++) {
		const uint16 mesh = level < Model::kLevelCount ? node.meshes[level] : (uint16)Model::kNone;
		if (mesh == Model::kNone)
			error("Too many levels of detail for %s in lightmps.inf", node.name.c_str());
		const uint32 firstVertex = findFirstVertex(house, house.getMeshes()[mesh]);
		const uint32 vertexCount = stream.readUint32LE();
		if (vertexCount > _colors.size() - firstVertex)
			error("Too many vertices for %s in lightmps.inf", node.name.c_str());
		for (uint32 i = 0; i < vertexCount; i++) {
			Color &color = _colors[firstVertex + i];
			color.b = stream.readByte();
			color.g = stream.readByte();
			color.r = stream.readByte();
			stream.skip(1);
		}
		if (level > 0)
			continue;

		for (uint32 i = 0; i < vertexCount; i++) {
			_texCoords[firstVertex + i].setX(stream.readFloatLE());
			_texCoords[firstVertex + i].setY(stream.readFloatLE());
		}
		const uint32 triangleCount = stream.readUint32LE();
		if (triangleCount > house.getIndices().size() / 3)
			error("Too many triangles for %s in lightmps.inf", node.name.c_str());
		Common::Array<int32> triangleTextures(triangleCount);
		for (int32 &texture : triangleTextures)
			texture = stream.readSint32LE();
		addPatches(house, nodeNumber, triangleTextures);
	}
}

/** @param triangleTextures	negative for the triangles that have no light map */
void LightMaps::addPatches(const Model &house, int node, const Common::Array<int32> &triangleTextures) {
	const Model::Mesh &mesh = house.getMeshes()[house.getNodes()[node].meshes[0]];
	uint triangle = 0;
	for (int i = 0; i < mesh.batchCount; i++) {
		const Model::Batch *batch = &house.getBatches()[mesh.firstBatch + i];
		if (batch->flags & Model::kBatchPortal)
			continue;
		int lastTexture = -1;
		for (int j = 0; j < batch->indexCount; j += 3, triangle++) {
			const int texture = triangle < triangleTextures.size() ? triangleTextures[triangle] : -1;
			if (texture >= (int)_textures.size())
				error("Invalid light map %d", texture);
			if (texture >= 0 && texture != lastTexture)
				_patches[node].push_back({texture, batch, batch->firstIndex + j, 0});
			if (texture >= 0)
				_patches[node].back().indexCount += 3;
			lastTexture = texture;
		}
	}
}

const Texture *LightMaps::getTexture(int number) {
	if (!_textures[number]) {
		_textureFile.seek(number * kTextureDataSize);
		_textures[number].reset(MaterialManager::loadTexture(_textureFile, _gfx));
	}
	return _textures[number].get();
}

} // End of namespace MagicTurn
