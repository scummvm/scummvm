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
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/cave_rules.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/maps/events.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/interactions/caves.h"
#include "mm/mm2/views/interactions/control_room.h"
#include "mm/mm2/views/locations/arena.h"
#include "mm/mm2/views/locations/blacksmith.h"
#include "mm/mm2/views/locations/detox.h"
#include "mm/mm2/views/locations/tavern.h"
#include "mm/mm2/views/locations/temple.h"
#include "mm/mm2/views/locations/training.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/text_entry.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {

static const byte kRegionLeft[] = {1, 1, 1, 1, 0, 1, 1, 15, 1};
static const byte kRegionTop[] = {19, 20, 17, 1, 0, 11, 1, 17, 1};
static const byte kRegionRight[] = {38, 38, 38, 38, 39, 38, 38, 38, 26};
static const byte kRegionBottom[] = {22, 22, 22, 22, 24, 22, 9, 22, 15};

void ScriptServices::clearScreenRegion(byte region) {
	if (region >= ARRAYSIZE(kRegionLeft))
		error("MM2: Script screen region %u is not implemented", region);
	engine.getScreen()->clearMenu2Cells(kRegionLeft[region], kRegionTop[region], kRegionRight[region], kRegionBottom[region]);
}

void ScriptServices::copyPlayView() {
	engine.getScreen()->copyDisplayPageRect(1, 0, 8, 8, 0xd7, 0x7f);
	g_engine->updateScreen();
}

