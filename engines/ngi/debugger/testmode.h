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


#ifndef NGI_TESTMODE_H
#define NGI_TESTMODE_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

namespace NGI {

class Scene;

/** Troubleshooting aids switched on from the command line: --debugflags=imgui, info, fast and
 *  --boot-param=N (N = scene + 100 * spot), see docs/test-mode.md */
struct TestInfo {
	int frame = 0;
	uint32 step = 0;
	bool fast = false;
	Common::String pendingSpot;

	int sceneId = 0;
	Common::String sceneName;
	Common::Point camera;
	Common::Point mouse;
	Common::Point mouseInScene;

	bool hero = false;
	Common::Point heroPos;
	int heroZ = 0;
	uint heroFlags = 0;
	int heroQueue = 0;
	bool heroMirror = false;
	bool heroMoving = false; // a movement, else statics
	Common::String heroAction; // the name of the statics or the movement
	int phase = 0;
	int phases = 0;
	int loopDelay = 0;
	Common::Point size;
	Common::Point anchor;
	Common::Point movementPos;
	Common::Rect quad;

	Common::Array<Common::String> queues;
};

/** the fast flag or a spot: the Info window opens by itself */
bool testmode_active();
/** the number of updates that are simulated for one frame (1 when the fast mode is off) */
int testmode_updatesPerFrame();
/** the spot of the boot parameter, 0: none */
void testmode_setSpot(int spot);
/** every update of the scene logic */
void testmode_update(uint32 elapsed);
/** the state for the Info window */
void testmode_getInfo(TestInfo &info);

/** A scene file into the scene (the synthetic files of xmlcheck, the physics test): the document,
    an FPObjectBuilder in place of the controller's, then CScene::Init */
bool loadSceneXmlFile(Scene &scene, const Common::String &path);

/** --start-movie=dumpload=DIR: every scene is loaded and written as text into DIR (loaddump.cpp);
    dumpclean=DIR runs CGame::CleanXml before the dump */
void runLoadDump(const Common::String &dir, bool clean = false);

/** --start-movie=dumpentry=FILE: roaming objects and hero after the entry (loaddump.cpp) */
void runEntryDump(const Common::String &file);
/** dumprevisit=DIR: entry dump, no queue runs, another scene, the scene again */
void startRevisitDump(const Common::String &dir);
void updateRevisitDump(int frame);

/** --start-movie=xmlcheck=1: tests of the XmlNode helpers and ObjectIdList::find (xmlcheck.cpp) */
/** xmlcheck=1; xmlcheck=load:PATH also loads a scene file of synthetic objects */
void runXmlCheck(const Common::String &what);

/** --start-movie=physics=prog|xml:PATH: the Android physics test (physicstest.cpp) */
void runPhysicsTest(const Common::String &what);

} // End of namespace NGI

#endif
