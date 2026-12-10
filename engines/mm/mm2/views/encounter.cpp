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
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/game/combat_rules.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/combat.h"
#include "mm/mm2/views/encounter.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/dialogs.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Encounter::run() {
	beginDialog();
	MM2Engine &engine = *g_engine;
	_previousMode = MetaEngine::getKeybindingMode();
	MetaEngine::setKeybindingMode(KBMODE_ENCOUNTER);
	engine.getScreen()->selectPage(0);
	scripts().drawCenteredMessage("Encounter!");
	return playSound(2, [this]() { return prepareEncounter(); });
}

bool Encounter::prepareEncounter() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	byte &encounterDisplayMode = _displayMode;
	ScriptServices &scriptServices = *engine.play()._scriptServices;
	Common::copy(residentState.begin() + 0x416, residentState.begin() + 0x426,
		residentState.begin() + 0x5976);
	WRITE_LE_UINT16(&residentState[0x5974], READ_LE_UINT16(&residentState[0x426]));
	if (!Game::clearPendingTreasure(residentState.data(), residentState.size()))
		return false;
	engine.applyResidentTable("combat_tables");
	if (!Game::setupEncounterState(residentState.data(), residentState.size(), encounterDisplayMode) ||
			!Resources::loadMonsterRecords(encounterMonsters) ||
			!Game::prepareCombatEncounter(residentState.data(), residentState.size(),
				encounterMonsters.data(), encounterMonsters.size(), encounterDisplayMode))
		return false;
	byte thievery;
	if (!Game::getAveragePartyThievery(residentState.data(), residentState.size(), thievery))
		return false;
	residentState[0x549e] = thievery;
	_monster = residentState[0x9680];
	if (!Data::decodeEncounterMonster(encounterMonsters.data() + _monster * 26, 26,
			residentState.data(), residentState.size()))
		return false;
	const byte picture = residentState[0x9e2b];
	if (picture != residentState[0x9f84]) {
		scriptServices.resetViewport();
		if (!engine.play().monsterAnimation().prepare(picture, scriptServices))
			return false;
	}
	const byte count = residentState[0x508];
	const byte visible = MIN<byte>(count, 10);
	const uint bottom = 2 + visible + (count > 10 ? 3 : 0);
	const byte border = residentState[0x345];
	const byte color = residentState[0x346];
	engine.clearMenu2Cells(0x16, 1, 0x26, bottom);
	engine.drawText(0x16, 1, Gfx::glyphString(0x10), border, false);
	engine.drawText(0x26, 1, Gfx::glyphString(0x11), border, false);
	engine.drawText(0x16, bottom, Gfx::glyphString(0x12), border, false);
	engine.drawText(0x26, bottom, Gfx::glyphString(0x13), border, false);
	for (uint column = 0x17; column < 0x26; ++column) {
		engine.drawText(column, 1, Gfx::glyphString(0x0e), border, false);
		engine.drawText(column, bottom, Gfx::glyphString(0x0f), border, false);
	}
	for (uint row = 2; row < bottom; ++row) {
		engine.drawText(0x16, row, Gfx::glyphString(0x14), border, false);
		engine.drawText(0x26, row, Gfx::glyphString(0x15), border, false);
	}
	auto drawMonsterName = [&](uint index, uint row, bool plural) {
		const uint id = residentState[0x9680 + index];
		if (!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
				residentState.data(), residentState.size()))
			return false;
		const byte *name = residentState.data() + 0x9e0e;
		uint length = 0;
		while (length < 16 && name[length]) ++length;
		if (length == 16) --length;
		while (length > 1 && name[length - 1] == ' ') --length;
		Common::String text;
		for (uint i = 0; i < length; ++i) text += char(name[i]);
		if (plural) {
			if (!length) return false;
			const byte last = name[length - 1];
			if (last != 's' && last != 'S') text += 's';
		}
		engine.drawText(0x17, row, text, color, false);
		return true;
	};
	for (uint i = 0; i < visible; ++i)
		if (!drawMonsterName(i, i + 2, false)) return false;
	if (count > 10) {
		engine.drawText(0x1a, 13, Common::String::format("+%u more", count - 10), color, false);
		if (!drawMonsterName(10, 14, count != 11)) return false;
	}
	residentState[0x50ff] = 0xfd;
	g_engine->updateScreen();
	if (!Game::calculateCombatSurprise(residentState.data(), residentState.size()))
		return false;
	if (residentState[0x415]) {
		if (residentState[0x415] == 2)
			scriptServices.drawCenteredMessage("You surprised the monsters!");
		else if (residentState[0x415] == 3)
			scriptServices.drawCenteredMessage("The monsters surprised you!");
		_phase = kSurprise;
		waitMonster();
		return tick();
	}
	return afterSurprise() && tick();
}

