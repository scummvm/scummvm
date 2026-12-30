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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

SceneId RunawayScene::speechRoom(const RunawayEngine &vm) const {
	return vm._room->id;
}

void RunawayScene::startRoomSound(RunawayEngine &vm) const {
	vm._audio.roomSound();
}

bool RunawayScene::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1);
}

const Hotspot *RunawayScene::hotspot(const RunawayEngine &vm, byte id) const {
	const Room &room = *vm._room;
	return id && id < room.hotspotCount && room.hotspots[id].name ? &room.hotspots[id] : nullptr;
}

byte RunawayScene::resolveHotspot(const RunawayEngine &vm, byte id) const {
	return vm.hotspot(id) ? id : 0;
}

const Room *findRoom(uint entry, bool demo) {
	if (demo) {
		switch (entry) {
		case 2030: case 2031: return &kScene2030;
		case 2060: case 2061: case 2062: case 2063: return &kDemoShelter;
		case 2070: case 2071: case 2072: return &kDemoOutside;
		case 2080: case 2081: case 2082: return &kScene2080;
		default: return nullptr;
		}
	}
	switch (entry) {
	case 1051: case 1052: return &kScene1050;
	case 1080: case 1081: return &kScene1080;
	case 1091: return &kScene1090;
	case 1101: case 1102: case 1103: case 1104: return &kScene1100;
	case 1111: case 1112: return &kScene1110;
	case 2010: case 2011: case 2012: case 2013: case 2014: return &kScene2010;
	case 2030: case 2031: case 2032: case 2033: return &kScene2030;
	case 2040: case 2041: case 2042: case 2043: case 2044: return &kScene2040;
	case 2049: return &kScene2049;
	case 2050: case 2051: case 2052: return &kScene2050;
	case 2060: case 2061: case 2062: return &kScene2060;
	case 2070: case 2071: case 2072: case 2073: case 2074: case 2075: return &kScene2070;
	case 2080: case 2081: case 2082: case 2083: return &kScene2080;
	case 2090: case 2091: case 2092: return &kScene2090;
	case 2200: return &kScene2200;
	case 3010: return &kScene3010;
	case 3020: case 3021: case 3022: return &kScene3020;
	case 3030: case 3031: case 3032: case 3033: case 3034: case 3035: return &kScene3030;
	case 3040: return &kScene3040;
	case 3050: case 3051: case 3052: case 3053: case 3054: case 3055: case 3056: return &kScene3050;
	case 3060: return &kScene3060;
	case 3065: case 3066: case 3067: return &kScene3065;
	case 3090: case 3091: case 3092: return &kScene3090;
	case 3100: case 3101: case 3102: case 3103: case 3104: case 3105: return &kScene3100;
	case 3110: case 3111: case 3112: return &kScene3110;
	case 3120: case 3121: case 3122: case 3123: return &kScene3120;
	case 3130: return &kScene3130;
	case 3140: case 3141: case 3142: case 3143: return &kScene3140;
	case 3150: case 3151: case 3152: case 3153: case 3154: case 3155: case 3156: case 3157: case 3158: case 3159:
	case 3250: case 3251: return &kScene3150;
	case 3160: case 3161: return &kScene3160;
	case 3170: return &kScene3170;
	case 3180: case 3181: case 3182: return &kScene3180;
	case 3190: case 3191: return &kScene3190;
	case 3200: case 3201: return &kScene3200;
	case 3210: return &kScene3210;
	case 4060: return &kScene4060;
	case 4080: case 4081: case 4082: case 4083: case 4084: case 4085: return &kScene4080;
	case 4090: case 4091: case 4092: case 4093: case 4094: case 4095: case 4096: case 4097: case 4098: case 4099: return &kScene4090;
	case 4100: case 4101: case 4102: return &kScene4100;
	case 4110: case 4111: case 4112: case 4113: case 4114: return &kScene4110;
	case 4120: case 4121: case 4122: case 4123: return &kScene4120;
	case 4130: case 4131: case 4132: return &kScene4130;
	case 4140: case 4141: return &kScene4140;
	case 4150: return &kScene4150;
	case 4161: case 4162: case 4163: case 4164: case 4165: case 4166: case 4167: return &kScene4160;
	case 4170: return &kScene4170;
	case 5010: case 5011: case 5012: case 5013: case 5014: case 5015: case 5016: return &kScene5010;
	case 5020: case 5021: return &kScene5020;
	case 5030: case 5031: case 5032: case 5033: case 5034: case 5035: return &kScene5030;
	case 5040: return &kScene5040;
	case 5050: return &kScene5050;
	case 5070: return &kScene5070;
	case 7010: case 7011: case 7012: return &kScene7010;
	case 7020: case 7021: case 7022: case 7023: case 7024: return &kScene7020;
	case 7030: case 7031: case 7032: case 7033: case 7034: return &kScene7030;
	case 7037: case 7038: case 7039: return &kScene7039;
	case 7040: case 7041: case 7042: case 7043: return &kScene7040;
	case 7050: case 7051: case 7052: return &kScene7050;
	case 7060: case 7061: case 7062: return &kScene7060;
	case 7070: case 7071: return &kScene7070;
	case 7080: case 7081: case 7082: case 7083: case 7084: case 7085: return &kScene7080;
	case 7100: return &kScene7100;
	case 7110: return &kScene7110;
	case 7120: return &kScene7120;
	case 7130: return &kScene7130;
	default: return nullptr;
	}
}

