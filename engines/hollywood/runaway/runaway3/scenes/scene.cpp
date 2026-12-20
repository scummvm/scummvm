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

const Room *findRoom(uint id) {
	static const Room *const rooms[] = {&kScene2020, &kScene2030, &kScene2070, &kScene2100, &kScene2200, &kScene2990,
		&kScene5010, &kScene5030, &kScene5040, &kScene6020, &kScene6030, &kScene7010};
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
	if (!_archive.open(Common::Path(room.archive), room.chunkCount, true) || !loadBackground(room, room.backgroundChunk))
		return false;
	if (room.maskChunk && !loadRunawayMask(_archive, room.width, room.id == kIroningRoom ? kHeight : room.height, _mask, _maps, room.maskChunk))
		return false;
	return !room.routeChunk || (_archive.chunkSize(room.routeChunk) == 51 * 51 * (80 + 49) &&
		_archive.readVariableChunk(room.routeChunk, _routes));
}

void RunawayEngine::enter(SceneId id, Common::Point position, byte facing) {
	if (!running())
		return;
	const Room *room = findRoom(id);
	if (!room || !loadBank(id) || !loadRoom(*room)) {
		fail("Cannot load a Runaway 3 scene");
		return;
	}
	debugC(1, kDebugScene, "Runaway 3: room %d, position (%d, %d)", id, position.x, position.y);
	if (id == kBedroom || _state.room == kBedroom || id == kCasino ||
			id == kSession || id == kAlley || id == kLadder)
		_music.stop();
	_ambientVoice.stop();
	_musicCue.stop();
	if (id / 1000 != _state.room / 1000 || id == kSession) {
		for (SoundChannel &channel : _ambience)
			channel.stop();
	}
	_state.room = id;
	updateAmbience();
	_state.position = position;
	_state.facing = facing;
	_walk.reset(position);
	_camera = Common::Point(0, position.y >= kHeight ? _background.h - kHeight : 0);
	if (_background.w > kWidth)
		_camera.x = CLIP<int>(position.x - kWidth / 2, 0, _background.w - kWidth);
	_idleFrame = _idleWait = 0;
	_npcFrame = _actorTime = 0;
	if (id == kCorridor)
		_ernieDelay = _random.getRandomNumberRng(36, 74) * 3;
	_npcReverse = _idleReverse = false;
	_inventory = false;
	_toolbarTime = 0;
	_held = _spot = 0;
	_verb = kLook;
	_subtitle.clear();
	_time = _system->getMillis();
}

void RunawayEngine::updateCamera() {
	if (_background.w > kWidth) {
		const int x = _state.position.x;
		_camera.x = CLIP<int>(CLIP<int>(_camera.x, x - kWidth + 320, x - 320), 0, _background.w - kWidth);
	}
}

float RunawayEngine::playerScale(Common::Point pos) const {
	// Perspective planes from the room's reference points, in thousandths.
	float scale = 800;
	switch (_state.room) {
	case kAlley:
		if (pos.y < 436)
			scale = 4.84127f * pos.y - 1690.794f;
		else if (pos.y < 486)
			scale = 4 * pos.y - 1324;
		else
			scale = 2.06522f * pos.y - 383.696f;
		break;
	case kLadder:
		scale = MIN(1000.0f, 0.12618f * pos.x + 1.49431f * pos.y - 1186.162f);
		break;
	case kTent:
		if (pos.y < kHeight)
			scale = -0.16043f * pos.x + 3.72549f * pos.y - 1497.701f;
		else if (pos.y < 1376)
			scale = 1.03306f * pos.y - 421.488f;
		else
			scale = 1.6129f * pos.y - 1220.968f;
		break;
	case kCamp:
		scale = 1.23457f * pos.y - 270.370f;
		break;
	case kIroningRoom:
		scale = 0.04901f * pos.x + 2.12633f * pos.y - 384.557f;
		break;
	case kCorridor:
		if (pos.x < 1368)
			scale = 0.082f * pos.x + 3.1024f * pos.y - 1081.52f;
		else
			scale = -0.0341f * pos.x + 3.2656f * pos.y - 1022.09f;
		break;
	case kBedroom:
		if (pos.y < kHeight)
			scale = -0.152f * pos.x + 1.2334f * pos.y + 340.71f;
		else
			scale = MIN(1000.0f, 3.1818f * pos.y - 3298.64f);
		break;
	default:
		break;
	}
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

void RunawayEngine::walkInView(Common::Point target, byte facing) {
	if (!running())
		return;
	const RunawayWalkMap map(_background.w, _mask.size() / _background.w, _mask, _maps, &_routes, 51);
	_walk.reset(_state.position);
	_walk.findPath(map, target);
	for (RunawayWalkWaypoint &waypoint : _walk.waypoints())
		waypoint.scale = playerScale(waypoint.position);
	_walk.start(_state.facing, facing, playerScale(_state.position), RunawayWalkPath::kTurtle);
	while (running() && _walk.active()) {
		if (poll(false))
			_walk.finish(_state.position, _state.facing);
		tick();
	}
	updateCamera();
}

void RunawayEngine::walkTo(int x, int y, byte facing) {
	if (_state.room == kBedroom && ((y >= kHeight) != (_camera.y != 0)))
		switchView();
	walkInView(Common::Point(x, y), facing);
}

byte RunawayEngine::hotspotAt(Common::Point pos) const {
	if (!_screen.getBounds().contains(pos) || _mask.empty())
		return 0;
	if (_toolbarTime && pos.y < 132 && pos.x >= 394 && pos.x < 886) {
		if (pos.x < 586)
			return pos.x < 490 ? kHelpButton : kHotspotsButton;
		if (pos.x < 694)
			return kInventoryButton;
		return pos.x < 790 ? kAlmanacButton : kMenuButton;
	}
	pos += _camera;
	const uint pixel = pos.y * _background.w + pos.x;
	if (pixel >= _mask.size())
		return 0;
	const byte color = _mask[pixel];
	const byte spot = _maps[256 + color];
	if (_state.room == kTent) {
		if ((!_camera.y && pos.x >= 898 && pos.y >= 105) ||
				(_camera.y && pos.x <= 630 && pos.y >= kHeight + 105))
			return kTurnAround;
		if (spot == 8)
			return 0;
		if (spot == 5 && _state.flags[kGrenadeUSB])
			return 4;
	}
	if (_state.room == kLadder && spot >= 7)
		return 0;
	if (_state.room == kIroningRoom) {
		// The cord and funnel appear on the second visit in chapter 6.
		if (spot == 8 || spot == 9)
			return 0;
		if (spot == 4 && !_state.flags[kMarkedScarf])
			return 2;
		if (spot == 6 && !_state.flags[kBucketOnWindow])
			return 1;
	}
	if (_state.room == kBedroom) {
		// Walking into either foreground strip reverses the camera.
		if (_maps[color] == (_camera.y ? 5 : 4) || pos.y - _camera.y >= kHeight - 38)
			return kTurnAround;
		// Marcelo uncovers parts of the poster and the wardrobe as he sits.
		const bool seated = _npcFrame >= 116 && _npcFrame <= 121;
		switch (spot) {
		case 10: return 18;
		case 13: return seated ? 11 : 1;
		case 14:
		case 21: return 1;
		case 23: return seated ? 0 : 22;
		case 24: return 22;
		case 25: return seated ? 18 : 22;
		case 29: return 19;
		default: break;
		}
	}
	if (_state.room == kCorridor && spot == 9)
		return 17;
	return spot;
}

Common::U32String RunawayEngine::hotspotName(byte id) const {
	if (_state.room == kIroningRoom && id == 11)
		return _strings.caption(1, roomNumber(kIroningRoom), _state.flags[kSeenChute] ? 21 : 20);
	if (id == kTurnAround)
		return _strings.caption(2, roomNumber(_state.room), 0);
	if (id >= kHelpButton && id <= kMenuButton) {
		if (!_demo)
			return _strings.caption(7, 0, 154 + id - kHelpButton);
		static const uint labels[] = {189, 155, 156, 190, 158};
		return _strings.caption(7, 0, labels[id - kHelpButton]);
	}
	return _strings.caption(1, roomNumber(_state.room), id);
}

void RunawayEngine::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) {
	if (!_busy && !_inventory && !_menu.isOpen() && _state.room != kEnd)
		HotspotSource::getHotspotPositions(hotspots, _screen.getBounds());
}

