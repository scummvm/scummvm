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
#include "director/lingo/xtras-cast/shockwave3dobject.h"

namespace Director {

static const char *const typeNames[] = {
	"camera", "group", "light", "model", "modelResource", "motion", "shader", "texture", "colorBuffer", "fog"
};

static const char *const visibilityNames[] = { "none", "front", "back", "both", nullptr };
static const char *const lightTypeNames[] = { "ambient", "directional", "point", "spot", nullptr };
static const char *const projectionNames[] = { "perspective", "orthographic", nullptr };
static const char *const renderStyleNames[] = { "fill", "wire", "point", nullptr };

static const uint kTextureLayers = 8;

enum Shockwave3DObject::Prop : int {
	// All
	kName,
	// Nodes
	kBoundingSphere, kChild, kParent, kPointAtOrientation, kTransform, kWorldPosition,
	// Models
	kResource, kShaderProp, kShaderList, kVisibility,
	// Cameras
	kColorBufferProp, kFieldOfView, kFogProp, kHither, kOrthoHeight, kProjection, kRootNode, kYon,
	kClearAtRender, kClearValue, kFogEnabled,
	// Lights
	kAttenuation, kColor, kLightSpecular, kSpotAngle, kSpotDecay, kLightType,
	// Shaders
	kAmbient, kBlend, kDiffuse, kEmissive, kFlat, kRenderStyle, kShininess, kSpecular,
	kTextureProp, kTextureList, kTransparent, kShaderType, kUseDiffuseWithTexture,
	// Model resources
	kResourceType
};

struct Shockwave3DObject::PropProto {
	uint types;
	const char *name;
	Prop prop;
};

#define TYPE(x) (1 << Shockwave3DObject::x)
#define NODES (TYPE(kCamera) | TYPE(kGroup) | TYPE(kLight) | TYPE(kModel))

const Shockwave3DObject::PropProto Shockwave3DObject::_props[] = {
	{ (1 << kListCount) - 1,	"name",					kName },
	{ NODES,					"boundingSphere",		kBoundingSphere },
	{ NODES,					"child",				kChild },
	{ NODES,					"parent",				kParent },
	{ NODES,					"pointAtOrientation",	kPointAtOrientation },
	{ NODES,					"transform",			kTransform },
	{ NODES,					"worldPosition",		kWorldPosition },
	{ TYPE(kModel),				"resource",				kResource },
	{ TYPE(kModel),				"shader",				kShaderProp },
	{ TYPE(kModel),				"shaderList",			kShaderList },
	{ TYPE(kModel),				"visibility",			kVisibility },
	{ TYPE(kCamera),			"colorBuffer",			kColorBufferProp },
	{ TYPE(kCamera),			"fieldOfView",			kFieldOfView },
	{ TYPE(kCamera),			"fog",					kFogProp },
	{ TYPE(kCamera),			"hither",				kHither },
	{ TYPE(kCamera),			"orthoHeight",			kOrthoHeight },
	{ TYPE(kCamera),			"projection",			kProjection },
	{ TYPE(kCamera),			"projectionAngle",		kFieldOfView },
	{ TYPE(kCamera),			"rootNode",				kRootNode },
	{ TYPE(kCamera),			"yon",					kYon },
	{ TYPE(kColorBuffer),		"clearAtRender",		kClearAtRender },
	{ TYPE(kColorBuffer),		"clearValue",			kClearValue },
	{ TYPE(kFog),				"enabled",				kFogEnabled },
	{ TYPE(kLight),				"attenuation",			kAttenuation },
	{ TYPE(kLight),				"color",				kColor },
	{ TYPE(kLight),				"specular",				kLightSpecular },
	{ TYPE(kLight),				"spotAngle",			kSpotAngle },
	{ TYPE(kLight),				"spotDecay",			kSpotDecay },
	{ TYPE(kLight),				"type",					kLightType },
	{ TYPE(kShader),			"ambient",				kAmbient },
	{ TYPE(kShader),			"blend",				kBlend },
	{ TYPE(kShader),			"diffuse",				kDiffuse },
	{ TYPE(kShader),			"emissive",				kEmissive },
	{ TYPE(kShader),			"flat",					kFlat },
	{ TYPE(kShader),			"renderStyle",			kRenderStyle },
	{ TYPE(kShader),			"shininess",			kShininess },
	{ TYPE(kShader),			"specular",				kSpecular },
	{ TYPE(kShader),			"texture",				kTextureProp },
	{ TYPE(kShader),			"textureList",			kTextureList },
	{ TYPE(kShader),			"transparent",			kTransparent },
	{ TYPE(kShader),			"type",					kShaderType },
	{ TYPE(kShader),			"useDiffuseWithTexture", kUseDiffuseWithTexture },
	{ TYPE(kModelResource),		"type",					kResourceType },
	{ 0, nullptr, kName }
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

Shockwave3DObject::Shockwave3DObject(const Common::SharedPtr<W3DWorld> &world, Type type, const Common::SharedPtr<W3DItem> &item)
		: ValueObject(typeNames[type]), _world(world), _type(type), _item(item) {
}

Shockwave3DObject::Shockwave3DObject(const Shockwave3DObject &src)
		: ValueObject(src), _world(src._world), _type(src._type), _item(src._item) {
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

Datum Shockwave3DObject::find(const Common::SharedPtr<W3DWorld> &world, Type type, const Datum &id) {
	W3DWorld::List<W3DItem> items = getItems(*world, type);

	int index;
	if (id.type == STRING) {
		index = W3DWorld::find(items, *id.u.s);
	} else {
		index = (id.type == INT || id.type == FLOAT) ? id.asInt() - 1 : -1;
		if (index < 0)
			g_lingo->lingoError("%s: Value out of range", typeNames[type]);
	}

	if (index < 0 || index >= (int)items.size())
		return Datum();
	return Datum(new Shockwave3DObject(world, type, items[index]));
}

Datum Shockwave3DObject::getElement(const Datum &list, const Datum &index) {
	int i = index.asInt() - 1;
	if (list.type == ARRAY || list.type == POINT || list.type == RECT)
		return i >= 0 && i < (int)list.u.farr->arr.size() ? list.u.farr->arr[i] : Datum();

	if (VectorObject *vector = LingoValues::toVector(list))
		if (i >= 0 && i < 3)
			return makeFloat(vector->_vector.getValue(i));

	g_lingo->lingoError("List expected");
	return Datum();
}

Common::String Shockwave3DObject::asString() {
	const char *type = typeNames[_type];
	if (_type >= kListCount)
		return type;
	if (_type == kModelResource && _item->name.equals("DefaultModel"))
		type = "plane";
	return Common::String::format("%s(\"%s\")", type, _item->name.c_str());
}

bool Shockwave3DObject::equals(const AbstractObject *obj) const {
	const Shockwave3DObject *other = dynamic_cast<const Shockwave3DObject *>(obj);
	return other && other->_type == _type && other->_item == _item;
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

const Shockwave3DObject::PropProto *Shockwave3DObject::findProp(const Common::String &propName) const {
	for (const PropProto *p = _props; p->name; p++)
		if ((p->types & (1 << _type)) && propName.equalsIgnoreCase(p->name))
			return p;
	return nullptr;
}

bool Shockwave3DObject::hasProp(const Common::String &propName) {
	return findProp(propName) != nullptr;
}

Datum Shockwave3DObject::getProp(const Common::String &propName) {
	const PropProto *proto = findProp(propName);
	if (!proto)
		return Datum();

	const W3DWorld &w = *_world;
	Datum list = makeList();

	switch (proto->prop) {
	case kName:
		return Datum(_item->name);

	// Nodes
	case kBoundingSphere: {
		// shortcut: only the model itself, add its children once a movie needs them
		Math::Matrix4 matrix = w.getWorldTransform(node());
		int index = W3DWorld::find(w._modelResources, node().resource);
		Math::Vector3d center;
		float radius = 0;
		if (_type == kModel && index >= 0) {
			center = w._modelResources[index]->boundingCenter;
			float scale = 0;
			for (int i = 0; i < 3; i++)
				scale = MAX(scale, Math::Vector3d(matrix(0, i), matrix(1, i), matrix(2, i)).getMagnitude());
			radius = w._modelResources[index]->boundingRadius * scale;
		}
		matrix.transform(&center, true);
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
	case kPointAtOrientation:
		list.u.farr->arr.push_back(makeVector(Math::Vector3d(0, 0, -1)));
		list.u.farr->arr.push_back(makeVector(Math::Vector3d(0, 1, 0)));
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
	case kRootNode:
		return find(_world, kGroup, Datum(Common::String("World")));
	case kYon:
		return makeFloat(node().yon);
	case kClearAtRender:
		return Datum((int)node().clearAtRender);
	case kClearValue:
		return makeColor(node().clearColor.x(), node().clearColor.y(), node().clearColor.z());
	case kFogEnabled:
		return Datum((int)node().fogEnabled);

	case kResourceType:
		return makeSymbol(_item->name.equals("DefaultModel") ? "plane" : "fromFile");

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
	case kTextureProp:
	case kTextureList:
		for (uint i = 0; i < kTextureLayers; i++)
			list.u.farr->arr.push_back(Datum());
		for (auto &it : shader.layers) {
			int index = W3DWorld::find(w._textures, it.texture);
			if (it.index < kTextureLayers && index >= 0)
				list.u.farr->arr[it.index] = makeObject(kTexture, w._textures[index]);
		}
		return proto->prop == kTextureList ? list : getElement(list, Datum(1));
	case kTransparent:
		return Datum((int)shader.transparent);
	case kShaderType:
		return makeSymbol("standard");
	case kUseDiffuseWithTexture:
		return Datum((int)shader.useDiffuseWithTexture);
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

Datum Shockwave3DObject::getPropRef(const Common::String &propName) {
	Datum d = getProp(propName);
	// Director does not do it for the other colors
	if (_type == kLight && LingoValues::toColor(d))
		LingoValues::toColor(d)->setOwner(Datum(this), propName);
	return d;
}

void Shockwave3DObject::setTexture(uint layer, const Datum &value) {
	W3DShader &shader = static_cast<W3DShader &>(*_item);
	const Shockwave3DObject *texture = toObject(value);
	if (value.type != VOID && (!texture || texture->_type != kTexture)) {
		g_lingo->lingoError("Wrong type");
		return;
	}
	if (layer >= kTextureLayers) {
		g_lingo->lingoError("Value out of range");
		return;
	}

	for (uint i = 0; i < shader.layers.size(); i++) {
		if (shader.layers[i].index != layer)
			continue;
		if (texture)
			shader.layers[i].texture = texture->_item->name;
		else
			shader.layers.remove_at(i);
		return;
	}

	if (texture) {
		W3DTextureLayer newLayer;
		newLayer.index = layer;
		newLayer.texture = texture->_item->name;
		shader.layers.push_back(newLayer);
	}
}

void Shockwave3DObject::setPropElement(const Common::String &propName, const Datum &index, const Datum &value) {
	const PropProto *proto = findProp(propName);
	int i = index.asInt() - 1;
	if (proto && proto->prop == kTextureList) {
		setTexture(i, value);
	} else if (proto && proto->prop == kShaderList) {
		const Shockwave3DObject *shader = toObject(value);
		if (!shader || shader->_type != kShader)
			g_lingo->lingoError("Wrong type");
		else if (i < 0 || i >= (int)node().shaders.size())
			g_lingo->lingoError("Value out of range");
		else
			node().shaders[i] = shader->_item->name;
	} else {
		g_lingo->lingoError("%s: '%s' is not a list which can be changed", asString().c_str(), propName.c_str());
	}
}

void Shockwave3DObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	const PropProto *proto = findProp(propName);
	if (!proto)
		return;

	int symbol;
	float number;
	Math::Vector3d vector;

	switch (proto->prop) {
	// Nodes
	case kParent: {
		const Shockwave3DObject *parent = toObject(value);
		if (value.type != VOID && (!parent || !parent->isNode())) {
			g_lingo->lingoError("Wrong type");
			return;
		}
		const W3DNode *ancestor = parent ? &parent->node() : nullptr;
		for (uint i = 0; ancestor && i <= _world->_nodes.size(); i++) {
			if (ancestor == &node()) {
				g_lingo->lingoError("%s cannot be its own parent", asString().c_str());
				return;
			}
			ancestor = _world->getParent(*ancestor);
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

	// Models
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
		if ((symbol = getSymbol(value, projectionNames)) >= 0)
			node().orthographic = symbol;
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

	// Shaders
	case kFlat:
		static_cast<W3DShader &>(*_item).flat = value.asInt() != 0;
		return;
	case kRenderStyle:
		if ((symbol = getSymbol(value, renderStyleNames)) >= 0)
			static_cast<W3DShader &>(*_item).renderStyle = (W3DRenderStyle)symbol;
		return;
	case kTextureProp:
		setTexture(0, value);
		return;
	case kTransparent:
		static_cast<W3DShader &>(*_item).transparent = value.asInt() != 0;
		return;
	case kUseDiffuseWithTexture:
		static_cast<W3DShader &>(*_item).useDiffuseWithTexture = value.asInt() != 0;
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
	Math::Vector3d axes[3] = { xAxis, Math::Vector3d::crossProduct(zAxis, xAxis), zAxis };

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

// count(#child)
static void m_count(int nargs) {
	Datum prop = g_lingo->pop();
	Datum list = prop.type == SYMBOL ? getMe()->getProp(*prop.u.s) : Datum();
	if (list.type == ARRAY) {
		g_lingo->push(Datum((int)list.u.farr->arr.size()));
	} else {
		g_lingo->lingoError("List expected");
		g_lingo->pushVoid();
	}
}

// getProp(#child, 1)
static void m_getProp(int nargs) {
	Datum index = g_lingo->pop();
	Datum prop = g_lingo->pop();
	g_lingo->push(Shockwave3DObject::getElement(getMe()->getProp(prop.asString()), index));
}

// setProp(#shaderList, 1, value)
static void m_setProp(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	getMe()->setPropElement(args[0].asString(), args[1], args[2]);
	g_lingo->pushVoid();
}

static void m_getWorldTransform(int nargs) {
	g_lingo->push(checkNode() ? Datum(new TransformObject(getMe()->world().getWorldTransform(getMe()->node()))) : Datum());
}

static void m_isInWorld(int nargs) {
	bool result = false;
	if (checkNode()) {
		const W3DWorld &world = getMe()->world();
		const W3DNode *node = &getMe()->node();
		for (uint i = 0; node && !result && i <= world._nodes.size(); i++) {
			result = node->name.equalsIgnoreCase("World");
			node = world.getParent(*node);
		}
	}
	g_lingo->push(Datum((int)result));
}

static void m_pointAt(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->pushVoid();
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
	g_lingo->pushVoid();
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

static const MethodProto methods[] = {
	{ "count",				m_count,									1, 1, 850 },
	{ "getProp",			m_getProp,									2, 2, 850 },
	{ "getPropRef",			m_getProp,									2, 2, 850 },
	{ "getWorldTransform",	m_getWorldTransform,						0, 0, 850 },
	{ "isInWorld",			m_isInWorld,								0, 0, 850 },
	{ "pointAt",			m_pointAt,									1, 2, 850 },
	{ "rotate",				m_move<LingoValues::getRotation>,			1, 4, 850 },
	{ "scale",				m_scale,									1, 3, 850 },
	{ "setProp",			m_setProp,									3, 3, 850 },
	{ "translate",			m_move<LingoValues::getTranslation>,		1, 4, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void Shockwave3DObject::initMethods() {
	Object::initMethods(methods);
}

} // End of namespace Director
