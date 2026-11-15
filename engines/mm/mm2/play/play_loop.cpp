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
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "mm/mm2/play/play_services.h"

namespace MM {
namespace MM2 {

bool MM2Engine::animatePlayInput(uint16 &key) {
	Formats::ImageResource &animation = _playAnimation;
	Common::Array<QueuedSprite> &queue = _playSpriteQueue;
	for (const QueuedSprite &entry : queue)
		drawPlayFrame(animation, entry.image + _playAnimationFrame, entry.x, entry.y);
	if (++_playAnimationFrame == 4)
		_playAnimationFrame = 1;
	g_engine->updateScreen();
	key = waitPlayKeyboard(8);
	return !shouldQuit();
}

bool MM2Engine::processMapTransition(Formats::MapTransitionAction action, uint16 argument, uint32 &result) {
	Formats::ImageResource &floor = _playFloor;
	Formats::ImageResource &walls = _playWalls;
	Formats::ImageResource &animation = _playAnimation;
	Formats::ImageResource &automap = _playAutomap;
	Formats::ImageResource (&outdoorImages)[3] = _playOutdoorImages;
	const Formats::ImageFrame *&floorFrame = _playFloorFrame;
	const byte *&mapAttributes = _playMapAttributes;
	Common::Array<QueuedSprite> &queue = _playSpriteQueue;
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	switch (action) {
	case Formats::kTransitionPageZero: _activeDisplayPage = 0; return true;
	case Formats::kTransitionPageOne: _activeDisplayPage = 1; return true;
	case Formats::kTransitionLoadingMessage: scriptServices.drawCenteredMessage("Please wait..."); return true;
	case Formats::kTransitionFreeResources:
		automap.clear(); floor.clear(); walls.clear(); animation.clear();
		for (uint i = 0; i < 3; ++i) outdoorImages[i].clear();
		floorFrame = nullptr;
		queue.clear();
		_playResidentState[0x398] = 0;
		return true;
	case Formats::kTransitionLoadResources: return loadIndoorResources(argument);
	case Formats::kTransitionLoadAttributes:
		_playMap = _playResidentState[0x392];
		mapAttributes = _worldData.attributesForMap(_playMap);
		if (!mapAttributes)
			return false;
		Common::copy(mapAttributes, mapAttributes + 0x40, _playResidentState.begin() + 0x5986);
		return true;
	case Formats::kTransitionLoadOutdoorTerrain:
		if (!loadOutdoorTerrain()) return false;
		result = READ_LE_UINT32(&_playResidentState[0x37a]);
		return true;
	case Formats::kTransitionLoadEvents:
		return _playEventBlocks.loadPlayEventBlock(_playResidentState[0x392], _playResidentState[0x39d] != 0);
	case Formats::kTransitionLoadMapData: return loadPlayMapLayers();
	case Formats::kTransitionClearScreen: scriptServices.clearScreenRegion(argument); return true;
	case Formats::kTransitionDrawFrame:
		drawPlayScreenFrame(_renderMode == Common::kRenderCGA ? 2 : 4); return true;
	case Formats::kTransitionDrawStatus:
		_playFacing = _playResidentState[0x3cf]; scriptServices.drawStatusBar(); return true;
	case Formats::kTransitionDrawParty: drawPlayPartyList(); return true;
	case Formats::kTransitionUpdateLookahead: {
		Formats::MapBoundaryResult boundary;
		return Formats::WorldData::refreshResidentBoundary(_playResidentState.data(),
			_playResidentState.size(), boundary) == Formats::kMapRefreshed;
	}
	case Formats::kTransitionDrawView: redrawPlayView(); return true;
	case Formats::kTransitionDrawIndoorPanel: drawPlayIndoorSidePanel(); return true;
	case Formats::kTransitionDrawOutdoorPanel: drawOutdoorPanel(); return true;
	case Formats::kTransitionCopyPage:
		g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getPixels(), _playDisplayPage.pitch,
			0, 0, _playDisplayPage.w, _playDisplayPage.h);
		g_engine->updateScreen(); return true;
	default: services.missing = "outdoor map transition service"; return false;
	}
}

bool MM2Engine::processBoundaryTransition(const Formats::MapBoundaryResult &boundary) {
	ScriptServices &scriptServices = *_scriptServices;
	return Formats::WorldData::transitionPlayMap(boundary.mapId, boundary.x, boundary.y,
		_playResidentState.data(), _playResidentState.size(), scriptServices);
}

void MM2Engine::refreshPlayBoundary() {
	RuntimeServices &services = *_playServices;
	services.refreshMapBoundary();
}

bool MM2Engine::syncControlRoster() {
	byte *state = _playResidentState.data();
	if (!READ_LE_UINT16(state + 0x432)) {
		loadMenu2Roster();
		if (!Formats::WorldData::transferPersistentState(state, _playResidentState.size(),
				_menu2PersistentState.data(), _menu2PersistentState.size(), true)) return false;
		Common::copy(_menu2Roster.begin(), _menu2Roster.begin() + 0x1860, state + 0x7e20);
	} else {
		if (_menu2Roster.size() < 0x1860 ||
				!Formats::WorldData::transferPersistentState(state, _playResidentState.size(),
					_menu2PersistentState.data(), _menu2PersistentState.size(), false)) return false;
		Common::copy(state + 0x7e20, state + 0x7e20 + 0x1860, _menu2Roster.begin());
		_menu2PartySlots.clear();
		const uint16 count = READ_LE_UINT16(state + 0x426);
		if (count > 8) return false;
		for (uint i = 0; i < count; ++i) _menu2PartySlots.push_back(READ_LE_UINT16(state + 0x416 + i * 2));
		if (!saveMenu2Roster(false)) return false;
	}
	return true;
}

bool MM2Engine::selectInnParty(byte mode) {
	Formats::ImageResource &floor = _playFloor;
	Formats::ImageResource &walls = _playWalls;
	Formats::ImageResource &animation = _playAnimation;
	Formats::ImageResource &automap = _playAutomap;
	Formats::ImageResource (&outdoorImages)[3] = _playOutdoorImages;
	const Formats::ImageFrame *&floorFrame = _playFloorFrame;
	Common::Array<QueuedSprite> &queue = _playSpriteQueue;
	ScriptServices &scriptServices = *_scriptServices;
	byte *state = _playResidentState.data();
	if (mode == 1) {
		loadMenu2Roster();
		if (!Formats::WorldData::transferPersistentState(state, _playResidentState.size(),
				_menu2PersistentState.data(), _menu2PersistentState.size(), true)) return false;
		Common::copy(_menu2Roster.begin(), _menu2Roster.begin() + 0x1860, state + 0x7e20);
	} else if (mode == 0) {
		if (!scriptServices.syncControlRoster()) return false;
	}
	const byte previousMode = state[0x3ce], town = state[0x392];
	scriptServices.resetViewport();
	automap.clear(); floor.clear(); walls.clear(); animation.clear();
	for (uint i = 0; i < 3; ++i) outdoorImages[i].clear();
	floorFrame = nullptr; queue.clear(); state[0x398] = 0;
	const bool selected = processMenu2TownHandoff(true, town);
	MetaEngine::setKeybindingMode(KBMODE_NONE);
	if (!selected || shouldQuit()) return false;
	state[0x392] = 0xff;
	_activeDisplayPage = 1;
	scriptServices.clearScreenRegion(4);
	drawPlayScreenFrame(_renderMode == Common::kRenderCGA ? 2 : 4);
	scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(state + 0x20e2));
	g_engine->getScreen()->copyRectToSurface(static_cast<const byte *>(_playDisplayPage.getPixels()),
		_playDisplayPage.pitch, 0, 0, _playDisplayPage.w, _playDisplayPage.h);
	_activeDisplayPage = 0;
	g_engine->updateScreen();
	Common::copy(_menu2Roster.begin(), _menu2Roster.begin() + 0x1860, state + 0x7e20);
	state[0x3d4] = _playMap; state[0x393] = _playX; state[0x394] = _playY; state[0x3cf] = _playFacing;
	switch (_playFacing) {
	case 'N': state[0x59c6] = 0xc0; state[0x59c7] = 6; break;
	case 'E': state[0x59c6] = 0x30; state[0x59c7] = 4; break;
	case 'S': state[0x59c6] = 0x0c; state[0x59c7] = 2; break;
	case 'W': state[0x59c6] = 0x03; state[0x59c7] = 0; break;
	default: return false;
	}
	state[0x392] = 0xff; state[0x3ce] = previousMode; state[0x399] = 0xff; state[0x39c] = 7;
	if (!Formats::WorldData::transitionPlayMap(state[0x3d4], state[0x393], state[0x394],
			state, _playResidentState.size(), scriptServices)) return false;
	uint16 partyCount = 0;
	while (partyCount < 8 && READ_LE_UINT16(state + 0x416 + partyCount * 2) != 0xffff)
		++partyCount;
	WRITE_LE_UINT16(state + 0x426, partyCount);
	_menu2PartySlots.clear();
	for (uint i = 0; i < partyCount; ++i)
		_menu2PartySlots.push_back(READ_LE_UINT16(state + 0x416 + i * 2));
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
	_activeDisplayPage = 1;
	const bool fullFrame = READ_LE_UINT16(&_playResidentState[0x4e04]) != 0;
	if (!fullFrame) {
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w != _playDisplayPage.w || screen->h != _playDisplayPage.h) {
			g_engine->getScreen()->markAllDirty();
			return false;
		}
		for (int y = 0; y < screen->h; ++y)
			Common::copy((const byte *)screen->getBasePtr(0, y), (const byte *)screen->getBasePtr(0, y) + screen->w,
				(byte *)_playDisplayPage.getBasePtr(0, y));
		g_engine->getScreen()->markAllDirty();
		scriptServices.clearScreenRegion(8);
	} else {
		scriptServices.clearScreenRegion(4);
		drawPlayScreenFrame(_renderMode == Common::kRenderCGA ? 2 : 4);
	}
	drawPlayPartyList();
	if (fullFrame) drawPlayStatusBar();
	redrawPlayView();
	if (_playResidentState[0x3ce] == 1) drawOutdoorPanel();
	else drawPlayIndoorSidePanel();
	g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getPixels(), _playDisplayPage.pitch,
		0, 0, _playDisplayPage.w, _playDisplayPage.h);
	g_engine->updateScreen();
	return !shouldQuit();
}

