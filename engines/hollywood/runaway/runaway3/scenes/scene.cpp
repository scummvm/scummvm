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
#include "common/system.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room *RunawayEngine::findRoom(uint id) const {
	if (_demo && id == kBedroom)
		return &kDemoBedroom;

	static const Room *const rooms[] = {
		&kScene1010, &kScene1020, &kScene1030, &kScene1040, &kScene1050, &kScene1060,
		&kScene1070, &kScene1080, &kScene1090, &kScene1100, &kScene1110, &kScene1120,
		&kScene2010, &kScene2020, &kScene2030, &kScene2040, &kScene2050, &kScene2070,
		&kScene2080, &kScene2100, &kScene2110, &kScene2120, &kScene2130, &kScene2140,
		&kScene2150, &kScene2160, &kScene2190, &kScene2200, &kScene2990,
		&kScene3010, &kScene3020, &kScene3030, &kScene3060, &kScene3070,
		&kScene3080, &kScene3090, &kScene3100, &kScene3110, &kScene3120, &kScene3150,
		&kScene5010, &kScene5030, &kScene5040,
		&kScene6010, &kScene6020, &kScene6030, &kScene6040, &kScene6050, &kScene6060,
		&kScene6070, &kScene6100, &kScene6110, &kScene7010, &kScene8010};
	for (const Room *room : rooms) {
		if (room->id == id)
			return room;
	}
	return nullptr;
}

bool RunawayEngine::loadBackground(const Room &room, uint chunk) {
	Common::Array<byte> pixels;
	return _archive.readVariableChunk(chunk, pixels) && decodeRunawaySurface(pixels, room.width, room.height, _background);
}

bool RunawayEngine::loadRoom(const Room &room) {
	_graphics.clear();
	_mask.clear();
	_maps.clear();
	_routes.clear();
	_archive.close();
	const uint background = room.scene.backgroundChunk(*this, room.backgroundChunk);
	if (!_archive.open(Common::Path(room.archive), room.chunkCount, true) || !loadBackground(room, background))
		return false;
	if (!room.scene.loadExtraGraphics(*this) || !loadWalkMap(room))
		return false;
	_scene = &room.scene;
	return true;
}

bool RunawayEngine::loadWalkMap(const Room &room) {
	// A scene can replace the mask without changing rooms.
	_hotspotForceRedraw = true;
	uint mask = room.maskChunk;
	uint routes = room.routeChunk;
	// These archives supply a new mask, colour tables and routes as a set.
	room.scene.mapChunks(*this, mask, routes);
	const uint maskHeight = room.scene.maskHeight(room.height);
	if (mask && !loadRunawayMask(_archive, room.width, maskHeight, _mask, _maps, mask))
		return false;
	return !routes || (_archive.chunkSize(routes) == 51 * 51 * (80 + 49) &&
		_archive.readVariableChunk(routes, _routes));
}

void RunawayEngine::enter(SceneId id, uint entrance) {
	const Room *room = findRoom(id);
	if (room)
		room->scene.enter(*this, entrance);
	else
		fail("Unknown Runaway 3 scene");
}

