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

#ifndef CBLOOD_FLIGHT_STATE_H
#define CBLOOD_FLIGHT_STATE_H

#include "common/endian.h"

namespace CBlood {

struct FlightState {
	enum {
		kRecordSize = 4,
		kRecordBytes = 256,
		kMouseCenterX = 110,
		kMouseCenterY = 56,
		kMaxSpeed = 22,
		kMinDistance = 2,
		kSliceStep = 50,
		kFarDistance = 500,
		kCurveStride = 0x400,
		kCurveMask = 0x3fff,
		kGeneratorBase = 0x300,
		kSampleBase = 0x400,
		kDepthCenter = 128,
		kDepthColumns = 2 * kDepthCenter
	};

	uint16 updateOffset;
	uint16 renderOffset;
	uint16 distance;
	uint16 renderDistance;
	uint16 speed;
	uint32 lateral;

	byte buttons;
	uint16 mouseX;
	uint16 mouseY;

	uint32 height;
	uint32 maximum;
	uint32 minimum;

	uint16 speedDelay;
	uint16 dangerHeight;
	uint16 exposure;

	uint32 generator;

	void load(const byte *data) {
		enum Offset {
			kUpdateOffset = 0,
			kRenderOffset = 2,
			kDistance = 4,
			kRenderDistance = 6,
			kSpeed = 8,
			kLateral = 10,
			kButtons = 21,
			kMouseX = 22,
			kMouseY = 24,
			kAltitude = 26,
			kMaximum = 30,
			kMinimum = 34,
			kSpeedDelay = 38,
			kDangerHeight = 40,
			kExposure = 44,
			kGenerator = 58
		};

		updateOffset = READ_BE_UINT16(data + kUpdateOffset);
		renderOffset = READ_BE_UINT16(data + kRenderOffset);
		distance = READ_BE_UINT16(data + kDistance);
		renderDistance = READ_BE_UINT16(data + kRenderDistance);
		speed = READ_BE_UINT16(data + kSpeed);
		lateral = READ_BE_UINT32(data + kLateral);

		buttons = data[kButtons];
		mouseX = READ_BE_UINT16(data + kMouseX);
		mouseY = READ_BE_UINT16(data + kMouseY);

		height = READ_BE_UINT32(data + kAltitude);
		maximum = READ_BE_UINT32(data + kMaximum);
		minimum = READ_BE_UINT32(data + kMinimum);

		speedDelay = READ_BE_UINT16(data + kSpeedDelay);
		dangerHeight = READ_BE_UINT16(data + kDangerHeight);
		exposure = READ_BE_UINT16(data + kExposure);
		generator = READ_BE_UINT32(data + kGenerator);
	}

	uint16 heading() const {
		return lateral >> 16;
	}

	void setHeading(uint16 value) {
		lateral = withIntegerPart(lateral, value);
	}

	uint16 altitude() const {
		return height >> 16;
	}

	void setAltitude(uint16 value) {
		height = withIntegerPart(height, value);
	}

	uint16 altitudeLimit() const {
		return maximum >> 16;
	}

	void setAltitudeLimit(uint16 value) {
		maximum = withIntegerPart(maximum, value);
	}

	static uint16 nextRecord(uint16 offset) {
		return (offset & 0xff00) | (byte)(offset + kRecordSize);
	}

	static uint16 previousRecord(uint16 offset) {
		return (offset & 0xff00) | (byte)(offset - kRecordSize);
	}

	static void resetDepth(byte *depth) {
		for (uint i = 0; i < kDepthColumns; ++i)
			WRITE_BE_UINT16(depth + i * sizeof(uint16), kDepthCenter - 1);
	}

private:
	static uint32 withIntegerPart(uint32 fixed, uint16 integer) {
		return ((uint32)integer << 16) | (uint16)fixed;
	}
};

} // namespace CBlood

#endif
