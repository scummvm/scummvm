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
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"

#include "graphics/font.h"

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
struct Datum;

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
	kW3DTextureRaw8 = 2,
	kW3DTextureZlib8 = 3,
	kW3DTextureRaw24 = 4,
	kW3DTextureRaw32 = 5,
	kW3DTextureJpeg8 = 6,
	kW3DTextureDeclaration = 7
};

enum W3DTextureSource {
	kW3DTextureEmpty,
	kW3DTextureFromFile,
	kW3DTextureFromCastMember,
	kW3DTextureFromImage,
	kW3DTextureRendered		// D11.5: what a camera sees
};

struct W3DTexture : public W3DItem {
	W3DTexture();
	~W3DTexture() override;

	uint32 id;				// Never used again for another texture, or for another image

	// Made by Lingo: 32-bit RGBA, first line of the picture first
	Graphics::Surface *image = nullptr;
	W3DTextureSource source = kW3DTextureEmpty;
	int member = 0, castLib = 0;	// The cast member it was made from

	// An empty texture tells low, 0 and 0 for these until it gets an image
	bool nearFiltering = true;		// Smooth if it is drawn larger than it is
	// shortcut: only kept for Lingo, textures are always drawn complete
	bool compressed = true;
	Common::String quality = "medium", renderFormat = "default";
	Common::String defaultFormat = "rgba5551";	// What "default" is, the same for all textures

	// Of rendered ones. Lingo gets a copy, which only changes if isImageUpdated is set.
	bool isImageUpdated = true, isRendered = false;
	Common::SharedPtr<Datum> lingoImage;	// Made when it is needed

	int scaledDown = 0;	// How often its size was halved

	// The encoded image, and its optional alpha channel
	byte type = 0;
	Common::Array<byte> data;
	byte alphaType = 0;
	Common::Array<byte> alphaData;

	// Returns 32-bit RGBA, first line of the picture first, or nullptr. The
	// caller has to free it. Overlays keep their size if it was scaled down.
	Graphics::Surface *decode(bool &hasAlpha, bool keepsSize = false) const;
	void scaleDown();
	Common::SharedPtr<W3DTexture> clone() const;
	// Takes over the image, which may be nullptr
	void setImage(W3DTextureSource newSource, Graphics::Surface *newImage);
	void setRenderFormat(const Common::String &format);
	void setDefaultFormat(const Common::String &format);

private:
	Graphics::Surface *decodeImage(bool &hasAlpha) const;
	W3DTexture(const W3DTexture &);
	W3DTexture &operator=(const W3DTexture &);
};

// How a texture layer is combined with what is below it
enum {
	kW3DLayerReplace,
	kW3DLayerAdd,
	kW3DLayerMultiply,
	kW3DLayerBlend
};

enum {
	kW3DBlendAlpha,
	kW3DBlendConstant
};

// Where the texture coordinates come from
enum {
	kW3DModeNone,			// The mesh
	kW3DModeWrapPlanar,
	kW3DModeWrapCylindrical,
	kW3DModeWrapSpherical,
	kW3DModeReflection,
	kW3DModeDiffuseLight,
	kW3DModeSpecularLight
};

struct W3DTextureLayer {
	uint index = 0;
	Common::String texture;
	float intensity = 1;
	byte blendFunction = kW3DLayerMultiply;
	byte blendSource = kW3DBlendConstant;
	float blendConstant = 0.5f;
	byte mode = kW3DModeNone;
	Math::Matrix4 textureTransform, wrapTransform;
	bool repeatU = true, repeatV = true;
	bool isNormalMapped = false;	// Only kept, reflections look the same with it
};

enum W3DRenderStyle {
	kW3DRenderFill,
	kW3DRenderWire,
	kW3DRenderPoint
};

// Draws with a few colors, which depend on the light
struct W3DPainter {
	enum Style {
		kToon,
		kGradient,
		kBlackAndWhite
	};

	Style style = kGradient;
	int colorSteps = 2;		// 2, 4, 8 or 16
	int shadowPercentage = 50, highlightPercentage = 50;	// Of the steps
	float shadowStrength = 1, highlightStrength = 1;
};

struct W3DShader : public W3DItem {
	const char *type = "standard";	// Or painter, engraver, newsprint, inker, normalMap, parallaxMap
	Common::String material;
	Common::Array<W3DTextureLayer> layers;

