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

#include "mm/mm2/data/resident.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {

static const char *const kBlockedMessages[] = {
	"Barrier!", "Solid!", "Locked!", "Not Locked!", "Success!", "Impassable!", "Can't swim!"
};

RuntimeServices::RuntimeServices(MM2Engine &owner) : engine(owner) {}

void RuntimeServices::drawBlockedMessage(int16 reason) {
	if (reason < 0 || (uint)reason >= ARRAYSIZE(kBlockedMessages))
		error("MM2: Unsupported movement block reason %d", reason);
	engine.getScreen()->selectPage(0);
	engine.panelsView().drawCenteredPlayMessage(kBlockedMessages[reason]);
	g_engine->updateScreen();
	engine._playState.resident[Data::kStatusMessageVisible] = 1;
}

void RuntimeServices::finishPartyTurn(byte *resident) {
	engine.playView().movementEffect(0, [this, resident]() {
		refreshMapBoundary();
		resident[Data::kViewRefreshMode] = 1;
	});
}

int16 RuntimeServices::getBlockReason() {
	int16 reason;
	if (!Maps::getResidentBlockReason(engine._playState.resident.data(),
			engine._playState.resident.size(), reason))
		error("MM2: Could not determine movement block reason");
	return reason;
}

bool RuntimeServices::isTurnSuspended() const {
	return engine.focusedView() != &engine._views->_play;
}

bool RuntimeServices::performPlayCommandAction(Game::PlayCommandAction action, uint16 argument) {
	return engine.playView().processCommand(action, argument);
}

bool RuntimeServices::performPlayLoopAction(Game::PlayLoopAction action, uint16 argument) {
	return engine.playView().processPlayLoopAction(action, argument);
}

void RuntimeServices::playMovementSound() {
	engine.playView().movementEffect(0, []() {});
}

void RuntimeServices::redrawEffectPanel() {
	engine.getScreen()->selectPage(0);
	engine.panelsView().selectPanel(Data::kProtectionPanel);
	g_engine->updateScreen();
	engine.getScreen()->selectPage(1);
}

bool RuntimeServices::redrawLightEffectPanel() {
	engine.getScreen()->selectPage(0);
	engine.panelsView().selectPanel(Data::kProtectionPanel);
	g_engine->updateScreen();
	return true;
}

bool RuntimeServices::redrawScreen() {
	return engine.playView().redrawPartyLost();
}

bool RuntimeServices::refreshBoundary() {
	refreshMapBoundary();
	return true;
}

void RuntimeServices::refreshMapBoundary() {
	Maps::MapBoundaryResult boundary;
	const Maps::MapRefreshResult result = Maps::prepareBoundaryMove(
		engine._playState.resident.data(), engine._playState.resident.size(), boundary);
	if (result == Maps::kMapTransitionRequired) {
		if (!engine.playView().processBoundaryTransition(boundary))
			error("MM2: Play map transition is not implemented");
	} else if (result != Maps::kMapRefreshed) {
		error("MM2: Could not update play map boundary");
	}
}

void RuntimeServices::showBlockedMessage(int16 reason) {
	drawBlockedMessage(reason);
	engine.playView().movementEffect(1, [this]() {
		engine.getScreen()->selectPage(1);
	});
}

bool RuntimeServices::showLostMessageAndWait() {
	return engine._views->_partyRecovery.lost();
}

bool RuntimeServices::startEncounter() {
	if (engine._views->_encounter.beginDialog())
		return true;
	if (!missing)
		missing = "combat encounter display and round loop";
	return false;
}

} // namespace MM2
} // namespace MM