bool Encounter::afterSurprise() {
	Common::Array<byte> &state = g_engine->playResidentState();
	if (!Data::decodeEncounterMonster(g_engine->_playState.encounterMonsters.data() + _monster * 26, 26,
			state.data(), state.size()))
		return false;
	if (state[0x415] == 3)
		return startBattle();
	_threshold = state[0x5997];
	return showOptions();
}

bool Encounter::showOptions() {
	scripts().drawCenteredMessage("Options: A-Attack B-Bribe H-Hide R-Run");
	_phase = kOptions;
	return waitMonster();
}

bool Encounter::handleInput(uint16 key) {
	Common::Array<byte> &state = g_engine->playResidentState();
	ScriptServices &service = scripts();
	switch (_phase) {
	case kSurprise:
		return key ? afterSurprise() : waitMonster();
	case kOptions:
		if (state[uint16(0x482b + key)] & 2) key -= 0x20;
		if (!residentRandomRange(state.data(), 1, 100, _roll)) return false;
		if (key != 'B')
			return chooseAction(key == 'S' ? 'X' : key);
		g_engine->drawText(11, 23, "('ESC' to go back)", service.textColor, false);
		service.drawCenteredMessage("Bribe with:  1-Food  2-Gold  3-Gems");
		_phase = kBribe;
		return waitMonster();
	case kBribe:
		if (key == 0x1b) {
			service.drawPlayStatusSeparator();
			return showOptions();
		}
		if (key < '1' || key > '3') return waitMonster();
		_choice = key;
		service.drawCenteredMessage("How much? ");
		_phase = kAmount;
		return waitNumber(service.centeredWindow, 4);
	case kAmount:
		service.drawPlayStatusSeparator();
		if (!Game::resolveBribe(state.data(), state.size(), key, _threshold, byte(_roll), _choice))
			return false;
		return key ? chooseAction(_choice) : showOptions();
	case kBattle:
	case kSuccess:
		return finish();
	}
	return false;
}

bool Encounter::chooseAction(uint16 key) {
	Common::Array<byte> &state = g_engine->playResidentState();
	if (key == 'H') {
		if (byte(_roll) < state[0x549e]) {
			state[0x509] = 1;
			key = 'S';
		} else {
			key = 'A';
		}
	}
	if (key == 'R') {
		if (state[0x415] != 2) {
			if (!residentRandomRange(state.data(), 1, 100, _roll)) return false;
			if (byte(_roll) >= state[0x5993]) key = 'A';
		}
		if (key == 'R') {
			if (!Game::applyPartyRetreat(state.data(), state.size())) return false;
			key = 'S';
		}
	}
	if (key == 'A')
		return startBattle();
	if (key != 'S')
		return showOptions();
	scripts().drawCenteredMessage("Success!");
	_phase = kSuccess;
	return waitKeyboard(25);
}

bool Encounter::startBattle() {
	_phase = kBattle;
	waitChild();
	return g_engine->_views->_combat.run();
}

bool Encounter::finish() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	byte &encounterDisplayMode = _displayMode;
	RuntimeServices &services = *engine.play()._playServices;
	ScriptServices &scriptServices = *engine.play()._scriptServices;
	residentState[0x3ce] = encounterDisplayMode;
	encounterMonsters.clear();
	scriptServices.resetViewport();
	residentState[0x9f84] = 0xff;
	if (!Game::restoreCombatPartyState(residentState.data(), residentState.size())) return false;
	scriptServices.reloadMapResources();
	services.refreshMapBoundary();
	engine.getScreen()->selectPage(1);
	engine.clearMenu2Cells(0, 0, 39, 24);
	engine.panels().drawPlayScreenFrame();
	engine.panels().drawPlayPartyList();
	engine.panels().drawPlayStatusBar();
	engine.mapView().redrawView();
	if (residentState[0x3ce] == 1) engine.mapView().drawOutdoorPanel();
	else engine.panels().drawPlayIndoorSidePanel();
	engine.getScreen()->copyPage(1, 0);
	engine.getScreen()->selectPage(0);
	g_engine->updateScreen();
	Common::fill(residentState.begin() + 0x3e3, residentState.begin() + 0x3e8, 0);
	MetaEngine::setKeybindingMode(_previousMode);
	return endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
