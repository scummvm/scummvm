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
#include "mm/mm2/play/play_services.h"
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
	if (_menu2Roster.size() < 0x1860 || _menu2PartySlots.size() > 8)
		error("MM2: Could not initialize play state");
	static const char *const kPlayTables[] = {
		"character_classes", "training", "search_text", "reward_text", "traps", "rest", "map_view",
		"brain", "caves", "inn_text", "attribute_thresholds", "terrain_images", "monster_tables"
	};
	for (const char *table : kPlayTables)
		applyResidentTable(table);
	if (!Formats::WorldData::transferPersistentState(_playResidentState.data(), _playResidentState.size(),
			_menu2PersistentState.data(), _menu2PersistentState.size(), true))
		error("MM2: Could not initialize play state");
	applyResidentTable("terrain_classes");
	applyResidentTable("outdoor_terrain");
	Common::copy(_menu2Roster.begin(), _menu2Roster.begin() + 0x1860, _playResidentState.begin() + 0x7e20);
	for (uint i = 0; i < 8; ++i)
		WRITE_LE_UINT16(&_playResidentState[0x416 + i * 2], i < _menu2PartySlots.size() ? _menu2PartySlots[i] : 0xffff);
	WRITE_LE_UINT16(&_playResidentState[0x426], _menu2PartySlots.size());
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
	if (!_playSky.loadFile(getImageResourceName("sky")) || !loadIndoorResources(_playMapType))
		error("MM2: Could not load play view resources");
	_playMapAttributes = _worldData.attributesForMap(_playMap);
	_playResidentState[0x39c] = _playMapType;
	_playResidentState[0x39d] = initialOutdoor ? 1 : 0;
	Common::copy(_playMapAttributes, _playMapAttributes + 0x40, _playResidentState.begin() + 0x5986);
	if (initialOutdoor && !loadOutdoorTerrain()) error("MM2: Could not load outdoor terrain");
	_playResidentState[0x399] = 0xff;
	if (!loadPlayMapLayers())
		error("MM2: Could not initialize resident map data");
	_playDisplayPage.create(g_system->getWidth(), g_system->getHeight(), Graphics::PixelFormat::createFormatCLUT8());
	_playDisplayPage.clear(0);
	_activeDisplayPage = 1;
	drawPlayScreenFrame();
	drawPlayDateAndFacing();
	drawPlayPartyList();
	redrawPlayView();
	if (_playResidentState[0x3ce] == 1)
		drawOutdoorPanel();
	else
		drawPlayIndoorSidePanel();
	copyDisplayPage(1, 0);
	_activeDisplayPage = 0;
	g_engine->updateScreen();
	MetaEngine::setKeybindingMode(KBMODE_PLAY);
	for (const Common::Event &event : _playBufferedEvents)
		noteInputConsumed(event);
	_playBufferedEvents.clear();
	_playResidentState[0x42e] = 1;

	_playServices.reset(new RuntimeServices(*this));
	_playServices->drawOutdoorPanel = [this]() { drawOutdoorPanel(); };
	_scriptServices.reset(new ScriptServices(*this));
	_playServices->beginEncounter = [this]() { return beginEncounter(); };
	_scriptServices->beginEncounter = [this]() { return beginEncounter(); };
	_monsterAnimationServices.reset(new MonsterAnimationServices(*this, _playScriptMonster));
	_scriptServices->trapFrame = [this](uint16 frame, uint16 x, uint16 y) { return drawTrapFrame(frame, x, y); };
	_scriptServices->animateMonsterInput = [this](uint16 &key) { return animateMonsterInput(key); };
	_scriptServices->freeMonsterFrames = [this]() { freeMonsterFrames(); };
	_scriptServices->drawTerrainImage = [this](byte image, byte frame) { return drawTerrainImage(image, frame); };
	_scriptServices->renderView = [this]() { redrawPlayView(); };
	_scriptServices->reloadResources = [this]() { return reloadPlayResources(); };
	_scriptServices->animateInput = [this](uint16 &key) { return animatePlayInput(key); };
	_scriptServices->mapTransition = [this](Formats::MapTransitionAction action, uint16 argument, uint32 &result) { return processMapTransition(action, argument, result); };
	_playServices->transition = [this](const Formats::MapBoundaryResult &boundary) { return processBoundaryTransition(boundary); };
	_scriptServices->refreshBoundary = [this]() { refreshPlayBoundary(); };
	_scriptServices->drawOutdoor = [this]() { drawOutdoorPanel(); };
	_scriptServices->syncControlRoster = [this]() { return syncControlRoster(); };
	_scriptServices->selectInnParty = [this](byte mode) { return selectInnParty(mode); };
	_playServices->showLost = [this]() { return showPartyLost(); };
	_playServices->redrawLost = [this]() { return redrawPartyLost(); };
	_scriptServices->restAdvance = [this](int16 ticks) { return advanceRest(ticks); };

	_playServices->loop = [this](Formats::PlayLoopAction action, uint16 argument, uint16 &result) { return processPlayLoopAction(action, argument, result); };
	_playServices->command = [this](Formats::PlayCommandAction action, uint16 argument) { return processPlayCommand(action, argument); };
	_scriptServices->resumeControlDeath = [this]() { return resumeControlDeath(); };
	while (!shouldQuit()) {
		if (!Formats::WorldData::processPlayLoopIteration(_playResidentState.data(),
				_playResidentState.size(), *_playServices, *_playServices, *_playServices)) {
			if (shouldQuit())
				break;
			error("MM2: %s is not implemented", _playServices->missing ? _playServices->missing : "play loop operation");
		}
	}
	_activeDisplayPage = 0;
}

} // namespace MM2
} // namespace MM
