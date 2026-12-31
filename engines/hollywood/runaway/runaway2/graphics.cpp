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

#include "common/file.h"
#include "common/random.h"
#include "common/util.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/runaway2/graphics.h"

namespace Hollywood {
namespace Runaway2 {

static uint turtleSpriteChunkCount(uint set) {
	switch (set) {
	case 1: return 203;
	case 2: return 406;
	case 3: return 404;
	case 4: case 5: return 202;
	default: return 0;
	}
}

bool TurtleActor::load(uint set, uint base) {
	Common::File file;
	const uint count = turtleSpriteChunkCount(set);
	if (!file.open(Common::Path(Common::String::format("RESOURCE.SP%u", set))) || file.readUint32LE() != count * 4)
		return false;
	_set = set;
	Common::Array<byte> palette;
	if (!readRunawayIndexedChunk(file, 4, count, base, palette) || palette.size() % 2 || palette.size() > 0x20000 ||
			!readRunawayIndexedChunk(file, 4, count, base + 1, _descriptors) || _descriptors.size() != kFacings * kFrames * 32 ||
			!readRunawayIndexedChunk(file, 4, count, base + 10, _headDescriptors) || _headDescriptors.size() != kHeadFacings * 38 * 32)
		return false;
	for (uint i = 0; i < kFacings; ++i) {
		if (!readRunawayIndexedChunk(file, 4, count, base + 2 + i, _banks[i]))
			return false;
	}
	for (uint i = 0; i < kHeadFacings; ++i) {
		if (!readRunawayIndexedChunk(file, 4, count, base + 11 + i, _headBanks[i]))
			return false;
	}
	_width = _height = 600;
	_anchorX = 300;
	_anchorY = 485;
	_headFrames = 38;
	// SP1 head frames end at row 166. Keep the standing body's neck below it.
	_headHeight = set == 1 ? 167 : 176;
	_wideIndices = true;
	_overlayBlink = set >= 3;
	_base = base;
	initFrames(palette);
	return setFrame(1, 0);
}

static const byte kActionFrames[] = {41, 19, 36, 11, 12, 12, 17};

static uint turtleActionLength(uint set, uint action) {
	if (action == 1 && set >= 3)
		return 39;
	if (action == 3 && set >= 3)
		return 38;
	return kActionFrames[action - 1];
}

bool TurtleActor::loadAction(byte facing, uint action, Common::Array<byte> &descriptors, Common::Array<byte> &bank) {
	// Each of six directions has seven action banks after the head sprites.
	static const byte directions[] = {0, 1, 0, 2, 3, 4, 0, 5};
	if (!_wideIndices || facing >= ARRAYSIZE(directions) || !action || action > ARRAYSIZE(kActionFrames))
		return false;
	const uint chunk = _base + 17 + 2 * (directions[facing] * 7 + action - 1);
	Common::File file;
	const uint count = turtleSpriteChunkCount(_set);
	if (!file.open(Common::Path(Common::String::format("RESOURCE.SP%u", _set))) || file.readUint32LE() != count * 4 ||
			!readRunawayIndexedChunk(file, 4, count, chunk, descriptors) || descriptors.size() != 100 * 32 ||
			!readRunawayIndexedChunk(file, 4, count, chunk + 1, bank))
		return false;
	descriptors.resize(turtleActionLength(_set, action) * 32);
	return true;
}

void TurtleActor::buildActionFrames(uint action, uint trim, Common::RandomSource &random, Common::Array<byte> &frames) const {
	// SP2 contains two extra scratch frames that the game never plays.
	const uint length = action == 1 && _set == 2 ? 39 : turtleActionLength(_set, action);
	assert(trim < length);
	const uint count = length - trim;
	frames.clear();
	if (action == 3) {
		// Thinking holds the pose before the blink cel. SP2 skips the hold.
		const uint blink = _set == 1 ? 20 : 22;
		for (uint i = 0; i < blink; ++i)
			frames.push_back(i);
		const uint hold = _set == 2 ? 0 : (1 + random.getRandomNumber(9)) * 10;
		for (uint i = 0; i < hold; ++i) {
			if (i && frames.back() != blink && !random.getRandomNumber(24)) {
				for (uint j = 0; j < 3; ++j)
					frames.push_back(blink);
			} else {
				frames.push_back(blink - 1);
			}
		}
		for (uint i = count - 15; i < count; ++i)
			frames.push_back(i);
		return;
	}
	for (uint i = 0; i < count; ++i)
		frames.push_back(i);
}

bool TurtleActor::loadReach(byte facing, uint action) {
	return loadAction(facing, action, _actionDescriptors, _actionBank);
}

bool TurtleActor::prepareIdle(byte facing, RunawayIdleBody::Kind kind, Common::RandomSource &random, Common::Array<byte> &frames) {
	if (facing >= kFacings || kind < RunawayIdleBody::kScratch || kind > RunawayIdleBody::kThink)
		return false;
	const int key = facing * 3 + kind;
	if (_idleChunk != key) {
		_idleChunk = -1;
		if (!loadAction(facing, kind, _idleDescriptors, _idleBank))
			return false;
		_idleChunk = key;
	}
	buildActionFrames(kind, 0, random, frames);
	return true;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
