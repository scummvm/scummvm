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

#include "common/endian.h"
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/combat_rules.h"
#include "mm/mm2/game/combat_spells.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/monster_touch.h"
#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/combat.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/text_entry.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {
namespace Views {

static const char *const kMonsterStatusNames[] = {"Enca", "Mdls", "Held", "Aslp", "Afrd", "Weak", "Siln", "Hurt"};
static const char *const kSpellEffectNames[] = {
	"silenced", "weakened", "frightened", "slept", "held", "mindless", "encased", "killed", "disintegrated"
};

static const char *const kAreaAttackNames[] = {"sprays poison", "sprays acid", "", "breathes fire",
	"breathes lightning", "breathes cold", "breathes energy", "breathes gas", "breathes acid"};

static const char *const kAttackVerbs[] = {"attacks", "fights", "charges", "battles",
	"thrusts at", "slashes at", "strikes at", "engages"};

static const char *const kTouchMessages[] = {"is poisoned", "is diseased", "falls asleep",
	"is cursed", "is silenced", "is paralyzed", "collapses"};

static const char *const kTheftMessages[] = {
	"lost food", "lost all food", "lost all gold", "lost all gems", "lost valuables"
};

static const char *const kCombatCommands[] = {"A-Attack", "F-Fight", "S-Shoot", "C-Cast",
	"U-Use", "B-Block", "R-Run", "E-Exch", "V-View"};

static const byte kCommandColumns[] = {15, 15, 15, 24, 24, 24, 32, 32, 32};
static const byte kCommandRows[] = {15, 16, 17, 15, 16, 17, 15, 16, 17};

static const char *const kProtectionNames[] = {
	"Bless", "Invisibility", "Shield", "Power Shield", "Holy Bonus +"
};

uint32 Combat::keymaps() const {
	if (_phase == kCommand)
		return KBMODE_COMBAT | KBMODE_BATTLE | KBMODE_TACTICS | KBMODE_QUICK | KBMODE_MAGIC;
	if (_phase == kSpellReply && _cast.first == '1')
		return KBMODE_PARTY;
	return KBMODE_NONE;
}

void Combat::show(Display display) {
	_display = display;
	present();
	g_engine->updateScreen();
}

void Combat::draw() {
	MM2Engine &engine = *g_engine;
	const auto &state = engine.playResidentState();
	const byte color = state[Data::kNormalTextColor];
	switch (_display) {
	case Display::frame:
		drawFrame();
		break;
	case Display::commands:
		drawCommands();
		break;
	case Display::weapon: {
		engine.getScreen()->clearMenu2Cells(1, 15, 38, 17);
		const Common::String prompt = Common::String::format("%s which (A - %c)?",
			state[Data::kRangedAttack] ? "Shoot" : "Fight", 'A' + _targetCount - 1);
		engine.getScreen()->drawText(1, 15, prompt, color, false);
		engine.getScreen()->drawText(11, 23, Data::kEscapePrompt, color, false);
		break;
	}
	case Display::protection:
		drawProtection();
		break;
	case Display::item:
		engine.getScreen()->clearMenu2Cells(1, 15, 38, 17);
		engine.getScreen()->drawText(9, 15, "Use Which (A-F)/(1-6)?", color, false);
		engine.getScreen()->drawText(11, 23, Data::kEscapePrompt, color, false);
		break;
	case Display::level:
		engine.getScreen()->drawText(11, 23, Data::kEscapePrompt, color, false);
		engine.getScreen()->clearMenu2Cells(1, 15, 38, 17);
		engine.getScreen()->drawText(2, 15, "Cast Spell Level: ", color, false);
		break;
	case Display::spell:
		engine.getScreen()->drawText(12, 16, "Number: ", color, false);
		break;
	case Display::reply:
		if (_cast.single)
			engine.getScreen()->drawText(22, 15, "'Return' to cast", color, false);
		else if (_cast.kind == Game::CombatSpellKind::offense)
			engine.getScreen()->drawText(23, 16, Common::String::format("On which (A-%c)?", _cast.last), color, false);
		else
			engine.getScreen()->drawText(24, _cast.item && _cast.firstOverlay ? 16 : 15,
				Common::String::format("On whom (1-%u)?", _cast.available), color, false);
		break;
	case Display::error:
		engine.getScreen()->windows().setTextColor(color);
		engine.panelsView().drawSpellCastError(_spellError);
		break;
	case Display::notice:
		engine.getScreen()->clearMenu2Cells(1, 15, 38, 17);
		engine.getScreen()->drawText(_noticeColumn, 16, _notice, color, false);
		break;
	case Display::identify:
		drawIdentification();
		break;
	case Display::victory:
		drawVictory();
		break;
	case Display::results:
		_resultDrawn = drawResults();
		break;
	case Display::none:
		break;
	}
}

byte *Combat::activeCharacter() const {
	auto &state = g_engine->playResidentState();
	return Game::actingPartyMember(state.data());
}

bool Combat::applySpellMonsters(byte count, byte first, byte kind, const Common::String &casterName, bool monster) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	if (Game::beginSpellHits(_hits, state, count, first, kind, monster)) {
		clearResults();
		const Common::String message = casterName + " casts a spell:";
		if (!setResult(0, message))
			return false;
	}
	return nextSpellHit();
}

bool Combat::banishNext() {
	_display = Display::none;
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const Game::BanishStep step = Game::nextBanish(_undead, residentState.data(), residentState.size(), encounterMonsters.data(), encounterMonsters.size());
	if (step == Game::BanishStep::invalid)
		return false;
	if (step == Game::BanishStep::done)
		return finishSpell();
	if (step == Game::BanishStep::failed)
		return spellMessage(false, kCastResult);
	Common::String monsterName = Data::monsterName(residentState.data());
	clearResults();
	const Common::String message = monsterName + " is eradicated!";
	if (!setResult(0, message))
		return false;
	if (!Game::removeBanishedMonster(residentState.data(), residentState.size(), _undead.target) || !refreshMonsterList())
		return false;
	return playSound(8, [this]() {
		auto &state = g_engine->playResidentState();
		if (!Game::finishSpellRemoval(state.data(), state.size(), nullptr))
			return false;
		g_engine->updateScreen();
		return pace(kBanish);
	});
}

bool Combat::beginBanish() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *character = activeCharacter();
	if (!character)
		return false;
	if (!Game::beginBanish(_undead, residentState.data(), character, _cast.id))
		return finishSpell();
	return banishNext();
}

bool Combat::beginOffense(byte target) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	byte *character = activeCharacter();
	if (!character)
		return false;
	Common::String name;
	for (uint i = 0; i < Data::kCharacterRecordSize && character[i]; ++i)
		name += (char)character[i];
	const uint16 spellId = _cast.id;
	if (spellId == Game::kIdentifyMonster) {
		const uint id = residentState[Data::kEncounterMonsterIds + target];
		if ((id + 1) * 26 > encounterMonsters.size() ||
				!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
						residentState.data(), residentState.size())) return false;
		_identified = target;
		show(Display::identify);
		_phase = kIdentify;
		return waitMonster();
	}
	byte spellCount;
	if (!Game::rollOffensiveSpell(residentState.data(), character, spellId, target, _cast.available, _cast.effect, spellCount))
		return false;
	uint trimmed = name.size();
	while (trimmed > 1 && name[trimmed - 1] == ' ')
		--trimmed;
	Common::String casterName;
	for (uint i = 0; i < trimmed; ++i)
		casterName += name[i];
	return applySpellMonsters(spellCount, target, _cast.effect.kind, casterName);
}

bool Combat::beginRound() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (!Game::beginCombatRound(residentState.data(), residentState.size()) ||
			!refreshMonsterList() || !redrawCombatParty()) return false;
	g_engine->updateScreen();
	_phase = kNextActor;
	return waitTicks(0);
}

