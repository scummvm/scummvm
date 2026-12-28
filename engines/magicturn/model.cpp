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

#include "common/debug.h"
#include "common/file.h"
#include "common/ptr.h"
#include "common/textconsole.h"

#include "math/quat.h"

#include "magicturn/detection.h"
#include "magicturn/model.h"
#include "magicturn/nresarchive.h"

namespace MagicTurn {

/** The types of the entries in a model archive */
enum ModelEntryType {
	kEntryNodes = 1,
	kEntryMeshes = 2,
	kEntryPositions = 3,
	kEntryNormals = 4,
	kEntryTexCoords = 5,
	kEntryIndices = 6,
	kEntryAnimKeys = 8,
	kEntryNodeNames = 9,
	kEntryBatches = 13,
	kEntryFrameTable = 19
};

typedef Common::ScopedPtr<Common::SeekableReadStream> StreamPtr;

Model::Model(const Common::String &name) : _name(name), _frameCount(0), _radius(0.0f) {
	debugC(kDebugLoading, "Loading model %s", name.c_str());
	const NResArchive archive(Common::Path(name + ".msh"));
	loadNodes(archive);
	loadMeshes(archive);
	loadBatches(archive);
	loadVertices(archive);
	loadAnimKeys(archive);
	loadMaterials();
	loadAnimations();
	validate();
}

void Model::loadNodes(const NResArchive &archive) {
	const int kNodeSize = 38;
	const int kNameSize = 32;

	StreamPtr stream(archive.createReadStreamForType(kEntryNodes));
	StreamPtr names(archive.createReadStreamForType(kEntryNodeNames));
	_nodes.resize(stream->size() / kNodeSize);
	for (Node &node : _nodes) {
		stream->skip(2); // Flags
		node.parent = stream->readUint16LE();
		node.frameTable = stream->readUint16LE();
		node.restKey = stream->readUint16LE();
		for (uint16 &mesh : node.meshes)
			mesh = stream->readUint16LE();
		stream->skip(2 * 2 * kLevelCount); // Alternate meshes, never used by this game
		node.name = names->readString(0, kNameSize);
	}
}

void Model::loadMeshes(const NResArchive &archive) {
	const int kHeaderSize = 140;
	const int kSphereOffset = 96;
	const int kMeshSize = 68;

	StreamPtr stream(archive.createReadStreamForType(kEntryMeshes));
	if (stream->size() < kHeaderSize)
		error("Invalid meshes in model %s", _name.c_str());
	stream->seek(kSphereOffset);
	_center.readFromStream(stream.get());
	_radius = stream->readFloatLE();

	stream->seek(kHeaderSize);
	_meshes.resize((stream->size() - kHeaderSize) / kMeshSize);
	for (Mesh &mesh : _meshes) {
		stream->skip(4); // Range of triangles, used for the shadows
		mesh.firstBatch = stream->readUint16LE();
		mesh.batchCount = stream->readUint16LE();
		Math::Vector3d min, max;
		min.readFromStream(stream.get());
		max.readFromStream(stream.get());
		mesh.boundingBox = Math::AABB(min, max);
		mesh.center.readFromStream(stream.get());
		mesh.radius = stream->readFloatLE();
		stream->skip(20);
	}
}

void Model::loadBatches(const NResArchive &archive) {
	const int kBatchSize = 20;

	StreamPtr stream(archive.createReadStreamForType(kEntryBatches));
	_batches.resize(stream->size() / kBatchSize);
	for (Batch &batch : _batches) {
		batch.flags = stream->readUint32LE();
		batch.material = stream->readByte();
		stream->skip(1);
		batch.portalNode = stream->readUint16LE();
		batch.indexCount = stream->readUint16LE();
		batch.firstIndex = stream->readUint32LE();
		batch.vertexCount = stream->readUint16LE();
		batch.firstVertex = stream->readUint32LE();
	}
}

void Model::loadVertices(const NResArchive &archive) {
	StreamPtr positions(archive.createReadStreamForType(kEntryPositions));
	StreamPtr normals(archive.createReadStreamForType(kEntryNormals));
	StreamPtr texCoords(archive.createReadStreamForType(kEntryTexCoords));
	const uint vertexCount = positions->size() / 12;
	_positions.resize(vertexCount);
	_normals.resize(vertexCount);
	_texCoords.resize(vertexCount);
	for (uint vertex = 0; vertex < vertexCount; vertex++) {
		_positions[vertex].readFromStream(positions.get());
		for (int i = 0; i < 3; i++)
			_normals[vertex].setValue(i, normals->readSByte() / 127.0f);
		normals->skip(1);
		for (int i = 0; i < 2; i++)
			_texCoords[vertex].setValue(i, texCoords->readUint16LE() / 1024.0f);
	}

	StreamPtr indices(archive.createReadStreamForType(kEntryIndices));
	_indices.resize(indices->size() / 2);
	for (uint16 &index : _indices)
		index = indices->readUint16LE();
}

void Model::loadAnimKeys(const NResArchive &archive) {
	const int kKeySize = 24;

	StreamPtr stream(archive.createReadStreamForType(kEntryAnimKeys));
	_keys.resize(stream->size() / kKeySize);
	for (AnimKey &key : _keys) {
		key.position.readFromStream(stream.get());
		stream->skip(4); // Frame number, already in the frame table
		for (float &component : key.rotation)
			component = stream->readSint16LE() / 32767.0f;
	}

	const NResArchive::Entry *entry = archive.findEntry(kEntryFrameTable);
	if (!entry)
		return;
	_frameCount = entry->attribute2;
	stream.reset(archive.createReadStreamForEntry(*entry));
	_frameTable.resize(stream->size() / 2);
	for (uint16 &key : _frameTable)
		key = stream->readUint16LE();
}

void Model::loadMaterials() {
	const Common::Path filename(_name + ".wea");
	Common::File file;
	if (!file.open(filename))
		error("Could not open %s", filename.toString().c_str());

	// The first line has the material count, each of the others has the number and the name of a material
	const uint count = atoi(file.readLine().c_str());
	while (_materials.size() < count && !file.eos()) {
		const Common::String line = file.readLine();
		const size_t space = line.findFirstOf(' ');
		if (space == Common::String::npos)
			break;
		_materials.push_back(line.substr(space + 1));
		_materials.back().trim();
	}
	if (_materials.size() != count)
		error("Invalid material count in %s", filename.toString().c_str());
}

void Model::loadAnimations() {
	// Each line has the frame count of an animation. The models without this file have a single frame.
	Common::File file;
	int frame = 0;
	if (file.open(Common::Path(_name + ".ani"))) {
		while (!file.eos()) {
			const int count = atoi(file.readLine().c_str());
			if (count <= 0)
				break;
			_animations.push_back({frame, count});
			frame += count;
		}
	}
	if (_animations.empty()) {
		_animations.push_back({0, 1});
		frame = 1;
	}
	if (_frameCount == 0)
		_frameCount = 1;
	if (frame != _frameCount)
		error("The animations of model %s have %d frames instead of %d", _name.c_str(), frame, _frameCount);

	for (uint i = 0; i < _animations.size(); i++) {
		for (int j = 0; j < _animations[i].frameCount; j++)
			_frameAnimations.push_back(i);
	}
}

// Check all the indices, so that nothing else needs to do it
void Model::validate() const {
	bool valid = !_nodes.empty();
	for (uint i = 0; i < _nodes.size(); i++) {
		const Node &node = _nodes[i];
		valid = valid && (i == 0 ? node.parent == kNone : node.parent < i);
		valid = valid && node.restKey < _keys.size();
		valid = valid && (node.frameTable == kNone || node.frameTable + (uint)_frameCount <= _frameTable.size());
		for (int level = 0; level < kLevelCount; level++) {
			if (node.meshes[level] != kNone)
				valid = valid && node.meshes[level] < _meshes.size() && (level == 0 || node.meshes[level - 1] != kNone);
		}
	}
	for (uint16 key : _frameTable)
		valid = valid && key < _keys.size();
	for (const Mesh &mesh : _meshes)
		valid = valid && mesh.firstBatch + (uint)mesh.batchCount <= _batches.size();
	for (const Batch &batch : _batches) {
		valid = valid && batch.material < _materials.size() && batch.indexCount % 3 == 0;
		valid = valid && batch.firstIndex <= _indices.size() && batch.indexCount <= _indices.size() - batch.firstIndex;
		valid = valid && batch.firstVertex <= _positions.size() && batch.vertexCount <= _positions.size() - batch.firstVertex;
		for (uint i = 0; valid && i < batch.indexCount; i++)
			valid = _indices[batch.firstIndex + i] < batch.vertexCount;
	}
	if (!valid)
		error("Invalid model %s", _name.c_str());
}

// Unlike Math::Quaternion::slerpQuat(), this does not take the shortest path
static void interpolateRotation(const float *from, const float *to, float amount, float *result) {
	const float kEpsilon = 1e-5f;
	float cosine = 0.0f;
	for (int i = 0; i < 4; i++)
		cosine += from[i] * to[i];

	if (cosine + 1.0f <= kEpsilon) {
		// The quaternions are opposite, so any perpendicular one will do
		const float a = sin((1.0f - amount) * M_PI_2);
		const float b = sin(amount * M_PI_2);
		result[0] = from[0] * a + from[3] * b;
		result[1] = from[1] * a - from[2] * b;
		result[2] = from[2] * a + from[1] * b;
		result[3] = from[3] * a - from[0] * b;
		return;
	}

	float a = 1.0f - amount;
	float b = amount;
	if (1.0f - cosine > kEpsilon) {
		const float angle = acos(cosine);
		a = sin(a * angle) / sin(angle);
		b = sin(b * angle) / sin(angle);
	}
	for (int i = 0; i < 4; i++)
		result[i] = from[i] * a + to[i] * b;
}

Model::AnimKey Model::interpolateKeys(const Node &node, int frame) const {
	if (frame < 0 || frame >= _frameCount)
		error("Invalid frame %d of model %s", frame, _name.c_str());
	if (node.frameTable == kNone)
		return _keys[node.restKey];

	// Find the range of frames that have the same key
	const uint16 *frameTable = &_frameTable[node.frameTable];
	int first = frame;
	int last = frame;
	while (first > 0 && frameTable[first - 1] == frameTable[frame])
		first--;
	while (last < _frameCount - 1 && frameTable[last + 1] == frameTable[frame])
		last++;

	// All the animations are loops, the last key is followed by the first one
	int next = last + 1;
	if (next == _frameCount || _frameAnimations[next] != _frameAnimations[last]) {
		next = first;
		while (next > 0 && _frameAnimations[next - 1] == _frameAnimations[next])
			next--;
	}

	const AnimKey &from = _keys[frameTable[frame]];
	const AnimKey &to = _keys[frameTable[next]];
	const float amount = (float)(frame - first) / (last - first + 1);
	AnimKey key;
	key.position = from.position + (to.position - from.position) * amount;
	interpolateRotation(from.rotation, to.rotation, amount, key.rotation);
	return key;
}

Math::Vector3d Model::getCenter(int frame) const {
	return _center + interpolateKeys(_nodes[0], frame).position;
}

Math::Matrix4 Model::getNodeMatrix(int node, int frame) const {
	// The original uses row vectors, so the rotation has to be inverted
	const AnimKey key = interpolateKeys(_nodes[node], frame);
	const Math::Quaternion rotation(-key.rotation[1], -key.rotation[2], -key.rotation[3], key.rotation[0]);
	Math::Matrix4 matrix = rotation.toMatrix();
	matrix.setPosition(key.position);
	return matrix;
}

void Model::getPose(int frame, Common::Array<Math::Matrix4> &pose) const {
	pose.resize(_nodes.size());
	for (uint i = 0; i < _nodes.size(); i++) {
		pose[i] = getNodeMatrix(i, frame);
		if (i > 0)
			pose[i] = pose[_nodes[i].parent] * pose[i];
	}
}

} // End of namespace MagicTurn
