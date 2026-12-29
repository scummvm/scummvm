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

#include "director/director.h"
#include "director/movie.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/xtras-cast/shockwave3devents.h"
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"

namespace Director {

static const char *const typeNames[] = {
	"camera", "group", "light", "model", "modelResource", "motion", "shader", "texture", "colorBuffer", "fog", "overlay", "backdrop",
	"keyframePlayer", "bonesPlayer", "bone", "lod", "lod", "collision", "sds", "inker", "toon",
	"particle", "mesh", "emitter", "colorRange", "sizeRange", "blendRange", "face", "textureLayer", "textureLayer",
	"meshDeform", "mesh", "face", "textureLayer"
};

static const char *const visibilityNames[] = { "none", "front", "back", "both", nullptr };
static const char *const lightTypeNames[] = { "ambient", "directional", "point", "spot", nullptr };
static const char *const projectionNames[] = { "perspective", "orthographic", nullptr };
static const char *const fogModeNames[] = { "linear", "exponential", "exponential2", nullptr };
static const char *const axesNames[] = { "none", "x", "y", "xy", "z", "xz", "yz", "all", nullptr };
static const char *const renderStyleNames[] = { "fill", "wire", "point", nullptr };

static const uint kTextureLayers = 8;

enum Shockwave3DObject::Prop : int {
	// All
	kName,
	// Nodes
	kBoundingSphere, kChild, kParent, kPointAtOrientation, kTransform, kUserData, kWorldPosition,
	// Models
	kDebug, kResource, kShaderProp, kShaderList, kVisibility, kKeyframePlayerProp, kBonesPlayerProp, kModifier, kLodProp, kLodAuto, kLodBias, kLodLevel, kMeshDeformProp,
	kCollisionProp, kCollisionEnabled, kCollisionResolve, kCollisionImmovable, kCollisionMode,
	kSubdivisionProp, kInkerProp, kToonProp,
	kSubdivided, kDepth, kTension, kError, kSubdivisionMode,
	kLineColor, kSilhouettes, kCreases, kCreaseAngle, kBoundary, kLineOffset, kUseLineOffset,
	kPaintStyle, kColorSteps, kShadowPercentage, kShadowStrength, kHighlightPercentage, kHighlightStrength,	// Also of shaders
	kBrightness, kDensity, kHatchRotation,	// Of shaders
	kBoneProp, kBoneTransform, kBoneWorldTransform,
	// Cameras
	kColorBufferProp, kFieldOfView, kFogProp, kHither, kOrthoHeight, kProjection, kRect, kRootNode, kYon,
	kClearAtRender, kClearValue, kFogEnabled, kFogColor, kFogMode, kFogNear, kFogFar,
	kOverlayProp, kBackdropProp, kOverlaySource, kOverlayPos, kOverlayRegPoint, kOverlayRotation, kOverlayScale, kOverlayBlend,
	// Lights
	kAttenuation, kColor, kLightSpecular, kSpotAngle, kSpotDecay, kLightType,
	// Shaders
	kAmbient, kBlend, kDiffuse, kEmissive, kFlat, kRenderStyle, kShininess, kSpecular,
	kTransparent, kShaderType, kUseDiffuseWithTexture, kMultiTexturing, kAlphaSort,
	kDiffuseLightMap, kReflectionMap, kGlossMap, kSpecularLightMap,	// In the order of their layers
	// Texture layers, each also with "List" added to the name
	kTextureProp, kTextureMode, kTextureRepeat, kTextureRepeatU, kTextureRepeatV, kTextureCoordGenMode, kTextureTransform, kWrapTransform,
	kBlendFunction, kBlendSource, kBlendConstant,
	// Model resources
	kResourceType,
	// Meshes, these are lists
	kVertexList, kNormalList, kColorList, kTexCoordList, kFace, kMeshTextureLayer, kDeformedMesh,
	kFaceVertices, kFaceNormals, kFaceColors, kFaceTexCoords, kFaceShader, kNeighbor,
	// Particles
	kLifetime, kGravity, kWind, kDrag, kParticleTexture, kParticleBlend, kTweenMode, kPaused, kFaceCamera, kUseUpVector, kUpVector,
	kEmitterProp, kColorRangeProp, kSizeRangeProp, kBlendRangeProp, kRangeStart, kRangeEnd,
	kEmitterMode, kLoop, kNumParticles, kDirection, kRegion, kDistribution, kAngle, kPath, kPathStrength, kMinSpeed, kMaxSpeed,
	// Motions
	kDuration, kMotionType,
	// Players of motions
	kAutoBlend, kBlendFactor, kBlendTime, kCurrentLoopState, kCurrentTime, kLockTranslation, kPlayList,
	kPlayRate, kPlaying, kPositionReset, kRootLock, kRotationReset, kScaleReset,
	// Textures
	kTextureType, kTextureMember, kTextureImage, kTextureWidth, kTextureHeight, kCompressed, kNearFiltering, kQuality, kRenderFormat,
	kImageUpdated
};

struct Shockwave3DObject::PropProto {
	uint64 types;
	const char *name;
	Prop prop;
	bool isLayer;	// There is one for each texture layer
};

static const char *const textureModeNames[] = {
	"none", "wrapPlanar", "wrapCylindrical", "wrapSpherical", "reflection", "diffuseLight", "specularLight", nullptr
};
static const char *const blendFunctionNames[] = { "replace", "add", "multiply", "blend", nullptr };
static const char *const blendSourceNames[] = { "alpha", "constant", nullptr };
static const char *const resourceTypeNames[] = { "fromFile", "plane", "box", "sphere", "cylinder", "particle", "mesh", "extruder", nullptr };
static const char *const bevelTypeNames[] = { "none", "miter", "round", nullptr };
static const char *const displayFaceNames[] = { "front", "back", "tunnel", nullptr };	// In the order of W3DExtruderFace
static const char *const sideNames[] = { "", "front", "back", "both", nullptr };
static const char *const tweenModeNames[] = { "age", "velocity", nullptr };
static const char *const emitterModeNames[] = { "stream", "burst", nullptr };
static const char *const distributionNames[] = { "linear", "gaussian", nullptr };
static const char *const collisionModeNames[] = { "sphere", "box", "mesh", nullptr };
static const char *const shaderTypeNames[] = { "standard", "painter", "engraver", "newsprint", "inker", "normalMap", "parallaxMap", nullptr };
static const int kFirstNewShaderType = 5;	// Of Director 11.5
static const char *const paintStyleNames[] = { "toon", "gradient", "blackAndWhite", nullptr };

// The parameters of the generated shapes
struct Shockwave3DObject::ResourceProp {
	enum Format { kFloat, kInt, kBool };

