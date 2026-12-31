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

#ifndef SCOOBY_ROOMS_SCENE_DATA_H
#define SCOOBY_ROOMS_SCENE_DATA_H

#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/common/span_utils.h"

// Owns the decoded cell and collision resources retained for the active room
// between loading, viewport drawing, tile streaming, patching, and collision probes.

namespace Scooby {

class RoomSceneData {
public:
	// Creates independent working maps and pristine snapshots from one completed room decode.
	RoomSceneData(Span<const uint8> newBackgroundCells,
				  Span<const uint8> newForegroundCells,
				  Span<const uint8> newCollisionCells)
		: backgroundCells(toArray(newBackgroundCells)), backgroundCellSnapshot(toArray(newBackgroundCells)),
		  foregroundCells(toArray(newForegroundCells)), foregroundCellSnapshot(toArray(newForegroundCells)),
		  collisionCells(toArray(newCollisionCells)) {
	}

	Common::Array<uint8> backgroundCells;

	Common::Array<uint8> backgroundCellSnapshot;

	Common::Array<uint8> foregroundCells;

	Common::Array<uint8> foregroundCellSnapshot;

	Common::Array<uint8> collisionCells;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_SCENE_DATA_H
