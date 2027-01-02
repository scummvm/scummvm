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
#include "hollywood/debug.h"
#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

bool NextBigThingEngine::loadBackground() {
	return loadPicture(_archive, _room.background, _background) && _background.w == _room.width && _background.h == _room.height;
}

void NextBigThingEngine::changeBackground(uint chunk) {
	_room.background = chunk;
	if (!loadBackground())
		fail("Cannot load a scene");
}

bool NextBigThingEngine::loadCovers() {
	// They are DDS pictures with only the alpha.
	const uint kHeaderSize = 128;
	_covers.resize(_room.covers.size());
	for (uint i = 0; i < _covers.size(); ++i) {
		if (!_archive.readChunkRange(_room.covers[i], kHeaderSize, _room.width * _room.height, _covers[i]))
			return false;
	}
	return true;
}

bool NextBigThingEngine::isSecondDream() const {
	return chapter() == 5 && _state.room >= kOtherElevatorPanel;
}

bool NextBigThingEngine::loadChapter(uint chapter) {
	// The items of chapter 1 are in RESOURCE.A00: five sheets of cursors, like the ones of the interface, and their pictures.
	const uint kCursorChunk = 4, kIconChunk = 5;
	const Common::Path name = itemArchive(chapter, isSecondDream());
	if (_itemArchive == name)
		return true;
	_itemArchive.clear();
	// Every chapter has its own items: the one in the hand is not there any more.
	_held = 0;
	_character = chapter == 1 || chapter == 4 || chapter == 5 ? kLiz : kDan;
	static const GameAudio::Echo temple = {0.5f, 0.1f, 0.3f}, dream = {1, 0.1f, 0.1f};
	_audio.setEcho(chapter == 3 ? &temple : chapter == 5 ? &dream : nullptr);
	stopSounds();
	ChunkArchive archive;
	if (!_audio.loadVoices(chapter) || !openArchive(archive, name) || !loadPicture(archive, kCursorChunk, _itemCursors) ||
			!_itemIcons.load(archive, kIconChunk, RoomGraphic::kWideAnimation))
		return false;
	_itemArchive = name;
	return true;
}

const Room *NextBigThingEngine::findRoom(uint id) {
	static const Room *const rooms[] = {
		&kScene101, &kScene102, &kScene103, &kScene104, &kScene105, &kScene106, &kScene107, &kScene108,
		&kScene110, &kScene201, &kScene202, &kScene203, &kScene204, &kScene206, &kScene208, &kScene301,
		&kScene302, &kScene303, &kScene304, &kScene305, &kScene309, &kScene310, &kScene401, &kScene402,
		&kScene404, &kScene405, &kScene406, &kScene421, &kScene501, &kScene502, &kScene503, &kScene504,
		&kScene505, &kScene506, &kScene507, &kScene508, &kScene511, &kScene512, &kScene514, &kScene515,
		&kScene516, &kScene517, &kScene601, &kScene602, &kScene603, &kScene604, &kScene605, &kScene607,
		&kScene608
	};
	for (const Room *room : rooms) {
		if ((uint)room->id == id)
			return room;
	}
	return nullptr;
}

bool NextBigThingEngine::loadRoom(uint id) {
	_graphics.clear();
	_archive.close();
	const Room *room = findRoom(id);
	if (!room || !_room.load(*room))
		return false;
	room->scene.adjustRoom(*this, _room);
	// Room 101 is in RESOURCE.A01 and room 507 in RESOURCE.E07.
	const Common::Path name(Common::String::format("RESOURCE.%c%02u", 'A' + id / 100 - 1, id % 100));
	if (!openArchive(_archive, name) || !loadBackground())
		return false;
	if (!_room.maps)
		_map = RoomMap();
	else if (!_map.load(_archive, _room.maps, _room.width, _room.height))
		return false;
	// Where nobody walks there can be no routes.
	if (_room.hasPlayer && !_walkMap.load(_archive, _room.routes))
		return false;
	if (!loadCovers() || (_room.hasPlayer && !loadPlayer(id / 100, _room.sprites)))
		return false;
	_scene = &room->scene;
	return true;
}

bool NextBigThingEngine::openRoom(uint id) {
	if (!running())
		return false;
	debugC(1, kDebugScene, "The Next BIG Thing: room %u", id);
	_state.room = id;
	if (!loadChapter(id / 100) || !loadRoom(id)) {
		fail("Cannot load a scene");
		return false;
	}
	_zone = 0;
	if (!_room.hasPlayer)
		_camera = Common::Point();
	for (Actor &actor : _actors)
		actor = Actor();
	Common::fill(_sceneValues, _sceneValues + kSceneValueCount, 0);
	for (Effect &effect : _ownEffects)
		effect.fadeOut(200);
	_actorTime = 0;
	_animation = _companion = -1;
	_light = _lightWanted = 1;
	_inConversation = _fading = false;
	_action = Action();
	_spot = _exitSpot = 0;
	_inventory = false;
	updateSounds();
	_scene->init(*this);
	return _error.getCode() == Common::kNoError;
}

