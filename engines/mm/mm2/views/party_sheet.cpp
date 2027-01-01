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
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/menu/character_sheet.h"
#include "mm/mm2/views/party_sheet.h"
#include "mm/mm2/views/play.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

static const char *const kEquipmentErrors[] = {
	"Full", "CURSED", "Wrong class", "Wrong alignment", "Not equippable", "Already have weapon",
	"Not with shield", "Already have missile weapon", "Already have shield", "Not with 2 handed weapon",
	"Already wearing armor", "Already wearing helm"
};

static const byte kChargeColumns[] = {10, 17, 24, 10, 17, 24};

uint32 PartySheet::keymaps() const {
	switch (_phase) {
	case kTradeAmount:
		return KBMODE_TEXT;
	case kMember:
		if (g_engine->playResidentState()[Data::kPanelMode] == Data::kCombatPanel)
			return KBMODE_PARTY | KBMODE_QUICK | KBMODE_BOOK;
		return KBMODE_PARTY | KBMODE_QUICK | KBMODE_INVENTORY | KBMODE_MAGIC | KBMODE_GATHER;
	case kQuick:
	case kTradeMember:
	case kSpellMember:
		return KBMODE_PARTY;
	default:
		return KBMODE_NONE;
	}
}
bool PartySheet::open(uint16 key) {
	_initialKey = key;
	return beginDialog();
}

bool PartySheet::leave() {
	MM2Engine &engine = *g_engine;
	RuntimeServices &services = *engine.playView()._playServices;
	ScriptServices &scriptServices = scripts();
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	if (!scriptServices.finishPartyTravel(state, residentState.size(), _savedMap, _savedX, _savedY, services))
		return false;
	engine.getScreen()->selectPage(1);
	if (state[Data::kPanelMode] != Data::kCombatPanel) {
		const uint16 timer = state[Data::kOutdoors] == 1 ? Data::kEagleEye : Data::kWizardEye;
		if (state[timer] || state[Data::kGuardDog] || state[Data::kLevitation] || state[Data::kWalkOnWater] || state[Data::kLightRemaining] || state[Data::kProtectionFromMagic] || state[Data::kProtectionFromElements]) {
			engine.panelsView().selectPanel(Data::kProtectionPanel, true);
		}
		if (state[Data::kViewRefreshMode] && state[Data::kCurrentCellFlags] >= 0x80)
			state[Data::kCheckTileEvent] = 1;
	}
	engine.getScreen()->copyPage(1, 0);
	g_engine->updateScreen();
	return endDialog();
}

bool PartySheet::message(const char *label, bool decorated) {
	_message = decorated ? Common::String("* ") + label + " *" : Common::String(label);
	_phase = kMessage;
	present();
	return waitKeyboard(50);
}

bool PartySheet::selectMember(uint16 key) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	if (key == 0x1b)
		return leave();

	if (key < '1' || key >= '1' + _count) {
		_phase = kQuick;
		if (key == 'Q')
			present();
		return waitKey();
	}
	_partyIndex = key - '1';
	_slot = Data::partyRosterSlot(state, _partyIndex);
	if (_slot >= 48)
		return false;
	state[Data::kPlayExitState] = 0;
	state[Data::kRefreshCharacterSheet] = 1;
	return showMember();
}

bool PartySheet::showMember() {
	auto &state = g_engine->playResidentState();
	_refreshDetail = state[Data::kRefreshCharacterSheet] != 0;
	state[Data::kRefreshCharacterSheet] = 0;
	_phase = kMember;
	present();
	return waitKey();
}

bool PartySheet::startDialog() {
	_cursed = false;
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	_count = READ_LE_UINT16(&residentState[Data::kPartyCount]);
	if (!_count || _count > 8)
		return false;
	engine.getScreen()->copyPage(0, 1);
	_savedMap = state[Data::kCurrentMapId];
	_savedX = state[Data::kPlayX];
	_savedY = state[Data::kPlayY];
	state[Data::kViewRefreshMode] = 0;
	engine.getScreen()->selectPage(0);
	return selectMember(_initialKey);
}