bool MM2Engine::advanceRest(int16 ticks) {
	RuntimeServices &services = *_playServices;
	return services.performPlayCommandAction(Formats::kPlayAdvanceTime, uint16(ticks));
}

bool MM2Engine::processPlayLoopAction(Formats::PlayLoopAction action, uint16 argument, uint16 &result) {
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	switch (action) {
	case Formats::kLoopResumeAfterDeath: {
		_activeDisplayPage = 0;
		WRITE_LE_UINT16(&_playResidentState[0x40e], READ_LE_UINT16(&_playResidentState[0x40e]) + 1);
		clearMenu2Cells(7, 6, 33, 17);
		const byte color = _playResidentState[0x346];
		const byte border = color == 3 ? color : _playResidentState[0x342];
		drawText(7, 6, glyphString(0x10), border, false);
		drawText(33, 6, glyphString(0x11), border, false);
		drawText(7, 17, glyphString(0x12), border, false);
		drawText(33, 17, glyphString(0x13), border, false);
		for (uint column = 8; column < 33; ++column) {
			drawText(column, 6, glyphString(0x0e), border, false);
			drawText(column, 17, glyphString(0x0f), border, false);
		}
		for (uint row = 7; row < 17; ++row) {
			drawText(7, row, glyphString(0x14), border, false);
			drawText(33, row, glyphString(0x15), border, false);
		}
		static const char *const lines[] = {
			"     Death Strikes!", "", "Unfortunately, you were", "not successful in your",
			"     last endeavor.", "", " To resume adventuring", "  at the inn in which",
			"    you last stayed", "      press ENTER"
		};
		for (uint row = 0; row < ARRAYSIZE(lines); ++row)
			if (!drawPlayWrappedText(lines[row], 7, 6, 33, 17, 2, row + 1, 0, color, 0)) return false;
		g_engine->updateScreen();
		playPlaySoundEffect(7);
		while (!shouldQuit() && pollPlayKeyboard() != 13) g_engine->sleepMillis(1);
		if (shouldQuit()) return false;
		if (!scriptServices.mixDosClock()) {
			services.missing = "DOS time seed before inn death resume";
			return false;
		}
		_playResidentState[0x392] = _playResidentState[0x3d4];
		return scriptServices.selectInnParty(1);
	}
	case Formats::kLoopPageZero: _activeDisplayPage = 0; return true;
	case Formats::kLoopPageOne: _activeDisplayPage = 1; return true;
	case Formats::kLoopDrawView: _activeDisplayPage = 1; redrawPlayView(); return true;
	case Formats::kLoopDrawAutomap: drawAutomapPanel(); return true;
	case Formats::kLoopCopyAutomap:
		g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getBasePtr(0xe0, 0x10),
			_playDisplayPage.pitch, 0xe0, 0x10, 0x50, 0x38);
		g_engine->updateScreen();
		return true;
	case Formats::kLoopCopyView:
		g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getBasePtr(8, 8),
			_playDisplayPage.pitch, 8, 8, 0xd0, 0x78);
		g_engine->updateScreen();
		return true;
	case Formats::kLoopDrawFacing:
		drawText(0x26, 0x11, Common::String::format("%c", argument),
			_renderMode == Common::kRenderCGA ? 3 : 15, false);
		g_engine->updateScreen();
		return true;
	case Formats::kLoopPollIndoor:
		return scriptServices.animateInput(result);
	case Formats::kLoopProcessTileEvent: {
		const byte *events;
		uint size;
		if (!_playEventBlocks.getPlayEventBlock(events, size)) {
			services.missing = "play event block";
			return false;
		}
		uint16 slots[8];
		for (uint i = 0; i < ARRAYSIZE(slots); ++i)
			slots[i] = READ_LE_UINT16(&_playResidentState[0x416 + i * 2]);
		Formats::CharacterScriptState state = {};
		state.roster = _playResidentState.data() + 0x7e20;
		state.rosterSize = 0x1860;
		state.partySlots = slots;
		state.partySlotCount = ARRAYSIZE(slots);
		state.partyCount = READ_LE_UINT16(&_playResidentState[0x426]);
		scriptServices.missing = nullptr;
		const Formats::ScriptStepResult status = Formats::processTileEvent(state, events, size,
			_playResidentState.data(), _playResidentState.size(), scriptServices);
		if (status != Formats::kScriptStepContinue) {
			services.missing = scriptServices.missing ? scriptServices.missing : "tile-event opcode or service";
			return false;
		}
		return true;
	}
	case Formats::kLoopDirtyRegions:
		return Formats::WorldData::handleDirtyRegions(_playResidentState.data(),
			_playResidentState.size(), scriptServices);
	case Formats::kLoopRefreshStatus: refreshStatus(); return true;
	case Formats::kLoopSearch: return processPlaySearch();
	default: services.missing = "play loop service"; return false;
	}
}

bool MM2Engine::resumeControlDeath() {
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	uint16 result = 0;
	if (services.performPlayLoopAction(Formats::kLoopResumeAfterDeath, 0, result)) return true;
	scriptServices.missing = services.missing;
	return false;
}

} // namespace MM2
} // namespace MM