bool Combat::cancelItem() {
	scripts().drawPlayStatusSeparator();
	Game::cancelCombatItem(_cast, g_engine->playResidentState().data());
	return redrawCombatParty() && showCommands(true);
}

bool Combat::castOnAll() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *character = activeCharacter();
	if (!character)
		return false;
	const bool cast2 = !_cast.firstOverlay;
	const Game::PartyCastResult result = Game::castCombatParty(_cast, residentState.data(), residentState.size(), character);
	if (result == Game::PartyCastResult::invalid)
		return false;
	if (result == Game::PartyCastResult::silent)
		return finishSpell();
	if (result == Game::PartyCastResult::applied)
		return spellMessage(true, kCastResult);
	_notice = "* Spell Failed *";
	_noticeColumn = result == Game::PartyCastResult::blocked && !cast2 ? 12 : 14;
	_display = Display::notice;
	present();
	return playSound(9, [this]() {
		return waitSpellResult(kCastResult);
	});
}

bool Combat::castOnParty(byte target) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *character = activeCharacter();
	if (!character)
		return false;
	Common::String name;
	for (uint i = 0; i < Data::kCharacterRecordSize && character[i]; ++i)
		name += (char)character[i];
	const uint16 spellId = _cast.id;
	if (!_cast.firstOverlay) {
		const Game::PartyBoost boost = Game::castCombatBoost(residentState.data(), target, spellId);
		if (boost == Game::kInvalidBoost)
			return false;
		if (boost == Game::kFrenzyAttack) {
			uint trimmed = name.size();
			while (trimmed > 1 && name[trimmed - 1] == ' ')
				--trimmed;
			Common::String casterName;
			for (uint i = 0; i < trimmed; ++i)
				casterName += name[i];
			return applySpellMonsters(10, 0, 0, casterName);
		}
		return spellMessage(boost == Game::kHeroismApplied, kCastResult);
	}
	bool applied;
	if (!Game::castCombatHealing(_cast, residentState.data(), residentState.size(), target, applied))
		return false;
	return spellMessage(applied, kCastResult);
}

bool Combat::castSpell(uint16 spellId) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *character = activeCharacter();
	if (!character)
		return false;
	bool ceiling;
	if (!engine._mapData.getCellCeiling(engine._playState.mapId, engine._playState.x, engine._playState.y, ceiling))
		return false;
	byte spellError;
	if (!Game::checkSpellRequirements(residentState.data(), residentState.size(), character, Data::kCharacterRecordSize,
			residentState.data() + Data::kSpellMetadata + spellId * 2, spellId, ceiling, spellError)) {
		if (spellError) {
			if (spellError > 6)
				return false;
			_spellError = spellError;
			_display = Display::error;
			present();
			_phase = kCastError;
			return waitKeyboard(50);
		}
		scripts().drawPlayStatusSeparator();
		return showCommands(true);
	}
	return startSpell(spellId, false);
}

bool Combat::chooseCommand(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	RuntimeServices &services = *engine.playView()._playServices;
	const uint index = residentState[Data::kActingPartyMember];
	if (key == 'A' || key == 'F' || key == 'S' ||
			(key == 1 && (residentState[Data::kMissileAttackAvailable] || residentState[Data::kMeleeAttackAvailable]))) {
		const bool ranged = key == 'S' || (key == 1 && residentState[Data::kMissileAttackAvailable]);
		_targetCount = Game::selectWeaponMode(residentState.data(), ranged);
		if ((key == 'F' || key == 'S') && _targetCount >= 2) {
			show(Display::weapon);
			_phase = kWeaponTarget;
			return waitMonster();
		}
		return weaponAttack(0);
	} else if (key == 'C') {
		Game::beginCastSelection(residentState.data(), false);
		show(Display::level);
		_phase = kLevel;
		return waitCursor(20, 15);
	} else if (key == 'D' || key == 'Q' || key == 'V') {
		_display = Display::none;
		_phase = kPanel;
		waitChild();
		return key == 'D' ? services.performPlayCommandAction(Game::kPlayGameOptions, 0) :
			services.performPlayCommandAction(Game::kPlayCharacterDetails, key == 'V' ? '1' + index : key);
	} else if (key == 'P') {
		show(Display::protection);
		_phase = kProtection;
		return waitMonster();
	} else if (key == 'U') {
		byte *state = residentState.data();
		if (!g_engine->resources().loadItemRecords(state, residentState.size()))
			return false;
		Game::beginCastSelection(state, true);
		show(Display::item);
		_phase = kItem;
		return waitMonster();
	} else if (key == 'R') {
		bool escaped;
		if (!Game::attemptCombatEscape(residentState.data(), residentState.size(), escaped))
			return false;
		if (escaped && READ_LE_UINT16(&residentState[Data::kPartyCount]) && !redrawCombatParty())
			return false;
	} else if (key == 'E') {
		_display = Display::none;
		_phase = kExchange;
		waitChild();
		return engine._views->_partyOrder.reorder(index);
	} else if (key != 'B' && key != 1)
		return false;
	return endTurn();
}

void Combat::clearResults(bool keepHeading) {
	if (!keepHeading) {
		_resultLines[0].clear();
		_attacker.clear();
		_defender.clear();
	}
	_resultLines[1].clear();
	_resultLines[2].clear();
	_display = Display::results;
	present();
}

bool Combat::drawAttack() {
	MM2Engine &engine = *g_engine;
	const byte textColor = engine.playResidentState()[Data::kNormalTextColor];
	class AttackWindow : public Gfx::WrappedTextServices, public Gfx::TextWindowServices {
		MM2Engine &_engine;
		byte _color;
		bool _highlight = false;
		Gfx::TextWindowState _state{0, 0, 39, 24, 1, 15, true};
	public:
		AttackWindow(MM2Engine &engine, byte color) : _engine(engine), _color(color) {}
		byte cursorColumn() const override { return _state.column; }
		byte cursorRow() const override { return _state.row; }
		bool setCursor(byte column, byte row) override {
			_state.setCursor(column, row);
			return true;
		}
		bool writeCharacter(byte character) override { return _state.writeCharacter(character, *this); }
		bool drawCharacter(byte column, byte row, byte character) override {
			_engine.getScreen()->drawText(column, row, Gfx::glyphString(character), _highlight ? 0 : _color,
				_highlight ? _color : 0, false);
			return true;
		}
		bool scrollWindow() override { return _engine.getScreen()->scrollPlayTextWindow(0, 0, 39, 24, 0); }
		void setHighlight(bool enabled) { _highlight = enabled; }
		bool writeText(const char *text) {
			return Gfx::writeWrappedText(text, Common::String(text).size() + 1, 39, 0, *this);
		}
	} attackWindow(engine, textColor);
	for (uint i = 0; i < _attacker.size(); ++i) {
		if (!attackWindow.writeCharacter((byte)_attacker[i]))
			return false;
	}
	if (!_ranged && _hitKind) {
		if (!attackWindow.writeCharacter(' '))
			return false;
		attackWindow.setHighlight(true);
		if (!attackWindow.writeText(_hitKind == 1 ? "back stabs" : "criticals"))
			return false;
		attackWindow.setHighlight(false);
		if (!attackWindow.writeCharacter(' '))
			return false;
	} else if (!attackWindow.writeText(_ranged ? " shoots " : " attacks "))
		return false;
	for (uint i = 0; i < _defender.size(); ++i) {
		if (!attackWindow.writeCharacter((byte)_defender[i]))
			return false;
	}
	return true;
}

