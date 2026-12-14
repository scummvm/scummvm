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
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

int g_frameMs = 42;

// game_init (412770)
bool load(int boot) {
	warning("STUB/untested: Lostpilots::load");
	return false;
}

bool doSetScene(const Entrance &entrance) {
	warning("STUB/untested: Lostpilots::doSetScene");
	return false;
}

bool restartGame() {
	warning("STUB/untested: Lostpilots::restartGame");
	return false;
}

void GameLoader_freeMem() {
	warning("STUB/untested: Lostpilots::GameLoader_freeMem");
}

// mainWindowProc: the stub only drains the events
bool updateEvents() {
	Common::Event event;
	Common::EventManager *eventMan = g_system->getEventManager();

	while (eventMan->pollEvent(event)) {
	}

	return false;
}

// frame_tick (413DF0)
bool updateDue(uint32 elapsedMs) {
	return elapsedMs >= 33;
}

Scene *createSceneObject(int sceneId) {
	warning("STUB/untested: Lostpilots::createSceneObject");
	return new Scene();
}

void updateCursorCommon() {
	warning("STUB/untested: Lostpilots::updateCursorCommon");
}

void messageQueueCallback1(MessageQueue *queue, int par) {
	warning("STUB/untested: Lostpilots::messageQueueCallback1");
}

void modalClosed() {
	warning("STUB/untested: Lostpilots::modalClosed");
}

bool canSaveGame() {
	return false;
}

void storeVolumeToRegistry() {
	warning("STUB/untested: Lostpilots::storeVolumeToRegistry");
}

} // End of namespace Lostpilots

} // End of namespace NGI
