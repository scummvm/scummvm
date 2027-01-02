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

#ifndef CBLOOD_HAND_H
#define CBLOOD_HAND_H

#include "cblood/input.h"
#include "cblood/planar.h"
#include "cblood/screen.h"

namespace Common {
class Serializer;
}

namespace CBlood {

class Hand {
public:
	Hand(GameState &state, Resources &resources, Renderer &renderer);

	void initMotion();
	void resetForLoad();
	void handleEvent(const Common::Event &event);
	bool consumeClick(HandButton button);

	void restore();
	void update();
	void draw();
	void syncScreen(Common::Serializer &s);

	bool active = false;
	int x = Planar::kWidth / 2, y = kTransitionLimit;
	int maxY = kTransitionLimit, rows = kCockpitLimit;
	byte held = 0, pressed = 0;
	byte flags = 0;

private:
	GameState &_state;
	Resources &_resources;
	Renderer &_renderer;

	uint16 _animation = 0;
	int _oldHeight = -1, _oldDest;
	int _top, _height = 0, _shift = 0;
	bool _fixed = false;
	int _mouseYFraction = 0;
	byte _saved[(kCockpitLimit + 2) * Planar::kMaskedPitch] = {};
};

} // namespace CBlood

#endif
