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
#include "mm/mm2/views/play/play_services.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

bool MM2Engine::loadPlayMapLayers() {
	if (_playResidentState.size() < 0x5fd8)
		return false;
	const byte mapId = _playResidentState[0x392];
	if (mapId == _playResidentState[0x399])
		return true;
	_playResidentState[0x399] = mapId;
	if (!_worldData.loadMapLayer(mapId, 0x100, _playCollisionLayer))
		return false;
	Common::copy(_playCollisionLayer, _playCollisionLayer + 0x100, _playResidentState.begin() + 0x5ad6);
	if (!_worldData.loadMapLayer(mapId, 0, _playVisualLayer))
		return false;
	Common::copy(_playVisualLayer, _playVisualLayer + 0x100, _playResidentState.begin() + 0x59d6);
	static const byte neighborOffsets[] = {0, 2, 1, 3};
	static const uint destinationOffsets[] = {0x5bd6, 0x5cd6, 0x5dd8, 0x5ed8};
	for (uint i = 0; i < ARRAYSIZE(neighborOffsets); ++i) {
		if (!_worldData.loadMapLayer(_playResidentState[0x598b + neighborOffsets[i]], 0,
				_playAdjacentLayers[i]))
			return false;
		Common::copy(_playAdjacentLayers[i], _playAdjacentLayers[i] + 0x100,
			_playResidentState.begin() + destinationOffsets[i]);
	}
	return true;
}

