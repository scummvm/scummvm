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
#include "common/macresman.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/shockwave3devents.h"
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dservices.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#include "director/lingo/xtras-cast/textxtra.h"

namespace Director {

namespace Shockwave3DXtra {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new Shockwave3DXtraCastMember(cast, castId, *xtra);
}

} // End of namespace Shockwave3DXtra

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

Shockwave3DXtraCastMember::Shockwave3DXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId), _world(new W3DWorld()) {
	_type = kCastXtra;
	_spriteProps["antiAliasingEnabled"] = Datum(0);
	_spriteProps["antiAliasingMode"] = makeSymbol("default");
	// These are kept, but have no effect
	_spriteProps["targetFrameRate"] = Datum(30.0);
	_spriteProps["useTargetFrameRate"] = Datum(0);

	if (source.getXtraData().empty())
		setDefaultProps();
	else if (!readProps(source.getXtraData()))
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
	_props = source._props;
	_spriteProps = source._spriteProps;
	_worldProps = source._worldProps;
	_worldTexture = source._worldTexture;
	_streamSize = source._streamSize;
	_loaded = source._loaded;
	if (cast == source._cast)
		_children = source._children;
}

Shockwave3DXtraCastMember *Shockwave3DXtraCastMember::from(CastMember *member) {
	if (TextXtraCastMember *text = dynamic_cast<TextXtraCastMember *>(member))
		return text->get3DMember();
	return dynamic_cast<Shockwave3DXtraCastMember *>(member);
}

// '3DEM', the size of the rest, unk (2), and the size of the W3D file which follows
bool Shockwave3DXtraCastMember::loadWorld(const Common::Array<byte> &data) {
	const uint32 kHeaderSize = 16;
	if (data.size() < kHeaderSize || READ_BE_UINT32(&data[0]) != MKTAG('3', 'D', 'E', 'M'))
		return false;

	uint32 size = READ_BE_UINT32(&data[12]);
	if (size > data.size() - kHeaderSize)
		return false;

	_streamSize = size;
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
	readWorldProps();
	applyProps();

	_loaded = true;
	debugC(3, kDebugLoading, "Shockwave3DXtraCastMember::load(): member %d: %s", _castId, formatInfo().c_str());
}

void Shockwave3DXtraCastMember::resetWorld() {
	W3DEvents::removeAll(*_world);
	_world->_isReplaced = true;
	_world = Common::SharedPtr<W3DWorld>(new W3DWorld());
	_loaded = false;
	load();

	// Director creates its own lights last here
	Shockwave3DObject::remove(*_world, Shockwave3DObject::kLight, Datum(Common::String("UIAmbient")));
	Shockwave3DObject::remove(*_world, Shockwave3DObject::kLight, Datum(Common::String("UIDirectional")));
	applyProp("ambientColor");
	applyProp("directionalPreset");
}

void Shockwave3DXtraCastMember::loadFile(const Common::String &fileName, bool isReplaced, bool hasUniqueNames) {
	load();
	if (_state == Shockwave3DXtra::kStateUnloaded) {
		// It stays like this after a missing file
		g_lingo->lingoError("loadFile: The member is not loaded");
		return;
	}

	if (isReplaced) {
		W3DEvents::removeAll(*_world);
		_world->_isReplaced = true;
		_world = Common::SharedPtr<W3DWorld>(new W3DWorld());
		_world->addDefaults();
		readWorldProps();
		applyProps();
	}

	const Common::Path path = findPath(fileName);
	Common::ScopedPtr<Common::SeekableReadStream> stream(path.empty() ? nullptr : Common::MacResManager::openFileOrDataFork(path));
	if (!stream) {
		_state = Shockwave3DXtra::kStateUnloaded;
		g_lingo->lingoError("File not found: %s", fileName.c_str());
		return;
	}

	Common::Array<byte> data(stream->size());
	const bool isRead = stream->read(data.data(), data.size()) == data.size();
	_state = isRead && _world->merge(data.data(), data.size(), hasUniqueNames) ? Shockwave3DXtra::kStateLoaded : Shockwave3DXtra::kStateError;
	if (_state == Shockwave3DXtra::kStateError)
		warning("Shockwave3DXtraCastMember::loadFile(): %s not decoded", fileName.c_str());
}

