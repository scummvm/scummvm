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

#ifndef CBLOOD_PLANET_DESTRUCTION_H
#define CBLOOD_PLANET_DESTRUCTION_H

#include "cblood/screen.h"

namespace CBlood {

class PlanetScene;

class DestructionController : private ScreenContext {
public:
	DestructionController(const ScreenContext &context, PlanetScene &scene)
		: ScreenContext(context), _scene(scene) {}

	void runDestruction();

private:
	void prepareDestruction();
	bool playBlastOpening(uint16 &midpoint);
	void playBlastImages(uint16 midpoint);
	uint16 waitPoints(uint phase);
	void makeDestructImage(byte *image, byte *field, byte *pattern, uint16 midpoint, uint phase);

	PlanetScene &_scene;
};

} // namespace CBlood

#endif