void NextBigThingEngine::enter(uint id, uint way, bool atOnce) {
	_way = way;
	if (openRoom(id))
		_scene->enter(*this, way, atOnce);
}

void NextBigThingScene::enter(NextBigThingEngine &vm, uint way, bool atOnce) const {
	vm.comeIn(way, atOnce);
}

void NextBigThingEngine::comeIn(uint way, bool atOnce) {
	const Entrance *entrance = _room.findEntrance(way);
	if (!entrance)
		return;
	const Common::Point place(entrance->x, entrance->y);
	if (atOnce) {
		placePlayer(place, entrance->facing);
	} else {
		placePlayer(Common::Point(entrance->fromX, entrance->fromY), entrance->fromFacing, entrance->frame);
		walkInView(place, entrance->facing);
	}
}

void NextBigThingEngine::placePlayer(Common::Point position, byte facing, byte frame) {
	_state.position = position;
	_state.facing = facing;
	_walk.reset(position, frame);
	_idleFrame = _idleTime = 0;
	updatePlace();
}

void NextBigThingEngine::updatePlace() {
	// Between two zones the player is still in the last one.
	if (const byte zone = _map.firstZone(_state.position))
		_zone = zone;
	_camera = _room.camera(_state.position);
	// The screen goes there little by little after a double click.
	if (_fading) {
		const float left = 1 - MIN<uint32>(_time - _fadeTime, kFadeSteps * kFrameTime) / (float)(kFadeSteps * kFrameTime);
		_camera += Common::Point((_fadeCamera.x - _camera.x) * left, (_fadeCamera.y - _camera.y) * left);
	}
}

void NextBigThingEngine::panCamera(Common::Point corner, uint duration) {
	const Common::Point from = _camera;
	const uint32 start = gameTime();
	while (running() && _camera != corner) {
		const float part = poll(false) ? 1 : MIN((gameTime() - start) / (float)duration, 1.0f);
		_camera = from + Common::Point((corner.x - from.x) * part, (corner.y - from.y) * part);
		tick();
	}
}

void NextBigThingEngine::startWalk(Common::Point target, byte facing, bool stop) {
	// How long the steps of each player are, clockwise from north.
	static const byte strides[][8] = {{11, 28, 48, 28, 11, 28, 48, 28}, {8, 19, 33, 19, 8, 19, 33, 19}};
	_walkMap.findPath(_room, _map, _state.position, _zone, target, _walk.waypoints());
	_walk.start(_room, _map, strides[_character], _state.facing, facing, stop);
}

void NextBigThingEngine::walkInView(Common::Point target, byte facing, bool stop) {
	if (!running())
		return;
	startWalk(target, facing, stop);
	finishWalk();
}

void NextBigThingEngine::finishWalk() {
	while (running() && _walk.active()) {
		if (poll(false))
			_walk.finish(_state.position, _state.facing);
		tick();
	}
	updatePlace();
}

byte NextBigThingEngine::facingSpot(byte spot) const {
	return WalkPath::facingTo(_state.position, _room.hotspots[spot].turnPoint, false);
}

void NextBigThingEngine::walkToSpot(byte spot) {
	walkInView(_room.hotspots[spot].walkPoint, _room.hotspots[spot].facing);
}

void NextBigThingEngine::walkTo(int x, int y, byte facing) {
	walkInView(Common::Point(x, y), facing);
}

void NextBigThingEngine::animate(uint chunk, uint first, int last, int companion) {
	if (!running())
		return;
	if (!loadGraphic(chunk) || (companion >= 0 && !loadGraphic(companion))) {
		fail("Cannot read an animation");
		return;
	}
	const int end = last < 0 ? (int)_graphics[chunk].frameCount() - 1 : last;
	const bool reverse = (int)first > end;
	const uint length = reverse ? first - end : end - first;
	const uint32 start = gameTime();
	while (running()) {
		const uint elapsed = (gameTime() - start) / kFrameTime;
		if (poll(false) || elapsed > length)
			break;
		hold(chunk, reverse ? first - elapsed : first + elapsed, companion);
		tick();
	}
	_animation = _companion = -1;
}

void NextBigThingEngine::hold(uint chunk, uint frame, int companion, bool talks) {
	_animation = chunk;
	_companion = companion;
	_frame = frame;
	_animationTalks = talks;
}