	W3DPainter painter;
	// Of engravers and newsprints. The brightness is in percent, the rotation in degrees.
	float brightness = 0, density = 40, rotation = 0;

	bool transparent = true;
	bool flat = false;
	bool useDiffuseWithTexture = false;
	byte multiTexturing = 1;	// Only kept, all layers are drawn in one pass
	int alphaSort = 0;			// Whether to draw the transparent faces from back to front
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

// A position, rotation and scale
struct W3DPose {
	Math::Vector3d position;
	Math::Quaternion rotation;
	Math::Vector3d scale = Math::Vector3d(1, 1, 1);

	W3DPose operator*(const W3DPose &other) const;
	bool operator==(const W3DPose &other) const {
		return position == other.position && rotation == other.rotation && scale == other.scale;
	}
	W3DPose interpolate(const W3DPose &other, float amount) const;
	Math::Matrix4 toMatrix() const;
	static W3DPose fromMatrix(const Math::Matrix4 &matrix);
};

struct W3DKeyFrame : public W3DPose {
	float time = 0;
};

struct W3DTrack {
	Common::String name;
	Common::Array<W3DKeyFrame> keyFrames;

	// Before the first and after the last key frame, their pose is returned
	W3DPose getPose(float time) const;
};

struct W3DSkeleton;

struct W3DMotion : public W3DItem {
	// Moves a bone and those below it with another motion
	struct Mapping {
		Common::String bone;	// Empty: all of them
		Common::SharedPtr<W3DMotion> motion;
	};

	Common::Array<W3DTrack> tracks;
	Common::Array<Mapping> mappings;	// The later ones replace the earlier ones
	float duration = -1;	// For Lingo, -1: until the end

	float getStart() const;
	float getEnd() const;
	float getDuration() const { return duration < 0 ? getEnd() : duration; }
	uint getTrackCount() const;
	// Ignored if it would form a circle
	void map(const Common::SharedPtr<W3DMotion> &motion, const Common::String &bone);
	bool uses(const W3DMotion &motion) const;
	// Returns nullptr if there is none. Without a skeleton the bone is ignored.
	const W3DTrack *findTrack(const W3DSkeleton *skeleton, uint bone) const;

private:
	const W3DMotion *findMotion(const W3DSkeleton *skeleton, int bone, int below) const;
};

struct W3DMesh;
struct W3DBoneWeight;

struct W3DBone {
	Common::String name;
	int parent = -1;				// It is always before its children
	float length = 0;				// Along the X axis, the children start at the end
	W3DPose pose;					// Without a motion, relative to the end of the parent
	Math::Matrix4 fromReference;	// From the space of the mesh to the one of the bone
};

// The bones of a model. The first one is the root, its pose moves the model.
struct W3DSkeleton {
	Common::Array<W3DBone> bones;

	int findBone(const Common::String &name) const;	// -1 if there is none
	bool isBelow(int bone, int ancestor) const;
	void calculateReference();
	// Where the bones are in the model, given their own transforms
	Common::Array<Math::Matrix4> getTransforms(const Common::Array<Math::Matrix4> &own) const;
};

// All times are in seconds
struct W3DMotionEvent {
	Common::String motion;
	bool isStart;		// Otherwise it ended
	float time;			// In the motion
};

// A motion in the playlist of a W3DMotionPlayer. All times are in seconds.
struct W3DPlayedMotion {
	Common::String name;
	Common::SharedPtr<W3DMotion> motion;
	bool loop = false;
	bool sync = false;		// Starts where the one before it ended
	bool hasOffset = false;	// Otherwise it starts at "start"
	float start = 0;
	float end = -1;			// -1: the end of the motion
	float offset = 0;
	float scale = 1;

	float time = 0;
	bool isStarted = false;	// The event for it was added

	Common::HashMap<uint, W3DPose> setPoses;	// Of the bones moved by a script

	// Of the only track, or the one for a bone if there is a skeleton
	W3DPose getPose(const W3DSkeleton *skeleton, uint bone = 0) const;
	void activate(float syncPosition);
};

// Moves a model or its bones with a list of motions, the first one is being
// played
struct W3DMotionPlayer {
	// What goes on from its last value when the next motion or loop starts.
	// The rest starts again. The lowest three bits are also used for "locked".
	enum Continue {
		kContinuePosition = 0x007,
		kContinueRotation = 0x070,
		kContinueScale = 0x700
	};

