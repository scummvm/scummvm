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
#include "common/util.h"
#include "hollywood/runaway/actor.h"
#include "hollywood/runaway/graphics.h"

namespace Hollywood {

void updateRunawayBlink(uint32 now, uint32 &until, Common::RandomSource &random, uint chance, uint duration) {
	if (until) {
		if ((int32)(until - now) <= 0)
			until = 0;
	} else if (!random.getRandomNumber(chance - 1)) {
		until = now + duration;
	}
}

void RunawayIdleHead::reset(uint32 now) {
	_turnTick = _blinkTick = now;
	_step = _target = 6;
	_frame = 0;
	_blink = _active = false;
}

void RunawayIdleHead::pause(uint32 elapsed) {
	_turnTick += elapsed;
	_blinkTick += elapsed;
}

static const byte *headTurnFrames(RunawayIdleHead::Layout layout, bool isVertical) {
	static const byte horizontal[] = {24, 23, 22, 21, 20, 19, 0, 12, 13, 14, 15, 16, 17};
	static const byte vertical[] = {38, 37, 36, 35, 34, 33, 0, 26, 27, 28, 29, 30, 31};
	static const byte turtleHorizontal[] = {22, 21, 20, 19, 18, 17, 0, 10, 11, 12, 13, 14, 15};
	static const byte turtleVertical[] = {36, 35, 34, 33, 32, 31, 0, 24, 25, 26, 27, 28, 29};
	if (layout == RunawayIdleHead::kTurtle)
		return isVertical ? turtleVertical : turtleHorizontal;
	return isVertical ? vertical : horizontal;
}

void RunawayIdleHead::update(uint32 now, bool enabled, Common::RandomSource &random, Layout layout) {
	if (!enabled || !_active) {
		reset(now);
		_active = enabled;
		return;
	}
	// Retail 0x434c50 turns every 60 ms; 0x412f60 restores the 150 ms
	// blink clock after speech. The museum demo uses rand() % 400.
	const byte *frames = headTurnFrames(layout, false);
	const uint blinkInterval = 150;
	while (now - _turnTick >= 60 || now - _blinkTick >= blinkInterval) {
		if (now - _turnTick >= 60 && (int32)((_turnTick + 60) - (_blinkTick + blinkInterval)) <= 0) {
			_turnTick += 60;
			if (_step != _target) {
				_step += _target > _step ? 1 : -1;
				_frame = frames[_step];
			} else if (!_blink) {
				const uint choice = random.getRandomNumber(layout == kMuseum ? 399 : 499);
				if (_step == 6) {
					if (choice < 4)
						_target = choice < 2 ? 0 : 12;
				} else if (choice < 20) {
					_target = choice < 2 ? 12 - _step : 6;
				}
			}
		} else {
			_blinkTick += blinkInterval;
			if (_blink) {
				_blink = false;
				_frame = frames[_step];
			} else if (_step == _target && random.getRandomNumber(14) == 0) {
				_blink = true;
				_frame = frames[_step] + (_step == 6 ? (layout == kTurtle ? 9 : 6) : 1);
			}
		}
	}
}

void RunawayHeadMovement::start(Direction direction, uint16 hold, uint32 now) {
	_direction = direction;
	_hold = hold;
	_tick = _blinkTick = now;
	_step = 6;
	_frame = 0;
	_blink = false;
	_phase = kTurning;
}

void RunawayHeadMovement::returnToCenter(uint32 now) {
	if (!active())
		return;
	_phase = kReturning;
	_tick = now;
	if (_blink)
		--_frame;
	_blink = false;
}

void RunawayHeadMovement::pause(uint32 elapsed) {
	_tick += elapsed;
	_blinkTick += elapsed;
}

void RunawayHeadMovement::update(uint32 now, Common::RandomSource &random, RunawayIdleHead::Layout layout) {
	// Retail 0x436d40/0x436e30 use the same 60 ms turn clock as idle heads,
	// but explicitly hold a direction before returning to the center.
	const byte *frames = headTurnFrames(layout, _direction >= kUp);
	while (active()) {
		if (_phase == kHolding) {
			// The native wait ends when the quarter-second counter exceeds hold.
			const uint32 duration = (_hold + 1) * 250;
			if (_hold != kHold && now - _tick >= duration) {
				returnToCenter(_tick + duration);
				continue;
			}
			while (now - _blinkTick >= 150) {
				_blinkTick += 150;
				_blink = !_blink && random.getRandomNumber(14) == 0;
			}
			_frame = frames[_step] + (_blink ? 1 : 0);
			return;
		}
		if (now - _tick < 60)
			return;
		_tick += 60;
		const byte target = _phase == kReturning ? 6 : (_direction == kLeft || _direction == kUp) ? 0 : 12;
		if (_step != target)
			_step += _step < target ? 1 : -1;
		_frame = frames[_step];
		if (_step == target) {
			_phase = _phase == kReturning ? kInactive : kHolding;
			_blinkTick = _tick;
		}
	}
}

void RunawayIdleBody::reset(uint32 now) {
	_kind = kNone;
	_frames.clear();
	_tick = _lastInteraction = now;
	_step = 0;
	_returning = false;
}

void RunawayIdleBody::pause(uint32 elapsed) {
	_tick += elapsed;
	_lastInteraction += elapsed;
}

void RunawayIdleBody::interact(uint32 now) {
	_lastInteraction = now;
	if (!active() || _returning)
		return;
	if (_kind == kTurn) {
		reset(now);
		return;
	}
	_returning = true;
	const byte frame = _frames[_step];
	// Native 0x436650 lowers the arm before walking. A shrug already past
	// its halfway point finishes forwards instead.
	if (_kind == kShrug && frame > 5)
		return;
	_frames.clear();
	for (int i = frame; i >= 0; --i)
		_frames.push_back(i);
	_step = 0;
	_tick = now;
}

bool RunawayIdleBody::start(Kind kind, uint32 now, byte facing, RunawayActor &actor, Common::RandomSource &random) {
	if (!actor.prepareIdle(facing, kind, random, _frames))
		return false;
	_kind = kind;
	_tick = now;
	_step = 0;
	_returning = false;
	if (kind == kShrug)
		_lastInteraction = now;
	return true;
}

bool RunawayIdleBody::update(uint32 now, bool enabled, bool headCentered, byte &facing, RunawayActor &actor, Common::RandomSource &random) {
	if (!enabled) {
		reset(now);
		return false;
	}
	if (now - _tick >= 60) {
		_tick = now;
		if (_kind == kTurn) {
			facing += facing < 4 ? 1 : -1;
			actor.setFrame(facing, 0);
			if (facing == 4 && !start(kShrug, now, facing, actor, random))
				reset(now);
		} else if (active()) {
			if (++_step == _frames.size()) {
				_kind = kNone;
				_returning = false;
			}
		} else if (headCentered) {
			// Retail 0x436840 checks each random gesture twice out of 1000.
			if (now - _lastInteraction >= 30000) {
				if (facing != 4)
					_kind = kTurn;
				else if (!start(kShrug, now, facing, actor, random))
					_lastInteraction = now;
			} else {
				const uint choice = random.getRandomNumber(999);
				if (choice < 4)
					start(choice < 2 ? kScratch : kThink, now, facing, actor, random);
			}
		}
	}
	if (_kind == kTurn)
		return actor.setFrame(facing, 0);
	return active() && actor.setIdleFrame(_frames[_step]);
}

void RunawayActor::initFrames(const Common::Array<byte> &palette) {
	_idleChunk = -1;
	_facing = _frame = _headFrame = -1;
	_palette.resize(palette.size() / 2);
	_litPalette.resize(_palette.size());
	_paletteLight = 0xffffffff;
	for (uint i = 0; i < _palette.size(); ++i)
		_palette[i] = READ_LE_UINT16(&palette[i * 2]);
	_pixels.resize(_width * _height);
	_opacity.resize(_width * _height);
	_shadow.resize(_width * _height);
}

bool RunawayActor::setFrame(uint facing, uint frame, int headFrame) {
	if (facing >= kFacings || frame >= kFrames || headFrame < -1 || headFrame >= (int)_headFrames)
		return false;
	// Head cels replace the top of the standing body; walking cels already
	// contain their own moving head and shoulders.
	if (frame)
		headFrame = -1;
	if (_facing == (int)facing && _frame == (int)frame && _headFrame == headFrame)
		return true;
	const byte *descriptor = _descriptors.data() + (facing * kFrames + frame) * 32;
	const Common::Array<byte> &bank = _banks[facing];
	const uint end = frame + 1 < kFrames ? READ_LE_UINT32(descriptor + 32) : bank.size();
	if (!decodeBodyFrame(bank, descriptor, end))
		return false;
	if (headFrame >= 0) {
		// Native 0x428560 maps eight body directions onto six head banks and
		// clears the old head before compositing color and opacity. Keep the
		// body's shadow, then scale/light/occlude the completed actor together.
		const byte headFacings[kFacings] = {0, 1, 2, 2, 3, 4, 4, 5};
		const uint headFacing = headFacings[facing];
		const Common::Array<byte> &headBank = _headBanks[headFacing];
		const byte *heads = _headDescriptors.data() + headFacing * _headFrames * 32;
		const byte *head = heads + headFrame * 32;
		const uint headEnd = headFrame + 1 < (int)_headFrames ? READ_LE_UINT32(head + 32) : headBank.size();
		const uint clearHeight = _museum ? _headHeight - head[8] : _headHeight;
		if (clearHeight > _headHeight)
			return false;
		memset(_pixels.data(), 0, _width * clearHeight * sizeof(uint16));
		if (_wideIndices)
			memset(_shadow.data(), 0, _shadow.size());
		memset(_opacity.data(), 0, _width * clearHeight);
		// In SP3-SP5 the centred blink only supplies the eyes. Facing away,
		// it has no colour spans at all. Draw it over the neutral head.
		if (_overlayBlink && headFrame == 9 &&
				!decodeFrame(headBank, heads, READ_LE_UINT32(heads + 32), true))
			return false;
		if (!decodeFrame(headBank, head, headEnd, true))
			return false;
	}
	_facing = facing;
	_frame = frame;
	_headFrame = headFrame;
	return true;
}

bool RunawayActor::setActionFrame(uint frame) {
	return setBankFrame(frame, _actionDescriptors, _actionBank);
}

bool RunawayActor::setIdleFrame(uint frame) {
	return _idleChunk >= 0 && setBankFrame(frame, _idleDescriptors, _idleBank);
}

bool RunawayActor::setBankFrame(uint frame, const Common::Array<byte> &descriptors, const Common::Array<byte> &bank) {
	if (frame >= descriptors.size() / 32) {
		return false;
	}
	const byte *descriptor = descriptors.data() + frame * 32;
	const uint end = (frame + 1) * 32 < descriptors.size() ? READ_LE_UINT32(descriptor + 32) : bank.size();
	return decodeBodyFrame(bank, descriptor, end);
}

bool RunawayActor::decodeBodyFrame(const Common::Array<byte> &bank, const byte *descriptor, uint end) {
	const int left = _anchorX - (int)READ_LE_UINT32(descriptor + 16);
	const int top = _anchorY - (int)READ_LE_UINT32(descriptor + 20);
	const uint width = READ_LE_UINT32(descriptor + 24), height = READ_LE_UINT32(descriptor + 28);
	if (left < 0 || top < 0 || width > _width || height > _height ||
			left + width > _width || top + height > _height) {
		return false;
	}
	_bounds = Common::Rect(left, top, left + width, top + height);
	memset(_pixels.data(), 0, _pixels.size() * sizeof(uint16));
	memset(_opacity.data(), 0, _opacity.size());
	memset(_shadow.data(), 0, _shadow.size());
	_frame = _headFrame = -1;
	return decodeFrame(bank, descriptor, end, false);
}

bool RunawayActor::decodeFrame(const Common::Array<byte> &bank, const byte *descriptor, uint end, bool head) {
	uint cursor = READ_LE_UINT32(descriptor);
	if (cursor > end || end > bank.size())
		return false;
	// Packed streams: color spans (x,y,length), then opacity and shadow spans
	// (x,y,literal,length). A nonliteral mask span expands to opaque bytes.
	// The first game omits the shadow plane from its head banks.
	const uint counts[] = { READ_LE_UINT32(descriptor + 4), READ_LE_UINT32(descriptor + 12),
		READ_LE_UINT32(descriptor + 8) };
	for (uint plane = 0; plane < (head && !_wideIndices ? 2U : 3U); ++plane) {
		byte *destination = plane == 1 ? _opacity.data() : _shadow.data();
		const uint header = plane == 0 ? 6 : 7;
		for (uint span = 0; span < counts[plane]; ++span) {
			if (end - cursor < header)
				return false;
			const byte *run = bank.data() + cursor;
			const uint x = READ_LE_UINT16(run), y = READ_LE_UINT16(run + 2);
			const bool literal = plane == 0 || run[4] != 0;
			const uint length = READ_LE_UINT16(run + header - 2);
			cursor += header;
			const uint bytes = plane == 0 && _wideIndices ? length * 2 : length;
			if (!length || x + length > _width || y >= (head && plane != 2 ? _headHeight : _height) ||
					(literal && bytes > end - cursor))
				return false;
			if (head)
				_bounds.extend(Common::Rect(x, y, x + length, y + 1));
			if (plane == 0) {
				uint16 *out = &_pixels[y * _width + x];
				for (uint i = 0; i < length; ++i) {
					out[i] = _wideIndices ? READ_LE_UINT16(bank.data() + cursor + i * 2) : bank[cursor + i];
					if (out[i] >= _palette.size())
						return false;
				}
				cursor += bytes;
			} else if (literal) {
				memcpy(destination + y * _width + x, bank.data() + cursor, length);
				cursor += length;
			} else {
				memset(destination + y * _width + x, 255, length);
			}
		}
	}
	return cursor == end;
}

void RunawayActor::draw(Graphics::ManagedSurface &surface, const RenderParams &params,
		const Common::Array<byte> &mask, const Common::Array<byte> &maps) const {
	if (params.roomWidth <= 0 || mask.size() % params.roomWidth || maps.size() != 1536)
		return;
	const int roomHeight = mask.size() / params.roomWidth;
	// Douglasville's distant street positions shrink Brian below quarter size.
	const int scale = CLIP<int>((int)(params.height * 256 / 455), 1, 256);
	const int roomTop = kRunawayViewportTop - params.camera.y;
	const int originX = params.position.x - params.camera.x - _anchorX * scale / 256;
	const int originY = params.position.y + roomTop - _anchorY * scale / 256;
	Common::Rect bounds(originX + _bounds.left * scale / 256, originY + _bounds.top * scale / 256,
		originX + _bounds.right * scale / 256, originY + _bounds.bottom * scale / 256);
	bounds.clip(Common::Rect(0, kRunawayViewportTop, surface.w, MIN<int>(surface.h, kRunawayViewportTop + kRunawayViewportHeight)));
	bounds.clip(Common::Rect(-params.camera.x, roomTop, params.roomWidth - params.camera.x, roomTop + roomHeight));
	if (bounds.isEmpty())
		return;
	uint16 *palette = _litPalette.data();
	const uint32 light = (params.light[0] << 16) | (params.light[1] << 8) | params.light[2];
	if (light != _paletteLight) {
		for (uint i = 0; i < _palette.size(); ++i) {
			const uint16 c = _palette[i];
			palette[i] = (((c >> 11) * params.light[0] / 100) << 11) |
				((((c >> 5) & 63) * params.light[1] / 100) << 5) | ((c & 31) * params.light[2] / 100);
		}
		_paletteLight = light;
	}
	const byte *depths = maps.data() + 512;
	const uint16 *pixels = _pixels.data();
	const byte *opacityMap = _opacity.data();
	const byte *shadows = _shadow.data();
	for (int y = bounds.top; y < bounds.bottom; ++y) {
		uint16 *out = (uint16 *)surface.getBasePtr(bounds.left, y);
		const byte *maskRow = mask.data() + ((y - roomTop) * params.roomWidth + bounds.left + params.camera.x);
		const int sourceY = (y - originY) * 256 / scale;
		for (int x = bounds.left; x < bounds.right; ++x, ++out, ++maskRow) {
			const byte depth = depths[*maskRow];
			if (depth && (depth >= ARRAYSIZE(params.depthY) || params.position.y <= params.depthY[depth]))
				continue;
			const int sourceX = (x - originX) * 256 / scale;
			const int source = sourceY * _width + sourceX;
			uint color = palette[pixels[source]], opacity = opacityMap[source], shadow = shadows[source];
			if (params.antialias && scale < 256) {
				// Native 0x426040 averages color, opacity and shadow over
				// each source footprint; 0x426de0 takes a single sample.
				const int endX = MIN<int>(_width, (x - originX + 1) * 256 / scale);
				const int endY = MIN<int>(_height, (y - originY + 1) * 256 / scale);
				uint r = 0, g = 0, b = 0;
				opacity = shadow = 0;
				for (int sy = sourceY; sy < endY; ++sy) {
					for (int sx = sourceX; sx < endX; ++sx) {
						const uint sample = sy * _width + sx;
						const uint16 c = opacityMap[sample] ? palette[pixels[sample]] : 0;
						r += c >> 11;
						g += (c >> 5) & 63;
						b += c & 31;
						opacity += opacityMap[sample];
						shadow += shadows[sample];
					}
				}
				const uint count = (endX - sourceX) * (endY - sourceY);
				color = ((r / count) << 11) | ((g / count) << 5) | (b / count);
				opacity /= count;
				shadow /= count;
			}
			if (shadow && params.shadowStrength)
				*out = blendRunaway565(0, *out, shadow * params.shadowStrength / 200);
			if (opacity)
				*out = blendRunaway565(color, *out, opacity);
		}
	}
}

} // End of namespace Hollywood