bool RunawayEngine::loadBanks(const SceneGraphic *banks, uint count) {
	for (uint i = 0; i < count; ++i) {
		const SceneGraphic &bank = banks[i];
		if (!_graphics[bank.chunk].load(_archive, bank.chunk, bank.format))
			return false;
	}
	return true;
}

bool RunawayEngine::loadGraphics() {
	_graphics.clear();
	_graphics.resize(_room->chunkCount);
	return loadBanks(_room->graphics, _room->graphicCount) && _room->scene.loadExtraGraphics(*this);
}

bool RunawayEngine::loadWalkMap(ChunkArchive &source, uint maskChunk, bool hasRoutes) {
	if (!loadRunawayMask(source, _room->width, _room->height, _mask, _maps, maskChunk))
		return false;
	if (!hasRoutes)
		_routes.clear();
	else if (!source.readVariableChunk(maskChunk + 2, _routes) || _routes.size() != 51 * 51 * (80 + 49))
		return false;
	return true;
}

bool RunawayEngine::loadBackground(uint chunk) {
	Common::Array<byte> pixels;
	_backgroundChunk = chunk;
	const bool closeup = (_room->id == kCabin && chunk == 31) || (_room->id == kLaunch && chunk == 20);
	const uint width = closeup ? (uint)kRunawayScreenWidth : _room->width;
	return _archive.readVariableChunk(chunk, pixels) && decodeRunawaySurface(pixels, width, _room->height, _background);
}