	bool attached = false;
	bool playing = true;
	bool rootLock = false;
	bool autoBlend = true;
	float playRate = 1;
	float blendTime = 0.5f;
	float blendFactor = 0;		// Only used without autoBlend
	uint32 continued = 0;
	uint32 locked = 0;

	Common::Array<W3DPlayedMotion> playList;
	Common::Array<W3DMotionEvent> events;	// For Lingo, which removes them

	bool isForBones = false;
	Common::SharedPtr<W3DSkeleton> skeleton;	// nullptr if the model has no bones
	Common::Array<Math::Matrix4> boneTransforms;	// Relative to the end of the parent
	Common::HashMap<uint, Common::SharedPtr<W3DMesh> > posedMeshes;	// The ones used since the last frame

	void setSkeleton(const Common::SharedPtr<W3DSkeleton> &newSkeleton);
	// The bone stays there until another motion is played
	void setBoneTransform(uint index, const Math::Matrix4 &transform);
	void deform(W3DMesh &mesh, const Common::Array<W3DBoneWeight> &weights) const;
	// Of the vertices, as they are moved by the bones
	Common::Array<Math::Vector3d> getPositions(const W3DMesh &mesh) const;
	// The positions and normals which meshDeform shows. Changes of them are
	// lost in the next frame, as in Director.
	W3DMesh &getPosedMesh(uint index, const W3DMesh &mesh);

	void add(const W3DPlayedMotion &motion, bool atFront, Math::Matrix4 &transform);
	void removeFirst(Math::Matrix4 &transform);
	void removeLast();
	// Moves the model as far as it went since the last call
	void update(float seconds, Math::Matrix4 &transform);
	// The player of a cloned model, it starts from the beginning
	W3DMotionPlayer clone() const;
	void start() { changeMotion(nullptr); }

private:
	void changeMotion(const W3DPlayedMotion *previous);
	void endBlending();
	void advance(W3DPlayedMotion &motion, W3DPose &offset, float seconds) const;
	W3DPose getContinuation(const W3DPose &offset, const W3DPose &from, const W3DPose &to) const;
	void applyPose(Math::Matrix4 &transform);

	W3DPose _pose;				// The one which is already in the transform
	W3DPose _offset;
	float _syncPosition = 0;

	// The motion before the current one is played on, while it fades out
	bool _isBlending = false;
	W3DPlayedMotion _previous;
	W3DPose _previousOffset;
	float _blendPosition = 0;
	float _blendLength = 0;
};

// The level of detail, 1 shows all the faces
struct W3DLod {
	bool isAuto = true;		// The level depends on the size on the screen
	float bias = 1;			// For the automatic level
	float level = 1;		// Also set by the automatic one
};

// The modifier collision of a model
struct W3DCollision {
	enum Mode {
		kSphere,
		kBox,
		kMesh
	};

	bool attached = false;
	int enabled = 1, resolve = 1, immovable = 0;	// Lingo gets back the numbers which it sets
	Mode mode = kSphere;

	// The transforms in the world
	Math::Matrix4 previous, current;
	bool hasPrevious = false;	// Nothing is hit before
};

struct W3DFace {
	uint32 vertices[3];
};

// Moves a corner of a face to another vertex, from this resolution on
struct W3DUpdate {
	uint32 face;
	uint corner;
	uint32 vertex;
	uint32 resolution;
};

struct W3DBoneWeight {
	uint32 vertex;
	uint32 bone;
	float weight;
};

struct W3DMesh {
	Common::Array<Math::Vector3d> positions;
	Common::Array<Math::Vector3d> normals;
	Common::Array<Common::Array<Math::Vector2d> > texCoords;	// One array per layer
	Common::Array<Math::Vector3d> colors;	// Used instead of the diffuse color of the material, if there are any
	Common::Array<W3DFace> faces;
	Common::Array<W3DBoneWeight> weights;	// Vertices without a bone do not move

	// For less detail, ordered by resolution
	Common::Array<W3DFace> coarseFaces;	// Before their updates
	Common::Array<uint32> faceResolutions;
	Common::Array<W3DUpdate> updates;

	Common::Array<W3DFace> getFaces(uint32 resolution) const;
};

// The modifier sds of a model, which makes smaller faces for smooth shapes
struct W3DSubdivision {
	bool attached = false;
	int enabled = 1;
	int depth = 1;			// Each level has four times the faces
	float tension = 65;		// In percent, 100 keeps the shape
	float error = 0;
	// shortcut: only kept for Lingo, all faces are divided. That needs more time than
	// dividing what is close to the camera, but looks the same or better.
	bool isAdaptive = false;