	uint64 types;
	const char *name;
	float W3DModelResource::*value;
	Format format;
	float low, high;
};

#define PLANE (1 << kW3DResourcePlane)
#define BOX (1 << kW3DResourceBox)
#define SPHERE (1 << kW3DResourceSphere)
#define CYLINDER (1 << kW3DResourceCylinder)
#define EXTRUDER (1 << kW3DResourceExtruder)

static const float kMaxSize = 1e30f;
// More is accepted by Director, but it would only take all the memory
static const float kMaxVertices = 200;
static const int kMaxRenderedSize = 8192;	// Of textures
static const int kMaxMeshSize = 1 << 20;

#define TYPE(x) ((uint64)1 << Shockwave3DObject::x)
#define NODES (TYPE(kCamera) | TYPE(kGroup) | TYPE(kLight) | TYPE(kModel))
#define INKERS (TYPE(kInker) | TYPE(kToon))
#define PAINTERS (TYPE(kShader) | TYPE(kToon))
#define OVERLAYS (TYPE(kOverlay) | TYPE(kBackdrop))
#define LODS (TYPE(kLod) | TYPE(kResourceLod))
#define PLAYERS (TYPE(kKeyframePlayer) | TYPE(kBonesPlayer))
#define RANGES (TYPE(kColorRange) | TYPE(kSizeRange) | TYPE(kBlendRange))
#define DEFORMED (TYPE(kDeformMesh) | TYPE(kDeformFace))	// A face has the lists of its whole mesh

const Shockwave3DObject::PropProto Shockwave3DObject::_props[] = {
	{ ((1 << kListCount) - 1) | TYPE(kParticle) | TYPE(kMesh), "name",					kName, false },
	{ NODES,					"boundingSphere",		kBoundingSphere, false },
	{ NODES,					"child",				kChild, false },
	{ NODES,					"parent",				kParent, false },
	{ NODES,					"pointAtOrientation",	kPointAtOrientation, false },
	{ NODES,					"transform",			kTransform, false },
	{ NODES,					"userData",				kUserData, false },
	{ NODES,					"worldPosition",		kWorldPosition, false },
	{ TYPE(kModel),				"debug",				kDebug, false },
	{ TYPE(kModel),				"resource",				kResource, false },
	{ TYPE(kModel),				"shader",				kShaderProp, false },
	{ TYPE(kModel),				"shaderList",			kShaderList, false },
	{ TYPE(kModel),				"visibility",			kVisibility, false },
	{ TYPE(kModel),				"keyframePlayer",		kKeyframePlayerProp, false },
	{ TYPE(kModel),				"bonesPlayer",			kBonesPlayerProp, false },
	{ TYPE(kModel) | TYPE(kModelResource), "lod",		kLodProp, false },
	{ LODS,						"auto",					kLodAuto, false },
	{ LODS,						"bias",					kLodBias, false },
	{ LODS,						"level",				kLodLevel, false },
	{ TYPE(kModel),				"modifier",				kModifier, false },
	{ TYPE(kCamera),			"colorBuffer",			kColorBufferProp, false },
	{ TYPE(kCamera),			"fieldOfView",			kFieldOfView, false },
	{ TYPE(kCamera),			"fog",					kFogProp, false },
	{ TYPE(kCamera),			"hither",				kHither, false },
	{ TYPE(kCamera),			"orthoHeight",			kOrthoHeight, false },
	{ TYPE(kCamera),			"projection",			kProjection, false },
	{ TYPE(kCamera),			"projectionAngle",		kFieldOfView, false },
	{ TYPE(kCamera),			"rect",					kRect, false },
	{ TYPE(kCamera),			"rootNode",				kRootNode, false },
	{ TYPE(kCamera),			"yon",					kYon, false },
	{ TYPE(kCamera),			"overlay",				kOverlayProp, false },
	{ TYPE(kCamera),			"backdrop",				kBackdropProp, false },
	{ OVERLAYS,					"source",				kOverlaySource, false },
	{ OVERLAYS,					"loc",					kOverlayPos, false },
	{ OVERLAYS,					"regPoint",				kOverlayRegPoint, false },
	{ OVERLAYS,					"rotation",				kOverlayRotation, false },
	{ OVERLAYS,					"scale",				kOverlayScale, false },
	{ OVERLAYS,					"blend",				kOverlayBlend, false },
	{ TYPE(kColorBuffer),		"clearAtRender",		kClearAtRender, false },
	{ TYPE(kColorBuffer),		"clearValue",			kClearValue, false },
	{ TYPE(kFog),				"enabled",				kFogEnabled, false },
	{ TYPE(kFog),				"color",				kFogColor, false },
	{ TYPE(kFog),				"decayMode",			kFogMode, false },
	{ TYPE(kFog),				"near",					kFogNear, false },
	{ TYPE(kFog),				"far",					kFogFar, false },
	{ TYPE(kLight),				"attenuation",			kAttenuation, false },
	{ TYPE(kLight),				"color",				kColor, false },
	{ TYPE(kLight),				"specular",				kLightSpecular, false },
	{ TYPE(kLight),				"spotAngle",			kSpotAngle, false },
	{ TYPE(kLight),				"spotDecay",			kSpotDecay, false },
	{ TYPE(kLight),				"type",					kLightType, false },
	{ TYPE(kShader),			"ambient",				kAmbient, false },
	{ TYPE(kShader),			"blend",				kBlend, false },
	{ TYPE(kShader),			"diffuse",				kDiffuse, false },
	{ TYPE(kShader),			"emission",				kEmissive, false },
	{ TYPE(kShader),			"emissive",				kEmissive, false },
	{ TYPE(kShader),			"flat",					kFlat, false },
	{ TYPE(kShader),			"renderStyle",			kRenderStyle, false },
	{ TYPE(kShader),			"shininess",			kShininess, false },
	{ TYPE(kShader),			"specular",				kSpecular, false },
	{ TYPE(kShader),			"texture",				kTextureProp, true },
	{ TYPE(kShader),			"textureMode",			kTextureMode, true },
	{ TYPE(kShader),			"textureRepeat",		kTextureRepeat, true },
	{ TYPE(kShader),			"textureRepeatU",		kTextureRepeatU, true },
	{ TYPE(kShader),			"textureRepeatV",		kTextureRepeatV, true },
	{ TYPE(kShader),			"textureCoordGenMode",	kTextureCoordGenMode, true },
	{ TYPE(kShader),			"textureTransform",		kTextureTransform, true },
	{ TYPE(kShader),			"wrapTransform",		kWrapTransform, true },
	{ TYPE(kShader),			"blendFunction",		kBlendFunction, true },
	{ TYPE(kShader),			"blendSource",			kBlendSource, true },
	{ TYPE(kShader),			"blendConstant",		kBlendConstant, true },
	{ TYPE(kShader),			"diffuseLightMap",		kDiffuseLightMap, false },
	{ TYPE(kShader),			"glossMap",				kGlossMap, false },
	{ TYPE(kShader),			"reflectionMap",		kReflectionMap, false },
	{ TYPE(kShader),			"specularLightMap",		kSpecularLightMap, false },
	{ TYPE(kShader),			"transparent",			kTransparent, false },
	{ TYPE(kShader),			"type",					kShaderType, false },
	{ TYPE(kShader),			"useDiffuseWithTexture", kUseDiffuseWithTexture, false },
	{ TYPE(kShader),			"alphaSort",			kAlphaSort, false },
	{ TYPE(kShader),			"multiTexturing",		kMultiTexturing, false },
	{ TYPE(kModelResource) | TYPE(kParticle) | TYPE(kMesh), "type",	kResourceType, false },
	{ TYPE(kModel),				"meshDeform",			kMeshDeformProp, false },
	{ TYPE(kModel),				"collision",			kCollisionProp, false },
	{ TYPE(kCollision),			"enabled",				kCollisionEnabled, false },
	{ TYPE(kCollision),			"resolve",				kCollisionResolve, false },
	{ TYPE(kCollision),			"immovable",			kCollisionImmovable, false },
	{ TYPE(kCollision),			"mode",					kCollisionMode, false },
	{ TYPE(kModel),				"sds",					kSubdivisionProp, false },
	{ TYPE(kModel),				"inker",				kInkerProp, false },
	{ TYPE(kModel),				"toon",					kToonProp, false },
	{ TYPE(kSubdivision),		"enabled",				kSubdivided, false },
	{ TYPE(kSubdivision),		"depth",				kDepth, false },
	{ TYPE(kSubdivision),		"tension",				kTension, false },
	{ TYPE(kSubdivision),		"error",				kError, false },
	{ TYPE(kSubdivision),		"subdivision",			kSubdivisionMode, false },
	{ INKERS,					"lineColor",			kLineColor, false },
	{ INKERS,					"silhouettes",			kSilhouettes, false },
	{ INKERS,					"creases",				kCreases, false },
	{ INKERS,					"creaseAngle",			kCreaseAngle, false },
	{ INKERS,					"boundary",				kBoundary, false },
	{ INKERS,					"lineOffset",			kLineOffset, false },
	{ INKERS,					"useLineOffset",		kUseLineOffset, false },
	{ PAINTERS,					"style",				kPaintStyle, false },
	{ PAINTERS,					"colorSteps",			kColorSteps, false },
	{ PAINTERS,					"shadowPercentage",		kShadowPercentage, false },
	{ PAINTERS,					"shadowStrength",		kShadowStrength, false },
	{ PAINTERS,					"highlightPercentage",	kHighlightPercentage, false },
	{ PAINTERS,					"highlightStrength",	kHighlightStrength, false },
	{ TYPE(kShader),			"brightness",			kBrightness, false },
	{ TYPE(kShader),			"density",				kDensity, false },
	{ TYPE(kShader),			"rotation",				kHatchRotation, false },
	{ TYPE(kMeshDeform),		"mesh",					kDeformedMesh, false },
	{ TYPE(kDeformFace),		"neighbor",				kNeighbor, false },
	{ TYPE(kMeshDeform),		"face",					kFace, false },
	{ TYPE(kMesh) | DEFORMED, "vertexList",			kVertexList, false },
	{ TYPE(kMesh) | DEFORMED, "normalList",			kNormalList, false },
	{ TYPE(kMesh) | DEFORMED, "colorList",			kColorList, false },
	{ TYPE(kMesh) | TYPE(kMeshLayer) | DEFORMED | TYPE(kDeformLayer), "textureCoordinateList", kTexCoordList, false },
	{ TYPE(kMesh) | TYPE(kMeshLayer) | DEFORMED | TYPE(kDeformLayer), "texcoordList",	kTexCoordList, false },
	{ TYPE(kMesh) | TYPE(kDeformMesh), "face",					kFace, false },
	{ TYPE(kMesh) | TYPE(kMeshFace) | DEFORMED, "textureLayer",	kMeshTextureLayer, false },
	{ TYPE(kMeshFace),			"vertices",				kFaceVertices, false },
	{ TYPE(kMeshFace),			"normals",				kFaceNormals, false },
	{ TYPE(kMeshFace),			"colors",				kFaceColors, false },
	{ TYPE(kMeshFace) | TYPE(kMeshFaceLayer), "textureCoordinates", kFaceTexCoords, false },
	{ TYPE(kMeshFace) | TYPE(kMeshFaceLayer), "texcoords", kFaceTexCoords, false },
	{ TYPE(kMeshFace),			"shader",				kFaceShader, false },
	{ TYPE(kParticle),			"lifetime",				kLifetime, false },
	{ TYPE(kParticle),			"gravity",				kGravity, false },
	{ TYPE(kParticle),			"wind",					kWind, false },
	{ TYPE(kParticle),			"drag",					kDrag, false },
	{ TYPE(kParticle),			"texture",				kParticleTexture, false },
	{ TYPE(kParticle),			"blendFunction",		kParticleBlend, false },	// D11.5
	{ TYPE(kParticle),			"tweenMode",			kTweenMode, false },
	{ TYPE(kParticle),			"paused",				kPaused, false },
	{ TYPE(kParticle),			"faceCamera",			kFaceCamera, false },
	{ TYPE(kParticle),			"useUpVector",			kUseUpVector, false },
	{ TYPE(kParticle),			"upVector",				kUpVector, false },
	{ TYPE(kParticle),			"emitter",				kEmitterProp, false },
	{ TYPE(kParticle),			"colorRange",			kColorRangeProp, false },
	{ TYPE(kParticle),			"sizeRange",			kSizeRangeProp, false },
	{ TYPE(kParticle),			"blendRange",			kBlendRangeProp, false },
	{ RANGES,					"start",				kRangeStart, false },
	{ RANGES,					"end",					kRangeEnd, false },
	{ TYPE(kEmitter),			"mode",					kEmitterMode, false },
	{ TYPE(kEmitter),			"loop",					kLoop, false },
	{ TYPE(kEmitter),			"numParticles",			kNumParticles, false },
	{ TYPE(kEmitter),			"direction",			kDirection, false },
	{ TYPE(kEmitter),			"region",				kRegion, false },
	{ TYPE(kEmitter),			"distribution",			kDistribution, false },
	{ TYPE(kEmitter),			"angle",				kAngle, false },
	{ TYPE(kEmitter),			"path",					kPath, false },
	{ TYPE(kEmitter),			"pathStrength",			kPathStrength, false },
	{ TYPE(kEmitter),			"minSpeed",				kMinSpeed, false },
	{ TYPE(kEmitter),			"maxSpeed",				kMaxSpeed, false },
	{ TYPE(kTexture),			"type",					kTextureType, false },
	{ TYPE(kTexture),			"member",				kTextureMember, false },
	{ TYPE(kTexture),			"image",				kTextureImage, false },
	{ TYPE(kTexture),			"compressed",			kCompressed, false },
	{ TYPE(kTexture),			"nearFiltering",		kNearFiltering, false },
	{ TYPE(kTexture),			"quality",				kQuality, false },
	{ TYPE(kTexture),			"renderFormat",			kRenderFormat, false },
	{ TYPE(kTexture),			"updateRTImageOnRender", kImageUpdated, false },
	{ TYPE(kTexture),			"width",				kTextureWidth, false },
	{ TYPE(kTexture),			"height",				kTextureHeight, false },
	{ TYPE(kMotion),			"duration",				kDuration, false },
	{ TYPE(kMotion),			"type",					kMotionType, false },
	{ PLAYERS,					"autoBlend",			kAutoBlend, false },
	{ PLAYERS,					"blendFactor",			kBlendFactor, false },
	{ PLAYERS,					"blendTime",			kBlendTime, false },
	{ PLAYERS,					"currentLoopState",		kCurrentLoopState, false },
	{ PLAYERS,					"currentTime",			kCurrentTime, false },
	{ PLAYERS,					"time",					kCurrentTime, false },
	{ PLAYERS,					"lockTranslation",		kLockTranslation, false },
	{ PLAYERS,					"loopPositionReset",	kPositionReset, false },
	{ PLAYERS,					"loopRotationReset",	kRotationReset, false },
	{ PLAYERS,					"playing",				kPlaying, false },
	{ PLAYERS,					"playList",				kPlayList, false },
	{ PLAYERS,					"playRate",				kPlayRate, false },
	{ PLAYERS,					"scale",					kPlayRate, false },
	{ PLAYERS,					"positionReset",		kPositionReset, false },
	{ PLAYERS,					"rootLock",				kRootLock, false },
	{ PLAYERS,					"rotationReset",		kRotationReset, false },
	{ PLAYERS,					"scaleReset",			kScaleReset, false },
	{ TYPE(kBonesPlayer),		"bone",					kBoneProp, false },
	{ TYPE(kModelResource),		"bone",					kBoneProp, false },
	{ TYPE(kBone),				"transform",			kBoneTransform, false },
	{ TYPE(kBone),				"worldTransform",		kBoneWorldTransform, false },
	{ 0, nullptr, kName, false }
};

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

static Datum makeList() {
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	return d;
}

static Datum makeVector(const Math::Vector3d &v) {
	return Datum(new VectorObject(v));
}

static byte toColorByte(float f) {
	// Rounded down, but 85 / 255 * 255 has to be 85. Files can have values
	// above 1, for these Director returns the lower 8 bits.
	return (byte)(int)(CLIP<float>(f, 0, 1000) * 255 + 0.01f);
}

static Datum makeColor(float r, float g, float b) {
	return Datum(new ColorObject(toColorByte(r), toColorByte(g), toColorByte(b)));
}

static Datum makeFloat(float f) {
	return Datum((double)f);
}

static bool getFloat(const Datum &d, float &result) {
	if (d.type != INT && d.type != FLOAT) {
		g_lingo->lingoError("Number expected");
		return false;
	}
	result = d.asFloat();
	return true;
}

static bool getPoint(const Datum &d, Common::Point &result) {
	float x, y;
	if (d.type != POINT) {
		g_lingo->lingoError("Point expected");
		return false;
	}

	if (!getFloat(d.u.farr->arr[0], x) || !getFloat(d.u.farr->arr[1], y))
		return false;

	result = Common::Point((int)roundf(CLIP<float>(x, -0x7fff, 0x7fff)), (int)roundf(CLIP<float>(y, -0x7fff, 0x7fff)));
	return true;
}

static bool getVector(const Datum &d, Math::Vector3d &result) {
	const VectorObject *vector = LingoValues::toVector(d);
	if (vector)
		result = vector->_vector;
	else
		g_lingo->lingoError("Vector expected");
	return vector != nullptr;
}

template<typename T>
static bool getColor(const Datum &d, T &result) {
	const ColorObject *color = LingoValues::toColor(d);
	if (!color) {
		g_lingo->lingoError("Color expected");
		return false;
	}

	byte rgb[3];
	color->getRGB(rgb[0], rgb[1], rgb[2]);
	for (int i = 0; i < 3; i++)
		result.setValue(i, rgb[i] / 255.0f);
	return true;
}

// Returns the index of the symbol, or -1
static int getSymbol(const Datum &d, const char *const *names) {
	if (d.type != SYMBOL) {
		g_lingo->lingoError("Symbol expected");
		return -1;
	}

	for (int i = 0; names[i]; i++)
		if (d.u.s->equalsIgnoreCase(names[i]))
			return i;

	g_lingo->lingoError("Wrong type");
	return -1;
}

static Shockwave3DObject *toObject(const Datum &d) {
	return d.type == OBJECT ? dynamic_cast<Shockwave3DObject *>(d.u.obj) : nullptr;
}

const Shockwave3DObject::ResourceProp *Shockwave3DObject::findResourceProp(const Common::String &propName) const {
	static const ResourceProp props[] = {
		{ PLANE | BOX,			"width",			&W3DModelResource::width,			ResourceProp::kFloat,	0, kMaxSize },
		{ BOX | CYLINDER,		"height",			&W3DModelResource::height,			ResourceProp::kFloat,	0, kMaxSize },
		{ PLANE | BOX,			"length",			&W3DModelResource::length,			ResourceProp::kFloat,	0, kMaxSize },
		{ PLANE | BOX,			"widthVertices",	&W3DModelResource::widthVertices,	ResourceProp::kInt,		2, kMaxVertices },
		{ BOX,					"heightVertices",	&W3DModelResource::heightVertices,	ResourceProp::kInt,		2, kMaxVertices },
		{ PLANE | BOX,			"lengthVertices",	&W3DModelResource::lengthVertices,	ResourceProp::kInt,		2, kMaxVertices },
		{ SPHERE,				"radius",			&W3DModelResource::radius,			ResourceProp::kFloat,	0, kMaxSize },
		{ CYLINDER,				"topRadius",		&W3DModelResource::topRadius,		ResourceProp::kFloat,	0, kMaxSize },
		{ CYLINDER,				"bottomRadius",		&W3DModelResource::bottomRadius,	ResourceProp::kFloat,	0, kMaxSize },
		{ CYLINDER,				"topCap",			&W3DModelResource::topCap,			ResourceProp::kBool,	0, 1 },
		{ CYLINDER,				"bottomCap",		&W3DModelResource::bottomCap,		ResourceProp::kBool,	0, 1 },
		{ SPHERE | CYLINDER,	"resolution",		&W3DModelResource::resolution,		ResourceProp::kInt,		1, kMaxVertices },
		{ CYLINDER,				"numSegments",		&W3DModelResource::numSegments,		ResourceProp::kInt,		1, kMaxVertices },
		{ SPHERE | CYLINDER,	"startAngle",		&W3DModelResource::startAngle,		ResourceProp::kFloat,	0, 360 },
		{ SPHERE | CYLINDER,	"endAngle",			&W3DModelResource::endAngle,		ResourceProp::kFloat,	0, 360 },
		{ EXTRUDER,				"bevelDepth",		&W3DModelResource::bevelDepth,		ResourceProp::kFloat,	-kMaxSize, kMaxSize },
		{ EXTRUDER,				"tunnelDepth",		&W3DModelResource::tunnelDepth,		ResourceProp::kFloat,	-kMaxSize, kMaxSize },
		{ EXTRUDER,				"smoothness",		&W3DModelResource::smoothness,		ResourceProp::kInt,		1, 10 },
		{ 0, nullptr, nullptr, ResourceProp::kFloat, 0, 0 }
	};

	if (_type != kModelResource)
		return nullptr;
	for (const ResourceProp *p = props; p->name; p++)
		if ((p->types & (1 << static_cast<const W3DModelResource &>(*_item).type)) && propName.equalsIgnoreCase(p->name))
			return p;
	return nullptr;
}

static int findBoxSide(const W3DItem &item, const Common::String &propName) {
	static const char *const names[] = { "front", "right", "back", "left", "top", "bottom" };
	if (static_cast<const W3DModelResource &>(item).type == kW3DResourceBox)
		for (int i = 0; i < kW3DBoxSides; i++)
			if (propName.equalsIgnoreCase(names[i]))
				return i;
	return -1;
}

static W3DModelResource *toExtruder(W3DItem &item) {
	W3DModelResource &resource = static_cast<W3DModelResource &>(item);
	return resource.type == kW3DResourceExtruder ? &resource : nullptr;
}

static const char *getTypeName(Shockwave3DObject::Type type, const W3DItem &item) {
	if (type == Shockwave3DObject::kModelResource && static_cast<const W3DModelResource &>(item).isGenerated())
		return resourceTypeNames[static_cast<const W3DModelResource &>(item).type];
	return typeNames[type];
}

Shockwave3DObject::Shockwave3DObject(const Common::SharedPtr<W3DWorld> &world, Type type, const Common::SharedPtr<W3DItem> &item)
		: ValueObject(getTypeName(type, *item)), _world(world), _type(type), _item(item) {
}

Shockwave3DObject::Shockwave3DObject(const Shockwave3DObject &src)
		: ValueObject(src), _world(src._world), _type(src._type), _item(src._item), _allShadersOf(src._allShadersOf), _index(src._index), _layer(src._layer), _face(src._face) {
}

Shockwave3DObject::Type Shockwave3DObject::findList(const Common::String &name) {
	for (int i = 0; i < kListCount; i++)
		if (name.equalsIgnoreCase(typeNames[i]))
			return (Type)i;
	return kListCount;
}

static Shockwave3DObject::Type getNodeType(const W3DNode &node) {
	switch (node.type) {
	case kW3DNodeLight:
		return Shockwave3DObject::kLight;
	case kW3DNodeModel:
		return Shockwave3DObject::kModel;
	case kW3DNodeView:
		return Shockwave3DObject::kCamera;
	default:
		return Shockwave3DObject::kGroup;
	}
}

template<typename T>
static void getItems(const W3DWorld::List<T> &list, W3DWorld::List<W3DItem> &result) {
	for (auto &it : list)
		result.push_back(it);
}

static W3DWorld::List<W3DItem> getItems(const W3DWorld &world, Shockwave3DObject::Type type) {
	W3DWorld::List<W3DItem> result;
	switch (type) {
	case Shockwave3DObject::kModelResource:
		getItems(world._modelResources, result);
		break;

	case Shockwave3DObject::kMotion:
		getItems(world._motions, result);
		break;

	case Shockwave3DObject::kShader:
		getItems(world._shaders, result);
		break;

	case Shockwave3DObject::kTexture:
		getItems(world._textures, result);
		break;

	default:
		for (auto &it : world._nodes)
			if (getNodeType(*it) == type)
				result.push_back(it);
		break;
	}

	return result;
}

int Shockwave3DObject::getCount(const W3DWorld &world, Type type) {
	return getItems(world, type).size();
}

// Lingo counts from 1, and 1.6 is the second one
static int toIndex(const Datum &index) {
	return (index.type == FLOAT ? (int)roundf(index.u.f) : index.asInt()) - 1;
}

Datum Shockwave3DObject::find(const Common::SharedPtr<W3DWorld> &world, Type type, const Datum &id) {
	W3DWorld::List<W3DItem> items = getItems(*world, type);

	int index;
	if (id.type == STRING) {
		index = W3DWorld::find(items, *id.u.s);
	} else {
		index = (id.type == INT || id.type == FLOAT) ? toIndex(id) : -1;
		if (index < 0)
			g_lingo->lingoError("%s: Value out of range", typeNames[type]);
	}

	if (index < 0 || index >= (int)items.size())
		return Datum();
	return Datum(new Shockwave3DObject(world, type, items[index]));
}

Datum Shockwave3DObject::getElement(const Datum &list, const Datum &index) {
	int i = toIndex(index);
	if (list.type == ARRAY || list.type == POINT || list.type == RECT)
		return i >= 0 && i < (int)list.u.farr->arr.size() ? list.u.farr->arr[i] : Datum();

	if (VectorObject *vector = LingoValues::toVector(list))
		if (i >= 0 && i < 3)
			return makeFloat(vector->_vector.getValue(i));

	if (TransformObject *transform = LingoValues::toTransform(list))
		if (i >= 0 && i < 16)
			return makeFloat(transform->matrix()(i % 4, i / 4));

	g_lingo->lingoError("List expected");
	return Datum();
}

Common::String Shockwave3DObject::asString() {
	const char *type = getTypeName(_type, *_item);
	if (_type >= kListCount)
		return type;
	return Common::String::format("%s(\"%s\")", type, _item->name.c_str());
}

bool Shockwave3DObject::equals(const AbstractObject *obj) const {
	const Shockwave3DObject *other = dynamic_cast<const Shockwave3DObject *>(obj);
	return other && other->_type == _type && other->_item == _item && other->_index == _index && other->_layer == _layer && other->_face == _face;
}

Common::Array<Common::String> Shockwave3DObject::getModifiers() const {
	const W3DNode &model = node();
	const W3DModelResource *resource = _world->getModelResource(model);
	Common::Array<Common::String> result;
	if (!resource)
		return result;

	// Director does not show it for the others
	if (model.hasLod && !resource->isGenerated())
		result.push_back("lod");
	for (auto &it : resource->modifiers)
		if (it == "bonesPlayer" ? model.bonesPlayer.attached : it == "keyframePlayer" ? model.keyframePlayer.attached : it != "collision" || model.collision.attached)
			result.push_back(it);

	return result;
}

Datum Shockwave3DObject::makeObject(Type type, const Common::SharedPtr<W3DItem> &item) const {
	return Datum(new Shockwave3DObject(_world, type, item));
}

Datum Shockwave3DObject::makeNode(const Common::SharedPtr<W3DNode> &node) const {
	return makeObject(getNodeType(*node), node);
}

W3DLight *Shockwave3DObject::getLight() const {
	int index = W3DWorld::find(_world->_lights, node().resource);
	if (index < 0)
		g_lingo->lingoError("light(\"%s\") has no resource", node().name.c_str());
	return index >= 0 ? _world->_lights[index].get() : nullptr;
}

// Which shaders have the properties of only some types
bool Shockwave3DObject::isShaderProp(int prop, const Common::String &type) {
	if (prop >= kPaintStyle && prop <= kHighlightStrength)
		return type == "painter";
	if (prop == kHatchRotation)
		return type == "engraver";
	if (prop == kMultiTexturing || prop == kAlphaSort || (prop >= kTextureRepeatU && prop <= kTextureCoordGenMode))
		return g_director->getVersion() >= 1150;
	return (prop != kBrightness && prop != kDensity) || type == "engraver" || type == "newsprint";
}

const Shockwave3DObject::PropProto *Shockwave3DObject::findProp(const Common::String &propName) const {
	Type type = _type;
	if (type == kModelResource && static_cast<const W3DModelResource &>(*_item).type == kW3DResourceParticle)
		type = kParticle;
	else if (type == kModelResource && static_cast<const W3DModelResource &>(*_item).type == kW3DResourceMesh)
		type = kMesh;
	for (const PropProto *p = _props; p->name; p++)
		if ((p->types & ((uint64)1 << type)) && (type != kShader || isShaderProp(p->prop, static_cast<const W3DShader &>(*_item).type)) && (propName.equalsIgnoreCase(p->name) ||
				(p->isLayer && propName.equalsIgnoreCase(Common::String(p->name) + "List"))))
			return p->prop == kParticleBlend && g_director->getVersion() < 1150 ? nullptr : p;

	return nullptr;
}

bool Shockwave3DObject::hasProp(const Common::String &propName) {
	if (_type == kModelResource && toExtruder(*_item) && (propName.equalsIgnoreCase("displayFace") || propName.equalsIgnoreCase("bevelType")))
		return true;
	// Emitters have all properties. The unknown ones are 0 and setting them is ignored
	if (_type == kEmitter)
		return true;
	return findProp(propName) || findResourceProp(propName) || (_type == kModelResource && findBoxSide(*_item, propName) >= 0);
}

static Datum getRenderedImage(W3DTexture &texture) {
	if (!texture.lingoImage && texture.image) {
		ImageObject *image = new ImageObject(*texture.image);
		image->setAlpha(255);
		image->setUseAlpha(texture.isRendered);
		texture.lingoImage = Common::SharedPtr<Datum>(new Datum(image));
	}
	return texture.lingoImage ? *texture.lingoImage : Datum();
}

Datum Shockwave3DObject::getProp(const Common::String &propName) {
	if (_type == kModelResource) {
		const W3DModelResource &resource = static_cast<const W3DModelResource &>(*_item);
		int side = findBoxSide(*_item, propName);
		if (side >= 0)
			return Datum((int)resource.boxSide[side]);
		if (const ResourceProp *prop = findResourceProp(propName))
			return prop->format == ResourceProp::kFloat ? makeFloat(resource.*prop->value) : Datum((int)(resource.*prop->value));
		if (toExtruder(*_item) && propName.equalsIgnoreCase("bevelType"))
			return makeSymbol(bevelTypeNames[resource.bevelType]);

		if (toExtruder(*_item) && propName.equalsIgnoreCase("displayFace")) {
			Datum faces = makeList();
			for (int i = 0; displayFaceNames[i]; i++)
				if (resource.faces & (1 << i))
					faces.u.farr->arr.push_back(makeSymbol(displayFaceNames[i]));

			return faces;
		}
	}

	const PropProto *proto = findProp(propName);
	if (!proto)
		return _type == kEmitter ? Datum(0) : Datum();

	const W3DWorld &w = *_world;
	Datum list = makeList();

	if (proto->isLayer) {
		if (propName.equalsIgnoreCase(proto->name))
			return getLayerProp(proto->prop, 0);
		for (uint i = 0; i < kTextureLayers; i++)
			list.u.farr->arr.push_back(getLayerProp(proto->prop, i));
		return list;
	}

	if (proto->prop >= kSubdivided && proto->prop <= kHatchRotation)
		return getStyleProp(proto->prop);

	switch (proto->prop) {
	case kName:
		return Datum(_item->name);

	// Nodes
	case kBoundingSphere: {
		Math::Vector3d center;
		const float radius = w.getBoundingSphere(node(), center);
		list.u.farr->arr.push_back(makeVector(center));
		list.u.farr->arr.push_back(makeFloat(radius));
		return list;
	}

	case kChild:
		for (auto &it : w.getChildren(node()))
			list.u.farr->arr.push_back(makeNode(it));
		return list;

	case kParent: {
		int index = node().parent.empty() ? -1 : W3DWorld::find(w._nodes, node().parent);
		return index >= 0 ? makeNode(w._nodes[index]) : Datum();
	}

	case kUserData:
		return node().userData.getList();

	case kDebug:
		return Datum((int)node().debug);

	case kPointAtOrientation:
		list.u.farr->arr.push_back(makeVector(node().pointAtFront));
		list.u.farr->arr.push_back(makeVector(node().pointAtUp));
		return list;

	case kTransform:
		return Datum(new TransformObject(&node().transform, Datum(this)));

	case kWorldPosition:
		return makeVector(w.getWorldTransform(node()).getPosition());

	// Models
	case kResource: {
		int index = W3DWorld::find(w._modelResources, node().resource);
		return index >= 0 ? makeObject(kModelResource, w._modelResources[index]) : Datum();
	}

	case kShaderProp:
	case kShaderList:
		for (auto &it : node().shaders) {
			int index = W3DWorld::find(w._shaders, it);
			list.u.farr->arr.push_back(index >= 0 ? makeObject(kShader, w._shaders[index]) : Datum());
		}

		return proto->prop == kShaderList ? list : getElement(list, Datum(1));

	case kVisibility:
		return makeSymbol(visibilityNames[node().visibility & 3]);

	// Cameras
	case kColorBufferProp:
		return makeObject(kColorBuffer, _item);

	case kFieldOfView:
		return makeFloat(node().fieldOfView);

	case kFogProp:
		return makeObject(kFog, _item);

	case kHither:
		return makeFloat(node().hither);

	case kOrthoHeight:
		return makeFloat(node().orthoHeight);

	case kProjection:
		return makeSymbol(projectionNames[node().orthographic]);

	case kRect:
		return Datum(node().rect);

	case kRootNode: {
		const Common::SharedPtr<W3DNode> root = w.getRootNode(node());
		return root ? makeNode(root) : Datum(0);
	}

	case kYon:
		return makeFloat(node().yon);

	case kClearAtRender:
		return Datum((int)node().clearAtRender);

	case kClearValue:
		return makeColor(node().clearColor.x(), node().clearColor.y(), node().clearColor.z());

	case kFogEnabled:
		return Datum((int)node().fogEnabled);

	case kFogColor:
		return makeColor(node().fogColor.x(), node().fogColor.y(), node().fogColor.z());

	case kFogMode:
		return makeSymbol(fogModeNames[node().fogMode]);

	case kFogNear:
		return makeFloat(node().fogNear);

	case kFogFar:
		return makeFloat(node().fogFar);

	case kOverlayProp:
	case kBackdropProp:
		g_lingo->lingoError("Access not supported");	// Only one of them, or their count
		return Datum();

	case kOverlaySource:
		return getOverlay() && W3DWorld::find(w._textures, getOverlay()->texture) >= 0 ? find(_world, kTexture, Datum(getOverlay()->texture)) : Datum();

	case kOverlayPos:
		return getOverlay() ? Datum(getOverlay()->pos) : Datum();

	case kOverlayRegPoint:
		return getOverlay() ? Datum(getOverlay()->regPoint) : Datum();

	case kOverlayRotation:
		return getOverlay() ? makeFloat(getOverlay()->rotation) : Datum();

	case kOverlayScale:
		return getOverlay() ? makeFloat(getOverlay()->scale) : Datum();

	case kOverlayBlend:
		return getOverlay() ? makeFloat(getOverlay()->blend) : Datum();

	case kLifetime:
	case kGravity:
	case kWind:
	case kDrag:
	case kParticleTexture:
	case kParticleBlend:
	case kTweenMode:
	case kPaused:
	case kFaceCamera:
	case kUseUpVector:
	case kUpVector:
	case kRangeStart:
	case kRangeEnd:
	case kEmitterMode:
	case kLoop:
	case kNumParticles:
	case kDirection:
	case kRegion:
	case kDistribution:
	case kAngle:
	case kPath:
	case kPathStrength:
	case kMinSpeed:
	case kMaxSpeed:
		return getParticleProp(proto->prop);

	case kEmitterProp:
		return makeObject(kEmitter, _item);

	case kColorRangeProp:
		return makeObject(kColorRange, _item);

	case kSizeRangeProp:
		return makeObject(kSizeRange, _item);

	case kBlendRangeProp:
		return makeObject(kBlendRange, _item);

	case kResourceType:
		return makeSymbol(resourceTypeNames[static_cast<const W3DModelResource &>(*_item).type]);

	case kVertexList:
	case kNormalList:
	case kColorList:
	case kTexCoordList:
	case kFace:
	case kMeshTextureLayer:
	case kDeformedMesh:
	case kFaceVertices:
	case kFaceNormals:
	case kFaceColors:
	case kFaceTexCoords:
	case kFaceShader:
		return getMeshProp(proto->prop);

	// Motions
	case kDuration:
		return Datum((int)(static_cast<const W3DMotion &>(*_item).getDuration() * 1000));

	case kMotionType: {
		const uint tracks = static_cast<const W3DMotion &>(*_item).getTrackCount();
		return makeSymbol(tracks == 0 ? "none" : tracks == 1 ? "keyFrame" : "bones");
	}

	case kKeyframePlayerProp:
		if (node().keyframePlayer.attached)
			return makeObject(kKeyframePlayer, _item);

		g_lingo->lingoError("%s has no keyframePlayer", asString().c_str());
		return Datum();

	case kBonesPlayerProp:
		if (node().bonesPlayer.attached)
			return makeObject(kBonesPlayer, _item);

		g_lingo->lingoError("%s has no bonesPlayer", asString().c_str());
		return Datum();

	case kBoneProp: {
		if (_type == kModelResource) {
			// They can only be counted
			const W3DSkeleton *bones = getSkeleton();
			list.u.farr->arr.resize(bones ? bones->bones.size() : 0);
			return list;
		}

		const Common::SharedPtr<W3DSkeleton> &skeleton = player().skeleton;
		for (uint i = 0; skeleton && i < skeleton->bones.size(); i++) {
			Shockwave3DObject *bone = new Shockwave3DObject(_world, kBone, _item);
			bone->_index = i;
			list.u.farr->arr.push_back(Datum(bone));
		}

		return list;
	}

	case kBoneTransform:
	case kBoneWorldTransform: {
		const W3DMotionPlayer &bones = node().bonesPlayer;
		if (_index >= bones.boneTransforms.size())	// It has another resource now
			return Datum();
		if (proto->prop == kBoneTransform)
			return Datum(new TransformObject(bones.boneTransforms[_index]));

		return Datum(new TransformObject(w.getWorldTransform(node()) * bones.skeleton->getTransforms(bones.boneTransforms)[_index]));
	}

	case kLodProp:
		if (_type == kModelResource || node().hasLod)
			return makeObject(_type == kModelResource ? kResourceLod : kLod, _item);

		g_lingo->lingoError("%s has no lod", asString().c_str());
		return Datum();

	case kMeshDeformProp:
		if (getResource() && getResource()->hasMeshDeform)
			return makeObject(kMeshDeform, _item);

		g_lingo->lingoError("%s has no meshDeform", asString().c_str());
		return Datum();

	case kCollisionProp:
		if (node().collision.attached)
			return makeObject(kCollision, _item);

		g_lingo->lingoError("%s has no collision", asString().c_str());
		return Datum();

	case kCollisionEnabled:
		return Datum(node().collision.enabled);

	case kCollisionResolve:
		return Datum(node().collision.resolve);

	case kCollisionImmovable:
		return Datum(node().collision.immovable);

	case kCollisionMode:
		return makeSymbol(collisionModeNames[node().collision.mode]);

	case kSubdivisionProp:
		if (getResource() && getResource()->subdivision.attached)
			return makeObject(kSubdivision, _item);

		g_lingo->lingoError("%s has no sds", asString().c_str());
		return Datum();

	case kInkerProp:
	case kToonProp:
		if (getResource() && getResource()->inker.attached && getResource()->inker.isToon == (proto->prop == kToonProp))
			return makeObject(proto->prop == kToonProp ? kToon : kInker, _item);

		g_lingo->lingoError("%s has no %s", asString().c_str(), proto->name);
		return Datum();

	case kNeighbor:
		return getNeighbors(0);

	case kLodAuto:
		return Datum((int)lod().isAuto);

	case kLodBias:
		return makeFloat(lod().bias * 100);

	case kLodLevel:
		return makeFloat(lod().level * 100);

	case kModifier:
		for (auto &it : getModifiers())
			list.u.farr->arr.push_back(makeSymbol(it.c_str()));
		return list;

	case kAutoBlend:
	case kBlendFactor:
	case kBlendTime:
	case kCurrentLoopState:
	case kCurrentTime:
	case kLockTranslation:
	case kPlayList:
	case kPlayRate:
	case kPlaying:
	case kPositionReset:
	case kRootLock:
	case kRotationReset:
	case kScaleReset:
		return getPlayerProp(proto->prop);

	case kTextureType: {
		static const char *const names[] = { "", "importedFromFile", "fromCastMember", "fromImageObject", "renderTexture" };
		W3DTextureSource source = static_cast<const W3DTexture &>(*_item).source;
		return source == kW3DTextureEmpty ? Datum() : makeSymbol(names[source]);
	}

	case kTextureMember: {
		const W3DTexture &texture = static_cast<const W3DTexture &>(*_item);
		return texture.member ? Datum(CastMemberID(texture.member, texture.castLib)) : Datum();	// Also after an image was set
	}

	case kTextureImage:
		if (static_cast<const W3DTexture &>(*_item).source == kW3DTextureRendered)
			return getRenderedImage(static_cast<W3DTexture &>(*_item));

		g_lingo->lingoError("Three parameters expected");
		return Datum();

	case kImageUpdated:
		if (static_cast<const W3DTexture &>(*_item).source == kW3DTextureRendered)
			return Datum((int)static_cast<const W3DTexture &>(*_item).isImageUpdated);

		g_lingo->lingoError("Property not found");
		return Datum();

	case kCompressed:
		return Datum((int)(static_cast<const W3DTexture &>(*_item).source != kW3DTextureEmpty && static_cast<const W3DTexture &>(*_item).compressed));

	case kNearFiltering:
		return Datum((int)(static_cast<const W3DTexture &>(*_item).source != kW3DTextureEmpty && static_cast<const W3DTexture &>(*_item).nearFiltering));

	case kQuality:
		return makeSymbol(static_cast<const W3DTexture &>(*_item).source == kW3DTextureEmpty ? "low" : static_cast<const W3DTexture &>(*_item).quality.c_str());

	case kRenderFormat:
		return makeSymbol(static_cast<const W3DTexture &>(*_item).renderFormat.c_str());

	case kTextureWidth:
	case kTextureHeight: {
		const W3DTexture &texture = static_cast<const W3DTexture &>(*_item);
		if (texture.image)	// Movies ask for it in each frame, don't copy the image for that
			return Datum(MAX((proto->prop == kTextureWidth ? texture.image->w : texture.image->h) >> texture.scaledDown, 1));

		bool hasAlpha;
		int size = 0;
		if (Graphics::Surface *image = texture.decode(hasAlpha)) {
			size = proto->prop == kTextureWidth ? image->w : image->h;
			image->free();
			delete image;
		}

		return Datum(size);
	}

	default:
		break;
	}

	if (_type == kLight) {
		const W3DLight *light = getLight();
		if (!light)
			return Datum();

		switch (proto->prop) {
		case kAttenuation:
			return makeVector(light->attenuation);
		case kColor:
			return makeColor(light->color.x(), light->color.y(), light->color.z());
		case kLightSpecular:
			return Datum((int)light->specular);
		case kSpotAngle:
			return makeFloat(light->spotAngle);
		case kSpotDecay:
			return Datum((int)light->spotDecay);
		default:
			return makeSymbol(lightTypeNames[light->type]);
		}
	}

	const W3DShader &shader = static_cast<const W3DShader &>(*_item);
	const W3DMaterial *material = _world->getMaterial(shader);
	const Math::Vector4d *color = nullptr;

	switch (proto->prop) {
	case kFlat:
		return Datum((int)shader.flat);
	case kRenderStyle:
		return makeSymbol(renderStyleNames[shader.renderStyle]);
	case kTransparent:
		return Datum((int)shader.transparent);
	case kShaderType:
		return makeSymbol(shader.type);
	case kDiffuseLightMap:
	case kReflectionMap:
	case kGlossMap:
	case kSpecularLightMap:
		return getLayerProp(kTextureProp, proto->prop - kDiffuseLightMap + 1);
	case kUseDiffuseWithTexture:
		return Datum((int)shader.useDiffuseWithTexture);
	case kMultiTexturing:
		return Datum((int)shader.multiTexturing);
	case kAlphaSort:
		return Datum(shader.alphaSort);
	case kBlend:
		return makeFloat(material ? material->opacity * 100 : 100);
	case kShininess:
		return makeFloat(material ? material->reflectivity * 100 : 0);
	case kAmbient:
		color = material ? &material->ambient : nullptr;
		break;
	case kDiffuse:
		color = material ? &material->diffuse : nullptr;
		break;
	case kEmissive:
		color = material ? &material->emissive : nullptr;
		break;
	case kSpecular:
		color = material ? &material->specular : nullptr;
		break;
	default:
		break;
	}

	return color ? makeColor(color->x(), color->y(), color->z()) : makeColor(0, 0, 0);
}

static void addProp(Datum &list, const char *name, const Datum &value) {
	list.u.parr->arr.push_back(PCell(makeSymbol(name), value));
}

Datum Shockwave3DObject::getPlayerProp(int prop) {
	const W3DMotionPlayer &player = this->player();
	const W3DPlayedMotion *current = player.playList.empty() ? nullptr : &player.playList[0];

	switch (prop) {
	case kAutoBlend:
		return Datum((int)player.autoBlend);

	case kBlendFactor:
		return makeFloat(player.blendFactor * 100);

	case kBlendTime:
		return Datum((int)(player.blendTime * 1000));

	case kCurrentLoopState:
		return Datum((int)(current && current->loop));

	case kCurrentTime:
		return Datum(current ? (int)(current->time * 1000) : 0);

	case kLockTranslation:
		return makeSymbol(axesNames[player.locked & 7]);

	case kPlayRate:
		return makeFloat(player.playRate);

	case kPlaying:
		return Datum((int)player.playing);

	case kPositionReset:
		return Datum((int)!(player.continued & W3DMotionPlayer::kContinuePosition));

	case kRootLock:
		return Datum((int)player.rootLock);

	case kRotationReset:
		return makeSymbol(axesNames[~(player.continued >> 4) & 7]);

	case kScaleReset:
		return makeSymbol(axesNames[~(player.continued >> 8) & 7]);

	default:
		break;
	}

	Datum list = makeList();
	for (auto &it : player.playList) {
		Datum motion;
		motion.type = PARRAY;
		motion.u.parr = new PArray;

		addProp(motion, "name", Datum(it.name));
		addProp(motion, "loop", Datum((int)it.loop));
		addProp(motion, "startTime", Datum((int)(it.start * 1000)));
		addProp(motion, "endTime", Datum(it.end < 0 ? -1 : (int)(it.end * 1000)));
		addProp(motion, "scale", makeFloat(it.scale));
		list.u.farr->arr.push_back(motion);
	}

	return list;
}

void Shockwave3DObject::setPlayerProp(int prop, const Datum &value) {
	W3DMotionPlayer &player = this->player();
	float number;
	int axes;

	switch (prop) {
	case kAutoBlend:
		player.autoBlend = value.asInt() != 0;
		break;

	case kBlendFactor:
		if (getFloat(value, number))
			player.blendFactor = CLIP(number / 100, 0.0f, 1.0f);
		break;

	case kBlendTime:
		if (getFloat(value, number) && number >= 0)
			player.blendTime = number / 1000;
		break;

	case kCurrentLoopState:
		if (!player.playList.empty())
			player.playList[0].loop = value.asInt() != 0;
		break;

	case kCurrentTime:
		// The model follows when it is drawn
		if (getFloat(value, number) && !player.playList.empty())
			player.playList[0].time = number / 1000;
		break;

	case kPlayRate:
		if (getFloat(value, number))
			player.playRate = number;
		break;

	case kPositionReset:
		player.continued &= ~W3DMotionPlayer::kContinuePosition;
		if (!value.asInt())
			player.continued |= W3DMotionPlayer::kContinuePosition;
		break;

	case kRootLock:
		player.rootLock = value.asInt() != 0;
		break;

	case kLockTranslation:
	case kRotationReset:
	case kScaleReset:
		if (value.type != SYMBOL) {
			g_lingo->lingoError("Symbol expected");
			break;
		}

		// Others are the same as #none
		axes = 7;
		while (axes > 0 && !value.u.s->equalsIgnoreCase(axesNames[axes]))
			axes--;

		if (prop == kLockTranslation)
			player.locked = axes;
		else if (prop == kRotationReset)
			player.continued = (player.continued & ~W3DMotionPlayer::kContinueRotation) | ((~axes & 7) << 4);
		else
			player.continued = (player.continued & ~W3DMotionPlayer::kContinueScale) | ((~axes & 7) << 8);
		break;

	default:
		g_lingo->lingoError("Property cannot be set");
		break;
	}
}

float *Shockwave3DObject::getParticleNumber(int prop, float &scale) const {
	W3DParticles &p = particles();
	scale = 1;

	switch (prop) {
	case kLifetime:
		scale = 1000;
		return &p.lifetime;

	case kDrag:
		return &p.drag;

	case kAngle:
		return &p.angle;

	case kPathStrength:
		return &p.pathStrength;

	case kMinSpeed:
		return &p.minSpeed;

	case kMaxSpeed:
		return &p.maxSpeed;

	case kRangeStart:
	case kRangeEnd:
		if (_type == kSizeRange)
			return prop == kRangeStart ? &p.startSize : &p.endSize;

		if (_type == kBlendRange) {
			scale = 100;
			return &(prop == kRangeStart ? p.startColor : p.endColor).w();
		}

		return nullptr;

	default:
		return nullptr;
	}
}

Datum Shockwave3DObject::getStyleProp(int prop) {
	const W3DShader *shader = _type == kShader ? &static_cast<const W3DShader &>(*_item) : nullptr;
	const W3DModelResource *resource = shader ? nullptr : getResource();
	if (!shader && !resource) {	// The model has lost it
		g_lingo->lingoError("Property not found");
		return Datum();
	}

	if (prop >= kPaintStyle) {
		const W3DPainter &painter = shader ? shader->painter : resource->inker.painter;
		switch (prop) {
		case kPaintStyle:
			return makeSymbol(paintStyleNames[painter.style]);
		case kColorSteps:
			return Datum(painter.colorSteps);
		case kShadowPercentage:
			return Datum(painter.shadowPercentage);
		case kShadowStrength:
			return makeFloat(painter.shadowStrength);
		case kHighlightPercentage:
			return Datum(painter.highlightPercentage);
		case kHighlightStrength:
			return makeFloat(painter.highlightStrength);
		case kBrightness:
			return makeFloat(shader->brightness);
		case kDensity:
			return makeFloat(shader->density);
		default:	// Director only knows its sine
			return makeFloat(Math::rad2deg(asinf(sinf(Math::deg2rad(shader->rotation)))));
		}
	}

	const W3DSubdivision &subdivision = resource->subdivision;
	const W3DInker &inker = resource->inker;
	switch (prop) {
	case kSubdivided:
		return Datum(subdivision.enabled);
	case kDepth:
		return Datum(subdivision.depth);
	case kTension:
		return makeFloat(subdivision.tension);
	case kError:
		return makeFloat(subdivision.error);
	case kSubdivisionMode:
		return makeSymbol(subdivision.isAdaptive ? "adaptive" : "uniform");
	case kLineColor:
		return makeColor(inker.lineColor.x(), inker.lineColor.y(), inker.lineColor.z());
	case kSilhouettes:
		return Datum(inker.silhouettes);
	case kCreases:
		return Datum(inker.creases);
	case kCreaseAngle:
		return makeFloat(inker.creaseAngle);
	case kBoundary:
		return Datum(inker.boundary);
	case kLineOffset:
		return makeFloat(inker.lineOffset);
	default:
		return Datum(inker.useLineOffset);
	}
}

// Values which are out of range are ignored
void Shockwave3DObject::setStyleProp(int prop, const Datum &value) {
	W3DShader *shader = _type == kShader ? &static_cast<W3DShader &>(*_item) : nullptr;
	W3DModelResource *resource = shader ? nullptr : getResource();
	if (!shader && !resource) {	// The model has lost it
		g_lingo->lingoError("Property not found");
		return;
	}

	W3DSubdivision *subdivision = _type == kSubdivision ? &resource->subdivision : nullptr;
	W3DInker *inker = _type == kInker || _type == kToon ? &resource->inker : nullptr;
	W3DPainter *painter = shader ? &shader->painter : inker ? &inker->painter : nullptr;

	switch (prop) {
	case kLineColor:
		getColor(value, inker->lineColor);
		return;

	case kSubdivisionMode:
	case kPaintStyle:
		if (value.type != SYMBOL) {
			g_lingo->lingoError("Wrong type");
			return;
		}

		if (prop == kSubdivisionMode) {
			if (value.u.s->equalsIgnoreCase("adaptive") || value.u.s->equalsIgnoreCase("uniform"))
				subdivision->isAdaptive = value.u.s->equalsIgnoreCase("adaptive");
			return;
		}

		for (int i = 0; paintStyleNames[i]; i++)
			if (value.u.s->equalsIgnoreCase(paintStyleNames[i]))
				painter->style = (W3DPainter::Style)i;

		return;

	default:
		break;
	}

	float number;
	if (!getFloat(value, number))
		return;

	const int integer = value.asInt();
	const bool isPercentage = number >= 0 && number <= 100;
	switch (prop) {
	case kSubdivided:
		subdivision->enabled = integer;
		break;

	case kDepth:
		subdivision->depth = integer;
		break;

	case kTension:
		subdivision->tension = number;
		break;

	case kError:
		subdivision->error = number;
		break;

	case kSilhouettes:
		inker->silhouettes = integer;
		break;

	case kCreases:
		inker->creases = integer;
		break;

	case kBoundary:
		inker->boundary = integer;
		break;

	case kUseLineOffset:
		inker->useLineOffset = integer;
		break;

	case kCreaseAngle:
		if (number >= -1 && number <= 1)
			inker->creaseAngle = number;
		break;

	case kLineOffset:
		if (number >= -100 && number <= 100)
			inker->lineOffset = number;
		break;

	case kColorSteps:
		if (integer >= 2)
			painter->colorSteps = integer < 4 ? 2 : integer < 8 ? 4 : integer < 16 ? 8 : 16;
		break;

	case kShadowPercentage:
		if (isPercentage) {
			painter->shadowPercentage = integer;
			painter->highlightPercentage = MIN(painter->highlightPercentage, 100 - integer);
		}
		break;

	case kHighlightPercentage:
		if (isPercentage) {
			painter->highlightPercentage = integer;
			painter->shadowPercentage = MIN(painter->shadowPercentage, 100 - integer);
		}
		break;

	case kShadowStrength:
		painter->shadowStrength = number;
		break;

	case kHighlightStrength:
		painter->highlightStrength = number;
		break;

	case kBrightness:
		if (isPercentage)
			shader->brightness = number;
		break;

	case kDensity:
		if (isPercentage)
			shader->density = number;
		break;

	default:
		shader->rotation = number;
		break;
	}
}

Datum Shockwave3DObject::getParticleProp(int prop) {
	const W3DParticles &p = particles();
	float scale;
	if (const float *number = getParticleNumber(prop, scale))
		return makeFloat(*number * scale);

	switch (prop) {
	case kGravity:
		return makeVector(p.gravity);

	case kWind:
		return makeVector(p.wind);

	case kUpVector:
		return makeVector(p.upVector);

	case kDirection:
		return makeVector(p.direction);

	case kParticleTexture: {
		int index = p.texture.empty() ? -1 : W3DWorld::find(_world->_textures, p.texture);
		return index >= 0 ? makeObject(kTexture, _world->_textures[index]) : Datum();
	}

	case kTweenMode:
		return makeSymbol(tweenModeNames[p.tweenBySpeed]);

	case kParticleBlend:
		return makeSymbol(blendFunctionNames[p.blendFunction]);

	case kEmitterMode:
		return makeSymbol(emitterModeNames[p.isBurst]);

	case kDistribution:
		return makeSymbol(distributionNames[p.isGaussian]);

	case kPaused:
		return Datum((int)p.paused);

	case kFaceCamera:
		return Datum((int)p.faceCamera);

	case kUseUpVector:
		return Datum((int)p.useUpVector);

	case kLoop:
		return Datum(p.loop);

	case kNumParticles:
		return Datum((int)p.particles.size());

	case kRangeStart:
	case kRangeEnd: {
		const Math::Vector4d &color = prop == kRangeStart ? p.startColor : p.endColor;
		return makeColor(color.x(), color.y(), color.z());
	}

	default: {
		Datum list = makeList();
		for (auto &point : prop == kRegion ? p.region : p.path)
			list.u.farr->arr.push_back(makeVector(point));
		return list;
	}
	}
}

void Shockwave3DObject::setParticleProp(int prop, const Datum &value) {
	W3DParticles &p = particles();
	Math::Vector3d vector;
	float scale, f;
	int symbol;

	if (float *number = getParticleNumber(prop, scale)) {
		if (!getFloat(value, f))
			return;

		const float high = prop == kAngle ? 180 : _type == kBlendRange ? 100 : kMaxSize;
		const bool isValid = f >= 0 && f <= high && (prop != kLifetime || f > 0);
		if (!isValid)
			g_lingo->lingoError("Value out of range");
		f /= scale;

		// A wrong drag is not used, but it can be read
		if (!isValid && prop != kDrag)
			return;

		const bool isChanged = *number != f;
		*number = f;
		if (prop == kLifetime && isChanged)
			p.restart();
		return;
	}

	switch (prop) {
	case kGravity:
		getVector(value, p.gravity);
		break;

	case kWind:
		getVector(value, p.wind);
		break;

	case kUpVector:
		if (getVector(value, vector) && vector.getSquareMagnitude() > 1e-6f)
			p.upVector = vector;
		break;

	case kDirection:
		if (getVector(value, vector))
			p.setDirection(vector);
		break;

	case kParticleTexture: {
		const Shockwave3DObject *texture = toObject(value);
		const bool isNone = value.type == VOID || (value.type == INT && value.asInt() == 0);
		if (!isNone && (!texture || texture->_type != kTexture))
			g_lingo->lingoError("Wrong type");
		else
			p.texture = isNone ? Common::String() : texture->_item->name;
		break;
	}

	case kParticleBlend:
		if ((symbol = getSymbol(value, blendFunctionNames)) >= 0)
			p.blendFunction = symbol;
		break;

	case kTweenMode:
		if ((symbol = getSymbol(value, tweenModeNames)) >= 0)
			p.tweenBySpeed = symbol;
		break;

	case kEmitterMode:
		if ((symbol = getSymbol(value, emitterModeNames)) >= 0 && p.isBurst != (symbol == 1)) {
			p.isBurst = symbol;
			p.restart();
		}
		break;

	case kDistribution:
		if ((symbol = getSymbol(value, distributionNames)) >= 0)
			p.isGaussian = symbol;
		break;

	case kPaused:
		p.paused = value.asInt() != 0;
		break;

	case kFaceCamera:
		p.faceCamera = value.asInt() != 0;
		break;

	case kUseUpVector:
		p.useUpVector = value.asInt() != 0;
		break;

	case kLoop:
		p.loop = value.asInt();
		break;

	case kNumParticles:
		if (!getFloat(value, f))
			break;

		f = floorf(f + 0.5f);
		if (f >= 0 && f <= 100000)
			p.restart((uint)f);
		else
			g_lingo->lingoError("Value out of range");
		break;

	case kRangeStart:
	case kRangeEnd:
		getColor(value, prop == kRangeStart ? p.startColor : p.endColor);
		break;

	default: {
		if (value.type != ARRAY) {
			g_lingo->lingoError("Wrong type");
			break;
		}

		Common::Array<Math::Vector3d> points;
		for (auto &it : value.u.farr->arr) {
			if (!getVector(it, vector))
				return;

			points.push_back(vector);
		}

		if (prop == kPath)
			p.path = points;
		else if (points.size() == 1 || points.size() == 2 || points.size() == 4)
			p.setRegion(points);
		else
			g_lingo->lingoError("Value out of range");
		break;
	}
	}
}

W3DModelResource *Shockwave3DObject::getResource() const {
	return _world->getModelResource(node());
}

W3DMesh *Shockwave3DObject::getDeformedMesh() const {
	W3DModelResource *resource = getResource();
	return resource && _index < resource->meshes.size() ? &resource->meshes[_index] : nullptr;
}

Shockwave3DObject::MeshLists Shockwave3DObject::getMeshLists() const {
	if (_type >= kMeshDeform) {
		W3DMesh *mesh = getDeformedMesh();
		if (!mesh)
			return { nullptr, nullptr, nullptr, nullptr };

		W3DMotionPlayer &bones = node().bonesPlayer;
		W3DMesh &shown = bones.attached && !mesh->weights.empty() ? bones.getPosedMesh(_index, *mesh) : *mesh;
		return { &shown.positions, &shown.normals, &mesh->colors, &mesh->texCoords };
	}

	W3DMeshSource &source = meshSource();

	return { &source.positions, &source.normals, &source.colors, &source.texCoords };
}

// The faces on the other side of the edge opposite to a corner, as lists with
// the number of the mesh, the face, its corner, and if both have the same side in front
Datum Shockwave3DObject::getNeighbors(uint corner) const {
	Datum list = makeList();
	const W3DModelResource *resource = getResource();
	const W3DMesh *mesh = getDeformedMesh();
	if (resource && resource->type == kW3DResourceFile)	// Director has none for them
		return Datum();

	if (!mesh || _face >= mesh->faces.size() || corner > 2) {
		g_lingo->lingoError("Value out of range");
		return Datum();
	}

	const uint32 *vertices = mesh->faces[_face].vertices;
	const Math::Vector3d &from = mesh->positions[vertices[(corner + 1) % 3]], &to = mesh->positions[vertices[(corner + 2) % 3]];
	for (uint i = 0; i < resource->meshes.size(); i++) {
		const W3DMesh &other = resource->meshes[i];
		for (uint j = 0; j < other.faces.size(); j++) {
			for (uint k = 0; k < 3 && !(i == _index && j == _face); k++) {
				const Math::Vector3d &otherFrom = other.positions[other.faces[j].vertices[(k + 1) % 3]];
				const Math::Vector3d &otherTo = other.positions[other.faces[j].vertices[(k + 2) % 3]];
				const bool isSameSide = otherFrom == to && otherTo == from;
				if (!isSameSide && !(otherFrom == from && otherTo == to))
					continue;

				Datum neighbor = makeList();
				for (int value : { (int)i + 1, (int)j + 1, (int)k + 1, (int)isSameSide })
					neighbor.u.farr->arr.push_back(Datum(value));
				list.u.farr->arr.push_back(neighbor);
			}
		}
	}

	return list;
}

uint Shockwave3DObject::getMeshCount(int prop) const {
	if (_type == kMeshDeform) {
		const W3DModelResource *resource = getResource();
		if (!resource || prop == kDeformedMesh)
			return resource ? resource->meshes.size() : 0;

		uint count = 0;
		for (auto &it : resource->meshes)
			count += it.faces.size();
		return count;
	}

	const MeshLists lists = getMeshLists();
	if (!lists.positions)
		return 0;

	const uint layer = _type == kDeformLayer ? _layer : _type == kMeshLayer ? _index : 0;
	switch (prop) {
	case kVertexList:
		return lists.positions->size();
	case kNormalList:
		return lists.normals->size();
	case kColorList:
		return lists.colors->size();
	case kTexCoordList:
		return layer < lists.texCoords->size() ? (*lists.texCoords)[layer].size() : 0;
	case kFace:
		return _type == kDeformMesh ? getDeformedMesh()->faces.size() : meshSource().faces.size();
	default:
		return lists.texCoords->size();
	}
}

Datum Shockwave3DObject::getMeshElement(int prop, uint index) const {
	const bool isDeform = _type >= kMeshDeform;
	const bool exists = index < getMeshCount(prop);
	const bool isPart = prop >= kFace && prop <= kDeformedMesh;

	// In a deformed mesh Director has zeros after the end, and empty layers
	if (!exists && (!isDeform || prop == kDeformedMesh)) {
		g_lingo->lingoError("Value out of range");
		return Datum();
	}

	if (isPart) {
		Type type = prop == kDeformedMesh ? kDeformMesh : prop == kFace ? (isDeform ? kDeformFace : kMeshFace) :
			isDeform ? kDeformLayer : _type == kMeshFace ? kMeshFaceLayer : kMeshLayer;
		Shockwave3DObject *part = new Shockwave3DObject(_world, type, _item);
		part->_index = type == kDeformFace || type == kDeformLayer || type == kMeshFaceLayer ? _index : index;

		if (type == kDeformFace)
			part->_face = index;
		else if (type == kDeformLayer || type == kMeshFaceLayer)
			part->_layer = index;

		return Datum(part);
	}

	const MeshLists lists = getMeshLists();
	const uint layer = _type == kDeformLayer ? _layer : _type == kMeshLayer ? _index : 0;
	if (prop == kVertexList || prop == kNormalList)
		return Datum(new VectorObject(exists ? (*(prop == kVertexList ? lists.positions : lists.normals))[index] : Math::Vector3d()));

	if (prop == kColorList) {
		const Math::Vector3d color = exists ? (*lists.colors)[index] : Math::Vector3d();
		return makeColor(color.x(), color.y(), color.z());
	}

	const Math::Vector2d coords = exists ? (*lists.texCoords)[layer][index] : Math::Vector2d();
	Datum list = makeList();
	list.u.farr->arr.push_back(makeFloat(coords.getX()));
	list.u.farr->arr.push_back(makeFloat(coords.getY()));

	return list;
}

void Shockwave3DObject::setMeshElement(int prop, uint index, const Datum &value) {
	if (index >= getMeshCount(prop))	// Director ignores it
		return;

	const MeshLists lists = getMeshLists();
	const uint layer = _type == kDeformLayer ? _layer : _type == kMeshLayer ? _index : 0;
	Math::Vector4d color;
	switch (prop) {
	case kVertexList:
		if (getVector(value, (*lists.positions)[index]) && _type >= kDeformMesh && lists.positions == &getDeformedMesh()->positions)
			getResource()->hasNewBounds = true;
		break;

	case kNormalList:
		getVector(value, (*lists.normals)[index]);
		break;

	case kColorList:
		if (getColor(value, color))
			(*lists.colors)[index] = Math::Vector3d(color.x(), color.y(), color.z());
		break;

	default: {
		float x, y;
		if (value.type != ARRAY || value.u.farr->arr.size() != 2)
			g_lingo->lingoError("Wrong type");
		else if (getFloat(value.u.farr->arr[0], x) && getFloat(value.u.farr->arr[1], y))
			(*lists.texCoords)[layer][index] = Math::Vector2d(x, y);
		break;
	}
	}
}

bool Shockwave3DObject::getFaceVertices(Datum &list) const {
	if (_type != kDeformFace)
		return false;
	list = makeList();
	const W3DMesh *mesh = getDeformedMesh();
	for (int i = 0; i < 3; i++)
		list.u.farr->arr.push_back(Datum(mesh && _face < mesh->faces.size() ? (int)mesh->faces[_face].vertices[i] + 1 : 0));
	return true;
}

Datum Shockwave3DObject::getMeshProp(int prop) {
	Datum list = makeList();
	if (_type >= kMeshDeform && (prop == kFace || prop == kMeshTextureLayer))
		return _type == kMeshDeform ? Datum() : getMeshElement(prop, 0);
	if (prop == kDeformedMesh)	// The first one, without an index
		return getMeshElement(prop, 0);

	if (prop < kFaceVertices) {
		if (prop == kTexCoordList && _type < kMeshDeform && !getMeshCount(prop)) {
			g_lingo->lingoError("Index out of range");
			return Datum();
		}

		const uint count = getMeshCount(prop);
		for (uint i = 0; i < count; i++)
			list.u.farr->arr.push_back(getMeshElement(prop, i));
		return list;
	}

	const W3DMeshSource::Face &face = meshSource().faces[_index];
	if (prop == kFaceShader) {
		int shader = W3DWorld::find(_world->_shaders, face.shader);
		return shader >= 0 ? makeObject(kShader, _world->_shaders[shader]) : Datum();
	}

	if (prop == kFaceTexCoords && _layer >= face.texCoords.size()) {
		g_lingo->lingoError("Index out of range");
		return Datum();
	}

	const W3DFace &corners = prop == kFaceVertices ? face.positions : prop == kFaceNormals ? face.normals : prop == kFaceColors ? face.colors : face.texCoords[_layer];
	for (int i = 0; i < 3; i++)
		list.u.farr->arr.push_back(Datum((int)corners.vertices[i] + 1));

	return list;
}

void Shockwave3DObject::setMeshProp(int prop, const Datum &value) {
	if (prop == kNeighbor || (_type >= kMeshDeform && prop > kTexCoordList)) {
		g_lingo->lingoError("Property not found");
		return;
	}

	if (prop == kFaceShader) {
		const Shockwave3DObject *shader = toObject(value);
		if (shader && shader->_type == kShader)
			meshSource().faces[_index].shader = shader->_item->name;
		else
			g_lingo->lingoError("Invalid parameter");

		return;
	}

	if (value.type != ARRAY || (prop >= kFaceVertices && value.u.farr->arr.size() != 3) || (prop >= kFace && prop <= kDeformedMesh)) {
		g_lingo->lingoError("Wrong type");
		return;
	}

	if (prop < kFaceVertices) {
		for (uint i = 0; i < value.u.farr->arr.size(); i++)
			setMeshElement(prop, i, value.u.farr->arr[i]);
		return;
	}

	W3DMeshSource &source = meshSource();
	W3DMeshSource::Face &face = source.faces[_index];
	if (prop == kFaceTexCoords && _layer >= face.texCoords.size())
		return;

	W3DFace &corners = prop == kFaceVertices ? face.positions : prop == kFaceNormals ? face.normals : prop == kFaceColors ? face.colors : face.texCoords[_layer];
	const uint count = prop == kFaceVertices ? source.positions.size() : prop == kFaceNormals ? source.normals.size() :
		prop == kFaceColors ? source.colors.size() : source.texCoords[_layer].size();
	for (int i = 0; i < 3; i++) {
		const int index = value.u.farr->arr[i].asInt() - 1;
		if (index >= 0 && index < (int)count)	// Director ignores the others
			corners.vertices[i] = index;
	}
}

bool Shockwave3DObject::getListElement(const Common::String &propName, const Datum &index, Datum &result) {
	const PropProto *proto = findProp(propName);
	if (proto && proto->prop == kUserData) {
		result = node().userData.getList();	// Director ignores the index
		return true;
	}

	if (proto && proto->prop == kNeighbor) {
		result = getNeighbors(toIndex(index));
		return true;
	}

	if (proto && (proto->prop == kOverlayProp || proto->prop == kBackdropProp)) {
		Shockwave3DObject *overlay = new Shockwave3DObject(_world, proto->prop == kOverlayProp ? kOverlay : kBackdrop, _item);
		overlay->_index = toIndex(index);
		result = Datum(overlay);
		if (!overlay->getOverlay()) {
			g_lingo->lingoError("Access not supported");
			result = Datum();
		}

		return true;
	}

	if (!proto || proto->prop < kVertexList || proto->prop > kDeformedMesh)
		return false;

	result = getMeshElement(proto->prop, toIndex(index));

	return true;
}

bool Shockwave3DObject::getListCount(const Common::String &propName, int &count) const {
	const PropProto *proto = findProp(propName);
	if (proto && proto->prop == kUserData) {
		count = node().userData.getList().u.parr->arr.size();
		return true;
	}

	if (proto && (proto->prop == kOverlayProp || proto->prop == kBackdropProp)) {
		count = (proto->prop == kOverlayProp ? node().overlays : node().backdrops).size();
		return true;
	}

	if (!proto || proto->prop < kVertexList || proto->prop > kDeformedMesh)
		return false;

	count = getMeshCount(proto->prop);

	return true;
}

W3DOverlay *Shockwave3DObject::getOverlay() const {
	Common::Array<W3DOverlay> &list = _type == kOverlay ? node().overlays : node().backdrops;
	return _index < list.size() ? &list[_index] : nullptr;
}

void Shockwave3DObject::insertOverlay(bool isBackdrop, int index, const Datum *args) {
	const Shockwave3DObject *texture = toObject(args[0]);
	W3DOverlay overlay;
	if (!texture || texture->_type != kTexture) {
		g_lingo->lingoError("Wrong type");
		return;
	}

	overlay.texture = texture->_item->name;
	if (!getPoint(args[1], overlay.pos) || !getFloat(args[2], overlay.rotation))
		return;

	Common::Array<W3DOverlay> &list = isBackdrop ? node().backdrops : node().overlays;
	if (index == 0 && !list.empty())
		return;		// Ignored by Director
	list.insert_at(index > 0 ? MIN<uint>(index - 1, list.size()) : list.size(), overlay);
}

void Shockwave3DObject::removeOverlay(bool isBackdrop, uint index) {
	Common::Array<W3DOverlay> &list = isBackdrop ? node().backdrops : node().overlays;
	if (index >= 1 && index <= list.size())
		list.remove_at(index - 1);
}

bool Shockwave3DObject::scaleDownTexture() {
	if (_type != kTexture)
		return false;
	static_cast<W3DTexture &>(*_item).scaleDown();
	return true;
}

bool Shockwave3DObject::buildMesh() {
	if (_type != kModelResource || static_cast<W3DModelResource &>(*_item).type != kW3DResourceMesh)
		return false;
	W3DModelResource &resource = static_cast<W3DModelResource &>(*_item);
	resource.build();
	_world->updateModels(resource);
	return true;
}

bool Shockwave3DObject::registerScript(const Common::Array<Datum> &args) {
	return W3DEvents::add(*_world, _item, args);
}

bool Shockwave3DObject::addMeshLayer() {
	W3DMesh *mesh = _type >= kDeformMesh ? getDeformedMesh() : nullptr;
	if (!mesh)
		return false;
	mesh->texCoords.push_back(Common::Array<Math::Vector2d>());
	mesh->texCoords.back().resize(mesh->positions.size());
	return true;
}

bool Shockwave3DObject::generateNormals(bool isSmooth) {
	if (_type != kModelResource || static_cast<W3DModelResource &>(*_item).type != kW3DResourceMesh)
		return false;
	meshSource().generateNormals(isSmooth);
	return true;
}

Datum Shockwave3DObject::getPropRef(const Common::String &propName) {
	if (_type == kModel && propName.equalsIgnoreCase("shaderList")) {
		// model.shaderList.blend is the one of the first shader, setting it changes all of them.
		// shortcut: its ilk is #shader instead of #model
		for (auto &it : node().shaders) {
			const int index = W3DWorld::find(_world->_shaders, it);
			if (index >= 0) {
				Shockwave3DObject *shaders = new Shockwave3DObject(_world, kShader, _world->_shaders[index]);
				shaders->_allShadersOf = sharedNode();
				return Datum(shaders);
			}
		}
	}

	Datum d = getProp(propName);
	if (const PropProto *proto = findProp(propName))
		if (proto->types & (TYPE(kParticle) | TYPE(kEmitter)))
			if (VectorObject *vector = LingoValues::toVector(d))
				vector->setOwner(Datum(this), propName);

	// Director does not do it for the other colors
	if ((_type == kLight || _type == kColorRange) && LingoValues::toColor(d))
		LingoValues::toColor(d)->setOwner(Datum(this), propName);

	return d;
}

// All the layers are there once Lingo uses them, so that it can keep
// references to them. The ones without a texture are not drawn.
W3DTextureLayer &Shockwave3DObject::getLayer(uint index) const {
	Common::Array<W3DTextureLayer> &layers = static_cast<W3DShader &>(*_item).layers;
	if (layers.size() != kTextureLayers) {
		Common::Array<W3DTextureLayer> all(kTextureLayers);
		for (uint i = 0; i < kTextureLayers; i++)
			all[i].index = i;
		for (auto &it : layers)
			if (it.index < kTextureLayers)
				all[it.index] = it;

		layers = all;
	}

	return layers[index];
}

Datum Shockwave3DObject::getLayerProp(int prop, uint index) {
	W3DTextureLayer &layer = getLayer(index);
	switch (prop) {
	case kTextureProp: {
		int texture = layer.texture.empty() ? -1 : W3DWorld::find(_world->_textures, layer.texture);
		return texture >= 0 ? makeObject(kTexture, _world->_textures[texture]) : Datum();
	}
	case kTextureMode:
		return makeSymbol(textureModeNames[MIN<uint>(layer.mode, ARRAYSIZE(textureModeNames) - 2)]);
	case kTextureRepeat:
		return Datum((int)(layer.repeatU && layer.repeatV));
	case kTextureRepeatU:
		return Datum((int)layer.repeatU);
	case kTextureRepeatV:
		return Datum((int)layer.repeatV);
	case kTextureCoordGenMode:
		return makeSymbol(layer.isNormalMapped ? "normal" : "reflection");
	case kTextureTransform:
		return Datum(new TransformObject(&layer.textureTransform, Datum(this)));
	case kWrapTransform:
		return Datum(new TransformObject(&layer.wrapTransform, Datum(this)));
	case kBlendFunction:
		return makeSymbol(blendFunctionNames[MIN<uint>(layer.blendFunction, ARRAYSIZE(blendFunctionNames) - 2)]);
	case kBlendSource:
		return makeSymbol(blendSourceNames[layer.blendSource != 0]);
	default:
		return makeFloat(layer.blendConstant * 100);
	}
}

// VOID and 0 give no object. False for wrong values: other numbers and
// objects are errors, texts and lists are ignored
bool Shockwave3DObject::getReference(const Datum &value, uint64 types, const Shockwave3DObject *&obj) {
	obj = toObject(value);
	if (obj && (((uint64)1 << obj->_type) & types))
		return true;

	obj = nullptr;
	if (value.type == VOID || ((value.type == INT || value.type == FLOAT) && value.asInt() == 0))
		return true;
	if (value.type == INT || value.type == FLOAT || value.type == OBJECT)
		g_lingo->lingoError("Wrong type");
	return false;
}

void Shockwave3DObject::setLayerProp(int prop, uint index, const Datum &value) {
	if (index >= kTextureLayers) {
		g_lingo->lingoError("Value out of range");
		return;
	}

	W3DTextureLayer &layer = getLayer(index);
	int symbol;
	float number;

	switch (prop) {
	case kTextureProp: {
		const Shockwave3DObject *texture;
		if (getReference(value, TYPE(kTexture), texture))
			layer.texture = texture ? texture->_item->name : Common::String();
		break;
	}

	case kTextureMode:
		if ((symbol = getSymbol(value, textureModeNames)) >= 0)
			layer.mode = symbol;
		break;

	case kTextureRepeat:
	case kTextureRepeatU:
	case kTextureRepeatV:
		if (value.type == ARRAY || (prop != kTextureRepeat && !value.isNumeric() && !value.isVoid())) {
			g_lingo->lingoError("Wrong type");
			break;
		}

		if (prop != kTextureRepeatV)
			layer.repeatU = value.asInt() != 0;
		if (prop != kTextureRepeatU)
			layer.repeatV = value.asInt() != 0;
		break;

	case kTextureCoordGenMode:
		if (value.type == SYMBOL && (value.u.s->equalsIgnoreCase("normal") || value.u.s->equalsIgnoreCase("reflection")))
			layer.isNormalMapped = value.u.s->equalsIgnoreCase("normal");
		else
			g_lingo->lingoError(value.type == SYMBOL ? "Wrong type" : "Symbol expected");
		break;

	case kTextureTransform:
	case kWrapTransform:
		if (const TransformObject *transform = LingoValues::toTransform(value))
			(prop == kTextureTransform ? layer.textureTransform : layer.wrapTransform) = transform->matrix();
		else
			g_lingo->lingoError("Invalid parameter");
		break;

	case kBlendFunction:
		if ((symbol = getSymbol(value, blendFunctionNames)) >= 0)
			layer.blendFunction = symbol;
		break;

	case kBlendSource:
		if ((symbol = getSymbol(value, blendSourceNames)) >= 0)
			layer.blendSource = symbol;
		break;

	default:
		if (getFloat(value, number))
			layer.blendConstant = CLIP<float>(number, 0, 100) / 100;
		break;
	}
}

// These use a certain layer, and set how it is drawn
void Shockwave3DObject::setTextureMap(int prop, const Datum &value) {
	const uint index = prop - kDiffuseLightMap + 1;
	setLayerProp(kTextureProp, index, value);
	if (!toObject(value))
		return;

	W3DTextureLayer &layer = getLayer(index);
	switch (prop) {
	case kDiffuseLightMap:
		layer.mode = kW3DModeDiffuseLight;
		layer.blendFunction = kW3DLayerMultiply;
		getLayer(0).blendFunction = kW3DLayerReplace;
		break;

	case kReflectionMap:
		layer.mode = kW3DModeReflection;
		layer.blendFunction = kW3DLayerBlend;
		layer.blendSource = kW3DBlendConstant;
		layer.blendConstant = 0.5f;
		break;

	case kGlossMap:
		layer.mode = kW3DModeNone;
		layer.blendFunction = kW3DLayerMultiply;
		break;

	case kSpecularLightMap:
		layer.mode = kW3DModeSpecularLight;
		layer.blendFunction = kW3DLayerAdd;
		getLayer(0).blendFunction = kW3DLayerReplace;
		break;
	}
}

Common::Array<Datum> Shockwave3DObject::getAllShaders() const {
	Common::Array<Datum> shaders;
	for (auto &it : _allShadersOf->shaders) {
		const int index = W3DWorld::find(_world->_shaders, it);
		if (index >= 0)
			shaders.push_back(makeObject(kShader, _world->_shaders[index]));
	}
	return shaders;
}

void Shockwave3DObject::setPropElement(const Common::String &propName, const Datum &index, const Datum &value) {
	if (_allShadersOf) {
		for (auto &it : getAllShaders())
			static_cast<Shockwave3DObject *>(it.u.obj)->setPropElement(propName, index, value);
		return;
	}

	const PropProto *proto = findProp(propName);
	int i = toIndex(index);
	if (proto && proto->isLayer) {
		setLayerProp(proto->prop, i, value);
	} else if (proto && proto->prop >= kVertexList && proto->prop <= kTexCoordList) {
		setMeshElement(proto->prop, i, value);
	} else if (proto && proto->prop == kShaderList) {
		const Shockwave3DObject *shader = toObject(value);
		if (!shader || shader->_type != kShader)
			g_lingo->lingoError("Wrong type");
		else if (i >= 0 && i < (int)node().shaders.size())	// Otherwise it is ignored
			node().shaders[i] = shader->_item->name;
	} else if (proto && (proto->types & (TYPE(kParticle) | TYPE(kEmitter)))) {
		Datum list = getPropRef(propName);
		float number;
		if (VectorObject *vector = LingoValues::toVector(list)) {
			if (i >= 0 && i < 3 && getFloat(value, number))
				vector->set(i, number);
		} else if (list.type == ARRAY && i >= 0 && i < (int)list.u.farr->arr.size()) {
			list.u.farr->arr[i] = value;
			setProp(propName, list);
		} else {
			g_lingo->lingoError("Value out of range");
		}
	} else {
		g_lingo->lingoError("%s: '%s' is not a list which can be changed", asString().c_str(), propName.c_str());
	}
}

bool Shockwave3DObject::renderToTexture(Shockwave3DXtraCastMember &member, const W3DView &view, const Datum &texture) {
	Shockwave3DObject *obj = texture.type == OBJECT ? dynamic_cast<Shockwave3DObject *>(texture.u.obj) : nullptr;
	if (!obj || obj->_type != kTexture || static_cast<W3DTexture &>(*obj->_item).source != kW3DTextureRendered)
		return false;

	W3DTexture &result = static_cast<W3DTexture &>(*obj->_item);
	const Datum oldImage = result.isImageUpdated ? Datum() : getRenderedImage(result);
	member.renderToTexture(view, result);
	if (!oldImage.isVoid())
		result.lingoImage = Common::SharedPtr<Datum>(new Datum(oldImage));
	return true;
}

// A cast member without an image is only a warning
static Graphics::Surface *getMemberImage(const Datum &member) {
	CastMember *castMember = member.isCastRef() ? g_director->getCurrentMovie()->getCastMember(*member.u.cast) : nullptr;
	if (!castMember) {
		g_lingo->lingoError("Value out of range");
		return nullptr;
	}

	Graphics::Surface *image = castMember->getRGBImage();
	if (!image) {
		// shortcut: only bitmaps and texts, the other types need their "image" property first
		warning("Shockwave3DObject: Textures from member type %s are not supported", castType2str(castMember->_type));
	} else if (castMember->_type == kCastBitmap && !(static_cast<BitmapCastMember *>(castMember)->_bitsPerPixel == 32 &&
			(static_cast<BitmapCastMember *>(castMember)->_updateFlags & BitmapCastMember::kFlagFollowAlpha))) {
		// The unused bits of a bitmap are not its transparency
		for (int y = 0; y < image->h; y++)
			for (int x = 0; x < image->w; x++)
				image->setPixel(x, y, image->getPixel(x, y) | image->format.ARGBToColor(255, 0, 0, 0));
	}

	return image;
}

// Makes an image a texture, which has sizes of a power of two before D11.5
static Graphics::Surface *makeTextureImage(Graphics::Surface *image) {
	if (!image || g_director->getVersion() >= 1150)
		return image;

	int size[2] = { image->w, image->h };
	for (auto &it : size) {
		// The nearest one, or the lower one in the middle
		int power = 1;
		while (power * 2 <= it && power < 2048)
			power *= 2;
		if (it - power > power * 2 - it && power < 2048)
			power *= 2;
		it = power;
	}

	if (size[0] != image->w || size[1] != image->h) {
		Graphics::Surface *scaled = image->scale(size[0], size[1], true);
		image->free();
		delete image;
		image = scaled;
	}

	return image;
}

static void setTextureMember(W3DTexture &texture, const Datum &member) {
	texture.setImage(kW3DTextureFromCastMember, makeTextureImage(getMemberImage(member)));
	if (member.isCastRef()) {
		texture.member = member.u.cast->member;
		texture.castLib = member.u.cast->castLib;
	}
}

void Shockwave3DObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (_allShadersOf) {
		for (auto &it : getAllShaders())
			it.u.obj->setProp(propName, value, force);
		return;
	}

