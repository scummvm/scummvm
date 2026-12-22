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
#include "common/endian.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"

namespace Director {

namespace Shockwave3DXtra {

// The payload is '3DPR', its size, and the saved properties, all BE32:
//   0: version               4: imageEnabled          8: pausedAtStart
//  12: loop                 16: animationEnabled
//  20: startAnimation, a value: type (3: string), length, and the string
// followed by
//   0: rootLock              4: refLock               8: broadcastProps
//  12: eventsEnabled        16: clickMode            20: directToStage
//  24: regPoint, y first    32: defaultRect: top, left, bottom, right
bool parseXtraData(const Common::Array<byte> &data, Common::Rect &rect, Common::Point &regPoint) {
	const uint32 kValueOffset = 8 + 20;
	if (data.size() < kValueOffset + 8 || READ_BE_UINT32(&data[0]) != MKTAG('3', 'D', 'P', 'R') ||
			READ_BE_UINT32(&data[kValueOffset]) != 3)
		return false;

	uint32 length = READ_BE_UINT32(&data[kValueOffset + 4]);
	if (length > data.size() || data.size() - length < kValueOffset + 8 + 48)
		return false;

	const byte *r = &data[kValueOffset + 8 + length + 32];
	int32 top = READ_BE_INT32(r);
	int32 left = READ_BE_INT32(r + 4);
	int32 bottom = READ_BE_INT32(r + 8);
	int32 right = READ_BE_INT32(r + 12);
	if (top < 0 || left < 0 || bottom <= top || right <= left || bottom > 0x4000 || right > 0x4000)
		return false;

	rect = Common::Rect(left, top, right, bottom);
	regPoint = Common::Point(READ_BE_INT32(r - 4), READ_BE_INT32(r - 8));
	return true;
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new Shockwave3DXtraCastMember(cast, castId, *xtra);
}

} // End of namespace Shockwave3DXtra

Shockwave3DXtraCastMember::Shockwave3DXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId), _world(new W3DWorld()) {
	_type = kCastXtra;

	if (!Shockwave3DXtra::parseXtraData(source.getXtraData(), _initialRect, _regPoint))
		warning("Shockwave3DXtraCastMember: failed to parse %d-byte payload for cast member %d",
				source.getXtraData().size(), castId);
}

Shockwave3DXtraCastMember::Shockwave3DXtraCastMember(Cast *cast, uint16 castId, Shockwave3DXtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_regPoint = source._regPoint;
	_world = Common::SharedPtr<W3DWorld>(new W3DWorld(*source._world));
	_state = source._state;
	_loaded = source._loaded;
	if (cast == source._cast)
		_children = source._children;
}

// '3DEM', the size of the rest, unk (2), and the size of the W3D file which follows
bool Shockwave3DXtraCastMember::loadWorld(const Common::Array<byte> &data) {
	const uint32 kHeaderSize = 16;
	if (data.size() < kHeaderSize || READ_BE_UINT32(&data[0]) != MKTAG('3', 'D', 'E', 'M'))
		return false;

	uint32 size = READ_BE_UINT32(&data[12]);
	if (size > data.size() - kHeaderSize)
		return false;

	// A member without a world is empty, but valid
	return size == 0 || _world->load(&data[kHeaderSize], size);
}

void Shockwave3DXtraCastMember::load() {
	if (_loaded)
		return;

	_state = Shockwave3DXtra::kStateLoaded;

	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D'))
			continue;

		if (!_cast->getArchive()->hasResource(it.tag, it.index)) {
			warning("Shockwave3DXtraCastMember::load(): XMED %d not found", it.index);
			_state = Shockwave3DXtra::kStateError;
			break;
		}

		Common::SeekableReadStreamEndian *r = _cast->getArchive()->getResource(it.tag, it.index);
		Common::Array<byte> data(r->size());
		r->read(data.data(), r->size());
		delete r;

		if (!loadWorld(data)) {
			warning("Shockwave3DXtraCastMember::load(): XMED %d not decoded", it.index);
			_state = Shockwave3DXtra::kStateError;
		}
		break;
	}

	_world->addDefaults();

	debugC(3, kDebugLoading, "Shockwave3DXtraCastMember::load(): member %d: %s", _castId, formatInfo().c_str());

	_loaded = true;
}

void Shockwave3DXtraCastMember::resetWorld() {
	_world = Common::SharedPtr<W3DWorld>(new W3DWorld());
	_loaded = false;
	load();
}

Common::Point Shockwave3DXtraCastMember::getRegistrationOffset(int16 width, int16 height) {
	int fullWidth = MAX<int>(1, _initialRect.width()), fullHeight = MAX<int>(1, _initialRect.height());
	return Common::Point((_regPoint.x * width + fullWidth / 2) / fullWidth, (_regPoint.y * height + fullHeight / 2) / fullHeight);
}