void PartySheet::draw() {
	MM2Engine &engine = *g_engine;
	const byte *state = engine.playResidentState().data();
	auto *screen = engine.getScreen();
	const byte color = state[Data::kNormalTextColor];
	switch (_phase) {
	case kQuick:
		engine.panelsView().drawQuickReference();
		break;
	case kMember: {
		if (_refreshDetail) {
			const byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
			engine.characterSheet().drawDetail('1' + _partyIndex, _slot, member);
		}
		Gfx::Windows &w = engine.getScreen()->windows();
		w.setTextColor(state[Data::kNormalTextColor]);
		if (state[Data::kPanelMode] == Data::kCombatPanel) {
			w.setTextCursor(10, 21);
			w.writeWrappedString("'V' View spell book");
		} else {
			w.setTextCursor(1, 20);
			w.writeWrappedString("'Q' Quick Ref  'C' Cast    'D' Drop   ");
			w.setTextCursor(1, 21);
			w.writeWrappedString("'E' Equip      'G' Gather  'R' Remove ");
			w.setTextCursor(1, 22);
			w.writeWrappedString("'S' Share      'T' Trade   'U' Use    ");
		}
		break;
	}
	case kBook:
		engine.characterSheet().drawSpellGrid(state + Data::kRoster + _slot * Data::kCharacterRecordSize);
		break;
	case kMessage:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText((40 - _message.size()) >> 1, 20, _message, color, false);
		break;
	case kItem:
		screen->clearMenu2Cells(1, 20, 38, 22);
		if (_command == 'U')
			screen->drawText(9, 20, "Use Which (A-F)/(1-6)?", color, false);
		else if (_command == 'D')
			screen->drawText(12, 20, "Drop Which (A-F)?", color, false);
		else
			screen->drawText(11, 20, _command == 'E' ? "Equip Which (A-F)?" : "Remove Which (1-6)?", color, false);
		break;
	case kPool:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText(8, 20, _command == 'S' ? " Share:  1) Gold  3) Food" : "Gather:  1) Gold", color, false);
		screen->drawText(17, 21, "2) Gems", color, false);
		break;
	case kTradeType:
		screen->drawText(8, 20, " Trade:  1) Gold  3) Food", color, false);
		screen->drawText(17, 21, "2) Gems  4) Item", color, false);
		break;
	case kTradeMember:
		screen->clearMenu2Cells(1, 20, 38, 21);
		screen->drawText(15, 20, Common::String::format("With (1-%u)?", _count), color, false);
		break;
	case kTradeItem:
		screen->drawText(15, 20, "Which (A-F)?", color, false);
		break;
	case kTradeAmount:
		screen->drawText(15, 20, "How Much? ", color, false);
		break;
	default:
		drawCast();
		return;
	}
	engine.updateScreen();
}

bool PartySheet::changeItem(uint16 key) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	const bool backpack = key >= 'A' && key <= 'F' && member[Data::kBackpackItems + key - 'A'];
	const bool worn = key >= '1' && key <= '6' && member[Data::kEquippedItemIds + key - '1'];
	if (key != 0x1b && !((_command != 'R' && backpack) || ((_command == 'R' || _command == 'U') && worn)))
		return waitKey();
	state[Data::kRefreshCharacterSheet] = 1;
	if (key == 0x1b)
		return showMember();
	if (_command == 'D')
		return Data::removeBackpackSlot(member, Data::kCharacterRecordSize, key - 'A') && showMember();
	if (_command == 'U')
		return useItem(key);
	const bool equip = _command == 'E';
	const uint source = key - (equip ? 'A' : '1');
	const Data::EquipResult result = Data::changeEquipment(state, residentState.size(), _count, _slot, source, equip);
	if (result == Data::kEquipChanged)
		return showMember();
	if (result == Data::kEquipInvalid)
		return false;
	if (result != Data::kEquipFull)
		_cursed = result == Data::kEquipCursed;
	return message(kEquipmentErrors[result - Data::kEquipFull], true);
}