	if (_type == kModelResource) {
		W3DModelResource &resource = static_cast<W3DModelResource &>(*_item);
		const int side = findBoxSide(*_item, propName);
		const ResourceProp *prop = findResourceProp(propName);
		bool isShape = side >= 0 || prop;

		if (side >= 0) {
			resource.boxSide[side] = value.asInt() != 0;
		} else if (prop) {
			float f;
			if (!getFloat(value, f))
				return;

			if (prop->format == ResourceProp::kInt)
				f = MIN<float>(floorf(f + 0.5f), prop->high);
			else if (prop->format == ResourceProp::kBool)
				f = f != 0;
			if (toExtruder(resource))
				f = MAX(f, prop->low);
			if (!(f >= prop->low && f <= prop->high)) {
				g_lingo->lingoError("Value out of range");
				return;
			}

			resource.*prop->value = f;
			if (prop->value == &W3DModelResource::resolution)
				resource.numRings = ((uint)f + 3) * 2 / 3;
		} else if (toExtruder(resource) && propName.equalsIgnoreCase("bevelType")) {
			const int type = getSymbol(value, bevelTypeNames);
			if (type < 0)
				return;

			resource.bevelType = (W3DBevelType)type;
			isShape = true;
		} else if (toExtruder(resource) && propName.equalsIgnoreCase("displayFace")) {
			if (value.type != ARRAY)
				return;

			resource.faces = 0;
			for (auto &face : value.u.farr->arr)
				for (int i = 0; displayFaceNames[i]; i++)
					if (face.type == SYMBOL && face.u.s->equalsIgnoreCase(displayFaceNames[i]))
						resource.faces |= 1 << i;

			isShape = true;
		}

		if (isShape) {
			resource.build();
			_world->updateModels(resource);
			return;
		}
	}