bool RunawayEngine::loadRoom(uint entry, bool restore) {
	const int previousGroup = _room ? _room->id / 1000 : 0;
	_room = findRoom(entry, _demo);
	if (!_room)
		return false;
	_entry = entry;
	const bool newChapter = previousGroup != _room->id / 1000;
	const byte chapter = chapterNumber();
	if (!restore && newChapter) {
		_items.clear();
		_roomTimer = 0;
		memset(_flags, 0, sizeof(_flags));
		if (chapter == 2) {
			give(kLittleDemon);
		} else if (chapter == 4) {
			give(kPhone);
			give(kWallet);
		}
	}
#ifdef USE_BINK
	_gloveSound.stop();
	_gloveMovie.reset();
	_gloveFrame = nullptr;
#endif
	if (!_demo && newChapter) {
		_itemZoom = RoomGraphic();
		_portraitIdleBank = 0;
		_outfit = -1;
		if (!loadUI())
			return false;
	}
	const char group = _demo ? 'W' : chapterData().group;
	const bool surfer = _room->id == kKnifeTalk || _room->id == kKaiTalk;
	const char *suffix = entry == 2049 ? "A" : _room->id == kOConnor || _room->id == kKnifeTalk ? "B" : _room->id == kKaiTalk ? "C" : "";
	const Common::Path path(Common::String::format("RESOURCE.%c%02u%s", group, surfer ? 5 : (_room->id % 1000) / 10, suffix));
	if (!_archive.open(path, _room->chunkCount, true) || !loadBackground(_room->scene.backgroundChunk(*this)) || !loadGraphics())
		return false;

	if (!_room->scene.loadMap(*this))
		return false;
	_smallPassageMask.clear();
	_coliseumMask.clear();
	if (_room->outfit >= 0 && _room->outfit != _outfit) {
		if (!_actor.loadTurtle(chapterThree() ? 3 : chapterFour() ? 2 : chapterSix() ? 5 : chapterFive() ? 4 : 1, _room->outfit))
			return false;
		_outfit = _room->outfit;
	}
	_footprints.clear();
	_cameraLocked = false;
	_panDuration = _commandDelay = _roomTime = _roomAnimTick = _npcHold = _overlay = _overlayFrame = _riverFrame = _splashFrame = 0;
	_npcFrame = 0;
	_npcBlink = _otherNpcBlink = false;
	_yachtVerb = 0;
	_roomFadeDuration = 0;
	_roomFadeIn = true;
	_seatedFrame = entry == 5010 && !restore ? 0 : 75;
	_parrotFrame = 0;
	if (chapter == 6 && (newChapter || restore))
		_pirateActions = PirateActions();
	_offerGrog = false;
	_doorDirection = 0;
	_npcDirection = 1;
	_npcTalking = _endingCloseup = _bodyIdle = false;
	_idleHead.reset(0);
	_headMovement = RunawayHeadMovement();
	_idleBody.reset(0);
	_animation = _heldAnimation = 0;
	_hovered = _pendingAction = _selected = 0;
	_exitHotspot = 0;
	_inventory = _alternate = _dialogue = false;
	_shownItem = _zoomDirection = _portraitFrame = _portraitPose = _portraitDirection = 0;
	_portraitTick = _portraitRest = _portraitBlink = _portraitIdleStart = 0;
	_walk.clear();
	_walkInBackground = false;
	_topicIndices.clear();
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	stopBackgroundDialogue();
	_room->scene.init(*this, restore);
	_audio.setRoom(chapter, *_room, entry, restore);
	if (((entry != 2061 || !_demo) && entry != 1103 && entry != 3020) || restore)
		_room->scene.startRoomSound(*this);
	if (!restore)
		enter(entry);
	updateListener();
	unlockChapter(chapter);
	debugC(1, kDebugScene, "Runaway 2: entered scene %u", entry);
	return true;
}

void RunawayEngine::enter(uint entry) {
	// Some entrances start partway through Brian's stride.
	byte frame = 0;
	if (entry == 7071)
		frame = 1;
	else if (entry == 3031)
		frame = 2;
	else if (entry == 7031)
		frame = 6;
	else if (entry == 3030 || entry == 7021 || entry == 7051 || entry == 7052 || entry == 7061 ||
			(_room->id == kLookout && entry != 2080) ||
			(_room->id == kBeach && (entry != 3150 || !flag(kVisitedBeach))))
		frame = 4;
	if (chapterTwo())
		_roomTimer = 0;
	_room->scene.enter(*this, entry);
	if (!_walk.active())
		_walk.reset(_position, frame);
	updateCamera();
}