bool PartySheet::chooseAction(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	if (key != 0x1b && (key < '1' || key > (state[Data::kPanelMode] == Data::kCombatPanel ? 'v' : 'z')))
		return waitKey();
	if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	if (key == 0x1b || key == 'Q' || (key >= '1' && key < '1' + _count))
		return selectMember(key);
	if (state[Data::kPanelMode] == Data::kCombatPanel && key == 'V') {
		engine.getScreen()->clearMenu2Cells(10, 21, 29, 21);
		engine.characterSheet().openSpellBook(member);
		_phase = kBook;
		return waitKey();
	}
	if (!Game::canActFromSheet(state, member, key == 'C'))
		return showMember();
	_command = key;
	switch (key) {
	case 'T':
		engine.getScreen()->clearMenu2Cells(1, 20, 38, 22);
		return showTrade();
	case 'E':
	case 'R':
	case 'U':
		if (!g_engine->resources().loadItemRecords(state, residentState.size()))
			return false;
		break;
	case 'D':
		break;
	case 'S':
	case 'G':
		_phase = kPool;
		present();
		return waitKey();
	case 'C':
		return beginCast(0xffff);
	default:
		return showMember();
	}
	_phase = kItem;
	present();
	return waitKey();
}

bool PartySheet::handleInput(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	switch (_phase) {
	case kQuick:
		return selectMember(key);
	case kMember:
		return chooseAction(key);
	case kBook:
		if (key != 0x1b)
			return waitKey();
		engine.characterSheet().closeSpellBook(true);
		return showMember();
	case kItem:
		return changeItem(key);
	case kPool:
		return pool(key);
	case kTradeType:
	case kTradeMember:
	case kTradeAmount:
	case kTradeItem:
		return trade(key);
	case kMessage:
		if (_cursed) {
			_cursed = false;
			engine.getScreen()->clearMenu2Cells(0x1c, 10, 0x26, 10);
			engine.getScreen()->windows().setTextColor(state[Data::kNormalTextColor]);
			engine.getScreen()->windows().setTextCursor(0x1c, 10);
			engine.panelsView().writeConditionName(member[Data::kCondition]);
		}
		return showMember();
	default:
		return castInput(key);
	}
}

bool PartySheet::pool(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	const bool sharing = _command == 'S';
	if (key == 0x1b)
		return showMember();
	if (key < '1' || key > (sharing ? '3' : '2') || (key == '1' && _slot >= 24))
		return waitKey();
	const Data::Supply supply = key == '1' ? Data::kGoldSupply : key == '2' ? Data::kGemSupply : Data::kFoodSupply;
	if (!Data::poolPartySupplies(state, _count, _slot, supply, sharing))
		return false;
	const byte row = key == '1' ? 6 : key == '2' ? 7 : 8;
	if (sharing)
		engine.getScreen()->clearMenu2Cells(29, row, 38, row);
	const uint32 value = key == '1' ? READ_LE_UINT32(member + Data::kGold) : key == '2' ? READ_LE_UINT16(member + Data::kGems) : member[Data::kFood];
	engine.getScreen()->drawText(29, row, Gfx::formatNativeDecimal(value), state[Data::kNormalTextColor], false);
	g_engine->updateScreen();
	return showMember();
}

bool PartySheet::showTrade() {
	_phase = kTradeType;
	present();
	return waitKey();
}