	uint getLevels(uint faces) const;
	const Common::Array<W3DMesh> &subdivide(const Common::Array<const W3DMesh *> &meshes);

private:
	Common::Array<W3DMesh> _source, _result;	// Of the last drawing
	uint _levels = 0;
	float _tension = 0;
};

// The modifiers inker and toon, which draw lines. A toon is also painted.
struct W3DInker {
	bool attached = false, isToon = false;
	W3DPainter painter;		// Only for toon
	Math::Vector3d lineColor;
	int silhouettes = 1, creases = 1, boundary = 1, useLineOffset = 0;
	float creaseAngle = 0.01f;	// The cosine of the angle between the faces
	float lineOffset = -2;	// Negative values are closer to the camera

	// Gets pairs of vertices. eye is in the space of the model.
	void findLines(const W3DMesh &mesh, const Math::Vector3d &eye, bool isDirection, Common::Array<uint32> &lines) const;
};

// A texture in front of or behind the picture of a camera
struct W3DOverlay {
	Common::String texture;
	Common::Point pos;		// Of the top left corner before it is turned
	Common::Point regPoint;	// Moves it, not scaled
	float rotation = 0;		// In degrees, clockwise around its center
	float scale = 1;
	float blend = 100;
};

enum W3DFogMode {
	kW3DFogLinear,
	kW3DFogExponential,
	kW3DFogExponential2
};

// The userData of a node. Lingo changes the list in place, so every copy of the
// node gets its own.
struct W3DUserData {
	Common::String text;	// From the file: "name=value;name=value;"
	Common::SharedPtr<Datum> list;	// Made from it when it is needed

	W3DUserData() {}
	W3DUserData(const W3DUserData &other);
	W3DUserData &operator=(const W3DUserData &other);
	const Datum &getList();
};

class W3DWorld;
struct W3DView;

struct W3DNode : public W3DItem {
	W3DNodeType type = kW3DNodeGroup;
	Common::String parent;
	uint order = 0;					// Among the children of the parent
	W3DUserData userData;
	bool debug = false;				// shortcut: only kept, Director draws the bounding sphere and axes
	Math::Matrix4 transform;		// Relative to the parent
	// The directions which pointAt() turns to the target and up
	Math::Vector3d pointAtFront = Math::Vector3d(0, 0, -1);
	Math::Vector3d pointAtUp = Math::Vector3d(0, 1, 0);

	Common::String resource;		// Light or model resource
	mutable int parentIndex = -1, resourceIndex = -1;	// Where they were found the last time
	Common::String style;
	Common::String shader;
	uint visibility = 0;			// 1: front, 2: back
	Common::Array<Common::String> shaders;	// For each mesh, see addDefaults()

	bool orthographic = false;
	float hither = 1;
	float yon = 0;
	float fieldOfView = 0;
	float orthoHeight = 200;
	Common::Rect rect = Common::Rect(1, 1);	// Where it is drawn in the sprite
	Math::Vector3d clearColor;
	bool clearAtRender = true;
	bool fogEnabled = false;
	W3DFogMode fogMode = kW3DFogExponential;
	Math::Vector3d fogColor;
	float fogNear = 0, fogFar = 1000;	// fogNear is only for the linear one
	Common::Array<W3DOverlay> overlays, backdrops;	// Not copied with the camera
	// The one which is drawn over this one, also not copied. Use setNextView(),
	// they must not form a circle.
	Common::WeakPtr<W3DNode> nextView;
	Common::WeakPtr<W3DWorld> nextWorld;	// Where it is from
	// A camera only shows this node and what is below it
	Common::WeakPtr<W3DNode> rootNode;
	bool isWorldRoot = true;	// Otherwise it is rootNode
	void setNextView(const W3DView &view);

	// The other modifiers belong to the model resource
	W3DMotionPlayer keyframePlayer, bonesPlayer;
	W3DCollision collision;
	bool hasLod = false;	// Otherwise the one of the model resource is used
	W3DLod lod;