	const PropProto *proto = findProp(propName);
	if (!proto)
		return;

	if (isPlayer()) {
		setPlayerProp(proto->prop, value);
		return;
	}

	if (proto->prop >= kVertexList && proto->prop <= kNeighbor) {
		setMeshProp(proto->prop, value);
		return;
	}

	if ((proto->types & (TYPE(kParticle) | TYPE(kEmitter) | RANGES)) && proto->prop != kName && proto->prop != kResourceType) {
		setParticleProp(proto->prop, value);
		return;
	}

	if (proto->prop >= kSubdivided && proto->prop <= kHatchRotation) {
		setStyleProp(proto->prop, value);
		return;
	}

	if (proto->isLayer) {
		const bool isAll = !propName.equalsIgnoreCase(proto->name);
		for (uint i = 0; i < (isAll ? kTextureLayers : 1) && !g_lingo->_abort; i++)
			setLayerProp(proto->prop, i, value);
		return;
	}

	int symbol;
	float number;
	Math::Vector3d vector;

	switch (proto->prop) {
	// Nodes
	case kParent: {
		const Shockwave3DObject *parent;
		if (!getReference(value, NODES, parent))
			return;

		if (parent && _world->isAncestor(node(), parent->node())) {
			g_lingo->lingoError("%s cannot be its own parent", asString().c_str());
			return;
		}

		_world->setParent(node(), parent ? parent->node().name : Common::String());
		return;
	}

	case kTransform:
		if (const TransformObject *transform = LingoValues::toTransform(value))
			node().transform = transform->matrix();
		else
			g_lingo->lingoError("Invalid parameter");

		return;

	case kWorldPosition:
		if (getVector(value, vector)) {
			if (const W3DNode *parent = _world->getParent(node())) {
				Math::Matrix4 matrix = _world->getWorldTransform(*parent);
				matrix.inverse();
				matrix.transform(&vector, true);
			}

			node().transform.setPosition(vector);
		}

		return;

	case kPointAtOrientation: {
		Math::Vector3d front, up;
		if (value.type != ARRAY || value.u.farr->arr.size() != 2) {
			g_lingo->lingoError("Wrong type");
		} else if (getVector(value.u.farr->arr[0], front) && getVector(value.u.farr->arr[1], up)) {
			node().pointAtFront = front;
			node().pointAtUp = up;
		}

		return;
	}

	case kRootNode: {
		const Shockwave3DObject *root;
		if (!getReference(value, NODES, root))
			return;

		node().isWorldRoot = false;
		node().rootNode.reset();
		for (auto &it : _world->_nodes)
			if (root && it.get() == &root->node())
				node().rootNode = it;

		return;
	}

	case kUserData:
		g_lingo->lingoError("Access not supported");	// Only its elements
		return;

	// Models
	case kDebug:
		node().debug = value.asInt() != 0;
		return;

	case kResource: {
		const Shockwave3DObject *resource;
		if (!getReference(value, TYPE(kModelResource), resource))
			return;

		const Common::String name = resource ? resource->_item->name : Common::String();
		if (name.equalsIgnoreCase(node().resource))
			return;

		node().removeModifiers();
		_world->setResource(node(), name);
		return;
	}

	case kShaderProp:
		setPropElement("shaderList", Datum(1), value);
		return;

	case kShaderList: {
		bool isList = value.type == ARRAY;
		uint count = node().shaders.size();
		if (isList)
			count = MIN<uint>(count, value.u.farr->arr.size());
		for (uint i = 0; i < count; i++)
			setPropElement(propName, Datum((int)i + 1), isList ? value.u.farr->arr[i] : value);
		return;
	}

	case kVisibility:
		if ((symbol = getSymbol(value, visibilityNames)) >= 0)
			node().visibility = symbol;
		return;

	case kCollisionEnabled:
		node().collision.enabled = value.asInt();
		return;

	case kCollisionResolve:
		node().collision.resolve = value.asInt();
		return;

	case kCollisionImmovable:
		node().collision.immovable = value.asInt();
		return;

	case kCollisionMode:
		if (value.type != SYMBOL) {
			g_lingo->lingoError("Wrong type");
			return;
		}

		// Others are ignored
		for (int i = 0; collisionModeNames[i]; i++)
			if (value.u.s->equalsIgnoreCase(collisionModeNames[i]))
				node().collision.mode = (W3DCollision::Mode)i;

		return;

	case kLodAuto:
		lod().isAuto = value.asInt() != 0;
		return;

	case kLodBias:
	case kLodLevel:
		if (!getFloat(value, number))
			return;

		if (!(number >= 0) || (proto->prop == kLodLevel && number > 100))
			g_lingo->lingoError("Value out of range");
		else
			(proto->prop == kLodBias ? lod().bias : lod().level) = number / 100;

		return;

	case kBoneTransform:
		if (const TransformObject *transform = LingoValues::toTransform(value))
			node().bonesPlayer.setBoneTransform(_index, transform->matrix());
		else
			g_lingo->lingoError("Invalid parameter");

		return;

	// Cameras
	case kFieldOfView:
		getFloat(value, node().fieldOfView);
		return;

	case kHither:
		getFloat(value, node().hither);
		return;

	case kOrthoHeight:
		getFloat(value, node().orthoHeight);
		return;

	case kProjection:
		if (value.type == SYMBOL)	// Any other name, too
			node().orthographic = !value.u.s->equalsIgnoreCase(projectionNames[0]);
		else
			g_lingo->lingoError("Symbol expected");

		return;

	case kRect:
		if (value.type == RECT) {
			const Common::Array<Datum> &sides = value.u.farr->arr;
			int left = CLIP(sides[0].asInt(), -0x4000, 0x4000), top = CLIP(sides[1].asInt(), -0x4000, 0x4000);
			int right = CLIP(sides[2].asInt(), left, 0x4000), bottom = CLIP(sides[3].asInt(), top, 0x4000);
			node().rect = Common::Rect(left, top, right, bottom);
		}

		return;

	case kYon:
		getFloat(value, node().yon);
		return;

	case kClearAtRender:
		node().clearAtRender = value.asInt() != 0;
		return;

	case kClearValue:
		getColor(value, node().clearColor);
		return;

	case kFogEnabled:
		node().fogEnabled = value.asInt() != 0;
		return;

	case kFogColor:
		getColor(value, node().fogColor);
		return;

	case kFogMode:
		if ((symbol = getSymbol(value, fogModeNames)) >= 0)
			node().fogMode = (W3DFogMode)symbol;
		return;

	case kFogNear:
		getFloat(value, node().fogNear);
		return;

	case kFogFar:
		getFloat(value, node().fogFar);
		return;

	case kOverlaySource:
	case kOverlayPos:
	case kOverlayRegPoint:
	case kOverlayRotation:
	case kOverlayScale:
	case kOverlayBlend: {
		W3DOverlay *overlay = getOverlay();
		if (!overlay)
			return;

		if (proto->prop == kOverlaySource) {
			const Shockwave3DObject *texture = toObject(value);
			if (texture && texture->_type == kTexture)
				overlay->texture = texture->_item->name;
			else
				g_lingo->lingoError("Wrong type");
		} else if (proto->prop == kOverlayPos) {
			getPoint(value, overlay->pos);
		} else if (proto->prop == kOverlayRegPoint) {
			getPoint(value, overlay->regPoint);
		} else {
			getFloat(value, proto->prop == kOverlayRotation ? overlay->rotation : proto->prop == kOverlayScale ? overlay->scale : overlay->blend);
		}

		return;
	}

	// Textures
	case kCompressed:
		static_cast<W3DTexture &>(*_item).compressed = value.asInt() != 0;
		return;

	case kNearFiltering:
		static_cast<W3DTexture &>(*_item).nearFiltering = value.asInt() != 0;
		return;

	case kImageUpdated:
		if (static_cast<const W3DTexture &>(*_item).source == kW3DTextureRendered)
			static_cast<W3DTexture &>(*_item).isImageUpdated = value.asInt() != 0;
		else
			g_lingo->lingoError("Property not found");

		return;

	case kQuality:
	case kRenderFormat:
		if (value.type != SYMBOL)
			g_lingo->lingoError("Symbol expected");
		else if (proto->prop == kQuality)
			static_cast<W3DTexture &>(*_item).quality = *value.u.s;
		else
			static_cast<W3DTexture &>(*_item).setRenderFormat(*value.u.s);

		return;

	case kTextureMember:
		if (value.isVoid())
			g_lingo->lingoError("Invalid parameter");
		else if (!value.isCastRef())
			g_lingo->lingoError("Cast member expected");
		else
			setTextureMember(static_cast<W3DTexture &>(*_item), value);

		return;

	case kTextureImage:
		if (const ImageObject *image = LingoValues::toImage(value)) {
			W3DTexture &texture = static_cast<W3DTexture &>(*_item);
			texture.setImage(texture.source == kW3DTextureRendered ? kW3DTextureRendered : kW3DTextureFromImage, makeTextureImage(image->getRGBImage()));
		}
		else
			g_lingo->lingoError(value.isVoid() ? "Invalid parameter" : "Property not found");

		return;

	// Shaders
	case kDiffuseLightMap:
	case kReflectionMap:
	case kGlossMap:
	case kSpecularLightMap:
		setTextureMap(proto->prop, value);
		return;

	case kFlat:
		static_cast<W3DShader &>(*_item).flat = value.asInt() != 0;
		return;

	case kRenderStyle:
		if ((symbol = getSymbol(value, renderStyleNames)) >= 0)
			static_cast<W3DShader &>(*_item).renderStyle = (W3DRenderStyle)symbol;
		return;

	case kTransparent:
		static_cast<W3DShader &>(*_item).transparent = value.asInt() != 0;
		return;

	case kUseDiffuseWithTexture:
		static_cast<W3DShader &>(*_item).useDiffuseWithTexture = value.asInt() != 0;
		return;

	case kAlphaSort:
		if (value.isNumeric() || value.isVoid())
			static_cast<W3DShader &>(*_item).alphaSort = value.isVoid() ? 0 : (int)round(value.asFloat());
		else
			g_lingo->lingoError("Wrong type");

		return;

	case kMultiTexturing:
		if (value.isNumeric() || value.isVoid())
			static_cast<W3DShader &>(*_item).multiTexturing = value.isVoid() ? 0 : (byte)(int)round(value.asFloat());
		else
			g_lingo->lingoError("Integer expected");

		return;

	default:
		break;
	}

