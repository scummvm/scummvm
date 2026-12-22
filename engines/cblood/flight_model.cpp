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

#include "cblood/flight_model.h"
#include "cblood/resources.h"
#include "common/serializer.h"

namespace CBlood {

static const uint32 kInitialField = 0x01344224;
static const uint32 kFlightSeedDelta = 7u << 16;
static const uint kVariationMask = 0x3c;
static const uint kInitialSlices = 16;

void FlightModel::configure(const Resources &resources) {
	memset(field, 0, sizeof(field));
	memset(overlay, 0, sizeof(overlay));
	memset(depth, 0, sizeof(depth));

	byte initialMotion[Atari::kFlightRecords - Atari::kFlightState];
	resources.readResource(Atari::kFlightState, initialMotion, sizeof(initialMotion));
	motion.load(initialMotion);

	resources.readResource(Atari::kFlightRecords, records, sizeof(records));
	resources.readResource(Atari::kFlightMasks, masks, sizeof(masks));
	resources.readResource(Atari::kFlightPsg, psg, sizeof(psg));
	resources.readResource(Atari::kVariations, variations, sizeof(variations));

	memset(&terrain, 0, sizeof(terrain));
	terrain.seed = resources.readU16(Atari::kCurveSeed);
	terrain.previousCurve = resources.readU16(Atari::kPreviousCurve);
	terrain.progress = resources.readU16(Atari::Terrain::kProgress);
	terrain.remaining = resources.readU16(Atari::Terrain::kRemaining);
	terrain.driftDelay = resources.readU16(Atari::Terrain::kDriftDelay);
	terrain.driftDelta = resources.readU16(Atari::Terrain::kDriftDelta);
	terrain.center = resources.readU16(Atari::Terrain::kCenter);
	terrain.driftIndex = resources.readU16(Atari::Terrain::kDriftIndex);
	terrain.target = resources.readU16(Atari::Terrain::kTarget);
	terrain.entryStep = resources.readU16(Atari::Terrain::kEntryStep);
	terrain.width = resources.readU16(Atari::Terrain::kWidth);

	for (uint i = 0; i < ARRAYSIZE(drift); ++i)
		drift[i] = resources.readS16(Atari::Terrain::kDrift + i * sizeof(int16));

	warning = 0;
	defenseProgress = 0;
	damage = kInitialDamage;
	phase = READ_BE_UINT16(masks + 24);
	sceneryBaseline = kNormalBaseline;
	exposureToggle = resources.readU8(Atari::kExposureToggle);
}

void FlightModel::syncFlightState(Common::Serializer &s) {
	// Older saves leave the padding after the native runtime block empty.
	const uint32 kFlightSave = MKTAG('F', 'L', 'T', '1');
	uint32 tag = kFlightSave;
	s.syncAsUint32BE(tag);
	if (tag != kFlightSave)
		return;

	s.syncAsUint16BE(terrain.seed);
	s.syncAsUint16BE(phase);
	s.syncAsUint16BE(warning);
	s.syncAsByte(exposureToggle);

	uint16 lateralFraction = (uint16)motion.lateral;
	uint16 heightFraction = (uint16)motion.height;
	uint16 altitude = motion.altitude();
	s.syncAsUint16BE(lateralFraction);
	s.syncAsUint16BE(heightFraction);
	s.syncAsUint16BE(motion.speedDelay);
	s.syncAsUint16BE(motion.mouseX);
	s.syncAsUint16BE(motion.mouseY);
	s.syncAsUint16BE(altitude);

	if (s.isLoading()) {
		motion.mouseX = MIN<uint16>(motion.mouseX, 2 * FlightState::kMouseCenterX);
		motion.mouseY = MIN<uint16>(motion.mouseY, 2 * FlightState::kMouseCenterY);
		motion.lateral = lateralFraction;
		motion.height = ((uint32)altitude << 16) | heightFraction;
	}
}

bool FlightModel::deploy(uint32 planetSeed, uint16 alienState, uint32 &localSeed) {
	for (uint i = 0; i < sizeof(field); i += 4)
		WRITE_BE_UINT32(field + i, kInitialField);

	localSeed = planetSeed + kFlightSeedDelta;
	terrain.progress = 0;

	for (uint i = 0; i < ARRAYSIZE(terrain.selected); ++i) {
		const uint32 target = READ_BE_UINT32(variations + ((uint16)Planet::nextRandom(localSeed) & kVariationMask));
		uint index = 0;

		while (index < ARRAYSIZE(Atari::kCurveCallbacks) && Atari::kCurveCallbacks[index] != target)
			++index;

		if (index == ARRAYSIZE(Atari::kCurveCallbacks))
			return false;

		terrain.selected[i] = FlightCurve::Variation(index);
	}

	terrain.remaining = 0;
	motion.setHeading(0);

	for (uint i = 0; i < kInitialSlices; ++i) {
		byte *record = records + FlightState::kRecordSize * i;
		WRITE_BE_UINT16(record, FlightState::kCurveStride / 2 + i * FlightState::kCurveStride);
		WRITE_BE_UINT16(record + 2, 0);
	}

	const bool defended = (alienState & Alien::mask(Alien::kDynamicTerrain)) != 0;
	motion.dangerHeight = defended ? kExposureHeight : kSafeHeight;
	sceneryBaseline = defended ? kDefenseBaseline : kNormalBaseline;
	defenseProgress = 0;
	damage = kInitialDamage;

	return true;
}

void FlightModel::beginDescent() {
	motion.updateOffset = 0;
	motion.renderOffset = 0;
	motion.exposure = 0;
	motion.distance = FlightState::kMinDistance;
	motion.setAltitudeLimit(kDescentStart);
	motion.speed = FlightState::kMaxSpeed;
}

void FlightModel::beginReactivation(uint16 vectorHigh) {
	const uint16 kRestartHeight = 0x22;
	const uint16 kRestartLimit = 0xfe;
	const uint kCanyonSlices = 10;

	motion.updateOffset = 0;
	motion.renderOffset = 0;
	motion.distance = FlightState::kMinDistance;
	motion.renderDistance = FlightState::kMinDistance;
	motion.speed = 1;
	motion.setAltitude(kRestartHeight);
	motion.setAltitudeLimit(kRestartLimit);

	terrain.loadMotion(motion);
	uint16 progress = 0;
	for (uint i = 0; i < kCanyonSlices; ++i) {
		const auto entry = i ? FlightCurve::kContinueCanyon : FlightCurve::kInitCanyon;
		const uint16 curve = (uint16)(vectorHigh + i * FlightState::kCurveStride);
		FlightCurve::generate(terrain, entry, field + FlightState::kGeneratorBase, records, 0, curve, progress, drift);
	}
	terrain.storeMotion(motion);

	motion.generator = Atari::kCanyonCallback;
	terrain.remaining = 0;
	defenseProgress = 0;
	motion.exposure = 0;
}

void FlightModel::applyPacket(const byte *packet, uint16 priorData) {
	FlightControl::applyPacket(motion, packet, priorData, psg, exposureToggle, warning);
}

void FlightModel::advanceDescent(byte *screen, bool &syncRequested) {
	FlightDescent::projectFrame(field, overlay, depth, records, motion, terrain, drift);
	FlightControl::steer(records, motion);
	syncRequested = updateIndicators(screen);
}

bool FlightModel::updateIndicators(byte *screen) {
	FlightIndicators::State indicators = {};
	indicators.altitude = motion.altitude();
	indicators.speed = motion.speed;
	indicators.heading = motion.heading();
	indicators.mouseX = motion.mouseX;
	indicators.mouseY = motion.mouseY;
	indicators.phase = phase;
	indicators.warning = warning;
	indicators.progress = defenseProgress;
	indicators.damage = damage;

	FlightIndicators::advance(indicators);
	FlightIndicators::draw(screen, overlay, masks, indicators);

	phase = indicators.phase;
	warning = indicators.warning;
	defenseProgress = indicators.progress;
	damage = indicators.damage;
	return indicators.syncRequested;
}

bool FlightModel::finishDescentFrame() {
	const uint16 altitude = motion.altitudeLimit() - kDescentStep;
	motion.setAltitudeLimit(altitude);

	if (altitude > kDescentEnd)
		return false;

	terrain.progress = 0;
	return true;
}

} // namespace CBlood
