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

#include "mm/mm2/gfx/text.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "common/util.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/gfx/images.h"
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
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/text_entry.h"
#include "mm/mm2/views/dialogs.h"

namespace MM {
namespace MM2 {

bool ScriptServices::mixDosClock() {
	engine._residentSeed = READ_LE_UINT16(&engine._playState.resident[0x4a14]);
	engine.mixResidentSeedWithClock();
	WRITE_LE_UINT16(&engine._playState.resident[0x4a14], engine._residentSeed);
	return true;
}

void ScriptServices::resetViewport() {
	freeMonsterFrames();
	WRITE_LE_UINT16(&engine._playState.resident[0x386], 0);
	WRITE_LE_UINT16(&engine._playState.resident[0x388], 0);
}

void ScriptServices::reloadMapResources() {
	if (engine._playState.resident[0x398] && !reloadResources())
		error("MM2: Reloading released play resources is not implemented");
	engine._playState.resident[0x398] = 0;
}

void ScriptServices::copyPlayView() {
	engine.copyDisplayPageRect(1, 0, 8, 8, 0xd7, 0x7f);
	g_engine->updateScreen();
}

void ScriptServices::drawCenteredMessage(const char *message) {
	engine.panels().drawCenteredPlayMessage(message);
	textColor = engine._playState.resident[0x346];
	Gfx::Windows &w = engine.windows();
	centeredWindow = Gfx::TextWindowState{0, 0, 39, 24, byte(w.textCursorX()), byte(w.textCursorY()), true};
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawMessageAtRow(byte row, const char *message) {
	engine.clearMenu2Cells(1, row, 0x26, 0x16);
	engine.drawText(1, row, message, textColor, false);
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawServiceJunctions() {
	engine.panels().drawPlayBorderJunctions();
	textColor = engine._playState.resident[0x346];
}

void ScriptServices::clearScreenRegion(byte region) {
	static const byte left[] = {1, 1, 1, 1, 0, 1, 1, 15, 1};
	static const byte top[] = {19, 20, 17, 1, 0, 11, 1, 17, 1};
	static const byte right[] = {38, 38, 38, 38, 39, 38, 38, 38, 26};
	static const byte bottom[] = {22, 22, 22, 22, 24, 22, 9, 22, 15};
	if (region >= ARRAYSIZE(left))
		error("MM2: Script screen region %u is not implemented", region);
	engine.clearMenu2Cells(left[region], top[region], right[region], bottom[region]);
}

void ScriptServices::drawOverlayMessage(const char *message) {
	const int difference = 28 - int(Common::String(message).size());
	const byte column = byte(difference >= 0 ? difference / 2 : -((1 - difference) / 2));
	if (!engine.drawPlayWrappedText(message, 0, 0, 39, 24, column, 3, 0, textColor, 0xff))
		error("MM2: Could not draw overlay message in its text window");
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawMessageBox(const char *message, byte lineCount) {
	const byte half = lineCount >> 1;
	const byte row = half < 5 ? 4 - half : 0;
	const byte color = engine._renderMode == Common::kRenderCGA ? 3 : 15;
	if (!engine.drawPlayWrappedText(message, 4, 3, 0x18, 0x0d, 0, row, 2, color, 0xff))
		error("MM2: Could not draw message box text");
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawFramedMessage(const char *message) {
	const byte frameColor = engine._playState.resident[0x345];
	engine.drawText(7, 7, Gfx::glyphString(0x10), frameColor, false);
	for (uint column = 8; column <= 18; ++column)
		engine.drawText(column, 7, Gfx::glyphString(0x0e), frameColor, false);
	engine.drawText(19, 7, Gfx::glyphString(0x11), frameColor, false);
	for (uint row = 8; row <= 9; ++row) {
		engine.drawText(7, row, Gfx::glyphString(0x14), frameColor, false);
		engine.drawText(8, row, "           ", frameColor, false);
		engine.drawText(19, row, Gfx::glyphString(0x15), frameColor, false);
	}
	engine.drawText(7, 10, Gfx::glyphString(0x12), frameColor, false);
	for (uint column = 8; column <= 18; ++column)
		engine.drawText(column, 10, Gfx::glyphString(0x0f), frameColor, false);
	engine.drawText(19, 10, Gfx::glyphString(0x13), frameColor, false);
	const Common::String stem = Gfx::glyphString(0x15) + Gfx::glyphString(0x7e) + Gfx::glyphString(0x14);
	for (uint row = 11; row <= 13; ++row)
		engine.drawText(12, row, stem, frameColor, 0xff, false);
	const Common::String end = Gfx::glyphString(0x13) + Gfx::glyphString(0x7e) + Gfx::glyphString(0x12);
	engine.drawText(12, 14, end, frameColor, 0xff, false);
	textColor = engine._playState.resident[0x346];
	engine.clearMenu2Cells(8, 8, 18, 9);
	const byte color = engine._renderMode == Common::kRenderCGA ? 3 : 15;
	if (!engine.drawPlayWrappedText(message, 8, 8, 18, 9, 0, 0, 2, color, 0))
		error("MM2: Could not draw framed message text");
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawPressSpacePrompt() {
	engine.windows().setTextColor(textColor);
	engine.panels().drawPressSpacePrompt();
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawPlayStatusSeparator() {
	engine.panels().drawPlayStatusSeparator();
	textColor = engine._playState.resident[0x346];
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

bool ScriptServices::readCenteredNumber(uint16 &number) {
	uint16 flags = READ_LE_UINT16(&engine._playState.resident[0x4964]);
	uint16 frameIndex = READ_LE_UINT16(&engine._playState.resident[0x512]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	byte digits[5] = {};
	uint length = 0;
	for (;;) {
		uint16 key;
		const bool read = Views::readAnimatedKey(flags, frameIndex, key, input);
		WRITE_LE_UINT16(&engine._playState.resident[0x4964], flags);
		WRITE_LE_UINT16(&engine._playState.resident[0x512], frameIndex);
		if (!read) return false;
		const Views::TextInputAction action = Views::processNumericInput(key, digits, 4, length, number);
		if (action == Views::kTextAppend) {
			if (!input.writeCharacter(byte(key))) return false;
		} else if (action == Views::kTextErase) {
			if (!centeredWindow.eraseCharacters(1, input)) return false;
		} else if (action == Views::kTextCancel || action == Views::kTextComplete) {
			return true;
		}
	}
}

bool ScriptServices::readPromptInput(Maps::PromptInputMode mode, uint16 &key) {
	if (mode == Maps::kPromptAnimationStep)
		return animateMonsterInput(key);
	if (mode == Maps::kPromptIndoorAnimation)
		return animateInput(key);
	if (mode == Maps::kPromptOutdoorPoll) {
		key = engine.pollPlayKeyboard();
		if (!key)
			g_engine->sleepMillis(1);
		return !engine.shouldQuit();
	}
	return false;
}

bool ScriptServices::waitScriptTimerTicks(uint16 ticks) {
	const uint32 deadline = g_system->getMillis() + timerTicksToMillis(ticks);
	while (!engine.shouldQuit() && g_system->getMillis() < deadline)
		g_engine->sleepMillis(1);
	return !engine.shouldQuit();
}

bool ScriptServices::writeScriptTextSpace() {
	uint16 flags = READ_LE_UINT16(&engine._playState.resident[0x4964]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	return input.writeCharacter(' ');
}

bool ScriptServices::readScriptTextLine(byte *buffer, uint maxLength, uint &length) {
	if (!buffer) return false;
	uint16 flags = READ_LE_UINT16(&engine._playState.resident[0x4964]);
	uint16 frameIndex = READ_LE_UINT16(&engine._playState.resident[0x512]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	length = 0;
	for (;;) {
		uint16 key;
		const bool read = Views::readAnimatedKey(flags, frameIndex, key, input);
		WRITE_LE_UINT16(&engine._playState.resident[0x4964], flags);
		WRITE_LE_UINT16(&engine._playState.resident[0x512], frameIndex);
		if (!read) return false;
		bool ended;
		if (!editScriptText(key, buffer, maxLength, length, ended))
			return false;
		if (ended)
			return true;
	}
}

bool ScriptServices::editScriptText(uint16 key, byte *buffer, uint maxLength, uint &length, bool &ended) {
	uint16 flags = READ_LE_UINT16(&engine._playState.resident[0x4964]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	const uint previousLength = length;
	const Views::TextInputAction action = Views::processTextInputKey(byte(key), buffer, maxLength, length);
	ended = action == Views::kTextComplete || action == Views::kTextCancel;
	if (action == Views::kTextAppend)
		return input.writeCharacter(byte(key));
	if (action == Views::kTextErase || action == Views::kTextCancel)
		return centeredWindow.eraseCharacters(action == Views::kTextErase ? 1 : previousLength, input);
	return true;
}

bool ScriptServices::runScriptOverlay(byte command) {
	if (engine._playState.resident.size() < 0x10000)
		return false;
	if (command == 1) {
		byte *state = engine._playState.resident.data();
		if (state[0x392] >= 5) return false;
		state[0x430] = 6; clearTrainingRegion(0);
		for (uint i = 0; i < 4; ++i) {
			const uint16 text = READ_LE_UINT16(state + 0x20ba + state[0x392] * 8 + i * 2);
			if (text) { setTrainingCursor(1, 19 + i); writeTrainingString(text); }
		}
		state[0x50ff] = 0xfd; state[0x42f] = 0; g_engine->updateScreen();
		uint16 key;
		do { if (!animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; }
		while (key != 'Y' && key != 'N');
		if (key == 'N') return Views::handleDirtyRegions(state, engine._playState.resident.size(), *this);
		state[0x42f] = 1;
		const int16 count = int16(READ_LE_UINT16(state + 0x426));
		if (count > 8) return false;
		for (int i = 0; i < count; ++i) {
			const uint16 roster = READ_LE_UINT16(state + 0x416 + i * 2);
			if (roster >= 48) return false;
			state[0x7e2b + roster * 0x82] = state[0x392] + 1;
		}
		state[0x3d4] = state[0x392];
		return selectInnParty(false);
	}
	if (command == 7) return engine._views->_detox.visit(*this);
	if (command == 3) return engine._views->_tavern.visit(*this);
	if (command == 4 || command == 5) return engine._views->_temple.visit(*this, command == 5);
	if (command == 6) return engine._views->_blacksmith.visit(*this);
	if (command == 8) return engine._views->_arena.visit(*this);
	if (command == 0xfd) {
		if (!engine._views->_controlRoom.enter(*this)) return false;
		byte *state = engine._playState.resident.data();
		if (state[0x395] == 2) {
			state[0x392] = state[0x3d4];
			return selectInnParty(2);
		}
		if (state[0x395] == 3) return resumeControlDeath();
		state[0x395] = 1;
		return true;
	}
	if (command == 0xe2) return engine._views->_caves.visitJoke(*this);
	if (command == 0xc9 || command == 0xca) return engine._views->_caves.visitQuest(*this, command - 0xc9);
	if (command == 0x64) return engine._views->_caves.visitCircus(*this);
	if (command == 0xcf) return engine._views->_caves.visitWayback(*this);
	if (command == 0x7e) return engine._views->_caves.visitTeleport(*this);
	if (command == 0x80) return engine._views->_caves.visitSlide(*this);
	if (command >= 0x81 && command <= 0x83) return engine._views->_caves.visitItem(*this, command - 0x81);
	if (command == 0x7f) {
		byte *state = engine._playState.resident.data();
		for (uint i = 0; i < 11; ++i) state[0x9680 + i] = 0;
		state[0x508] = 0;
		ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
		uint16 roll;
		if (!rng.range(1, 16, roll)) return false;
		WRITE_LE_UINT16(state + 0x4a14, rng.seed());
		const int16 count = int16(READ_LE_UINT16(state + 0x426));
		if (count > 8) return false;
		for (int i = 0; i < count; ++i) state[0x9680 + i] = byte(roll - 1 + state[0x394] * 16);
		return beginEncounter();
	}
	if (command >= 0xcb && command <= 0xce) return engine._views->_caves.visitTrade(*this, command);
	if (command != 2) return false;
	const byte *resident = engine._playState.resident.data();
	const byte town = resident[0x392];
	if (!READ_LE_UINT16(resident + 0x2e3c + town * 8) ||
			!READ_LE_UINT16(resident + 0x2f0e + town * 2) || !READ_LE_UINT16(resident + 0x4a0))
		return false;
	return engine._views->_training.visit(engine._playState.resident.data(),
		engine._playState.resident.size(), *this);
}

bool ScriptServices::readKeyRange(byte first, byte last, uint16 &key) {
	do {
		if (engine.shouldQuit()) return false;
		key = byte(engine.pollPlayKeyboard());
		if (!key) g_engine->sleepMillis(1);
	} while (key != 0x1b && (key < first || key > last));
	return true;
}

bool ScriptServices::readAnimatedKeyRange(byte column, byte row, byte first, byte last, uint16 &key) {
	Gfx::TextWindowState window{0, 0, 39, 24, column, row, true};
	uint16 flags = READ_LE_UINT16(&engine._playState.resident[0x4964]);
	uint16 frameIndex = READ_LE_UINT16(&engine._playState.resident[0x512]);
	WindowInput input(*this, flags, window, textColor, 0);
	do {
		const bool read = Views::readAnimatedKey(flags, frameIndex, key, input);
		WRITE_LE_UINT16(&engine._playState.resident[0x4964], flags);
		WRITE_LE_UINT16(&engine._playState.resident[0x512], frameIndex);
		if (!read) return false;
		key &= 0xff;
	} while (key != 0x1b && (key < first || key > last));
	return true;
}

void ScriptServices::writeTrainingString(uint16 offset) {
	const byte *resident = engine._playState.resident.data();
	uint end = offset;
	while (end < engine._playState.resident.size() && resident[end]) ++end;
	if (end == engine._playState.resident.size())
		error("MM2: Unterminated training text at %04x", offset);
	Gfx::TextWindowState window;
	const byte color = engine._playState.resident[0x346];
	if (!engine.drawPlayWrappedText(reinterpret_cast<const char *>(resident + offset), 0, 0, 39, 24,
			trainingColumn, trainingRow, 0, trainingHighlight ? 0 : color, trainingHighlight ? color : 0, &window))
		error("MM2: Could not draw training text");
	trainingColumn = window.column;
	trainingRow = window.row;
}

void ScriptServices::writeTrainingCharacter(byte value) {
	const byte color = engine._playState.resident[0x346];
	engine.drawText(trainingColumn, trainingRow, Gfx::glyphString(value), trainingHighlight ? 0 : color,
		trainingHighlight ? color : 0, false);
	++trainingColumn;
}

void ScriptServices::writeTrainingDecimal(uint32 value) {
	const Common::String text = Gfx::formatNativeDecimal(value);
	const byte color = engine._playState.resident[0x346];
	Gfx::TextWindowState window;
	if (!engine.drawPlayWrappedText(text.c_str(), 0, 0, 39, 24, trainingColumn, trainingRow, 0,
			trainingHighlight ? 0 : color, trainingHighlight ? color : 0, &window))
		error("MM2: Could not draw training number");
	trainingColumn = window.column; trainingRow = window.row;
}

void ScriptServices::clearTrainingCells(byte left, byte top, byte right, byte bottom) {
	engine.clearMenu2Cells(left, top, right, bottom);
}

bool ScriptServices::readTrainingKey(uint16 &key) {
	if (!animateMonsterInput(key)) return false;
	const uint16 classOffset = uint16(0x482b + key);
	if (engine._playState.resident[classOffset] & 2) key -= 0x20;
	return true;
}

bool ScriptServices::trainingStartupPrompt() {
	engine._playState.resident[0x50ff] = 0xfd;
	engine._playState.resident[0x42f] = 0;
	uint16 key;
	do { if (!readTrainingKey(key)) return false; } while (key != 'Y' && key != 'N');
	if (key == 'Y') ++engine._playState.resident[0x42f];
	return true;
}

void ScriptServices::drawTrainingEscape() {
	Gfx::Windows &w = engine.windows();
	w.setTextColor(engine._playState.resident[0x346]);
	w.setTextHighlight(trainingHighlight);
	engine.panels().drawEscToGoBackPrompt();
	w.setTextHighlight(0);
	trainingColumn = byte(w.textCursorX());
	trainingRow = byte(w.textCursorY());
}

bool ScriptServices::readEligibleMember(uint16 &selected) {
	byte *resident = engine._playState.resident.data();
	const uint16 prompt = READ_LE_UINT16(resident + 0x29a8);
	resident[uint16(prompt + 18)] = byte(resident[0x426] + '0');
	drawTrainingEscape();
	drawCenteredMessage(reinterpret_cast<const char *>(resident + prompt));
	for (;;) {
		uint16 key;
		if (!readAnimatedKeyRange(centeredWindow.column, centeredWindow.row, '1', '8', key)) return false;
		if (key == 0x1b) { selected = key; break; }
		const uint16 index = key - '1';
		if (int16(index) >= int16(READ_LE_UINT16(resident + 0x426))) continue;
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + index * 2);
		if (slot >= 48) return false;
		if (!(resident[0x7e20 + slot * 0x82 + 0x26] & 0xf0)) { selected = index; break; }
	}
	drawPlayStatusSeparator();
	return true;
}

bool ScriptServices::gatherTrainingGold(uint16 selected) {
	byte *resident = engine._playState.resident.data();
	if (int16(READ_LE_UINT16(resident + uint16(0x416 + selected * 2))) >= 24)
		return true;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	uint32 total = 0;
	for (int16 i = 0; i < count; ++i) {
		const int16 slot = int16(READ_LE_UINT16(resident + uint16(0x416 + i * 2)));
		if (slot < 24) {
			byte *gold = resident + uint16(0x7e20 + slot * 0x82 + 0x66);
			total += READ_LE_UINT32(gold);
			WRITE_LE_UINT32(gold, 0);
		}
	}
	const uint16 recipient = READ_LE_UINT16(resident + uint16(0x416 + selected * 2));
	WRITE_LE_UINT32(resident + uint16(0x7e20 + recipient * 0x82 + 0x66), total);
	return true;
}

void ScriptServices::drawTrapMessage(uint16 offset) {
	drawCenteredMessage(reinterpret_cast<const char *>(&engine._playState.resident[offset]));
}

bool ScriptServices::readRestKey(bool indoor, uint16 &key) {
	if (indoor) { if (!animateInput(key)) return false; }
	else { key = engine.pollPlayKeyboard(); if (engine.shouldQuit()) return false; }
	if (engine._playState.resident[uint16(0x482b + key)] & 2) key -= 0x20;
	return true;
}

bool ScriptServices::restMapTransition(byte map, byte x, byte y) {
	return Maps::transitionPlayMap(map, x, y, engine._playState.resident.data(),
		engine._playState.resident.size(), *this);
}

void ScriptServices::finishTrainingRegions() {
	if (!Views::handleDirtyRegions(engine._playState.resident.data(), engine._playState.resident.size(), *this))
		error("MM2: Could not redraw training hall changes");
}

void ScriptServices::playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) {
	if (!engine._sound->playEffectToneAndWait(frequency, ticks, enabled))
		error("MM2: Could not play a script sound effect");
}

bool ScriptServices::performMapTransition(Maps::MapTransitionAction action, uint16 argument, uint32 &result) {
	Views::MapView &view = engine.mapView();
	PlayState &state = engine._playState;
	switch (action) {
	case Maps::kTransitionPageZero: engine._activeDisplayPage = 0; return true;
	case Maps::kTransitionPageOne: engine._activeDisplayPage = 1; return true;
	case Maps::kTransitionLoadingMessage: drawCenteredMessage("Please wait..."); return true;
	case Maps::kTransitionFreeResources:
		view._automap.clear(); view._floor.clear(); view._walls.clear(); view._animation.clear();
		for (uint i = 0; i < 3; ++i) view._outdoorImages[i].clear();
		view._floorFrame = nullptr;
		view._spriteQueue.clear();
		state.resident[0x398] = 0;
		return true;
	case Maps::kTransitionLoadResources: return view.loadIndoorResources(argument);
	case Maps::kTransitionLoadAttributes:
		state.mapId = state.resident[0x392];
		state.mapAttributes = engine._mapData.attributesForMap(state.mapId);
		if (!state.mapAttributes)
			return false;
		Common::copy(state.mapAttributes, state.mapAttributes + 0x40, state.resident.begin() + 0x5986);
		return true;
	case Maps::kTransitionLoadOutdoorTerrain:
		if (!view.loadOutdoorTerrain()) return false;
		result = READ_LE_UINT32(&state.resident[0x37a]);
		return true;
	case Maps::kTransitionLoadEvents:
		return engine._playEventBlocks.loadPlayEventBlock(state.resident[0x392], state.resident[0x39d] != 0);
	case Maps::kTransitionLoadMapData: return state.loadMapLayers(engine._mapData);
	case Maps::kTransitionClearScreen: clearScreenRegion(argument); return true;
	case Maps::kTransitionDrawFrame: engine.panels().drawPlayScreenFrame(); return true;
	case Maps::kTransitionDrawStatus:
		state.facing = state.resident[0x3cf]; drawStatusBar(); return true;
	case Maps::kTransitionDrawParty: engine.panels().drawPlayPartyList(); return true;
	case Maps::kTransitionUpdateLookahead: {
		Maps::MapBoundaryResult boundary;
		return Maps::refreshResidentBoundary(state.resident.data(),
			state.resident.size(), boundary) == Maps::kMapRefreshed;
	}
	case Maps::kTransitionDrawView: view.redrawView(); return true;
	case Maps::kTransitionDrawIndoorPanel: engine.panels().drawPlayIndoorSidePanel(); return true;
	case Maps::kTransitionDrawOutdoorPanel: view.drawOutdoorPanel(); return true;
	case Maps::kTransitionCopyPage:
		engine.copyDisplayPage(1, 0);
		g_engine->updateScreen(); return true;
	default: engine._playServices->missing = "outdoor map transition service"; return false;
	}
}

ScriptServices::ScriptServices(MM2Engine &owner) : engine(owner),
	textColor(owner._renderMode == Common::kRenderCGA ? 3 : 15) {}

void ScriptServices::selectDisplayPage(byte page) { engine._activeDisplayPage = page; }

void ScriptServices::copyPage(byte from, byte to) { engine.copyDisplayPage(from, to); }

uint16 ScriptServices::pollKey() { return engine.pollPlayKeyboard(); }

uint16 ScriptServices::waitKey(uint16 count) { return engine.waitPlayKeyboard(count); }

bool ScriptServices::redrawScriptRegions(byte *resident, uint size) {
	return Views::handleDirtyRegions(resident, size, *this);
}

void ScriptServices::setTextColor(byte color) { textColor = color; }

void ScriptServices::drawStatusSeparator() { engine.drawTextHorizontalBorder(0, 0x27, 0x12, textColor); }

void ScriptServices::drawStatusBar() { engine.panels().drawPlayStatusBar(); }

void ScriptServices::drawPartyList() { engine.panels().drawPlayPartyList(); }

void ScriptServices::drawPlayView() { engine._activeDisplayPage = 1; renderView(); }

void ScriptServices::setDisplayPageZero() { engine._activeDisplayPage = 0; }

ScriptServices::WindowInput::WindowInput(ScriptServices &service, uint16 &outputFlags, Gfx::TextWindowState &state, byte fg, byte bg) :
	owner(service), flags(outputFlags), window(state), foreground(fg), background(bg) {}

bool ScriptServices::WindowInput::pollKey(uint16 &key) {
	key = owner.engine.pollPlayKeyboard();
	return !owner.engine.shouldQuit();
}

bool ScriptServices::WindowInput::readFrame(uint16 index, byte &frame) {
	frame = owner.engine._playState.resident[uint16(0x50a + index)];
	return true;
}

bool ScriptServices::WindowInput::writeCharacter(byte character) {
	window.advance = flags != 0;
	return window.writeCharacter(character, *this);
}

bool ScriptServices::WindowInput::drawCharacter(byte column, byte row, byte character) {
	owner.engine.drawText(window.left + column, window.top + row,
		Gfx::glyphString(character), foreground, background, false);
	if (!owner.engine._activeDisplayPage) g_engine->updateScreen();
	return true;
}

bool ScriptServices::WindowInput::scrollWindow() {
	return owner.engine.scrollPlayTextWindow(window.left, window.top, window.right, window.bottom, background);
}

bool ScriptServices::WindowInput::waitTicks(uint16 ticks) { return owner.waitScriptTimerTicks(ticks); }

bool ScriptServices::WindowInput::mixEscapeTime() { return owner.mixDosClock(); }

bool ScriptServices::pollScriptKeyboard(uint16 &key) { key = engine.pollPlayKeyboard(); return !engine.shouldQuit(); }

bool ScriptServices::drawScriptTerrainImage(byte image, byte frame) { return drawTerrainImage(image, frame); }

Maps::EventBlockServices &ScriptServices::eventBlocks() { return engine._playEventBlocks; }

bool ScriptServices::startPlayEncounter() { return beginEncounter(); }

void ScriptServices::clearTrainingRegion(uint16 region) { clearScreenRegion(byte(region)); }

void ScriptServices::setTrainingCursor(byte x, byte y) { trainingColumn = x; trainingRow = y; }

void ScriptServices::writeTrainingNumber(uint16 value) { writeTrainingDecimal(value); }

void ScriptServices::writeTrainingGold(uint32 value) { writeTrainingDecimal(value); }

bool ScriptServices::advanceTrainingAnimation() { uint16 key; return animateMonsterInput(key); }

void ScriptServices::setTrainingHighlight(bool enabled) { trainingHighlight = enabled; }

void ScriptServices::drawTrainingJunctions() { drawServiceJunctions(); }

bool ScriptServices::selectTrapMember(uint16 &member) { return readEligibleMember(member); }

void ScriptServices::redrawTrapStatus() { drawStatusBar(); }

void ScriptServices::drawTrainingSeparator() { drawPlayStatusSeparator(); }

void ScriptServices::playRewardSound(uint16 effect) { engine.playGameSound(effect); }

bool ScriptServices::waitTrapKey(uint16 count) { engine.waitPlayKeyboard(count); return !engine.shouldQuit(); }

bool ScriptServices::waitTrapTicks(uint16 ticks) { return waitScriptTimerTicks(ticks); }

bool ScriptServices::drawTrapFrame(uint16 frame, uint16 x, uint16 y) { return trapFrame(frame, x, y); }

void ScriptServices::drawRestMessage(uint16 offset) { drawTrapMessage(offset); }

bool ScriptServices::startRestEncounter() { return beginEncounter(); }

bool ScriptServices::advanceRestTime(int16 ticks) { return restAdvance(ticks); }

void ScriptServices::redrawRestParty() { drawPartyList(); }

bool ScriptServices::isKeyPending() { return engine.isPlayKeyPending(); }

byte ScriptServices::getDisplayMode() { return engine._playState.resident[0x3ce]; }

void ScriptServices::consumeKey() { engine.pollPlayKeyboard(); }

bool ScriptServices::showRandomTrap(byte *resident, uint residentSize, uint16 &variant) {
	if (!resident || residentSize < 0x10000) return false;
	drawTrapMessage(0x2950); clearTrainingRegion(0);
	uint16 roll;
	if (!residentRandomRange(resident, 1, 100, roll)) return false;
	variant = byte(roll) & 3;
	const uint16 pair = uint16(0x28f2 + variant * 4 + Game::getMapRewardIndex(resident) * 16);
	setTrainingCursor(1, 19); writeTrainingString(READ_LE_UINT16(resident + pair));
	setTrainingCursor(1, 20); writeTrainingString(READ_LE_UINT16(resident + uint16(pair + 2)));
	playRewardSound(0); playRewardSound(1); playRewardSound(0);
	return true;
}

} // namespace MM2
} // namespace MM