Common::Point Shockwave3DXtraCastMember::getRegistrationOffset(int16 width, int16 height) {
	int fullWidth = MAX<int>(1, _initialRect.width()), fullHeight = MAX<int>(1, _initialRect.height());
	return Common::Point((_regPoint.x * width + fullWidth / 2) / fullWidth, (_regPoint.y * height + fullHeight / 2) / fullHeight);
}

Shockwave3DXtraCastMember::~Shockwave3DXtraCastMember() {
	W3DEvents::removeAll(*_world);	// They may refer to the world
	_world->_isReplaced = true;
}

void Shockwave3DXtraCastMember::runEvents() {
	if (!_loaded)
		return;
	const Common::SharedPtr<W3DWorld> world = _world;	// It may be reset
	world->updateMotions(g_system->getMillis());
	W3DEvents::run(world);
}

bool Shockwave3DXtraCastMember::prepareRenderer(const CameraList &cameras) {
	_world->updateMotions(g_system->getMillis());
	const Common::String format = RendererServicesObject::get()->getTextureRenderFormat();
	for (auto &camera : cameras) {
		if (camera.world != _world)
			camera.world->updateMotions(g_system->getMillis());
		for (auto &texture : camera.world->_textures)
			texture->setDefaultFormat(format);
	}

	if (!_renderer)
		_renderer.reset(W3DRenderer::create(debugChannelSet(-1, kDebugOpenGL)));

	return _renderer.get() != nullptr;
}

void Shockwave3DXtraCastMember::renderToTexture(const W3DView &view, W3DTexture &texture) {
	if (prepareRenderer(CameraList(1, view)))
		_renderer->renderToTexture(view, texture);
}

Graphics::Surface *Shockwave3DXtraCastMember::render(const CameraList &cameras, int width, int height, bool isScaled, bool isAntiAliased) {
	if (!prepareRenderer(cameras))
		return nullptr;
	return _renderer->render(cameras, width, height, isScaled, isAntiAliased);
}

Graphics::Surface *Shockwave3DXtraCastMember::getRGBImage() {
	load();

	const auto cameras = getDefaultCameras();
	if (_world && !cameras.empty() && !_world->getRootNode(*cameras[0].camera))	// Director has none too
		return nullptr;

	Graphics::Surface *picture = render(cameras, _initialRect.width(), _initialRect.height(), true);
	if (picture && picture->format != Graphics::PixelFormat::createFormatRGBA32())
		picture->convertToInPlace(Graphics::PixelFormat::createFormatRGBA32());
	return picture;
}

// Renders over black and over white. The more they differ, the more is visible of what is behind the sprite
Graphics::Surface *Shockwave3DXtraCastMember::renderTransparent(const CameraList &cameras, Graphics::ManagedSurface &mask, bool isAntiAliased) {
	Common::Array<Math::Vector3d> colors;
	for (auto &view : cameras)
		colors.push_back(view.camera->clearColor);

	Graphics::Surface *pictures[2];
	for (int i = 0; i < 2; i++) {
		for (auto &view : cameras)
			view.camera->clearColor = Math::Vector3d(i, i, i);
		pictures[i] = render(cameras, mask.w, mask.h, false, isAntiAliased);
	}

	for (uint i = 0; i < cameras.size(); i++)
		cameras[i].camera->clearColor = colors[i];

	Graphics::Surface *result = pictures[0], *white = pictures[1];
	if (result && white) {
		for (int y = 0; y < mask.h; y++) {
			for (int x = 0; x < mask.w; x++) {
				byte r, g, b, r2, g2, b2;
				result->format.colorToRGB(result->getPixel(x, y), r, g, b);
				white->format.colorToRGB(white->getPixel(x, y), r2, g2, b2);

				// shortcut: one value for all colors, those of textures which multiply the background differ
				const int alpha = CLIP(255 - (r2 - r + g2 - g + b2 - b) / 3, 0, 255);
				mask.setPixel(x, y, alpha);
				if (alpha > 0 && alpha < 255)
					result->setPixel(x, y, result->format.RGBToColor(MIN(r * 255 / alpha, 255), MIN(g * 255 / alpha, 255), MIN(b * 255 / alpha, 255)));
			}
		}
	}

	if (white) {
		white->free();
		delete white;
	}

	return result;
}