Graphics::MacWidget *Shockwave3DXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	load();

	CameraList cameras = getCameras(*channel);
	if (cameras.empty())
		return nullptr;

	_world->updateMotions(g_system->getMillis());
	Common::Array<W3DNode *> nodes;
	for (auto &camera : cameras)
		nodes.push_back(camera.get());
	Graphics::Surface *picture = _renderer.render(*_world, nodes, bbox.width(), bbox.height());
	if (!picture)
		return nullptr;

	Graphics::MacWindowManager *wm = g_director->_wm;
	Graphics::Surface *converted = picture->convertTo(wm->_pixelformat, nullptr, 0, wm->getPalette(), wm->getPaletteSize(), Graphics::kDitherNaive);
	Graphics::MacWidget *widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, bbox.width(), bbox.height(), wm, false);
	widget->getSurface()->blitFrom(*converted);

	converted->free();
	delete converted;
	picture->free();
	delete picture;
	return widget;
}

bool Shockwave3DXtraCastMember::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("state") || CastMember::hasProp(propName);
}

Datum Shockwave3DXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("state")) {
		load();
		return Datum((int)_state);
	}

	return CastMember::getProp(propName);
}

Datum Shockwave3DXtraCastMember::getField(int field) {
	if (field == kTheCastType || field == kTheType) {
		Datum d(Common::String("shockwave3d"));
		d.type = SYMBOL;
		return d;
	}

	return CastMember::getField(field);
}

static Shockwave3DXtraCastMember *getMe() {
	return static_cast<Shockwave3DXtraCastMember *>(g_lingo->_state->me.u.obj);
}

// member.model(1) or member.model("name")
template<Shockwave3DObject::Type type>
static void m_find(int nargs) {
	g_lingo->push(Shockwave3DObject::find(getMe()->_world, type, g_lingo->pop()));
}

// member.model.count is count(member, #model)
static void m_count(int nargs) {
	Datum prop = g_lingo->pop();
	Shockwave3DObject::Type type = Shockwave3DObject::findList(prop.asString());
	if (type == Shockwave3DObject::kListCount) {
		g_lingo->lingoError("shockwave3d: List expected");
		g_lingo->pushVoid();
		return;
	}
	g_lingo->push(Datum(Shockwave3DObject::getCount(*getMe()->_world, type)));
}

// member.model[1] is getPropRef(member, #model, 1)
static void m_getProp(int nargs) {
	Datum index = g_lingo->pop();
	Common::String prop = g_lingo->pop().asString();
	Shockwave3DObject::Type type = Shockwave3DObject::findList(prop);
	if (type != Shockwave3DObject::kListCount)
		g_lingo->push(Shockwave3DObject::find(getMe()->_world, type, index));
	else
		g_lingo->push(Shockwave3DObject::getElement(getMe()->hasProp(prop) ? getMe()->getProp(prop) : Datum(), index));
}

// member.newModel("name") and so on
template<Shockwave3DObject::Type type>
static void m_new(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->push(Shockwave3DObject::create(getMe()->_world, type, args));
}

template<Shockwave3DObject::Type type>
static void m_delete(int nargs) {
	Datum id = g_lingo->pop();
	g_lingo->push(Datum((int)Shockwave3DObject::remove(*getMe()->_world, type, id)));
}

// member.modelsUnderRay(position, direction, 5, #detailed)
static void m_modelsUnderRay(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const VectorObject *origin = LingoValues::toVector(args[0]), *direction = LingoValues::toVector(args[1]);
	uint count = UINT_MAX;
	bool isDetailed = false;
	Datum result;
	if (!origin || !direction)
		g_lingo->lingoError("Vector expected");
	else if (Shockwave3DObject::getPickOptions(args, 2, count, isDetailed))
		result = Shockwave3DObject::makePicks(getMe()->_world, getMe()->_world->pick(origin->_vector, direction->_vector), count, isDetailed);
	g_lingo->push(result);
}

static void m_resetWorld(int nargs) {
	getMe()->resetWorld();
	g_lingo->pushVoid();
}

