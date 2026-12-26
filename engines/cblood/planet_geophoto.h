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

#ifndef CBLOOD_PLANET_GEOPHOTO_H
#define CBLOOD_PLANET_GEOPHOTO_H

#include "cblood/geophoto.h"
#include "cblood/screen.h"

namespace CBlood {

class PlanetScene;

class GeophotoController : private ScreenContext {
public:
	GeophotoController(const ScreenContext &context, PlanetScene &scene, const GameOptions &options)
		: ScreenContext(context), _scene(scene), _options(options) {}

	void initData();
	uint16 &colorStep() { return _scan.colorStep; }
	void startGeophoto();
	void updateGeophoto(uint32 now);
	void exitGeophoto();

private:
	void showGeophotoPalette();
	bool scanHit(uint32 address) const;
	void drawScanPass();

	PlanetScene &_scene;
	const GameOptions &_options;
	Geophoto _scan;

	uint32 _scanTime = 0;
	uint64 _scanWork = 0;
	uint _scanRows = 0;
	bool _scanSampled = false;
};

} // namespace CBlood

#endif
