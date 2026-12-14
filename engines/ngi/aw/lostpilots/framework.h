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

#ifndef NGI_LOSTPILOTS_FRAMEWORK_H
#define NGI_LOSTPILOTS_FRAMEWORK_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/aw/lostpilots/lostpilots.h"
#include "ngi/aw/lostpilots/classes.h"

// Code of lostpilots.exe; names are those of its IDB
// The classes are in classes.h.

namespace NGI {

class Command;
class GameVar;
class MessageQueue;
class Scene;
struct Entrance;

namespace Lostpilots {

// The entry points of the engine (ngi.cpp, scenes.cpp, scene.cpp, input.cpp, messages.cpp)
// game_init (412770): the start of the game, boot is the boot parameter (0 = default start)
bool load(int boot);
// the project has no doSetScene: the entry only keeps the engine from running the Full Pipe code
bool doSetScene(const Entrance &entrance);
bool restartGame();
void GameLoader_freeMem();
// updateEvents: the events of the window (mainWindowProc 4091D0)
bool updateEvents();
// frame_tick (413DF0): true when a frame has to be run, elapsedMs since the last one
bool updateDue(uint32 elapsedMs);
extern int g_frameMs; // the measured frame time that is handed to the update (the physics step is ms * 0.001)
// The scene object of a scene id
Scene *createSceneObject(int sceneId);
void updateCursorCommon();
// messageQueueCallback1
void messageQueueCallback1(MessageQueue *queue, int par);
// the modal object on top has closed
void modalClosed();
// The original has no saves: the level select is the registry value LastLevel
bool canSaveGame();
// settings_save: the volumes and the key table
void storeVolumeToRegistry();

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
