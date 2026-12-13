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

#include "common/events.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/interaction.h"
#include "ngi/scene.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

int g_frameMs = 42;

// loadGam (401FE0)
bool load(int boot) {
	warning("STUB/untested: Popovich::load");
	return false;
}

// doSetScene (402690)
bool doSetScene(const Entrance &entrance) {
	warning("STUB/untested: Popovich::doSetScene");
	return false;
}

bool restartGame() {
	warning("STUB/untested: Popovich::restartGame");
	return false;
}

void GameLoader_freeMem() {
	warning("STUB/untested: Popovich::GameLoader_freeMem");
}

// mainWindowProc (4091D0): the stub only drains the events
bool updateEvents() {
	Common::Event event;
	Common::EventManager *eventMan = g_system->getEventManager();

	while (eventMan->pollEvent(event)) {
	}

	return false;
}

// updateGame (40A790)
bool updateDue(uint32 elapsedMs) {
	return elapsedMs >= 33;
}

// 4013F0
Scene *createSceneObject(int sceneId) {
	warning("STUB/untested: Popovich::createSceneObject");
	return new Scene();
}

void updateCursorCommon() {
	warning("STUB/untested: Popovich::updateCursorCommon");
}

// messageQueueCallback1 (401450)
void messageQueueCallback1(int par) {
	warning("STUB/untested: Popovich::messageQueueCallback1");
}

void modalClosed() {
	warning("STUB/untested: Popovich::modalClosed");
}

bool saveGame(int slot, const Common::String &description) {
	warning("STUB/untested: Popovich::saveGame");
	return false;
}

bool loadGame(int slot) {
	warning("STUB/untested: Popovich::loadGame");
	return false;
}

bool canSaveGame() {
	return false;
}

// storeVolumeToRegistry (408CD0)
void storeVolumeToRegistry() {
	warning("STUB/untested: Popovich::storeVolumeToRegistry");
}

} // End of namespace Popovich

} // End of namespace NGI