void Combat::drawCommands() {
	MM2Engine &engine = *g_engine;
	const auto &residentState = engine.playResidentState();
	const byte textColor = residentState[Data::kNormalTextColor];
	const byte *character = activeCharacter();
	if (!character)
		return;
	Common::String name;
	for (uint i = 0; i < Data::kCharacterRecordSize && character[i]; ++i)
		name += (char)character[i];
	engine.getScreen()->clearMenu2Cells(1, 15, 38, 17);
	engine.getScreen()->drawText(1, 15, " Options for:", textColor, false);
	engine.getScreen()->drawText(2, 16, name, textColor, false);
	uint position = 0;
	auto drawOption = [&](uint option) {
		engine.getScreen()->drawText(kCommandColumns[position], kCommandRows[position], kCombatCommands[option], textColor, false);
		++position;
	};
	if (residentState[Data::kMeleeAttackAvailable]) {
		drawOption(0);
		drawOption(1);
	}
	if (residentState[Data::kMissileAttackAvailable])
		drawOption(2);
	if (residentState[Data::kSpellcastingAvailable])
		drawOption(3);
	for (uint i = 4; i < 9; ++i)
		drawOption(i);
}

void Combat::drawFrame() {
	MM2Engine &engine = *g_engine;
	const auto &residentState = engine.playResidentState();
	engine.getScreen()->clearMenu2Cells(1, 1, 0x26, 0x11);
	const byte border = residentState[Data::kFrameColor];
	engine.getScreen()->drawTextHorizontalBorder(0, 0x27, 0x0e, border);
	engine.getScreen()->drawTextVerticalBorder(0, 0x0e, 0x0f, border);
	engine.getScreen()->drawTextHorizontalBorder(0x0f, 0x27, 2, border);
	engine.getScreen()->drawText(0, 0x10, Gfx::glyphString(0x0b), border, false);
	engine.getScreen()->drawText(0x27, 0x10, Gfx::glyphString(0x0b), border, false);
	engine.getScreen()->drawText(0x27, 9, Gfx::glyphString(0x0b), border, false);
	engine.getScreen()->drawText(0x1b, 0, Gfx::glyphString(5), border, false);
	engine.getScreen()->drawText(0x10, 1, "D-Delay P-Prot Q-Quick", residentState[Data::kNormalTextColor], false);
	const byte frameColor = residentState[Data::kMenuTextColor];
	engine.getScreen()->drawText(1, 1, Gfx::glyphString(Gfx::kBorderTopLeft), frameColor, false);
	engine.getScreen()->drawText(0x0e, 1, Gfx::glyphString(Gfx::kBorderTopRight), frameColor, false);
	engine.getScreen()->drawText(1, 0x0d, Gfx::glyphString(Gfx::kBorderBottomLeft), frameColor, false);
	engine.getScreen()->drawText(0x0e, 0x0d, Gfx::glyphString(Gfx::kBorderBottomRight), frameColor, false);
	for (uint column = 2; column < 0x0e; ++column) {
		engine.getScreen()->drawText(column, 1, Gfx::glyphString(Gfx::kBorderTop), frameColor, false);
		engine.getScreen()->drawText(column, 0x0d, Gfx::glyphString(Gfx::kBorderBottom), frameColor, false);
	}
	for (uint row = 2; row < 0x0d; ++row) {
		engine.getScreen()->drawText(1, row, Gfx::glyphString(Gfx::kBorderLeft), frameColor, false);
		engine.getScreen()->drawText(0x0e, row, Gfx::glyphString(Gfx::kBorderRight), frameColor, false);
	}
}

void Combat::drawIdentification() {
	MM2Engine &engine = *g_engine;
	const auto &residentState = engine.playResidentState();
	const byte textColor = residentState[Data::kNormalTextColor];
	const byte target = _identified;
	const uint id = residentState[Data::kEncounterMonsterIds + target];
	Common::String monsterName = Data::monsterName(residentState.data());
	engine.getScreen()->clearMenu2Cells(1, 15, 38, 17);
	engine.getScreen()->drawText(1, 15, Common::String::format("#%u ", id) + monsterName + ":", textColor, false);
	engine.getScreen()->drawText(1, 16, Common::String::format("HP = %u", READ_LE_UINT16(&residentState[Data::kMonsterHitPoints + target * 2])), textColor, false);
	engine.getScreen()->drawText(10, 16, Common::String::format("AC = %u", residentState[Data::kMonsterArmorClass]), textColor, false);
	engine.getScreen()->drawText(1, 17, Common::String::format("Undead (%c)", residentState[Data::kMonsterIsUndead] ? 'Y' : 'N'), textColor, false);
	engine.getScreen()->drawText(22, 15, Common::String::format("Special Power (%c)", residentState[Data::kMonsterSpecialUses] ? 'Y' : 'N'), textColor, false);
	engine.getScreen()->drawText(21, 16, Common::String::format("Bonus on Touch (%c)", residentState[Data::kMonsterTouchEffect] ? 'Y' : 'N'), textColor, false);
	engine.getScreen()->drawText(19, 17, Common::String::format("Magic Resistance (%c)", residentState[Data::kMonsterMagicResistance] ? 'Y' : 'N'), textColor, false);
}

bool Combat::drawMonsterList() {
	for (uint i = 0; i < 11; ++i) {
		if (!drawMonsterRow(i))
			return false;
	}
	return true;
}

bool Combat::drawMonsterRow(uint i) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[Data::kNormalTextColor];
	if (i >= residentState[Data::kEncounterMonsterCount]) {
		engine.getScreen()->clearMenu2Cells(0x10, i + 3, 0x26, i + 3);
		return true;
	}
	const uint id = residentState[Data::kEncounterMonsterIds + i];
	if ((id + 1) * 26 > encounterMonsters.size())
		return false;
	const byte *packed = encounterMonsters.data() + id * 26;
	byte name[14];
	uint length = 0;
	while (length < sizeof(name) && (packed[length] & 0x7f)) {
		name[length] = packed[length] & 0x7f;
		++length;
	}
	uint trimmed = length;
	while (trimmed > 1 && name[trimmed - 1] == ' ')
		--trimmed;
	Common::String text;
	if (i == 10) {
		const byte reserve = residentState[Data::kEncounterMonsterCount] - 10;
		text = Common::String::format("+%u ", reserve);
		for (uint n = 0; n < trimmed; ++n)
			text += (char)name[n];
		if (reserve != 1) {
			if (!trimmed)
				return false;
			if (name[trimmed - 1] != 's')
				text += 's';
		}
		text += ' ';
	} else {
		text += (char)(i < residentState[Data::kMonstersInMelee] ? 0x17 : ' ');
		text += (char)('A' + i);
		text += ") ";
		const byte status = residentState[Data::kMonsterConditions + i];
		const uint printed = status ? trimmed : length;
		for (uint n = 0; n < printed; ++n)
			text += (char)name[n];
		if (!status) {
			text += "     ";
		} else {
			for (uint n = trimmed; n < 14; ++n)
				text += '.';
			text += '/';
			byte bits = status;
			uint index = 0;
			while (bits < 0x80) {
				bits <<= 1;
				++index;
			}
			text += kMonsterStatusNames[MIN<uint>(index, 7)];
		}
	}
	_monsterRows[i] = text;
	engine.getScreen()->drawText(0x10, i + 3, text, textColor, false);
	return true;
}