	if (_type == kLight) {
		W3DLight *light = getLight();
		if (!light)
			return;

		switch (proto->prop) {
		case kAttenuation:
			getVector(value, light->attenuation);
			return;
		case kColor:
			getColor(value, light->color);
			return;
		case kLightSpecular:
			light->specular = value.asInt() != 0;
			return;
		case kSpotAngle:
			getFloat(value, light->spotAngle);
			return;
		case kSpotDecay:
			light->spotDecay = value.asInt() != 0;
			return;
		case kLightType:
			if ((symbol = getSymbol(value, lightTypeNames)) >= 0)
				light->type = (W3DLightType)symbol;
			return;

		default:
			break;
		}
	}

	W3DMaterial *material = _type == kShader ? _world->getMaterial(static_cast<W3DShader &>(*_item)) : nullptr;
	if (material) {
		switch (proto->prop) {
		case kAmbient:
			getColor(value, material->ambient);
			return;
		case kBlend:
			if (getFloat(value, number))
				material->opacity = CLIP<float>(number, 0, 100) / 100;
			return;
		case kDiffuse:
			getColor(value, material->diffuse);
			return;
		case kEmissive:
			getColor(value, material->emissive);
			return;
		case kShininess:
			// Other values change nothing
			if (getFloat(value, number) && number >= 0 && number <= 100)
				material->reflectivity = number / 100;
			return;
		case kSpecular:
			getColor(value, material->specular);
			return;

		default:
			break;
		}
	}

