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
#include "mm/mm2/views/play/monster_animation.h"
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
#include "mm/mm2/maps/events.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/views/dialogs.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"

namespace MM {
namespace MM2 {

void Views::Play::startPlaySession() {
	if (!g_engine->_pendingSaveState.empty()) {
		const byte *saved = g_engine->_pendingSaveState.data();
		g_engine->_playState.mapId = saved[0x392];
		g_engine->_playState.x = saved[0x393];
		g_engine->_playState.y = saved[0x394];
		g_engine->_playState.facing = saved[0x3cf];
		g_engine->_roster._data.resize(0x1860);
		Common::copy(saved + 0x7e20, saved + 0x9680, g_engine->_roster._data.begin());
		g_engine->_roster._persistentState.resize(0x805);
		Common::fill(g_engine->_roster._persistentState.begin(), g_engine->_roster._persistentState.end(), 0);
		if (!Data::transferPersistentState(g_engine->_pendingSaveState.data(), g_engine->_pendingSaveState.size(),
				g_engine->_roster._persistentState.data(), g_engine->_roster._persistentState.size(), false))
			error("MM2: Could not initialize saved state");
		g_engine->_roster._partySlots.clear();
		for (uint i = 0; i < READ_LE_UINT16(saved + 0x426); ++i)
			g_engine->_roster._partySlots.push_back(READ_LE_UINT16(saved + 0x416 + i * 2));
	}
	g_engine->_playState.resident.resize(0x10000);
	Common::fill(g_engine->_playState.resident.begin(), g_engine->_playState.resident.end(), 0);
	g_engine->applyResidentTable("initial_state");
	WRITE_LE_UINT16(&g_engine->_playState.resident[0x4a14], g_engine->_residentSeed);
	WRITE_LE_UINT16(&g_engine->_playState.resident[0x432], 1);
	g_engine->_playSessionActive = true;
	const Common::Array<byte> &spells = g_engine->_resources.spellMetadata();
	if (spells.empty())
		error("MM2: Spell metadata was not initialized");
	Common::copy(spells.begin(), spells.end(), g_engine->_playState.resident.begin() + 0x7d60);
	g_engine->applyResidentTable("prompt_cursor");
	g_engine->applyResidentTable("animation");
	WRITE_LE_UINT16(&g_engine->_playState.resident[0x4964], 1);
	if (g_engine->_roster._data.size() < 0x1860 || g_engine->_roster._partySlots.size() > 8)
		error("MM2: Could not initialize play state");
	static const char *const kPlayTables[] = {
		"character_classes", "training", "search_text", "reward_text", "traps", "rest", "map_view",
		"brain", "caves", "inn_text", "attribute_thresholds", "terrain_images", "monster_tables"
	};
	for (const char *table : kPlayTables)
		g_engine->applyResidentTable(table);
	if (!Data::transferPersistentState(g_engine->_playState.resident.data(), g_engine->_playState.resident.size(),
			g_engine->_roster._persistentState.data(), g_engine->_roster._persistentState.size(), true))
		error("MM2: Could not initialize play state");
	g_engine->applyResidentTable("terrain_classes");
	g_engine->applyResidentTable("outdoor_terrain");
	Common::copy(g_engine->_roster._data.begin(), g_engine->_roster._data.begin() + 0x1860, g_engine->_playState.resident.begin() + 0x7e20);
	for (uint i = 0; i < 8; ++i)
		WRITE_LE_UINT16(&g_engine->_playState.resident[0x416 + i * 2], i < g_engine->_roster._partySlots.size() ? g_engine->_roster._partySlots[i] : 0xffff);
	WRITE_LE_UINT16(&g_engine->_playState.resident[0x426], g_engine->_roster._partySlots.size());
	g_engine->_playState.resident[0x392] = g_engine->_playState.mapId;
	g_engine->_playState.resident[0x393] = g_engine->_playState.x;
	g_engine->_playState.resident[0x394] = g_engine->_playState.y;
	g_engine->_playState.resident[0x3cf] = g_engine->_playState.facing;
	g_engine->applyResidentTable("colors_ega");
	if (g_engine->renderMode() == Common::kRenderCGA) {
		static const byte cgaColors[] = {2, 2, 1, 1, 0, 3, 0, 3, 3};
		Common::copy(cgaColors, cgaColors + sizeof(cgaColors), g_engine->_playState.resident.begin() + 0x33e);
	}
	g_engine->applyResidentTable("event_facing_masks");
	g_engine->applyResidentTable("outdoor_draw");
	WRITE_LE_UINT16(&g_engine->_playState.resident[0x42c], 0xffff);
	if (!g_engine->_mapData.load() || !g_engine->_mapData.attributesForMap(g_engine->_playState.mapId))
		error("MM2: Could not load map data for screen %u", g_engine->_playState.mapId);

	g_engine->getScreen()->clear(0);
	g_engine->_playState.mapType = Maps::getPlayMapType(g_engine->_playState.mapId);
	const bool initialOutdoor = g_engine->_playState.mapType == 3 || g_engine->_playState.mapType == 4 || g_engine->_playState.mapType == 6;
	if (!g_engine->_playEventBlocks.loadPlayEventBlock(g_engine->_playState.mapId, initialOutdoor))
		error("MM2: Could not load map events for screen %u", g_engine->_playState.mapId);
	uint32 eventDigest = 2166136261U;
	for (byte value : g_engine->_playEventBlocks.current())
		eventDigest = (eventDigest ^ value) * 16777619U;
	debug(1, "MM2 map %u event data: %u bytes, FNV-1a %08x", g_engine->_playState.mapId, g_engine->_playEventBlocks.current().size(), eventDigest);
	if (!g_engine->_resources.loadImage("sky", _mapView._sky) || !_mapView.loadIndoorResources(g_engine->_playState.mapType))
		error("MM2: Could not load play view resources");
	g_engine->_playState.mapAttributes = g_engine->_mapData.attributesForMap(g_engine->_playState.mapId);
	g_engine->_playState.resident[0x39c] = g_engine->_playState.mapType;
	g_engine->_playState.resident[0x39d] = initialOutdoor ? 1 : 0;
	Common::copy(g_engine->_playState.mapAttributes, g_engine->_playState.mapAttributes + 0x40, g_engine->_playState.resident.begin() + 0x5986);
	if (initialOutdoor && !_mapView.loadOutdoorTerrain()) error("MM2: Could not load outdoor terrain");
	g_engine->_playState.resident[0x399] = 0xff;
	if (!g_engine->_playState.loadMapLayers(g_engine->_mapData))
		error("MM2: Could not initialize resident map data");
	g_engine->_playDisplayPage.create(g_system->getWidth(), g_system->getHeight(), Graphics::PixelFormat::createFormatCLUT8());
	g_engine->_playDisplayPage.clear(0);
	g_engine->_activeDisplayPage = 1;
	_panels.drawPlayScreenFrame();
	_panels.drawPlayDateAndFacing();
	_panels.drawPlayPartyList();
	_mapView.redrawView();
	if (g_engine->_playState.resident[0x3ce] == 1)
		_mapView.drawOutdoorPanel();
	else
		_panels.drawPlayIndoorSidePanel();
	g_engine->copyDisplayPage(1, 0);
	g_engine->_activeDisplayPage = 0;
	g_engine->updateScreen();
	MetaEngine::setKeybindingMode(KBMODE_PLAY);
	clearPeeked(true);
	g_engine->_playState.resident[0x42e] = 1;

	_playServices.reset(new RuntimeServices(*g_engine));
	_playServices->drawOutdoorPanel = [this]() { _mapView.drawOutdoorPanel(); };
	_scriptServices.reset(new ScriptServices(*g_engine));
	_playServices->beginEncounter = []() { return g_engine->_views->_encounter.run(); };
	_scriptServices->beginEncounter = []() { return g_engine->_views->_encounter.run(); };
	_monsterAnimationServices.reset(new MonsterAnimationServices(*g_engine, _playScriptMonster));
	_scriptServices->trapFrame = [this](uint16 frame, uint16 x, uint16 y) { return drawTrapFrame(frame, x, y); };
	_scriptServices->freeMonsterFrames = [this]() { freeMonsterFrames(); };
	_scriptServices->drawTerrainImage = [this](byte image, byte frame) { return _mapView.drawTerrainImage(image, frame); };
	_scriptServices->renderView = [this]() { _mapView.redrawView(); };
	_scriptServices->reloadResources = [this]() { return _mapView.reloadResources(); };
	_playServices->transition = [this](const Maps::MapBoundaryResult &boundary) { return processBoundaryTransition(boundary); };
	_scriptServices->refreshBoundary = [this]() { refreshPlayBoundary(); };
	_scriptServices->drawOutdoor = [this]() { _mapView.drawOutdoorPanel(); };
	_scriptServices->syncControlRoster = [this]() { return syncControlRoster(); };
	_playServices->redrawLost = [this]() { return redrawPartyLost(); };
	_scriptServices->restAdvance = [this](int16 ticks) { return advanceRest(ticks); };

	_playServices->command = [this](Game::PlayCommandAction action, uint16 argument) { return processCommand(action, argument); };
	_scriptServices->resumeControlDeath = [this]() { return resumeControlDeath(); };
}

bool Views::Play::restorePendingSave() {
	if (g_engine->_pendingSaveState.size() != 0x10000 || g_engine->_playState.resident.size() != 0x10000)
		return false;
	Common::copy(g_engine->_pendingSaveState.begin(), g_engine->_pendingSaveState.end(), g_engine->_playState.resident.begin());
	g_engine->_playState.mapId = g_engine->_playState.resident[0x392];
	g_engine->_playState.mapType = Maps::getPlayMapType(g_engine->_playState.mapId);
	g_engine->_playState.mapAttributes = g_engine->_mapData.attributesForMap(g_engine->_playState.mapId);
	if (!g_engine->_playState.mapAttributes || !_mapView.loadIndoorResources(g_engine->_playState.mapType))
		return false;
	const bool outdoor = g_engine->_playState.resident[0x39d] != 0;
	if (outdoor) {
		g_engine->_playState.resident[0x16da] = 0xff;
		if (!_mapView.loadOutdoorTerrain())
			return false;
	}
	if (!g_engine->_playEventBlocks.loadPlayEventBlock(g_engine->_playState.mapId, outdoor))
		return false;
	Common::copy(g_engine->_pendingSaveState.begin(), g_engine->_pendingSaveState.end(), g_engine->_playState.resident.begin());
	g_engine->_playState.animationFrame = g_engine->_pendingSaveFrame;
	g_engine->applyResidentTable("colors_ega");
	if (g_engine->renderMode() == Common::kRenderCGA) {
		static const byte cgaColors[] = {2, 2, 1, 1, 0, 3, 0, 3, 3};
		Common::copy(cgaColors, cgaColors + sizeof(cgaColors), g_engine->_playState.resident.begin() + 0x33e);
	}
	_scriptServices->textColor = g_engine->_playState.resident[0x346];
	freeMonsterFrames();
	g_engine->_playState.resident[0x9f84] = 0xff;
	Common::copy(g_engine->_playState.resident.begin() + 0x7e20, g_engine->_playState.resident.begin() + 0x9680, g_engine->_roster._data.begin());
	if (!Data::transferPersistentState(g_engine->_playState.resident.data(), g_engine->_playState.resident.size(),
			g_engine->_roster._persistentState.data(), g_engine->_roster._persistentState.size(), false))
		return false;
	g_engine->_roster._partySlots.clear();
	for (uint i = 0; i < READ_LE_UINT16(&g_engine->_playState.resident[0x426]); ++i)
		g_engine->_roster._partySlots.push_back(READ_LE_UINT16(&g_engine->_playState.resident[0x416 + i * 2]));
	clearPeeked(false);
	g_engine->_activeDisplayPage = 1;
	_panels.drawPlayScreenFrame();
	_panels.drawPlayDateAndFacing();
	_panels.drawPlayPartyList();
	_mapView.redrawView();
	if (g_engine->_playState.resident[0x3ce] == 1)
		_mapView.drawOutdoorPanel();
	else
		_panels.drawPlayIndoorSidePanel();
	const bool savedPagesMatch = g_engine->_pendingSavePages.size() == 320 * 200 * 2 &&
		g_engine->_pendingSaveRenderMode == (g_engine->renderMode() == Common::kRenderCGA ? 1 : 0);
	if (!savedPagesMatch && !g_engine->_playState.resident[0x39e] && g_engine->_playState.resident[0x59c8] >= 0x80) {
		const byte *events;
		uint size;
		if (g_engine->_playEventBlocks.getPlayEventBlock(events, size)) {
			const byte tile = byte(g_engine->_playState.resident[0x394] * 16 + g_engine->_playState.resident[0x393]);
			const byte shift = g_engine->_playState.resident[0x59c7];
			const byte mask = shift < 8 ? g_engine->_playState.resident[0x16d2 + shift] : 0;
			for (uint offset = 0; offset + 3 <= size; offset += 3) {
				const byte cell = events[offset], selector = events[offset + 1], directions = events[offset + 2];
				if (!(cell | selector | directions))
					break;
				if (cell != tile || !(directions & mask))
					continue;
				Maps::EventScriptLocation location;
				if (!Maps::locateEventScript(events, size, selector, location) ||
						!location.hasOpcode || location.cursor + 2 >= location.end ||
						events[location.cursor] != 4 || events[location.cursor + 2] != 0xff)
					break;
				uint pointer = location.end;
				uint16 count = (int8)events[location.cursor + 1];
				while (count-- && pointer < size) {
					while (pointer < size && events[pointer] != 0xff)
						++pointer;
					if (pointer < size)
						++pointer;
				}
				Common::String message;
				while (pointer < size && message.size() < 0x6052 - 0x54d0) {
					const byte encoded = events[pointer++];
					if (encoded == 0xff || !(encoded & 0x7f)) {
						_scriptServices->drawOverlayMessage(message.c_str());
						break;
					}
					const byte decoded = encoded & 0x7f;
					message += decoded == 0x40 ? '\n' : char(decoded);
				}
				break;
			}
		}
	}
	g_engine->copyDisplayPage(1, 0);
	if (savedPagesMatch) {
		Graphics::ManagedSurface *screen = g_engine->getScreen();
		if (screen && screen->w == 320 && screen->h == 200 && screen->format.bytesPerPixel == 1 &&
				g_engine->_playDisplayPage.w == 320 && g_engine->_playDisplayPage.h == 200 && g_engine->_playDisplayPage.format.bytesPerPixel == 1) {
			screen->copyRectToSurface(g_engine->_pendingSavePages.data(), 320, 0, 0, 320, 200);
			g_engine->_playDisplayPage.copyRectToSurface(g_engine->_pendingSavePages.data() + 320 * 200, 320, 0, 0, 320, 200);
		}
	}
	g_engine->_activeDisplayPage = 0;
	g_engine->updateScreen();
	g_engine->_pendingSavePages.clear();
	g_engine->_pendingSaveState.clear();
	debug(1, "MM2: Restored ScummVM save on map %u at %u,%u facing %c",
			g_engine->_playState.mapId, g_engine->_playState.resident[0x393], g_engine->_playState.resident[0x394], g_engine->_playState.resident[0x3cf]);
	return true;
}

} // namespace MM2
} // namespace MM