void Combat::drawProtection() {
	MM2Engine &engine = *g_engine;
	const auto &residentState = engine.playResidentState();
	const byte textColor = residentState[Data::kNormalTextColor];
	engine.getScreen()->clearMenu2Cells(0x10, 3, 0x26, 0x0d);
	engine.getScreen()->drawText(0x13, 3, "Protection Spells", textColor, false);
	uint row = 5;
	for (uint i = 0; i < ARRAYSIZE(kProtectionNames); ++i) {
		const byte value = residentState[Data::kBlessCounter + i];
		if (!value)
			continue;
		Common::String label(kProtectionNames[i]);
		if (i == 4)
			label += Common::String::format("%u", value);
		engine.getScreen()->drawText(0x11, row++, label, textColor, false);
	}
	engine.getScreen()->drawText(0x11, row++, Common::String::format("Magic  %u%%", residentState[Data::kProtectionFromMagic]), textColor, false);
	engine.getScreen()->drawText(0x11, row++, Common::String::format("Forces %u%%", residentState[Data::kProtectionFromElements]), textColor, false);
	if (residentState[Data::kPartyAttackCurse])
		engine.getScreen()->drawText(0x11, row, Common::String::format("Cursed -%u to Attacks!", residentState[Data::kPartyAttackCurse]), textColor, false);
	engine.getScreen()->drawText(11, 23, Data::kEscapePrompt, textColor, false);
}

bool Combat::drawResults() {
	auto *screen = g_engine->getScreen();
	const byte color = g_engine->playResidentState()[Data::kNormalTextColor];
	screen->clearMenu2Cells(1, 15, 38, 17);
	if (!_defender.empty() && !drawAttack())
		return false;
	for (uint i = 0; i < ARRAYSIZE(_resultLines); ++i) {
		if (!_resultLines[i].empty() && !screen->drawPlayWrappedText(_resultLines[i].c_str(),
				0, 0, 39, 24, 1, 15 + i, 0, color, 0))
			return false;
	}
	return true;
}

void Combat::drawVictory() {
	MM2Engine &engine = *g_engine;
	const auto &residentState = engine.playResidentState();
	const byte textColor = residentState[Data::kNormalTextColor];
	engine.getScreen()->clearMenu2Cells(0x10, 3, 0x26, 0x0d);
	for (uint column = 0x10; column <= 0x26; ++column) {
		engine.getScreen()->drawText(column, 4, Gfx::glyphString(5), residentState[Data::kAlternateTextColor], false);
		engine.getScreen()->drawText(column, 0x0c, Gfx::glyphString(5), residentState[Data::kAlternateTextColor], false);
	}
	engine.getScreen()->drawText(0x18, 5, "Victory!", textColor, false);
	engine.getScreen()->drawText(0x10, 7, "Your party has won its", textColor, false);
	const uint16 counter = _victories;
	const int remainder = (int16)counter % 10;
	const char *suffix = remainder == 1 && counter != 11 ? "st" :
		remainder == 2 && counter != 12 ? "nd" : remainder == 3 && counter != 13 ? "rd" : "th";
	engine.getScreen()->drawText(0x16, 8, Common::String::format("%u%s battle.", counter, suffix), textColor, false);
	engine.getScreen()->drawText(0x10, 10, "Each survivor receives", textColor, false);
	const uint32 experience = READ_LE_UINT32(&residentState[Data::kBattleExperience]);
	engine.getScreen()->drawText(0x10, 11, Common::String::format("%u experience p%s", experience,
		experience < 100000 ? "oints" : "ts"), textColor, false);
}

bool Combat::endMonster(bool statusSpell) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[Data::kNormalTextColor];
	if (!statusSpell && Game::finishMonsterAction(residentState.data())) {
		const byte index = residentState[Data::kActingMonster];
		engine.getScreen()->drawText(0x10, index + 3, _monsterRows[index], textColor, 0, false);
	}
	g_engine->updateScreen();
	return endTurn();
}

bool Combat::endTurn() {
	_display = Display::none;
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	bool finished;
	if (!Game::checkCombatFinished(residentState.data(), residentState.size(), finished) || engine.shouldQuit())
		return false;
	if (finished)
		return finishBattle();
	_phase = kNextActor;
	return waitTicks(0);
}

bool Combat::finishAreaTarget() {
	if (!redrawCombatParty())
		return false;
	g_engine->updateScreen();
	_targets.restore = true;
	return pace(kAreaHit);
}

bool Combat::finishBattle() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	switch (Game::finishCombat(residentState.data(), residentState.size())) {
	case Game::BattleEnd::victory:
		return showCombatVictory();
	case Game::BattleEnd::invalid:
		return false;
	case Game::BattleEnd::leave:
		break;
	}
	return endDialog();
}

bool Combat::finishItem() {
	return Game::consumeItemTurn(g_engine->playResidentState().data()) ? endTurn() : showCommands(true);
}

bool Combat::finishMonsterTouch(uint16 record, const Common::String &targetName, bool fallMessageShown) {
	auto &residentState = g_engine->playResidentState();
	bool touch;
	if (!Game::checkCombatMonsterTouch(residentState.data(), residentState.size(), record, touch))
		return false;
	if (touch) {
		bool applied;
		const byte effect = residentState[Data::kMonsterTouchEffect];
		const Game::TouchKind kind = Game::monsterTouchKind(effect);
		if (!Game::applyMonsterTouch(residentState.data(), residentState.size(), record, kind, applied))
			return false;
		if (applied && !fallMessageShown) {
			uint trimmed = targetName.size();
			while (trimmed > 1 && targetName[trimmed - 1] == ' ')
				--trimmed;
			const char *effectMessage = effect == Game::kTouchStealGold ? "lost gold" : effect == Game::kTouchStealGems ? "lost gems" :
				kind == Game::TouchKind::theft ? kTheftMessages[effect - Game::kTouchStealFood] : kind == Game::TouchKind::drain ? (effect <= Game::kTouchAgeFiveYears ? "is aged" :
				effect <= Game::kTouchDrainRandomStat ? "lost statistics" : effect <= Game::kTouchHalveLevel ? "lost level" : "lost experience") :
				kind == Game::TouchKind::item ? (effect == Game::kTouchDestroyItem ? "lost item" : effect == Game::kTouchDestroyBackpack ? "lost backpack" : "items scrambled") :
				effect == Game::kTouchDrainSpellPoints ? "lost spell points" :
				effect == Game::kTouchAssassinate ? "is assassinated" : kTouchMessages[effect - Game::kTouchPoison];
			const Common::String message = targetName.substr(0, trimmed) + " " + effectMessage + "!";
			if (!setResult(2, message))
				return false;
		}
		if (!redrawCombatParty())
			return false;
		return playSound(9, [this]() {
			return showMonsterDamage();
		});
	}
	return showMonsterDamage();
}

bool Combat::finishOffense() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (!Game::finishOffensiveSpell(_cast, residentState.data()))
		return false;
	return finishSpell();
}

bool Combat::finishSpell() {
	auto &state = g_engine->playResidentState();
	bool refreshParty;
	if (!Game::settleCombatCast(_cast, state.data(), state.size(), activeCharacter(), refreshParty))
		return false;
	if (refreshParty && !redrawCombatParty())
		return false;
	const bool turnSpent = Game::completeCombatCast(_cast, state.data());
	if (!_cast.item)
		scripts().drawPlayStatusSeparator();
	return turnSpent ? endTurn() : showCommands(true);
}

bool Combat::finishSpellHit() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (Game::hasNextSpellHit(_hits, residentState.data()))
		return nextSpellHit();
	return _hits.monster ? endMonster(true) : finishOffense();
}

bool Combat::finishSpellTarget(const Game::SpellHit &hit) {
	auto &state = g_engine->playResidentState();
	const auto &monsters = g_engine->_playState.encounterMonsters;
	if (!Game::completeSpellTarget(_hits, state.data(), state.size(), monsters.data(), monsters.size(), hit))
		return false;
	if (!hit.resisted && !drawMonsterList())
		return false;
	g_engine->updateScreen();
	return pace(kSpellHit);
}

