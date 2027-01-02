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

#ifndef CBLOOD_PLANET_HYPERSPACE_H
#define CBLOOD_PLANET_HYPERSPACE_H

#include "cblood/screen.h"

namespace CBlood {

class PlanetScene;

class HyperspaceController : private ScreenContext {
public:
	HyperspaceController(const ScreenContext &context, PlanetScene &scene)
		: ScreenContext(context), _scene(scene) {}

	bool runHyperspace();

private:
	void prepareDeparture();
	void playTravelEffects();
	void drawTravelRings();
	void playArrival();
	bool showDestination();
	void travelCountdown(uint phase);
	void waitForEffect(uint32 start, uint32 cycles);
	void revealArrival();

	PlanetScene &_scene;
	uint32 _effectTime = 0;
};

} // namespace CBlood

#endif