// The first camera of a new sprite clears with the color of the member, whatever it had before
void Shockwave3DXtraCastMember::startSprite(Channel *channel) {
	if (channel->_xtraState)
		return;
	channel->_xtraState.reset(new XtraSpriteState());
	if (!_loaded)
		return;	// Loading sets the same color

	const CameraList cameras = getCameras(*channel);
	if (!cameras.empty())
		setCameraBackColor(*cameras[0].camera, _props["bgColor"]);
	setModified(true);
}

Graphics::MacWidget *Shockwave3DXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	load();

	// Copy and all other inks draw the background, too
	const InkType ink = channel->_sprite->_ink;
	const bool isTransparent = (ink == kInkTypeTransparent || ink == kInkTypeBackgndTrans || ink == kInkTypeBlend) &&
			!channel->_sprite->_cast->isDirectToStage();
	const bool isAntiAliased = _spriteProps["antiAliasingEnabled"].asInt() != 0;
	Common::ScopedPtr<XtraWidget> widget(new XtraWidget(bbox));
	widget->_ink = ink;
	widget->_ignoresBlend = true;
	if (isTransparent)
		widget->createMask();

	Graphics::Surface *picture = isTransparent ? renderTransparent(getCameras(*channel), *widget->_mask, isAntiAliased) :
			render(getCameras(*channel), bbox.width(), bbox.height(), false, isAntiAliased);
	if (!picture)
		return nullptr;

	Graphics::MacWindowManager *wm = g_director->_wm;
	Graphics::Surface *converted = picture->convertTo(wm->_pixelformat, nullptr, 0, wm->getPalette(), wm->getPaletteSize(), Graphics::kDitherNaive);
	widget->getSurface()->blitFrom(*converted);

	converted->free();
	delete converted;
	picture->free();
	delete picture;
	return widget.release();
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

// member.modelCount() and so on
template<Shockwave3DObject::Type type>
static void m_getCount(int nargs) {
	g_lingo->dropStack(nargs);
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
	Shockwave3DObject::PickOptions options;
	Datum result;
	if (!origin || !direction)
		g_lingo->lingoError("Vector expected");
	else if (Shockwave3DObject::getPickOptions(args, 2, options))
		result = Shockwave3DObject::makePicks(getMe()->_world, getMe()->_world->pick(origin->_vector, direction->_vector), options);

	g_lingo->push(result);
}

// member.loadFile("name", isReplaced = TRUE, hasUniqueNames = FALSE)
static void m_loadFile(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	getMe()->loadFile(args[0].asString(), args.size() < 2 || args[1].asInt(), args.size() > 2 && args[2].asInt());
	g_lingo->pushVoid();
}

// member.cloneModelFromCastmember("new name", "name", member)
template<Shockwave3DObject::Type type>
static void m_cloneFrom(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Datum result;
	if (args[0].type != STRING || args[1].type != STRING) {
		g_lingo->lingoError("Value out of range");
	} else if (!args[2].isCastRef()) {
		g_lingo->lingoError("Cast member expected");
	} else {
		Shockwave3DXtraCastMember *member = Shockwave3DXtraCastMember::from(g_director->getCurrentMovie()->getCastMember(*args[2].u.cast));
		if (member) {
			member->load();
			result = Shockwave3DObject::cloneFrom(getMe()->_world, type, args[0].asString(), *member->_world, args[1].asString());
		} else {
			g_lingo->lingoError("Invalid parameter");
		}
	}

	g_lingo->push(result);
}

static void m_resetWorld(int nargs) {
	getMe()->resetWorld();
	g_lingo->pushVoid();
}

static void m_revertToWorldDefaults(int nargs) {
	getMe()->revertToWorldDefaults();
	g_lingo->pushVoid();
}

static void m_registerForEvent(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->push(Datum((int)W3DEvents::add(*getMe()->_world, nullptr, args)));
}