void NextBigThingEngine::startGesture(uint chunk, uint frame) {
	animate(chunk, 1, frame);
	hold(chunk, frame, -1, true);
}

void NextBigThingEngine::endGesture() {
	animate(_animation, _frame - 1, 0);
}

bool NextBigThingEngine::hasItem(byte item) const {
	for (byte id : _state.items) {
		if (id == item)
			return true;
	}
	return false;
}

void NextBigThingEngine::addItem(byte item) {
	if (!hasItem(item))
		_state.items.push_back(item);
	_state.statistics.count(Statistics::kItems);
}

void NextBigThingEngine::removeItem(byte item) {
	for (uint i = 0; i < _state.items.size(); ++i) {
		if (_state.items[i] == item)
			_state.items.remove_at(i);
	}
	if (_held == item)
		_held = 0;
}

void NextBigThingEngine::take(byte item, int row, uint variant, uint room, uint32 other) {
	// Something that was inside another item is taken with the bag already open.
	const bool open = _inventory;
	if (!open)
		toggleInventory();
	wait(500);
	addItem(item);
	wait(500);
	playInterfaceSound(1);
	_spot = item;
	_cursorStart = _time;
	if (row >= 0)
		speak(TextStore::textId(room ? room : _room.texts, row, variant));
	if (other)
		speak(other);
	_spot = 0;
	wait(500);
	if (!open)
		toggleInventory();
}

void NextBigThingEngine::turnDial(uint sample, float volume, float step) {
	// Three of the four noises.
	const uint first = _random.getRandomNumber(3);
	for (uint i = 0; i < 3; ++i) {
		playEffect(sample + (first + 3 * i) % 4, 0.25f, volume - i * step);
		wait(1000);
	}
}

void NextBigThingEngine::refuse() {
	// Another cursor tells that the item does nothing there.
	playInterfaceSound(12);
	_refusing = true;
	wait(500);
	_refusing = false;
}

NextBigThingEngine::ItemInfo NextBigThingEngine::itemInfo(byte item) const {
	switch (chapter()) {
	case 1: return chapter1Item(item);
	case 2: return chapter2Item(item);
	case 3: return chapter3Item(item);
	case 4: return chapter4Item(item);
	case 5: return chapter5Item(item);
	case 6: return chapter6Item(item);
	default: return ItemInfo(0, 0, 0);
	}
}

void NextBigThingEngine::showItem(byte item, uint row, uint variant, int second, int third, int room) {
	// The line starts with the movie, that stays on the last picture until the player has said everything.
	const ItemInfo &info = itemInfo(item);
	const uint texts = room < 0 ? chapter() * 100 : room;
	const uint32 id = TextStore::textId(texts, row, variant);
	int line = _texts.find(id);
	startLine(line);
	const Common::String movie = Common::String::format("V%c%u0", 'A' + chapter() - 1, isSecondDream() ? 5 : 0);
	playMovie(movie, true, info.firstFrame, info.lastFrame);
	finishSpeech();
	while (_texts.id(++line) / 10 == id / 10 && startLine(line))
		finishSpeech();
	if (second >= 0)
		speak(TextStore::textId(texts, row, second));
	if (third >= 0)
		speak(TextStore::textId(texts, row, third));
	_closeup.free();
}

uint NextBigThingEngine::nextLine(Flag flag, uint count) {
	// The first lines come in their order, then one of them by chance.
	return _state.flags[flag] < count ? _state.flags[flag]++ : _random.getRandomNumber(count - 1);
}

uint NextBigThingEngine::nextLineAfter(Flag flag, bool happened) {
	if (!happened)
		return nextLine(flag, 2);
	if (_state.flags[flag] > 2)
		return _random.getRandomNumber(2);
	_state.flags[flag] = 3;
	return 2;
}

void NextBigThingEngine::examine(byte item) {
	switch (chapter()) {
	case 1: examineChapter1(item); break;
	case 2: examineChapter2(item); break;
	case 3: examineChapter3(item); break;
	case 4: examineChapter4(item); break;
	case 5: examineChapter5(item); break;
	case 6: examineChapter6(item); break;
	default: break;
	}
}

void NextBigThingEngine::combine(byte item) {
	switch (chapter()) {
	case 1: combineChapter1(item); break;
	case 2: combineChapter2(item); break;
	case 3: combineChapter3(item); break;
	case 4: combineChapter4(item); break;
	case 5: combineChapter5(item); break;
	case 6: combineChapter6(item); break;
	default: break;
	}
}

void NextBigThingEngine::useNothing(Flag flag, uint row) {
	// Three lines in their order, and then the first one half of the times.
	byte &count = _state.flags[flag];
	inventoryLine(row, count < 3 ? count++ : _random.getRandomBit() ? 0 : 1 + _random.getRandomBit());
}

