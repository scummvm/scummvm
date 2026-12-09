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

#include "common/array.h"
#include "common/util.h"
#include "ultima/ultima5/gfx/tileset.h"
#include "ultima/ultima5/data/lzw.h"

namespace Ultima {
namespace Ultima5 {
namespace Gfx {

constexpr int TILE_GRASS = 5;
constexpr int TILE_MOONGATE = 0xDC;

bool Tileset::load(Data::RenderMode mode) {
	const bool cga = mode == Data::RENDER_CGA;
	const int pixelCount = TILE_COUNT * TILE_SIZE * TILE_SIZE;
	const Common::String name = Common::String("tiles") + Data::pictureExtension(mode);

	// Pixels are packed from the top bits of each byte down, 4 or 2 to a byte
	if (!Data::loadLzwFile(name.c_str(), _packed) || _packed.size() < (uint)(cga ? pixelCount / 4 : pixelCount / 2))
		return false;

	_cga = cga;
	_ladderUsers = 0;
	_animation.reset();
	for (int i = 0; i < 256; ++i)
		_shown[i] = (byte)i;
	_remapStep = 0;
	unpack();
	return true;
}

void Tileset::unpack() {
	const int pixelCount = TILE_COUNT * TILE_SIZE * TILE_SIZE;

	for (int i = 0; i < pixelCount; ++i) {
		_pixels[i] = _cga ? (_packed[i >> 2] >> (6 - (i & 3) * 2)) & 3 :
			(i & 1) ? (_packed[i >> 1] & 0x0F) : (_packed[i >> 1] >> 4);
	}
}

void Tileset::setClock(int hour, int minute) {
	if (!_packed.empty())
		_animation.setClock(&_packed[0], _packed.size(), _cga, hour, minute);
}

void Tileset::setLadderLines(bool apply) {
	if (_packed.empty())
		return;

	// The fights that want them are counted, as one can start before another is over
	const int before = _ladderUsers;
	_ladderUsers = apply ? _ladderUsers + 1 : MAX(_ladderUsers - 1, 0);

	if ((before == 0) == (_ladderUsers == 0))
		return;

	_animation.setLadderLines(&_packed[0], _packed.size(), _cga, _ladderUsers > 0);
	unpack();
}

void Tileset::setEndingColors(bool apply) {
	if (_packed.empty())
		return;

	if (apply) {
		_animation.setEndingColors(&_packed[0], _packed.size(), _cga);
		unpack();
	} else {
		// They are as they came from the file
		load(_cga ? Data::RENDER_CGA : Data::RENDER_EGA);
	}
}

void Tileset::animate() {
	if (_packed.empty())
		return;

	_animation.step(&_packed[0], _packed.size(), _cga);
	unpack();

	// The waterfalls and fountains go through their four pictures, and the fields and clocks flicker
	for (int i = 0xD4; i < 0xD8; ++i)
		_shown[i] = _shown[i] == 0xD7 ? 0xD4 : _shown[i] + 1;
	for (int i = 0xD8; i < 0xDC; ++i)
		_shown[i] = _shown[i] == 0xDB ? 0xD8 : _shown[i] + 1;

	if (_remapStep & 1) {
		for (int i = 0x80; i < 0x84; ++i)
			_shown[i] ^= 1;
		for (int i = 0xEC; i < 0xF0; ++i)
			_shown[i] = _shown[i] == 0xEF ? 0xEC : _shown[i] + 1;

		if (_remapStep & 2) {
			for (int i = 0xFA; i < 0xFE; ++i)
				_shown[i] ^= 1;
		}
	}

	++_remapStep;
}

void Tileset::drawTilePartial(Graphics::ManagedSurface &dst, int x, int y, int tile, int pixels) const {
	static byte order[TILE_SIZE * TILE_SIZE];
	static bool ready = false;

	// A shift register of eight bits gives the order, with the first pixel at nought
	if (!ready) {
		uint16 seed = 1;
		order[0] = 0;

		for (int i = 1; i < TILE_SIZE * TILE_SIZE; ++i) {
			order[i] = (byte)seed;
			seed = (seed & 1) ? (seed >> 1) ^ 0xB8 : seed >> 1;
		}

		ready = true;
	}

	if (tile < 256)
		tile = _shown[tile];

	const byte *src = &_pixels[tile * TILE_SIZE * TILE_SIZE];

	for (int i = 0; i < pixels && i < TILE_SIZE * TILE_SIZE; ++i) {
		const int px = order[i] >> 4;
		const int py = order[i] & 0xF;

		if (x + px >= 0 && x + px < dst.w && y + py >= 0 && y + py < dst.h)
			*(byte *)dst.getBasePtr(x + px, y + py) = src[py * TILE_SIZE + px];
	}
}

void Tileset::drawMoongate(Graphics::ManagedSurface &dst, int x, int y, int height) const {
	byte scratch[TILE_SIZE * TILE_SIZE];

	memcpy(scratch, &_pixels[TILE_GRASS * TILE_SIZE * TILE_SIZE], sizeof(scratch));
	if (height > TILE_SIZE)
		height = TILE_SIZE;

	// The top of the gate is what comes up first
	memcpy(&scratch[(TILE_SIZE - height) * TILE_SIZE], &_pixels[TILE_MOONGATE * TILE_SIZE * TILE_SIZE], height * TILE_SIZE);

	for (int yy = 0; yy < TILE_SIZE; ++yy) {
		if (y + yy < 0 || y + yy >= dst.h)
			continue;

		for (int xx = 0; xx < TILE_SIZE; ++xx) {
			if (x + xx >= 0 && x + xx < dst.w)
				*(byte *)dst.getBasePtr(x + xx, y + yy) = scratch[yy * TILE_SIZE + xx];
		}
	}
}

void Tileset::drawTile(Graphics::ManagedSurface &dst, int x, int y, int tile) const {
	assert(tile >= 0 && tile < TILE_COUNT);
	if (tile < 256)
		tile = _shown[tile];

	const byte *src = &_pixels[tile * TILE_SIZE * TILE_SIZE];

	for (int yy = 0; yy < TILE_SIZE; ++yy, src += TILE_SIZE) {
		if (y + yy < 0 || y + yy >= dst.h)
			continue;

		for (int xx = 0; xx < TILE_SIZE; ++xx) {
			if (x + xx >= 0 && x + xx < dst.w)
				*(byte *)dst.getBasePtr(x + xx, y + yy) = src[xx];
		}
	}
}

} // namespace Gfx
} // namespace Ultima5
} // namespace Ultima
