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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE_REGISTRY_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE_REGISTRY_H

#include "hollywood/runaway/runaway1/detection.h"

namespace Hollywood {

class RunawayAudio;
class RunawayInventory;
class RunawayScene;
class RunawayStrings;
struct RunawayRoom;

RunawayScene *createRunawayRoomScene(const RunawayRoom &room, RunawayAudio &audio, RunawayInventory &inventory,
	const RunawayStrings &strings, RunawayGameType game);

} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE_REGISTRY_H