void NextBigThingEngine::startAction(byte spot, Verb verb) {
	// The action comes when the player gets there. Meanwhile another click can change everything.
	const bool wandering = !_action.spot;
	_action = Action();
	_busy = true;
	restPlayer();
	_busy = false;
	if (!spot) {
		Common::Point target = _mouse + _camera;
		if (!_room.hasPlayer || !_scene->adjustWalkTarget(*this, target))
			return;
		WalkMap::projectToFloor(_map, _room.floor, target);
		if (!wandering || !_walk.goesTo(target))
			startWalk(target, 0xff);
		return;
	}
	_action.spot = spot;
	_action.verb = verb;
	_action.item = _held;
	// Where the player cannot walk the action comes at once.
	if (!_room.hasPlayer)
		return;
	const RoomInfo::Hotspot &hotspot = _room.hotspots[spot];
	switch (_held ? hotspot.itemApproaches.getValOrDefault(_held, RoomInfo::kStay) : hotspot.approaches[verb]) {
	case RoomInfo::kWalk:
		startWalk(hotspot.walkPoint, hotspot.facing);
		break;
	case RoomInfo::kWalkAway:
		startWalk(hotspot.walkPoint, 0xff, false);
		break;
	case RoomInfo::kStay:
		startWalk(_state.position, 0xff);
		break;
	default:
		startWalk(_state.position, facingSpot(spot));
		break;
	}
}

void NextBigThingEngine::runAction() {
	const Action action = _action;
	_action = Action();
	_busy = true;
	_atOnce = action.atOnce;
	_spot = 0;
	const RoomInfo::Hotspot &hotspot = _room.hotspots[action.spot];
	if (action.item && !hotspot.itemApproaches.contains(action.item)) {
		refuse();
	} else if (!action.item && action.verb == kGo && hotspot.exit) {
		enter(hotspot.exit / 10, hotspot.exit % 10, action.atOnce);
	} else {
		_scene->performAction(*this, action.spot, action.verb, action.item);
	}
	_busy = false;
}

bool NextBigThingEngine::jump() {
	// The player fades away while it goes on, and comes back at the end of its way.
	if (_walk.stepsLeft() < kFadeSteps + 4)
		return false;
	_ghostWalk = _walk;
	_ghost = playerFigure();
	_fading = true;
	_fadeTime = _time;
	_fadeCamera = _camera;
	_state.statistics.count(Statistics::kSteps, _walk.stepsLeft() - kFadeSteps);
	_walk.skipTo(kFadeSteps, _state.position, _state.facing);
	updatePlace();
	return true;
}

void NextBigThingScene::draw(NextBigThingEngine &vm) const {
	vm.drawActor(0);
}

void NextBigThingEngine::drawRoom() {
	_screen.simpleBlitFrom(_background, Common::Rect(_camera.x, _camera.y, _camera.x + kWidth, _camera.y + kHeight), Common::Point());
	_scene->draw(*this);
}

void NextBigThingEngine::waitForActor(uint actor, byte state) {
	while (running() && _actors[actor].state() != state) {
		if (poll(false)) {
			_actors[actor].set(state);
			break;
		}
		tick();
	}
}

void NextBigThingEngine::waitForActors() {
	while (running() && (_event || !_scene->areActorsStill(*this))) {
		poll(false);
		tick();
	}
}

void NextBigThingEngine::drawActor(uint behind) {
	// In a room without a floor there can be an animation of the player.
	if (_playerHidden || (!_room.hasPlayer && _animation < 0))
		return;
	if (_animation < 0) {
		// After a double click there are two of them, one that comes and one that goes.
		const float leaving = _fading ? (float)_walk.stepsLeft() / kFadeSteps : 0;
		const bool ghostInFront = _ghost.position.y > _state.position.y;
		const bool ghost = leaving > 0 && _scene->isBehind(*this, _ghost.position, _ghost.zone) == behind;
		if (ghost && !ghostInFront)
			drawPlayer(_ghost, leaving);
		if (leaving < 1 && _scene->isBehind(*this, _state.position, _zone) == behind)
			drawPlayer(playerFigure(), 1 - leaving);
		if (ghost && ghostInFront)
			drawPlayer(_ghost, leaving);
		return;
	}
	if (_scene->isBehind(*this, _state.position, _zone) != behind)
		return;
	// Something else moves together with the player: behind it, or in front.
	const bool front = _scene->isCompanionInFront();
	if (_companion >= 0 && !front)
		drawAnimation(_companion, _frame);
	drawAnimation(_animation, _frame + (_animationTalks ? face(isPlayerTalking()) : 0));
	if (_companion >= 0 && front)
		drawAnimation(_companion, _frame);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