static void m_sendEvent(int nargs) {
	Datum event = g_lingo->pop();
	if (event.type != SYMBOL)
		g_lingo->lingoError("Symbol expected");
	else if (!W3DEvents::send(*getMe()->_world, *event.u.s))
		g_lingo->lingoError("Error: There is no handler for the event '%s'", event.u.s->c_str());
	g_lingo->pushVoid();
}

static void m_unregisterAllEvents(int nargs) {
	W3DEvents::removeAll(*getMe()->_world);
	g_lingo->pushVoid();
}

static const MethodProto methods[] = {
	{ "camera",			m_find<Shockwave3DObject::kCamera>,			1, 1, 850 },
	{ "cameraCount",	m_getCount<Shockwave3DObject::kCamera>,		-1, 0, 850 },
	{ "cloneModelFromCastmember", m_cloneFrom<Shockwave3DObject::kModel>, 3, 3, 850 },
	{ "cloneMotionFromCastmember", m_cloneFrom<Shockwave3DObject::kMotion>, 3, 3, 850 },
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
	{ "groupCount",		m_getCount<Shockwave3DObject::kGroup>,		-1, 0, 850 },
	{ "light",			m_find<Shockwave3DObject::kLight>,			1, 1, 850 },
	{ "lightCount",		m_getCount<Shockwave3DObject::kLight>,		-1, 0, 850 },
	{ "loadFile",		m_loadFile,									1, 3, 850 },
	{ "model",			m_find<Shockwave3DObject::kModel>,			1, 1, 850 },
	{ "modelCount",		m_getCount<Shockwave3DObject::kModel>,		-1, 0, 850 },
	{ "modelResource",	m_find<Shockwave3DObject::kModelResource>,	1, 1, 850 },
	{ "modelResourceCount", m_getCount<Shockwave3DObject::kModelResource>,	-1, 0, 850 },
	{ "modelsUnderRay",	m_modelsUnderRay,							2, 5, 850 },
	{ "motion",			m_find<Shockwave3DObject::kMotion>,			1, 1, 850 },
	{ "motionCount",	m_getCount<Shockwave3DObject::kMotion>,		-1, 0, 850 },
	{ "newCamera",		m_new<Shockwave3DObject::kCamera>,			1, 1, 850 },
	{ "newGroup",		m_new<Shockwave3DObject::kGroup>,			1, 1, 850 },
	{ "newLight",		m_new<Shockwave3DObject::kLight>,			1, 2, 850 },
	{ "newMesh",		m_new<Shockwave3DObject::kMesh>,			1, 13, 850 },
	{ "newModel",		m_new<Shockwave3DObject::kModel>,			1, 2, 850 },
	{ "newModelResource", m_new<Shockwave3DObject::kModelResource>,	2, 3, 850 },
	{ "newMotion",		m_new<Shockwave3DObject::kMotion>,			1, 1, 850 },
	{ "newShader",		m_new<Shockwave3DObject::kShader>,			2, 2, 850 },
	{ "newTexture",		m_new<Shockwave3DObject::kTexture>,			1, 4, 850 },
	{ "registerForEvent", m_registerForEvent,						3, 6, 850 },
	{ "resetWorld",		m_resetWorld,								0, 0, 850 },
	{ "revertToWorldDefaults", m_revertToWorldDefaults,			0, 0, 850 },
	{ "sendEvent",		m_sendEvent,								1, 1, 850 },
	{ "shader",			m_find<Shockwave3DObject::kShader>,			1, 1, 850 },
	{ "shaderCount",	m_getCount<Shockwave3DObject::kShader>,		-1, 0, 850 },
	{ "texture",		m_find<Shockwave3DObject::kTexture>,		1, 1, 850 },
	{ "textureCount",	m_getCount<Shockwave3DObject::kTexture>,	-1, 0, 850 },
	{ "unregisterAllEvents", m_unregisterAllEvents,						0, 0, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static Symbol findMethod(const MethodProto *protos, const Common::String &methodName) {
	Symbol sym;
	for (const MethodProto *m = protos; m->name; m++) {
		if (!methodName.equalsIgnoreCase(m->name) || g_director->getVersion() < m->version)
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

// A sprite starts with the ones of the member, and only keeps its own
static bool isKeptProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("bgColor") || propName.equalsIgnoreCase("cameraPosition") || propName.equalsIgnoreCase("cameraRotation");
}

bool Shockwave3DXtraCastMember::hasSpriteProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("camera") || propName.equalsIgnoreCase("directToStage") || isKeptProp(propName) ||
			propName.equalsIgnoreCase("antiAliasingSupported") || _spriteProps.contains(propName);
}

Datum Shockwave3DXtraCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	if (propName.equalsIgnoreCase("directToStage") || (isKeptProp(propName) && !_spriteProps.contains(propName)))
		return getProp(propName);
	if (propName.equalsIgnoreCase("antiAliasingSupported"))
		return Datum(1);
	if (_spriteProps.contains(propName))
		return _spriteProps[propName];

	load();
	CameraList cameras = getCameras(*g_director->getCurrentMovie()->getScore()->getChannelById(spriteId));
	return cameras.empty() ? Datum() : makeCamera(cameras[0]);
}

void Shockwave3DXtraCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	// shortcut: all sprites of a member share these, until a movie shows a
	// member twice with different ones
	if (propName.equalsIgnoreCase("directToStage")) {
		setProp(propName, value);
		return;
	}

	// The cameras do not use the kept ones
	if (_spriteProps.contains(propName) || isKeptProp(propName)) {
		if (propName.hasPrefixIgnoreCase("camera") && !LingoValues::toVector(value)) {
			g_lingo->lingoError("Vector expected");
			return;
		}

		if (propName.equalsIgnoreCase("antiAliasingMode")) {
			// Only kept, and only since Director 11.5
			static const char *const modes[] = { "default", "multiSample2x", "multiSample4x", "multiSample6x", "multiSample8x", "multiSample16x" };
			for (auto &mode : modes)
				if (g_director->getVersion() >= 1150 && value.type == SYMBOL && value.u.s->equalsIgnoreCase(mode))
					_spriteProps[propName] = makeSymbol(mode);

			return;
		}

		_spriteProps[propName] = propName.equalsIgnoreCase("antiAliasingEnabled") ? Datum((int)(value.asInt() != 0)) : value;
		return;
	}

	if (!propName.equalsIgnoreCase("camera"))
		return;

	load();
	W3DView view;
	if (value.type != VOID) {
		view = toCamera(value);
		if (!view.camera)
			return;
	}

	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	setFirstCamera(*channel, view);
	if (view.camera) {
		view.camera->rect = Common::Rect(channel->getWidth(), channel->getHeight());
		setCameraBackColor(*view.camera, _props["bgColor"]);
	}
}

