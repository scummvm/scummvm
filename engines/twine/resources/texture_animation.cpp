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

#include "common/util.h"
#include "twine/resources/texture_animation.h"
#include "twine/twine.h"

namespace TwinE {

constexpr int kAtlasWidth = 256;
constexpr int kFireWidth = 32;
constexpr int kFireRows = 34;
constexpr uint kMaxTextureEffects = 12;
constexpr byte kEffectMarker = 1;

void TextureAnimation::init(byte *atlas, TwinEEngine &engine, uint32 now) {
	_lastUpdate = now;
	for (int offset = 0; offset < kAtlasWidth * kAtlasWidth && _effects.size() < kMaxTextureEffects; ++offset) {
		if (atlas[offset] != kEffectMarker) {
			continue;
		}
		const int x = offset % kAtlasWidth;
		const int y = offset / kAtlasWidth;
		if (x + 1 >= kAtlasWidth || y + 3 >= kAtlasWidth) {
			break;
		}

		const byte *header = atlas + offset;
		int end = x + 1;
		while (end < kAtlasWidth && !header[kAtlasWidth + end - x]) {
			++end;
		}
		const int width = end - x + 1;
		if (width < 4 || (width & (width - 1)) || x + width > kAtlasWidth || y + width > kAtlasWidth) {
			break;
		}

		Effect effect;
		effect.offset = offset;
		effect.width = width;
		const byte *parameters = header + 2 * kAtlasWidth + 1;
		const byte *colors = header + 3 * kAtlasWidth + 1;
		if (parameters[0] == 0) {
			const int pointsPerRow = parameters[1] ? parameters[1] : 4;
			const int speed = (parameters[2] ? parameters[2] : 5) * 512;
			int count = 0;
			while (count < width - 1 && colors[count] != kEffectMarker) {
				++count;
			}
			if (!count || count == width - 1 || width % pointsPerRow || width / pointsPerRow < 2) {
				break;
			}
			effect.pointsPerRow = pointsPerRow;
			effect.colors.resize(count);
			memcpy(effect.colors.data(), colors, count);
			effect.points.resize(pointsPerRow * pointsPerRow);
			effect.rows.resize(pointsPerRow * width);
			for (PlasmaPoint &point : effect.points) {
				point.value = engine.getRandomNumber((count - 1) * 256);
				const int32 velocity = speed + engine.getRandomNumber(speed);
				point.speed = (int16)(engine.getRandomNumber(2) ? -velocity : velocity);
				point.remainder = 500;
			}
		} else if (parameters[0] == 1 && width == kFireWidth) {
			effect.heat.resize(kFireWidth * (kFireRows + 2), 0);
			effect.colors.resize(32, 0);
			memcpy(effect.colors.data() + 16, colors, 16);
		} else {
			break;
		}

		for (int row = 0; row < width; ++row) {
			memset(atlas + offset + row * kAtlasWidth, 0, width);
		}
		_effects.push_back(effect);
	}
}

void TextureAnimation::update(byte *atlas, uint32 now) {
	const uint32 elapsed = now - _lastUpdate;
	if (_effects.empty() || elapsed < 20) {
		return;
	}
	_lastUpdate = now;
	for (Effect &effect : _effects) {
		if (effect.pointsPerRow) {
			updatePlasma(effect, atlas + effect.offset, elapsed);
		} else {
			updateFire(effect, atlas + effect.offset);
		}
	}
	++_generation;
}

static int plasmaStep(int delta, int spacing) {
	// The original adds one after the signed shift for negative differences.
	return (delta + (delta < 0)) / spacing;
}

void TextureAnimation::updatePlasma(Effect &effect, byte *texture, uint32 elapsed) {
	const int points = effect.pointsPerRow;
	const int width = effect.width;
	const int spacing = width / points;
	const int32 maxValue = effect.colors.size() * 256 - 1;
	for (PlasmaPoint &point : effect.points) {
		const int64 advance = point.remainder + int64(point.speed) * elapsed;
		const int64 delta = advance / 1000;
		const int64 value = point.value + delta;
		point.remainder = advance % 1000;
		if (delta && (value <= 0 || value > maxValue)) {
			point.speed = (int16)-point.speed;
		}
		point.value = CLIP<int64>(value, 0, maxValue);
	}

	for (int y = 0; y < points; ++y) {
		for (int x = 0; x < points; ++x) {
			int value = effect.points[y * points + x].value;
			const int next = effect.points[y * points + (x + 1) % points].value;
			const int step = plasmaStep(next - value, spacing);
			for (int i = 0; i < spacing; ++i, value += step) {
				effect.rows[y * width + x * spacing + i] = value;
			}
		}
	}
	for (int column = 0; column < points; ++column) {
		for (int row = 0; row < width; ++row) {
			int value = effect.rows[column * width + row];
			const int next = effect.rows[((column + 1) % points) * width + row];
			const int step = plasmaStep(next - value, spacing);
			for (int i = 0; i < spacing; ++i, value += step) {
				texture[row * kAtlasWidth + column * spacing + i] = effect.colors[value >> 8];
			}
		}
	}
}

void TextureAnimation::updateFire(Effect &effect, byte *texture) {
	byte *heat = effect.heat.data();
	for (int i = 0; i < kFireWidth * 2; ++i) {
		const unsigned shift = (_fireSeed >> 8) & 31;
		const uint32 rotated = (_fireSeed << shift) | (_fireSeed >> ((32 - shift) & 31));
		heat[kFireRows * kFireWidth + i] = (rotated * (kFireWidth * 2 - i)) & 0x80;
		_fireSeed += 5137827;
	}

	byte next[kFireWidth * kFireRows];
	for (int y = 0; y < kFireRows; ++y) {
		const byte *above = heat + y * kFireWidth;
		const byte *row = above + kFireWidth;
		const byte *below = row + kFireWidth;
		for (int x = 0; x < kFireWidth; ++x) {
			const int left = (x - 1) & (kFireWidth - 1);
			const int right = (x + 1) & (kFireWidth - 1);
			const int sum = above[x] + below[x] + above[left] + row[left] + below[left] +
				above[right] + row[right] + below[right];
			const int average = sum >> 3;
			next[y * kFireWidth + x] = average - (average && (sum & 3) == 0);
		}
	}
	memcpy(heat, next, sizeof(next));
	for (int y = 0; y < kFireWidth; ++y) {
		for (int x = 0; x < kFireWidth; ++x) {
			const int index = MIN<int>(31, heat[y * kFireWidth + x] >> 1);
			texture[y * kAtlasWidth + x] = effect.colors[index];
		}
	}
}

} // namespace TwinE
