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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/time.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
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
		services.missing = residentState[0x393] >= 16 || residentState[0x394] >= 16 ?
			"full-map stack image index" : "uninitialized full-map facing";
		return false;
	case Game::kPlayGameOptions:
		return engine._views->_gameOptions.open();
	case Game::kPlayDismissHireling: return engine._views->_partyOrder.dismiss();
	case Game::kPlayReorderParty: return engine._views->_partyOrder.reorder();
	case Game::kPlayBashDoor: {
		byte *resident = residentState.data();
		const uint16 cell = uint16(0x59d6 + resident[0x393] + resident[0x394] * 16);
		const byte terrain = (resident[cell] >> (resident[0x59c7] & 31)) & 3;
		auto moveForward = [&]() {
			return Maps::moveParty(false, resident, residentState.size(), services) &&
				services.performPlayCommandAction(Game::kPlayAdvanceTime, 1);
		};
		if (resident[0x39d] == 1 || !terrain || !(resident[0x59c8] & resident[0x59c6] & 0x55))
			return moveForward();
		if (terrain != 2) { services.showBlockedMessage(1); return true; }
		const int16 count = int16(READ_LE_UINT16(resident + 0x426));
		if (count <= 0) return false;
		const uint16 first = READ_LE_UINT16(resident + 0x416);
		if (first >= 48) return false;
		byte might = resident[0x7e20 + first * 0x82 + 0x6b];
		if (count > 1) {
			const uint16 second = READ_LE_UINT16(resident + 0x418);
			if (second >= 48) return false;
			might += resident[0x7e20 + second * 0x82 + 0x6b];
		}
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 value;
		if (!rng.range(10, 109, value)) return false;
		const byte roll = byte(value) / 10;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (roll != 5 && resident[0x5998] > byte(might + roll)) {
			services.showBlockedMessage(2);
			return true;
		}
		if (!rng.range(1, 100, value)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (byte(value) < 51) {
			engine._activeDisplayPage = 0;
			return engine._views->_search.doorTrap();
		}
		const uint16 tile = uint16(resident[0x394] * 16 + resident[0x393]);
		resident[0x59c8] = ((resident[0x59d6 + tile] & resident[0x59c6]) >> 1) ^ resident[0x59c8];
		resident[0x5ad6 + tile] = resident[0x59c8];
		return moveForward();
	}
	case Game::kPlayUnlockDoor: {
		byte *resident = residentState.data();
		engine._activeDisplayPage = 0;
		if (resident[0x39d]) return true;
		const uint16 cell = uint16(0x59d6 + resident[0x393] + resident[0x394] * 16);
		const byte facingBits = resident[cell] & resident[0x59c6];
		if ((facingBits >> (resident[0x59c7] & 31)) != 2) return true;
		if (resident[0x59c8] & (facingBits >> 1)) return engine._views->_search.pickLock();
		services.showBlockedMessage(3);
		return true;
	}
	case Game::kPlaySetPageZero: engine._activeDisplayPage = 0; return true;
	case Game::kPlaySetPageOne: engine._activeDisplayPage = 1; return true;
	case Game::kPlayDrawIndoorPanel: engine.panels().drawPlayIndoorSidePanel(); g_engine->updateScreen(); return true;
	case Game::kPlayDrawOutdoorPanel: engine.mapView().drawOutdoorPanel(); g_engine->updateScreen(); return true;
	case Game::kPlayDrawPartyList: engine.panels().drawPlayPartyList(); g_engine->updateScreen(); return true;
	case Game::kPlaySearch: return engine._views->_search.run();
	case Game::kPlayRest:
		return engine._views->_rest.run();
	case Game::kPlayScreenReset: {
		WRITE_LE_UINT16(&residentState[0x4e04], 0);
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w < 320 || screen->h < 200) {
			g_engine->getScreen()->markAllDirty(); return false;
		}
		for (uint y = 0; y < 200; ++y) {
			const byte *source = static_cast<const byte *>(screen->getBasePtr(0, y));
			byte *destination = static_cast<byte *>(engine._playDisplayPage.getBasePtr(0, y));
			Common::copy(source, source + 320, destination);
		}
		g_engine->getScreen()->markAllDirty();
		engine._activeDisplayPage = 1;
		scriptServices.clearScreenRegion(8);
		engine.panels().drawPlayPartyList();
		if (READ_LE_UINT16(&residentState[0x4e04])) engine.panels().drawPlayStatusBar();
		engine.mapView().redrawView();
		if (residentState[0x3ce] == 1) engine.mapView().drawOutdoorPanel(); else engine.panels().drawPlayIndoorSidePanel();
		engine.copyDisplayPage(1, 0);
		g_engine->updateScreen(); engine._activeDisplayPage = 1;
		WRITE_LE_UINT16(&residentState[0x4e04], uint16(READ_LE_UINT16(&residentState[0x4e04]) + 1));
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
			slots[i] = READ_LE_UINT16(&residentState[0x416 + i * 2]);
		Game::WorldTimeChanges changes;
		if (!Game::advanceTime(argument, residentState.data(), residentState.size(),
				residentState.data() + 0x7e20, 0x1860, slots, ARRAYSIZE(slots),
				int16(READ_LE_UINT16(&residentState[0x426])), changes, &services))
			return false;
		if (changes.redrawDate) {
			engine._activeDisplayPage = 0;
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
