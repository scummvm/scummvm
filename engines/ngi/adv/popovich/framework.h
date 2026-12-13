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

#ifndef NGI_POPOVICH_FRAMEWORK_H
#define NGI_POPOVICH_FRAMEWORK_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/objects.h"
#include "ngi/scene.h"

// Declarations of the code of popovich.exe; names are those of the IDB (tracking/idb/popovich.csv).
// One section per lane, append-only: // ---- <lane> ---- ... // ---- end <lane> ----

namespace NGI {

class Command;
class GameVar;
class Scene;
struct Entrance;
struct WinPreloadItem;

namespace Popovich {

// ---- E1 ----
// ---- end E1 ----

// ---- E2 ----
// ---- end E2 ----

// ---- X ----
// ---- end X ----

// ---- M ----
// ---- end M ----

// ---- F1 ----

// The entry points of the engine (ngi.cpp, scenes.cpp, scene.cpp, input.cpp, messages.cpp)
// loadGam (401FE0): the start of the game, boot is the boot parameter (0 = default start scene)
bool load(int boot);
// doSetScene (402690)
bool doSetScene(const Entrance &entrance);
bool restartGame();
void GameLoader_freeMem();
// updateEvents: the events of the window (mainWindowProc 4091D0)
bool updateEvents();
// updateGame (40A790): true when a frame has to be run, elapsedMs since the last one
bool updateDue(uint32 elapsedMs);
extern int g_frameMs; // the dt given to GameLoader::updateContent, set per scene by setFrameRate
// The scene object of a scene id (the factory in dword_480008, 4013F0)
Scene *createSceneObject(int sceneId);
void updateCursorCommon();
// messageQueueCallback1 (401450)
void messageQueueCallback1(int par);
// the modal object on top has closed
void modalClosed();
// Saves
bool saveGame(int slot, const Common::String &description);
bool loadGame(int slot);
bool canSaveGame();
// The settings: loadVolumeFromRegistry (408A60), storeVolumeToRegistry (408CD0)
void storeVolumeToRegistry();

// ---- end F1 ----

// ---- F2 ----
// ---- end F2 ----

} // End of namespace Popovich

} // End of namespace NGI

#endif
