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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DOBJECT_H
#define DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DOBJECT_H

#include "director/w3d/w3d.h"
#include "director/lingo/lingo-values.h"

namespace Director {

class Shockwave3DXtraCastMember;

// Something in a 3D world, for example model("Logo"). Every access makes a new
// object, they are equal if they stand for the same item.
class Shockwave3DObject : public ValueObject<Shockwave3DObject> {
public:
	enum Type {
		// The first ones are the lists of the cast member
		kCamera,
		kGroup,
		kLight,
		kModel,
		kModelResource,
		kMotion,
		kShader,
		kTexture,
		kListCount,
		// Parts of a camera
		kColorBuffer = kListCount,
		kFog,
		kOverlay,
		kBackdrop,
		// Modifiers of a model
		kKeyframePlayer,
		kBonesPlayer,
		kBone,
		kLod,
		kResourceLod,
		kCollision,
		kSubdivision,
		kInker,
		kToon,
		// Model resources with other properties
		kParticle,
		kMesh,
		// Parts of them
		kEmitter,
		kColorRange,
		kSizeRange,
		kBlendRange,
		kMeshFace,
		kMeshLayer,			// The texture coordinates of a mesh
		kMeshFaceLayer,
		// The modifier meshDeform and its parts
		kMeshDeform,
		kDeformMesh,
		kDeformFace,
		kDeformLayer
	};

	Shockwave3DObject(const Common::SharedPtr<W3DWorld> &world, Type type, const Common::SharedPtr<W3DItem> &item);
	Shockwave3DObject(const Shockwave3DObject &src);

	// Returns kListCount if there is no such list
	static Type findList(const Common::String &name);
	static int getCount(const W3DWorld &world, Type type);
	// By the name or the index. The result is VOID if it does not exist.
	static Datum find(const Common::SharedPtr<W3DWorld> &world, Type type, const Datum &id);
	// An element of a list or another value with parts
	static Datum getElement(const Datum &list, const Datum &index);
	// Of a texture made for this. Returns false on errors.
	static bool renderToTexture(Shockwave3DXtraCastMember &member, const W3DView &view, const Datum &texture);

	// These report an error, and return VOID, if it is not possible
	static Datum create(const Common::SharedPtr<W3DWorld> &world, Type type, const Common::Array<Datum> &args);
	// Copies a model or motion of another world
	static Datum cloneFrom(const Common::SharedPtr<W3DWorld> &world, Type type, const Common::String &name, const W3DWorld &source, const Common::String &sourceName);
	// 3D text
	static Datum createExtruder(const Common::SharedPtr<W3DWorld> &world, const W3DModelResource &source);
	void setGlyphs(const Common::Array<W3DGlyph> &glyphs);
	void mapMotion(const Common::String &name, const Common::String &bone);
	Datum cloneObject(const Common::String &name, bool isDeep);
	// Returns false if it does not exist
	static bool remove(W3DWorld &world, Type type, const Datum &id);

	// The arguments are the texture, the position and the rotation. The index
	// counts from 1, too large or negative ones are at the end.
	void insertOverlay(bool isBackdrop, int index, const Datum *args);
	void removeOverlay(bool isBackdrop, uint index);

	struct PickOptions {
		uint count = UINT_MAX;
		bool isDetailed = false;
		float maxDistance = 0;	// 0 for any
		bool isLimited = false;	// Only the models of the list are found
		Common::Array<Common::SharedPtr<W3DNode>> models;
	};

	// A list of models, or with isDetailed of what is known about each hit
	static Datum makePicks(const Common::SharedPtr<W3DWorld> &world, const Common::Array<W3DPick> &picks, const PickOptions &options);
	// Gets the optional arguments: maximum number of models, #simple or #detailed. Since D10 also
	// a list of models, or a property list with all of them
	static bool getPickOptions(const Common::Array<Datum> &args, uint first, PickOptions &options);
	const Common::SharedPtr<W3DWorld> &getWorldPtr() const { return _world; }

