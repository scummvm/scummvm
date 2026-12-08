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
#include "common/file.h"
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

bool MM2Engine::animatePlayInput(uint16 &key) {
	mapView().advanceSprites();
	key = waitPlayKeyboard(8);
	return !shouldQuit();
}

bool MM2Engine::processBoundaryTransition(const Maps::MapBoundaryResult &boundary) {
	ScriptServices &scriptServices = *_scriptServices;
	return Maps::transitionPlayMap(boundary.mapId, boundary.x, boundary.y,
		_playState.resident.data(), _playState.resident.size(), scriptServices);
}

void MM2Engine::refreshPlayBoundary() {
	RuntimeServices &services = *_playServices;
	services.refreshMapBoundary();
}

bool MM2Engine::syncControlRoster() {
	byte *state = _playState.resident.data();
	if (!READ_LE_UINT16(state + 0x432)) {
		_roster.load(rosterSaveName());
		if (!Data::transferPersistentState(state, _playState.resident.size(),
				_roster._persistentState.data(), _roster._persistentState.size(), true)) return false;
		Common::copy(_roster._data.begin(), _roster._data.begin() + 0x1860, state + 0x7e20);
	} else {
		if (_roster._data.size() < 0x1860 ||
				!Data::transferPersistentState(state, _playState.resident.size(),
					_roster._persistentState.data(), _roster._persistentState.size(), false)) return false;
		Common::copy(state + 0x7e20, state + 0x7e20 + 0x1860, _roster._data.begin());
		_roster._partySlots.clear();
		const uint16 count = READ_LE_UINT16(state + 0x426);
		if (count > 8) return false;
		for (uint i = 0; i < count; ++i) _roster._partySlots.push_back(READ_LE_UINT16(state + 0x416 + i * 2));
		if (!_roster.save(rosterSaveName(), false)) return false;
	}
	return true;
}

bool MM2Engine::selectInnParty(byte mode) {
	Gfx::ImageResource &floor = mapView()._floor;
	Gfx::ImageResource &walls = mapView()._walls;
	Gfx::ImageResource &animation = mapView()._animation;
	Gfx::ImageResource &automap = mapView()._automap;
	Gfx::ImageResource (&outdoorImages)[3] = mapView()._outdoorImages;
	const Gfx::ImageFrame *&floorFrame = mapView()._floorFrame;
	Common::Array<Views::MapView::QueuedSprite> &queue = mapView()._spriteQueue;
	ScriptServices &scriptServices = *_scriptServices;
	byte *state = _playState.resident.data();
	if (mode == 1) {
		_roster.load(rosterSaveName());
		if (!Data::transferPersistentState(state, _playState.resident.size(),
				_roster._persistentState.data(), _roster._persistentState.size(), true)) return false;
		Common::copy(_roster._data.begin(), _roster._data.begin() + 0x1860, state + 0x7e20);
	} else if (mode == 0) {
		if (!scriptServices.syncControlRoster()) return false;
	}
	const byte previousMode = state[0x3ce], town = state[0x392];
	scriptServices.resetViewport();
	automap.clear(); floor.clear(); walls.clear(); animation.clear();
	for (uint i = 0; i < 3; ++i) outdoorImages[i].clear();
	floorFrame = nullptr; queue.clear(); state[0x398] = 0;
	const bool selected = _views->_inn.selectParty(town);
	MetaEngine::setKeybindingMode(KBMODE_PLAY);
	if (!selected || shouldQuit()) return false;
	state[0x392] = 0xff;
	_activeDisplayPage = 1;
	scriptServices.clearScreenRegion(4);
	panels().drawPlayScreenFrame();
	scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(state + 0x20e2));
	copyDisplayPage(1, 0);
	_activeDisplayPage = 0;
	g_engine->updateScreen();
	Common::copy(_roster._data.begin(), _roster._data.begin() + 0x1860, state + 0x7e20);
	state[0x3d4] = _playState.mapId; state[0x393] = _playState.x; state[0x394] = _playState.y; state[0x3cf] = _playState.facing;
	switch (_playState.facing) {
	case 'N': state[0x59c6] = 0xc0; state[0x59c7] = 6; break;
	case 'E': state[0x59c6] = 0x30; state[0x59c7] = 4; break;
	case 'S': state[0x59c6] = 0x0c; state[0x59c7] = 2; break;
	case 'W': state[0x59c6] = 0x03; state[0x59c7] = 0; break;
	default: return false;
	}
	state[0x392] = 0xff; state[0x3ce] = previousMode; state[0x399] = 0xff; state[0x39c] = 7;
	if (!Maps::transitionPlayMap(state[0x3d4], state[0x393], state[0x394],
			state, _playState.resident.size(), scriptServices)) return false;
	uint16 partyCount = 0;
	while (partyCount < 8 && READ_LE_UINT16(state + 0x416 + partyCount * 2) != 0xffff)
		++partyCount;
	WRITE_LE_UINT16(state + 0x426, partyCount);
	_roster._partySlots.clear();
	for (uint i = 0; i < partyCount; ++i)
		_roster._partySlots.push_back(READ_LE_UINT16(state + 0x416 + i * 2));
	state[0x42e] = 1; state[0x39b] = 0; state[0x430] = 0;
	return true;
}

bool MM2Engine::showPartyLost() {
	ScriptServices &scriptServices = *_scriptServices;
	scriptServices.drawCenteredMessage("You're lost!");
	while (!shouldQuit() && !pollPlayKeyboard()) g_engine->sleepMillis(1);
	return !shouldQuit();
}

