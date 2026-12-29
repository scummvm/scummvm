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
#include "common/endian.h"
#include "common/textconsole.h"

#include "director/director.h"
#include "graphics/surface.h"

#include "director/w3d/w3d.h"
#include "director/vendor/u3d/CIFXBitStreamX.h"
#include "director/vendor/u3d/IFXACContext.h"

namespace Director {

// A W3D file is a list of blocks: type, size, and data padded to 4 bytes.
// All blocks are little-endian bit streams, partly compressed. They refer to
// each other by name.
//
// The geometry is stored as a coarse mesh and a list of changes which add
// more and more detail. Vertices are predicted from those of the faces
// touched by a change, only the quantized difference is stored.

enum {
	kW3DBlockMaterial = 0xFFFFFF10,
	kW3DBlockTexture = 0xFFFFFF20,
	kW3DBlockTextureContinuation = 0xFFFFFF21,
	kW3DBlockShaderOld = 0xFFFFFF30,
	kW3DBlockShaderLitTexture = 0xFFFFFF36,
	kW3DBlockSyncTableOld = 0xFFFFFF44,
	kW3DBlockModel = 0xFFFFFF45,
	kW3DBlockGeometryOld = 0xFFFFFF46,
	kW3DBlockSyncTable = 0xFFFFFF47,
	kW3DBlockGeometry = 0xFFFFFF49,
	kW3DBlockBones = 0xFFFFFF4B,
	kW3DBlockLight = 0xFFFFFF50,
	kW3DBlockMotionOld = 0xFFFFFF65,
	kW3DBlockMotion = 0xFFFFFF67,
	kW3DBlockGroupNode = 0xFFFFFF70,
	kW3DBlockLightNode = 0xFFFFFF71,
	kW3DBlockModelNode = 0xFFFFFF72,
	kW3DBlockViewNodeOld = 0xFFFFFF73,
	kW3DBlockViewNode = 0xFFFFFF74,
	kW3DBlockMotionPlayerOld = 0xFFFFFF92,
	kW3DBlockLod = 0xFFFFFF94,
	kW3DBlockMotionPlayer = 0xFFFFFF96
};

enum {
	kW3DElephantOld = 256
};

// Compression contexts of the geometry
enum {
	kContextNumVertices = 1,
	kContextNumFaces,
	kContextNumUpdates,
	kContextNumTouched,
	kContextPositionFace,
	kContextPositionCorner,
	kContextPositionSign,
	kContextPositionDiff,
	kContextNormalFace,
	kContextNormalCorner,
	kContextNormalSign,
	kContextNormalZ,
	kContextNormalAngle,		// Not used, the angles are uniform
	kContextTexCoordCorner,
	kContextTexCoordFace,
	kContextTexCoordSign,
	kContextTexCoordDiff,
	kContextNumBones,
	kContextBoneIndex,
	kContextBoneWeight,
	kContextUpdateFace,
	kContextUpdateCorner,
	kContextUpdateUp,
	kContextUpdateDown,
	kContextIndexType,
	kContextIndexNew,
	kContextIndexFace,
	kContextIndexOffset,
	kContextFaceFlags,
	kContextCornerFlags,
	kContextNeighborCorner,
	kContextNeighborMesh,
	kContextNeighborFace,
	kContextNeighborJumpFace,
	kContextNeighborJumpCount,
	kContextNeighborUpdateFace
};

// Limits for damaged files. The end of the data does not stop a long loop
// soon enough, as a compressed value may take next to no space.
static const uint32 kMaxCount = 0x100000;
static const uint32 kMaxBones = 256;

enum W3DBoneAttributes {
	kW3DBoneConstraint = 0x01,		// And the next two bits, for each axis
	kW3DBoneLimited = 0x08,			// And the next two bits, for each axis
	kW3DBoneHasLinks = 0x40,
	kW3DBoneHasJoints = 0x80
};

struct W3DWorld::MeshState {
	uint32 numVertices = 0;
	uint32 numFaces = 0;
	uint32 numUpdates = 0;
	uint32 numChanges = 0;
	bool hasPositions = false;
	bool hasNormals = false;

