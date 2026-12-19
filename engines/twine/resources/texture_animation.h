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

#ifndef TWINE_TEXTURE_ANIMATION_H
#define TWINE_TEXTURE_ANIMATION_H

#include "common/array.h"
#include "common/scummsys.h"

namespace TwinE {

class TwinEEngine;

class TextureAnimation {
	struct PlasmaPoint {
		int32 value;
		int32 speed;
		int32 remainder;
	};

	struct Effect {
		int offset;
		int width;
		int pointsPerRow = 0;
		Common::Array<byte> colors;
		Common::Array<PlasmaPoint> points;
		Common::Array<uint16> rows;
		Common::Array<byte> heat;
	};

	Common::Array<Effect> _effects;
	uint32 _fireSeed = 1876351;
	uint32 _lastUpdate = 0;
	uint32 _generation = 0;

	void updateFire(Effect &effect, byte *texture);
	void updatePlasma(Effect &effect, byte *texture, uint32 elapsed);

public:
	void init(byte *atlas, TwinEEngine &engine, uint32 now);
	void update(byte *atlas, uint32 now);

	uint32 generation() const { return _generation; }
};

} // namespace TwinE

#endif