bool Combat::handleInput(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	ScriptServices &scriptServices = scripts();
	const byte textColor = residentState[Data::kNormalTextColor];
	switch (_phase) {
	case kSpellHit:
		return finishSpellHit();
	case kBanish:
		return banishNext();
	case kAreaHit:
		return nextAreaHit();
	case kConditionHit:
		return nextConditionHit();
	case kCastError:
		scriptServices.drawPlayStatusSeparator();
		return showCommands(true);
	case kShowCommands:
		return showCommands(true);
	case kCastResult:
		return finishSpell();
	case kItemResult:
		return finishItem();
	case kItemCancelled:
		return cancelItem();
	case kSecondFailure:
		scriptServices.drawPlayStatusSeparator();
		Game::discardBlockedCosts(_cast, residentState.data());
		return spellMessage(false, kCastResult);
	case kIdentify:
		return finishOffense();
	case kSpellReply:
		if (_cast.input == kWithMonster && (residentState[(uint16)(Data::kCharacterClassification + key)] & 2))
			key -= 0x20;
		if (_cast.input != kWithMonster)
			key = (byte)key;
		if (key != 0x1b && (key < _cast.first || key > _cast.last))
			return waitSpellReply();
		return replyToSpell(key);
	case kNextActor:
		return nextActor();
	case kMonsterResult:
		return endMonster(false);
	case kWeaponResult:
		return endTurn();
	case kVictory:
		return endDialog();
	case kCommand:
		if (residentState[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (!Game::isPartyCommandAvailable(residentState.data(), residentState.size(), key))
			return waitMonster();
		return chooseCommand(key);
	case kWeaponTarget:
		if (residentState[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (key != 0x1b && (key < 'A' || key >= 'A' + _targetCount))
			return waitMonster();
		scriptServices.drawPlayStatusSeparator();
		return key == 0x1b ? showCommands(true) : weaponAttack(key - 'A');
	case kProtection:
		if (key != 0x1b)
			return waitMonster();
		scriptServices.drawPlayStatusSeparator();
		return refreshMonsterList() && showCommands(false);
	case kExchange: {
		const PartyOrder &party = engine._views->_partyOrder;
		if (!party.exchanged())
			return showCommands(false);
		return Game::exchangeCombatParty(residentState.data(), residentState.size(), party.first(), party.second()) &&
			redrawCombatParty() && endTurn();
	}
	case kPanel:
		engine.getScreen()->selectPage(0);
		return showCommands(false);
	case kItem: {
		const byte *character = activeCharacter();
		if (!character)
			return false;
		if (residentState[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (key != 0x1b && !((key >= '1' && key <= '6' && character[Data::kEquippedItemIds + key - '1']) ||
				(key >= 'A' && key <= 'F' && character[Data::kBackpackItems + key - 'A']))) return waitMonster();
		scriptServices.drawPlayStatusSeparator();
		return key == 0x1b ? showCommands(true) : useItem(key);
	}
	case kLevel:
	case kSpell: {
		const byte *character = activeCharacter();
		if (!character)
			return false;
		const bool level = _phase == kLevel;
		if (key == 0x1b) {
			scriptServices.drawPlayStatusSeparator();
			return showCommands(true);
		}
		if (key < '1' || key > (level ? character[Data::kCurrentSpellLevel] + '0' : '7'))
			return waitCursor(20, level ? 15 : 16);
		uint16 spellId = 0;
		if (!level && !Game::getKnownSpellId(character, Data::kCharacterRecordSize, _level, key - '0', spellId))
			return waitCursor(20, 16);
		uint16 flags = READ_LE_UINT16(&residentState[Data::kTextCursorAdvanceEnabled]);
		Gfx::TextWindowState window{0, 0, 39, 24, 20, (byte)(level ? 15 : 16), true};
		ScriptServices::WindowInput input(scriptServices, flags, window, textColor, 0);
		if (!input.writeCharacter(key))
			return false;
		if (!level)
			return castSpell(spellId);
		_level = key - '0';
		if (_level > 9)
			return false;
		show(Display::spell);
		_phase = kSpell;
		return waitCursor(20, 16);
	}
	}
	return false;
}

bool Combat::monsterTurn() {
	_display = Display::none;
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[Data::kNormalTextColor];
	Game::CombatMonsterTurnStage stage;
	if (!Game::beginCombatMonsterTurn(residentState.data(), residentState.size(),
			encounterMonsters.data(), encounterMonsters.size(), stage)) return false;
	clearResults();
	if (stage == Game::kMonsterStatusSpell) {
		byte kind;
		if (!Game::prepareEncasement(residentState.data(), kind))
			return false;
		return applySpellMonsters(1, residentState[Data::kActingMonster], kind, Common::String(), true);
	}
	if (stage == Game::kMonsterFlee) {
		if (!residentState[Data::kMonsterRemovalPending]) {
			Common::String name = Data::monsterName(residentState.data());
			name += " runs away!";
			if (!setResult(2, name))
				return false;
		}
		if (!Game::removeCombatMonsterSlot(residentState.data(), residentState.size()) ||
				!refreshMonsterList()) return false;
		return playSound(8, [this]() {
			Game::finishMonsterFlight(g_engine->playResidentState().data());
			g_engine->updateScreen();
			return pace(kMonsterResult);
		});
	}
	if (stage == Game::kMonsterChooseAction) {
		const byte index = residentState[Data::kActingMonster];
		engine.getScreen()->drawText(0x10, index + 3, _monsterRows[index], 0, textColor, false);
		Game::CombatMonsterAction action;
		if (!Game::chooseMonsterAction(residentState.data(), residentState.size(), action))
			return false;
		if (action == Game::kMonsterSpecial) {
			const byte effect = residentState[Data::kMonsterSpecialAttack];
			const Game::MonsterSpecialKind special = Game::monsterSpecialKind(effect);
			const bool area = special == Game::MonsterSpecialKind::area;
			if (Game::isMonsterSpellBlocked(effect, residentState[Data::kMonsterConditions + index],
					residentState[Data::kCurrentCellFlags])) {
				_notice = "*** Spell Failed ***";
				_noticeColumn = 15;
				_display = Display::notice;
				present();
				return playSound(9, [this]() {
					g_engine->updateScreen();
					return pace(kMonsterResult);
				});
			} else if (special != Game::MonsterSpecialKind::invalid) {
				clearResults();
				Common::String message = Data::monsterName(residentState.data());
				if (area) {
					const char *areaName = effect <= 8 ? kAreaAttackNames[effect] :
							effect == 9 ? "explodes" :
							effect == 14 ? "juggles party" :
							effect == 17 ? "lightning bolts" :
							effect == 18 ? "fireballs" :
							effect == 22 ? "dancing sword" :
							effect == 24 ? "and invokes power" :
							effect == 26 ? "inferno" :
							effect == 29 ? "frenzies" :
							"swarms";
					message += effect >= 15 && effect <= 30 && effect != 29 ? " casts " : " ";
					message += areaName;
					message += '!';
				} else
					message += effect == 2 ? " casts a curse!" :
							effect == 10 ? " gazes!" :
							effect == 11 ? " drains magic!" :
							effect == 12 ? " drains spell level!" :
							effect == 13 ? " vaporizes valuables!" :
							effect == 15 ? " casts energy blast!" :
							effect == 16 ? " casts sleep!" :
							effect == 19 ? " casts fingers of death!" :
							effect == 20 ? " casts disintegrate!" :
							effect == 21 ? " casts super shock!" :
							effect == 23 ? " casts incinerate!" :
							effect == 25 ? " casts implosion!" :
							effect == 27 ? " casts pain!" :
							effect == 28 ? " casts silence!" :
							" casts paralyze!";
				if (!setResult(0, message))
					return false;
				if (special == Game::MonsterSpecialKind::curse || special == Game::MonsterSpecialKind::party) {
					const bool applied = special == Game::MonsterSpecialKind::curse ? Game::applyMonsterCurse(residentState.data(), residentState.size()) :
						Game::applyPartySpecial(residentState.data(), residentState.size());
					if (!applied)
						return false;
				} else if (area || special == Game::MonsterSpecialKind::damage) {
					if (!Game::prepareAreaHits(_targets, residentState.data(), residentState.size(), effect, index, area))
						return false;
					return nextAreaHit();
				} else {
					if (!Game::prepareConditionHits(_targets, residentState.data(), residentState.size(), effect))
						return false;
					return nextConditionHit();
				}
				if (special == Game::MonsterSpecialKind::party) {
					g_engine->updateScreen();
					return pace(kMonsterResult);
				}
			} else {
				return false;
			}
		}
		if (action == Game::kMonsterAdvance) {
			clearResults();
			Game::CombatAdvanceResult result;
			if (!Game::advanceCombatMonster(residentState.data(), residentState.size(),
					encounterMonsters.data(), encounterMonsters.size(), result)) return false;
			if (result == Game::kCombatAdvanceSwap) {
				const byte moved = residentState[Data::kActingMonster];
				if (!drawMonsterRow(moved))
					return false;
				engine.getScreen()->drawText(0x10, moved + 3, _monsterRows[moved], 0, textColor, false);
				clearResults();
				if (!Game::loadAdvancedMonster(residentState.data(), residentState.size(), encounterMonsters.data(), encounterMonsters.size(), moved))
					return false;
			}
			Common::String message = Data::monsterName(residentState.data());
			message += result == Game::kCombatAdvanceSwap ? " advances!" :
				result == Game::kCombatAdvanceExpand ? " adds friends!" : " waits for opening!";
			if (!setResult(0, message))
				return false;
			if (result != Game::kCombatAdvanceWait && !refreshMonsterList())
				return false;
			g_engine->updateScreen();
			return pace(kMonsterResult);
		}
		if (action == Game::kMonsterMelee || action == Game::kMonsterRanged) {
			const bool rangedAttack = action == Game::kMonsterRanged;
			uint16 record, verbIndex;
			if (!Game::beginMonsterAttack(residentState.data(), residentState.size(), rangedAttack, record, verbIndex))
				return false;
			Common::String monsterName;
			uint nameLength = 0;
			while (nameLength < 14 && residentState[Data::kDecodedMonsterWorkBuffer + nameLength])
				++nameLength;
			while (nameLength > 1 && residentState[Data::kDecodedMonsterWorkBuffer + nameLength - 1] == ' ')
				--nameLength;
			for (uint i = 0; i < nameLength; ++i)
				monsterName += (char)residentState[Data::kDecodedMonsterWorkBuffer + i];
			Common::String targetName;
			uint targetLength = 0;
			while (targetLength < Data::kCharacterRecordSize && residentState[record + targetLength])
				targetName += (char)residentState[record + targetLength++];
			if (targetLength == Data::kCharacterRecordSize)
				return false;
			const char *verb = rangedAttack ? "shoots" : kAttackVerbs[verbIndex - 1];
			const Common::String attackMessage = monsterName + " " + verb + " " + targetName;
			if (!setResult(0, attackMessage))
				return false;
			const uint swings = residentState[Data::kAttackSwings];
			const uint hits = residentState[Data::kAttackHits];
			uint16 damage = READ_LE_UINT16(&residentState[Data::kAttackDamage]);
			Common::String summary = Common::String::format("%u time%s and ", swings, swings > 1 ? "s" : "");
			if (!damage)
				summary += "missed!";
			else
				summary += Common::String::format("hit %u time%s for %u Pt%s", hits, hits > 1 ? "s" : "", damage, damage > 1 ? "s" : "");
			if (!setResult(1, summary))
				return false;
			g_engine->updateScreen();
			if (!damage) {
				return pace(kMonsterResult);
			} else {
				if (!Game::applyMonsterAttack(residentState.data(), residentState.size(), record, damage, rangedAttack))
					return false;
				const bool fallMessageShown = residentState[record + Data::kCondition] >= Data::kUnconscious;
				if (fallMessageShown) {
					uint trimmed = targetName.size();
					while (trimmed > 1 && targetName[trimmed - 1] == ' ')
						--trimmed;
					const Common::String fall = targetName.substr(0, trimmed) +
						(residentState[record + Data::kCondition] >= Data::kTerminalCondition ? " is killed!" : " goes down!");
					if (!setResult(2, fall))
						return false;
					Game::advanceMeleeRank(residentState.data());
					if (!redrawCombatParty())
						return false;
					return playSound(6, [this, record, targetName]() {
						return finishMonsterTouch(record, targetName, true);
					});
				}
				return finishMonsterTouch(record, targetName, false);
			}
		}
	}
	return endMonster(stage == Game::kMonsterStatusSpell);
}

bool Combat::nextActor() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Game::CombatNextTurn nextTurn;
	if (!Game::selectCombatNextTurn(residentState.data(), residentState.size(), nextTurn))
		return false;
	if (nextTurn == Game::kCombatRoundDone) {
		bool finished;
		if (!Game::checkCombatFinished(residentState.data(), residentState.size(), finished))
			return false;
		if (finished)
			return finishBattle();
		return beginRound();
	}
	if (nextTurn == Game::kCombatMonsterTurn)
		return monsterTurn();
	bool canAct;
	if (!Game::beginCombatPartyTurn(residentState.data(), residentState.size(), canAct))
		return false;
	return canAct ? showCommands(true) : endTurn();
}

bool Combat::nextAreaHit() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	Game::restoreAreaHit(_targets, residentState.data());
	if (_targets.next < _targets.count) {
		uint16 record;
		const Game::AreaHit resultCode = Game::nextAreaTarget(_targets, residentState.data(), residentState.size(), record);
		if (resultCode == Game::kHitInvalid)
			return false;
		if (resultCode == Game::kHitSkipped)
			return pace(kAreaHit);
		clearResults(true);
		Common::String targetName;
		uint nameLength = 0;
		while (nameLength < 14 && residentState[record + nameLength])
			++nameLength;
		while (nameLength > 1 && residentState[record + nameLength - 1] == ' ')
			--nameLength;
		for (uint nameIndex = 0; nameIndex < nameLength; ++nameIndex)
			targetName += (char)residentState[record + nameIndex];
		Common::String result = targetName;
		if (residentState[Data::kCheckMagicResistance])
			result += " is not affected!";
		else {
			if (residentState[Data::kCheckDamageReduction] || residentState[Data::kDamageResistance])
				result += " resisted and";
			result += Common::String::format(" takes %u pts", READ_LE_UINT16(&residentState[Data::kAttackDamage]));
		}
		if (!setResult(1, result))
			return false;
		if (Game::finishAreaDamage(residentState.data(), record)) {
			const Common::String fall = targetName + (residentState[record + Data::kCondition] >= Data::kTerminalCondition ? " is killed!" : " goes down!");
			if (!setResult(2, fall))
				return false;
			Game::advanceMeleeRank(residentState.data());
			if (!redrawCombatParty())
				return false;
			return playSound(6, [this]() {
				return finishAreaTarget();
			});
		}
		return finishAreaTarget();
	}
	const Game::AreaEnd end = Game::endAreaHits(_targets, residentState.data(), residentState.size(), encounterMonsters.data(), encounterMonsters.size());
	if (end == Game::AreaEnd::invalid)
		return false;
	if (end == Game::AreaEnd::juggled && !redrawCombatParty())
		return false;
	if (end == Game::AreaEnd::removeAttacker) {
		Common::String fallen;
		uint fallenLength = 0;
		while (fallenLength < 14 && residentState[Data::kDecodedMonsterWorkBuffer + fallenLength])
			++fallenLength;
		while (fallenLength > 1 && residentState[Data::kDecodedMonsterWorkBuffer + fallenLength - 1] == ' ')
			--fallenLength;
		for (uint nameIndex = 0; nameIndex < fallenLength; ++nameIndex)
			fallen += (char)residentState[Data::kDecodedMonsterWorkBuffer + nameIndex];
		fallen += residentState[Data::kMonsterFled] ? " runs away!" : " goes down!";
		if (!setResult(2, fallen) ||
				!Game::removeCombatMonsterSlot(residentState.data(), residentState.size()) ||
				!refreshMonsterList()) return false;
		return playSound(8, [this]() {
			return refreshMonsterList() && endMonster(false);
		});
	}
	return endMonster(false);
}

bool Combat::nextConditionHit() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (_targets.next && _targets.area) {
		clearResults(true);
	}
	uint16 record;
	Game::SpecialConditionResult result;
	if (_targets.next == _targets.count) {
		Game::endConditionTargets(_targets, residentState.data());
		return endMonster(false);
	}
	if (!Game::nextConditionTarget(_targets, residentState.data(), residentState.size(), record, result))
		return false;
	const byte effect = _targets.effect;
	Common::String memberName;
	uint nameLength = 0;
	while (nameLength < 14 && residentState[record + nameLength])
		++nameLength;
	while (nameLength > 1 && residentState[record + nameLength - 1] == ' ')
		--nameLength;
	for (uint nameIndex = 0; nameIndex < nameLength; ++nameIndex)
		memberName += (char)residentState[record + nameIndex];
	memberName += result == Game::kSpecialUnaffected ? " is not affected!" :
			result == Game::kSpecialResisted ? " resisted!" :
			effect == 10 ? " turns to stone" :
			effect == 16 ? " falls asleep" :
			effect == 19 ? " dies" :
			effect == 20 ? " is eradicated!!" :
			effect == 28 ? " is silenced" : " is paralyzed";
	if (!setResult(1, memberName) || !redrawCombatParty())
		return false;
	g_engine->updateScreen();
	return pace(kConditionHit);
}

bool Combat::nextSpellHit() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	clearResults(true);
	Game::MonsterSpellResult result;
	if (!Game::strikeSpellTarget(_hits, state, residentState.size(), encounterMonsters.data(), encounterMonsters.size(), result))
		return false;
	const Game::SpellHit hit = result.hit;
	const Common::String name(result.name);
	Common::String message = name;
	if (hit.resisted)
		message += " is not affected!";
	else if (hit.status)
		message += Common::String(" is ") + kSpellEffectNames[hit.effect] + "!";
	else
		message += Common::String::format(" takes %u Pt%s", hit.points, hit.points > 1 ? "s" : "");
	if (!setResult(1, message))
		return false;
	if (hit.lethal) {
		if (result.showRemoval) {
			const Common::String removal = name + (result.fled ? " runs away!" : " goes down!");
			if (!setResult(2, removal))
				return false;
		}
		if (!drawMonsterList())
			return false;
		return playSound(8, [this, hit]() {
			return finishSpellTarget(hit);
		});
	}
	return finishSpellTarget(hit);
}

bool Combat::pace(Phase next) {
	while (pollKey()) {}
	_phase = next;
	return waitKeyboard((uint16)(g_engine->playResidentState()[Data::kCombatDelay] * 25 + 1));
}

bool Combat::redrawCombatParty() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[Data::kNormalTextColor];
	for (uint i = 0; i < 8; ++i) {
		const uint column = (i & 1) ? 0x14 : 1;
		const uint row = 0x13 + i / 2;
		if (i >= READ_LE_UINT16(&residentState[Data::kPartyCount])) {
			engine.getScreen()->clearMenu2Cells(column, row, column + 0x12, row);
			continue;
		}
		const uint slot = Data::partyRosterSlot(&residentState[0], i);
		if (slot >= 48)
			return false;
		const byte *character = residentState.data() + Data::kRoster + Data::kCharacterRecordSize * slot;
		Common::String name;
		for (uint j = 0; j < Data::kCharacterRecordSize && character[j]; ++j)
			name += (char)character[j];
		const Common::String prefix = Gfx::glyphString(i < residentState[Data::kMembersInMelee] ? 0x17 : ' ') +
			Common::String::format("%u)", i + 1);
		const Common::String label = " " + name + " ";
		engine.getScreen()->drawText(column, row, prefix, textColor, false);
		if (character[Data::kCondition])
			engine.getScreen()->drawText(column + 3, row, label, 0, textColor, false);
		else
			engine.getScreen()->drawText(column + 3, row, label, textColor, false);
		const uint hp = READ_LE_UINT16(character + Data::kHitPoints);
		const Common::String hpText = hp < 1000 ? Common::String::format("/%-3u", hp) : "/+++";
		engine.getScreen()->drawText(column + 3 + label.size(), row, hpText, textColor, false);
	}
	return true;
}

bool Combat::refreshMonsterList() {
	auto &state = g_engine->playResidentState();
	const auto &monsters = g_engine->_playState.encounterMonsters;
	return Game::loadLastVisibleMonster(state.data(), state.size(), monsters.data(), monsters.size()) && drawMonsterList();
}

bool Combat::replyToSpell(uint16 key) {
	_display = Display::none;
	auto &state = g_engine->playResidentState();
	using Game::CastOutcome;
	using Game::CombatSpellKind;
	const bool cancelled = key == 0x1b;
	const byte target = cancelled || _cast.single ? 0 : key - (_cast.kind == CombatSpellKind::offense ? 'A' : '1');
	const CastOutcome outcome = Game::resolveCombatCast(_cast, state.data(), cancelled, target);
	switch (_cast.kind) {
	case CombatSpellKind::banish:
		scripts().drawPlayStatusSeparator();
		break;
	case CombatSpellKind::offense:
		if (_cast.item || _cast.single)
			scripts().drawPlayStatusSeparator();
		if (!_cast.item && _cast.effect.selectMonster && outcome != CastOutcome::secondFailure)
			scripts().drawPlayStatusSeparator();
		break;
	case CombatSpellKind::partyTarget:
		if (!_cast.item && _cast.single && !_cast.firstOverlay)
			scripts().drawPlayStatusSeparator();
		if (outcome != CastOutcome::secondFailure && outcome != CastOutcome::itemFailed && outcome != CastOutcome::cancelItem)
			scripts().drawPlayStatusSeparator();
		break;
	case CombatSpellKind::partyWide:
		if (!cancelled && !_cast.firstOverlay)
			scripts().drawPlayStatusSeparator();
		break;
	}
	switch (outcome) {
	case CastOutcome::finish:
		return finishSpell();
	case CastOutcome::failed:
		return spellMessage(false, kCastResult);
	case CastOutcome::secondFailure:
		return spellMessage(false, kSecondFailure);
	case CastOutcome::itemFailed:
		return spellMessage(false, kItemCancelled);
	case CastOutcome::cancelItem:
		return cancelItem();
	case CastOutcome::banish:
		return beginBanish();
	case CastOutcome::offense:
		return beginOffense(target);
	case CastOutcome::partyTarget:
		return castOnParty(target);
	case CastOutcome::partyWide:
		return castOnAll();
	}
	return false;
}

bool Combat::setResult(uint line, const Common::String &text) {
	assert(line < ARRAYSIZE(_resultLines));
	_resultLines[line] = text;
	_display = Display::results;
	present();
	return _resultDrawn;
}

bool Combat::showCombatVictory() {
	auto &residentState = g_engine->playResidentState();
	if (Game::beginVictory(residentState.data())) {
		if (!g_engine->resources().loadItemRecords(residentState.data(), residentState.size()) ||
				!Game::generateVictoryItems(residentState.data(), residentState.size())) return false;
	}
	if (!Game::shareCombatExperience(residentState.data(), residentState.size()))
		return false;
	_victories = Game::recordCombatVictory(residentState.data());
	show(Display::victory);
	return playSound(3, [this]() {
		_phase = kVictory;
		return waitKeyboard(50);
	});
}

bool Combat::showCommands(bool redraw) {
	auto &residentState = g_engine->playResidentState();
	if (!activeCharacter())
		return false;
	_display = Display::commands;
	if (redraw) {
		if (!Game::preparePartyCommands(residentState.data(), residentState.size()))
			return false;
		show(Display::commands);
	}
	residentState[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	_phase = kCommand;
	return waitMonster();
}

bool Combat::showMonsterDamage() {
	if (!redrawCombatParty())
		return false;
	g_engine->updateScreen();
	return pace(kMonsterResult);
}

bool Combat::showWeaponResult() {
	g_engine->updateScreen();
	return pace(kWeaponResult);
}

bool Combat::spellMessage(bool success, Phase next) {
	_notice = success ? "* Done *" : "* Spell Failed *";
	_noticeColumn = success ? (_cast.firstOverlay ? 17 : 15) : (_cast.firstOverlay ? 12 : 14);
	_display = Display::notice;
	present();
	if (!success)
		return playSound(9, [this, next]() {
			return waitSpellResult(next);
		});
	return waitSpellResult(next);
}

bool Combat::startDialog() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	MonsterAnimationServices &monsterAnimationServices = engine.playView().monsterAnimation();
	residentState[Data::kPanelMode] = Data::kCombatPanel;
	Game::resetBattleFlags(residentState.data());
	_display = Display::frame;
	present();
	_display = Display::none;
	if (!Game::setupCombatFrontRanks(residentState.data(), residentState.size()) ||
			!Game::setupCombatMonsterSlots(residentState.data(), residentState.size(),
				encounterMonsters.data(), encounterMonsters.size()))
		return false;
	if (!Game::chooseFirstTarget(residentState.data()))
		return false;
	if (!monsterAnimationServices.drawAnimationFrame(0, 0x10, 0x0c))
		return false;
	return beginRound() && tick();
}

bool Combat::startSpell(uint16 spellId, bool item) {
	_display = Display::none;
	auto &state = g_engine->playResidentState();
	byte *caster = activeCharacter();
	if (!caster)
		return false;
	_cast = SpellAction();
	switch (Game::prepareCombatCast(_cast, state.data(), state.size(), caster, spellId, item)) {
	case Game::CastPreparation::invalid:
		return false;
	case Game::CastPreparation::unsupported:
		if (item) {
			if (!redrawCombatParty())
				return false;
		} else {
			scripts().drawPlayStatusSeparator();
		}
		return showCommands(true);
	case Game::CastPreparation::ready:
		break;
	}
	if (item && _cast.single)
		return replyToSpell(13);
	if (_cast.single) {
		_cast.first = _cast.last = 13;
	} else if (_cast.kind == Game::CombatSpellKind::offense) {
		_cast.first = 'A';
		_cast.last = (byte)('A' + _cast.available - 1);
	} else {
		_cast.first = '1';
		_cast.last = '0' + _cast.available;
	}
	_cast.input = _cast.kind == Game::CombatSpellKind::offense && !_cast.single ? kWithMonster :
		_cast.firstOverlay || item ? kPlain : kAtCursor;
	show(Display::reply);
	return waitSpellReply();
}

bool Combat::useItem(uint16 selection) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = activeCharacter();
	if (!member)
		return false;
	const bool backpack = selection >= 'A';
	const uint itemSlot = selection - (backpack ? 'A' : '1');
	byte itemSpell = 0;
	const char *message = nullptr;
	switch (Data::activateItem(state, member, backpack, itemSlot, Data::kCombatItem, itemSpell)) {
	case Data::kItemDepleted:
		return finishItem();
	case Data::kNoItemPower:
		message = "No special power";
		break;
	case Data::kNoItemCharges:
		message = "No charges";
		break;
	case Data::kItemBoosted:
		message = " Done ";
		break;
	case Data::kItemSpell: {
		byte spellError;
		const Game::ItemSpellCheck check = Game::checkCombatItemSpell(state, itemSpell, engine._mapData, spellError);
		if (check == Game::ItemSpellCheck::invalid)
			return false;
		if (check == Game::ItemSpellCheck::unavailable)
			return showCommands(true);
		if (spellError) {
			_spellError = spellError;
			_display = Display::error;
			present();
			_phase = kShowCommands;
			return waitKeyboard(50);
		}
		return startSpell(itemSpell, true);
	}
	}
	if (message) {
		_notice = Common::String("* ") + message + " *";
		_noticeColumn = (40 - _notice.size()) / 2;
		show(Display::notice);
		_phase = kItemResult;
		return waitKeyboard(50);
	}
	return finishItem();
}

