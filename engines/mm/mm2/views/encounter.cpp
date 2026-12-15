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

#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/messages.h"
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
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Encounter::startDialog() {
	MM2Engine &engine = *g_engine;
	_previousMode = MetaEngine::getKeybindingMode();
	MetaEngine::setKeybindingMode(KBMODE_ENCOUNTER);
	engine.getScreen()->selectPage(0);
	_phase = kOpening;
	present();
	return playSound(2, [this]() { return prepareEncounter(); });
}

bool Encounter::prepareEncounter() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	byte &encounterDisplayMode = _displayMode;
	ScriptServices &scriptServices = *engine.play()._scriptServices;
	if (!Game::saveEncounterParty(residentState.data(), residentState.size())) return false;
	engine.applyResidentTable("combat_tables");
	if (!Game::setupEncounterState(residentState.data(), residentState.size(), encounterDisplayMode) ||
			!Resources::loadMonsterRecords(encounterMonsters) ||
			!Game::prepareCombatEncounter(residentState.data(), residentState.size(),
				encounterMonsters.data(), encounterMonsters.size(), encounterDisplayMode))
		return false;
	if (!Game::prepareEncounterReaction(residentState.data(), residentState.size())) return false;
	_monster = residentState[Data::kEncounterMonsterIds];
	if (!Data::decodeEncounterMonster(encounterMonsters.data() + _monster * 26, 26,
			residentState.data(), residentState.size()))
		return false;
	const byte picture = residentState[Data::kMonsterPictureId];
	if (picture != residentState[Data::kDisplayedMonsterPicture]) {
		scriptServices.resetViewport();
		if (!engine.play().monsterAnimation().prepare(picture, scriptServices))
			return false;
	}
	const byte count = residentState[Data::kEncounterMonsterCount];
	const byte visible = MIN<byte>(count, 10);
	auto prepareName = [&](uint index, bool plural) {
		const uint id = residentState[Data::kEncounterMonsterIds + index];
		if (!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
				residentState.data(), residentState.size()))
			return false;
		const byte *name = residentState.data() + Data::kDecodedMonsterWorkBuffer;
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
		_names[index] = text;
		return true;
	};
	for (uint i = 0; i < visible; ++i)
		if (!prepareName(i, false)) return false;
	if (count > 10 && !prepareName(10, count != 11)) return false;
	_phase = kRoster;
	present();
	residentState[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	g_engine->updateScreen();
	if (!Game::calculateCombatSurprise(residentState.data(), residentState.size()))
		return false;
	if (residentState[Data::kEncounterMode]) {
		_phase = kSurprise;
		present();
		waitMonster();
		return tick();
	}
	return afterSurprise() && tick();
}

void Encounter::drawRoster() {
	MM2Engine &engine = *g_engine;
	const auto &residentState = engine.playResidentState();
	const byte count = residentState[Data::kEncounterMonsterCount];
	const uint bottom = 2 + MIN<uint>(count, 10) + (count > 10 ? 3 : 0);
	const byte border = residentState[Data::kMenuTextColor];
	const byte color = residentState[Data::kNormalTextColor];
	engine.getScreen()->clearMenu2Cells(0x16, 1, 0x26, bottom);
	engine.getScreen()->drawText(0x16, 1, Gfx::glyphString(Gfx::kBorderTopLeft), border, false);
	engine.getScreen()->drawText(0x26, 1, Gfx::glyphString(Gfx::kBorderTopRight), border, false);
	engine.getScreen()->drawText(0x16, bottom, Gfx::glyphString(Gfx::kBorderBottomLeft), border, false);
	engine.getScreen()->drawText(0x26, bottom, Gfx::glyphString(Gfx::kBorderBottomRight), border, false);
	for (uint column = 0x17; column < 0x26; ++column) {
		engine.getScreen()->drawText(column, 1, Gfx::glyphString(Gfx::kBorderTop), border, false);
		engine.getScreen()->drawText(column, bottom, Gfx::glyphString(Gfx::kBorderBottom), border, false);
	}
	for (uint row = 2; row < bottom; ++row) {
		engine.getScreen()->drawText(0x16, row, Gfx::glyphString(Gfx::kBorderLeft), border, false);
		engine.getScreen()->drawText(0x26, row, Gfx::glyphString(Gfx::kBorderRight), border, false);
	}
	for (uint i = 0; i < MIN<uint>(count, 10); ++i)
		engine.getScreen()->drawText(0x17, i + 2, _names[i], color, false);
	if (count > 10) {
		engine.getScreen()->drawText(0x1a, 13, Common::String::format("+%u more", count - 10), color, false);
		engine.getScreen()->drawText(0x17, 14, _names[10], color, false);
	}
}