bool PartySheet::trade(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *target = state + Data::kRoster + _tradeSlot * Data::kCharacterRecordSize;
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	switch (_phase) {
	case kTradeType:
		if (key == 0x1b) {
			state[Data::kRefreshCharacterSheet] = 1;
			return showMember();
		}
		if (key < '1' || key > '4' || (key == '1' && _slot >= 24))
			return waitKey();
		_tradeType = key;
		_phase = kTradeMember;
		present();
		return waitKey();
	case kTradeMember:
		if (key != 0x1b && (key < '1' || key >= '1' + _count))
			return waitKey();
		engine.getScreen()->clearMenu2Cells(15, 20, 25, 20);
		if (key == 0x1b)
			return showTrade();
		_tradeSlot = Data::partyRosterSlot(state, key - '1');
		if (_tradeSlot >= 48)
			return false;
		if (_tradeType == '4') {
			_phase = kTradeItem;
			present();
			return waitKey();
		}
		_edit = Gfx::TextWindowState{0, 0, 39, 24, 25, 20, true};
		_phase = kTradeAmount;
		present();
		return waitNumber(_edit, _tradeType == '3' ? 2 : 4);
	case kTradeItem: {
		if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (key == 0x1b)
			return showTrade();
		if (key < 'A' || key > 'F' || !member[Data::kBackpackItems + key - 'A'])
			return waitKey();
		state[Data::kRefreshCharacterSheet] = 1;
		const Data::TradeOutcome result = Data::tradePackItem(member, target, key - 'A');
		if (result == Data::kTradeFull)
			return message("Full", true);
		if (result != Data::kTradeDone)
			return false;
		return showMember();
	}
	case kTradeAmount: {
		const uint16 amount = key;
		state[Data::kRefreshCharacterSheet] = 1;
		const Data::Supply supply = _tradeType == '1' ? Data::kGoldSupply : _tradeType == '2' ? Data::kGemSupply : Data::kFoodSupply;
		const Data::TradeOutcome result = Data::tradeSupplies(member, target, _tradeSlot, supply, amount);
		if (result == Data::kTradeTooMuch)
			return message("Too much!", false);
		if (result == Data::kTradeGift)
			return message("Hireling is happier!", false);
		return showMember();
	}
	default:
		return false;
	}
}

bool PartySheet::useItem(uint16 key) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	const bool backpack = key >= 'A';
	const uint itemSlot = key - (backpack ? 'A' : '1');
	byte spell = 0;
	switch (Data::activateItem(state, member, backpack, itemSlot, Data::kExplorationItem, spell)) {
	case Data::kNoItemPower:
		return message("No special power", true);
	case Data::kNoItemCharges:
		return message("No charges", true);
	case Data::kItemSpell:
		return beginCast(spell);
	case Data::kItemBoosted:
		return message(" Done ", true);
	default:
		return false;
	}
}

void PartySheet::drawCast() {
	const byte *state = g_engine->playResidentState().data();
	const byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	const byte color = state[Data::kNormalTextColor];
	auto *screen = g_engine->getScreen();
	switch (_phase) {
	case kLevel:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText(2, 21, "Cast Spell Level: ", color, false);
		break;
	case kSpell:
		screen->drawText(12, 22, "Number: ", color, false);
		break;
	case kSpellItem:
		screen->drawText(24, 21, "On which (A-F)?", color, false);
		break;
	case kSpellMember:
		screen->drawText(24, 21, Common::String::format("On whom (1-%u)?", _count), color, false);
		break;
	case kBeacon:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText(1, 21, "Beacon: 1) Set new 2) Teleport to last", color, false);
		break;
	case kTown:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText(10, 21, "Town (1-5)?", color, false);
		break;
	case kFlight:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText(4, 21, "Fly to (A-E)?", color, false);
		break;
	case kFlightRow:
		screen->drawText(17, 21, Common::String::format("%c", _letter), color, false);
		screen->drawText(11, 22, "(1-4)", color, false);
		break;
	case kDistance:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText(13, 21, "Squares: (1-9)?", color, false);
		break;
	case kCharges:
		screen->drawText(1, 20, "Charges:", color, false);
		for (uint i = 0; i < 6; ++i)
			screen->drawText(kChargeColumns[i], 20 + i / 3, Common::String::format("%c-%u", 'A' + i, member[Data::kBackpackCharges + i]), color, false);
		break;
	case kConfirm:
		screen->drawText(22, 21, "'Return' to cast", color, false);
		break;
	case kCastError:
		screen->windows().setTextColor(color);
		g_engine->panelsView().drawSpellCastError(_spellError);
		return;
	case kSpellResult:
		screen->clearMenu2Cells(1, 20, 38, 22);
		screen->drawText(_success ? 17 : 12, 21, _success ? "* Done *" : "* Spell Failed *", color, false);
		return;
	default:
		return;
	}
	g_engine->updateScreen();
}

