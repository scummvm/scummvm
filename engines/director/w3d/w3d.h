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
#include "common/ptr.h"
#include "common/str.h"

#include "math/matrix4.h"
#include "math/quat.h"
#include "math/vector2d.h"
#include "math/vector3d.h"
#include "math/vector4d.h"

namespace Graphics {
struct Surface;
}

namespace Director {

class CIFXBitStreamX;

// Whatever has a name, and can be referred to from Lingo
struct W3DItem {
	virtual ~W3DItem() {}

	Common::String name;
};

struct W3DMaterial {
	Common::String name;
	Math::Vector4d ambient, diffuse, specular, emissive;
	float reflectivity = 0;
	float opacity = 1;
};

enum W3DTextureType {
	kW3DTextureJpeg24 = 1,
	kW3DTextureZlib8 = 3,
	kW3DTextureJpeg8 = 6,
	kW3DTextureDeclaration = 7
};

struct W3DTexture : public W3DItem {
	// The encoded image, and its optional alpha channel
	byte type = 0;
	Common::Array<byte> data;
	byte alphaType = 0;
	Common::Array<byte> alphaData;

	// Returns 32-bit RGBA, first line of the picture first, or nullptr. The
	// caller has to free it.
	Graphics::Surface *decode(bool &hasAlpha) const;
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

enum W3DRenderStyle {
	kW3DRenderFill,
	kW3DRenderWire,
	kW3DRenderPoint
};

struct W3DShader : public W3DItem {
	Common::String material;
	Common::Array<W3DTextureLayer> layers;

	bool transparent = true;
	bool flat = false;
	bool useDiffuseWithTexture = false;
	W3DRenderStyle renderStyle = kW3DRenderFill;
};

enum W3DLightType {
	kW3DLightAmbient,
	kW3DLightDirectional,
	kW3DLightPoint,
	kW3DLightSpot
};

struct W3DLight : public W3DItem {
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

struct W3DNode : public W3DItem {
	W3DNodeType type = kW3DNodeGroup;
	Common::String parent;
	uint order = 0;					// Among the children of the parent
	Common::String properties;
	Math::Matrix4 transform;		// Relative to the parent

	Common::String resource;		// Light or model resource
	Common::String style;
	Common::String shader;
	uint visibility = 0;			// 1: front, 2: back
	Common::Array<Common::String> shaders;	// For each mesh, see addDefaults()

	bool orthographic = false;
	float hither = 1;
	float yon = 0;
	float fieldOfView = 0;
	float orthoHeight = 200;
	Math::Vector3d clearColor;
	bool clearAtRender = true;
	bool fogEnabled = false;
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

struct W3DModelResource : public W3DItem {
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

struct W3DMotion : public W3DItem {
	Common::Array<W3DTrack> tracks;
};

// The contents of a W3D file, which is a "world" in Lingo
class W3DWorld {
public:
	template<typename T>
	using List = Common::Array<Common::SharedPtr<T> >;

	W3DWorld() {}
	W3DWorld(const W3DWorld &src);

	bool load(const byte *data, uint32 size);
	// Adds the items which are in every world, even if the file has none
	void addDefaults();

	Math::Matrix4 getWorldTransform(const W3DNode &node) const;
	W3DNode *getParent(const W3DNode &node) const;
	void setParent(W3DNode &node, const Common::String &parent);
	List<W3DNode> getChildren(const W3DNode &node) const;

	// Returns the index, or -1. Names are not case-sensitive.
	template<typename T>
	static int find(const List<T> &items, const Common::String &name) {
		for (uint i = 0; i < items.size(); i++)
			if (items[i]->name.equalsIgnoreCase(name))
				return i;
		return -1;
	}
	W3DMaterial *getMaterial(const W3DShader &shader);
	const W3DMaterial *getMaterial(const W3DShader &shader) const { return const_cast<W3DWorld *>(this)->getMaterial(shader); }
	bool isInWorld(const W3DNode &node) const;

	Common::Array<W3DMaterial> _materials;
	List<W3DTexture> _textures;
	List<W3DShader> _shaders;
	List<W3DLight> _lights;
	List<W3DNode> _nodes;
	List<W3DModelResource> _modelResources;
	List<W3DMotion> _motions;

private:
	W3DWorld &operator=(const W3DWorld &);

	uint _nodeOrder = 0;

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