void RunawayEngine::updateCamera() {
	if (_cameraLocked)
		return;
	const auto &limits = _room->cameraLimits;
	_camera.x = CLIP<int>(_position.x - 512, limits.left, limits.right);
	_camera.y = CLIP<int>(_position.y - 400, limits.top, limits.bottom);
	_room->scene.adjustCamera(*this);
}

int RunawayEngine::viewY() const {
	if (_room->id != kColiseum)
		return _camera.y;

	// Each frame of the opening covers a specific view. Reproduce the original
	// scroll table (0, 5, 11, 16, ..., 271) while keeping the pan continuous.
	const uint frame = coliseumFrame();
	return frame ? (frame * _room->cameraLimits.bottom - 1) / 48 : 0;
}

byte RunawayEngine::walkZone(Common::Point p) const {
	// A step keeps its zone even where the route crosses a gap in the floor mask.
	if (p == _position && _walk.zone())
		return _walk.zone();
	const int x = CLIP<int>(p.x, 0, _room->width - 1);
	const int y = CLIP<int>(p.y, 0, _room->height - 1);
	return _maps[_mask[y * _room->width + x]];
}

void RunawayEngine::walk(Common::Point target, byte facing, bool scripted, bool stop) {
	// Restrict clicks to the accessible floor. Scripted entrances and exits also
	// use the zones behind the scenery, which determine the actor's draw order.
	if (!scripted) {
		Common::Array<byte> floor;
		for (uint i = 0; i < 256; ++i) {
			if (_room->scene.canWalkToZone(*this, _maps[i]))
				continue;
			if (floor.empty())
				floor.assign(_maps.begin(), _maps.begin() + 256);
			floor[i] = 0;
		}
		_room->scene.adjustWalkTarget(*this, target);
		RunawayWalkMap map(_room->width, _room->height, _mask, floor.empty() ? _maps : floor);
		if (!map.projectToFloor(target))
			return;
		if ((atBeach() || chapterThree()) && !_pendingAction && _walk.active() && target == _walk.waypoints().back().position)
			return;
	}
	RunawayWalkMap map(_room->width, _room->height, _mask, _maps, &_routes, 51, _walk.zone());
	_walk.findPath(map, target);
	Common::Point from = _position;
	for (auto &point : _walk.waypoints()) {
		point.scale = MAX(1, actorHeight(point.position)) / 455.0f;
		_room->scene.adjustWaypoint(point, from, target);
		from = point.position;
	}
	_walk.start(_facing, facing, MAX(1, actorHeight(_position)) / 455.0f, RunawayWalkPath::kTurtle, stop);
}

byte RunawayEngine::hotspotAt(Common::Point mouse) const {
	int right = mouse.x + 1;
	return hotspotRun(mouse, right);
}

byte RunawayEngine::hotspotRun(Common::Point mouse, int &right) const {
	if (!_room || _inventory || _dialogue || mouse.y < kRunawayViewportTop || mouse.y >= kRunawayViewportTop + kRunawayViewportHeight)
		return 0;
	const int x = mouse.x + _camera.x, y = mouse.y + viewY() - kRunawayViewportTop;
	if (x < 0 || y < 0 || x >= (int)_room->width || y >= (int)_room->height)
		return 0;
	const uint pixel = y * _room->width + x;
	const byte *run = _mask.data() + pixel;
	const byte *opening = nullptr;
	if (_room->id == kColiseum) {
		// Cache the opening's coverage for both mouse clicks and hotspot highlighting.
		const uint frame = coliseumFrame();
		if (_coliseumMask.empty() || _coliseumMaskFrame != frame) {
			_graphics[3].getCoverageMask(frame, _coliseumMask, _room->width, _room->height);
			_coliseumMaskFrame = frame;
		}
		opening = _coliseumMask.data() + pixel;
	}

	const int length = MIN<int>(right - mouse.x, _room->width - x);
	int i = 1;
	while (i < length && run[i] == *run && (!opening || opening[i] == *opening))
		++i;
	right = mouse.x + i;
	if (opening && *opening) {
		const int row = mouse.y - kRunawayViewportTop;
		if (row < 560)
			return row < 300 ? 10 : 11;
		if (x < 512) {
			right = MIN(right, 512 - _camera.x);
			return 12;
		}
		return 13;
	}
	const byte id = _maps[256 + *run];
	// The tapped barrel beside Hound is part of the background.
	if (!id && _restoredContent && _room->id == kOffice && y >= 128 && y < 192) {
		if (x < 300)
			right = MIN(right, 300 - _camera.x);
		else if (x < 386) {
			right = MIN(right, 386 - _camera.x);
			return 10;
		}
	}
	return _room->scene.resolveHotspot(*this, id);
}