void MM2Engine::showPlayEntry() {
	if (!_pendingSaveState.empty()) {
		const byte *saved = _pendingSaveState.data();
		_playMap = saved[0x392];
		_playX = saved[0x393];
		_playY = saved[0x394];
		_playFacing = saved[0x3cf];
		_roster._data.resize(0x1860);
		Common::copy(saved + 0x7e20, saved + 0x9680, _roster._data.begin());
		_roster._persistentState.resize(0x805);
		Common::fill(_roster._persistentState.begin(), _roster._persistentState.end(), 0);
		if (!Formats::WorldData::transferPersistentState(_pendingSaveState.data(), _pendingSaveState.size(),
				_roster._persistentState.data(), _roster._persistentState.size(), false))
			error("MM2: Could not initialize saved state");
		_roster._partySlots.clear();
		for (uint i = 0; i < READ_LE_UINT16(saved + 0x426); ++i)
			_roster._partySlots.push_back(READ_LE_UINT16(saved + 0x416 + i * 2));
	}
	_playResidentState.resize(0x10000);
	Common::fill(_playResidentState.begin(), _playResidentState.end(), 0);
	applyResidentTable("initial_state");
	WRITE_LE_UINT16(&_playResidentState[0x4a14], _residentSeed);
	WRITE_LE_UINT16(&_playResidentState[0x432], 1);
	_playSessionActive = true;
	struct ResidentSeedReturn {
		MM2Engine &engine;
		~ResidentSeedReturn() {
			engine._residentSeed = READ_LE_UINT16(&engine._playResidentState[0x4a14]);
			engine._playSessionActive = false;
		}
	} residentSeedReturn{*this};
	if (_spellMetadata.size() != 0xc0)
		error("MM2: Spell metadata was not initialized");
	Common::copy(_spellMetadata.begin(), _spellMetadata.end(), _playResidentState.begin() + 0x7d60);
	applyResidentTable("prompt_cursor");
	applyResidentTable("animation");
	WRITE_LE_UINT16(&_playResidentState[0x4964], 1);
	if (_roster._data.size() < 0x1860 || _roster._partySlots.size() > 8)
		error("MM2: Could not initialize play state");
	static const char *const kPlayTables[] = {
		"character_classes", "training", "search_text", "reward_text", "traps", "rest", "map_view",
		"brain", "caves", "inn_text", "attribute_thresholds", "terrain_images", "monster_tables"
	};
	for (const char *table : kPlayTables)
		applyResidentTable(table);
	if (!Formats::WorldData::transferPersistentState(_playResidentState.data(), _playResidentState.size(),
			_roster._persistentState.data(), _roster._persistentState.size(), true))
		error("MM2: Could not initialize play state");
	applyResidentTable("terrain_classes");
	applyResidentTable("outdoor_terrain");
	Common::copy(_roster._data.begin(), _roster._data.begin() + 0x1860, _playResidentState.begin() + 0x7e20);
	for (uint i = 0; i < 8; ++i)
		WRITE_LE_UINT16(&_playResidentState[0x416 + i * 2], i < _roster._partySlots.size() ? _roster._partySlots[i] : 0xffff);
	WRITE_LE_UINT16(&_playResidentState[0x426], _roster._partySlots.size());
	_playResidentState[0x392] = _playMap;
	_playResidentState[0x393] = _playX;
	_playResidentState[0x394] = _playY;
	_playResidentState[0x3cf] = _playFacing;
	applyResidentTable("colors_ega");
	if (_renderMode == Common::kRenderCGA) {
		static const byte cgaColors[] = {2, 2, 1, 1, 0, 3, 0, 3, 3};
		Common::copy(cgaColors, cgaColors + sizeof(cgaColors), _playResidentState.begin() + 0x33e);
	}
	applyResidentTable("event_facing_masks");
	applyResidentTable("outdoor_draw");
	WRITE_LE_UINT16(&_playResidentState[0x42c], 0xffff);
	if (!_worldData.load() || !_worldData.attributesForMap(_playMap))
		error("MM2: Could not load map data for screen %u", _playMap);

	g_engine->getScreen()->clear(0);
	_playMapType = Formats::WorldData::getPlayMapType(_playMap);
	const bool initialOutdoor = _playMapType == 3 || _playMapType == 4 || _playMapType == 6;
	if (!_playEventBlocks.loadPlayEventBlock(_playMap, initialOutdoor))
		error("MM2: Could not load map events for screen %u", _playMap);
	uint32 eventDigest = 2166136261U;
	for (byte value : _playEventBlocks.current())
		eventDigest = (eventDigest ^ value) * 16777619U;
	debug(1, "MM2 map %u event data: %u bytes, FNV-1a %08x", _playMap, _playEventBlocks.current().size(), eventDigest);
	if (!mapView()._sky.loadFile(getImageResourceName("sky")) || !mapView().loadIndoorResources(_playMapType))
		error("MM2: Could not load play view resources");
	_playMapAttributes = _worldData.attributesForMap(_playMap);
	_playResidentState[0x39c] = _playMapType;
	_playResidentState[0x39d] = initialOutdoor ? 1 : 0;
	Common::copy(_playMapAttributes, _playMapAttributes + 0x40, _playResidentState.begin() + 0x5986);
	if (initialOutdoor && !mapView().loadOutdoorTerrain()) error("MM2: Could not load outdoor terrain");
	_playResidentState[0x399] = 0xff;
	if (!loadPlayMapLayers())
		error("MM2: Could not initialize resident map data");
	_playDisplayPage.create(g_system->getWidth(), g_system->getHeight(), Graphics::PixelFormat::createFormatCLUT8());
	_playDisplayPage.clear(0);
	_activeDisplayPage = 1;
	panels().drawPlayScreenFrame();
	panels().drawPlayDateAndFacing();
	panels().drawPlayPartyList();
	mapView().redrawView();
	if (_playResidentState[0x3ce] == 1)
		mapView().drawOutdoorPanel();
	else
		panels().drawPlayIndoorSidePanel();
	copyDisplayPage(1, 0);
	_activeDisplayPage = 0;
	g_engine->updateScreen();
	MetaEngine::setKeybindingMode(KBMODE_PLAY);
	for (const Common::Event &event : _playBufferedEvents)
		noteInputConsumed(event);
	_playBufferedEvents.clear();
	_playResidentState[0x42e] = 1;

	_playServices.reset(new RuntimeServices(*this));
	_playServices->drawOutdoorPanel = [this]() { mapView().drawOutdoorPanel(); };
	_scriptServices.reset(new ScriptServices(*this));
	_playServices->beginEncounter = [this]() { return beginEncounter(); };
	_scriptServices->beginEncounter = [this]() { return beginEncounter(); };
	_monsterAnimationServices.reset(new MonsterAnimationServices(*this, _playScriptMonster));
	_scriptServices->trapFrame = [this](uint16 frame, uint16 x, uint16 y) { return drawTrapFrame(frame, x, y); };
	_scriptServices->animateMonsterInput = [this](uint16 &key) { return animateMonsterInput(key); };
	_scriptServices->freeMonsterFrames = [this]() { freeMonsterFrames(); };
	_scriptServices->drawTerrainImage = [this](byte image, byte frame) { return mapView().drawTerrainImage(image, frame); };
	_scriptServices->renderView = [this]() { mapView().redrawView(); };
	_scriptServices->reloadResources = [this]() { return mapView().reloadResources(); };
	_scriptServices->animateInput = [this](uint16 &key) { return animatePlayInput(key); };
	_scriptServices->mapTransition = [this](Formats::MapTransitionAction action, uint16 argument, uint32 &result) { return processMapTransition(action, argument, result); };
	_playServices->transition = [this](const Formats::MapBoundaryResult &boundary) { return processBoundaryTransition(boundary); };
	_scriptServices->refreshBoundary = [this]() { refreshPlayBoundary(); };
	_scriptServices->drawOutdoor = [this]() { mapView().drawOutdoorPanel(); };
	_scriptServices->syncControlRoster = [this]() { return syncControlRoster(); };
	_scriptServices->selectInnParty = [this](byte mode) { return selectInnParty(mode); };
	_playServices->showLost = [this]() { return showPartyLost(); };
	_playServices->redrawLost = [this]() { return redrawPartyLost(); };
	_scriptServices->restAdvance = [this](int16 ticks) { return advanceRest(ticks); };

	_playServices->loop = [this](Formats::PlayLoopAction action, uint16 argument, uint16 &result) { return processPlayLoopAction(action, argument, result); };
	_playServices->command = [this](Formats::PlayCommandAction action, uint16 argument) { return processPlayCommand(action, argument); };
	_scriptServices->resumeControlDeath = [this]() { return resumeControlDeath(); };
	bool resumeAtInput = !_pendingSaveState.empty();
	if (resumeAtInput && !restorePendingSave())
		error("MM2: Could not restore saved game resources");
	while (!shouldQuit()) {
		const bool resume = resumeAtInput;
		resumeAtInput = false;
		if (!Formats::WorldData::processPlayLoopIteration(_playResidentState.data(),
				_playResidentState.size(), *_playServices, *_playServices, *_playServices, resume)) {
			if (shouldQuit())
				break;
			if (!_pendingSaveState.empty()) {
				if (!restorePendingSave())
					error("MM2: Could not restore saved game resources");
				resumeAtInput = true;
				continue;
			}
			error("MM2: %s is not implemented", _playServices->missing ? _playServices->missing : "play loop operation");
		}
	}
	_activeDisplayPage = 0;
}

