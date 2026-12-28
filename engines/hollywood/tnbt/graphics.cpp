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
#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

static const uint kDescriptorSize = 44;
// The player is drawn on a surface that has a transparent edge around it.
static const int kPlayerEdge = 1;
// The point of the pictures of the player that goes where the player is.
static const float kFeetX = 541 + kPlayerEdge, kFeetY = 890 + kPlayerEdge;
// A shadow of full strength is not opaque.
static const float kShadowAlpha = 160 / 255.0f;
// The player at rest, on its left foot, on its right foot, and with its hands in front.
enum { kRestFrame, kLeftFrame = 41, kRightFrame = 85, kGestureFrame = 111 };

bool NextBigThingEngine::openArchive(ChunkArchive &archive, const Common::Path &name) {
	Common::File file;
	return file.open(name) && archive.open(name, file.readUint32LE() / 4, true);
}

bool NextBigThingEngine::loadPlayer(uint chapter, uint sprites) {
	if (!openArchive(_sprites, Common::Path(Common::String::format("RESOURCE.SP%u", chapter))))
		return false;
	uint bank = sprites * 9;
	if (!_sprites.chunkSize(bank)) {
		// Room 108 asks for pictures that are not there: the player keeps the ones of the room before.
		if (!_descriptors.empty())
			return true;
		bank += 9;
	}
	_frames.clear();
	_spriteBank = bank;
	return _sprites.readVariableChunk(_spriteBank, _descriptors) &&
		_descriptors.size() == 8 * kPlayerFrames * kDescriptorSize;
}

bool NextBigThingEngine::loadPlayerFrame(uint facing, uint frame) {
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
	if (!body || body > 0xffff || shadow > 0xffff || end <= start || end - start > 8 * 1024 * 1024 ||
			!_sprites.readChunkRange(chunk, start, end - start, pixels))
		return false;
	return _frames[key].loadWideFrame(Common::move(pixels), body + shadow);
}

bool NextBigThingEngine::loadGraphic(uint chunk) {
	return _graphics.contains(chunk) || _graphics[chunk].load(_archive, chunk, RoomGraphic::kWideAnimation);
}

void NextBigThingEngine::drawAnimation(uint chunk, uint frame, byte alpha, Common::Point shift) {
	if (!loadGraphic(chunk)) {
		fail("Cannot read a scene graphic");
		return;
	}
	_graphics[chunk].draw(_screen, shift - _camera, frame, nullptr, RoomGraphic::kWhole, alpha);
}

Common::Rect NextBigThingEngine::playerBounds(byte facing, uint frame, RoomGraphic::Part part) const {
	// The body and shadow descriptors give separate inclusive bounds.
	const uint index = part == RoomGraphic::kShadow;
	const byte *entry = _descriptors.data() + (facing * kPlayerFrames + frame) * kDescriptorSize;
	const byte *rect = entry + 12 + index * 16;
	const uint32 x = READ_LE_UINT32(rect), y = READ_LE_UINT32(rect + 4);
	const uint32 right = READ_LE_UINT32(rect + 8), bottom = READ_LE_UINT32(rect + 12);
	if (!READ_LE_UINT32(entry + 4 + index * 4) || x > right || y > bottom || right >= kPlayerSize || bottom >= kPlayerSize)
		return Common::Rect();
	return Common::Rect(x + kPlayerEdge, y + kPlayerEdge, right + 1 + kPlayerEdge, bottom + 1 + kPlayerEdge);
}

uint NextBigThingEngine::mouthFrame() const {
	// Each mouth shape has two consecutive cels, with eyes open and shut.
	return _audio.mouth(_time - _speechStart) + isBlinking();
}

static uint nextRestFrame(uint frame, bool back) {
	switch (frame) {
	case kLeftFrame:
		return back ? 76 : 59;
	case kRightFrame:
		return back ? 120 : 103;
	case kGestureFrame:
		// The next one is for the eyes.
		return 113;
	case 75:
		return kLeftFrame;
	case 119:
		return kRightFrame;
	case 78:
	case 122:
		return kRestFrame;
	default:
		return frame + 1;
	}
}