void RunawayEngine::enter(SceneId id, Common::Point position, byte facing, bool startAmbience) {
	if (!running())
		return;
	const Room *room = findRoom(id);
	if (!room || !loadBank(id) || !loadRoom(*room)) {
		fail("Cannot load a Runaway 3 scene");
		return;
	}
	debugC(1, kDebugScene, "Runaway 3: room %d, position (%d, %d)", id, position.x, position.y);
	const bool stayOutside = isCemeteryExterior(id) && isCemeteryExterior(_state.room);
	const bool stayInCrypt = (id == kCrypt && _state.room == kAngel) || (id == kAngel && _state.room == kCrypt);
	// Ernie's two music channels play only at the cemetery entrance.
	if (_state.room == kCemeteryEntrance && !_state.flags[kLuanneLeft]) {
		_music.stop();
		_musicCue.stop();
	}
	const bool stayInAlley = isAlleyExterior(id) && isAlleyExterior(_state.room);
	const bool changeScore = (id / 1000 == 6 && id != _state.room && !stayInAlley) ||
		(isChapter1(id) && !stayOutside && !stayInCrypt) ||
		(isChapter3(id) && (id == kPhoneCall || id == kSheriff || _state.room == kSheriff ||
			isCabinExterior(id) != isCabinExterior(_state.room)));
	if (id == kDucts || id == kGrille || id == kBars)
		_music.stop();
	if (changeScore || id == kBedroom || _state.room == kBedroom || id == kCasino || _state.room == kCasino ||
			id == kPalmer || _state.room == kPalmer || id == kSession)
		_music.stop();
	stopFightDialogue();
	stopAmbientSpeech();
	_quicklePhase = kQuiet;
	_quickleFrame = 0;
	if (!stayOutside && !stayInCrypt)
		_musicCue.stop();
	if (changeScore || id / 1000 != _state.room / 1000 || id == kSession || (!_demo && id / 1000 == 2)) {
		for (SoundChannel &channel : _ambience)
			channel.stop();
	}
	_state.room = id;
	if (startAmbience && !stayInCrypt)
		updateAmbience();
	_state.position = position;
	_state.facing = facing;
	_walk.reset(position);
	_camera = Common::Point(0, position.y >= kHeight ? _background.h - kHeight : 0);
	_scene->updateCamera(*this, true);
	_idleFrame = _idleWait = 0;
	_npcFrame = _actorTime = 0;
	_npcReverse = _idleReverse = false;
	_inventory = false;
	_toolbarTime = 0;
	_held = _spot = 0;
	_verb = kLook;
	if (!_speaking)
		_subtitle.clear();
	_time = _commandTime = _radiatorTime = _system->getMillis();
	if (isChapter1(id))
		_cemeteryCommands = CemeteryCommands();
	_radiatorAction = _scalesAction = _pokerTableAction = 0;
	_sinkholeAction = 0;
	_markerActions = 0;
	_photoBoardAction = _demo || (!_state.flags[kCasinoUnlocked] && _state.flags[kUsedPhotoBoard] == 1);
	_scene->init(*this);
}

int RunawayScene::cameraX(const RunawayEngine &vm, int x) const {
	return CLIP<int>(x, 0, MAX(0, vm._background.w - RunawayEngine::kWidth));
}

void RunawayScene::updateCamera(RunawayEngine &vm, bool initial) const {
	const int x = vm._state.position.x;
	if (initial)
		vm.setCameraX(x - RunawayEngine::kWidth / 2);
	else if (vm._background.w > RunawayEngine::kWidth)
		vm.setCameraX(CLIP<int>(vm._camera.x, x - RunawayEngine::kWidth + 320, x - 320));
}

void RunawayEngine::setCameraX(int x) {
	_camera.x = _scene->cameraX(*this, x);
}

void RunawayEngine::updateCamera() {
	_scene->updateCamera(*this, false);
}

byte RunawayEngine::walkZone() const {
	const Common::Point &pos = _state.position;
	const uint pixel = pos.y * _background.w + pos.x;
	return pixel < _mask.size() ? _maps[_mask[pixel]] : 0;
}

float RunawayEngine::playerScale(Common::Point pos) const {
	return _scene->playerScale(*this, pos);
}

void RunawayEngine::walkInView(Common::Point target, byte facing, uint32 speech, bool freeWalk) {
	if (!running())
		return;
	Common::Array<byte> floor;
	if (freeWalk) {
		if (_maps.empty() || !_scene->adjustWalkTarget(*this, target))
			return;
		// Exclude scripted exits from floor clicks without changing the saved map.
		for (uint i = 0; i < 256; ++i) {
			if (!_scene->canWalkToZone(*this, _maps[i])) {
				if (floor.empty())
					floor = _maps;
				floor[i] = 0;
			}
		}
	}
	const RunawayWalkMap map(_background.w, _mask.size() / _background.w, _mask, floor.empty() ? _maps : floor, &_routes, 51,
			_walk.active() ? _walk.zone() : 0);
	if (freeWalk) {
		if (!map.projectToFloor(target) || target.y < _camera.y || target.y >= _camera.y + kHeight)
			return;
		if (_walk.active() && target == _walk.waypoints().back().position) {
			_walk.finish(_state.position, _state.facing);
			updateCamera();
			return;
		}
	}
	_scene->beforeWalk(*this, map, target);
	// Floor clicks leave the event loop in control. Scripted actions wait for arrival.
	if (freeWalk)
		startWalk(map, target, facing);
	else
		walkSegment(map, target, facing, speech);
}

void RunawayEngine::startWalk(const RunawayWalkMap &map, Common::Point target, byte facing) {
	// A new destination mid-stride continues from the current walking cel.
	if (!_walk.active())
		_walk.reset(_state.position);
	_walk.findPath(map, target);
	for (RunawayWalkWaypoint &waypoint : _walk.waypoints())
		waypoint.scale = playerScale(waypoint.position);
	_walk.start(_state.facing, facing, playerScale(_state.position), RunawayWalkPath::kTurtle);
}