	void removeModifiers();
};

// What newMesh() makes, the meshes are built from it. The corners of a face have
// separate indexes for each kind of value.
struct W3DMeshSource {
	struct Face {
		W3DFace positions{}, normals{}, colors{};
		Common::Array<W3DFace> texCoords;	// One for each layer
		Common::String shader = "DefaultShader";
	};

	Common::Array<Math::Vector3d> positions, normals, colors;
	Common::Array<Common::Array<Math::Vector2d> > texCoords;	// One array per layer
	Common::Array<Face> faces;

	Common::Array<Common::String> shaders;	// Of the built meshes
	bool hasNewShaders = false;		// The models do not have them yet

	void allocate(uint faceCount, uint vertexCount, uint normalCount, uint colorCount, const Common::Array<uint> &texCoordCounts);
	void generateNormals(bool isSmooth);
	void build(Common::Array<W3DMesh> &meshes);
};

// Which shader is used for each mesh
struct W3DStyle {
	Common::String name;
	Common::Array<Common::String> shaders;
};

enum W3DResourceType {
	kW3DResourceFile,
	kW3DResourcePlane,
	kW3DResourceBox,
	kW3DResourceSphere,
	kW3DResourceCylinder,
	kW3DResourceParticle,
	kW3DResourceMesh,
	kW3DResourceExtruder
};

enum W3DExtruderFace {
	kW3DExtruderFront = 1,
	kW3DExtruderBack = 2,
	kW3DExtruderTunnel = 4
};

enum W3DBevelType {
	kW3DBevelNone,
	kW3DBevelMiter,
	kW3DBevelRound
};

// A character of 3D text
struct W3DGlyph {
	Common::Array<Graphics::GlyphContour> outline;
	Math::Vector2d position;
};

enum W3DBoxSide {
	kW3DBoxFront,
	kW3DBoxRight,
	kW3DBoxBack,
	kW3DBoxLeft,
	kW3DBoxTop,
	kW3DBoxBottom,
	kW3DBoxSides
};

struct W3DParticle {
	enum State {
		kWaiting,	// Not old enough to be emitted for the first time
		kReady,
		kAlive,
		kDead
	};

	Math::Vector3d position, velocity;
	float age = 0;
	State state = kWaiting;
};

// Fire, smoke, water... All times are in seconds, the angle is in degrees.
struct W3DParticles {
	bool isBurst = false;	// All at once, otherwise a stream
	bool tweenBySpeed = false;	// The size and the color, otherwise by the age
	bool isGaussian = false;	// Only kept for Lingo, Director does not use it either
	bool paused = false;
	bool faceCamera = true, useUpVector = false;
	byte blendFunction = kW3DLayerBlend;
	int loop = 1;			// Emits the dead ones again
	float lifetime = 10;
	float angle = 180;		// Between the direction and the ones farthest from it
	float minSpeed = 0, maxSpeed = 1;
	float pathStrength = 0.1f;
	float drag = 0;			// Percent of the speed of the wind reached with each drawing
	float startSize = 1, endSize = 1;
	Math::Vector4d startColor = Math::Vector4d(1, 1, 1, 1), endColor = Math::Vector4d(1, 1, 1, 1);
	Math::Vector3d gravity, wind, upVector = Math::Vector3d(0, 1, 0);
	Math::Vector3d direction = Math::Vector3d(1, 0, 0);
	Common::Array<Math::Vector3d> region = Common::Array<Math::Vector3d>(1);	// 1, 2 or 4 points
	Common::Array<Math::Vector3d> path;
	Common::String texture;

	Common::Array<W3DParticle> particles;

	void setDirection(const Math::Vector3d &newDirection);
	void setRegion(const Common::Array<Math::Vector3d> &points);
	// Has to be called after the lifetime or isBurst was changed
	void restart(uint count);
	void restart() { restart(particles.size()); }
	void update(float seconds);
	void getBounds(Math::Vector3d &center, float &radius) const;

private:
	float getRandom(float low, float high);
	void emit(W3DParticle &particle);
	Math::Vector3d getPathPoint(float amount, const Common::Array<float> &distances) const;

	Math::Vector3d _axis = Math::Vector3d(1, 0, 0);
	uint32 _seed = 1;
	bool _isStarted = false;
};

struct W3DModelResource : public W3DItem {
	W3DResourceType type = kW3DResourceFile;