	g_lingo->lingoError("%s: Access to '%s' not supported", asString().c_str(), propName.c_str());
}

Datum Shockwave3DObject::create(const Common::SharedPtr<W3DWorld> &world, Type type, const Common::Array<Datum> &args) {
	const Common::String name = args[0].asString();
	const Type created = type;
	if (type == kMesh)
		type = kModelResource;
	if (!name.empty() && W3DWorld::find(getItems(*world, type), name) >= 0) {
		g_lingo->lingoError("Object with duplicate name already exists");
		return Datum();
	}

	Common::SharedPtr<W3DItem> item;
	switch (created) {
	case kCamera: {
		Common::SharedPtr<W3DNode> camera = world->newNode(name, kW3DNodeView);
		camera->fieldOfView = 30;
		camera->yon = std::numeric_limits<float>::max();
		item = camera;
		break;
	}

	case kGroup:
		item = world->newNode(name, kW3DNodeGroup);
		break;

	case kMotion: {
		Common::SharedPtr<W3DMotion> motion(new W3DMotion());
		motion->name = name;
		world->_motions.push_back(motion);
		item = motion;
		break;
	}

	case kLight: {
		Common::SharedPtr<W3DLight> light(new W3DLight());
		light->type = kW3DLightPoint;

		// Director ignores wrong types
		for (int i = 0; args.size() > 1 && args[1].type == SYMBOL && lightTypeNames[i]; i++)
			if (args[1].u.s->equalsIgnoreCase(lightTypeNames[i]))
				light->type = (W3DLightType)i;

		light->color = Math::Vector3d(0.75f, 0.75f, 0.75f);
		light->attenuation = Math::Vector3d(1, 0, 0);
		light->specular = true;
		light->spotAngle = 90;

		light->name = name;
		while (W3DWorld::find(world->_lights, light->name) >= 0)
			light->name += "*";

		world->_lights.push_back(light);
		Common::SharedPtr<W3DNode> node = world->newNode(name, kW3DNodeLight);
		node->resource = light->name;
		item = node;
		break;
	}

	case kModel: {
		const Shockwave3DObject *resource = args.size() > 1 ? toObject(args[1]) : nullptr;
		if (args.size() > 1 && args[1].type != VOID && (!resource || resource->_type != kModelResource)) {
			g_lingo->lingoError("Wrong type");
			return Datum();
		}

		Common::SharedPtr<W3DNode> model = world->newNode(name, kW3DNodeModel);
		if (resource)
			world->setResource(*model, resource->_item->name);
		item = model;
		break;
	}

	case kModelResource: {
		int resourceType = getSymbol(args[1], resourceTypeNames);
		int sides = args.size() > 2 ? getSymbol(args[2], sideNames) : 1;
		if (resourceType <= 0 || resourceType >= kW3DResourceMesh || sides <= 0) {
			if (resourceType == 0 || resourceType >= kW3DResourceMesh)
				g_lingo->lingoError("Invalid parameter");
			return Datum();
		}

		Common::SharedPtr<W3DModelResource> resource(new W3DModelResource());
		resource->name = name;
		resource->type = (W3DResourceType)resourceType;
		resource->sides = sides;

		if (resource->type == kW3DResourcePlane) {
			resource->width = resource->length = 1;
			if (args.size() < 3)
				resource->sides = 3;
		}

		if (resource->type == kW3DResourceParticle)
			resource->particles.restart(1000);
		else
			resource->build();

		world->_modelResources.push_back(resource);
		item = resource;
		break;
	}

	case kMesh: {
		// The name, the numbers of faces, vertices, normals, colors, and of texture coordinates for each layer
		if (args.size() < 3) {
			g_lingo->lingoError("Wrong number of parameters");
			return Datum();
		}

		uint counts[4] = {};
		Common::Array<uint> texCoords;
		for (uint i = 1; i < args.size(); i++) {
			const int count = args[i].asInt();
			if (count < 0 || count > kMaxMeshSize) {
				g_lingo->lingoError("Value out of range");
				return Datum();
			}

			if (i <= 4)
				counts[i - 1] = count;
			else if (count)
				texCoords.push_back(count);
		}

		Common::SharedPtr<W3DModelResource> resource(new W3DModelResource());
		resource->name = name;
		resource->type = kW3DResourceMesh;
		resource->source.allocate(counts[0], counts[1], counts[2], counts[3], texCoords);
		world->_modelResources.push_back(resource);
		item = resource;
		break;
	}

	case kShader: {
		int shaderType = getSymbol(args[1], shaderTypeNames);
		if (shaderType >= kFirstNewShaderType && g_director->getVersion() < 1150)
			shaderType = -1;
		if (shaderType < 0)
			return Datum();

		Common::SharedPtr<W3DShader> shader = world->newShader(name);
		shader->type = shaderTypeNames[shaderType];
		if (args[1].asString().equalsIgnoreCase("newsprint"))
			shader->density = 45;
		item = shader;
		break;
	}

	case kTexture: {
		Common::SharedPtr<W3DTexture> texture(new W3DTexture());
		if (args.size() > 1) {
			static const char *const names[] = { "fromCastMember", "fromImageObject", "renderTexture", "cubemapTexture", nullptr };
			const int textureType = getSymbol(args[1], names);
			if (textureType < 0)
				return Datum();

			if (textureType >= 2 && g_director->getVersion() < 1150) {
				g_lingo->lingoError("Value out of range");
				return Datum();
			}

			if (textureType == 3) {
				warning("STUB: Shockwave3DObject: Textures of the type #cubemapTexture");
				return Datum();
			}

			if (args.size() < (textureType == 2 ? 4 : 3) || (args.size() > 3 && g_director->getVersion() < 1150)) {
				g_lingo->lingoError("Wrong number of parameters");
				return Datum();
			}

			if (textureType == 0) {
				setTextureMember(*texture, args[2]);
				if (!texture->image && !args[2].isCastRef())
					return Datum();
			} else if (textureType == 2) {
				if ((args[2].type != INT && args[2].type != FLOAT) || (args[3].type != INT && args[3].type != FLOAT)) {
					g_lingo->lingoError("Integer expected");
					return Datum();
				}

				const int width = args[2].asInt(), height = args[3].asInt();
				if (width < 0 || height < 0 || width > kMaxRenderedSize || height > kMaxRenderedSize) {
					g_lingo->lingoError("Image expected");
					return Datum();
				}

				Graphics::Surface *image = new Graphics::Surface();
				image->create(width, height, Graphics::PixelFormat::createFormatRGBA32());
				image->fillRect(Common::Rect(width, height), 0xffffffff);

				texture->setImage(kW3DTextureRendered, image);
			} else {
				const ImageObject *image = LingoValues::toImage(args[2]);
				if (!image) {
					g_lingo->lingoError("Image expected");
					return Datum();
				}

				texture->setImage(kW3DTextureFromImage, makeTextureImage(image->getRGBImage()));
			}
		}

		texture->name = name;
		world->_textures.push_back(texture);
		item = texture;
		break;
	}

	default:
		g_lingo->lingoError("%s: Access not supported", typeNames[type]);
		return Datum();
	}

	return Datum(new Shockwave3DObject(world, type, item));
}

