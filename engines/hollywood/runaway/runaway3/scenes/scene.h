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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY3_SCENES_SCENE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY3_SCENES_SCENE_H

#include "common/scummsys.h"

namespace Hollywood {
namespace Runaway3 {

enum SceneId {
	kCorridor = 2020, kCasino = 2030, kGabbo = 2070, kBedroom = 2100, kPhotos = 2200, kEnd = 2990
};

// Captions and savegames use the room number within the chapter.
inline uint roomNumber(SceneId id) {
	return id / 10 % 100;
}

enum Item { kNone, kFlower, kBox, kMachete, kElastics = 7, kClips, kFunnel = 25, kKey };

enum Verb { kLook = 1, kUse, kTalk, kGo };

enum Flag {
	kEnteredBedroom, kMetGabbo, kTriedHatch, kCutElastics, kMadeBraces, kOfferedBox, kOfferedBraces,
	kMetMarcelo, kAskedHatch, kAskedAct, kAskedRope, kAskedBox, kAskedRetirement,
	kAskedGame, kAskedDoctors, kSeenPoster, kSeenWindow,
	kSeenPhotos, kBrianPortrait, kSeenSuitcase, kSeenHatch, kOpenedWindow, kTriedKeypad,
	kSeenRoom303, kSeenRoom301, kSeenRoom302, kSeenCasino, kTriedCasino, kSeenKeypad,
	kTriedLeftRadiator, kSeenRadiator, kTriedRadiator, kSeenMarcelo, kSeenPillow, kTriedPillow,
	kTriedTable, kTriedOtherTable, kTriedTableAfterHatch, kTriedOtherTableAfterHatch,
	kSeenWardrobe, kTriedWardrobe, kTriedOtherWardrobe, kPutDownItem, kFlagCount
};

struct Room {
	SceneId id;
	uint width, height, chunkCount;
	const char *archive;
	uint backgroundChunk, maskChunk, routeChunk;
};

extern const Room kScene2020, kScene2030, kScene2070, kScene2100, kScene2200, kScene2990;

const Room *findRoom(uint id);

} // End of namespace Runaway3
} // End of namespace Hollywood

#endif