bool Combat::waitSpellReply() {
	_phase = kSpellReply;
	if (_cast.input == kWithMonster)
		return waitMonster();
	return _cast.input == kAtCursor ? waitCursor(38, 15) : waitKey();
}

bool Combat::waitSpellResult(Phase next) {
	g_engine->updateScreen();
	_phase = next;
	return waitKeyboard(50);
}

bool Combat::weaponAttack(byte target) {
	_display = Display::none;
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const uint index = residentState[Data::kActingPartyMember];
	const uint slot = Data::partyRosterSlot(&residentState[0], index);
	byte *character = residentState.data() + Data::kRoster + slot * Data::kCharacterRecordSize;
	Common::String name;
	for (uint i = 0; i < Data::kCharacterRecordSize && character[i]; ++i)
		name += (char)character[i];
	const bool ranged = residentState[Data::kRangedAttack] != 0;
	if (!Game::rollPartyWeaponAttack(residentState.data(), residentState.size(),
			encounterMonsters.data(), encounterMonsters.size(), target, ranged)) return false;
	clearResults();
	uint trimmed = name.size();
	while (trimmed > 1 && name[trimmed - 1] == ' ')
		--trimmed;
	Common::String monsterName = Data::monsterName(residentState.data());
	_attacker = name.substr(0, trimmed);
	_defender = monsterName;
	_hitKind = residentState[Data::kWeaponHitKind];
	_ranged = ranged;
	const bool immune = Game::isWeaponImmune(residentState.data(), character);
	const uint16 damage = READ_LE_UINT16(&residentState[Data::kAttackDamage]);
	Common::String summary;
	if (immune)
		summary = monsterName + " is not affected!";
	else {
		const uint swings = residentState[Data::kAttackSwings], hits = residentState[Data::kAttackHits];
		summary = Common::String::format("%u time%s and ", swings, swings > 1 ? "s" : "");
		if (!damage)
			summary += "missed!";
		else
			summary += Common::String::format("hit %u time%s for %u Pt%s", hits, hits > 1 ? "s" : "", damage, damage > 1 ? "s" : "");
	}
	if (!setResult(1, summary))
		return false;
	if (!immune && damage) {
		bool lethal;
		if (!Game::applyCombatMonsterDamage(residentState.data(), residentState.size(), lethal))
			return false;
		if (lethal) {
			if (!Game::addCombatMonsterRewards(residentState.data(), residentState.size()))
				return false;
			if (!residentState[Data::kMonsterRemovalPending]) {
				const Common::String fall = monsterName + " goes down!";
				if (!setResult(2, fall))
					return false;
			}
			if (!Game::removeCombatMonsterSlot(residentState.data(), residentState.size()) ||
					!refreshMonsterList()) return false;
			return playSound(8, [this]() {
				auto &state = g_engine->playResidentState();
				return Game::finishCombatReserveDeath(state.data(), state.size()) && refreshMonsterList() && showWeaponResult();
			});
		}
		if (!refreshMonsterList())
			return false;
	}
	return showWeaponResult();
}

} // namespace Views
} // namespace MM2
} // namespace MM