W3DUserData::W3DUserData(const W3DUserData &other) {
	*this = other;
}

W3DUserData &W3DUserData::operator=(const W3DUserData &other) {
	text = other.text;
	list = other.list ? Common::SharedPtr<Datum>(new Datum(other.list->clone())) : Common::SharedPtr<Datum>();
	return *this;
}

const Datum &W3DUserData::getList() {
	if (list)
		return *list;

	list = Common::SharedPtr<Datum>(new Datum());
	list->type = PARRAY;
	list->u.parr = new PArray;

	// A value ends at the semicolon, without one or if it is empty Director stops.
	// The spaces belong to it.
	size_t start = 0;
	while (true) {
		const size_t equals = text.findFirstOf('=', start);
		const size_t end = equals == Common::String::npos ? equals : text.findFirstOf(';', equals + 1);
		if (end == Common::String::npos || end == equals + 1)
			break;

		// The name ends where a symbol would do
		Common::String name;
		while (start < equals && Common::isSpace(text[start]))
			start++;
		while (start < equals && (text[start] == '_' || Common::isAlpha(text[start]) || (!name.empty() && Common::isDigit(text[start]))))
			name += text[start++];

		list->u.parr->arr.push_back(PCell(makeSymbol(name.c_str()), Datum(text.substr(equals + 1, end - equals - 1))));
		start = end + 1;
	}

	return *list;
}

Datum Shockwave3DObject::cloneObject(const Common::String &name, bool isDeep) {
	if (!name.empty() && W3DWorld::find(getItems(*_world, _type), name) >= 0) {
		g_lingo->lingoError("Object with duplicate name already exists");
		return Datum();
	}
	return makeNode(_world->cloneNode(node(), name, isDeep));
}

Datum Shockwave3DObject::createExtruder(const Common::SharedPtr<W3DWorld> &world, const W3DModelResource &source) {
	Common::SharedPtr<W3DModelResource> resource(new W3DModelResource(source));
	int number = 0;
	do {
		resource->name = Common::String::format("Extruder%d", ++number);
	} while (W3DWorld::find(world->_modelResources, resource->name) >= 0);

	resource->type = kW3DResourceExtruder;
	resource->build();
	world->_modelResources.push_back(resource);
	return Datum(new Shockwave3DObject(world, kModelResource, resource));
}

void Shockwave3DObject::setGlyphs(const Common::Array<W3DGlyph> &glyphs) {
	W3DModelResource &resource = static_cast<W3DModelResource &>(*_item);
	resource.glyphs = glyphs;
	resource.build();
	_world->updateModels(resource);
}

void Shockwave3DObject::mapMotion(const Common::String &name, const Common::String &bone) {
	if (_type != kMotion) {
		g_lingo->lingoError("Handler not found in object %s", asString().c_str());
		return;
	}

	// shortcut: a duplicate of the member shares the motion and sees the change,
	// copy the motions of a world once a movie needs that
	const int index = W3DWorld::find(_world->_motions, name);
	if (index >= 0)
		static_cast<W3DMotion &>(*_item).map(_world->_motions[index], bone);
}

Datum Shockwave3DObject::cloneFrom(const Common::SharedPtr<W3DWorld> &world, Type type, const Common::String &name, const W3DWorld &source, const Common::String &sourceName) {
	if (W3DWorld::find(getItems(*world, type), name) >= 0) {
		g_lingo->lingoError("Object with duplicate name already exists");
		return Datum();
	}

	const W3DWorld::List<W3DItem> items = getItems(source, type);
	const int index = W3DWorld::find(items, sourceName);
	if (index < 0) {
		g_lingo->lingoError("Invalid parameter");
		return Datum();
	}

	if (type == kModel)
		return Datum(new Shockwave3DObject(world, type, world->cloneModel(source, static_cast<const W3DNode &>(*items[index]), name)));

	const W3DMotion &motion = static_cast<const W3DMotion &>(*items[index]);
	if (motion.getTrackCount() == 0) {
		g_lingo->lingoError("%s is empty", sourceName.c_str());
		return Datum();
	}
	return Datum(new Shockwave3DObject(world, type, world->cloneMotion(motion, name)));
}

bool Shockwave3DObject::remove(W3DWorld &world, Type type, const Datum &id) {
	W3DWorld::List<W3DItem> items = getItems(world, type);
	int index = id.type == STRING ? W3DWorld::find(items, *id.u.s) : toIndex(id);
	if (index < 0 || index >= (int)items.size())
		return false;

	// The default objects always exist
	static const char *const defaults[] = { "DefaultView", "World", "DefaultShader", "DefaultTexture" };
	for (auto &name : defaults)
		if (items[index]->name.equalsIgnoreCase(name))
			return false;

	switch (type) {
	case kModelResource: {
		const Common::String name = items[index]->name;
		world._modelResources.remove_at(index);
		for (auto &node : world._nodes)
			if (node->type == kW3DNodeModel && node->resource.equalsIgnoreCase(name))
				world.setResource(*node, Common::String());
		break;
	}

	case kMotion:
		world._motions.remove_at(index);
		break;

	case kShader:
		world.deleteShader(index);
		break;

	case kTexture:
		world._textures.remove_at(index);
		break;

	default:
		for (uint i = 0; i < world._nodes.size(); i++) {
			if (world._nodes[i].get() == items[index].get()) {
				world.deleteNode(i);
				break;
			}
		}
		break;
	}

	return true;
}

static Math::Vector3d getAxis(const Math::Matrix4 &matrix, int col) {
	return Math::Vector3d(matrix(0, col), matrix(1, col), matrix(2, col));
}

static Math::Matrix4 removeScale(Math::Matrix4 matrix) {
	for (int col = 0; col < 3; col++) {
		float length = getAxis(matrix, col).getMagnitude();
		for (int row = 0; row < 3 && length != 0; row++)
			matrix(row, col) /= length;
	}
	return matrix;
}

void Shockwave3DObject::applyInSpace(const Math::Matrix4 &movement, const Datum &space) {
	Math::Matrix4 &transform = node().transform;
	const W3DNode *parent = _world->getParent(node());

	// From the space where it happens to the space of the parent
	Math::Matrix4 toParent;
	if (parent) {
		toParent = _world->getWorldTransform(*parent);
		toParent.inverse();
	}

	const Shockwave3DObject *other = toObject(space);
	if (other && other->isNode()) {
		toParent = toParent * _world->getWorldTransform(other->node());
	} else if (space.type == VOID || (space.type == SYMBOL && space.u.s->equalsIgnoreCase("self"))) {
		toParent = removeScale(transform);
	} else if (space.type == SYMBOL && space.u.s->equalsIgnoreCase("parent")) {
		toParent = Math::Matrix4();
	} else if (space.type != SYMBOL || !space.u.s->equalsIgnoreCase("world")) {
		g_lingo->lingoError("Wrong type");
		return;
	}

	Math::Matrix4 fromParent = toParent;
	fromParent.inverse();
	transform = toParent * movement * fromParent * transform;
}

void Shockwave3DObject::pointAt(const Math::Vector3d &target, Math::Vector3d up) {
	Math::Matrix4 &transform = node().transform;
	Math::Vector3d front = node().pointAtFront;
	front.normalize();
	Math::Vector3d side = Math::Vector3d::crossProduct(front, node().pointAtUp);
	if (side.getMagnitude() < 1e-5f) {
		g_lingo->lingoError("Invalid vector");
		return;
	}

	side.normalize();
	const Math::Vector3d top = Math::Vector3d::crossProduct(side, front);

	Math::Vector3d zAxis = _world->getWorldTransform(node()).getPosition() - target;
	if (zAxis.getMagnitude() == 0)
		return;
	zAxis.normalize();

	Math::Vector3d xAxis = Math::Vector3d::crossProduct(up, zAxis);
	if (xAxis.getMagnitude() < 1e-5f) {
		// Straight up or down
		xAxis = Math::Vector3d::crossProduct(Math::Vector3d(1, 0, 0), zAxis);
		if (xAxis.getMagnitude() < 1e-5f)
			xAxis = Math::Vector3d(0, 1, 0);
	}

	xAxis.normalize();
	const Math::Vector3d yAxis = Math::Vector3d::crossProduct(zAxis, xAxis);
	Math::Vector3d axes[3];
	for (int i = 0; i < 3; i++)
		axes[i] = xAxis * side.getValue(i) + yAxis * top.getValue(i) - zAxis * front.getValue(i);

	Math::Matrix4 toParent;
	if (const W3DNode *parent = _world->getParent(node())) {
		toParent = removeScale(_world->getWorldTransform(*parent));
		toParent.inverse();
	}

	for (int col = 0; col < 3; col++) {
		float scale = getAxis(transform, col).getMagnitude();
		toParent.transform(&axes[col], false);
		for (int row = 0; row < 3; row++)
			transform(row, col) = axes[col].getValue(row) * scale;
	}
}

// Methods

static Shockwave3DObject *getMe() {
	return static_cast<Shockwave3DObject *>(g_lingo->_state->me.u.obj);
}

static bool checkNode() {
	if (getMe()->isNode())
		return true;
	g_lingo->lingoError("Handler not found in object %s", getMe()->asString().c_str());
	return false;
}

// The commands which change a node also have a value, but only for models
static void pushNodeResult() {
	g_lingo->push(getMe()->isModel() ? Datum(0) : Datum());
}

// count(#child)
static void m_count(int nargs) {
	Datum prop = g_lingo->pop();
	int count;
	if (prop.type == SYMBOL && getMe()->getListCount(*prop.u.s, count)) {
		g_lingo->push(Datum(count));
		return;
	}

	Datum list = prop.type == SYMBOL ? getMe()->getProp(*prop.u.s) : Datum();
	if (list.type == ARRAY) {
		g_lingo->push(Datum((int)list.u.farr->arr.size()));
	} else {
		g_lingo->lingoError("List expected");
		g_lingo->pushVoid();
	}
}

// node.child(1) or node.child("name")
static void m_child(int nargs) {
	const Datum id = g_lingo->pop();
	const Datum list = getMe()->getProp("child");
	if (id.type != STRING) {
		if (id.type != INT && id.type != FLOAT)
			g_lingo->lingoError("String expected");
		g_lingo->push(id.type == INT || id.type == FLOAT ? Shockwave3DObject::getElement(list, id) : Datum());
		return;
	}

	if (list.type == ARRAY) {
		for (auto &it : list.u.farr->arr) {
			if (it.u.obj->getProp("name").asString().equalsIgnoreCase(*id.u.s)) {
				g_lingo->push(it);
				return;
			}
		}
	}

	g_lingo->pushVoid();
}

// getProp(#child, 1), getProp(#name)
template<bool isRef>
static void m_getProp(int nargs) {
	if (nargs == 1) {
		const Datum prop = g_lingo->pop();
		if (isRef || prop.type != SYMBOL) {
			g_lingo->lingoError(isRef ? "Three parameters expected" : "Symbol expected");
			g_lingo->pushVoid();
		} else {
			g_lingo->push(getMe()->getProp(*prop.u.s));
		}

		return;
	}

	Datum index = g_lingo->pop();
	Datum prop = g_lingo->pop();
	Datum result;
	if (!getMe()->getListElement(prop.asString(), index, result))
		result = Shockwave3DObject::getElement(getMe()->getProp(prop.asString()), index);

	// The value of a face is the list of its vertices
	const Shockwave3DObject *face = toObject(result);
	Datum vertices;
	if (!isRef && face && face->getFaceVertices(vertices))
		result = vertices;
	g_lingo->push(result);
}

// setProp(#shaderList, 1, value), setProp(#name, value)
static void m_setProp(int nargs) {
	if (nargs == 2) {
		LingoValues::m_setProp(nargs);
		return;
	}
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	getMe()->setPropElement(args[0].asString(), args[1], args[2]);
	g_lingo->pushVoid();
}

static void m_getWorldTransform(int nargs) {
	g_lingo->push(checkNode() ? Datum(new TransformObject(getMe()->world().getWorldTransform(getMe()->node()))) : Datum());
}

static void m_isInWorld(int nargs) {
	g_lingo->push(Datum((int)(checkNode() && getMe()->world().isInWorld(getMe()->node()))));
}

template<bool isDeep>
static void m_clone(int nargs) {
	Common::String name = nargs ? g_lingo->pop().asString() : Common::String();
	g_lingo->push(checkNode() ? getMe()->cloneObject(name, isDeep) : Datum());
}

static void m_pointAt(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	pushNodeResult();
	if (!checkNode())
		return;

	Math::Vector3d target, up(0, 1, 0);
	const Shockwave3DObject *other = toObject(args[0]);
	if (other && other->isNode())
		target = other->world().getWorldTransform(other->node()).getPosition();
	else if (!getVector(args[0], target))
		return;
	if (nargs < 2 || args[1].type == VOID || getVector(args[1], up))
		getMe()->pointAt(target, up);
}

template<bool (*func)(const Common::Array<Datum> &args, Math::Matrix4 &matrix)>
static void m_move(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (func == LingoValues::getRotation)
		pushNodeResult();
	else
		g_lingo->pushVoid();
	if (!checkNode())
		return;

	// The space is optional
	Datum space;
	if (args.back().type == SYMBOL || toObject(args.back())) {
		space = args.back();
		args.pop_back();
	}

	Math::Matrix4 movement;
	if (func(args, movement))
		getMe()->applyInSpace(movement, space);
}

static void m_scale(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	pushNodeResult();
	if (!checkNode())
		return;

	if (args.size() == 1 && (args[0].type == INT || args[0].type == FLOAT)) {
		args.push_back(args[0]);
		args.push_back(args[0]);
	}

	Math::Matrix4 matrix;
	if (LingoValues::getScale(args, matrix))
		getMe()->node().transform = getMe()->node().transform * matrix;
}

// The motion players

static bool checkPlayer() {
	if (getMe()->isPlayer())
		return true;
	g_lingo->lingoError("Handler not found in object %s", getMe()->asString().c_str());
	return false;
}

// play("Walk", looped, startTime, endTime, scale, offset), or only play() to
// go on after a pause
template<bool isPlay>
static void m_play(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->push(Datum(0));
	if (!checkPlayer())
		return;

	W3DMotionPlayer &player = getMe()->player();
	if (args.empty()) {
		player.playing = true;
		return;
	}

	W3DPlayedMotion motion;
	motion.name = args[0].asString();
	int index = W3DWorld::find(getMe()->world()._motions, motion.name);
	if (index < 0) {
		g_lingo->lingoError("motion(\"%s\") not found", motion.name.c_str());
		return;
	}

	motion.motion = getMe()->world()._motions[index];

	float number;
	if (args.size() > 1)
		motion.loop = args[1].asInt() != 0;

	if (args.size() > 2) {
		if (!getFloat(args[2], number))
			return;

		motion.start = number / 1000;
	}

	if (args.size() > 3) {
		if (!getFloat(args[3], number))
			return;

		motion.end = number / 1000;
	}

	if (args.size() > 4 && !getFloat(args[4], motion.scale))
		return;

	if (args.size() > 5) {
		motion.hasOffset = true;

		if (args[5].type == SYMBOL) {	// #synchronized
			motion.sync = true;
		} else {
			if (!getFloat(args[5], number))
				return;

			motion.offset = number / 1000;
		}
	}

	if (isPlay)
		player.playing = true;
	player.add(motion, isPlay, getMe()->node().transform);
}

static void m_playNext(int nargs) {
	if (checkPlayer())
		getMe()->player().removeFirst(getMe()->node().transform);
	g_lingo->push(Datum(0));
}

static void m_pause(int nargs) {
	if (checkPlayer())
		getMe()->player().playing = false;
	g_lingo->push(Datum(0));
}

