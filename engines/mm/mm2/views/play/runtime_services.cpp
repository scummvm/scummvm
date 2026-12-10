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

#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/dialogs.h"

namespace MM {
namespace MM2 {

RuntimeServices::RuntimeServices(MM2Engine &owner) : engine(owner) {}

bool RuntimeServices::performPlayLoopAction(Game::PlayLoopAction action, uint16 argument) {
	return engine.play().processPlayLoopAction(action, argument);
}

bool RuntimeServices::isTurnSuspended() const {
	return engine.focusedView() != &engine._views->_play;
}

bool RuntimeServices::performPlayCommandAction(Game::PlayCommandAction action, uint16 argument) {
	return command(action, argument);
}

bool RuntimeServices::startEncounter() {
	if (beginEncounter()) return true;
	if (!missing) missing = "combat encounter display and round loop";
	return false;
}

bool RuntimeServices::showLostMessageAndWait() { return engine._views->_partyRecovery.lost(); }

bool RuntimeServices::refreshBoundary() { refreshMapBoundary(); return true; }

bool RuntimeServices::redrawScreen() { return redrawLost(); }

void RuntimeServices::refreshMapBoundary() {
	Maps::MapBoundaryResult boundary;
	const Maps::MapRefreshResult result = Maps::refreshResidentBoundary(
		engine._playState.resident.data(), engine._playState.resident.size(), boundary);
	if (result == Maps::kMapTransitionRequired) {
		engine._playState.resident[0x393] = boundary.x;
		engine._playState.resident[0x394] = boundary.y;
		if (!transition(boundary))
			error("MM2: Play map transition is not implemented");
	} else if (result != Maps::kMapRefreshed) {
		error("MM2: Could not update play map boundary");
	}
}

int16 RuntimeServices::getBlockReason() {
	int16 reason;
	if (!Maps::getResidentBlockReason(engine._playState.resident.data(),
			engine._playState.resident.size(), reason))
		error("MM2: Could not determine movement block reason");
	return reason;
}

void RuntimeServices::redrawEffectPanel() {
	engine.getScreen()->selectPage(0);
	drawOutdoorPanel();
	g_engine->updateScreen();
	engine.getScreen()->selectPage(1);
}

bool RuntimeServices::redrawLightEffectPanel() {
	engine.getScreen()->selectPage(0);
	drawOutdoorPanel();
	g_engine->updateScreen();
	return true;
}

void RuntimeServices::drawBlockedMessage(int16 reason) {
	static const char *const messages[] = {
		"Barrier!", "Solid!", "Locked!", "Not Locked!", "Success!", "Impassable!", "Can't swim!"
	};
	if (reason < 0 || uint(reason) >= ARRAYSIZE(messages))
		error("MM2: Unsupported movement block reason %d", reason);
	engine.getScreen()->selectPage(0);
	engine.panels().drawCenteredPlayMessage(messages[reason]);
	g_engine->updateScreen();
	engine._playState.resident[0x39a] = 1;
}

void RuntimeServices::showBlockedMessage(int16 reason) {
	drawBlockedMessage(reason);
	engine.play().movementEffect(1, [this]() { engine.getScreen()->selectPage(1); });
}

void RuntimeServices::playMovementSound() {
	engine.play().movementEffect(0, []() {});
}

void RuntimeServices::finishPartyTurn(byte *resident) {
	engine.play().movementEffect(0, [this, resident]() {
		refreshMapBoundary();
		resident[0x39b] = 1;
	});
}

} // namespace MM2
} // namespace MM