void NextBigThingEngine::advancePlayerIdle() {
	// With nothing to do the player moves its weight to a side, and much later it does something with its hands.
	const uint kWeightDelay = 3500, kGestureDelay = 35500;
	if (!_room.hasPlayer || _walk.active() || _state.facing == 2 || _state.facing == 6) {
		_idleTime = 0;
		return;
	}
	if (_idleFrame == kRestFrame || _idleFrame == kLeftFrame || _idleFrame == kRightFrame) {
		_idleTime += kFrameTime;
		if (_idleTime < (_idleFrame == kRestFrame ? kWeightDelay : kGestureDelay))
			return;
		_idleTime = 0;
	} else if (_idleFrame == kGestureFrame && _random.getRandomNumber(99)) {
		return;
	}
	_idleFrame = _idleFrame != kRestFrame ? nextRestFrame(_idleFrame, false) : _random.getRandomBit() ? 37 : 79;
}

void NextBigThingEngine::restPlayer() {
	// Whatever it is doing has to end first.
	while (running() && _idleFrame != kRestFrame) {
		_idleFrame = nextRestFrame(_idleFrame, true);
		if (_idleFrame != kRestFrame)
			wait(kFrameTime);
	}
	_idleTime = 0;
}

void NextBigThingEngine::leanPlayer(bool right) {
	restPlayer();
	const uint last = right ? kRightFrame : kLeftFrame;
	for (_idleFrame = right ? 79 : 37; running() && _idleFrame != last; _idleFrame = nextRestFrame(_idleFrame, false))
		wait(kFrameTime);
}

NextBigThingEngine::Figure NextBigThingEngine::playerFigure() const {
	// A walk to an exit ends in the middle of a step.
	Figure figure = {_state.position, _state.facing, _zone, _walk.frame() ? _walk.frame() : _idleFrame};
	return figure;
}

void NextBigThingEngine::drawPlayerPart(const Figure &figure, float opacity, RoomGraphic::Part part, const Common::Rect &bounds) {
	const float scale = _room.playerHeight(_map, figure.position) / 1000.0f;
	const float lean = tanf(_room.playerSlope(_map, figure.position));
	const RoomInfo::PlayerLight light = _room.playerLight(_map, figure.position);
	const Common::Point feet = figure.position - _camera;
	Common::Array<const byte *> covers;
	for (uint i = 0; i < _covers.size(); ++i) {
		if (_scene->isCovered(_room.covers[i], figure.position, figure.zone))
			covers.push_back(_covers[i].data());
	}

	const int first = MAX<int>(0, feet.y + (bounds.top - kFeetY) * scale);
	const int last = MIN<int>(kHeight, feet.y + (bounds.bottom - kFeetY) * scale);
	for (int y = first; y < last; ++y) {
		// The feet stay in their place when the player leans.
		const float down = (y + 0.5f - feet.y) / scale + kFeetY - 0.5f;
		const float middle = kFeetX - lean * (kFeetY - down);
		const int left = MAX<int>(0, feet.x + (bounds.left - middle) * scale);
		const int right = MIN<int>(kWidth, feet.x + (bounds.right - middle) * scale);
		uint32 *out = (uint32 *)_screen.getBasePtr(left, y);
		for (int x = left; x < right; ++x, ++out) {
			const float across = (x + 0.5f - feet.x) / scale + middle - 0.5f;
			if (across < bounds.left || across >= bounds.right - 1 || down < bounds.top || down >= bounds.bottom - 1)
				continue;
			const uint32 *above = (const uint32 *)_actor.getBasePtr((int)across, (int)down);
			const uint32 *below = (const uint32 *)_actor.getBasePtr((int)across, (int)down + 1);
			const uint32 pixels[4] = {above[0], above[1], below[0], below[1]};
			if (!(pixels[0] | pixels[1] | pixels[2] | pixels[3]))
				continue;

			// Mix the four pixels. The colors are multiplied by the alpha, that goes from 0 to 1.
			const float side = across - (int)across, lower = down - (int)down;
			const float weights[4] = {(1 - side) * (1 - lower), side * (1 - lower), (1 - side) * lower, side * lower};
			float color[3] = {}, alpha = 0;
			for (uint i = 0; i < 4; ++i) {
				byte a, rgb[3];
				_actor.format.colorToARGB(pixels[i], a, rgb[0], rgb[1], rgb[2]);
				const float weight = weights[i] * a / 255;
				alpha += weight;
				for (uint j = 0; j < 3; ++j)
					color[j] += rgb[j] * weight;
			}
			float visible = opacity;
			for (const byte *cover : covers)
				visible *= 1 - cover[(y + _camera.y) * _room.width + x + _camera.x] / 255.0f;
			if (part == RoomGraphic::kShadow) {
				alpha *= light.shadow[3] / 100 * kShadowAlpha;
				for (uint i = 0; i < 3; ++i)
					color[i] = light.shadow[i] * alpha;
			} else {
				const float toRight = across / kPlayerSize, toBottom = down / kPlayerSize;
				for (uint i = 0; i < 3; ++i) {
					const float top = light.corners[0][i] * (1 - toRight) + light.corners[1][i] * toRight;
					const float bottom = light.corners[2][i] * (1 - toRight) + light.corners[3][i] * toRight;
					color[i] = MIN(255 * alpha, color[i] * (top * (1 - toBottom) + bottom * toBottom));
				}
			}
			byte rgb[3];
			_screen.format.colorToRGB(*out, rgb[0], rgb[1], rgb[2]);
			for (uint i = 0; i < 3; ++i)
				rgb[i] = rgb[i] + (color[i] - rgb[i] * alpha) * visible + 0.5f;
			*out = _screen.format.RGBToColor(rgb[0], rgb[1], rgb[2]);
		}
	}
}

