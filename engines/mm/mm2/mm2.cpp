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

#include "common/system.h"
#include "engines/util.h"
#include "mm/mm2/console.h"
#include "mm/mm2/mm2.h"

namespace MM {
namespace MM2 {

MM2Engine *g_engine = nullptr;

MM2Engine::MM2Engine(OSystem *syst, const MightAndMagicGameDescription *gameDesc) :
		MMEngine(syst, gameDesc), Graphics::Views::Events("mm2", 50) {
	g_engine = this;
}

MM2Engine::~MM2Engine() {
	g_engine = nullptr;
}

bool MM2Engine::pollEngineEvent(Common::Event &event) {
	if (_engineEvents.empty())
		pumpViewEvents();

	if (!_engineEvents.empty()) {
		event = _engineEvents.pop();
		return true;
	}

	if (shouldQuit()) {
		event = Common::Event();
		event.type = Common::EVENT_QUIT;
		return true;
	}

	return false;
}

void MM2Engine::sleepMillis(uint32 millis) {
	pumpViewEvents();
	g_system->delayMillis(millis);
}
void MM2Engine::pumpViewEvents() {
	if (!pumpEvents() && !shouldQuit())
		quitGame();
}

Common::Error MM2Engine::run() {
	initGraphics(320, 200);
	setDebugger(new Console());
	runGame();

	return Common::kNoError;
}

} // namespace MM2
} // namespace MM
