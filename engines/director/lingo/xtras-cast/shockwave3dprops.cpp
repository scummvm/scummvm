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
#include "common/memstream.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"

namespace Director {

// The saved properties of a member. Most of them are applied to the world
// whenever it is loaded, and when they are set.

enum PropFormat {
	kPropUnused,	// A number which has no name in Lingo
	kPropBool,
	kPropFloat,
	kPropSymbol,
	kPropString,	// From here on the type is saved with the value
	kPropColor,
	kPropVector
};

static const char *const directionNames[] = {
	"none", "topLeft", "topCenter", "topRight", "middleLeft", "middleCenter", "middleRight", "bottomLeft", "bottomCenter", "bottomRight", nullptr
};
static const char *const textureTypeNames[] = { "none", "default", "member", nullptr };

struct PropProto {
	const char *name;
	PropFormat format;
	const char *const *symbols;
};

// In the order in which they are saved, after the version
static const PropProto propProtos[] = {
	{ "imageEnabled",		kPropUnused, nullptr },
	{ "pausedAtStart",		kPropBool, nullptr },
	{ "loop",				kPropBool, nullptr },
	{ "animationEnabled",	kPropBool, nullptr },
	{ "startAnimation",		kPropString, nullptr },
	{ "rootLock",			kPropBool, nullptr },
	{ "refLock",			kPropUnused, nullptr },
	{ "broadcastProps",		kPropUnused, nullptr },
	{ "eventsEnabled",		kPropUnused, nullptr },
	{ "clickMode",			kPropUnused, nullptr },
	{ "directToStage",		kPropBool, nullptr },
	{ "regPoint y",			kPropUnused, nullptr },
	{ "regPoint x",			kPropUnused, nullptr },
	{ "defaultRect top",	kPropUnused, nullptr },
	{ "defaultRect left",	kPropUnused, nullptr },
	{ "defaultRect bottom",	kPropUnused, nullptr },
	{ "defaultRect right",	kPropUnused, nullptr },
	{ "preload",			kPropBool, nullptr },
	{ "bufferSize",			kPropUnused, nullptr },
	{ "streamMode",			kPropUnused, nullptr },
	{ "activeModel",		kPropString, nullptr },
	{ "modelScale",			kPropUnused, nullptr },
	{ "modelPosition",		kPropVector, nullptr },
	{ "modelRotation",		kPropVector, nullptr },
	{ "diffuseColor",		kPropColor, nullptr },
	{ "bgColor",			kPropColor, nullptr },
	{ "ambientColor",		kPropColor, nullptr },
	{ "specularColor",		kPropColor, nullptr },
	{ "reflectivity",		kPropFloat, nullptr },
	{ "directionalColor",	kPropColor, nullptr },
	{ "directionalPreset",	kPropSymbol, directionNames },
	{ "textureMember",		kPropString, nullptr },
	{ "defaultCamera",		kPropString, nullptr },
	{ "cameraPosition",		kPropVector, nullptr },
	{ "cameraRotation",		kPropVector, nullptr },
	{ "preferredRenderer",	kPropUnused, nullptr },
	{ "textureType",		kPropSymbol, textureTypeNames },
	{ nullptr,				kPropUnused, nullptr }
};

static const PropProto *findProp(const Common::String &name) {
	for (const PropProto *p = propProtos; p->name; p++)
		if (name.equalsIgnoreCase(p->name))
			return p;
	return nullptr;
}

static bool isPublic(const Common::String &name) {
	const PropProto *proto = findProp(name);
	return proto && proto->format != kPropUnused && !name.hasPrefixIgnoreCase("model") && !name.equalsIgnoreCase("activeModel") && !name.equalsIgnoreCase("defaultCamera");
}

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

// Those of a new member
void Shockwave3DXtraCastMember::setDefaultProps() {
	for (const PropProto *p = propProtos; p->name; p++) {
		if (p->format == kPropBool)
			_props[p->name] = Datum(0);
		else if (p->format == kPropString)
			_props[p->name] = Datum(Common::String());
		else if (p->format == kPropFloat)
			_props[p->name] = Datum(0.0);
		else if (p->format == kPropVector)
			_props[p->name] = Datum(new VectorObject(Math::Vector3d()));
		else if (p->format == kPropColor)
			_props[p->name] = Datum(new ColorObject(255, 255, 255));
	}

	for (const char *name : { "loop", "animationEnabled", "directToStage", "preload" })
		_props[name] = Datum(1);
	for (const char *name : { "bgColor", "ambientColor" })
		_props[name] = Datum(new ColorObject(0, 0, 0));

	_props["directionalPreset"] = makeSymbol("topCenter");
	_props["textureType"] = makeSymbol("default");
	_props["startAnimation"] = Datum(Common::String("Default"));
	_props["textureMember"] = Datum(Common::String("NoTexture"));
	_props["cameraPosition"] = Datum(new VectorObject(Math::Vector3d(0, 0, 250)));
	_regPoint = Common::Point(160, 120);
	_initialRect = Common::Rect(320, 240);
}

// '3DPR' and its size are before this
bool Shockwave3DXtraCastMember::readProps(const Common::Array<byte> &data) {
	enum {
		kTypeNone = 0, kTypeString = 3, kTypeColor = 0x12, kTypeVector = 0x16
	};
	if (data.size() < 8 || READ_BE_UINT32(&data[0]) != MKTAG('3', 'D', 'P', 'R'))
		return false;

	Common::MemoryReadStream stream(&data[8], data.size() - 8);
	stream.readUint32BE();	// Version
	int32 numbers[ARRAYSIZE(propProtos)] = {};
	for (int i = 0; propProtos[i].name; i++) {
		const PropProto &proto = propProtos[i];
		Datum value;

		if (proto.format < kPropString) {
			const uint32 number = stream.readUint32BE();
			numbers[i] = (int32)number;

			switch (proto.format) {
			case kPropBool:
				value = Datum((int)(number != 0));
				break;

			case kPropFloat: {
				union {
					uint32 bits;
					float f;
				} u;

				u.bits = number;
				value = Datum((double)u.f);
				break;
			}

			case kPropSymbol: {
				uint count = 0;
				while (proto.symbols[count])
					count++;
				value = makeSymbol(proto.symbols[number < count ? number : 0]);
				break;
			}

			default:
				break;
			}
		} else {
			const uint32 type = stream.readUint32BE();
			if (type == kTypeString) {
				const uint32 length = stream.readUint32BE();
				if (length > stream.size() - stream.pos())
					return false;

				value = Datum(stream.readString(0, length));
			} else if (type == kTypeColor) {
				byte rgb[3];
				for (byte &c : rgb)
					c = stream.readUint32BE();
				value = Datum(new ColorObject(rgb[0], rgb[1], rgb[2]));
			} else if (type == kTypeVector) {
				float xyz[4];
				for (float &f : xyz)
					f = stream.readFloatBE();
				value = Datum(new VectorObject(Math::Vector3d(xyz[0], xyz[1], xyz[2])));
			} else if (type != kTypeNone) {
				return false;
			}
		}

		if (stream.err() || stream.eos())
			return false;

		_props[proto.name] = value;
	}

	const int32 *n = numbers;
	while (!Common::String(propProtos[n - numbers].name).equals("regPoint y"))
		n++;
	const int32 top = n[2], left = n[3], bottom = n[4], right = n[5];
	if (top < 0 || left < 0 || bottom <= top || right <= left || bottom > 0x4000 || right > 0x4000)
		return false;

	_regPoint = Common::Point(n[1], n[0]);
	_initialRect = Common::Rect(left, top, right, bottom);

	return true;
}

static W3DNode *findNode(W3DWorld &world, const char *name, W3DNodeType type) {
	const int index = W3DWorld::find(world._nodes, name);
	return index >= 0 && world._nodes[index]->type == type ? world._nodes[index].get() : nullptr;
}

static void setColor(Math::Vector3d &result, const Datum &value) {
	byte r, g, b;
	if (const ColorObject *color = LingoValues::toColor(value)) {
		color->getRGB(r, g, b);
		result.set(r / 255.0f, g / 255.0f, b / 255.0f);
	}
}

void Shockwave3DXtraCastMember::setCameraBackColor(W3DNode &camera, const Datum &color) {
	setColor(camera.clearColor, color);
}

static Datum makeColor(const float *rgb) {
	byte c[3];
	for (int i = 0; i < 3; i++)
		c[i] = (byte)(CLIP<float>(rgb[i], 0, 1) * 255 + 0.5f);
	return Datum(new ColorObject(c[0], c[1], c[2]));
}

// These belong to the shader which is first in every world
static bool isShaderProp(const Common::String &name) {
	return name == "diffuseColor" || name == "specularColor" || name == "reflectivity" || name == "textureType" || name == "textureMember";
}

void Shockwave3DXtraCastMember::applyShaderProp(const Common::String &name) {
	if (_world->_shaders.empty())
		return;
	const Common::SharedPtr<W3DShader> shader = _world->_shaders[0];
	const Datum value = _props[name];

	if (name.hasPrefix("texture")) {
		const Common::String type = _props["textureType"].asString();
		Datum texture;
		if (type.equalsIgnoreCase("default")) {
			texture = Shockwave3DObject::find(_world, Shockwave3DObject::kTexture, Datum(_worldTexture));
		} else if (type.equalsIgnoreCase("member")) {
			const Common::String memberName = _props["textureMember"].asString();
			const CastMemberID id = g_director->getCurrentMovie()->getCastMemberIDByName(memberName);
			if (id.member <= 0) {
				warning("Shockwave3DXtraCastMember: no texture member '%s'", memberName.c_str());
				return;
			}

			Shockwave3DObject::remove(*_world, Shockwave3DObject::kTexture, Datum(memberName));
			Common::Array<Datum> args;
			args.push_back(Datum(memberName));
			args.push_back(makeSymbol("fromCastMember"));
			args.push_back(Datum(id));
			texture = Shockwave3DObject::create(_world, Shockwave3DObject::kTexture, args);
		}

		Shockwave3DObject(_world, Shockwave3DObject::kShader, shader).setProp("texture", texture);
		return;
	}

	W3DMaterial *material = _world->getMaterial(*shader);
	if (!material)
		return;

	Math::Vector3d color;
	setColor(color, value);

	if (name == "diffuseColor")
		material->diffuse = Math::Vector4d(color.x(), color.y(), color.z(), material->diffuse.w());
	else if (name == "specularColor")
		material->specular = Math::Vector4d(color.x(), color.y(), color.z(), material->specular.w());
	else
		material->reflectivity = value.asFloat() / 100;
}

W3DNode *Shockwave3DXtraCastMember::getOwnLight(const char *name, const char *type) {
	if (!findNode(*_world, name, kW3DNodeLight)) {
		Common::Array<Datum> args;
		args.push_back(Datum(Common::String(name)));
		args.push_back(makeSymbol(type));
		Shockwave3DObject::create(_world, Shockwave3DObject::kLight, args);
	}
	return findNode(*_world, name, kW3DNodeLight);
}

void Shockwave3DXtraCastMember::setLightColor(const W3DNode &node, const Datum &color) {
	const int index = W3DWorld::find(_world->_lights, node.resource);
	if (index >= 0)
		setColor(_world->_lights[index]->color, color);
}

void Shockwave3DXtraCastMember::applyDirectionalPreset() {
	const char *const kName = "UIDirectional";
	const Common::String preset = _props["directionalPreset"].asString();
	int direction = 0;
	for (int i = 0; directionNames[i]; i++)
		if (preset.equalsIgnoreCase(directionNames[i]))
			direction = i;
	if (direction == 0) {
		Shockwave3DObject::remove(*_world, Shockwave3DObject::kLight, Datum(Common::String(kName)));
		return;
	}

	const W3DNode *camera = findNode(*_world, "DefaultView", kW3DNodeView);
	W3DNode *light = getOwnLight(kName, "directional");
	if (!light || !camera)
		return;
	setLightColor(*light, _props["directionalColor"]);

	// It is moved around the world together with the camera
	const float kAngle = 45;
	Math::Matrix4 aboutX, aboutY;
	aboutX.buildAroundX(Math::Angle(kAngle * ((direction - 1) / 3 - 1)));
	aboutY.buildAroundY(Math::Angle(kAngle * ((direction - 1) % 3 - 1)));
	light->transform = aboutX * aboutY * camera->transform;
}

void Shockwave3DXtraCastMember::applyProp(const Common::String &name) {
	const Datum &value = _props[name];
	if (value.type == VOID)
		return;

	if (isShaderProp(name)) {
		applyShaderProp(name);
	} else if (name == "loop" || name == "rootLock") {
		const bool isOn = value.asInt() != 0;
		for (auto &node : _world->_nodes) {
			for (W3DMotionPlayer *player : { &node->keyframePlayer, &node->bonesPlayer }) {
				if (name == "rootLock")
					player->rootLock = isOn;
				else if (!player->playList.empty())
					player->playList[0].loop = isOn;
			}
		}
	} else if (name == "animationEnabled") {
		_world->_isAnimationEnabled = value.asInt() != 0;
	} else if (name == "bgColor") {
		for (auto &node : _world->_nodes)
			if (node->type == kW3DNodeView)
				setCameraBackColor(*node, value);

		_spriteProps.erase("bgColor");
	} else if (name == "ambientColor") {
		if (const W3DNode *light = getOwnLight("UIAmbient", "ambient"))
			setLightColor(*light, value);
	} else if (name == "directionalPreset") {
		applyDirectionalPreset();
	} else if (name == "directionalColor") {
		if (const W3DNode *light = findNode(*_world, "UIDirectional", kW3DNodeLight))
			setLightColor(*light, value);
	} else if (name == "cameraPosition" || name == "cameraRotation") {
		if (W3DNode *camera = findNode(*_world, "DefaultView", kW3DNodeView)) {
			TransformObject transform(camera->transform);
			transform.setProp(name == "cameraPosition" ? "position" : "rotation", value);
			camera->transform = transform.matrix();
		}

		if (!_props["directionalPreset"].asString().equalsIgnoreCase("none"))
			applyDirectionalPreset();
	}
}

// What the world has without the properties of the member
void Shockwave3DXtraCastMember::readWorldProps() {
	_worldProps = _props;

	if (W3DNode *camera = findNode(*_world, "DefaultView", kW3DNodeView)) {
		TransformObject transform(camera->transform);
		_worldProps["cameraPosition"] = transform.getProp("position");
		_worldProps["cameraRotation"] = transform.getProp("rotation");
		_worldProps["bgColor"] = makeColor(camera->clearColor.getData());
	}

	if (W3DNode *light = findNode(*_world, "UIAmbient", kW3DNodeLight)) {
		const int index = W3DWorld::find(_world->_lights, light->resource);
		if (index >= 0)
			_worldProps["ambientColor"] = makeColor(_world->_lights[index]->color.getData());
	}

	_worldTexture.clear();

	if (!_world->_shaders.empty()) {
		const W3DShader &shader = *_world->_shaders[0];
		if (const W3DMaterial *material = _world->getMaterial(shader)) {
			_worldProps["diffuseColor"] = makeColor(material->diffuse.getData());
			_worldProps["specularColor"] = makeColor(material->specular.getData());
			_worldProps["reflectivity"] = Datum((double)material->reflectivity * 100);
		}

		if (!shader.layers.empty())
			_worldTexture = shader.layers[0].texture;
	}

	_worldProps["textureType"] = makeSymbol("default");
	_worldProps["directionalPreset"] = makeSymbol("none");
}

// Setting the camera to where it is would only add rounding errors
static bool isSameVector(const Datum &a, const Datum &b) {
	const VectorObject *first = LingoValues::toVector(a), *second = LingoValues::toVector(b);
	return first && second && (first->_vector - second->_vector).getMagnitude() <= 1e-5f * MAX(1.0f, first->_vector.getMagnitude());
}

void Shockwave3DXtraCastMember::applyProps() {
	for (const PropProto *p = propProtos; p->name; p++)
		if (isPublic(p->name) && !Common::String(p->name).hasPrefix("texture") && !isSameVector(_props[p->name], _worldProps[p->name]))
			applyProp(p->name);
	if (!_props["textureType"].asString().equalsIgnoreCase("default"))
		applyProp("textureType");
}

void Shockwave3DXtraCastMember::revertToWorldDefaults() {
	static const char *const names[] = {
		"cameraPosition", "cameraRotation", "diffuseColor", "bgColor", "ambientColor", "specularColor", "reflectivity",
		"textureType", "directionalPreset", "directionalColor"
	};

	load();
	for (auto &name : names) {
		_props[name] = _worldProps[name];
		applyProp(name);
	}
}

bool Shockwave3DXtraCastMember::isWorldProp(const Common::String &propName) {
	return isPublic(propName);
}

bool Shockwave3DXtraCastMember::hasProp(const Common::String &propName) {
	static const char *const names[] = {
		"bytesStreamed", "currentAnimations", "defaultRect", "duration", "image", "linked", "pathName", "percentStreamed", "regPoint", "state", "streamSize", "userData"
	};
	for (auto &name : names)
		if (propName.equalsIgnoreCase(name))
			return true;
	return isPublic(propName) || CastMember::hasProp(propName);
}

Datum Shockwave3DXtraCastMember::getProp(const Common::String &propName) {
	if (isPublic(propName)) {
		load();
		const Datum value = _props[findProp(propName)->name];

		// A change of the result has no effect
		if (const ColorObject *color = LingoValues::toColor(value))
			return Datum(new ColorObject(*color));
		if (const VectorObject *vector = LingoValues::toVector(value))
			return Datum(new VectorObject(*vector));

		return value;
	}

	if (propName.equalsIgnoreCase("state")) {
		load();
		return Datum((int)_state);
	}

	if (propName.equalsIgnoreCase("bytesStreamed") || propName.equalsIgnoreCase("streamSize")) {
		load();
		return Datum((int)_streamSize);
	}

	if (propName.equalsIgnoreCase("percentStreamed"))
		return Datum(100);

	if (propName.equalsIgnoreCase("image")) {
		// shortcut: a copy, in Director it follows the changes of the world
		Graphics::Surface *picture = getRGBImage();
		if (!picture)
			return Datum();

		ImageObject *image = new ImageObject(*picture);
		image->setAlpha(255);
		image->setUseAlpha(false);
		picture->free();
		delete picture;
		return Datum(image);
	}

	if (propName.equalsIgnoreCase("defaultRect"))
		return Datum(_initialRect);
	if (propName.equalsIgnoreCase("regPoint"))
		return Datum(_regPoint);
	if (propName.equalsIgnoreCase("linked") || propName.equalsIgnoreCase("duration"))
		return Datum(0);
	if (propName.equalsIgnoreCase("pathName"))
		return Datum(Common::String());
	if (propName.equalsIgnoreCase("userData") || propName.equalsIgnoreCase("currentAnimations"))
		return Datum();

	return CastMember::getProp(propName);
}

void Shockwave3DXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("defaultRect") && value.type == RECT) {
		_initialRect = Common::Rect(value.u.farr->arr[0].asInt(), value.u.farr->arr[1].asInt(), value.u.farr->arr[2].asInt(), value.u.farr->arr[3].asInt());
		return;
	}

	if (propName.equalsIgnoreCase("regPoint") && value.type == POINT) {
		_regPoint = value.asPoint();
		return;
	}

	if (!isPublic(propName)) {
		CastMember::setProp(propName, value, force);
		return;
	}

	load();
	const PropProto *proto = findProp(propName);
	Datum converted = value;
	switch (proto->format) {
	case kPropBool:
		converted = Datum((int)(value.asInt() != 0));
		break;

	case kPropFloat:
		converted = Datum(value.asFloat());
		break;

	case kPropString:
		converted = Datum(value.asString());
		break;

	case kPropColor:
		if (const ColorObject *color = LingoValues::toColor(value)) {
			converted = Datum(new ColorObject(*color));
		} else {
			g_lingo->lingoError("Color expected");
			return;
		}
		break;

	case kPropVector:
		if (const VectorObject *vector = LingoValues::toVector(value)) {
			converted = Datum(new VectorObject(*vector));
		} else {
			g_lingo->lingoError("Vector expected");
			return;
		}
		break;

	case kPropSymbol: {
		bool isKnown = false;
		for (int i = 0; proto->symbols[i]; i++)
			isKnown |= value.type == SYMBOL && value.u.s->equalsIgnoreCase(proto->symbols[i]);
		if (!isKnown) {
			g_lingo->lingoError("Wrong type");
			return;
		}
		break;
	}

	default:
		break;
	}

	_props[proto->name] = converted;
	applyProp(proto->name);
}

} // End of namespace Director
