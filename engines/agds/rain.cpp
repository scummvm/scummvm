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

#include "agds/rain.h"
#include "agds/agds.h"
#include "agds/object.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "graphics/surface.h"

namespace AGDS {

static const int kMaxDrops = 1800;

// pixels of a streak, longer drops use more of them
// clang-format off
static const int8 kStreak[][2] = {
	{ 0,  0}, { 0,  1}, {-1,  2}, {-1,  3}, {-2,  4}, {-1,  4}, {-2,  5}, {-1,  5}, {-2,  6},
	{-3,  8}, {-3,  9}, {-4, 10}, {-4, 11}, {-5, 12},
	{-4, 12}, {-5, 13}, {-4, 13}, {-5, 14}
};
// clang-format on

static const uint kStreakSize[] = {9, 14, 18};

void Rain::setDensity(int density, int change) {
	if (density < 0 || density > 100 || change < 0 || change > 100) {
		warning("invalid rain density %d or change %d", density, change);
		return;
	}
	_density = density;
	_change = change;
}

void Rain::tick(AGDSEngine &engine, const Common::Rect &area) {
	if (area.isEmpty())
		return;

	const int width = area.width(), height = area.height();
	const uint target = _density * kMaxDrops / 100;
	const uint step = MAX(ABS((int)target - (int)_drops.size()) * _change / 100, 1);

	if (_drops.size() < target) {
		for (uint i = 0; i < step && _drops.size() < target; ++i) {
			Drop drop;
			drop.x = engine.getRandomNumber(width);
			drop.y = engine.getRandomNumber(height - 1);
			drop.speed = 8 + engine.getRandomNumber(4);
			drop.length = engine.getRandomNumber(3);
			_drops.push_back(drop);
		}
	}

	uint removed = 0;
	for (uint i = 0; i < _drops.size();) {
		Drop &drop = _drops[i];
		drop.y += drop.speed;
		drop.x -= drop.speed * 10 / 25;
		if (drop.x < 0)
			drop.x += width;

		if (drop.y >= height) {
			// surplus drops go away at the bottom, a few at a time
			if (i >= target && removed <= step) {
				drop = _drops.back();
				_drops.pop_back();
				++removed;
				continue;
			}
			drop.x = engine.getRandomNumber(width);
			drop.y = engine.getRandomNumber(10);
			drop.speed = 8 + engine.getRandomNumber(6);
			drop.length = engine.getRandomNumber(3);
		}
		++i;
	}
}

void Rain::paint(Graphics::Surface &backbuffer, const Common::Rect &area) const {
	const auto &format = backbuffer.format;
	for (const auto &drop : _drops) {
		for (uint i = 0; i < kStreakSize[drop.length]; ++i) {
			Common::Point pos(area.left + drop.x + kStreak[i][0], area.top + drop.y + kStreak[i][1]);
			if (!area.contains(pos))
				continue;

			uint32 *pixel = static_cast<uint32 *>(backbuffer.getBasePtr(pos.x, pos.y));
			uint8 r, g, b;
			format.colorToRGB(*pixel, r, g, b);
			// too bright pixels are left alone rather than clamped
			if (r + 17 <= 255 && g + 16 <= 255 && b + 7 <= 255)
				*pixel = format.RGBToColor(r + 17, g + 16, b + 7);
		}
	}
}

} // namespace AGDS
