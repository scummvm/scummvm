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
#include "common/str-enc.h"
#include "common/textconsole.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/anihandler.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/ngiarchive.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-animations-data.h"
#include "ngi/debugger/dt-graphics-data.h"

namespace NGI {
namespace DT {

// A scene read from its archive: the objects go first, then the archive they read pictures from
struct AnimData::PrivateScene {
	int sceneId = 0;
	NGIArchive *archive = nullptr;
	Common::Array<AniObject *> anis;
};

namespace {

// The animations of these games live in <scene>.nl as <n>.ani files
bool canReadArchive() {
	return !g_ngi->usesXMLProject() && g_ngi->_game->readsSceneArchives();
}

Common::Point phaseAnchor(Phase *phase) {
	if (g_ngi->usesEngine2005())
		return phase->getDefXY();

	return Common::Point(phase->_someX, phase->_someY);
}

Common::Point sizeOf(Phase *phase) {
	const Dims size = phase->getDimensions();

	return Common::Point(size.x, size.y);
}

bool isValidUtf8(const Common::String &text) {
	const byte *p = reinterpret_cast<const byte *>(text.c_str());

	while (*p) {
		int extra = 0;

		if (*p < 0x80)
			extra = 0;
		else if ((*p & 0xE0) == 0xC0)
			extra = 1;
		else if ((*p & 0xF0) == 0xE0)
			extra = 2;
		else if ((*p & 0xF8) == 0xF0)
			extra = 3;
		else
			return false;

		p++;

		for (int i = 0; i < extra; i++, p++) {
			if ((*p & 0xC0) != 0x80)
				return false;
		}
	}

	return true;
}

// The XML projects hold UTF-8 in most places, but some titles are still windows-1251
Common::String gameText(const Common::String &text) {
	if (g_ngi->usesXMLProject() && isValidUtf8(text))
		return text;

	return Common::U32String(text, Common::kWindows1251).encode(Common::kUtf8);
}

// The title of the object (the XML projects also have the symbol of the id)
Common::String titleOf(const GameObject *object) {
	return gameText(object->_title);
}

bool isMirrorId(int id) {
	return (id & 0x4000) != 0;
}

// The RGBA copy of a decoded bitmap (the key color and the mask give alpha 0)
bool bitmapToRgba(const Bitmap *bitmap, bool mirror, Graphics::ManagedSurface &out) {
	if (!bitmap || !bitmap->_surface || bitmap->_surface->w <= 0 || bitmap->_surface->h <= 0)
		return false;

	const Graphics::ManagedSurface &src = *bitmap->_surface;
	const Graphics::PixelFormat rgba = Graphics::PixelFormat::createFormatRGBA32();
	const bool flipH = mirror != ((bitmap->_flipping & Graphics::FLIP_H) != 0);
	const bool flipV = (bitmap->_flipping & Graphics::FLIP_V) != 0;

	out.create(src.w, src.h, rgba);

	byte palette[256 * 3];
	const bool clut = src.format.isCLUT8();

	if (clut) {
		if (!src.hasPalette())
			return false;

		src.grabPalette(palette, 0, 256);
	}

	const bool keyed = src.hasTransparentColor();
	const uint32 key = keyed ? src.getTransparentColor() : 0;
	const Graphics::ManagedSurface *mask = bitmap->_mask && bitmap->_mask->w == src.w && bitmap->_mask->h == src.h ? bitmap->_mask : nullptr;

	for (int y = 0; y < src.h; y++) {
		const int sy = flipV ? src.h - 1 - y : y;
		uint32 *dest = static_cast<uint32 *>(out.getBasePtr(0, y));

		for (int x = 0; x < src.w; x++) {
			const int sx = flipH ? src.w - 1 - x : x;
			byte r = 0, g = 0, b = 0, a = 255;

			if (clut) {
				const byte index = *static_cast<const byte *>(src.getBasePtr(sx, sy));

				r = palette[index * 3];
				g = palette[index * 3 + 1];
				b = palette[index * 3 + 2];

				if (keyed && index == key)
					a = 0;
			} else {
				uint32 pixel = src.format.bytesPerPixel == 2 ? *static_cast<const uint16 *>(src.getBasePtr(sx, sy)) :
					*static_cast<const uint32 *>(src.getBasePtr(sx, sy));

				src.format.colorToARGB(pixel, a, r, g, b);

				if (src.format.aBits() == 0)
					a = 255;

				if (keyed && pixel == key)
					a = 0;
			}

			if (mask && *static_cast<const byte *>(mask->getBasePtr(sx, sy)) == 0)
				a = 0;

			*dest++ = rgba.ARGBToColor(a, r, g, b);
		}
	}

	return true;
}

// The picture of a phase in a surface of its own (XML projects: loaded for it and released)
bool phaseToRgba(Phase *phase, bool mirror, Graphics::ManagedSurface &out, const Scene *scene, int sceneId) {
	Texture *texture = phase->getTexture();

	if (!texture)
		return false;

	// the 1997 and 2000 pictures are drawn from the file data: the decoder of the Graphics tool
	// reads them (the 2000 scenes read from their archive have no palette: the .COL of it)
	if (g_ngi->usesEngine1997() || g_ngi->usesEngine2000()) {
		GfxPicture picture;

		if (!scene && g_ngi->usesEngine1997())
			return false;

		if (!gfxDecodeTexture(texture, sceneId, scene ? &scene->_palette : nullptr, picture) || !picture.valid())
			return false;

		gfxPictureToSurface(picture, mirror, out);

		return true;
	}

	const bool xml = g_ngi->usesXMLProject();
	const bool wasLoaded = texture->isTextureLoaded();

	if (xml && !wasLoaded)
		texture->loadTexture();

	const bool ok = bitmapToRgba(texture->getPixelData(), mirror, out);

	if (xml && !wasLoaded)
		texture->unloadTexture();

	return ok;
}

Common::String commandText(Phase *phase, int &kind, int &message) {
	Command *command = phase->getCommand();

	kind = -1;
	message = 0;

	if (!command)
		return Common::String();

	kind = command->_cmd;
	message = command->_messageNum;

	return Common::String::format("cmd %d msg %d", kind, message);
}

} // End of anonymous namespace

AnimData::AnimData() {
}

AnimData::~AnimData() {
	dropPrivate();
}

Common::String AnimData::idName(int id) {
	if (_names.contains(id))
		return _names[id];

	Common::String name;

	if (g_ngi->_game->hasRepositoryScenes())
		name = awIdName(id);
	else if (g_ngi->_gameProject)
		name = g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(id));

