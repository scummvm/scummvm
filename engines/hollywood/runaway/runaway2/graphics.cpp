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
#include "common/file.h"
#include "common/random.h"
#include "common/util.h"
#include "hollywood/runaway/runaway1/font.h"
#include "hollywood/runaway/runaway1/graphics.h"

namespace Hollywood {

bool RunawayFont::loadTurtleDemo(Common::Array<byte> pixels, const Common::Array<byte> &metrics, Common::CodePage codePage) {
	static const byte glyphs[] = {
		190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190,
		190, 190, 92, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190,
		254, 83, 81, 89, 112, 180, 113, 90, 68, 69, 190, 71, 77, 70, 79, 75,
		58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 80, 78, 73, 72, 74, 85,
		118, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
		15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 87, 76, 88, 190, 107,
		190, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 41,
		42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 190, 190, 190, 91, 190,
		190, 190, 190, 190, 190, 187, 190, 190, 190, 190, 190, 190, 153, 190, 190, 190,
		190, 90, 90, 190, 190, 190, 70, 190, 190, 190, 190, 190, 154, 190, 190, 190,
		190, 82, 190, 190, 115, 190, 190, 190, 190, 106, 190, 110, 190, 190, 114, 190,
		190, 190, 181, 190, 190, 190, 190, 117, 190, 190, 190, 111, 188, 190, 190, 84,
		155, 101, 182, 190, 144, 190, 190, 94, 156, 102, 183, 145, 157, 103, 184, 146,
		190, 86, 158, 104, 185, 190, 147, 190, 190, 159, 105, 186, 109, 190, 190, 93,
		96, 53, 148, 189, 139, 190, 190, 95, 97, 54, 149, 140, 98, 55, 150, 141,
		116, 40, 99, 56, 151, 190, 142, 190, 190, 100, 57, 152, 108, 190, 190, 143,
	};
	if (metrics.size() != 191 * 7 || !load(Common::move(pixels), metrics, 4, Common::EN_ANY, 30))
		return false;
	memcpy(_glyphMap, glyphs, sizeof(_glyphMap));
	if (codePage == Common::kWindows1250) {
		// Double acute vowels in both Hungarian fonts.
		_glyphMap[0xf5] = 160; // ő
		_glyphMap[0xd5] = 161; // Ő
		_glyphMap[0xfb] = 162; // ű
		_glyphMap[0xdb] = 163; // Ű
		_glyphMap[0x84] = 92;
		_glyphMap[0x94] = 81;
		_glyphMap['*'] = 117; // Use the middle dot for censored text.
	}
	_windowsGlyphs = true;
	byte high[128];
	for (uint i = 0; i < ARRAYSIZE(high); ++i)
		high[i] = 128 + i;
	_characters = Common::U32String((const char *)high, ARRAYSIZE(high), codePage);
	return true;
}

static uint turtleSpriteChunkCount(uint set) {
	switch (set) {
	case 1: return 203;
	case 2: return 406;
	case 3: return 404;
	case 4: case 5: return 202;
	default: return 0;
	}
}

bool RunawayActor::loadTurtle(uint set, uint base) {
	Common::File file;
	const uint count = turtleSpriteChunkCount(set);
	if (!file.open(Common::Path(Common::String::format("RESOURCE.SP%u", set))) || file.readUint32LE() != count * 4)
		return false;
	_turtleSet = set;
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
	_loadedModel = base;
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

bool RunawayActor::loadTurtleAction(byte facing, uint action, Common::Array<byte> &descriptors, Common::Array<byte> &bank) {
	// Each of six directions has seven action banks after the head sprites.
	static const byte directions[] = {0, 1, 0, 2, 3, 4, 0, 5};
	if (!_wideIndices || facing >= ARRAYSIZE(directions) || !action || action > ARRAYSIZE(kActionFrames))
		return false;
	const uint chunk = _loadedModel + 17 + 2 * (directions[facing] * 7 + action - 1);
	Common::File file;
	const uint count = turtleSpriteChunkCount(_turtleSet);
	if (!file.open(Common::Path(Common::String::format("RESOURCE.SP%u", _turtleSet))) || file.readUint32LE() != count * 4 ||
			!readRunawayIndexedChunk(file, 4, count, chunk, descriptors) || descriptors.size() != 100 * 32 ||
			!readRunawayIndexedChunk(file, 4, count, chunk + 1, bank))
		return false;
	descriptors.resize(turtleActionLength(_turtleSet, action) * 32);
	return true;
}

void RunawayActor::buildTurtleActionFrames(uint action, uint trim, Common::RandomSource &random, Common::Array<byte> &frames) const {
	// SP2 contains two extra scratch frames that the game never plays.
	const uint length = action == 1 && _turtleSet == 2 ? 39 : turtleActionLength(_turtleSet, action);
	assert(trim < length);
	const uint count = length - trim;
	frames.clear();
	if (action == 3) {
		// Thinking holds the pose before the blink cel. SP2 skips the hold.
		const uint blink = _turtleSet == 1 ? 20 : 22;
		for (uint i = 0; i < blink; ++i)
			frames.push_back(i);
		const uint hold = _turtleSet == 2 ? 0 : (1 + random.getRandomNumber(9)) * 10;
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

bool RunawayActor::loadTurtleReach(byte facing, uint action) {
	return loadTurtleAction(facing, action, _actionDescriptors, _actionBank);
}

} // End of namespace Hollywood