void RunawayEngine::animate(uint chunk, uint first, int last, int companion, uint32 speech) {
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
		_npc = false;
		_speaking = index >= 0 && _audio.playLine(index, _subtitle);
		_speechStart = _system->getMillis();
	}
	const bool reverse = (int)first > end;
	const uint length = reverse ? first - end : end - first;
	uint nextCue = 0;
	const uint32 start = _system->getMillis();
	while (running()) {
		const uint elapsed = (_system->getMillis() - start) / kFrameTime;
		if (elapsed > length || poll(false))
			break;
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

void RunawayEngine::doAction(byte spot, Verb verb, byte item) {
	switch (_state.room) {
	case kCorridor: corridorAction(spot, verb, item); break;
	case kBedroom: bedroomAction(spot, verb, item); break;
	case kPhotos: photoAction(spot, verb, item); break;
	case kAlley: alleyAction(spot, verb, item); break;
	case kLadder: ladderAction(spot, verb, item); break;
	case kTent: tentAction(spot, verb, item); break;
	case kCamp: campAction(spot, verb, item); break;
	case kIroningRoom: ironingAction(spot, verb, item); break;
	default: break;
	}
}

void RunawayEngine::drawRoom() {
	const Common::Rect view(_camera.x, _camera.y, _camera.x + kWidth, _camera.y + kHeight);
	_screen.blitFrom(_background, view, Common::Point());
	switch (_state.room) {
	case kCorridor: drawCorridor(); break;
	case kCasino: drawCasino(); break;
	case kGabbo: drawGabbo(); break;
	case kBedroom: drawBedroom(); break;
	case kPhotos: drawPhotos(); break;
	case kEnd: drawEnd(); break;
	case kHelpRoom:
		if (_animation == 10)
			drawAnimation(10, _frame);
		else
			drawAnimation(2, _speaking ? mouthFrame() : 0);
		break;
	case kAlley: drawAlley(); break;
	case kLadder: drawLadder(); break;
	case kSession: drawSession(); break;
	case kTent: drawTent(); break;
	case kCamp: drawCamp(); break;
	case kIroningRoom: drawIroningRoom(); break;
	}
}

void RunawayEngine::drawActor() {
	if (_companion >= 0 && !(_state.room == kBedroom && _companion == 18))
		drawAnimation(_companion, _frame);
	if (_animation >= 0) {
		const bool talking = _speaking && !_npc &&
			((_state.room == kBedroom && ((_animation == 14 && _frame == 59) || _animation == 16)) ||
			 (_state.room == kAlley && ((_animation == 17 && _frame == 9) || (_animation == 13 && _frame == 14))) ||
			 (_state.room == kTent && _animation == 9 && _frame == 16));
		drawAnimation(_animation, _frame + (talking ? mouthFrame() : 0));
	} else {
		drawPlayer();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
