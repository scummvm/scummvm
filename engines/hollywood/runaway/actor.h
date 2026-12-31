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

#ifndef HOLLYWOOD_RUNAWAY_ACTOR_H
#define HOLLYWOOD_RUNAWAY_ACTOR_H

#include "common/array.h"
#include "common/random.h"
#include "graphics/managed_surface.h"

namespace Hollywood {

class RunawayActor;

void updateRunawayBlink(uint32 now, uint32 &until, Common::RandomSource &random, uint chance, uint duration);

class RunawayIdleHead {
public:
	enum Layout { kRetail, kMuseum, kTurtle };
	void reset(uint32 now);
	void pause(uint32 elapsed);
	void update(uint32 now, bool enabled, Common::RandomSource &random, Layout layout = kRetail);
	byte frame() const { return _frame; }
	bool centered() const { return _step == 6 && _target == 6; }

private:
	uint32 _turnTick = 0, _blinkTick = 0;
	byte _step = 6, _target = 6, _frame = 0;
	bool _blink = false, _active = false;
};

class RunawayHeadMovement {
public:
	enum Direction { kLeft = 1, kRight, kUp, kDown };
	enum { kHold = 0xffff };
	void start(Direction direction, uint16 hold, uint32 now);
	void returnToCenter(uint32 now);
	void pause(uint32 elapsed);
	void update(uint32 now, Common::RandomSource &random, RunawayIdleHead::Layout layout = RunawayIdleHead::kRetail);
	bool active() const { return _phase != kInactive; }
	bool blocking() const { return active() && !(_phase == kHolding && _hold == kHold); }
	byte frame() const { return _frame; }

private:
	enum Phase { kInactive, kTurning, kHolding, kReturning };
	Phase _phase = kInactive;
	Direction _direction = kDown;
	uint32 _tick = 0, _blinkTick = 0;
	uint16 _hold = 0;
	byte _step = 6, _frame = 0;
	bool _blink = false;
};

class RunawayIdleBody {
public:
	enum Kind { kNone, kScratch, kShrug, kThink, kTurn };
	void reset(uint32 now);
	void pause(uint32 elapsed);
	void interact(uint32 now);
	bool active() const { return _kind != kNone; }
	bool update(uint32 now, bool enabled, bool headCentered, byte &facing, RunawayActor &actor, Common::RandomSource &random);

private:
	bool start(Kind kind, uint32 now, byte facing, RunawayActor &actor, Common::RandomSource &random);
	Kind _kind = kNone;
	Common::Array<byte> _frames;
	uint32 _tick = 0, _lastInteraction = 0;
	uint _step = 0;
	bool _returning = false;
};

// Brian's walking and head banks are indexed RGB565 with separate opacity and
// shadow planes. This differs from the room animation spans.
class RunawayActor {
public:
	struct RenderParams {
		Common::Point position, camera;
		int roomWidth = 0;
		float height = 455;
		// A depth layer hides the actor until his feet pass its Y threshold.
		int16 depthY[10] = {0, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767};
		byte light[3] = {100, 100, 100};
		byte shadowStrength = 100;
		bool antialias = true;
	};

	virtual ~RunawayActor() = default;
	virtual bool prepareIdle(byte facing, RunawayIdleBody::Kind kind, Common::RandomSource &random, Common::Array<byte> &frames) = 0;
	bool setFrame(uint facing, uint frame, int headFrame = -1);
	bool setActionFrame(uint frame);
	bool setIdleFrame(uint frame);
	void draw(Graphics::ManagedSurface &surface, const RenderParams &params,
		const Common::Array<byte> &mask, const Common::Array<byte> &maps) const;

protected:
	enum { kHeadHeight = 148, kFacings = 8, kFrames = 19,
		kHeadFacings = 6, kHeadFrames = 40 };
	void initFrames(const Common::Array<byte> &palette);
	bool setBankFrame(uint frame, const Common::Array<byte> &descriptors, const Common::Array<byte> &bank);

	uint _width = 345, _height = 518;
	int _anchorX = 168, _anchorY = 434;
	uint _headFrames = kHeadFrames, _headHeight = kHeadHeight;
	bool _museum = false, _wideIndices = false, _overlayBlink = false;
	int _facing = -1;
	Common::Array<byte> _descriptors, _headDescriptors;
	Common::Array<byte> _banks[kFacings], _headBanks[kHeadFacings];
	Common::Array<byte> _actionDescriptors, _actionBank;
	Common::Array<byte> _idleDescriptors, _idleBank;
	int _idleChunk = -1;

private:
	bool decodeBodyFrame(const Common::Array<byte> &bank, const byte *descriptor, uint end);
	bool decodeFrame(const Common::Array<byte> &bank, const byte *descriptor, uint end, bool head);

	int _frame = -1, _headFrame = -1;
	Common::Rect _bounds;
	Common::Array<uint16> _pixels, _palette;
	Common::Array<byte> _opacity, _shadow;
	mutable Common::Array<uint16> _litPalette;
	mutable uint32 _paletteLight = 0xffffffff;
};

} // End of namespace Hollywood

#endif