	static void initMethods();

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	Datum getPropRef(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	void setPropElement(const Common::String &propName, const Datum &index, const Datum &value);
	// These are for long lists, which would take too much time to make each time.
	// They return false for all others.
	bool getListElement(const Common::String &propName, const Datum &index, Datum &result);
	bool getListCount(const Common::String &propName, int &count) const;
	// Returns false if it is not one made by newMesh()
	bool buildMesh();
	bool scaleDownTexture();
	bool generateNormals(bool isSmooth);
	// Returns false if it is not a face of the modifier meshDeform
	bool getFaceVertices(Datum &list) const;
	// Returns false if it is not a mesh of the modifier meshDeform
	bool addMeshLayer();
	bool equals(const AbstractObject *obj) const override;

	bool registerScript(const Common::Array<Datum> &args);
	bool isNode() const { return _type <= kModel; }
	W3DNode &node() const { return static_cast<W3DNode &>(*_item); }
	Common::SharedPtr<W3DNode> sharedNode() const { return _item.staticCast<W3DNode>(); }
	W3DWorld &world() const { return *_world; }
	const Common::SharedPtr<W3DItem> &getItem() const { return _item; }
	bool isCamera() const { return _type == kCamera; }
	bool isModel() const { return _type == kModel; }
	bool isCollision() const { return _type == kCollision; }
	// Of a model resource, or nullptr
	const W3DSkeleton *getSkeleton() const { return _type == kModelResource ? static_cast<const W3DModelResource &>(*_item).skeleton.get() : nullptr; }
	W3DLod &lod() const { return _type == kLod ? node().lod : static_cast<W3DModelResource &>(*_item).lod; }
	bool isPlayer() const { return _type == kKeyframePlayer || _type == kBonesPlayer; }
	W3DMotionPlayer &player() const { return _type == kKeyframePlayer ? node().keyframePlayer : node().bonesPlayer; }

	// Applies a movement in the space of an object, or of #self, #parent or #world
	void applyInSpace(const Math::Matrix4 &movement, const Datum &space);
	void pointAt(const Math::Vector3d &target, Math::Vector3d up);

private:
	enum Prop : int;
	struct PropProto;
	struct ResourceProp;
	static const PropProto _props[];

	const ResourceProp *findResourceProp(const Common::String &propName) const;
	const PropProto *findProp(const Common::String &propName) const;
	Common::Array<Common::String> getModifiers() const;	// Of a model
	Datum makeObject(Type type, const Common::SharedPtr<W3DItem> &item) const;
	Datum makeNode(const Common::SharedPtr<W3DNode> &node) const;
	Common::Array<Datum> getAllShaders() const;	// See _allShadersOf
	W3DLight *getLight() const;
	W3DOverlay *getOverlay() const;	// nullptr if it does not exist any more
	W3DParticles &particles() const { return static_cast<W3DModelResource &>(*_item).particles; }
	// Returns nullptr for the ones which are not a number. The value is "scale" times the number.
	float *getParticleNumber(int prop, float &scale) const;
	static bool isShaderProp(int prop, const Common::String &type);
	Datum getStyleProp(int prop);	// How surfaces and lines are drawn
	void setStyleProp(int prop, const Datum &value);
	Datum getParticleProp(int prop);
	void setParticleProp(int prop, const Datum &value);
	Datum getPlayerProp(int prop);
	void setPlayerProp(int prop, const Datum &value);
	W3DMeshSource &meshSource() const { return static_cast<W3DModelResource &>(*_item).source; }
	// The lists of a mesh, either as they were given to newMesh() or built
	struct MeshLists {
		Common::Array<Math::Vector3d> *positions, *normals, *colors;
		Common::Array<Common::Array<Math::Vector2d> > *texCoords;
	};
	MeshLists getMeshLists() const;
	W3DModelResource *getDeformedResource() const;
	W3DMesh *getDeformedMesh() const;	// nullptr if it does not exist any more
	Datum getNeighbors(uint corner) const;
	Datum getMeshElement(int prop, uint index) const;
	void setMeshElement(int prop, uint index, const Datum &value);
	Datum getMeshProp(int prop);
	void setMeshProp(int prop, const Datum &value);
	uint getMeshCount(int prop) const;
	W3DTextureLayer &getLayer(uint index) const;
	Datum getLayerProp(int prop, uint index);
	static bool getReference(const Datum &value, uint64 types, const Shockwave3DObject *&obj);
	void setLayerProp(int prop, uint index, const Datum &value);
	void setTextureMap(int prop, const Datum &value);

	Common::SharedPtr<W3DWorld> _world;
	Type _type;
	Common::SharedPtr<W3DItem> _item;
	Common::SharedPtr<W3DNode> _allShadersOf;	// The model, if this stands for all of its shaders
	uint _index = 0;	// Of an overlay, a bone, a face of a mesh or a layer of it, or of a deformed mesh
	uint _layer = 0;	// Of a face, or a deformed mesh
	uint _face = 0;		// Of a deformed mesh
};

} // End of namespace Director

#endif