	// The parameters of the generated shapes, see build()
	uint sides = 1;					// 1: front, 2: back
	float width = 50, height = 50, length = 50;
	float widthVertices = 2, heightVertices = 2, lengthVertices = 2;
	float boxSide[kW3DBoxSides] = { 1, 1, 1, 1, 1, 1 };
	float radius = 25, topRadius = 25, bottomRadius = 25;
	float topCap = 1, bottomCap = 1;
	float resolution = 20, numSegments = 2;
	uint numRings = 20;				// Of a sphere, depends on the resolution once that was set
	float startAngle = 0, endAngle = 360;

	// Only used by kW3DResourceExtruder
	Common::Array<W3DGlyph> glyphs;
	uint faces = kW3DExtruderFront | kW3DExtruderBack | kW3DExtruderTunnel;
	W3DBevelType bevelType = kW3DBevelNone;
	float bevelDepth = 1, tunnelDepth = 50;
	float smoothness = 5;		// Lines of each curve

	W3DParticles particles;		// Only used by kW3DResourceParticle
	W3DMeshSource source;		// Only used by kW3DResourceMesh

	bool isGenerated() const { return type != kW3DResourceFile; }
	// Makes the meshes of a generated shape
	void build();
	// Needed before using the bounds, once the meshes were changed
	void updateBounds();

	Common::Array<W3DMesh> meshes;
	Common::Array<W3DStyle> styles;
	Common::SharedPtr<W3DSkeleton> skeleton;	// nullptr if there are no bones
	Math::Vector3d boundingCenter;
	float boundingRadius = 0;
	bool hasNewBounds = false;
	W3DLod lod;
	uint32 maxResolution = 0;		// 0 if there is no level of detail
	bool canSubdivide = true;		// Files can be exported without support for the modifier sds

	// Modifiers of all models with this resource
	W3DInker inker;
	W3DSubdivision subdivision;
	bool hasMeshDeform = false;
	// All in the order of Director. A model only has the players and collision if
	// they were also added to itself.
	Common::Array<Common::String> modifiers;
	void addModifier(const Common::String &name);
	bool removeModifier(const Common::String &name);	// False if it is not in the list

private:
	void buildSide(bool isBack);
	void buildGlyphs();
};

// Where a ray hits a model, in the space of the world
struct W3DPick {
	Common::SharedPtr<W3DNode> node;
	float distance = std::numeric_limits<float>::max();
	uint mesh = 0, face = 0;
	Math::Vector3d vertices[3];		// Of the face
	float u = 0, v = 0;				// From the first vertex to the other ones

	Math::Vector3d getPosition() const;
};

// Two models which touch each other
struct W3DContact {
	Common::SharedPtr<W3DNode> models[2];
	bool resolve[2];	// Whether they are moved apart
	Math::Matrix4 transforms[2];	// In the world, where they do not touch yet
	Math::Vector3d point;
	Math::Vector3d normals[2];
};

struct W3DEventHandler;

// The contents of a W3D file, which is a "world" in Lingo
// Sprites can also show cameras from the worlds of other members
struct W3DView {
	Common::SharedPtr<W3DWorld> world;
	Common::SharedPtr<W3DNode> camera;
};

class W3DWorld {
public:
	template<typename T>
	using List = Common::Array<Common::SharedPtr<T> >;

	W3DWorld() {}
	W3DWorld(const W3DWorld &src);

	bool load(const byte *data, uint32 size);
	// Adds the items of another file. They replace the ones with the same names,
	// or get other names.
	bool merge(const byte *data, uint32 size, bool hasUniqueNames);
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
	// The same, but it looks at the last place first
	template<typename T>
	static int find(const List<T> &items, const Common::String &name, int &last) {
		if ((uint)last >= items.size() || !items[last]->name.equalsIgnoreCase(name))
			last = find(items, name);
		return last;
	}
	W3DMaterial *getMaterial(const W3DShader &shader);
	const W3DMaterial *getMaterial(const W3DShader &shader) const { return const_cast<W3DWorld *>(this)->getMaterial(shader); }
	W3DModelResource *getModelResource(const W3DNode &node) const {	// nullptr if there is none
		const int index = find(_modelResources, node.resource, node.resourceIndex);
		return index >= 0 ? _modelResources[index].get() : nullptr;
	}
	bool isInWorld(const W3DNode &node) const;
	Common::SharedPtr<W3DNode> getRootNode(const W3DNode &camera) const;	// nullptr if there is none
	// Also true for the node itself
	bool isAncestor(const W3DNode &ancestor, const W3DNode &node) const;