	if (name.empty() && g_ngi->_gameObjH.contains(static_cast<uint16>(id)))
		name = g_ngi->_gameObjH[static_cast<uint16>(id)];

	_names[id] = name;

	return name;
}

void AnimData::dropPrivate() {
	if (!_private)
		return;

	// ~AniObject detaches every object of the shared handler: a handler of its own takes that
	AniHandler *game = g_ngi->_aniHandler.release();
	Common::Archive *current = g_ngi->_currArchive;

	g_ngi->_aniHandler.reset(new AniHandler());

	for (AniObject *ani : _private->anis)
		delete ani;

	delete _private->archive;
	g_ngi->_aniHandler.reset(game);
	g_ngi->_currArchive = current == _private->archive ? nullptr : current;

	delete _private;
	_private = nullptr;
}

Scene *AnimData::memoryScene(int sceneId) {
	if (g_ngi->_game->hasRepositoryScenes())
		return awRepositoryScene(sceneId);

	Scene *running = g_ngi->_game->runningScene();

	if (running && running->_sceneId == sceneId)
		return running;

	if (!g_ngi->_gameProject)
		return nullptr;

	if (g_ngi->usesXMLProject())
		return g_ngi->_gameProject->findLoadedScene(sceneId);

	if (!g_ngi->_gameProject->_sceneTagList)
		return nullptr;

	for (SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (tag._sceneId != sceneId)
			continue;

		if (tag._scene && tag._initialized)
			return tag._scene;
	}

	return nullptr;
}

Common::Array<AnimSceneInfo> AnimData::scenes() {
	Common::Array<AnimSceneInfo> script;

	if (g_ngi->_game->hasScriptMembers()) {
		nrScenes(script);

		return script;
	}

	Common::Array<AnimSceneInfo> result;

	if (g_ngi->_game->hasRepositoryScenes()) {
		awRepositories(result);

		return result;
	}

	if (!g_ngi->_gameProject || !g_ngi->_gameProject->_sceneTagList)
		return result;

	Scene *running = g_ngi->_game->runningScene();

	for (SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		AnimSceneInfo info;

		info.sceneId = tag._sceneId;
		info.name = tag._scene && !tag._scene->_sceneName.empty() ? gameText(tag._scene->_sceneName) : gameText(tag._tag);

		if (info.name.empty())
			info.name = idName(tag._sceneId);

		info.current = running && running->_sceneId == tag._sceneId;

		if (memoryScene(tag._sceneId))
			info.source = kAnimSceneMemory;
		else if (canReadArchive())
			info.source = kAnimScenePrivate;

		result.push_back(info);
	}

	// the running scene may not be in the list (the common scene, the loader scene)
	if (running) {
		bool found = false;

		for (const AnimSceneInfo &info : result)
			found = found || info.current;

		if (!found) {
			AnimSceneInfo info;

			info.sceneId = running->_sceneId;
			info.name = gameText(running->_sceneName);
			info.current = true;
			info.source = kAnimSceneMemory;
			result.push_back(info);
		}
	}

	return result;
}

bool AnimData::loadPrivate(int sceneId) {
	if (_private && _private->sceneId == sceneId)
		return true;

	dropPrivate();

	if (!canReadArchive()) {
		_error = "this game does not offer the scenes that are not in memory";

		return false;
	}

	Common::Archive *current = g_ngi->_currArchive;
	NGIArchive *archive = makeNGIArchive(genFileName(0, sceneId, "nl"));
	Common::ArchiveMemberList members;

	if (archive->listMembers(members) == 0) {
		delete archive;
		g_ngi->_currArchive = current;
		_error = Common::String::format("no archive for the scene %d", sceneId);

		return false;
	}

	_private = new PrivateScene();
	_private->sceneId = sceneId;
	_private->archive = archive;

	for (Common::ArchiveMemberPtr &member : members) {
		Common::String name = member->getName();

		name.toLowercase();

		if (!name.hasSuffix(".ani"))
			continue;

		Common::ScopedPtr<Common::SeekableReadStream> stream(archive->createReadStreamForMember(Common::Path(member->getName())));

		if (!stream)
			continue;

		g_ngi->_currArchive = archive;

		AniObject *ani = new AniObject();
		MfcArchive file(stream.get());

		ani->load(file);
		ani->_sceneId = sceneId;
		ani->initMovements();
		_private->anis.push_back(ani);
	}

	// the order of the archive is by name: sort by id for the list
	for (uint i = 0; i < _private->anis.size(); i++) {
		for (uint j = i + 1; j < _private->anis.size(); j++) {
			if (_private->anis[j]->_id < _private->anis[i]->_id)
				SWAP(_private->anis[i], _private->anis[j]);
		}
	}

	g_ngi->_currArchive = current;

	return true;
}

bool AnimData::resolve(int sceneId, SceneView &view, bool allowLoad) {
	if (Scene *scene = memoryScene(sceneId)) {
		view.source = kAnimSceneMemory;

		for (AniObject *ani : scene->_aniObjects)
			view.anis.push_back(ani);

		for (AniObject *ani : scene->_renderableAnis) {
			bool known = false;

			for (AniObject *other : view.anis)
				known = known || other == ani;

			if (!known)
				view.anis.push_back(ani);
		}

		if (g_ngi->_game->runningScene() == scene) {
			// the hero is taken out of the list of the scene
			AniObject *hero = g_ngi->_aniMan;
			bool known = false;

			for (AniObject *other : view.anis)
				known = known || other == hero;

			if (hero && !known) {
				view.anis.push_back(hero);
				view.hero = true;
			}
		}

		return true;
	}

	if (!allowLoad && !(_private && _private->sceneId == sceneId)) {
		_error = "the scene is not read now";

		return false;
	}

	if (!loadPrivate(sceneId))
		return false;

	view.source = kAnimScenePrivate;
	view.anis = _private->anis;

	return true;
}

void AnimData::fillObject(AniObject *ani, AnimObjectInfo &info, int sceneId, bool isHero) {
	info.ref.sceneId = sceneId;
	info.ref.objectId = ani->_id;
	info.ref.copyId = ani->_copyId;
	info.name = gameText(ani->getName());

	const Common::String symbol = idName(ani->_id);

	if (info.name.empty())
		info.name = symbol;
	else if (!symbol.empty() && symbol != info.name)
		info.name += " (" + symbol + ")";

	info.pos = Common::Point(ani->pivotX(), ani->pivotY());
	info.z = ani->_z;
	info.flags = ani->_flags;
	info.objectFlags = ani->_objectFlags;
	info.mirror = (ani->_flags & 8) != 0;
	info.visible = (ani->_flags & 4) != 0;
	info.hero = isHero;
	info.staticsCount = ani->_staticsList.size();
	info.movementsCount = ani->_movements.size();
	info.curStaticsId = ani->getStaticsId();
	info.curMovementId = ani->currMovement() ? ani->currMovement()->_id : 0;
	info.curFrame = ani->currMovement() ? ani->currMovement()->_curFrame : -1;
}

bool AnimData::objects(int sceneId, Common::Array<AnimObjectInfo> &result) {
	if (g_ngi->_game->hasScriptMembers()) {
		_error.clear();

		return nrObjects(sceneId, result);
	}

	SceneView view;

	result.clear();
	_error.clear();

	if (!resolve(sceneId, view, true))
		return false;

	for (AniObject *ani : view.anis) {
		AnimObjectInfo info;

		fillObject(ani, info, sceneId, view.hero && ani == g_ngi->_aniMan);
		result.push_back(info);
	}

	return true;
}

AniObject *AnimData::find(const AnimRef &ref) {
	SceneView view;

	if (!resolve(ref.sceneId, view, false))
		return nullptr;

	for (AniObject *ani : view.anis) {
		if (ani->_id == ref.objectId && ani->_copyId == ref.copyId)
			return ani;
	}

	return nullptr;
}

bool AnimData::statics(const AnimRef &ref, Common::Array<AnimStaticsInfo> &result) {
	if (g_ngi->_game->hasScriptMembers()) {
		result.clear();

		return true;
	}

	AniObject *ani = find(ref);

	result.clear();

	if (!ani)
		return false;

	for (Statics *statics : ani->_staticsList) {
		AnimStaticsInfo info;

		info.id = statics->_id;
		info.name = titleOf(statics);

		const Common::String symbol = idName(statics->_id);

		if (!symbol.empty())
			info.name = info.name.empty() ? symbol : info.name + " (" + symbol + ")";

		info.size = sizeOf(statics);
		info.anchor = phaseAnchor(statics);
		info.offset = Common::Point(statics->_x, statics->_y);
		info.rect = statics->_rect;
		info.flags = statics->_flags;
		info.alpha = statics->getAlpha();
		info.mirror = isMirrorId(statics->_id);
		info.mirrorBase = info.mirror ? (statics->_id & ~0x4000) : 0;
		info.loaded = statics->isTextureLoaded();
		result.push_back(info);
	}

	return true;
}

bool AnimData::movements(const AnimRef &ref, Common::Array<AnimMovementInfo> &result) {
	if (g_ngi->_game->hasScriptMembers())
		return nrMovements(ref, result);

	AniObject *ani = find(ref);

	result.clear();

	if (!ani)
		return false;

	for (Movement *movement : ani->_movements) {
		AnimMovementInfo info;
		Movement *base = movement->_currMovement ? movement->_currMovement : movement;

		info.id = movement->_id;
		info.name = titleOf(movement);

		const Common::String symbol = idName(movement->_id);

		if (!symbol.empty())
			info.name = info.name.empty() ? symbol : info.name + " (" + symbol + ")";

		info.phases = base->_phases.size();
		info.objectFlags = movement->_objectFlags;
		info.flags = movement->_flags;
		info.loopDelay = movement->_loopDelay;
		info.link = movement->_link;
		info.fromId = movement->_prevStatic ? movement->_prevStatic->_id : 0;
		info.toId = movement->_nextStatic ? movement->_nextStatic->_id : 0;
		info.fromName = movement->_prevStatic ? titleOf(movement->_prevStatic) : Common::String();
		info.toName = movement->_nextStatic ? titleOf(movement->_nextStatic) : Common::String();
		info.prevStep = Common::Point(movement->_prevStepX, movement->_prevStepY);
		info.nextStep = Common::Point(movement->_nextStepX, movement->_nextStepY);
		info.mirrorOfId = movement->_currMovement ? movement->_currMovement->_id : 0;
		info.flip = movement->_flipFlag != 0;

		int duration = 0;

		for (uint i = 0; i < base->_phases.size(); i++) {
			const Phase *phase = base->_phases[i];

			if (g_ngi->usesXMLProject())
				duration += base->_loopDelay + phase->_delayMs + base->_loopDelay * phase->_delayRelative;
			else
				duration += (phase->_delay + 1) * base->_loopDelay;
		}

		info.durationMs = duration;
		info.label = Common::String::format("Movement of (%s %d -> %s %d)", info.fromName.c_str(), info.fromId, info.toName.c_str(), info.toId);
		result.push_back(info);
	}

	return true;
}

bool AnimData::phases(const AnimRef &ref, int movementId, Common::Array<AnimPhaseInfo> &result) {
	if (g_ngi->_game->hasScriptMembers())
		return nrPhases(ref, movementId, result);

	AniObject *ani = find(ref);

	result.clear();

	if (!ani)
		return false;

	Movement *movement = ani->getMovement(movementId);

	if (!movement)
		return false;

	Movement *base = movement->_currMovement ? movement->_currMovement : movement;
	const bool mirrored = movement->_currMovement != nullptr;
	float rightEdge = 0.0f;
	Common::Point topLeft;

	for (uint i = 0; i < base->_phases.size(); i++) {
		Phase *phase = base->_phases[i];
		AnimPhaseInfo info;

		info.index = i;
		info.dx = phase->getX();
		info.dy = phase->getY();

		if (i < base->_framePosOffsets.size() && !g_ngi->usesXMLProject()) {
			info.dx = base->_framePosOffsets[i].x;
			info.dy = base->_framePosOffsets[i].y;
		}

		info.size = sizeOf(phase);
		info.anchor = phaseAnchor(phase);
		info.rect = phase->_rect;
		info.delay = phase->_delay;
		info.flags = phase->_flags;
		info.field7C = phase->_field_7C;
		info.soundId = phase->_soundId;
		info.end = i + 1 == base->_phases.size() && base->_nextStatic == phase;
		info.loaded = phase->isTextureLoaded();
		commandText(phase, info.commandKind, info.commandMessage);

		// the 2000 phases carry a message (and the scene code adds a second one) instead of a command
		if (g_ngi->usesEngine2000()) {
			info.message = phase->_messageNum;
			info.secondMessage = phase->_secondMessage;
		}

		if (g_ngi->usesXMLProject())
			info.durationMs = base->_loopDelay + phase->_delayMs + base->_loopDelay * phase->_delayRelative;
		else
			info.durationMs = (phase->_delay + 1) * base->_loopDelay;

		// Movement::setNext: the top left moves by the offset, a mirrored one by its right edge
		if (i == 0) {
			rightEdge = info.size.x;
			topLeft = Common::Point(0, 0);
		} else if (mirrored) {
			rightEdge -= info.dx;
			topLeft.x = static_cast<int>(rightEdge) - info.size.x;
			topLeft.y += static_cast<int>(info.dy);
		} else {
			topLeft.x += static_cast<int>(info.dx);
			topLeft.y += static_cast<int>(info.dy);
		}

		info.topLeft = topLeft;
		result.push_back(info);
	}

	return true;
}

AnimLiveState AnimData::live(const AnimRef &ref) {
	if (g_ngi->_game->hasScriptMembers())
		return nrLive(ref);

	AnimLiveState state;
	AniObject *ani = nullptr;

	if (Scene *scene = memoryScene(ref.sceneId)) {
		SceneView view;

		if (resolve(ref.sceneId, view, false)) {
			for (AniObject *other : view.anis) {
				if (other->_id == ref.objectId && other->_copyId == ref.copyId)
					ani = other;
			}
		}

		(void)scene;
	}

	if (!ani)
		return state;

	state.found = true;
	state.flags = ani->_flags;
	state.mirror = (ani->_flags & 8) != 0;
	state.pos = Common::Point(ani->pivotX(), ani->pivotY());

	if (Movement *movement = ani->currMovement()) {
		state.moving = true;
		state.movementId = movement->_id;
		state.frame = movement->_curFrame;
		state.frames = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();
		state.cycled = movement->_cycled;
		state.reverse = movement->_reverse;
	} else {
		state.staticsId = ani->getStaticsId();
	}

	return state;
}

bool AnimData::renderStatics(const AnimRef &ref, int staticsId, Graphics::ManagedSurface &out) {
	if (g_ngi->_game->hasScriptMembers())
		return false;

	AniObject *ani = find(ref);

	if (!ani)
		return false;

	Statics *statics = ani->getStatic(staticsId);

	if (!statics)
		return false;

	return phaseToRgba(statics, false, out, memoryScene(ref.sceneId), ref.sceneId);
}

bool AnimData::renderPhase(const AnimRef &ref, int movementId, int phase, Graphics::ManagedSurface &out) {
	if (g_ngi->_game->hasScriptMembers())
		return nrRenderPhase(ref, movementId, phase, out);

	AniObject *ani = find(ref);

	if (!ani)
		return false;

	Movement *movement = ani->getMovement(movementId);

	if (!movement)
		return false;

	Phase *item = movement->getPhase(phase);

	if (!item)
		return false;

	// Movement::draw: the phases of a mirrored movement are the ones of the other, reversed
	return phaseToRgba(item, movement->_currMovement != nullptr, out, memoryScene(ref.sceneId), ref.sceneId);
}

uint32 AnimData::checksum(const Graphics::ManagedSurface &surface) {
	uint32 hash = 2166136261u;

	for (int y = 0; y < surface.h; y++) {
		const byte *row = static_cast<const byte *>(surface.getBasePtr(0, y));

		for (int x = 0; x < surface.w * surface.format.bytesPerPixel; x++)
			hash = (hash ^ row[x]) * 16777619u;
	}

	return hash;
}

Common::String AnimData::describeSupport() const {
	if (g_ngi->_game->hasScriptMembers())
		return "The objects and the characters play scripts: a script is a movement, its frames are the phases.";

	if (canReadArchive())
		return "The scenes that are not in memory are read from their archives (a private copy).";

	if (g_ngi->usesXMLProject())
		return "The scenes of the project that the game has made are listed; the others cannot be read without entering them.";

	return "Only the scenes that the game keeps in memory are listed; the others cannot be read without entering them.";
}

} // namespace DT
} // namespace NGI