bool MM2Engine::restorePendingSave() {
	if (_pendingSaveState.size() != 0x10000 || _playResidentState.size() != 0x10000)
		return false;
	Common::copy(_pendingSaveState.begin(), _pendingSaveState.end(), _playResidentState.begin());
	_playMap = _playResidentState[0x392];
	_playMapType = Formats::WorldData::getPlayMapType(_playMap);
	_playMapAttributes = _worldData.attributesForMap(_playMap);
	if (!_playMapAttributes || !mapView().loadIndoorResources(_playMapType))
		return false;
	const bool outdoor = _playResidentState[0x39d] != 0;
	if (outdoor) {
		_playResidentState[0x16da] = 0xff;
		if (!mapView().loadOutdoorTerrain())
			return false;
	}
	if (!_playEventBlocks.loadPlayEventBlock(_playMap, outdoor))
		return false;
	Common::copy(_pendingSaveState.begin(), _pendingSaveState.end(), _playResidentState.begin());
	_playAnimationFrame = _pendingSaveFrame;
	applyResidentTable("colors_ega");
	if (_renderMode == Common::kRenderCGA) {
		static const byte cgaColors[] = {2, 2, 1, 1, 0, 3, 0, 3, 3};
		Common::copy(cgaColors, cgaColors + sizeof(cgaColors), _playResidentState.begin() + 0x33e);
	}
	_scriptServices->textColor = _playResidentState[0x346];
	freeMonsterFrames();
	_playResidentState[0x9f84] = 0xff;
	Common::copy(_playResidentState.begin() + 0x7e20, _playResidentState.begin() + 0x9680, _roster._data.begin());
	if (!Formats::WorldData::transferPersistentState(_playResidentState.data(), _playResidentState.size(),
			_roster._persistentState.data(), _roster._persistentState.size(), false))
		return false;
	_roster._partySlots.clear();
	for (uint i = 0; i < READ_LE_UINT16(&_playResidentState[0x426]); ++i)
		_roster._partySlots.push_back(READ_LE_UINT16(&_playResidentState[0x416 + i * 2]));
	_playBufferedEvents.clear();
	_activeDisplayPage = 1;
	panels().drawPlayScreenFrame();
	panels().drawPlayDateAndFacing();
	panels().drawPlayPartyList();
	mapView().redrawView();
	if (_playResidentState[0x3ce] == 1)
		mapView().drawOutdoorPanel();
	else
		panels().drawPlayIndoorSidePanel();
	const bool savedPagesMatch = _pendingSavePages.size() == 320 * 200 * 2 &&
		_pendingSaveRenderMode == (_renderMode == Common::kRenderCGA ? 1 : 0);
	if (!savedPagesMatch && !_playResidentState[0x39e] && _playResidentState[0x59c8] >= 0x80) {
		const byte *events;
		uint size;
		if (_playEventBlocks.getPlayEventBlock(events, size)) {
			const byte tile = byte(_playResidentState[0x394] * 16 + _playResidentState[0x393]);
			const byte shift = _playResidentState[0x59c7];
			const byte mask = shift < 8 ? _playResidentState[0x16d2 + shift] : 0;
			for (uint offset = 0; offset + 3 <= size; offset += 3) {
				const byte cell = events[offset], selector = events[offset + 1], directions = events[offset + 2];
				if (!(cell | selector | directions))
					break;
				if (cell != tile || !(directions & mask))
					continue;
				Formats::EventScriptLocation location;
				if (!Formats::WorldData::locateEventScript(events, size, selector, location) ||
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
	copyDisplayPage(1, 0);
	if (savedPagesMatch) {
		Graphics::ManagedSurface *screen = g_engine->getScreen();
		if (screen && screen->w == 320 && screen->h == 200 && screen->format.bytesPerPixel == 1 &&
				_playDisplayPage.w == 320 && _playDisplayPage.h == 200 && _playDisplayPage.format.bytesPerPixel == 1) {
			screen->copyRectToSurface(_pendingSavePages.data(), 320, 0, 0, 320, 200);
			_playDisplayPage.copyRectToSurface(_pendingSavePages.data() + 320 * 200, 320, 0, 0, 320, 200);
		}
	}
	_activeDisplayPage = 0;
	g_engine->updateScreen();
	_pendingSavePages.clear();
	_pendingSaveState.clear();
	debug(1, "MM2: Restored ScummVM save on map %u at %u,%u facing %c",
			_playMap, _playResidentState[0x393], _playResidentState[0x394], _playResidentState[0x3cf]);
	return true;
}

} // namespace MM2
} // namespace MM