Datum Shockwave3DXtraCastMember::makeCamera(const W3DView &view) {
	return Datum(new Shockwave3DObject(view.world, Shockwave3DObject::kCamera, view.camera));
}

W3DView Shockwave3DXtraCastMember::toCamera(const Datum &value) {
	Shockwave3DObject *obj = value.type == OBJECT ? dynamic_cast<Shockwave3DObject *>(value.u.obj) : nullptr;
	if (obj && obj->isCamera())
		for (auto &node : obj->world()._nodes)
			if (node.get() == &obj->node())
				return W3DView{obj->getWorldPtr(), node};

	g_lingo->lingoError("shockwave3d: Camera expected");
	return W3DView();
}

// The channel keeps the first camera, 0 for none, or VOID for the first one of
// the world. A camera from before resetWorld() is not used any more.
Shockwave3DXtraCastMember::CameraList Shockwave3DXtraCastMember::getCameras(const Channel &channel) const {
	if (channel._xtraData.type == INT)
		return CameraList();

	if (channel._xtraData.type == OBJECT) {
		const Shockwave3DObject *obj = static_cast<const Shockwave3DObject *>(channel._xtraData.u.obj);
		if (!obj->world()._isReplaced)
			return getCameras(W3DView{obj->getWorldPtr(), obj->sharedNode()});
	}
	return getDefaultCameras();
}