bool PartySheet::applySpell() {
	MM2Engine &engine = *g_engine;
	RuntimeServices &services = *engine.playView()._playServices;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	const uint16 spellId = _spell;
	bool succeeded = false;
	if (_spellKind == Game::kPartyTravelSpell && (spellId == Game::kLloydsBeacon || spellId == Game::kFly || spellId == Game::kNaturesGate ||
		spellId == Game::kSurface || spellId == Game::kTownPortal)) {
		if (Game::allowsMapTravelSpell(state)) {
			if (spellId == Game::kSurface || spellId == Game::kNaturesGate) {
				succeeded = Game::castMapExit(state, spellId);
			} else if (spellId == Game::kLloydsBeacon) {
				_phase = kBeacon;
				present();
				return waitKey();
			} else if (spellId == Game::kTownPortal) {
				_phase = kTown;
				present();
				return waitKey();
			} else {
				_phase = kFlight;
				present();
				return waitKey();
			}
		}
	} else if (_spellKind == Game::kPartyTravelSpell) {
		const Game::TravelResult result = Game::castDirectionalSpell(state, spellId, _dx, _dy, _jumpX, _jumpY);
		if (result == Game::kInvalidFacing) {
			services.missing = "uninitialized spell direction";
			return false;
		}
		if (result == Game::kInvalidTile)
			return false;
		succeeded = result == Game::kTravelApplied || result == Game::kJumpPrepared;
		_jump = result == Game::kJumpPrepared;
		if (result == Game::kChooseDistance) {
			_phase = kDistance;
			present();
			return waitKey();
		}
	} else if (spellId == Game::kLocation) {
		engine.characterSheet().restoreSpellTextWindow();
		_phase = kMap;
		waitChild();
		return services.performPlayCommandAction(Game::kPlayShowMap, 0);
	} else if (spellId == Game::kDetectMagic) {
		engine.characterSheet().restoreSpellTextWindow();
		_phase = kCharges;
		present();
		return waitKey();
	} else if (_spellKind == Game::kPartyStatusSpell) {
		if (!Game::applyCast1Status(state, residentState.size(), member, Data::kCharacterRecordSize, spellId, succeeded))
			return false;
	} else {
		const byte targetIndex = _targetMember;
		if (!Game::castPartyTarget(state, residentState.size(), member, targetIndex, spellId, _healing, succeeded))
			return false;
	}
	return spellMessage(succeeded);
}

bool PartySheet::beginCast(uint16 itemSpell) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	_itemCast = itemSpell != 0xffff;
	_castMap = state[Data::kCurrentMapId];
	_castX = state[Data::kPlayX];
	_castY = state[Data::kPlayY];
	_accepted = false;
	_jump = false;
	_success = false;
	_reply = Game::kApplyPartyCast;
	if (_itemCast)
		return prepareCast(itemSpell);
	engine.characterSheet().openSpellTextWindow(member);
	state[Data::kSpellActed] = 0;
	_phase = kLevel;
	present();
	return waitCursor(20, 21);
}

