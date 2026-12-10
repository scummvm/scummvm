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
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/data/persistent_state.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/turn.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/maps/character_script.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/views/dialogs.h"
#include <functional>

namespace MM {
namespace MM2 {

bool Views::Play::processBoundaryTransition(const Maps::MapBoundaryResult &boundary) {
	ScriptServices &scriptServices = *_scriptServices;
	return Maps::transitionPlayMap(boundary.mapId, boundary.x, boundary.y,
		g_engine->_playState.resident.data(), g_engine->_playState.resident.size(), scriptServices);
}

void Views::Play::refreshPlayBoundary() {
	RuntimeServices &services = *_playServices;
	services.refreshMapBoundary();
}

bool Views::Play::syncControlRoster() {
	byte *state = g_engine->_playState.resident.data();
	if (!READ_LE_UINT16(state + 0x432)) {
		g_engine->_roster.load(g_engine->rosterSaveName());
		if (!Data::transferPersistentState(state, g_engine->_playState.resident.size(),
				g_engine->_roster._persistentState.data(), g_engine->_roster._persistentState.size(), true)) return false;
		Common::copy(g_engine->_roster._data.begin(), g_engine->_roster._data.begin() + 0x1860, state + 0x7e20);
	} else {
		if (g_engine->_roster._data.size() < 0x1860 ||
				!Data::transferPersistentState(state, g_engine->_playState.resident.size(),
					g_engine->_roster._persistentState.data(), g_engine->_roster._persistentState.size(), false)) return false;
		Common::copy(state + 0x7e20, state + 0x7e20 + 0x1860, g_engine->_roster._data.begin());
		g_engine->_roster._partySlots.clear();
		const uint16 count = READ_LE_UINT16(state + 0x426);
		if (count > 8) return false;
		for (uint i = 0; i < count; ++i) g_engine->_roster._partySlots.push_back(READ_LE_UINT16(state + 0x416 + i * 2));
		if (!g_engine->_roster.save(g_engine->rosterSaveName(), false)) return false;
	}
	return true;
}

bool Views::Play::openInnSelection(byte mode) {
	Gfx::ImageResource &floor = _mapView._floor;
	Gfx::ImageResource &walls = _mapView._walls;
	Gfx::ImageResource &animation = _mapView._animation;
	Gfx::ImageResource &automap = _mapView._automap;
	Gfx::ImageResource (&outdoorImages)[3] = _mapView._outdoorImages;
	const Gfx::ImageFrame *&floorFrame = _mapView._floorFrame;
	Common::Array<Views::MapView::QueuedSprite> &queue = _mapView._spriteQueue;
	ScriptServices &scriptServices = *_scriptServices;
	byte *state = g_engine->_playState.resident.data();
	if (mode == 1) {
		g_engine->_roster.load(g_engine->rosterSaveName());
		if (!Data::transferPersistentState(state, g_engine->_playState.resident.size(),
				g_engine->_roster._persistentState.data(), g_engine->_roster._persistentState.size(), true)) return false;
		Common::copy(g_engine->_roster._data.begin(), g_engine->_roster._data.begin() + 0x1860, state + 0x7e20);
	} else if (mode == 0) {
		if (!scriptServices.syncControlRoster()) return false;
	}
	const byte town = state[0x392];
	scriptServices.resetViewport();
	automap.clear(); floor.clear(); walls.clear(); animation.clear();
	for (uint i = 0; i < 3; ++i) outdoorImages[i].clear();
	floorFrame = nullptr; queue.clear(); state[0x398] = 0;
	return g_engine->_views->_inn.openParty(town);
}

bool Views::Play::finishInnSelection(bool selected) {
	ScriptServices &scriptServices = *_scriptServices;
	byte *state = g_engine->_playState.resident.data();
	const byte previousMode = g_engine->_views->_inn.displayMode();
	MetaEngine::setKeybindingMode(KBMODE_PLAY);
	if (!selected || g_engine->shouldQuit()) return false;
	state[0x392] = 0xff;
	g_engine->_activeDisplayPage = 1;
	scriptServices.clearScreenRegion(4);
	_panels.drawPlayScreenFrame();
	scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(state + 0x20e2));
	g_engine->copyDisplayPage(1, 0);
	g_engine->_activeDisplayPage = 0;
	g_engine->updateScreen();
	Common::copy(g_engine->_roster._data.begin(), g_engine->_roster._data.begin() + 0x1860, state + 0x7e20);
	state[0x3d4] = g_engine->_playState.mapId; state[0x393] = g_engine->_playState.x; state[0x394] = g_engine->_playState.y; state[0x3cf] = g_engine->_playState.facing;
	switch (g_engine->_playState.facing) {
	case 'N': state[0x59c6] = 0xc0; state[0x59c7] = 6; break;
	case 'E': state[0x59c6] = 0x30; state[0x59c7] = 4; break;
	case 'S': state[0x59c6] = 0x0c; state[0x59c7] = 2; break;
	case 'W': state[0x59c6] = 0x03; state[0x59c7] = 0; break;
	default: return false;
	}
	state[0x392] = 0xff; state[0x3ce] = previousMode; state[0x399] = 0xff; state[0x39c] = 7;
	if (!Maps::transitionPlayMap(state[0x3d4], state[0x393], state[0x394],
			state, g_engine->_playState.resident.size(), scriptServices)) return false;
	uint16 partyCount = 0;
	while (partyCount < 8 && READ_LE_UINT16(state + 0x416 + partyCount * 2) != 0xffff)
		++partyCount;
	WRITE_LE_UINT16(state + 0x426, partyCount);
	g_engine->_roster._partySlots.clear();
	for (uint i = 0; i < partyCount; ++i)
		g_engine->_roster._partySlots.push_back(READ_LE_UINT16(state + 0x416 + i * 2));
	state[0x42e] = 1; state[0x39b] = 0; state[0x430] = 0;
	return true;
}

bool Views::Play::redrawPartyLost() {
	ScriptServices &scriptServices = *_scriptServices;
	g_engine->setActiveDisplayPage(1);
	const bool fullFrame = READ_LE_UINT16(&g_engine->_playState.resident[0x4e04]) != 0;
	if (!fullFrame) {
		g_engine->copyDisplayPage(0, 1);
		scriptServices.clearScreenRegion(8);
	} else {
		scriptServices.clearScreenRegion(4);
		_panels.drawPlayScreenFrame();
	}
	_panels.drawPlayPartyList();
	if (fullFrame) _panels.drawPlayStatusBar();
	_mapView.redrawView();
	if (g_engine->_playState.resident[0x3ce] == 1) _mapView.drawOutdoorPanel();
	else _panels.drawPlayIndoorSidePanel();
	g_engine->copyDisplayPage(1, 0);
	g_engine->setActiveDisplayPage(1);
	g_engine->updateScreen();
	return !g_engine->shouldQuit();
}

bool Views::Play::advanceRest(int16 ticks) {
	RuntimeServices &services = *_playServices;
	return services.performPlayCommandAction(Game::kPlayAdvanceTime, uint16(ticks));
}

bool Views::Play::processPlayLoopAction(Game::PlayLoopAction action, uint16 argument) {
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	switch (action) {
	case Game::kLoopResumeAfterDeath: return g_engine->_views->_partyRecovery.died();
	case Game::kLoopPageZero: g_engine->_activeDisplayPage = 0; return true;
	case Game::kLoopPageOne: g_engine->_activeDisplayPage = 1; return true;
	case Game::kLoopDrawView: g_engine->_activeDisplayPage = 1; _mapView.redrawView(); return true;
	case Game::kLoopDrawAutomap: _mapView.drawAutomapPanel(); return true;
	case Game::kLoopCopyAutomap:
		g_engine->copyDisplayPageRect(1, 0, 0xe0, 0x10, 0x12f, 0x47);
		g_engine->updateScreen();
		return true;
	case Game::kLoopCopyView:
		g_engine->copyDisplayPageRect(1, 0, 8, 8, 0xd7, 0x7f);
		g_engine->updateScreen();
		return true;
	case Game::kLoopDrawFacing:
		g_engine->drawText(0x26, 0x11, Common::String::format("%c", argument),
			g_engine->renderMode() == Common::kRenderCGA ? 3 : 15, false);
		g_engine->updateScreen();
		return true;
	case Game::kLoopProcessTileEvent: return g_engine->_views->_tilePrompt.startTileEvent();
	case Game::kLoopDirtyRegions:
		return Views::handleDirtyRegions(g_engine->_playState.resident.data(),
			g_engine->_playState.resident.size(), scriptServices);
	case Game::kLoopRefreshStatus: _panels.refreshStatus(); return true;
	case Game::kLoopSearch: return g_engine->_views->_search.run();
	default: services.missing = "play loop service"; return false;
	}
}

bool Views::Play::resumeControlDeath() {
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	if (services.performPlayLoopAction(Game::kLoopResumeAfterDeath, 0)) return true;
	scriptServices.missing = services.missing;
	return false;
}

} // namespace MM2
} // namespace MM