void ScriptServices::drawCenteredMessage(const char *message) {
	engine.panelsView().drawCenteredPlayMessage(message);
	textColor = engine._playState.resident[Data::kNormalTextColor];
	Gfx::Windows &w = engine.getScreen()->windows();
	centeredWindow = Gfx::TextWindowState{0, 0, 39, 24, w.textCursorX(), w.textCursorY(), true};
	if (engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
}

void ScriptServices::drawFramedMessage(const char *message) {
	const byte frameColor = engine._playState.resident[Data::kMenuTextColor];
	engine.getScreen()->drawText(7, 7, Gfx::glyphString(Gfx::kBorderTopLeft), frameColor, false);
	for (uint column = 8; column <= 18; ++column)
		engine.getScreen()->drawText(column, 7, Gfx::glyphString(Gfx::kBorderTop), frameColor, false);
	engine.getScreen()->drawText(19, 7, Gfx::glyphString(Gfx::kBorderTopRight), frameColor, false);
	for (uint row = 8; row <= 9; ++row) {
		engine.getScreen()->drawText(7, row, Gfx::glyphString(Gfx::kBorderLeft), frameColor, false);
		engine.getScreen()->drawText(8, row, "           ", frameColor, false);
		engine.getScreen()->drawText(19, row, Gfx::glyphString(Gfx::kBorderRight), frameColor, false);
	}
	engine.getScreen()->drawText(7, 10, Gfx::glyphString(Gfx::kBorderBottomLeft), frameColor, false);
	for (uint column = 8; column <= 18; ++column)
		engine.getScreen()->drawText(column, 10, Gfx::glyphString(Gfx::kBorderBottom), frameColor, false);
	engine.getScreen()->drawText(19, 10, Gfx::glyphString(Gfx::kBorderBottomRight), frameColor, false);
	const Common::String stem = Gfx::glyphString(Gfx::kBorderRight) + Gfx::glyphString(0x7e) + Gfx::glyphString(Gfx::kBorderLeft);
	for (uint row = 11; row <= 13; ++row)
		engine.getScreen()->drawText(12, row, stem, frameColor, 0xff, false);
	const Common::String end = Gfx::glyphString(Gfx::kBorderBottomRight) + Gfx::glyphString(0x7e) + Gfx::glyphString(Gfx::kBorderBottomLeft);
	engine.getScreen()->drawText(12, 14, end, frameColor, 0xff, false);
	textColor = engine._playState.resident[Data::kNormalTextColor];
	engine.getScreen()->clearMenu2Cells(8, 8, 18, 9);
	const byte color = engine.renderMode() == Common::kRenderCGA ? 3 : 15;
	if (!engine.getScreen()->drawPlayWrappedText(message, 8, 8, 18, 9, 0, 0, 2, color, 0))
		error("MM2: Could not draw framed message text");
	if (engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
}

void ScriptServices::drawMessageAtRow(byte row, const char *message) {
	engine.getScreen()->clearMenu2Cells(1, row, 0x26, 0x16);
	engine.getScreen()->drawText(1, row, message, textColor, false);
	if (engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
}

void ScriptServices::drawMessageBox(const char *message, byte lineCount) {
	const byte half = lineCount >> 1;
	const byte row = half < 5 ? 4 - half : 0;
	const byte color = engine.renderMode() == Common::kRenderCGA ? 3 : 15;
	if (!engine.getScreen()->drawPlayWrappedText(message, 4, 3, 0x18, 0x0d, 0, row, 2, color, 0xff))
		error("MM2: Could not draw message box text");
	if (engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
}

void ScriptServices::drawOverlayMessage(const char *message) {
	const int difference = 28 - (int)(Common::String(message).size());
	const byte column = (byte)(difference >= 0 ? difference / 2 : -((1 - difference) / 2));
	if (!engine.getScreen()->drawPlayWrappedText(message, 0, 0, 39, 24, column, 3, 0, textColor, 0xff))
		error("MM2: Could not draw overlay message in its text window");
	if (engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
}

void ScriptServices::drawPlayStatusSeparator() {
	engine.panelsView().drawPlayStatusSeparator();
	textColor = engine._playState.resident[Data::kNormalTextColor];
	if (engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
}

void ScriptServices::drawPressSpacePrompt() {
	engine.getScreen()->windows().setTextColor(textColor);
	engine.panelsView().drawPressSpacePrompt();
	if (engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
}

void ScriptServices::drawServiceJunctions() {
	engine.panelsView().drawPlayBorderJunctions();
	textColor = engine._playState.resident[Data::kNormalTextColor];
}

bool ScriptServices::mixDosClock() {
	engine._residentSeed = READ_LE_UINT16(&engine._playState.resident[Data::kRandomSeed]);
	engine.mixResidentSeedWithClock();
	WRITE_LE_UINT16(&engine._playState.resident[Data::kRandomSeed], engine._residentSeed);
	return true;
}

void ScriptServices::reloadMapResources() {
	if (engine._playState.resident[Data::kMapResourcesReleased] && !engine.mapView().reloadResources())
		error("MM2: Reloading released play resources is not implemented");
	engine._playState.resident[Data::kMapResourcesReleased] = 0;
}

void ScriptServices::resetViewport() {
	engine.playView().monsterAnimation().release();
	WRITE_LE_UINT16(&engine._playState.resident[Data::kMonsterResourceOffset], 0);
	WRITE_LE_UINT16(&engine._playState.resident[Data::kMonsterResourceSegment], 0);
}

bool ScriptServices::writeScriptTextSpace() {
	uint16 flags = READ_LE_UINT16(&engine._playState.resident[Data::kTextCursorAdvanceEnabled]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	return input.writeCharacter(' ');
}

bool ScriptServices::editScriptText(uint16 key, byte *buffer, uint maxLength, uint &length, bool &ended) {
	uint16 flags = READ_LE_UINT16(&engine._playState.resident[Data::kTextCursorAdvanceEnabled]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	const uint previousLength = length;
	const Views::TextInputAction action = Views::processTextInputKey((byte)key, buffer, maxLength, length);
	ended = action == Views::kTextComplete || action == Views::kTextCancel;
	if (action == Views::kTextAppend)
		return input.writeCharacter((byte)key);
	if (action == Views::kTextErase || action == Views::kTextCancel)
		return centeredWindow.eraseCharacters(action == Views::kTextErase ? 1 : previousLength, input);
	return true;
}

bool ScriptServices::runScriptOverlay(byte command) {
	if (engine._playState.resident.size() < 0x10000)
		return false;

	auto &views = *engine._views;
	switch (command) {
	case Maps::kServiceTavern:
		return views._tavern.beginDialog();
	case Maps::kServiceTraining:
		return views._training.beginDialog();
	case Maps::kServiceTemple:
	case Maps::kServiceGuild:
		return views._temple.visit(command == Maps::kServiceGuild);
	case Maps::kServiceBlacksmith:
		return views._blacksmith.beginDialog();
	case Maps::kServiceDetox:
		return views._detox.beginDialog();
	case Maps::kServiceArena:
		return views._arena.beginDialog();
	case Maps::kServiceControlRoom:
		return views._controlRoom.beginDialog();
	case Maps::kServiceCaveEncounter:
		return Game::prepareCaveEncounter(engine._playState.resident.data()) && engine._views->_encounter.beginDialog();
	case Maps::kServiceJoke:
	case Maps::kServiceHoardall:
	case Maps::kServiceSlayer:
	case Maps::kServiceCircus:
	case Maps::kServiceWayback:
	case Maps::kServiceTeleport:
	case Maps::kServiceSlide:
	case Maps::kServiceFirstRack:
	case Maps::kServiceSecondRack:
	case Maps::kServiceLastRack:
	case Maps::kServiceTradeGold:
	case Maps::kServiceTradePartyGold:
	case Maps::kServiceDonateGems:
	case Maps::kServiceRaiseMaxHp:
		return views._caves.visit(command);
	default:
		return false;
	}
}

void ScriptServices::clearTrainingCells(byte left, byte top, byte right, byte bottom) {
	engine.getScreen()->clearMenu2Cells(left, top, right, bottom);
}

void ScriptServices::writeItemName(byte item) {
	writeResidentText(Data::itemRecordOffset(item));
}

void ScriptServices::writeResidentText(uint16 offset) {
	const byte *resident = engine._playState.resident.data();
	uint end = offset;
	while (end < engine._playState.resident.size() && resident[end])
		++end;
	if (end >= engine._playState.resident.size())
		error("MM2: Invalid resident text at %04x", offset);
	writeText(reinterpret_cast<const char *>(resident + offset));
}

void ScriptServices::writeText(const char *text) {
	Gfx::TextWindowState window;
	const byte color = engine._playState.resident[Data::kNormalTextColor];
	if (!engine.getScreen()->drawPlayWrappedText(text, 0, 0, 39, 24,
			trainingColumn, trainingRow, 0, trainingHighlight ? 0 : color, trainingHighlight ? color : 0, &window))
		error("MM2: Could not draw training text");
	trainingColumn = window.column;
	trainingRow = window.row;
}

void ScriptServices::writeTrainingCharacter(byte value) {
	const byte color = engine._playState.resident[Data::kNormalTextColor];
	engine.getScreen()->drawText(trainingColumn, trainingRow, Gfx::glyphString(value), trainingHighlight ? 0 : color,
		trainingHighlight ? color : 0, false);
	++trainingColumn;
}

void ScriptServices::writeTrainingDecimal(uint32 value) {
	writeText(Gfx::formatNativeDecimal(value).c_str());
}

void ScriptServices::drawEscapePrompt() {
	Gfx::Windows &w = engine.getScreen()->windows();
	w.setTextColor(engine._playState.resident[Data::kNormalTextColor]);
	w.setTextHighlight(trainingHighlight);
	engine.panelsView().drawEscToGoBackPrompt();
	w.setTextHighlight(0);
	trainingColumn = w.textCursorX();
	trainingRow = w.textCursorY();
}

void ScriptServices::drawMemberPrompt() {
	byte *resident = engine._playState.resident.data();
	const Common::String prompt = Common::String::format("Who Will Try (1 - %c) ", resident[Data::kPartyCount] + '0');
	drawEscapePrompt();
	drawCenteredMessage(prompt.c_str());
}

bool ScriptServices::gatherTrainingGold(uint16 selected) {
	byte *resident = engine._playState.resident.data();
	if (Data::signedPartyRosterSlot(resident, selected) >= 24)
		return true;
	const int16 count = Data::partyMemberCount(resident);
	uint32 total = 0;
	for (int16 i = 0; i < count; ++i) {
		const int16 slot = Data::signedPartyRosterSlot(resident, i);
		if (slot < 24) {
			byte *gold = resident + (uint16)(Data::kRoster + slot * Data::kCharacterRecordSize + Data::kGold);
			total += READ_LE_UINT32(gold);
			WRITE_LE_UINT32(gold, 0);
		}
	}
	const uint16 recipient = Data::partyRosterSlot(resident, selected);
	WRITE_LE_UINT32(resident + (uint16)(Data::kRoster + recipient * Data::kCharacterRecordSize + Data::kGold), total);
	return true;
}

void ScriptServices::finishTrainingRegions() {
	if (!redrawRegions(engine._playState.resident.data(), engine._playState.resident.size()))
		error("MM2: Could not redraw training hall changes");
}

bool ScriptServices::restMapTransition(byte map, byte x, byte y) {
	return transitionPlayMap(map, x, y, engine._playState.resident.data(),
		engine._playState.resident.size());
}

bool ScriptServices::performMapTransition(Maps::MapTransitionAction action, uint16 argument, uint32 &result) {
	Views::MapView &view = engine.mapView();
	PlayState &state = engine._playState;
	switch (action) {
	case Maps::kTransitionPageZero:
		engine.getScreen()->selectPage(0);
		return true;
	case Maps::kTransitionPageOne:
		engine.getScreen()->selectPage(1);
		return true;
	case Maps::kTransitionLoadingMessage:
		drawCenteredMessage("Please wait...");
		return true;
	case Maps::kTransitionFreeResources:
		view.clearSceneResources();
		return true;
	case Maps::kTransitionLoadResources:
		return view.loadSceneResources(argument);
	case Maps::kTransitionLoadAttributes:
		state.mapId = state.resident[Data::kCurrentMapId];
		state.mapAttributes = engine._mapData.attributesForMap(state.mapId);
		if (!state.mapAttributes)
			return false;
		Common::copy(state.mapAttributes, state.mapAttributes + 0x40, state.resident.begin() + Data::kCurrentMapAttributes);
		return true;
	case Maps::kTransitionLoadOutdoorTerrain:
		if (!view.loadOutdoorTerrain())
			return false;
		result = READ_LE_UINT32(&state.resident[Data::kOutdoorTerrainHandle]);
		return true;
	case Maps::kTransitionLoadEvents:
		return engine._playEventBlocks.loadPlayEventBlock(state.resident[Data::kCurrentMapId], state.resident[Data::kOutdoors] != 0);
	case Maps::kTransitionLoadMapData:
		return state.loadMapLayers(engine._mapData);
	case Maps::kTransitionClearScreen:
		clearScreenRegion(argument);
		return true;
	case Maps::kTransitionDrawFrame:
		engine.panelsView().drawPlayScreenFrame();
		return true;
	case Maps::kTransitionDrawStatus:
		state.facing = state.resident[Data::kPlayFacing];
		drawStatusBar();
		return true;
	case Maps::kTransitionDrawParty:
		engine.panelsView().drawPlayPartyList();
		return true;
	case Maps::kTransitionUpdateLookahead: {
		Maps::MapBoundaryResult boundary;
		return Maps::refreshResidentBoundary(state.resident.data(),
			state.resident.size(), boundary) == Maps::kMapRefreshed;
	}
	case Maps::kTransitionDrawView:
		view.redrawView();
		return true;
	case Maps::kTransitionOptions:
	case Maps::kTransitionProtection:
		engine.panelsView().redrawSidePanel();
		return true;
	case Maps::kTransitionSavePage:
		engine.getScreen()->copyPage(1, 0);
		return true;
	case Maps::kTransitionRestorePage:
		engine.getScreen()->copyPage(0, 1);
		return true;
	case Maps::kTransitionCopyPage:
		engine.getScreen()->copyPage(1, 0);
		g_engine->updateScreen();
		return true;
	default:
		engine.playView()._playServices->missing = "outdoor map transition service";
		return false;
	}
}

ScriptServices::ScriptServices(MM2Engine &owner) : engine(owner),
	textColor(owner.renderMode() == Common::kRenderCGA ? 3 : 15) {}

void ScriptServices::drawPartyList() {
	engine.panelsView().drawPlayPartyList();
}

void ScriptServices::drawPlayView() {
	engine.mapView().redrawView();
}

void ScriptServices::drawStatusBar() {
	engine.panelsView().redrawStatus();
}

void ScriptServices::drawStatusSeparator() {
	engine.getScreen()->drawTextHorizontalBorder(0, 0x27, 0x12, textColor);
}

bool ScriptServices::redrawScriptRegions(byte *resident, uint size) {
	return redrawRegions(resident, size);
}

void ScriptServices::setDisplayPageZero() {
	engine.getScreen()->selectPage(0);
}

void ScriptServices::setTextColor(byte color) {
	textColor = color;
}

ScriptServices::WindowInput::WindowInput(ScriptServices &service, uint16 &outputFlags, Gfx::TextWindowState &state, byte fg, byte bg) :
	owner(service), flags(outputFlags), window(state), foreground(fg), background(bg) {}

bool ScriptServices::WindowInput::drawCharacter(byte column, byte row, byte character) {
	owner.engine.getScreen()->drawText(window.left + column, window.top + row,
		Gfx::glyphString(character), foreground, background, false);
	if (owner.engine.getScreen()->visibleSelected())
		g_engine->updateScreen();
	return true;
}

bool ScriptServices::WindowInput::readFrame(uint16 index, byte &frame) {
	frame = owner.engine._playState.resident[(uint16)(Data::kPromptFrames + index)];
	return true;
}

bool ScriptServices::WindowInput::scrollWindow() {
	return owner.engine.getScreen()->scrollPlayTextWindow(window.left, window.top, window.right, window.bottom, background);
}

bool ScriptServices::WindowInput::writeCharacter(byte character) {
	window.advance = flags != 0;
	return window.writeCharacter(character, *this);
}

bool ScriptServices::WindowInput::mixEscapeTime() {
	return owner.mixDosClock();
}

bool ScriptServices::drawScriptTerrainImage(byte image, byte frame) {
	return engine.mapView().drawTerrainImage(image, frame);
}

Maps::EventBlockServices &ScriptServices::eventBlocks() {
	return engine._playEventBlocks;
}

bool ScriptServices::redrawCaveArrival() {
	auto &state = engine.playResidentState();
	return redrawRegions(state.data(), state.size());
}

void ScriptServices::refreshBoundary() {
	engine.playView().refreshPlayBoundary();
}

bool ScriptServices::resumeControlDeath() {
	return engine.playView().resumeControlDeath();
}

bool ScriptServices::syncControlRoster() {
	return engine.playView().syncControlRoster();
}

bool ScriptServices::startPlayEncounter() {
	return engine._views->_encounter.beginDialog();
}

void ScriptServices::clearTrainingRegion(uint16 region) {
	clearScreenRegion((byte)region);
}

void ScriptServices::setTrainingCursor(byte x, byte y) {
	trainingColumn = x;
	trainingRow = y;
}

void ScriptServices::writeTrainingGold(uint32 value) {
	writeTrainingDecimal(value);
}

void ScriptServices::writeTrainingNumber(uint16 value) {
	writeTrainingDecimal(value);
}

void ScriptServices::setTrainingHighlight(bool enabled) {
	trainingHighlight = enabled;
}

void ScriptServices::drawTrainingJunctions() {
	drawServiceJunctions();
}

void ScriptServices::drawTrainingSeparator() {
	drawPlayStatusSeparator();
}

void ScriptServices::redrawTrapStatus() {
	drawStatusBar();
}

bool ScriptServices::advanceRestTime(int16 ticks) {
	return engine.playView().advanceRest(ticks);
}

bool ScriptServices::drawTrapFrame(uint16 frame, uint16 x, uint16 y) {
	return engine.playView().monsterAnimation().drawAnimationFrame(frame, x, y);
}

void ScriptServices::redrawRestParty() {
	drawPartyList();
}

bool ScriptServices::startRestEncounter() {
	return engine._views->_encounter.beginDialog();
}

} // namespace MM2
} // namespace MM