void NextBigThingEngine::drawPlayer(const Figure &figure, float opacity) {
	// Towards the east and the west there are only the pictures of the steps.
	const uint kLastStep = 18;
	const bool side = figure.facing == 2 || figure.facing == 6;
	uint frames[2] = {side && figure.frame > kLastStep ? (uint)kRestFrame : figure.frame, 0}, count = 1;
	// At rest, on a side or on the other, a head goes over the body when the player talks or blinks.
	const uint body = frames[0];
	if (!_walk.active() && !side && (body == kRestFrame || body == kLeftFrame || body == kRightFrame || body == kGestureFrame)) {
		const uint head = face(isPlayerTalking() && body != kGestureFrame);
		if (head)
			frames[count++] = (body == kRestFrame ? 19 : body) + head;
	}
	for (uint i = 0; i < count; ++i) {
		if (!loadPlayerFrame(figure.facing, frames[i])) {
			fail("Cannot load a sprite of the player");
			return;
		}
	}
	// The shadow goes under the body.
	static const RoomGraphic::Part parts[] = {RoomGraphic::kShadow, RoomGraphic::kBody};
	for (RoomGraphic::Part part : parts) {
		Common::Rect bounds;
		for (uint i = 0; i < count; ++i) {
			const Common::Rect more = playerBounds(figure.facing, frames[i], part);
			if (bounds.isEmpty())
				bounds = more;
			else if (!more.isEmpty())
				bounds.extend(more);
		}
		if (bounds.isEmpty())
			continue;
		// With a transparent edge every point of the picture is between four pixels.
		bounds.grow(1);
		_actor.fillRect(bounds, 0);
		for (uint i = 0; i < count; ++i)
			_frames[figure.facing * kPlayerFrames + frames[i]].draw(_actor, Common::Point(kPlayerEdge, kPlayerEdge), 0, nullptr, part);
		drawPlayerPart(figure, opacity, part, bounds);
	}
}

void NextBigThingEngine::fadeLight(float light, float step) {
	_lightWanted = light;
	_lightStep = step;
}

void NextBigThingEngine::waitForLight() {
	while (running() && _light != _lightWanted) {
		poll(false);
		tick();
	}
}

void NextBigThingEngine::dimScreen() {
	const uint part = 256 * _light;
	for (int y = 0; y < kHeight; ++y) {
		uint32 *pixel = (uint32 *)_screen.getBasePtr(0, y);
		for (int x = 0; x < kWidth; ++x, ++pixel) {
			byte r, g, b;
			_screen.format.colorToRGB(*pixel, r, g, b);
			*pixel = _screen.format.RGBToColor(r * part / 256, g * part / 256, b * part / 256);
		}
	}
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
