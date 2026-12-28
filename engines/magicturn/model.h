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

#ifndef MAGICTURN_MODEL_H
#define MAGICTURN_MODEL_H

#include "common/array.h"
#include "common/str.h"

#include "math/aabb.h"
#include "math/matrix4.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

namespace MagicTurn {

class NResArchive;

/**
 * A model (*.msh) with its materials (*.wea) and the lengths of its animations (*.ani)
 *
 * It is a tree of rigid nodes, there is no skinning: the animations only move the nodes.
 */
class Model {
public:
	enum {
		kNone = 0xFFFF,
		kLevelCount = 5
	};

	enum BatchFlag {
		kBatchDoubleSided = 1 << 1,
		kBatchPortal = 1 << 3 // An invisible opening between two rooms
	};

	struct Node {
		Common::String name;
		uint16 parent;              // kNone for the root, which is the first node. The parents come before their children.
		uint16 frameTable;          // Index of the first frame in _frameTable, or kNone if the node does not move
		uint16 restKey;             // Used if the node does not move
		uint16 meshes[kLevelCount]; // One for each level of detail, the first one is the most detailed
	};

	struct Mesh {
		uint16 firstBatch;
		uint16 batchCount;
		Math::AABB boundingBox;
		Math::Vector3d center; // Bounding sphere
		float radius;
	};

	/** Some triangles with the same material */
	struct Batch {
		uint32 flags;
		uint8 material;
		uint16 portalNode; // The room on the other side of a portal
		uint16 indexCount;
		uint16 vertexCount;
		uint32 firstIndex;
		uint32 firstVertex; // To be added to the indices
	};

	struct Animation {
		int firstFrame;
		int frameCount;
	};

	explicit Model(const Common::String &name);

	const Common::String &getName() const { return _name; }
	const Common::Array<Node> &getNodes() const { return _nodes; }
	const Common::Array<Mesh> &getMeshes() const { return _meshes; }
	const Common::Array<Batch> &getBatches() const { return _batches; }
	const Common::Array<uint16> &getIndices() const { return _indices; }
	const Common::Array<Common::String> &getMaterials() const { return _materials; }
	const Common::Array<Animation> &getAnimations() const { return _animations; }

	// Vertex attributes
	const Common::Array<Math::Vector3d> &getPositions() const { return _positions; }
	const Common::Array<Math::Vector3d> &getNormals() const { return _normals; }
	const Common::Array<Math::Vector2d> &getTexCoords() const { return _texCoords; }

	// Bounding sphere
	Math::Vector3d getCenter(int frame) const;
	float getRadius() const { return _radius; }

	/** Get the transformation of a node, relative to its parent */
	Math::Matrix4 getNodeMatrix(int node, int frame) const;

	/** Get the transformations of all the nodes, relative to the model */
	void getPose(int frame, Common::Array<Math::Matrix4> &pose) const;

private:
	struct AnimKey {
		Math::Vector3d position;
		float rotation[4]; // Quaternion: w, x, y, z
	};

	void loadNodes(const NResArchive &archive);
	void loadMeshes(const NResArchive &archive);
	void loadBatches(const NResArchive &archive);
	void loadVertices(const NResArchive &archive);
	void loadAnimKeys(const NResArchive &archive);
	void loadMaterials();
	void loadAnimations();
	void validate() const;

	AnimKey interpolateKeys(const Node &node, int frame) const;

	Common::String _name;
	Common::Array<Node> _nodes;
	Common::Array<Mesh> _meshes;
	Common::Array<Batch> _batches;
	Common::Array<Math::Vector3d> _positions;
	Common::Array<Math::Vector3d> _normals;
	Common::Array<Math::Vector2d> _texCoords;
	Common::Array<uint16> _indices;
	Common::Array<AnimKey> _keys;
	Common::Array<uint16> _frameTable;      // The key of each frame, for each of the nodes that move
	Common::Array<uint16> _frameAnimations; // The animation of each frame
	Common::Array<Common::String> _materials;
	Common::Array<Animation> _animations;
	int _frameCount;
	Math::Vector3d _center;
	float _radius;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_MODEL_H
