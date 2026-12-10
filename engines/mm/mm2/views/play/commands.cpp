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
#include "mm/mm2/data/characters.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/time.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

void Play::movementEffect(int16 effect, std::function<void()> resume) {
	playEffect(effect, [this, resume]() {
		resume();
		if (!_advanceAfterMove) return true;
		_advanceAfterMove = false;
		return processCommand(Game::kPlayAdvanceTime, 1);
	});
}

bool Play::processCommand(Game::PlayCommandAction action, uint16 argument) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	switch (action) {
	case Game::kPlayCharacterDetails: return engine._views->_partySheet.open(argument);
	case Game::kPlayRefreshStatus: engine.panels().refreshStatus(); return true;
	case Game::kPlayQuitConfirmation:
		engine._views->_quitPrompt.open();
		return true;
	case Game::kPlayShowMap:
		if (engine._views->_fullMap.open())
			return true;
		services.missing = residentState[Data::kPlayX] >= 16 || residentState[Data::kPlayY] >= 16 ?
			"full-map stack image index" : "uninitialized full-map facing";
		return false;
	case Game::kPlayGameOptions:
		return engine._views->_gameOptions.open();
	case Game::kPlayDismissHireling: return engine._views->_partyOrder.dismiss();
	case Game::kPlayReorderParty: return engine._views->_partyOrder.reorder();
	case Game::kPlayBashDoor:
		switch (Game::bashDoor(residentState.data())) {
		case Game::DoorAction::move:
			return Maps::moveParty(false, residentState.data(), residentState.size(), services) &&
				services.performPlayCommandAction(Game::kPlayAdvanceTime, 1);
		case Game::DoorAction::wall: services.showBlockedMessage(1); return true;
		case Game::DoorAction::tooStrong: services.showBlockedMessage(2); return true;
		case Game::DoorAction::trap:
			engine.getScreen()->selectPage(0);
			return engine._views->_search.doorTrap();
		default: return false;
		}
	case Game::kPlayUnlockDoor:
		engine.getScreen()->selectPage(0);
		switch (Game::inspectDoor(residentState.data())) {
		case Game::LockState::locked: return engine._views->_search.pickLock();
		case Game::LockState::unlocked: services.showBlockedMessage(3); break;
		case Game::LockState::noDoor: break;
		}
		return true;
	case Game::kPlaySetPageZero: engine.getScreen()->selectPage(0); return true;
	case Game::kPlaySetPageOne: engine.getScreen()->selectPage(1); return true;
	case Game::kPlayDrawIndoorPanel: engine.panels().drawPlayIndoorSidePanel(); g_engine->updateScreen(); return true;
	case Game::kPlayDrawOutdoorPanel: engine.mapView().drawOutdoorPanel(); g_engine->updateScreen(); return true;
	case Game::kPlayDrawPartyList: engine.panels().drawPlayPartyList(); g_engine->updateScreen(); return true;
	case Game::kPlaySearch: return engine._views->_search.run();
	case Game::kPlayRest:
		return engine._views->_rest.run();
	case Game::kPlayScreenReset: {
		WRITE_LE_UINT16(&residentState[Data::kDrawFullPlayFrame], 0);
		if (!engine.getScreen()->copyScreenToBack())
			return false;
		engine.getScreen()->selectPage(1);
		scriptServices.clearScreenRegion(8);
		engine.panels().drawPlayPartyList();
		if (READ_LE_UINT16(&residentState[Data::kDrawFullPlayFrame])) engine.panels().drawPlayStatusBar();
		engine.mapView().redrawView();
		if (residentState[Data::kPanelMode] == Data::kProtectionPanel) engine.mapView().drawOutdoorPanel(); else engine.panels().drawPlayIndoorSidePanel();
		engine.getScreen()->copyPage(1, 0);
		g_engine->updateScreen(); engine.getScreen()->selectPage(1);
		WRITE_LE_UINT16(&residentState[Data::kDrawFullPlayFrame], uint16(READ_LE_UINT16(&residentState[Data::kDrawFullPlayFrame]) + 1));
		return true;
	}
	case Game::kPlayTurn:
		return Maps::turnParty(argument, residentState.data(), residentState.size(), services);
	case Game::kPlayMove:
		return Maps::moveParty(argument == 0xf3, residentState.data(), residentState.size(), services);
	case Game::kPlayAdvanceTime: {
		if (effectPending()) {
			assert(argument == 1);
			_advanceAfterMove = true;
			return true;
		}
		uint16 slots[8];
		for (uint i = 0; i < ARRAYSIZE(slots); ++i)
			slots[i] = READ_LE_UINT16(&residentState[Data::kPartyRosterIndices + i * 2]);
		Game::WorldTimeChanges changes;
		if (!Game::advanceTime(argument, residentState.data(), residentState.size(),
				residentState.data() + Data::kRoster, 0x1860, slots, ARRAYSIZE(slots),
				int16(READ_LE_UINT16(&residentState[Data::kPartyCount])), changes,
				[&services]() { return services.redrawLightEffectPanel(); }))
			return false;
		if (changes.redrawDate) {
			engine.getScreen()->selectPage(0);
			engine.panels().drawPlayDateAndFacing();
			g_engine->updateScreen();
		}
		return true;
	}
	default: services.missing = "play command"; return false;
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
