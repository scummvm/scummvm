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
 */
#ifndef CBLOOD_FLIGHT_MODEL_H
#define CBLOOD_FLIGHT_MODEL_H

#include "cblood/flight_control.h"
#include "cblood/flight_descent.h"
#include "cblood/flight_indicators.h"
#include "cblood/flight_input.h"
#include "cblood/planet.h"
#include "common/util.h"

namespace CBlood {

struct FlightModel {
	byte field[0x4800], overlay[8192], depth[512], records[256], flight[62], masks[124], psg[12], variations[64];
	FlightCurve::GeneratorState terrain;
	int16 drift[16];
	uint16 warning, defenseProgress, damage, phase, sceneryBaseline;
	byte exposureToggle;

	void configure(const byte *flightData, const byte *recordData, const byte *maskData,
			const byte *terrainData, const byte *psgData, const byte *variationData, uint16 curveSeed, uint16 previousCurve,
			byte initialToggle) {
		memset(field, 0, sizeof(field)); memset(overlay, 0, sizeof(overlay)); memset(depth, 0, sizeof(depth));
		memcpy(flight, flightData, sizeof(flight)); memcpy(records, recordData, sizeof(records));
		memcpy(masks, maskData, sizeof(masks)); memcpy(psg, psgData, sizeof(psg));
		memcpy(variations, variationData, sizeof(variations));
		memset(&terrain, 0, sizeof(terrain)); terrain.seed = curveSeed; terrain.previousCurve = previousCurve;
		terrain.progress = READ_BE_UINT16(terrainData);
		terrain.remaining = READ_BE_UINT16(terrainData + 22); terrain.driftDelay = READ_BE_UINT16(terrainData + 24);
		terrain.driftDelta = READ_BE_UINT16(terrainData + 26); terrain.center = READ_BE_UINT16(terrainData + 28);
		terrain.driftIndex = READ_BE_UINT16(terrainData + 30); terrain.target = READ_BE_UINT16(terrainData + 64);
		terrain.entryStep = READ_BE_UINT16(terrainData + 66); terrain.width = READ_BE_UINT16(terrainData + 68);
		for (int i = 0; i < 16; ++i) drift[i] = int16(READ_BE_UINT16(terrainData + 32 + i * 2));
		warning = defenseProgress = 0; damage = 0x700; phase = READ_BE_UINT16(masks + 24);
		sceneryBaseline = 24; exposureToggle = initialToggle;
	}

	bool deploy(uint32 planetSeed, uint16 alienState, uint32 &localSeed) {
		for (uint i = 0; i < sizeof(field); i += 4) WRITE_BE_UINT32(field + i, 0x01344224);
		localSeed = (uint32(uint16((planetSeed >> 16) + 7)) << 16) | uint16(planetSeed);
		terrain.progress = 0;
		static const uint32 callbacks[] = {0x1c664,0x1c676,0x1c68a,0x1c6a2,0x1c6ba,
			0x1c6be,0x1c6c2,0x1c6d0,0x1c6de,0x1c6e8};
		for (int i = 0; i < 5; ++i) {
			const uint32 target = READ_BE_UINT32(variations + (uint16(Planet::nextRandom(localSeed)) & 0x3c));
			uint index = 0;
			while (index < ARRAYSIZE(callbacks) && callbacks[index] != target) ++index;
			if (index == ARRAYSIZE(callbacks)) return false;
			terrain.selected[i] = FlightCurve::Variation(index);
		}
		terrain.remaining = 0;
		WRITE_BE_UINT16(flight + 10, 0);
		for (int i = 0; i < 16; ++i) {
			WRITE_BE_UINT16(records + 4 * i, 0x200 + i * 0x400);
			WRITE_BE_UINT16(records + 4 * i + 2, 0);
		}
		WRITE_BE_UINT16(flight + 40, (alienState & 0x10) ? 0xa0 : 0xff8);
		sceneryBaseline = (alienState & 0x10) ? 32 : 24;
		defenseProgress = 0; damage = 0x700;
		return true;
	}

	void beginDescent() {
		WRITE_BE_UINT32(flight, 0); WRITE_BE_UINT16(flight + 44, 0);
		WRITE_BE_UINT16(flight + 4, 2); WRITE_BE_UINT16(flight + 30, 0x3f0);
		WRITE_BE_UINT16(flight + 8, 22);
	}

	void beginReactivation(uint16 vectorHigh) {
		WRITE_BE_UINT32(flight, 0);
		WRITE_BE_UINT32(flight + 4, 0x00020002);
		WRITE_BE_UINT16(flight + 8, 1);
		WRITE_BE_UINT16(flight + 26, 0x22);
		WRITE_BE_UINT16(flight + 30, 0xfe);
		terrain.lateral = READ_BE_UINT32(flight + 10);
		terrain.altitudeLimit = READ_BE_UINT16(flight + 30);
		uint16 progress = 0;
		for (uint i = 0; i < 10; ++i) {
			FlightCurve::generate(terrain, i ? FlightCurve::kContinueCanyon : FlightCurve::kInitCanyon,
				field + 0x300, records, 0, uint16(vectorHigh + i * 0x400), progress, drift);
		}
		WRITE_BE_UINT32(flight + 10, terrain.lateral);
		WRITE_BE_UINT16(flight + 30, terrain.altitudeLimit);
		WRITE_BE_UINT32(flight + 58, 0x1c874);
		terrain.remaining = 0;
		defenseProgress = 0;
		WRITE_BE_UINT16(flight + 44, 0);
	}

	void applyPacket(const byte *packet, uint16 priorData) {
		FlightControl::applyPacket(flight, packet, priorData, psg, exposureToggle, warning);
	}

	void advanceDescent(byte *screen, bool &syncRequested) {
		FlightDescent::projectFrame(field, overlay, depth, records, flight, terrain, drift);
		FlightControl::steer(records, flight);
		FlightIndicators::State indicators = {};
		indicators.altitude = READ_BE_UINT16(flight + 26); indicators.speed = READ_BE_UINT16(flight + 8);
		indicators.heading = READ_BE_UINT16(flight + 10); indicators.mouseX = READ_BE_UINT16(flight + 22);
		indicators.mouseY = READ_BE_UINT16(flight + 24); indicators.phase = phase;
		indicators.warning = warning; indicators.progress = defenseProgress; indicators.damage = damage;
		FlightIndicators::draw(screen, overlay, masks, indicators);
		phase = indicators.phase; warning = indicators.warning; defenseProgress = indicators.progress;
		damage = indicators.damage; syncRequested = indicators.syncRequested;
	}

	bool finishDescentFrame() {
		const uint16 altitude = READ_BE_UINT16(flight + 30) - 12;
		WRITE_BE_UINT16(flight + 30, altitude);
		if (altitude > 0x100) return false;
		terrain.progress = 0;
		return true;
	}
};

} // namespace CBlood
#endif