	Common::Array<uint32> changeResolutions;
	uint32 change = 0;
	uint32 updatesRead = 0;
	Common::Array<W3DUpdate> pendingUpdates;
};

struct W3DWorld::ModelState {
	Common::Array<MeshState> meshes;
	bool hasNeighbors = false;
	bool hasSyncTable = false;
	float positionQuant = 0;
	float texCoordQuant = 0;
	float normalQuant = 0;
	float angleQuant = 0;
	float weightQuant = 0;
	uint32 resolution = 0;
};

static Math::Vector3d readVector3(CIFXBitStreamX &stream) {
	float x = stream.ReadF32X();
	float y = stream.ReadF32X();
	float z = stream.ReadF32X();
	return Math::Vector3d(x, y, z);
}

static Math::Vector4d readVector4(CIFXBitStreamX &stream) {
	float x = stream.ReadF32X();
	float y = stream.ReadF32X();
	float z = stream.ReadF32X();
	float w = stream.ReadF32X();
	return Math::Vector4d(x, y, z, w);
}

static Math::Matrix4 readMatrix(CIFXBitStreamX &stream) {
	Math::Matrix4 matrix;
	for (int col = 0; col < 4; col++)
		for (int row = 0; row < 4; row++)
			matrix(row, col) = stream.ReadF32X();
	return matrix;
}

// A number below the limit, all are equally likely
static uint32 readUniform(CIFXBitStreamX &stream, uint32 limit) {
	if (limit == 0 || limit >= uACMaxRange - uACStaticFull)
		return stream.ReadU32X();

	uint32 value = stream.ReadCompressedU32X(uACStaticFull + limit);
	return value ? value - 1 : stream.ReadU32X();
}

template<typename T>
static void readSignedDiff(CIFXBitStreamX &stream, uint32 signContext, uint32 diffContext, float quant, T *result, int count) {
	byte sign = stream.ReadCompressedU8X(signContext);
	for (int i = 0; i < count; i++) {
		result[i] = stream.ReadCompressedU32X(diffContext) * (T)quant;
		if (sign & (1 << i))
			result[i] = -result[i];
	}
}

static Math::Vector3d readVectorDiff(CIFXBitStreamX &stream, uint32 signContext, uint32 diffContext, float quant) {
	float diff[3];
	readSignedDiff(stream, signContext, diffContext, quant, diff, 3);
	return Math::Vector3d(diff[0], diff[1], diff[2]);
}

bool W3DWorld::load(const byte *data, uint32 size) {
	if (size < 16 || memcmp(data, "IFX\0", 4)) {
		warning("W3DWorld::load(): Not a W3D file");
		return false;
	}

	debugC(3, kDebugLoading, "W3DWorld::load(): version %d, %d bytes", READ_LE_UINT32(data + 8), size);

	Common::Array<ModelState> states;
	uint32 pos = 0;

	while (size - pos >= 8) {
		uint32 type = READ_LE_UINT32(data + pos);
		uint32 blockSize = READ_LE_UINT32(data + pos + 4);
		pos += 8;
		if (blockSize > size - pos) {
			warning("W3DWorld::load(): Block 0x%08x at %d is cut off", type, pos - 8);
			return false;
		}

		debugC(5, kDebugLoading, "W3DWorld::load(): block 0x%08x at %d, %d bytes", type, pos - 8, blockSize);

		const byte *block = data + pos;
		CIFXBitStreamX stream(block, blockSize);
		bool ok = true;

		switch (type) {
		case kW3DBlockMaterial:
			ok = loadMaterial(stream);
			break;

		case kW3DBlockTexture:
		case kW3DBlockTextureContinuation:
			ok = loadTexture(stream, block, blockSize);
			break;

		case kW3DBlockShaderOld:
			ok = loadShader(stream, true);
			break;

		case kW3DBlockShaderLitTexture:
			ok = loadShader(stream, false);
			break;

		case kW3DBlockLight:
			ok = loadLight(stream);
			break;

		case kW3DBlockGroupNode:
			ok = loadNode(stream, kW3DNodeGroup);
			break;

		case kW3DBlockLightNode:
			ok = loadNode(stream, kW3DNodeLight);
			break;

		case kW3DBlockModelNode:
			ok = loadNode(stream, kW3DNodeModel);
			break;

		case kW3DBlockViewNodeOld:
			ok = loadNode(stream, kW3DNodeView, true);
			break;

		case kW3DBlockViewNode:
			ok = loadNode(stream, kW3DNodeView);
			break;

		case kW3DBlockModel:
			ok = loadModel(stream, states);
			break;

		case kW3DBlockBones:
			ok = loadBones(stream);
			break;

		case kW3DBlockSyncTableOld:
			stream.SetElephantX(kW3DElephantOld);
			// fallthrough
		case kW3DBlockSyncTable:
			ok = loadSyncTable(stream, states);
			break;

		case kW3DBlockGeometryOld:
			stream.SetElephantX(kW3DElephantOld);
			// fallthrough
		case kW3DBlockGeometry:
			ok = loadGeometry(stream, states);
			break;

		case kW3DBlockMotionOld:
			stream.SetElephantX(kW3DElephantOld);
			// fallthrough
		case kW3DBlockMotion:
			ok = loadMotion(stream);
			break;

		case kW3DBlockLod:
			ok = loadLod(stream);
			break;

		case kW3DBlockMotionPlayerOld:
		case kW3DBlockMotionPlayer:
			ok = loadMotionPlayer(stream, type == kW3DBlockMotionPlayerOld);
			break;

		default:
			debugC(3, kDebugLoading, "W3DWorld::load(): Skipping block 0x%08x at %d", type, pos - 8);
			break;
		}

		if (!ok || stream.err()) {
			warning("W3DWorld::load(): Block 0x%08x at %d is damaged", type, pos - 8);
			return false;
		}

		pos += blockSize;
		pos += MIN<uint32>(-pos & 3, size - pos);
	}

	if (!finishModels(states))
		return false;

	// The motions and bones may be stored after their players
	for (auto &node : _nodes) {
		for (W3DMotionPlayer *player : { &node->keyframePlayer, &node->bonesPlayer }) {
			for (auto &it : player->playList) {
				int index = find(_motions, it.name);
				if (index >= 0)
					it.motion = _motions[index];
			}

			player->start();
		}

		updateSkeleton(*node);

		if (W3DModelResource *resource = getModelResource(*node)) {
			if (node->bonesPlayer.attached)
				resource->addModifier("bonesPlayer");
			if (node->keyframePlayer.attached)
				resource->addModifier("keyframePlayer");
		}
	}

	return true;
}

bool W3DWorld::loadMaterial(CIFXBitStreamX &stream) {
	W3DMaterial material;
	material.name = stream.ReadIFXStringX();
	uint32 attributes = stream.ReadU32X();

	if (attributes & 0x01)
		material.ambient = readVector4(stream);
	if (attributes & 0x02)
		material.diffuse = readVector4(stream);
	if (attributes & 0x04)
		material.specular = readVector4(stream);
	if (attributes & 0x08)
		material.emissive = readVector4(stream);
	if (attributes & 0x10)
		material.reflectivity = stream.ReadF32X();
	if (attributes & 0x20)
		material.opacity = stream.ReadF32X();

	// Density and elasticity follow, not used

	_materials.push_back(material);
	return true;
}

bool W3DWorld::loadTexture(CIFXBitStreamX &stream, const byte *data, uint32 size) {
	Common::String name = stream.ReadIFXStringX();
	byte type = stream.ReadU8X();
	if (stream.err())
		return false;

	int index = find(_textures, name);
	if (index == -1) {
		index = _textures.size();
		_textures.push_back(Common::SharedPtr<W3DTexture>(new W3DTexture()));
		_textures.back()->source = kW3DTextureFromFile;
		_textures[index]->name = name;
	}

	W3DTexture &texture = *_textures[index];
	const bool isAlpha = type == kW3DTextureRaw8 || type == kW3DTextureZlib8 || type == kW3DTextureJpeg8;
	Common::Array<byte> &image = isAlpha ? texture.alphaData : texture.data;
	byte &oldType = isAlpha ? texture.alphaType : texture.type;
	if (type == kW3DTextureDeclaration && oldType)
		return true;	// The image is already there
	if (type != oldType)
		image.clear();
	oldType = type;

	uint32 header = 2 + name.size() + 1;

	// Every block of an image repeats its size
	if (!image.empty() && type != kW3DTextureJpeg24 && type != kW3DTextureJpeg8)
		header += type == kW3DTextureZlib8 ? 12 : 8;
	if (header > size)
		return false;

	image.push_back(Common::Array<byte>(data + header, size - header));

	return true;
}

bool W3DWorld::loadShader(CIFXBitStreamX &stream, bool isOld) {
	W3DShader shader;
	shader.name = stream.ReadIFXStringX();
	uint32 channels = stream.ReadU32X();
	if (!isOld)
		stream.ReadU32X();	// Layers which use the alpha channel of their texture

	if (channels & 1)
		shader.material = stream.ReadIFXStringX();

	for (uint i = 0; i < 8; i++) {
		if (!(channels & (0x10000 << i)))
			continue;

		W3DTextureLayer layer;
		layer.index = i;
		layer.texture = stream.ReadIFXStringX();
		layer.intensity = stream.ReadF32X();
		if (isOld) {	// Nothing else is stored
			shader.layers.push_back(layer);
			continue;
		}

		layer.blendFunction = stream.ReadU8X();
		layer.blendSource = stream.ReadU8X();
		layer.blendConstant = stream.ReadF32X();
		layer.mode = stream.ReadU8X();
		layer.textureTransform = readMatrix(stream);
		layer.wrapTransform = readMatrix(stream);
		layer.repeatU = layer.repeatV = stream.ReadU8X() != 0;
		shader.layers.push_back(layer);
	}

	_shaders.push_back(Common::SharedPtr<W3DShader>(new W3DShader(shader)));
	return true;
}

bool W3DWorld::loadLight(CIFXBitStreamX &stream) {
	W3DLight light;
	light.name = stream.ReadIFXStringX();

	byte type = stream.ReadU8X();
	if (type > kW3DLightSpot)
		return false;
	light.type = (W3DLightType)type;

	byte attributes = stream.ReadU8X();
	light.enabled = attributes & 1;
	light.specular = attributes & 2;
	light.spotDecay = attributes & 4;
	light.color = readVector3(stream);
	light.attenuation = readVector3(stream);
	light.spotAngle = stream.ReadF32X();

	_lights.push_back(Common::SharedPtr<W3DLight>(new W3DLight(light)));
	return true;
}

bool W3DWorld::loadNode(CIFXBitStreamX &stream, W3DNodeType type, bool isOldView) {
	W3DNode node;
	node.type = type;
	node.name = stream.ReadIFXStringX();
	node.parent = stream.ReadIFXStringX();
	node.userData.text = stream.ReadIFXStringX();
	node.transform = readMatrix(stream);

	switch (type) {
	case kW3DNodeGroup:
		break;

	case kW3DNodeLight:
		node.resource = stream.ReadIFXStringX();
		break;

	case kW3DNodeModel:
		node.resource = stream.ReadIFXStringX();
		node.style = stream.ReadIFXStringX();
		node.visibility = stream.ReadU32X() & 3;
		node.shader = stream.ReadIFXStringX();
		break;

	case kW3DNodeView:
		if (!isOldView) {
			const uint32 attributes = stream.ReadU32X();
			node.orthographic = attributes & 1;
			node.fogEnabled = attributes & 4;
			node.fogMode = (W3DFogMode)MIN<int>(attributes >> 3 & 3, kW3DFogExponential2);
		}

		node.hither = stream.ReadF32X();
		node.yon = stream.ReadF32X();
		node.fieldOfView = stream.ReadF32X();

		if (!isOldView) {
			int rect[4];	// Position and size
			for (int i = 0; i < 4; i++)
				rect[i] = (int)CLIP<float>(stream.ReadF32X(), -8192, 8192);
			if (rect[2] > 0 && rect[3] > 0)
				node.rect = Common::Rect(rect[0], rect[1], rect[0] + rect[2], rect[1] + rect[3]);

			stream.ReadU32X();			// Which buffers are cleared
			node.clearColor = readVector3(stream);
			for (int i = 0; i < 6; i++)	// Alpha, accumulation buffer, depth
				stream.ReadF32X();

			stream.ReadU32X();			// Stencil
			for (int i = 0; i < 3; i++)	// Root node, next view and tracked node
				stream.ReadIFXStringX();

			node.orthoHeight = stream.ReadF32X();
			node.fogColor = readVector3(stream);
			stream.ReadF32X();
			node.fogNear = stream.ReadF32X();
			node.fogFar = stream.ReadF32X();
		}
		break;
	}

	node.order = _nodeOrder++;
	_nodes.push_back(Common::SharedPtr<W3DNode>(new W3DNode(node)));
	return true;
}

bool W3DWorld::loadModel(CIFXBitStreamX &stream, Common::Array<ModelState> &states) {
	W3DModelResource model;
	ModelState state;

	model.name = stream.ReadIFXStringX();
	state.hasNeighbors = model.canSubdivide = (stream.ReadU32X() & 2) != 0;

	uint32 numMeshes = stream.ReadU32X();
	if (numMeshes > kMaxCount)
		return false;

	for (uint i = 0; i < numMeshes && !stream.err(); i++) {
		MeshState mesh;
		mesh.numVertices = stream.ReadU32X();
		mesh.numFaces = stream.ReadU32X();
		mesh.numUpdates = stream.ReadU32X();
		mesh.numChanges = stream.ReadU32X();
		if (MAX(mesh.numVertices, mesh.numFaces) > kMaxCount || MAX(mesh.numUpdates, mesh.numChanges) > kMaxCount)
			return false;

		stream.ReadF32X();	// Bias of the sync table

		uint32 attributes = stream.ReadU32X();
		mesh.hasPositions = attributes & 1;
		mesh.hasNormals = attributes & 2;
		state.meshes.push_back(mesh);

		model.meshes.push_back(W3DMesh());
		model.meshes.back().texCoords.resize((attributes >> 4) & 15);
	}

	uint32 numStyles = stream.ReadU32X();
	if (numStyles > kMaxCount)
		return false;

	for (uint i = 0; i < numStyles && !stream.err(); i++) {
		W3DStyle style;
		style.name = stream.ReadIFXStringX();
		for (uint j = 0; j < numMeshes && !stream.err(); j++)
			style.shaders.push_back(stream.ReadIFXStringX());
		model.styles.push_back(style);
	}

	model.boundingCenter = readVector3(stream);
	model.boundingRadius = stream.ReadF32X();
	model.lod.bias = stream.ReadF32X();

	state.positionQuant = stream.ReadF32X();
	state.texCoordQuant = stream.ReadF32X();
	state.normalQuant = stream.ReadF32X();
	state.angleQuant = stream.ReadF32X();
	state.weightQuant = stream.ReadF32X();
	model.maxResolution = stream.ReadU32X();

	// The states are found by the index of their model
	int index = find(_modelResources, model.name);
	if (index != -1) {
		*_modelResources[index] = model;
		states[index] = state;
	} else {
		_modelResources.push_back(Common::SharedPtr<W3DModelResource>(new W3DModelResource(model)));
		states.push_back(state);
	}

	return true;
}

bool W3DWorld::loadBones(CIFXBitStreamX &stream) {
	int index = find(_modelResources, stream.ReadIFXStringX());
	uint32 count = stream.ReadU32X();
	if (index == -1 || count > kMaxBones)
		return false;
	if (count == 0)
		return true;

	Common::SharedPtr<W3DSkeleton> skeleton(new W3DSkeleton());
	for (uint32 i = 0; i < count; i++) {
		W3DBone bone;
		bone.name = stream.ReadIFXStringX();
		bone.parent = (int32)stream.ReadU32X();
		if (bone.parent >= (int)i)
			return false;

		bone.length = stream.ReadF32X();
		bone.pose.position = readVector3(stream);
		float w = stream.ReadF32X();
		Math::Vector3d axis = readVector3(stream);
		bone.pose.rotation = Math::Quaternion(axis.x(), axis.y(), axis.z(), w);

		// The rest is only for inverse kinematics, which Director does not use
		uint32 attributes = stream.ReadU32X();
		uint unused = 0;
		if (attributes & kW3DBoneHasLinks)
			unused += 2;	// Number and length
		if (attributes & kW3DBoneHasJoints)
			unused += 8;	// Center and scale of both ends
		for (int j = 0; j < 3; j++)
			if ((attributes & (kW3DBoneConstraint << j)) && (attributes & (kW3DBoneLimited << j)))
				unused += 2;	// Maximum and minimum
		while (unused--)
			stream.ReadF32X();

		if (stream.err())
			return false;
		skeleton->bones.push_back(bone);
	}
	// The number of weights of each mesh follows

	skeleton->calculateReference();
	_modelResources[index]->skeleton = skeleton;
	return true;
}

// At which resolution each change of a mesh happens
bool W3DWorld::loadSyncTable(CIFXBitStreamX &stream, Common::Array<ModelState> &states) {
	int index = find(_modelResources, stream.ReadIFXStringX());
	if (index == -1)
		return false;

	ModelState &state = states[index];
	for (auto &mesh : state.meshes) {
		mesh.changeResolutions.clear();
		uint32 resolution = 0;
		for (uint32 i = 0; i < mesh.numChanges && !stream.err(); i++) {
			resolution += stream.ReadCompressedU32X(1);
			mesh.changeResolutions.push_back(resolution);
		}
	}

	state.hasSyncTable = true;
	return true;
}

bool W3DWorld::loadGeometry(CIFXBitStreamX &stream, Common::Array<ModelState> &states) {
	int index = find(_modelResources, stream.ReadIFXStringX());
	if (index == -1 || !states[index].hasSyncTable)
		return false;

	ModelState &state = states[index];
	uint32 count = stream.ReadU32X();
	if (count > kMaxCount)
		return false;

	for (uint32 i = 0; i < count; i++) {
		state.resolution++;

		bool isDone = true;
		for (uint j = 0; j < state.meshes.size(); j++) {
			MeshState &mesh = state.meshes[j];
			if (mesh.change >= mesh.numChanges)
				continue;

			isDone = false;
			if (mesh.changeResolutions[mesh.change] <= state.resolution &&
					!loadGeometryChange(stream, state, mesh, _modelResources[index]->meshes[j]))
				return false;
		}

		if (isDone)
			break;
	}
	return true;
}

// Reads which of the known vertices is closest to the new one
static bool readReference(CIFXBitStreamX &stream, uint32 cornerContext, uint32 faceContext, const W3DMesh &mesh,
		const Common::Array<uint32> &touched, uint32 &vertex, bool &hasVertex) {
	byte corner = stream.ReadCompressedU8X(cornerContext);
	hasVertex = corner != 4;
	if (!hasVertex)
		return true;

	uint32 face = stream.ReadCompressedU32X(faceContext);
	if (corner > 2 || face >= touched.size())
		return false;

	vertex = mesh.faces[touched[face]].vertices[corner];
	return true;
}

static bool readNormal(CIFXBitStreamX &stream, float quant, float angleQuant, const Math::Vector3d &reference, Math::Vector3d &normal) {
	if (!(quant > 0))
		return false;

	// The normal is stored in polar coordinates around the reference
	byte sign = stream.ReadCompressedU8X(kContextNormalSign);
	double z = MIN(stream.ReadCompressedU32X(kContextNormalZ) * quant, 1.0f);
	double radius = sqrt((1.0 - z) * (1.0 + z));
	double numAngles = 1.0 / quant * (M_PI / 2) * radius;
	if (numAngles > 0x10000)
		return false;

	uint32 angleIndex = readUniform(stream, 1 + (uint32)(0.5f + numAngles));
	double angle = radius > 0 ? angleIndex * angleQuant / radius : 0;
	double x = radius * cos(angle);
	double y = radius * sin(angle);

	if (sign & 1)
		x = -x;
	if (sign & 2)
		y = -y;
	if (sign & 4)
		z = -z;

	if (fabs(reference.z()) < 1) {
		double d = sqrt(1.0 - reference.z() * reference.z());
		double x1 = (x * reference.x() * reference.z() - y * reference.y()) / d + z * reference.x();
		double y1 = (x * reference.y() * reference.z() + y * reference.x()) / d + z * reference.y();
		z = -x * d + z * reference.z();
		x = x1;
		y = y1;
	}

	normal = Math::Vector3d(x, y, z);
	normal.normalize();
	return true;
}

bool W3DWorld::loadGeometryChange(CIFXBitStreamX &stream, const ModelState &model, MeshState &state, W3DMesh &mesh) {
	uint32 numVertices = stream.ReadCompressedU32X(kContextNumVertices);
	uint32 numUpdates = stream.ReadCompressedU32X(kContextNumUpdates);
	uint32 numFaces = stream.ReadCompressedU32X(kContextNumFaces);
	uint32 numTouched = stream.ReadCompressedU32X(kContextNumTouched);

	const uint32 firstVertex = mesh.positions.size();
	if (stream.err() || numVertices > state.numVertices - firstVertex ||
			numFaces > state.numFaces - mesh.faces.size() ||
			numUpdates > state.numUpdates - state.updatesRead || numTouched > mesh.faces.size())
		return false;

	// The updates of the previous resolution are not visible yet
	uint numDue = 0;
	for (; numDue < state.pendingUpdates.size() && state.pendingUpdates[numDue].resolution + 2 <= model.resolution; numDue++) {
		const W3DUpdate &update = state.pendingUpdates[numDue];
		mesh.faces[update.face].vertices[update.corner] = update.vertex;
	}

	if (numDue)
		state.pendingUpdates.erase(state.pendingUpdates.begin(), state.pendingUpdates.begin() + numDue);

	Common::Array<uint32> touched;
	uint32 face = 0;
	for (uint32 i = 0; i < numTouched; i++) {
		uint32 offset = readUniform(stream, mesh.faces.size() - face);
		if (offset >= mesh.faces.size() - face)
			return false;

		face += offset;
		touched.push_back(face);
	}

	for (uint32 i = 0; i < numVertices; i++) {
		Math::Vector3d position, normal(0, 0, 1);
		uint32 vertex = 0;
		bool hasVertex = false;

		if (state.hasPositions) {
			if (!readReference(stream, kContextPositionCorner, kContextPositionFace, mesh, touched, vertex, hasVertex))
				return false;
			if (hasVertex)
				position = mesh.positions[vertex];

			// Only the sum is rounded, pointing at a model shows the difference
			double diff[3];
			readSignedDiff(stream, kContextPositionSign, kContextPositionDiff, model.positionQuant, diff, 3);
			for (int j = 0; j < 3; j++)
				position.setValue(j, position.getValue(j) + diff[j]);
		}

		if (state.hasNormals) {
			if (!readReference(stream, kContextNormalCorner, kContextNormalFace, mesh, touched, vertex, hasVertex))
				return false;

			Math::Vector3d reference = hasVertex ? mesh.normals[vertex] : normal;
			if (!readNormal(stream, model.normalQuant, model.angleQuant, reference, normal))
				return false;
		}

		for (auto &layer : mesh.texCoords) {
			if (!readReference(stream, kContextTexCoordCorner, kContextTexCoordFace, mesh, touched, vertex, hasVertex))
				return false;

			Math::Vector2d texCoord = hasVertex ? layer[vertex] : Math::Vector2d(0.5f, 0.5f);
			double diff[2];
			readSignedDiff(stream, kContextTexCoordSign, kContextTexCoordDiff, model.texCoordQuant, diff, 2);
			layer.push_back(Math::Vector2d(texCoord.getX() + diff[0], texCoord.getY() + diff[1]));
		}

		uint32 numBones = stream.ReadCompressedU32X(kContextNumBones);
		if (numBones > kMaxBones)
			return false;

		// The first bone gets what the others leave
		const uint firstWeight = mesh.weights.size();
		for (uint32 j = 0; j < numBones; j++) {
			W3DBoneWeight weight = { (uint32)mesh.positions.size(), stream.ReadCompressedU32X(kContextBoneIndex), 1 };
			if (j) {
				weight.weight = stream.ReadCompressedU32X(kContextBoneWeight) * model.weightQuant;
				mesh.weights[firstWeight].weight -= weight.weight;
			}

			mesh.weights.push_back(weight);
		}

		if (stream.err())
			return false;

		mesh.positions.push_back(position);
		mesh.normals.push_back(normal);
	}

	// Corners of the touched faces which move to another vertex
	for (uint32 i = 0; i < numUpdates; i++) {
		W3DUpdate update;
		update.resolution = model.resolution;

		uint32 index = stream.ReadCompressedU32X(kContextUpdateFace);
		update.corner = stream.ReadCompressedU8X(kContextUpdateCorner);
		uint32 up = stream.ReadCompressedU32X(kContextUpdateUp);
		update.vertex = up ? firstVertex + up - 1 : stream.ReadU32X();

		// The previous vertex, for the way back to a lower resolution
		if (stream.ReadCompressedU8X(kContextUpdateDown) == 3)
			stream.ReadU32X();

		if (stream.err() || index >= touched.size() || update.corner > 2 || update.vertex >= mesh.positions.size())
			return false;

		update.face = touched[index];
		state.pendingUpdates.push_back(update);
		mesh.updates.push_back(update);
	}

	for (uint32 i = 0; i < numFaces; i++) {
		W3DFace newFace;

		for (int j = 0; j < 3; j++) {
			byte type = stream.ReadCompressedU8X(kContextIndexType);
			uint32 vertex;

			if (type == 0) {
				vertex = stream.ReadU32X();
			} else if (type == 1) {
				vertex = firstVertex + stream.ReadCompressedU32X(kContextIndexNew);
			} else {
				uint32 index = stream.ReadCompressedU32X(kContextIndexFace);
				if (type > 4 || index >= touched.size())
					return false;

				vertex = mesh.faces[touched[index]].vertices[type - 2] + stream.ReadCompressedU32X(kContextIndexOffset);
			}

			if (vertex >= mesh.positions.size())
				return false;
			newFace.vertices[j] = vertex;
		}

		// The adjacent faces, only of use for some modifiers
		if (model.hasNeighbors) {
			stream.ReadCompressedU8X(kContextFaceFlags);
			for (int j = 0; j < 3; j++)
				stream.ReadCompressedU8X(kContextCornerFlags);

			for (int j = 0; j < 3; j++) {
				byte corner = stream.ReadCompressedU8X(kContextNeighborCorner);
				if (corner < 3) {
					stream.ReadCompressedU32X(kContextNeighborJumpFace);
					stream.ReadCompressedU32X(kContextNeighborJumpCount);
				} else {
					stream.ReadCompressedU32X(kContextNeighborMesh);
					if (corner == 4)
						readUniform(stream, mesh.faces.size());
					else
						stream.ReadCompressedU32X(corner == 5 ? kContextNeighborFace : kContextNeighborUpdateFace);
				}
			}
		}

		if (stream.err())
			return false;
		mesh.faces.push_back(newFace);
		mesh.coarseFaces.push_back(newFace);
		mesh.faceResolutions.push_back(model.resolution);
	}

	state.updatesRead += numUpdates;
	state.change++;
	return true;
}

Common::Array<W3DFace> W3DMesh::getFaces(uint32 resolution) const {
	Common::Array<W3DFace> result;
	for (uint i = 0; i < coarseFaces.size() && faceResolutions[i] < resolution; i++)
		result.push_back(coarseFaces[i]);
	for (uint i = 0; i < updates.size() && updates[i].resolution < resolution; i++)
		result[updates[i].face].vertices[updates[i].corner] = updates[i].vertex;
	return result;
}

bool W3DWorld::finishModels(Common::Array<ModelState> &states) {
	for (uint i = 0; i < states.size(); i++) {
		for (uint j = 0; j < states[i].meshes.size(); j++) {
			const MeshState &state = states[i].meshes[j];
			W3DMesh &mesh = _modelResources[i]->meshes[j];

			for (const auto &update : state.pendingUpdates)
				mesh.faces[update.face].vertices[update.corner] = update.vertex;

			if (mesh.positions.size() != state.numVertices || mesh.faces.size() != state.numFaces) {
				warning("W3DWorld::finishModels(): Mesh %d of model '%s' is not complete", j, _modelResources[i]->name.c_str());
				return false;
			}

			const uint numBones = _modelResources[i]->skeleton ? _modelResources[i]->skeleton->bones.size() : 0;
			for (auto &weight : mesh.weights) {
				if (weight.bone >= numBones) {
					mesh.weights.clear();
					break;
				}
			}
		}
	}

	return true;
}

bool W3DWorld::loadMotion(CIFXBitStreamX &stream) {
	W3DMotion motion;
	motion.name = stream.ReadIFXStringX();
	uint32 numTracks = stream.ReadU32X();
	float timeQuant = stream.ReadF32X();
	float rotationQuant = stream.ReadF32X();

	for (uint32 i = 0; i < numTracks; i++) {
		W3DTrack track;
		track.name = stream.ReadIFXStringX();
		uint32 numKeyFrames = stream.ReadU32X();
		if (numKeyFrames > kMaxCount)
			return false;

		float positionQuant = stream.ReadF32X();
		float scaleQuant = stream.ReadF32X();

		// Each key frame is stored as the difference to the previous one
		W3DKeyFrame key;
		key.scale = Math::Vector3d(1, 1, 1);

		for (uint32 j = 0; j < numKeyFrames; j++) {
			if (j == 0 || j == numKeyFrames - 1) {
				key.time += stream.ReadF32X();
			} else {
				float diff;
				readSignedDiff(stream, uACContextMotionSignTime, uACContextMotionDiffTime, timeQuant, &diff, 1);
				key.time += diff;
			}

			if (j == 0) {
				key.position = readVector3(stream);
				float w = stream.ReadF32X();
				Math::Vector3d axis = readVector3(stream);
				key.rotation = Math::Quaternion(axis.x(), axis.y(), axis.z(), w);
				key.scale += readVector3(stream);
			} else {
				key.position += readVectorDiff(stream, uACContextMotionSignDisplacement, uACContextMotionDiffDisplacement, positionQuant);

				byte sign = stream.ReadCompressedU8X(uACContextMotionSignRotation);
				float axis[3];
				double rest = 1.0;
				for (int k = 0; k < 3; k++) {
					axis[k] = MIN(stream.ReadCompressedU32X(uACContextMotionDiffRotation) * rotationQuant, 1.0f);
					rest -= axis[k] * axis[k];
					if (sign & (2 << k))
						axis[k] = -axis[k];
				}

				float w = sqrt(fabs(rest));
				key.rotation = key.rotation * Math::Quaternion(axis[0], axis[1], axis[2], sign & 1 ? -w : w);

				key.scale += readVectorDiff(stream, uACContextMotionSignScale, uACContextMotionDiffScale, scaleQuant);
			}

			if (stream.err())
				return false;
			track.keyFrames.push_back(key);
		}

		if (stream.err())
			return false;
		motion.tracks.push_back(track);
	}

	_motions.push_back(Common::SharedPtr<W3DMotion>(new W3DMotion(motion)));
	return true;
}

bool W3DWorld::loadLod(CIFXBitStreamX &stream) {
	int index = find(_nodes, stream.ReadIFXStringX());
	if (index < 0)
		return true;

	_nodes[index]->hasLod = true;
	_nodes[index]->lod.isAuto = stream.ReadU32X() != 0;
	_nodes[index]->lod.bias = stream.ReadF32X();
	_nodes[index]->lod.level = stream.ReadF32X();
	return true;
}

bool W3DWorld::loadMotionPlayer(CIFXBitStreamX &stream, bool isOld) {
	int index = find(_nodes, stream.ReadIFXStringX());
	byte attributes = stream.ReadU8X();

	W3DMotionPlayer player;
	player.attached = true;
	player.playing = attributes & 0x01;
	player.rootLock = attributes & 0x02;
	if (!isOld)
		player.autoBlend = attributes & 0x08;
	player.playRate = stream.ReadF32X();

	uint32 count = stream.ReadU32X();
	for (uint32 i = 0; i < count && !stream.err(); i++) {
		W3DPlayedMotion motion;
		motion.name = stream.ReadIFXStringX();

		byte flags = stream.ReadU8X();
		motion.loop = flags & 0x01;
		motion.sync = flags & 0x02;
		stream.ReadF32X();	// Time offset, not used by Director either
		motion.scale = stream.ReadF32X();
		player.playList.push_back(motion);
	}

	if (!isOld) {
		player.blendTime = stream.ReadF32X();
		player.locked = stream.ReadU32X();
		player.continued = stream.ReadU32X();
	}

	player.isForBones = !(attributes & 0x04);
	if (index >= 0)
		(player.isForBones ? _nodes[index]->bonesPlayer : _nodes[index]->keyframePlayer) = player;
	return true;
}

W3DWorld::W3DWorld(const W3DWorld &src) : _materials(src._materials), _textures(src._textures),
		_motions(src._motions), _isAnimationEnabled(src._isAnimationEnabled), _nodeOrder(src._nodeOrder), _hasMotionTime(src._hasMotionTime), _motionTime(src._motionTime) {
	// These can be changed from Lingo
	for (auto &it : src._modelResources)
		_modelResources.push_back(Common::SharedPtr<W3DModelResource>(new W3DModelResource(*it)));
	for (auto &it : src._shaders)
		_shaders.push_back(Common::SharedPtr<W3DShader>(new W3DShader(*it)));
	for (auto &it : src._lights)
		_lights.push_back(Common::SharedPtr<W3DLight>(new W3DLight(*it)));
	for (auto &it : src._nodes)
		_nodes.push_back(Common::SharedPtr<W3DNode>(new W3DNode(*it)));
}

template<typename T>
static T &addDefault(W3DWorld::List<T> &items, const char *name) {
	int index = W3DWorld::find(items, name);
	Common::SharedPtr<T> item;
	if (index >= 0) {
		item = items[index];
		items.remove_at(index);
	} else {
		item = Common::SharedPtr<T>(new T());
	}

	item->name = name;
	items.insert_at(0, item);

	return *item;
}

void W3DWorld::addDefaults() {
	W3DNode &camera = addDefault(_nodes, "DefaultView");
	if (camera.type != kW3DNodeView) {
		camera.type = kW3DNodeView;
		camera.parent = "World";
		camera.fieldOfView = 34.516f;
		camera.yon = std::numeric_limits<float>::max();
		camera.transform.setPosition(Math::Vector3d(0, 0, 250));
	}

	addDefault(_lights, "UIAmbient");
	W3DNode &light = addDefault(_nodes, "UIAmbient");
	light.type = kW3DNodeLight;
	light.parent = "World";
	light.resource = "UIAmbient";

	addDefault(_nodes, "World");

	bool hasShader = find(_shaders, "DefaultShader") >= 0;
	W3DShader &shader = addDefault(_shaders, "DefaultShader");
	if (!hasShader) {
		W3DMaterial material;
		material.name = shader.material = "DefaultShader";
		material.ambient = Math::Vector4d(0.25f, 0.25f, 0.25f, 1);
		material.diffuse = material.specular = Math::Vector4d(1, 1, 1, 1);
		_materials.push_back(material);

		W3DTextureLayer layer;
		layer.texture = "DefaultTexture";
		shader.layers.push_back(layer);
	}

	W3DTexture &texture = addDefault(_textures, "DefaultTexture");
	if (!texture.image && !texture.type) {
		// A checkerboard
		texture.nearFiltering = false;
		texture.quality = "low";
		texture.source = kW3DTextureFromFile;
		texture.image = new Graphics::Surface();
		texture.image->create(2, 2, Graphics::PixelFormat::createFormatRGBA32());

		for (int i = 0; i < 4; i++) {
			const byte other = i == 0 || i == 3 ? 127 : 255;
			texture.image->setPixel(i & 1, i >> 1, texture.image->format.ARGBToColor(255, 255, other, other));
		}
	}

	addDefault(_motions, "DefaultMotion");
	W3DModelResource &resource = addDefault(_modelResources, "DefaultModel");
	if (resource.meshes.empty()) {
		resource.type = kW3DResourcePlane;
		resource.sides = 3;
		resource.width = resource.length = 1;
		resource.build();
	}

	fillShaders();
}

void W3DWorld::fillShaders() {
	for (auto &node : _nodes) {
		if (node->type != kW3DNodeModel)
			continue;

		int index = find(_modelResources, node->resource, node->resourceIndex);
		if (index >= 0)
			for (auto &style : _modelResources[index]->styles)
				if (style.name.equalsIgnoreCase(node->style))
					node->shaders = style.shaders;
		if (node->shaders.empty())
			node->shaders.push_back(node->shader.empty() ? "DefaultShader" : node->shader);
	}
}

template<typename T>
Common::String W3DWorld::getFreeName(const List<T> &items, const Common::String &name) {
	Common::String result, base = name;
	base.toLowercase();
	for (int i = 1; result.empty() || find(items, result) >= 0; i++)
		result = Common::String::format("%s-copy%d", base.c_str(), i);
	return result;
}

Common::SharedPtr<W3DShader> W3DWorld::newShader(const Common::String &name) {
	Common::SharedPtr<W3DShader> shader(new W3DShader());
	shader->name = shader->material = name;
	// The materials of the file have names of their own
	while (getMaterial(*shader))
		shader->material += "*";

	W3DMaterial material;
	material.name = shader->material;
	material.ambient = Math::Vector4d(0.25f, 0.25f, 0.25f, 1);
	material.diffuse = material.specular = Math::Vector4d(1, 1, 1, 1);
	material.reflectivity = 0.3f;
	_materials.push_back(material);

	W3DTextureLayer layer;
	layer.texture = "DefaultTexture";
	shader->layers.push_back(layer);
	_shaders.push_back(shader);
	return shader;
}

Common::SharedPtr<W3DNode> W3DWorld::newNode(const Common::String &name, W3DNodeType type) {
	Common::SharedPtr<W3DNode> node(new W3DNode());
	node->name = name;
	node->type = type;
	node->visibility = 1;
	setParent(*node, "World");
	_nodes.push_back(node);
	return node;
}

Common::SharedPtr<W3DNode> W3DWorld::cloneNode(const W3DNode &node, const Common::String &name, bool isDeep) {
	const List<W3DNode> children = getChildren(node);

	Common::SharedPtr<W3DNode> copy(new W3DNode(node));
	copy->name = name;
	copy->keyframePlayer = node.keyframePlayer.clone();
	copy->bonesPlayer = node.bonesPlayer.clone();
	copy->collision.hasPrevious = false;
	copy->overlays.clear();
	copy->backdrops.clear();
	copy->nextView.reset();
	copy->pointAtFront = W3DNode().pointAtFront;
	copy->pointAtUp = W3DNode().pointAtUp;
	setParent(*copy, node.parent);

	if (node.type == kW3DNodeLight) {
		int index = find(_lights, node.resource);
		if (index >= 0) {
			Common::SharedPtr<W3DLight> light(new W3DLight(*_lights[index]));
			copy->resource = light->name = getFreeName(_lights, light->name);
			_lights.push_back(light);
		}
	}

	if (node.type == kW3DNodeModel && isDeep) {
		int index = find(_modelResources, node.resource, node.resourceIndex);
		if (index >= 0) {
			Common::SharedPtr<W3DModelResource> resource(new W3DModelResource(*_modelResources[index]));
			copy->resource = resource->name = getFreeName(_modelResources, resource->name);
			_modelResources.push_back(resource);
		}
	}

	_nodes.push_back(copy);

	for (auto &child : children)
		setParent(*cloneNode(*child, getFreeName(_nodes, child->name), isDeep), name);
	return copy;
}

void W3DWorld::updateMotions(uint32 time) {
	float seconds = _hasMotionTime ? (time - _motionTime) / 1000.0f : 0;
	_hasMotionTime = true;
	_motionTime = time;

	for (auto &node : _nodes) {
		if (node->keyframePlayer.attached)
			node->keyframePlayer.update(_isAnimationEnabled ? seconds : 0, node->transform);
		if (node->bonesPlayer.attached)
			node->bonesPlayer.update(_isAnimationEnabled ? seconds : 0, node->transform);
	}

	for (auto &resource : _modelResources) {
		if (resource->type != kW3DResourceParticle)
			continue;

		// They stand still unless they are visible somewhere
		for (auto &node : _nodes) {
			if (node->type == kW3DNodeModel && node->resource.equalsIgnoreCase(resource->name) && isInWorld(*node)) {
				resource->particles.update(seconds);
				resource->particles.getBounds(resource->boundingCenter, resource->boundingRadius);
				break;
			}
		}
	}
}

float W3DWorld::getRadius(const W3DNode &node) const {
	int index = find(_modelResources, node.resource, node.resourceIndex);
	if (index < 0)
		return 0;

	const Math::Matrix4 matrix = getWorldTransform(node);
	float scale = 0;
	for (int i = 0; i < 3; i++)
		scale = MAX(scale, Math::Vector3d(matrix(0, i), matrix(1, i), matrix(2, i)).getMagnitude());
	_modelResources[index]->updateBounds();
	return _modelResources[index]->boundingRadius * scale;
}

float W3DWorld::getBoundingSphere(const W3DNode &node, Math::Vector3d &center) const {
	float radius = -1;
	center = Math::Vector3d();
	const int index = node.type == kW3DNodeModel ? find(_modelResources, node.resource, node.resourceIndex) : -1;
	if (index >= 0) {
		radius = getRadius(node);	// This also updates the center
		center = _modelResources[index]->boundingCenter;
		getWorldTransform(node).transform(&center, true);
	}

	for (auto &child : getChildren(node)) {
		Math::Vector3d childCenter;
		const float childRadius = getBoundingSphere(*child, childCenter);
		const Math::Vector3d offset = childCenter - center;
		const float distance = offset.getMagnitude();
		if (childRadius < 0 || (radius >= 0 && distance + childRadius <= radius))
			continue;

		if (radius < 0 || distance + radius <= childRadius) {
			center = childCenter;
			radius = childRadius;
		} else {
			const float newRadius = (distance + radius + childRadius) / 2;
			center += offset * ((newRadius - radius) / distance);
			radius = newRadius;
		}
	}

	return radius;
}

void W3DWorld::updateSkeleton(W3DNode &node) {
	int index = find(_modelResources, node.resource, node.resourceIndex);
	node.bonesPlayer.setSkeleton(index >= 0 ? _modelResources[index]->skeleton : Common::SharedPtr<W3DSkeleton>());
}

void W3DWorld::updateShaders(W3DNode &node) {
	int index = find(_modelResources, node.resource, node.resourceIndex);
	uint old = node.shaders.size();
	if (index < 0)
		node.shaders.clear();
	else	// Particles have a shader, but do not use it
		node.shaders.resize(_modelResources[index]->type == kW3DResourceParticle ? 1 : _modelResources[index]->meshes.size());
	for (uint i = old; i < node.shaders.size(); i++)
		node.shaders[i] = "DefaultShader";

	// Director gives the shaders of the faces to the models only once
	if (index >= 0 && _modelResources[index]->source.hasNewShaders) {
		W3DMeshSource &source = _modelResources[index]->source;
		for (auto &it : _nodes)
			if (it->type == kW3DNodeModel && it->resource.equalsIgnoreCase(node.resource))
				it->shaders = source.shaders;

		source.hasNewShaders = false;
	}
}

// These are in the property "modifier"
static const char *const modifierNames[] = { "keyframePlayer", "bonesPlayer", "meshDeform", "collision", "sds", "inker", "toon", nullptr };

void W3DModelResource::addModifier(const Common::String &modifier) {
	for (int i = 0; modifierNames[i]; i++) {
		if (!modifier.equalsIgnoreCase(modifierNames[i]) || Common::find(modifiers.begin(), modifiers.end(), modifierNames[i]) != modifiers.end())
			continue;

		// bonesPlayer is the first one if the model has bones, and keyframePlayer follows it
		uint position = modifiers.size();
		if (i == 0) {
			position = 0;
			for (uint j = 0; j < modifiers.size(); j++)
				if (modifiers[j] == "bonesPlayer")
					position = j + 1;
		} else if (i == 1 && skeleton) {
			position = 0;
		}

		modifiers.insert_at(position, modifierNames[i]);
	}
}

bool W3DModelResource::removeModifier(const Common::String &modifier) {
	if (modifier.equalsIgnoreCase("lod"))
		return true;

	for (uint i = 0; i < modifiers.size(); i++) {
		if (modifier.equalsIgnoreCase(modifiers[i])) {
			modifiers.remove_at(i);
			return true;
		}
	}

	return false;
}

void W3DNode::removeModifiers() {
	keyframePlayer = bonesPlayer = W3DMotionPlayer();
	collision = W3DCollision();
	hasLod = false;
	lod = W3DLod();
}

void W3DWorld::setResource(W3DNode &node, const Common::String &resource) {
	node.resource = resource;
	updateShaders(node);
	updateSkeleton(node);
}

void W3DWorld::updateModels(const W3DModelResource &resource) {
	for (auto &node : _nodes)
		if (node->type == kW3DNodeModel && node->resource.equalsIgnoreCase(resource.name))
			updateShaders(*node);
}

void W3DWorld::deleteShader(uint index) {
	const Common::String name = _shaders[index]->name;
	_shaders.remove_at(index);
	for (auto &node : _nodes)
		for (auto &shader : node->shaders)
			if (shader.equalsIgnoreCase(name))
				shader = "DefaultShader";
}

void W3DWorld::deleteNode(uint index) {
	const Common::String name = _nodes[index]->name;
	_nodes.remove_at(index);
	for (auto &node : _nodes)
		if (node->parent.equalsIgnoreCase(name))
			node->parent.clear();
}

W3DMaterial *W3DWorld::getMaterial(const W3DShader &shader) {
	for (auto &material : _materials)
		if (material.name.equalsIgnoreCase(shader.material))
			return &material;
	return nullptr;
}

void W3DNode::setNextView(const W3DView &view) {
	// The list ends where it would come back to this one
	for (Common::SharedPtr<W3DNode> it = view.camera; it && it.get() != this;) {
		const Common::SharedPtr<W3DNode> next = it->nextView.lock();
		if (next.get() == this)
			it->nextView.reset();
		it = next;
	}

	nextView = view.camera;
	nextWorld = view.world;
}

W3DNode *W3DWorld::getParent(const W3DNode &node) const {
	int index = node.parent.empty() ? -1 : find(_nodes, node.parent, node.parentIndex);
	return index >= 0 ? _nodes[index].get() : nullptr;
}

void W3DWorld::setParent(W3DNode &node, const Common::String &parent) {
	node.parent = parent;
	node.order = _nodeOrder++;
}

W3DWorld::List<W3DNode> W3DWorld::getChildren(const W3DNode &node) const {
	List<W3DNode> children;
	for (auto &it : _nodes) {
		if (!it->parent.equalsIgnoreCase(node.name))
			continue;

		uint i = children.size();
		while (i > 0 && children[i - 1]->order > it->order)
			i--;
		children.insert_at(i, it);
	}
	return children;
}

bool W3DWorld::isAncestor(const W3DNode &ancestor, const W3DNode &node) const {
	const W3DNode *parent = &node;

	// The limit is for damaged files, where nodes can be their own parents
	for (uint i = 0; parent && i <= _nodes.size(); i++) {
		if (parent == &ancestor)
			return true;

		parent = getParent(*parent);
	}

	return false;
}

bool W3DWorld::isInWorld(const W3DNode &node) const {
	const int world = find(_nodes, "World");
	return world >= 0 && isAncestor(*_nodes[world], node);
}

Common::SharedPtr<W3DNode> W3DWorld::getRootNode(const W3DNode &camera) const {
	if (!camera.isWorldRoot) {
		const Common::SharedPtr<W3DNode> root = camera.rootNode.lock();
		const bool isDeleted = Common::find(_nodes.begin(), _nodes.end(), root) == _nodes.end();
		return isDeleted ? Common::SharedPtr<W3DNode>() : root;
	}
	const int world = find(_nodes, "World");
	return world >= 0 ? _nodes[world] : Common::SharedPtr<W3DNode>();
}

Math::Matrix4 W3DWorld::getWorldTransform(const W3DNode &node) const {
	Math::Matrix4 result = node.transform;

	// The limit is for damaged files, where nodes can be their own parents
	const W3DNode *parent = getParent(node);
	for (uint i = 0; parent && i < _nodes.size(); i++) {
		result = parent->transform * result;
		parent = getParent(*parent);
	}

	return result;
}

} // End of namespace Director