Combination RunawayScene::itemAction(const RunawayEngine &vm, byte id) const {
	for (uint i = 0; i < vm._room->itemCount; ++i) {
		const ItemAction &entry = vm._room->items[i];
		if (entry.hotspot == id && (!entry.item || entry.item == vm._selected))
			return {entry.action, entry.caption};
	}
	return {1, nullptr};
}

void RunawayEngine::perform(uint action) {
	if (_room->id < kSimonsHouse && (action == 35 || action == 69 || action == 70)) {
		sayGlobal(action == 35 ? 31 : action, randomVariant(2));
		return;
	}
	if ((chapterTwo() || chapterThree() || chapterFive() || chapterSix() || (chapterFour() && !_demo)) && action == 1) {
		refuseItem();
		return;
	}
	if ((_room->id == kColiseum && action == 330) || (_room->id == kOpening && action == 305)) {
		const uint replies = flag(kSwappedSpider) ? 1 : 2;
		const uint choice = randomVariant(replies + 1);
		if (choice < replies)
			sayGlobal(217, choice);
		else
			sayGlobal(14, randomVariant(3));
		return;
	}
	if (chapterFour() && !_demo && (action == 200 || action == 201)) {
		sayGlobal(action == 200 ? 131 : 132, action == 200 ? 0 : randomVariant(3));
		return;
	}
	if (_room->scene.performAction(*this, action))
		return;
	for (uint i = 0; i < _room->responseCount; ++i) {
		const Response &response = _room->responses[i];
		if (response.action != action)
			continue;
		say(response.row);
		return;
	}
	sayGlobal(1);
}

void RunawayEngine::drawGraphic(uint chunk, uint frame, int offsetX, int offsetY) {
	const RoomGraphic &graphic = _graphics[chunk];
	if (graphic.frameCount())
		graphic.draw(_screen, Common::Point(offsetX - _camera.x, kRunawayViewportTop + offsetY - viewY()), frame % graphic.frameCount(), &_background);
}

void RunawayEngine::drawTalkingPose(uint chunk, uint pose, uint mouth, bool blink) {
	// The closed eyes follow the resting pose and eight mouth frames.
	drawGraphic(chunk, pose + mouth);
	if (blink)
		drawGraphic(chunk, pose + 9);
}

void RunawayEngine::drawRoom() {
	if (_room->id == kLaunch && _backgroundChunk == 20) {
		_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, _background.getBounds());
	} else if (_room->id == kCabin && _backgroundChunk == 31) {
		// The shackles close-up fills the viewport regardless of the cabin scroll position.
		_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, _background.getBounds());
		return;
	} else {
		const int y = viewY();
		const Common::Rect view(_camera.x, y, _camera.x + kRunawayScreenWidth, y + kRunawayViewportHeight);
		_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, view);
		if (!_footprints.empty() && _room->id != kLookout)
			drawFootprints();
	}

	const bool fade = chapterFive() || chapterSix();
	if (fade && !_roomFadeIn && !_roomFadeDuration) {
		_screen.fillRect(Common::Rect(0, kRunawayViewportTop, _screen.w, kRunawayViewportTop + kRunawayViewportHeight), 0);
		return;
	}
	_room->scene.draw(*this);
	if (fade && _roomFadeDuration)
		dimRunawayViewport(_screen, _roomFadeIn ? _roomFadeDuration - _commandDelay : _commandDelay, _roomFadeDuration);
}