	// Creation from Lingo. The name has to be free.
	Common::SharedPtr<W3DShader> newShader(const Common::String &name);
	Common::SharedPtr<W3DNode> newNode(const Common::String &name, W3DNodeType type);
	// Also copies the children, and with isDeep their resources
	Common::SharedPtr<W3DNode> cloneNode(const W3DNode &node, const Common::String &name, bool isDeep);
	// The model can be in another world. Everything it uses is copied too.
	Common::SharedPtr<W3DNode> cloneModel(const W3DWorld &source, const W3DNode &model, const Common::String &name);
	Common::SharedPtr<W3DMotion> cloneMotion(const W3DMotion &motion, const Common::String &name);
	// Plays all motions up to this time, in milliseconds
	void updateMotions(uint32 time);
	// The models which collided since the last applyCollisions()
	Common::Array<W3DContact> findContacts();
	void resolveContact(const W3DContact &contact);
	void applyCollisions();
	void setResource(W3DNode &node, const Common::String &resource);
	// Of the bounding sphere of a model in the world
	float getRadius(const W3DNode &node) const;
	// In the world, with all children. The radius is -1 if there is nothing in it
	float getBoundingSphere(const W3DNode &node, Math::Vector3d &center) const;
	// Has to be called for a new bones player
	void updateSkeleton(W3DNode &node);
	// Has to be called after a resource was changed
	void updateModels(const W3DModelResource &resource);
	// The models which are hit by a ray, the closest ones first
	Common::Array<W3DPick> pick(const Math::Vector3d &origin, Math::Vector3d direction, const W3DNode *root = nullptr) const;
	// x and y are a pixel of the sprite
	Common::Array<W3DPick> pick(const W3DNode &camera, int x, int y) const;
	Math::Vector3d spriteToWorld(const W3DNode &camera, int x, int y) const;
	// Returns false if it is not in the picture
	bool worldToSprite(const W3DNode &camera, const Math::Vector3d &point, int &x, int &y) const;
	// These also remove what refers to the item
	void deleteShader(uint index);
	void deleteNode(uint index);

	Common::Array<W3DMaterial> _materials;
	List<W3DTexture> _textures;
	List<W3DShader> _shaders;
	List<W3DLight> _lights;
	List<W3DNode> _nodes;
	bool _isReplaced = false;	// The member has got another one
	List<W3DEventHandler> _eventHandlers;	// Of Lingo, a copy of the world has none
	List<W3DModelResource> _modelResources;
	List<W3DMotion> _motions;
	bool _isAnimationEnabled = true;	// Particles do not care

private:
	W3DWorld &operator=(const W3DWorld &);

	template<typename T>
	static Common::String getFreeName(const List<T> &items, const Common::String &name);
	void updateShaders(W3DNode &node);
	// Gives the models the shaders of their styles
	void fillShaders();

	class NameMap;
	struct NameMaps;
	void merge(W3DWorld &other, NameMaps &names);
	void copyNode(const W3DWorld &source, const W3DNode &node);

	uint _nodeOrder = 0;
	bool _hasMotionTime = false;
	uint32 _motionTime = 0;

	struct MeshState;
	struct ModelState;

	bool loadMaterial(CIFXBitStreamX &stream);
	bool loadTexture(CIFXBitStreamX &stream, const byte *data, uint32 size);
	bool loadShader(CIFXBitStreamX &stream, bool isOld);
	bool loadLight(CIFXBitStreamX &stream);
	bool loadNode(CIFXBitStreamX &stream, W3DNodeType type, bool isOldView = false);
	bool loadModel(CIFXBitStreamX &stream, Common::Array<ModelState> &states);
	bool loadLod(CIFXBitStreamX &stream);
	bool loadBones(CIFXBitStreamX &stream);
	bool loadSyncTable(CIFXBitStreamX &stream, Common::Array<ModelState> &states);
	bool loadGeometry(CIFXBitStreamX &stream, Common::Array<ModelState> &states);
	bool loadGeometryChange(CIFXBitStreamX &stream, const ModelState &model, MeshState &state, W3DMesh &mesh);
	bool loadMotion(CIFXBitStreamX &stream);
	bool loadMotionPlayer(CIFXBitStreamX &stream, bool isOld);
	bool finishModels(Common::Array<ModelState> &states);
};

} // End of namespace Director

#endif