static const MethodProto methods[] = {
	{ "camera",			m_find<Shockwave3DObject::kCamera>,			1, 1, 850 },
	{ "count",			m_count,									1, 1, 850 },
	{ "deleteCamera",	m_delete<Shockwave3DObject::kCamera>,		1, 1, 850 },
	{ "deleteGroup",	m_delete<Shockwave3DObject::kGroup>,		1, 1, 850 },
	{ "deleteLight",	m_delete<Shockwave3DObject::kLight>,		1, 1, 850 },
	{ "deleteModel",	m_delete<Shockwave3DObject::kModel>,		1, 1, 850 },
	{ "deleteModelResource", m_delete<Shockwave3DObject::kModelResource>, 1, 1, 850 },
	{ "deleteMotion",	m_delete<Shockwave3DObject::kMotion>,		1, 1, 850 },
	{ "deleteShader",	m_delete<Shockwave3DObject::kShader>,		1, 1, 850 },
	{ "deleteTexture",	m_delete<Shockwave3DObject::kTexture>,		1, 1, 850 },
	{ "getProp",		m_getProp,									2, 2, 850 },
	{ "getPropRef",		m_getProp,									2, 2, 850 },
	{ "group",			m_find<Shockwave3DObject::kGroup>,			1, 1, 850 },
	{ "light",			m_find<Shockwave3DObject::kLight>,			1, 1, 850 },
	{ "model",			m_find<Shockwave3DObject::kModel>,			1, 1, 850 },
	{ "modelResource",	m_find<Shockwave3DObject::kModelResource>,	1, 1, 850 },
	{ "modelsUnderRay",	m_modelsUnderRay,							2, 4, 850 },
	{ "motion",			m_find<Shockwave3DObject::kMotion>,			1, 1, 850 },
	{ "newCamera",		m_new<Shockwave3DObject::kCamera>,			1, 1, 850 },
	{ "newGroup",		m_new<Shockwave3DObject::kGroup>,			1, 1, 850 },
	{ "newLight",		m_new<Shockwave3DObject::kLight>,			1, 2, 850 },
	{ "newModel",		m_new<Shockwave3DObject::kModel>,			1, 2, 850 },
	{ "newModelResource", m_new<Shockwave3DObject::kModelResource>,	2, 3, 850 },
	{ "newShader",		m_new<Shockwave3DObject::kShader>,			2, 2, 850 },
	{ "newTexture",		m_new<Shockwave3DObject::kTexture>,			1, 3, 850 },
	{ "resetWorld",		m_resetWorld,								0, 0, 850 },
	{ "revertToWorldDefaults", m_resetWorld,						0, 0, 850 },
	{ "shader",			m_find<Shockwave3DObject::kShader>,			1, 1, 850 },
	{ "texture",		m_find<Shockwave3DObject::kTexture>,		1, 1, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static Symbol findMethod(const MethodProto *protos, const Common::String &methodName) {
	Symbol sym;
	for (const MethodProto *m = protos; m->name; m++) {
		if (!methodName.equalsIgnoreCase(m->name))
			continue;

		sym.name = new Common::String(m->name);
		sym.type = HBLTIN;
		sym.nargs = m->minArgs;
		sym.maxArgs = m->maxArgs;
		sym.u.bltin = m->func;
		break;
	}
	return sym;
}

Symbol Shockwave3DXtraCastMember::getMethod(const Common::String &methodName) {
	Symbol sym = findMethod(methods, methodName);
	if (sym.type == VOIDSYM)
		return CastMember::getMethod(methodName);

	load();
	sym.target = this;
	return sym;
}

bool Shockwave3DXtraCastMember::hasSpriteProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("camera");
}

Datum Shockwave3DXtraCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	load();
	CameraList cameras = getCameras(*g_director->getCurrentMovie()->getScore()->getChannelById(spriteId));
	return cameras.empty() ? Datum() : makeCamera(cameras[0]);
}

void Shockwave3DXtraCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	load();
	CameraList cameras;
	if (value.type != VOID) {
		cameras.push_back(toCamera(value));
		if (!cameras[0])
			return;
	}
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	setCameras(*channel, cameras);
	if (!cameras.empty())
		cameras[0]->rect = Common::Rect(channel->getWidth(), channel->getHeight());
}

Datum Shockwave3DXtraCastMember::makeCamera(const Common::SharedPtr<W3DNode> &camera) const {
	return Datum(new Shockwave3DObject(_world, Shockwave3DObject::kCamera, camera));
}

Common::SharedPtr<W3DNode> Shockwave3DXtraCastMember::toCamera(const Datum &value) const {
	Shockwave3DObject *obj = value.type == OBJECT ? dynamic_cast<Shockwave3DObject *>(value.u.obj) : nullptr;
	if (obj && obj->isCamera() && &obj->world() == _world.get())
		for (auto &node : _world->_nodes)
			if (node.get() == &obj->node())
				return node;

	g_lingo->lingoError("shockwave3d: Camera expected");
	return Common::SharedPtr<W3DNode>();
}

