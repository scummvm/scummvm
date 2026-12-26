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

#ifndef CBLOOD_FLIGHT_MODEL_H
#define CBLOOD_FLIGHT_MODEL_H

#include "cblood/atari_layout.h"
#include "cblood/flight_control.h"
#include "cblood/flight_descent.h"
#include "cblood/flight_indicators.h"
#include "cblood/flight_input.h"
#include "cblood/planet.h"
#include "cblood/upcom_data.h"
#include "common/util.h"

namespace Common {
class Serializer;
}

namespace CBlood {

class Resources;

struct FlightModel {
	enum {
		kInitialDamage = 0x700,
		kNormalBaseline = 24,
		kDefenseBaseline = 32,
		kExposureHeight = 0xa0,
		kSafeHeight = 0xff8,
		kDescentStart = 0x3f0,
		kDescentStep = 12,
		kDescentEnd = 0x100
	};

	byte field[0x4800], overlay[8192];
	byte depth[FlightState::kDepthColumns * sizeof(uint16)];
	byte records[FlightState::kRecordBytes], masks[124];
	FlightState motion;
	byte psg[12], variations[64];
	FlightCurve::GeneratorState terrain;
	int16 drift[16];
	uint16 warning, defenseProgress, damage, phase, sceneryBaseline;
	byte exposureToggle;

	void configure(const Resources &resources);
	void syncFlightState(Common::Serializer &s);

	bool deploy(uint32 planetSeed, uint16 alienState, uint32 &localSeed);

	void beginDescent();

	void beginReactivation(uint16 vectorHigh);

	void applyPacket(const byte *packet, uint16 priorData);

	void advanceDescent(byte *screen, bool &syncRequested);

	uint16 speed() const {
		return motion.speed;
	}

	bool updateIndicators(byte *screen);

	bool finishDescentFrame();
};

} // namespace CBlood

#endif