bool MM2Engine::redrawPartyLost() {
	ScriptServices &scriptServices = *_scriptServices;
	setActiveDisplayPage(1);
	const bool fullFrame = READ_LE_UINT16(&_playState.resident[0x4e04]) != 0;
	if (!fullFrame) {
		copyDisplayPage(0, 1);
		scriptServices.clearScreenRegion(8);
	} else {
		scriptServices.clearScreenRegion(4);
		panels().drawPlayScreenFrame();
	}
	panels().drawPlayPartyList();
	if (fullFrame) panels().drawPlayStatusBar();
	mapView().redrawView();
	if (_playState.resident[0x3ce] == 1) mapView().drawOutdoorPanel();
	else panels().drawPlayIndoorSidePanel();
	copyDisplayPage(1, 0);
	setActiveDisplayPage(1);
	g_engine->updateScreen();
	return !shouldQuit();
}

bool MM2Engine::advanceRest(int16 ticks) {
	RuntimeServices &services = *_playServices;
	return services.performPlayCommandAction(Game::kPlayAdvanceTime, uint16(ticks));
}

bool MM2Engine::processPlayLoopAction(Game::PlayLoopAction action, uint16 argument) {
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	switch (action) {
	case Game::kLoopResumeAfterDeath: {
		_activeDisplayPage = 0;
		WRITE_LE_UINT16(&_playState.resident[0x40e], READ_LE_UINT16(&_playState.resident[0x40e]) + 1);
		clearMenu2Cells(7, 6, 33, 17);
		const byte color = _playState.resident[0x346];
		const byte border = color == 3 ? color : _playState.resident[0x342];
		drawText(7, 6, Gfx::glyphString(0x10), border, false);
		drawText(33, 6, Gfx::glyphString(0x11), border, false);
		drawText(7, 17, Gfx::glyphString(0x12), border, false);
		drawText(33, 17, Gfx::glyphString(0x13), border, false);
		for (uint column = 8; column < 33; ++column) {
			drawText(column, 6, Gfx::glyphString(0x0e), border, false);
			drawText(column, 17, Gfx::glyphString(0x0f), border, false);
		}
		for (uint row = 7; row < 17; ++row) {
			drawText(7, row, Gfx::glyphString(0x14), border, false);
			drawText(33, row, Gfx::glyphString(0x15), border, false);
		}
		static const char *const lines[] = {
			"     Death Strikes!", "", "Unfortunately, you were", "not successful in your",
			"     last endeavor.", "", " To resume adventuring", "  at the inn in which",
			"    you last stayed", "      press ENTER"
		};
		for (uint row = 0; row < ARRAYSIZE(lines); ++row)
			if (!drawPlayWrappedText(lines[row], 7, 6, 33, 17, 2, row + 1, 0, color, 0)) return false;
		g_engine->updateScreen();
		playGameSound(7);
		while (!shouldQuit() && pollPlayKeyboard() != 13) g_engine->sleepMillis(1);
		if (shouldQuit()) return false;
		if (!scriptServices.mixDosClock()) {
			services.missing = "DOS time seed before inn death resume";
			return false;
		}
		_playState.resident[0x392] = _playState.resident[0x3d4];
		return scriptServices.selectInnParty(1);
	}
	case Game::kLoopPageZero: _activeDisplayPage = 0; return true;
	case Game::kLoopPageOne: _activeDisplayPage = 1; return true;
	case Game::kLoopDrawView: _activeDisplayPage = 1; mapView().redrawView(); return true;
	case Game::kLoopDrawAutomap: mapView().drawAutomapPanel(); return true;
	case Game::kLoopCopyAutomap:
		copyDisplayPageRect(1, 0, 0xe0, 0x10, 0x12f, 0x47);
		g_engine->updateScreen();
		return true;
	case Game::kLoopCopyView:
		copyDisplayPageRect(1, 0, 8, 8, 0xd7, 0x7f);
		g_engine->updateScreen();
		return true;
	case Game::kLoopDrawFacing:
		drawText(0x26, 0x11, Common::String::format("%c", argument),
			_renderMode == Common::kRenderCGA ? 3 : 15, false);
		g_engine->updateScreen();
		return true;
	case Game::kLoopProcessTileEvent: {
		const byte *events;
		uint size;
		if (!_playEventBlocks.getPlayEventBlock(events, size)) {
			services.missing = "play event block";
			return false;
		}
		uint16 slots[8];
		for (uint i = 0; i < ARRAYSIZE(slots); ++i)
			slots[i] = READ_LE_UINT16(&_playState.resident[0x416 + i * 2]);
		Maps::CharacterScriptState state = {};
		state.roster = _playState.resident.data() + 0x7e20;
		state.rosterSize = 0x1860;
		state.partySlots = slots;
		state.partySlotCount = ARRAYSIZE(slots);
		state.partyCount = READ_LE_UINT16(&_playState.resident[0x426]);
		scriptServices.missing = nullptr;
		const Maps::ScriptStepResult status = Maps::processTileEvent(state, events, size,
			_playState.resident.data(), _playState.resident.size(), scriptServices);
		if (status != Maps::kScriptStepContinue) {
			services.missing = scriptServices.missing ? scriptServices.missing : "tile-event opcode or service";
			return false;
		}
		return true;
	}
	case Game::kLoopDirtyRegions:
		return Views::handleDirtyRegions(_playState.resident.data(),
			_playState.resident.size(), scriptServices);
	case Game::kLoopRefreshStatus: panels().refreshStatus(); return true;
	case Game::kLoopSearch: return _views->_search.run();
	default: services.missing = "play loop service"; return false;
	}
}

bool MM2Engine::resumeControlDeath() {
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	if (services.performPlayLoopAction(Game::kLoopResumeAfterDeath, 0)) return true;
	scriptServices.missing = services.missing;
	return false;
}

} // namespace MM2
} // namespace MM