static void m_removeLast(int nargs) {
	if (checkPlayer())
		getMe()->player().removeLast();
	g_lingo->push(Datum(0));
}

// addModifier(#keyframePlayer, #bonesPlayer, #lod, #meshDeform, #collision, #sds, #inker or #toon), returns if the list of modifiers was changed
template<bool isAdd>
static void m_changeModifier(int nargs) {
	Datum type = g_lingo->pop();
	if (!getMe()->isModel()) {
		g_lingo->lingoError("Handler not found in object %s", getMe()->asString().c_str());
		g_lingo->pushVoid();
		return;
	}

	const bool isForBones = type.asString().equalsIgnoreCase("bonesPlayer");
	W3DNode &node = getMe()->node();
	W3DModelResource *resource = getMe()->world().getModelResource(node);
	if (!resource) {	// Director ignores it too
		g_lingo->push(Datum(isAdd || type.asString().equalsIgnoreCase("lod") ? 1 : 0));
		return;
	}

	W3DMotionPlayer &player = isForBones ? node.bonesPlayer : node.keyframePlayer;
	bool isChanged = false;
	if (type.asString().equalsIgnoreCase("meshDeform")) {
		isChanged = resource->hasMeshDeform != isAdd;
		resource->hasMeshDeform = isAdd;
	} else if (type.asString().equalsIgnoreCase("collision")) {
		isChanged = node.collision.attached != isAdd;
		if (isChanged)
			node.collision = W3DCollision();
		node.collision.attached = isAdd;
	} else if (type.asString().equalsIgnoreCase("sds")) {
		if (isAdd ? resource->canSubdivide && !resource->subdivision.attached && !resource->inker.attached : resource->subdivision.attached) {
			resource->subdivision = W3DSubdivision();
			resource->subdivision.attached = isAdd;
			isChanged = true;
		}
	} else if (type.asString().equalsIgnoreCase("inker") || type.asString().equalsIgnoreCase("toon")) {
		// Only one of them, and not together with sds
		const bool isToon = type.asString().equalsIgnoreCase("toon");
		if (isAdd ? !resource->inker.attached && !resource->subdivision.attached : resource->inker.attached && resource->inker.isToon == isToon) {
			resource->inker = W3DInker();
			resource->inker.attached = isAdd;
			resource->inker.isToon = isToon;
			isChanged = true;
		}
	} else if (type.asString().equalsIgnoreCase("lod")) {
		if (node.hasLod != isAdd)
			node.lod = W3DLod();
		isChanged = !isAdd || !node.hasLod;	// It can always be removed
		node.hasLod = isAdd;
	} else if (!isForBones && !type.asString().equalsIgnoreCase("keyframePlayer")) {
		warning("STUB: Shockwave3DObject: modifier %s of %s", type.asString().c_str(), getMe()->asString().c_str());
	} else if (player.attached != isAdd) {
		player = W3DMotionPlayer();
		player.attached = isAdd;
		player.isForBones = isForBones;
		getMe()->world().updateSkeleton(node);
		isChanged = true;
	}

	if (isAdd && isChanged)
		resource->addModifier(type.asString());
	else if (!isAdd && !resource->removeModifier(type.asString()))	// Another model with this resource has removed it
		isChanged = false;

	g_lingo->push(Datum((int)isChanged));
}

// addChild(node, #preserveWorld or #preserveParent), which transform of the child stays
static void m_addChild(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	pushNodeResult();
	if (!checkNode())
		return;

	const Shockwave3DObject *child = toObject(args[0]);
	if (!child || !child->isNode()) {
		g_lingo->lingoError("Wrong type");
		return;
	}

	const bool isLocal = args.size() > 1 && args[1].type == SYMBOL && args[1].u.s->equalsIgnoreCase("preserveParent");
	if (args.size() > 1 && !isLocal && (args[1].type != SYMBOL || !args[1].u.s->equalsIgnoreCase("preserveWorld"))) {
		g_lingo->lingoError("Invalid parameter");
		return;
	}

	W3DWorld &world = getMe()->world();
	W3DNode &parent = getMe()->node(), &node = child->node();
	if (world.isAncestor(node, parent))	// Director ignores it too
		return;

	Math::Matrix4 toParent = world.getWorldTransform(parent);

	// Without the argument Director takes the transform as that in the world, also if the old parent moves it
	if (!isLocal && toParent.inverse())
		node.transform = toParent * (args.size() > 1 ? world.getWorldTransform(node) : node.transform);
	world.setParent(node, parent.name);
}

static void m_addToWorld(int nargs) {
	if (checkNode() && !getMe()->world().isInWorld(getMe()->node()))
		getMe()->world().setParent(getMe()->node(), "World");
	g_lingo->push(Datum(1));
}

static void m_removeFromWorld(int nargs) {
	if (checkNode() && getMe()->world().isInWorld(getMe()->node()))
		getMe()->world().setParent(getMe()->node(), Common::String());
	g_lingo->push(Datum(1));
}

// Finding models

static bool getPickCount(const Datum &d, Shockwave3DObject::PickOptions &options) {
	if (d.type != INT && d.type != FLOAT && !d.isVoid()) {
		g_lingo->lingoError("Integer expected");
		return false;
	}
	options.count = d.asInt();	// Negative numbers are for all
	return true;
}

static bool getPickDetail(const Datum &d, Shockwave3DObject::PickOptions &options) {
	static const char *const names[] = { "simple", "detailed", nullptr };
	const int symbol = getSymbol(d, names);
	options.isDetailed = symbol == 1;
	return symbol >= 0;
}

static bool getPickModels(const Datum &d, Shockwave3DObject::PickOptions &options) {
	if (d.type != ARRAY) {
		g_lingo->lingoError("Value out of range");
		return false;
	}

	options.isLimited = true;

	for (auto &it : d.u.farr->arr) {
		const Shockwave3DObject *object = toObject(it);
		if (!object) {
			g_lingo->lingoError("Wrong type");
			return false;
		}

		if (object->isNode())
			options.models.push_back(object->sharedNode());
	}

	return true;
}

bool Shockwave3DObject::getPickOptions(const Common::Array<Datum> &args, uint first, PickOptions &options) {
	const bool hasLists = g_director->getVersion() >= 1000;
	const uint count = args.size() - first;
	if (count > (hasLists ? 3 : 2)) {
		g_lingo->lingoError("Wrong number of parameters");
		return false;
	}

	if (count == 0)
		return true;

	const Datum &arg = args[first];
	if (count > 1)
		return getPickCount(arg, options) && getPickDetail(args[first + 1], options) && (count < 3 || getPickModels(args[first + 2], options));
	if (arg.type == SYMBOL)
		return getPickDetail(arg, options);
	if (!hasLists || !(arg.type == PARRAY ? arg.u.parr->arr.size() : arg.type == ARRAY ? arg.u.farr->arr.size() : 0))
		return getPickCount(arg, options);
	if (arg.type == ARRAY)
		return true;

	for (auto &it : arg.u.parr->arr) {
		const Common::String name = it.p.asString();
		if (name.equalsIgnoreCase("maxNumberOfModels")) {
			if (!getPickCount(it.v, options))
				return false;
		} else if (name.equalsIgnoreCase("levelOfDetail")) {
			if (!getPickDetail(it.v, options))
				return false;
		} else if (name.equalsIgnoreCase("modelList")) {
			if (!getPickModels(it.v, options))
				return false;
		} else if (name.equalsIgnoreCase("maxDistance")) {
			if (it.v.type != INT && it.v.type != FLOAT) {
				g_lingo->lingoError("Floating point number expected");
				return false;
			}

			options.maxDistance = it.v.asFloat();
		}
	}

	return true;
}

Datum Shockwave3DObject::makePicks(const Common::SharedPtr<W3DWorld> &world, const Common::Array<W3DPick> &picks, const PickOptions &options) {
	Datum result = makeList();
	Common::Array<W3DPick> found;
	for (auto &pick : picks) {
		if (options.maxDistance > 0 && pick.distance > options.maxDistance)
			break;
		if (!options.isLimited)
			found.push_back(pick);

		// A model which is in the list twice is found twice
		for (auto &model : options.models)
			if (model == pick.node)
				found.push_back(pick);
	}

	for (uint i = 0; i < found.size() && i < options.count; i++) {
		const W3DPick &pick = found[i];
		const Datum model(new Shockwave3DObject(world, kModel, pick.node));
		if (!options.isDetailed) {
			result.u.farr->arr.push_back(model);
			continue;
		}

		const Math::Vector3d edge1 = pick.vertices[1] - pick.vertices[0], edge2 = pick.vertices[2] - pick.vertices[0];
		Math::Vector3d normal = Math::Vector3d::crossProduct(edge1, edge2);
		normal.normalize();
		Datum vertices = makeList(), coords, hit;
		for (auto &vertex : pick.vertices)
			vertices.u.farr->arr.push_back(makeVector(vertex));

		coords.type = hit.type = PARRAY;
		coords.u.parr = new PArray;
		hit.u.parr = new PArray;
		addProp(coords, "u", makeFloat(pick.u));
		addProp(coords, "v", makeFloat(pick.v));

		addProp(hit, "model", model);
		addProp(hit, "distance", makeFloat(pick.distance));
		addProp(hit, "isectPosition", makeVector(pick.getPosition()));
		addProp(hit, "isectNormal", makeVector(normal));
		addProp(hit, "meshID", Datum((int)pick.mesh + 1));
		addProp(hit, "faceID", Datum((int)pick.face + 1));
		addProp(hit, "vertices", vertices);
		addProp(hit, "uvCoord", coords);
		result.u.farr->arr.push_back(hit);
	}

	return result;
}

static bool checkCamera(const Common::Array<Datum> &args, DatumType type) {
	if (!getMe()->isCamera())
		g_lingo->lingoError("Handler not found in object %s", getMe()->asString().c_str());
	else if (type != VOID && args[0].type != type)
		g_lingo->lingoError("Wrong type");
	else
		return true;

	g_lingo->pushVoid();
	return false;
}

// camera.modelUnderLoc(point(10, 20)), relative to the sprite
static void m_modelUnderLoc(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (!checkCamera(args, POINT))
		return;
	const Common::Point point = args[0].asPoint();
	Common::Array<W3DPick> picks = getMe()->world().pick(getMe()->node(), point.x, point.y);
	g_lingo->push(picks.empty() ? Datum() : Shockwave3DObject::getElement(Shockwave3DObject::makePicks(getMe()->getWorldPtr(), picks, Shockwave3DObject::PickOptions()), Datum(1)));
}

// camera.modelsUnderLoc(point(10, 20), 5, #detailed)
static void m_modelsUnderLoc(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (!checkCamera(args, POINT))
		return;

	const Common::Point point = args[0].asPoint();
	Shockwave3DObject::PickOptions options;
	if (Shockwave3DObject::getPickOptions(args, 1, options))
		g_lingo->push(Shockwave3DObject::makePicks(getMe()->getWorldPtr(), getMe()->world().pick(getMe()->node(), point.x, point.y), options));
	else
		g_lingo->pushVoid();
}

static void m_spriteToWorld(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (checkCamera(args, POINT))
		g_lingo->push(makeVector(getMe()->world().spriteToWorld(getMe()->node(), args[0].asPoint().x, args[0].asPoint().y)));
}

static void m_worldToSprite(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (!checkCamera(args, VOID))
		return;

	Math::Vector3d vector;
	int x, y;
	if (getVector(args[0], vector) && getMe()->world().worldToSprite(getMe()->node(), vector, x, y))
		g_lingo->push(Datum(Common::Point(x, y)));
	else
		g_lingo->pushVoid();
}

// modelResource.getBoneID("Head"), 0 if there is none
static void m_getBoneID(int nargs) {
	Common::String name = g_lingo->pop().asString();
	const W3DSkeleton *skeleton = getMe()->getSkeleton();
	g_lingo->push(Datum(skeleton ? skeleton->findBone(name) + 1 : 0));
}

static void m_update(int nargs) {
	LingoValues::popArgs(nargs);
	if (!getMe()->isModel()) {
		g_lingo->lingoError("Handler not found in object %s", getMe()->asString().c_str());
		g_lingo->pushVoid();
		return;
	}
	g_lingo->push(Datum(1));	// Everything is up to date when it is drawn
}

// motion.map("other motion", "bone")
static void m_map(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (args.empty() || args[0].type != STRING || (nargs > 1 && args[1].type != STRING))
		g_lingo->lingoError("String expected");
	else
		getMe()->mapMotion(*args[0].u.s, nargs > 1 ? *args[1].u.s : Common::String());
	g_lingo->push(Datum(0));
}

static void m_setCollisionCallback(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (getMe()->isCollision()) {
		args.insert_at(0, makeSymbol("collideWith"));
		getMe()->registerScript(args);
	} else {
		g_lingo->lingoError("Handler not found in object %s", getMe()->asString().c_str());
	}

	g_lingo->pushVoid();
}

static void m_registerScript(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->push(Datum((int)(checkNode() && getMe()->registerScript(args))));
}

static void m_addLayer(int nargs) {
	if (!getMe()->addMeshLayer())
		g_lingo->lingoError("add: Handler not defined for %s", getMe()->asString().c_str());
	g_lingo->pushVoid();
}

static void m_scaleDown(int nargs) {
	if (!getMe()->scaleDownTexture())
		g_lingo->lingoError("scaleDown: Handler not defined for %s", getMe()->asString().c_str());
	g_lingo->push(Datum(0));
}

// Director ignores arguments
static void m_build(int nargs) {
	g_lingo->dropStack(nargs);
	if (!getMe()->buildMesh())
		g_lingo->lingoError("build: Handler not defined for %s", getMe()->asString().c_str());
	g_lingo->push(Datum(0));
}

// generateNormals(#flat) or #smooth
static void m_generateNormals(int nargs) {
	Datum style = g_lingo->pop();
	const bool isSmooth = style.type == SYMBOL && style.u.s->equalsIgnoreCase("smooth");
	const bool isFlat = style.type == SYMBOL && style.u.s->equalsIgnoreCase("flat");
	if ((!isSmooth && !isFlat) || !getMe()->generateNormals(isSmooth))
		g_lingo->lingoError("generateNormals: Handler not found in object");
	g_lingo->push(Datum(0));
}

// camera.addOverlay(texture, point(10, 20), rotation)
template<bool isBackdrop>
static void m_addOverlay(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (!checkCamera(args, VOID))
		return;
	getMe()->insertOverlay(isBackdrop, -1, args.data());
	g_lingo->pushVoid();
}

// camera.insertOverlay(1, texture, point(10, 20), rotation)
template<bool isBackdrop>
static void m_insertOverlay(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (!checkCamera(args, VOID))
		return;
	getMe()->insertOverlay(isBackdrop, args[0].asInt(), args.data() + 1);
	g_lingo->pushVoid();
}

template<bool isBackdrop>
static void m_removeOverlay(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (!checkCamera(args, VOID))
		return;
	getMe()->removeOverlay(isBackdrop, args[0].asInt());
	g_lingo->pushVoid();
}

static const MethodProto methods[] = {
	{ "addBackdrop",		m_addOverlay<true>,							3, 3, 850 },
	{ "addOverlay",			m_addOverlay<false>,						3, 3, 850 },
	{ "insertBackdrop",		m_insertOverlay<true>,						4, 4, 850 },
	{ "insertOverlay",		m_insertOverlay<false>,						4, 4, 850 },
	{ "removeBackdrop",		m_removeOverlay<true>,						1, 1, 850 },
	{ "removeOverlay",		m_removeOverlay<false>,						1, 1, 850 },
	{ "addChild",			m_addChild,									1, 2, 850 },
	{ "add",				m_addLayer,									0, 0, 850 },
	{ "addModifier",		m_changeModifier<true>,						1, 1, 850 },
	{ "addToWorld",			m_addToWorld,								0, 0, 850 },
	{ "build",				m_build,									0, 9, 850 },
	{ "scaleDown",			m_scaleDown,								0, 0, 850 },
	{ "child",				m_child,									1, 1, 850 },
	{ "clone",				m_clone<false>,								0, 1, 850 },
	{ "cloneDeep",			m_clone<true>,								0, 1, 850 },
	{ "count",				m_count,									1, 1, 850 },
	{ "generateNormals",	m_generateNormals,							1, 1, 850 },
	{ "getBoneID",			m_getBoneID,								1, 1, 850 },
	{ "getProp",			m_getProp<false>,							1, 2, 850 },
	{ "getPropRef",			m_getProp<true>,							1, 2, 850 },
	{ "getWorldTransform",	m_getWorldTransform,						0, 0, 850 },
	{ "isInWorld",			m_isInWorld,								0, 0, 850 },
	{ "map",				m_map,										0, 2, 850 },
	{ "modelUnderLoc",		m_modelUnderLoc,							1, 1, 850 },
	{ "modelUnderLocation",	m_modelUnderLoc,							1, 1, 850 },
	{ "modelsUnderLoc",		m_modelsUnderLoc,							1, 4, 850 },
	{ "modelsUnderLocation", m_modelsUnderLoc,							1, 4, 850 },
	{ "pause",				m_pause,									0, 0, 850 },
	{ "play",				m_play<true>,								0, 6, 850 },
	{ "playNext",			m_playNext,									0, 0, 850 },
	{ "pointAt",			m_pointAt,									1, 2, 850 },
	{ "queue",				m_play<false>,								1, 6, 850 },
	{ "registerScript",		m_registerScript,							3, 6, 850 },
	{ "removeFromWorld",	m_removeFromWorld,							0, 0, 850 },
	{ "removeLast",			m_removeLast,								0, 0, 850 },
	{ "removeModifier",		m_changeModifier<false>,					1, 1, 850 },
	{ "resume",				m_play<true>,								0, 0, 850 },
	{ "rotate",				m_move<LingoValues::getRotation>,			1, 4, 850 },
	{ "setCollisionCallback", m_setCollisionCallback,				2, 2, 850 },
	{ "scale",				m_scale,									1, 3, 850 },
	{ "setaProp",			LingoValues::m_setProp,						2, 2, 850 },
	{ "setProp",			m_setProp,									2, 3, 850 },
	{ "spriteSpaceToWorldSpace", m_spriteToWorld,						1, 1, 850 },
	{ "translate",			m_move<LingoValues::getTranslation>,		1, 4, 850 },
	{ "update",				m_update,									0, 1, 850 },
	{ "worldSpaceToSpriteSpace", m_worldToSprite,						1, 1, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void Shockwave3DObject::initMethods() {
	Object::initMethods(methods);
}

} // End of namespace Director