void RunawayEngine::stopWalk() {
	if (!_walk.active())
		return;
	_walk.clear();
	// The horizontal directions have no standing poses.
	if (_state.facing == 2 || _state.facing == 6)
		_state.facing = _state.facing == 2 ? 3 : 5;
}

void RunawayEngine::walkSegment(const RunawayWalkMap &map, Common::Point target, byte facing, uint32 speech, bool npc) {
	startWalk(map, target, facing);
	if (speech)
		speak(speech, npc);
	while (running() && _walk.active()) {
		if (poll(false))
			_walk.finish(_state.position, _state.facing);
		tick();
	}
	updateCamera();
}

void RunawayEngine::walkTo(int x, int y, byte facing) {
	if ((y >= kHeight) != (_camera.y != 0))
		_scene->changeView(*this);
	walkInView(Common::Point(x, y), facing);
}

byte RunawayEngine::hotspotAt(Common::Point pos) const {
	int right = pos.x + 1;
	return hotspotRun(pos, right);
}

byte RunawayEngine::hotspotRun(Common::Point pos, int &right) const {
	if (!_screen.getBounds().contains(pos) || _mask.empty())
		return 0;
	if (sheriffAvailable() && pos.y >= 640 && pos.y < 704) {
		if (pos.x < 1200)
			right = MIN(right, 1200);
		else if (pos.x < 1264) {
			right = MIN(right, 1264);
			return kSheriffButton;
		}
	}
	if (_toolbarTime && pos.y < 132) {
		static const int edges[] = {394, 490, 586, 694, 790, 886};
		for (uint i = 0; i < ARRAYSIZE(edges); ++i) {
			if (pos.x < edges[i]) {
				right = MIN(right, edges[i]);
				if (i)
					return kHelpButton + i - 1;
				break;
			}
		}
	}
	const int left = pos.x;
	pos += _camera;
	const uint pixel = pos.y * _background.w + pos.x;
	if (pixel >= _mask.size())
		return 0;
	const byte special = _scene->hotspotAt(*this, pos, right);
	if (special)
		return special;

	// Within a row the remaining hotspots depend only on the mask colour.
	const byte *run = _mask.data() + pixel;
	const byte color = *run;
	if (right > left + 1) {
		const int length = MIN<uint>(right - left, _mask.size() - pixel);
		int i = 1;
		while (i < length && run[i] == color)
			++i;
		right = left + i;
	}
	const byte spot = _maps[256 + color];
	return _scene->resolveHotspot(*this, spot, _maps[color], pos);
}

Common::U32String RunawayEngine::hotspotName(byte id) const {
	if (id == kSheriffButton)
		return _strings.caption(1, roomNumber(kSheriff), 30);
	if (id == kTurnAround)
		return _strings.caption(2, roomNumber(_state.room), 0);
	if (id >= kHelpButton && id <= kMenuButton) {
		if (!_demo || (id == kHelpButton && _restoredContent))
			return _strings.caption(7, 0, 154 + id - kHelpButton);
		static const uint labels[] = {189, 155, 156, 190, 158};
		return _strings.caption(7, 0, labels[id - kHelpButton]);
	}
	return _strings.caption(1, roomNumber(_state.room), _scene->hotspotLabel(*this, id));
}

bool RunawayEngine::hotspotsVisible() const {
	return !_busy && !_inventory && !_menu.isOpen() && _state.room != kEnd && !_mask.empty();
}

bool RunawayEngine::hotspotDirty() const {
	if (!hotspotsVisible())
		return _hotspotView.visible;

	// Flags and inventory affect both the mask interpretation and the labels.
	return !_hotspotView.visible || _hotspotView.room != _state.room || _hotspotView.camera != _camera ||
		_hotspotView.toolbar != (_toolbarTime != 0) || _hotspotView.items != _state.items ||
		memcmp(_hotspotView.flags, _state.flags, sizeof(_state.flags)) != 0 ||
		((_state.room == kBedroom || _state.room == kRecreation) && _hotspotView.npcFrame != _npcFrame);
}

void RunawayEngine::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) {
	_hotspotView.visible = hotspotsVisible();
	if (!_hotspotView.visible)
		return;

	_hotspotView.room = _state.room;
	_hotspotView.camera = _camera;
	_hotspotView.toolbar = _toolbarTime != 0;
	_hotspotView.npcFrame = _npcFrame;
	memcpy(_hotspotView.flags, _state.flags, sizeof(_state.flags));
	if (_hotspotView.items != _state.items)
		_hotspotView.items = _state.items;

	HotspotSource::getHotspotPositions(hotspots, _screen.getBounds());
}