Shockwave3DXtraCastMember::CameraList Shockwave3DXtraCastMember::getDefaultCameras() const {
	for (auto &node : _world->_nodes)
		if (node->type == kW3DNodeView)
			return getCameras(W3DView{_world, node});
	return CameraList();
}

Shockwave3DXtraCastMember::CameraList Shockwave3DXtraCastMember::getCameras(W3DView view) {
	CameraList result;
	for (; view.camera && view.world; view = W3DView{view.camera->nextWorld.lock(), view.camera->nextView.lock()})
		if (!view.world->_isReplaced && Common::find(view.world->_nodes.begin(), view.world->_nodes.end(), view.camera) != view.world->_nodes.end())	// Not deleted
			result.push_back(view);
	return result;
}

void Shockwave3DXtraCastMember::setFirstCamera(Channel &channel, const W3DView &view) {
	channel._xtraData = view.camera ? makeCamera(view) : Datum(0);
}

// The sprite is the first argument of its methods
static Shockwave3DXtraCastMember *getSpriteMember(const Datum &sprite, Channel *&channel) {
	channel = g_director->getCurrentMovie()->getScore()->getChannelById(sprite.u.i);
	Shockwave3DXtraCastMember *member = Shockwave3DXtraCastMember::from(channel->_sprite->_cast);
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

static int findCamera(const Shockwave3DXtraCastMember::CameraList &cameras, const W3DView &view) {
	for (uint i = 0; i < cameras.size(); i++)
		if (cameras[i].camera == view.camera)
			return i;
	return -1;
}

// sprite.addCamera(camera {, index}). A camera is only moved to the front, never
// to the back.
static void m_spriteAddCamera(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Channel *channel;
	Shockwave3DXtraCastMember *member = getSpriteMember(args[0], channel);
	const W3DView camera = member->toCamera(args[1]);
	if (!camera.camera) {
		g_lingo->pushVoid();
		return;
	}

	Shockwave3DXtraCastMember::CameraList cameras = member->getCameras(*channel);
	int index = args.size() > 2 ? args[2].asInt() - 1 : -1;
	if (index < 0 || index > (int)cameras.size())
		index = cameras.size();

	const int old = findCamera(cameras, camera);
	const bool isMoved = old < 0 || old > index;
	g_lingo->push(Datum(isMoved ? 1 : 0));
	if (!isMoved)
		return;

	camera.camera->setNextView(index < (int)cameras.size() ? cameras[index] : W3DView());
	if (index > 0)
		cameras[index - 1].camera->setNextView(camera);
	else
		member->setFirstCamera(*channel, camera);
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
		const W3DView camera = member->toCamera(args[1]);
		if (!camera.camera)
			return;

		index = findCamera(cameras, camera);
	}

	if (index < 0 || index >= (int)cameras.size()) {
		g_lingo->lingoError("deleteCamera: Value out of range");
		return;
	}

	// The deleted one keeps its link, and shows the others again if it is set
	// as the camera of a sprite
	const W3DView next = index + 1 < (int)cameras.size() ? cameras[index + 1] : W3DView();
	if (index > 0)
		cameras[index - 1].camera->setNextView(next);
	else
		member->setFirstCamera(*channel, next);
}

// sprite.renderToTexture(camera, texture), D11.5
static void m_spriteRenderToTexture(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	g_lingo->pushVoid();
	Channel *channel;
	Shockwave3DXtraCastMember *member = getSpriteMember(args[0], channel);
	const W3DView camera = member->toCamera(args[1]);
	if (camera.camera && !Shockwave3DObject::renderToTexture(*member, camera, args[2]))
		g_lingo->lingoError("Invalid parameter");
}

static const MethodProto spriteMethods[] = {
	{ "addCamera",		m_spriteAddCamera,		2, 3, 850 },
	{ "camera",			m_spriteCamera,			2, 2, 850 },
	{ "cameraCount",	m_spriteCameraCount,	1, 1, 850 },
	{ "deleteCamera",	m_spriteDeleteCamera,	2, 2, 850 },
	{ "renderToTexture", m_spriteRenderToTexture, 3, 3, 1150 },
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