bool PartySheet::castInput(uint16 key) {
	ScriptServices &scriptServices = scripts();
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	switch (_phase) {
	case kLevel:
	case kSpell: {
		const bool level = _phase == kLevel;
		if (key == 0x1b)
			return finishCast();
		if (key < '1' || key > (level ? member[Data::kCurrentSpellLevel] + '0' : '7'))
			return waitCursor(20, level ? 21 : 22);
		uint16 spell = 0;
		if (!level && !Game::getKnownSpellId(member, Data::kCharacterRecordSize, _level, key - '0', spell))
			return waitCursor(20, 22);
		uint16 flags = READ_LE_UINT16(state + Data::kTextCursorAdvanceEnabled);
		Gfx::TextWindowState window{0, 0, 39, 24, 20, (byte)(level ? 21 : 22), true};
		ScriptServices::WindowInput input(scriptServices, flags, window, state[Data::kNormalTextColor], 0);
		if (!input.writeCharacter(key))
			return false;
		if (!level)
			return prepareCast(spell);
		_level = key - '0';
		_phase = kSpell;
		present();
		return waitCursor(20, 22);
	}
	case kConfirm:
	case kSpellMember:
		return confirmSpell(key);
	case kSpellItem:
		return castOnItem(key);
	case kCharges:
		return spellMessage(true);
	case kMap:
		state[Data::kPlayExitState] = 1;
		state[Data::kViewRefreshMode] = 0;
		return paySpellCosts();
	case kSpellResult:
		if (!Game::resolvePartyCastResult(state, _reply, _success, _jump, _jumpX, _jumpY))
			return spellMessage(false);
		return paySpellCosts();
	case kCastError:
		return finishCast();
	case kBeacon:
		if (key != 0x1b && key != '1' && key != '2')
			return waitKey();
		if (key != 0x1b)
			Game::useTravelBeacon(state, key == '1');
		return spellMessage(key != 0x1b);
	case kTown:
		if (key == 0x1b)
			return spellMessage(false);
		if (key < '1' || key > '5')
			return waitKey();
		Game::portalToTown(state, key - '1');
		return spellMessage(true);
	case kFlight:
		if (key == 0x1b)
			return spellMessage(false);
		if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (key < 'A' || key > 'E')
			return waitKey();
		_letter = key;
		_phase = kFlightRow;
		present();
		return waitKey();
	case kFlightRow: {
		if (key == 0x1b)
			return spellMessage(false);
		if (key < '1' || key > '4')
			return waitKey();
		uint16 flags = READ_LE_UINT16(state + Data::kTextCursorAdvanceEnabled);
		Gfx::TextWindowState window{0, 0, 39, 24, 16, 22, true};
		ScriptServices::WindowInput input(scriptServices, flags, window, state[Data::kNormalTextColor], 0);
		if (!input.writeCharacter(key))
			return false;
		Game::flyToRegion(state, _letter - 'A', key - '1');
		return spellMessage(true);
	}
	case kDistance:
		if (key == 0x1b)
			return spellMessage(false);
		if (key < '1' || key > '9')
			return waitKey();
		Game::travelSquares(state, _dx, _dy, key - '0');
		return spellMessage(true);
	default:
		return false;
	}
}

bool PartySheet::castOnItem(uint16 itemKey) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	if (state[(uint16)(Data::kCharacterClassification + itemKey)] & 2)
		itemKey -= 0x20;
	if (itemKey != 0x1b && (itemKey < 'A' || itemKey > 'F'))
		return waitKey();
	switch (Game::castInventorySpell(state, member, _spell, itemKey == 0x1b ? -1 : itemKey - 'A')) {
	case Game::InventoryCast::emptySlot:
		return waitKey();
	case Game::InventoryCast::cancelled:
		return paySpellCosts();
	case Game::InventoryCast::applied:
		return spellMessage(true);
	case Game::InventoryCast::failed:
		return spellMessage(false);
	case Game::InventoryCast::invalid:
		return false;
	}
	return false;
}

