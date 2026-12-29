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
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

static const uint kPlayerFrames = 253;
static const uint kDescriptorSize = 44;

bool RunawayEngine::loadPlayer(SceneId id) {
	const uint group = id / 1000;
	// Gina has separate sprite sets for the grave, grounds, crypt and vault.
	uint bank = group == 5 || group == 7 ? 18 : group == 6 ? 27 : 9;
	if (isChapter1(id)) {
		if (id == kGrave || id == kGallery || id == kCrack)
			bank = 0;
		else if (id == kUrnChamber)
			bank = 27;
		else if (id != kCemeteryPath && id != kCryptExterior && id != kCemeteryEntrance)
			bank = 18;
	}
	if (_bank == group && _spriteBank == bank && !_descriptors.empty())
		return true;
	_frames.clear();
	_spriteBank = bank;
	const char *archive = group == 1 ? "RESOURCE.SP1" : group == 3 ? "RESOURCE.SP3" : group == 5 ? "RESOURCE.SP7" :
		group == 6 ? "RESOURCE.SP6" : group == 7 ? "RESOURCE.SP5" : "RESOURCE.SP2";
	return _sprites.open(archive, group == 3 ? 18 : 36, true) &&
		_sprites.readVariableChunk(_spriteBank, _descriptors) &&
		_descriptors.size() == 8 * kPlayerFrames * kDescriptorSize;
}

bool RunawayEngine::loadGraphic(uint index, bool patch) {
	if (_graphics.contains(index))
		return true;
	RoomGraphic graphic;
	if (!graphic.load(_archive, index, patch ? RoomGraphic::kWidePatch : RoomGraphic::kWideAnimation))
		return false;
	_graphics[index] = Common::move(graphic);
	return true;
}

void RunawayEngine::drawAnimation(uint chunk, uint frame, bool patch, int offsetX) {
	if (!loadGraphic(chunk, patch)) {
		fail("Cannot read a Runaway 3 scene graphic");
		return;
	}
	_graphics[chunk].draw(_screen, Common::Point(offsetX - _camera.x, -_camera.y), frame, &_background);
}

bool RunawayEngine::loadPlayerFrame(uint facing, uint frame) {
	const uint key = facing * kPlayerFrames + frame;
	if (_frames.contains(key))
		return true;
	if (facing >= 8 || frame >= kPlayerFrames)
		return false;

	// One descriptor per cel, followed by a separate chunk per direction.
	// East and west have walking cels only. The unused descriptors are zero.
	const byte *entry = _descriptors.data() + key * kDescriptorSize;
	const uint chunk = _spriteBank + 1 + facing;
	const uint32 start = READ_LE_UINT32(entry);
	uint32 end = frame + 1 < kPlayerFrames ? READ_LE_UINT32(entry + kDescriptorSize) : 0;
	if (!end)
		end = _sprites.chunkSize(chunk);
	const uint32 body = READ_LE_UINT32(entry + 4), shadow = READ_LE_UINT32(entry + 8);
	Common::Array<byte> pixels;
	if (!body || body > 0xffff || shadow > 0xffff || end <= start || end - start > 2 * 1024 * 1024 ||
			!_sprites.readChunkRange(chunk, start, end - start, pixels))
		return false;
	return _frames[key].loadWideFrame(Common::move(pixels), body + shadow);
}

uint RunawayEngine::mouthFrame(bool background) const {
	// Each mouth shape has two consecutive cels, with eyes open and shut.
	const uint32 elapsed = background ? _ambientVoice.elapsed() : _time - _speechStart;
	return _audio.mouth(elapsed, background, 16) + (elapsed % 3100 >= 2950);
}

void RunawayEngine::advancePlayerIdle() {
	// Brian shifts his weight between two standing poses. Only the six
	// standing directions have these cels in the chapter's sprite bank.
	if (_state.facing == 2 || _state.facing == 6)
		return;
	if (_idleWait) {
		--_idleWait;
		return;
	}
	// Return through the neutral pose before shifting to the other side.
	if (_idleReverse) {
		if (_idleFrame == 144 || _idleFrame == 196) {
			_idleFrame = _idleFrame == 144 ? 196 : 144;
			_idleReverse = false;
		} else {
			--_idleFrame;
		}
		return;
	}
	switch (_idleFrame) {
	case 0:
		_idleFrame = _random.getRandomBit() ? 144 : 196;
		break;
	case 147:
	case 200:
		if (_choices.empty() && _random.getRandomBit())
			_idleFrame = _idleFrame == 147 ? 178 : 231;
		else
			_idleReverse = true;
		break;
	case 146:
	case 199:
		++_idleFrame;
		_idleWait = _random.getRandomNumberRng(30, 39);
		break;
	case 184:
	case 242:
		++_idleFrame;
		_idleWait = _random.getRandomNumberRng(20, 29);
		break;
	case 194:
	case 251:
		_idleFrame = _idleFrame == 194 ? 147 : 200;
		_idleWait = _random.getRandomNumberRng(30, 39);
		break;
	default:
		++_idleFrame;
	}
}

void RunawayEngine::drawPlayer() {
	const uint facing = _state.facing;
	const uint frame = _walk.active() ? _walk.frame() : _playerFrame ? _playerFrame : _idleFrame;
	if (!loadPlayerFrame(facing, frame)) {
		fail("Cannot load a Runaway 3 walking sprite");
		return;
	}
	_actor.clear(0);
	_frames[facing * kPlayerFrames + frame].draw(_actor, Common::Point());
	if (_speaking && !_npc && facing != 2 && facing != 6) {
		const uint head = 19 + mouthFrame();
		if (loadPlayerFrame(facing, head))
			_frames[facing * kPlayerFrames + head].draw(_actor, Common::Point());
	}

	// The body and shadow descriptors give separate inclusive bounds.
	const byte *entry = _descriptors.data() + (facing * kPlayerFrames + frame) * kDescriptorSize;
	Common::Rect bounds;
	for (uint i = 0; i < 2; ++i) {
		const byte *rect = entry + 12 + i * 16;
		if (!READ_LE_UINT32(entry + 4 + i * 4))
			continue;
		const uint32 x = READ_LE_UINT32(rect), y = READ_LE_UINT32(rect + 4);
		const uint32 right = READ_LE_UINT32(rect + 8), bottom = READ_LE_UINT32(rect + 12);
		if (x > right || y > bottom || right >= (uint)_actor.w || bottom >= (uint)_actor.h) {
			fail("Invalid Runaway 3 player bounds");
			return;
		}
		const Common::Rect part(x, y, right + 1, bottom + 1);
		if (i == 0)
			bounds = part;
		else
			bounds.extend(part);
	}
	const float scale = playerScale(_state.position);
	const int left = _state.position.x - _camera.x + (int)((bounds.left - 360) * scale);
	const int top = _state.position.y - _camera.y + (int)((bounds.top - 600) * scale);
	_screen.transBlitFrom(_actor, bounds, Common::Rect(left, top,
			left + (int)(bounds.width() * scale), top + (int)(bounds.height() * scale)), 0);
}

} // End of namespace Runaway3
} // End of namespace Hollywood