void Encounter::draw() {
	ScriptServices &service = scripts();
	const byte mode = g_engine->playResidentState()[Data::kEncounterMode];
	switch (_phase) {
	case kOpening:
		service.drawCenteredMessage("Encounter!");
		break;
	case kRoster:
		drawRoster();
		break;
	case kSurprise:
		if (mode == Data::kPartySurprises)
			service.drawCenteredMessage("You surprised the monsters!");
		else if (mode == Data::kMonstersSurprise)
			service.drawCenteredMessage("The monsters surprised you!");
		break;
	case kOptions:
		service.drawCenteredMessage("Options: A-Attack B-Bribe H-Hide R-Run");
		break;
	case kBribe:
		g_engine->getScreen()->drawText(11, 23, Data::kEscapePrompt, service.textColor, false);
		service.drawCenteredMessage("Bribe with:  1-Food  2-Gold  3-Gems");
		break;
	case kAmount:
		drawNumberPrompt("How much? ");
		break;
	case kSuccess:
		service.drawCenteredMessage("Success!");
		break;
	case kBattle:
		break;
	}
}

bool Encounter::afterSurprise() {
	Common::Array<byte> &state = g_engine->playResidentState();
	if (!Data::decodeEncounterMonster(g_engine->_playState.encounterMonsters.data() + _monster * 26, 26,
			state.data(), state.size()))
		return false;
	if (state[Data::kEncounterMode] == Data::kMonstersSurprise)
		return startBattle();
	_threshold = state[Data::kMonsterReactionThreshold];
	return showOptions();
}

bool Encounter::showOptions() {
	_phase = kOptions;
	present();
	return waitMonster();
}

bool Encounter::handleInput(uint16 key) {
	Common::Array<byte> &state = g_engine->playResidentState();
	ScriptServices &service = scripts();
	switch (_phase) {
	case kOpening:
	case kRoster:
		return false;
	case kSurprise:
		return key ? afterSurprise() : waitMonster();
	case kOptions:
		if (state[uint16(Data::kCharacterClassification + key)] & 2) key -= 0x20;
		if (!Game::rollEncounterReaction(state.data(), _roll)) return false;
		if (key != 'B')
			return chooseAction(key == 'S' ? 'X' : key);
		_phase = kBribe;
		present();
		return waitMonster();
	case kBribe:
		if (key == 0x1b) {
			service.drawPlayStatusSeparator();
			return showOptions();
		}
		if (key < '1' || key > '3') return waitMonster();
		_choice = key;
		_phase = kAmount;
		present();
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
	if (!Game::resolveEncounterAction(state.data(), state.size(), key, _roll)) return false;
	if (key == 'A')
		return startBattle();
	if (key != 'S')
		return showOptions();
	_phase = kSuccess;
	present();
	return waitKeyboard(25);
}

bool Encounter::startBattle() {
	_phase = kBattle;
	waitChild();
	return g_engine->_views->_combat.beginDialog();
}

bool Encounter::finish() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	byte &encounterDisplayMode = _displayMode;
	RuntimeServices &services = *engine.play()._playServices;
	ScriptServices &scriptServices = *engine.play()._scriptServices;
	residentState[Data::kPanelMode] = encounterDisplayMode;
	encounterMonsters.clear();
	scriptServices.resetViewport();
	residentState[Data::kDisplayedMonsterPicture] = 0xff;
	if (!Game::restoreCombatPartyState(residentState.data(), residentState.size())) return false;
	scriptServices.reloadMapResources();
	services.refreshMapBoundary();
	engine.getScreen()->selectPage(1);
	engine.getScreen()->clearMenu2Cells(0, 0, 39, 24);
	engine.panels().drawPlayScreenFrame();
	engine.panels().drawPlayPartyList();
	engine.panels().drawPlayStatusBar();
	engine.mapView().redrawView();
	if (residentState[Data::kPanelMode] == Data::kProtectionPanel) engine.mapView().drawOutdoorPanel();
	else engine.panels().drawPlayIndoorSidePanel();
	engine.getScreen()->copyPage(1, 0);
	engine.getScreen()->selectPage(0);
	g_engine->updateScreen();
	Common::fill(residentState.begin() + Data::kBlessCounter, residentState.begin() + Data::kBeaconMapId, 0);
	MetaEngine::setKeybindingMode(_previousMode);
	return endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