// The channel keeps a list of camera objects, or VOID for the first camera of
// the world. A list from before resetWorld() is not used any more.
Shockwave3DXtraCastMember::CameraList Shockwave3DXtraCastMember::getCameras(const Channel &channel) const {
	CameraList result;
	bool isDefault = channel._xtraData.type != ARRAY;
	if (!isDefault) {
		for (auto &it : channel._xtraData.u.farr->arr) {
			const Shockwave3DObject *obj = static_cast<const Shockwave3DObject *>(it.u.obj);
			isDefault |= &obj->world() != _world.get();
			for (auto &node : _world->_nodes)
				if (node.get() == &obj->node())
					result.push_back(node);
		}
	}

	if (isDefault) {
		for (auto &node : _world->_nodes) {
			if (node->type == kW3DNodeView) {
				result.push_back(node);
				break;
			}
		}
	}
	return result;
}

void Shockwave3DXtraCastMember::setCameras(Channel &channel, const CameraList &cameras) {
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	for (auto &camera : cameras)
		list.u.farr->arr.push_back(makeCamera(camera));
	channel._xtraData = list;
}

// The sprite is the first argument of its methods
static Shockwave3DXtraCastMember *getSpriteMember(const Datum &sprite, Channel *&channel) {
	channel = g_director->getCurrentMovie()->getScore()->getChannelById(sprite.u.i);
	Shockwave3DXtraCastMember *member = static_cast<Shockwave3DXtraCastMember *>(channel->_sprite->_cast);
	member->load();
	return member;
}

static void m_spriteCamera(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Channel *channel;
	Shockwave3DXtraCastMember *member = getSpriteMember(args[0], channel);
	Shockwave3DXtraCastMember::CameraList cameras = member->getCameras(*channel);

	int index = args[1].type == INT ? args[1].u.i : 0;
	if (index < 1 || index > (int)cameras.size()) {
		g_lingo->lingoError("camera: Value out of range");
		g_lingo->pushVoid();
		return;
	}
	g_lingo->push(member->makeCamera(cameras[index - 1]));
}

static void m_spriteCameraCount(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Channel *channel;
	Shockwave3DXtraCastMember *member = getSpriteMember(args[0], channel);
	g_lingo->push(Datum((int)member->getCameras(*channel).size()));
}

static int findCamera(const Shockwave3DXtraCastMember::CameraList &cameras, const Common::SharedPtr<W3DNode> &camera) {
	for (uint i = 0; i < cameras.size(); i++)
		if (cameras[i] == camera)
			return i;
	return -1;
}

// sprite.addCamera(camera {, index}). A camera is only moved to the front, never
// to the back.
static void m_spriteAddCamera(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->pushVoid();
	Channel *channel;
	Shockwave3DXtraCastMember *member = getSpriteMember(args[0], channel);
	Common::SharedPtr<W3DNode> camera = member->toCamera(args[1]);
	if (!camera)
		return;

	Shockwave3DXtraCastMember::CameraList cameras = member->getCameras(*channel);
	int index = args.size() > 2 ? args[2].asInt() - 1 : -1;
	if (index < 0 || index > (int)cameras.size())
		index = cameras.size();

	int old = findCamera(cameras, camera);
	if (old >= 0 && old <= index)
		return;
	if (old >= 0)
		cameras.remove_at(old);
	cameras.insert_at(index, camera);
	member->setCameras(*channel, cameras);
}

// sprite.deleteCamera(camera or index)
static void m_spriteDeleteCamera(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->pushVoid();
	Channel *channel;
	Shockwave3DXtraCastMember *member = getSpriteMember(args[0], channel);
	Shockwave3DXtraCastMember::CameraList cameras = member->getCameras(*channel);

	int index;
	if (args[1].type == INT) {
		index = args[1].u.i - 1;
	} else {
		Common::SharedPtr<W3DNode> camera = member->toCamera(args[1]);
		if (!camera)
			return;
		index = findCamera(cameras, camera);
	}
	if (index < 0 || index >= (int)cameras.size()) {
		g_lingo->lingoError("deleteCamera: Value out of range");
		return;
	}
	cameras.remove_at(index);
	member->setCameras(*channel, cameras);
}

static const MethodProto spriteMethods[] = {
	{ "addCamera",		m_spriteAddCamera,		2, 3, 850 },
	{ "camera",			m_spriteCamera,			2, 2, 850 },
	{ "cameraCount",	m_spriteCameraCount,	1, 1, 850 },
	{ "deleteCamera",	m_spriteDeleteCamera,	2, 2, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol Shockwave3DXtraCastMember::getSpriteMethod(const Common::String &methodName) {
	return findMethod(spriteMethods, methodName);
}

Common::String Shockwave3DXtraCastMember::formatInfo() {
	return Common::String::format(
		"shockwave3d Xtra: initialRect: %dx%d, state: %d, nodes: %d, models: %d, shaders: %d, textures: %d, lights: %d, motions: %d",
		_initialRect.width(), _initialRect.height(), _state, _world->_nodes.size(), _world->_modelResources.size(),
		_world->_shaders.size(), _world->_textures.size(), _world->_lights.size(), _world->_motions.size());
}

} // End of namespace Director
