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
#ifndef DIRECTOR_W3D_H
#define DIRECTOR_W3D_H

#include "common/array.h"
#include "common/str.h"

#include "math/matrix4.h"
#include "math/quat.h"
#include "math/vector2d.h"
#include "math/vector3d.h"
#include "math/vector4d.h"

namespace Director {

class CIFXBitStreamX;

struct W3DMaterial {
	Common::String name;
	Math::Vector4d ambient, diffuse, specular, emissive;
	float reflectivity = 0;
	float opacity = 1;
};

struct W3DTexture {
	Common::String name;
	// The encoded image, and its optional alpha channel
	byte type = 0;
	Common::Array<byte> data;
	byte alphaType = 0;
	Common::Array<byte> alphaData;
};

struct W3DTextureLayer {
	uint index = 0;
	Common::String texture;
	float intensity = 1;
	byte blendFunction = 0;
	byte blendSource = 0;
	float blendConstant = 0;
	byte mode = 0;
	Math::Matrix4 textureTransform, wrapTransform;
	bool repeat = true;
};

struct W3DShader {
	Common::String name;
	Common::String material;
	Common::Array<W3DTextureLayer> layers;
};

enum W3DLightType {
	kW3DLightAmbient,
	kW3DLightDirectional,
	kW3DLightPoint,
	kW3DLightSpot
};

struct W3DLight {
	Common::String name;
	W3DLightType type = kW3DLightAmbient;
	bool enabled = true;
	bool specular = false;
	bool spotDecay = false;
	Math::Vector3d color;
	Math::Vector3d attenuation;
	float spotAngle = 0;
};

enum W3DNodeType {
	kW3DNodeGroup,
	kW3DNodeLight,
	kW3DNodeModel,
	kW3DNodeView
};

struct W3DNode {
	W3DNodeType type = kW3DNodeGroup;
	Common::String name;
	Common::String parent;
	Common::String properties;
	Math::Matrix4 transform;		// Relative to the parent

	Common::String resource;		// Light or model resource
	Common::String style;
	Common::String shader;
	uint visibility = 0;			// 1: front, 2: back

	bool orthographic = false;
	float hither = 1;
	float yon = 0;
	float fieldOfView = 0;
};

struct W3DFace {
	uint32 vertices[3];
};

struct W3DMesh {
	Common::Array<Math::Vector3d> positions;
	Common::Array<Math::Vector3d> normals;
	Common::Array<Common::Array<Math::Vector2d> > texCoords;	// One array per layer
	Common::Array<W3DFace> faces;
};

// Which shader is used for each mesh
struct W3DStyle {
	Common::String name;
	Common::Array<Common::String> shaders;
};

struct W3DModelResource {
	Common::String name;
	Common::Array<W3DMesh> meshes;
	Common::Array<W3DStyle> styles;
	Math::Vector3d boundingCenter;
	float boundingRadius = 0;
};

struct W3DKeyFrame {
	float time = 0;
	Math::Vector3d position;
	Math::Quaternion rotation;
	Math::Vector3d scale;
};

struct W3DTrack {
	Common::String name;
	Common::Array<W3DKeyFrame> keyFrames;
};

struct W3DMotion {
	Common::String name;
	Common::Array<W3DTrack> tracks;
};

// The contents of a W3D file, which is a "world" in Lingo
class W3DWorld {
public:
	bool load(const byte *data, uint32 size);

	Common::Array<W3DMaterial> _materials;
	Common::Array<W3DTexture> _textures;
	Common::Array<W3DShader> _shaders;
	Common::Array<W3DLight> _lights;
	Common::Array<W3DNode> _nodes;
	Common::Array<W3DModelResource> _modelResources;
	Common::Array<W3DMotion> _motions;

private:
	struct MeshState;
	struct ModelState;

	bool loadMaterial(CIFXBitStreamX &stream);
	bool loadTexture(CIFXBitStreamX &stream, const byte *data, uint32 size);
	bool loadShader(CIFXBitStreamX &stream);
	bool loadLight(CIFXBitStreamX &stream);
	bool loadNode(CIFXBitStreamX &stream, W3DNodeType type, bool isOldView = false);
	bool loadModel(CIFXBitStreamX &stream, Common::Array<ModelState> &states);
	bool loadSyncTable(CIFXBitStreamX &stream, Common::Array<ModelState> &states);
	bool loadGeometry(CIFXBitStreamX &stream, Common::Array<ModelState> &states);
	bool loadGeometryChange(CIFXBitStreamX &stream, const ModelState &model, MeshState &state, W3DMesh &mesh);
	bool loadMotion(CIFXBitStreamX &stream);
	bool finishModels(Common::Array<ModelState> &states);
};

} // End of namespace Director

#endif
