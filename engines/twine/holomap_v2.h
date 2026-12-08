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

#ifndef TWINE_HOLOMAPV2_H
#define TWINE_HOLOMAPV2_H

#include "common/array.h"
#include "twine/holomap.h"
#include "twine/shared.h"

namespace TwinE {

class BodyData;

#define HOLO_MAX_OBJECTIF 50
#define HOLO_MAX_CUBE 255
#define HOLO_MAX_ARROW (HOLO_MAX_OBJECTIF + HOLO_MAX_CUBE)

constexpr int kGlobeColumns = 33;
constexpr int kGlobeRows = 17;

class HolomapV2 : public Holomap {
private:
	using Super = Holomap;

public:
	struct Location {
		int32 X = 0;
		int32 Y = 0;
		int32 Z = 0;
		int32 Alpha = 0;
		int32 Beta = 0;
		int32 Alt = 0;
		int32 Mess = 0;
		int8 ObjFix = 0;
		uint8 FlagHolo = 0u;
		uint8 Planet = 0u;
		uint8 Island = 0u;
	};
	static_assert(sizeof(Location) == 32, "Invalid Location size");

private:
	Location _locations[HOLO_MAX_ARROW];

	struct GlobeVertex {
		IVec3 position;
		IVec3 projected;
		uint16 u;
		uint16 v;
	};
	GlobeVertex _globe[kGlobeRows][kGlobeColumns];
	Common::Array<byte> _globeTexture;
	bool _locationsLoaded = false;
	bool _islandMap = false;

	bool loadGlobe(int planet);
	void drawGlobe();
	void findIslandAngle(int island, int zoom, int &alpha, int &beta);
	int drawGlobeMarkers(int planet, int island, int alpha, int beta, int zoom,
		const BodyData &arrow, const BodyData &smallArrow, const BodyData &hero);
	bool showIslandMap(int island, const BodyData &arrow, const BodyData &smallArrow, const BodyData &hero);
	void drawLocationName(int index) const;
	void drawReticule(const IVec2 &point, int size) const;

public:
	HolomapV2(TwinEEngine *engine) : Super(engine) {}
	virtual ~HolomapV2() = default;

	bool setHoloPos(int32 locationIdx) override;
	bool loadLocations() override;
	int32 getIslandPlanet(uint8 island) const;
	bool isExteriorCube(int32 cube) const;
	void loadSaveFlags(const byte *flags);
	void writeSaveFlags(byte *flags) const;
	const char *getLocationName(int index) const override;
	void clrHoloPos(int32 locationIdx) override;
	void holoTraj(int32 trajectoryIndex) override;
	void holoMap() override;
};

} // namespace TwinE

#endif