bool PartySheet::confirmSpell(uint16 key) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	const bool choose = _phase == kSpellMember;
	if (key != 0x1b && (choose ? key < '1' || key >= '1' + _count : key != 13))
		return waitKey();
	const Game::PartyCastReply reply = Game::confirmPartyCast(state, _spellKind, choose, key == 0x1b);
	if (_spellKind == Game::kPartyMemberSpell && ((choose && key != 0x1b) || reply == Game::kApplyPartyCast))
		_targetMember = choose ? key - '1' : 0;
	switch (reply) {
	case Game::kCancelPartyCast:
		return paySpellCosts();
	case Game::kRepeatFailureNoCost:
	case Game::kFailNoCost:
		_reply = reply;
		return spellMessage(false);
	case Game::kFailPartyCast:
		return spellMessage(false);
	case Game::kApplyPartyCast:
		break;
	}
	return applySpell();
}

bool PartySheet::finishCast() {
	MM2Engine &engine = *g_engine;
	RuntimeServices &services = *engine.playView()._playServices;
	ScriptServices &scriptServices = scripts();
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	engine.characterSheet().restoreSpellTextWindow();
	g_engine->updateScreen();
	Game::endPartyCast(state, _itemCast);
	if (_accepted && !_itemCast && !scriptServices.finishPartyTravel(state, residentState.size(), _castMap, _castX, _castY, services))
		return false;
	return state[Data::kPlayExitState] ? leave() : showMember();
}

bool PartySheet::paySpellCosts() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	if (!Game::settlePartySpell(state, residentState.size(), member, _itemCast))
		return false;
	return finishCast();
}

bool PartySheet::prepareCast(uint16 spellId) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + Data::kRoster + _slot * Data::kCharacterRecordSize;
	_spell = spellId;
	bool accepted = true;
	const bool castFromItem = _itemCast;
	if (spellId >= Game::kSpellCount && !castFromItem)
		return false;
	bool ceiling;
	if (!engine._mapData.getCellCeiling(state[Data::kCurrentMapId], state[Data::kPlayX], state[Data::kPlayY], ceiling))
		return false;
	byte spellError = 0;
	if (castFromItem) {
		const byte *metadata = state + Data::kSpellMetadata + spellId * 2;
		accepted = Game::allowsSpellHere(metadata, state[Data::kPanelMode] == Data::kCombatPanel,
				state[Data::kOutdoors] != 1 && ceiling, spellError);
	} else
		accepted = Game::checkSpellRequirements(state, residentState.size(), member, Data::kCharacterRecordSize,
												state + Data::kSpellMetadata + spellId * 2, spellId, ceiling, spellError);
	if (!accepted && spellError) {
		if (spellError >= 7)
			return false;
		_spellError = spellError;
		_phase = kCastError;
		present();
		return waitKeyboard(50);
	}
	_accepted = accepted;
	if (!accepted)
		return finishCast();
	if (!Game::beginPartyCast(state, residentState.size(), member, spellId, castFromItem, _spellKind, _healing))
		return false;
	if (_spellKind == Game::kUnsupportedPartySpell)
		return finishCast();
	if (_spellKind == Game::kPartyItemSpell) {
		engine.characterSheet().restoreSpellTextWindow();
		_phase = kSpellItem;
		present();
		return waitKey();
	}
	if (_spellKind == Game::kPartyMemberSpell && _count != 1) {
		_phase = kSpellMember;
		present();
		return waitKey();
	}
	_phase = kConfirm;
	if (state[Data::kCastingFromItem])
		return confirmSpell(13);
	present();
	return waitKey();
}

bool PartySheet::spellMessage(bool success) {
	_success = success;
	_phase = kSpellResult;
	present();
	auto resume = [this]() {
		g_engine->updateScreen();
		return waitKeyboard(50);
	};
	return success ? resume() : playSound(9, resume);
}

} // namespace Views
} // namespace MM2
} // namespace MM