void RunawayEngine::playPlayerFrames(uint first, uint last) {
	const uint32 start = _system->getMillis();
	const uint length = first > last ? first - last : last - first;
	while (running()) {
		const uint frame = (_system->getMillis() - start) / animationFrameTime();
		if (frame > length || poll(false))
			break;
		_playerFrame = first > last ? first - frame : first + frame;
		tick();
	}
	_playerFrame = 0;
}

void RunawayEngine::reachForItem(bool returning) {
	// Gina bends down, Brian uses the first three cels of the standing reach.
	const uint first = isChapter1(_state.room) ? 84 : 94;
	const uint last = isChapter1(_state.room) ? 93 : 96;
	playPlayerFrames(returning ? last : first, returning ? first : last);
}

void RunawayEngine::animate(uint chunk, uint first, int last, int companion, uint32 speech, bool npc) {
	if (!running())
		return;
	if (!loadGraphic(chunk) || (companion >= 0 && !loadGraphic(companion))) {
		fail("Cannot read a Runaway 3 animation");
		return;
	}
	const int end = last < 0 ? (int)_graphics[chunk].frameCount() - 1 : last;
	_animation = chunk;
	_companion = companion;
	// A short voice cue can accompany the action without stopping its playback.
	if (speech) {
		const int index = _audio.findLine(speech);
		_npc = npc;
		_speaking = index >= 0 && _audio.playLine(index, _subtitle);
		_speechStart = _system->getMillis();
	}
	const bool reverse = (int)first > end;
	const uint length = reverse ? first - end : end - first;
	uint nextCue = 0;
	const uint32 start = _system->getMillis();
	while (running()) {
		uint elapsed = (_system->getMillis() - start) / animationFrameTime();
		if (poll(false) || (elapsed > length && !(speech && _speaking)))
			break;
		// Hold the last pose if the accompanying line outlasts the action.
		elapsed = MIN(elapsed, length);
		_frame = reverse ? first - elapsed : first + elapsed;
		if (speech && _speaking && _system->getMillis() - _speechStart >= _audio.lineDuration()) {
			_speaking = false;
			_subtitle.clear();
		}
		while (nextCue <= elapsed) {
			animationSound(chunk, reverse ? first - nextCue : first + nextCue, reverse);
			++nextCue;
		}
		tick();
	}
	if (speech) {
		_audio.stopSpeech();
		_speaking = false;
		_subtitle.clear();
	}
	_animation = _companion = -1;
}

void RunawayScene::turnAround(RunawayEngine &vm, Common::Point) const {
	changeView(vm);
}

void RunawayEngine::doAction(byte spot, Verb verb, Common::Point position) {
	stopWalk();
	if (spot == kTurnAround) {
		_scene->turnAround(*this, position + _camera);
		return;
	}

	const byte item = _held;
	_held = 0;
	if (_ambientLine >= 0 && (_state.room == kWorkshop || (_state.room == kCorridor && _quicklePhase == kQuiet)))
		stopAmbientSpeech();
	if (_bank == 1 && canAskForDonation(spot, item)) {
		// The collection basket has replies about both Gina and the recipient.
		if (_random.getRandomBit())
			inventoryLine(54, _random.getRandomNumber(2));
		else
			inventoryLine(55, _random.getRandomBit());
		return;
	}
	if (_state.room == kOffice)
		_officeIdle = 0;
	if (_bank == 2 && item == kKurganBody && !(_state.room == kOffice && spot == 2) && _state.room != kTelevision) {
		inventoryLine(88, _state.flags[kTriedChecklist] ? _random.getRandomNumber(3) : 0);
		_state.flags[kTriedChecklist] = 1;
		return;
	}
	if (isVentilationFan(_state.room, spot)) {
		fanAction(verb, item);
		return;
	}
	_scene->performAction(*this, spot, verb, item);
}

void RunawayEngine::drawRoom() {
	_scene->prepareDraw(*this);
	const Common::Rect view(_camera.x, _camera.y, _camera.x + kWidth, _camera.y + kHeight);
	_screen.blitFrom(_background, view, Common::Point());
	_scene->draw(*this);
}

void RunawayEngine::drawActor(bool drawCompanion) {
	if (drawCompanion && _companion >= 0)
		drawAnimation(_companion, _frame);
	if (_animation >= 0) {
		const bool talking = _speaking && !_npc && _scene->speechPose(_animation, _frame);
		drawAnimation(_animation, _frame + (talking ? mouthFrame() : 0));
	} else {
		drawPlayer();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