void RunawayEngine::drawActor() {
	const uint animation = _animation ? _animation : _heldAnimation;
	if (!_animation && _speechIndex >= 0) {
		const int pose = _room->scene.speechPose(animation, _heldFrame);
		if (pose >= 0) {
			drawGraphic(animation, pose + _audio.mouth(_system->getMillis() - _speechStart));
			return;
		}
	}
	if (animation && animation < kPortraitAnimation) {
		drawGraphic(animation, _animation ? _animationFrame : _heldFrame);
		return;
	}
	drawBrian();
}

void RunawayScene::setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const {
	if (vm.chapterTwo() && light) {
		memset(params.light, 80, 3);
	} else if (vm.chapterFour()) {
		static const byte lights[][3] = {
			{100, 100, 100}, {75, 62, 80}, {66, 54, 70}, {56, 46, 60}, {56, 46, 60},
			{56, 46, 60}, {47, 38, 50}
		};
		if (light < ARRAYSIZE(lights))
			memcpy(params.light, lights[light], 3);
	}
}

void RunawayEngine::drawBrian() {
	RunawayActor::RenderParams params;
	params.antialias = _antialias;
	params.position = _position;
	params.camera = _camera;
	params.roomWidth = _room->width;
	params.height = actorHeight(_position);
	const byte light = findRunawayLight(_position, _room->width, _mask, _maps);
	_room->scene.setupActor(*this, params, light);
	int head = _idleHead.frame() ? _idleHead.frame() : -1;
	if (_headMovement.active())
		head = _headMovement.frame();
	else if (_speechIndex >= 0 && !_npcSpeaking && !_walk.active())
		head = _audio.mouth(_system->getMillis() - _speechStart);
	bool ready;
	if (_animation == kReachAnimation) {
		ready = _actor.setActionFrame(_reachFrames[_animationFrame]);
	} else {
		ready = _bodyIdle || _actor.setFrame(_facing, _walk.frame(), head);
	}
	if (!ready)
		return;
	_actor.draw(_screen, params, _smallPassageMask.empty() ? _mask : _smallPassageMask, _maps);
}

Common::U32String RunawayScene::hotspotName(const RunawayEngine &vm, byte id) const {
	const Hotspot *spot = hotspot(vm, id);
	if (!spot)
		return Common::U32String();
	if (vm._strings.language() == Common::EN_ANY)
		return Common::U32String(spot->name);
	const Common::U32String name = vm._strings.hotspotName(vm._room->id, id, vm._demo);
	return name.empty() ? vm._strings.translate(spot->name) : name;
}

void RunawayEngine::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) {
	if (!_inMenu && canSaveGameStateCurrently() && !_inventory)
		HotspotSource::getHotspotPositions(hotspots, Common::Rect(0, kRunawayViewportTop,
			kRunawayScreenWidth, kRunawayViewportTop + kRunawayViewportHeight));
}

Graphics::HotspotRenderer *RunawayEngine::createHotspotRenderer() {
	return createHollywoodHotspotRenderer();
}

void RunawayEngine::draw() {
	_screen.clear(0);
	if (_inventory) {
		_screen.copyRectToSurface(_bag, 0, kRunawayViewportTop, Common::Rect(_bag.w, _bag.h));
	} else {
		drawRoom();
	}
	// The viewport clips room artwork at both letterbox bars.
	_screen.fillRect(Common::Rect(0, 0, _screen.w, kRunawayViewportTop), 0);
	_screen.fillRect(Common::Rect(0, kRunawayViewportTop + kRunawayViewportHeight, _screen.w, _screen.h), 0);
	drawInterface();
	updateCursor();
	present(_screen);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
