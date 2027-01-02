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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_OPTIONS_H
#define CBLOOD_OPTIONS_H

namespace CBlood {

class GameOptions {
public:
	GameOptions() = default;
	explicit GameOptions(bool original) : _original(original) {}

	bool originalTiming() const { return _original; }
	bool originalHitboxes() const { return _original; }
	bool originalPalette() const { return _original; }
	bool originalScroll() const { return _original; }
	bool resumeAfterEnding() const { return _original; }

private:
	bool _original = false;
};

enum RingEffect {
	kSelectorRing,
	kPlanetRing,
	kReactivationRing
};

enum HandLimit {
	kTransitionLimit = 50,
	kUpcomLimit = 89,
	kEmptyViewLimit = 104,
	kCockpitLimit = 109
};

} // namespace CBlood

#endif
