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
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "common/endian.h"
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/game/combat_rules.h"
#include "mm/mm2/game/combat_spells.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/monster_touch.h"
#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/combat.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/text_entry.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Combat::run() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	MonsterAnimationServices &monsterAnimationServices = *engine.play()._monsterAnimationServices;
	beginDialog();
	_previousMode = MetaEngine::getKeybindingMode();
	MetaEngine::setKeybindingMode(KBMODE_COMBAT);
	residentState[0x3ce] = 2;
	residentState[0x54a6] = 0;
	residentState[0x9fcc] = 0;
	engine.clearMenu2Cells(1, 1, 0x26, 0x11);
	const byte border = residentState[0x33e];
	engine.drawTextHorizontalBorder(0, 0x27, 0x0e, border);
	engine.drawTextVerticalBorder(0, 0x0e, 0x0f, border);
	engine.drawTextHorizontalBorder(0x0f, 0x27, 2, border);
	engine.drawText(0, 0x10, Gfx::glyphString(0x0b), border, false);
	engine.drawText(0x27, 0x10, Gfx::glyphString(0x0b), border, false);
	engine.drawText(0x27, 9, Gfx::glyphString(0x0b), border, false);
	engine.drawText(0x1b, 0, Gfx::glyphString(5), border, false);
	engine.drawText(0x10, 1, "D-Delay P-Prot Q-Quick", residentState[0x346], false);
	const byte frameColor = residentState[0x345];
	engine.drawText(1, 1, Gfx::glyphString(0x10), frameColor, false);
	engine.drawText(0x0e, 1, Gfx::glyphString(0x11), frameColor, false);
	engine.drawText(1, 0x0d, Gfx::glyphString(0x12), frameColor, false);
	engine.drawText(0x0e, 0x0d, Gfx::glyphString(0x13), frameColor, false);
	for (uint column = 2; column < 0x0e; ++column) {
		engine.drawText(column, 1, Gfx::glyphString(0x0e), frameColor, false);
		engine.drawText(column, 0x0d, Gfx::glyphString(0x0f), frameColor, false);
	}
	for (uint row = 2; row < 0x0d; ++row) {
		engine.drawText(1, row, Gfx::glyphString(0x14), frameColor, false);
		engine.drawText(0x0e, row, Gfx::glyphString(0x15), frameColor, false);
	}
	if (!Game::setupCombatFrontRanks(residentState.data(), residentState.size()) ||
			!Game::setupCombatMonsterSlots(residentState.data(), residentState.size(),
				encounterMonsters.data(), encounterMonsters.size()))
		return false;
	{
		ResidentRandom rng(READ_LE_UINT16(&residentState[0x4a14]));
		uint16 first;
		const bool valid = rng.range(1, READ_LE_UINT16(&residentState[0x426]), first);
		WRITE_LE_UINT16(&residentState[0x4a14], rng.seed());
		if (!valid) return false;
		residentState[0x9fcf] = byte(first - 1);
	}
	if (!monsterAnimationServices.drawAnimationFrame(0, 0x10, 0x0c)) return false;
	return beginRound() && tick();
}

bool Combat::drawMonsterRow(uint i) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[0x346];
	static const char *const statusNames[] = {"Enca", "Mdls", "Held", "Aslp", "Afrd", "Weak", "Siln", "Hurt"};
	if (i >= residentState[0x508]) {
		engine.clearMenu2Cells(0x10, i + 3, 0x26, i + 3);
		return true;
	}
	const uint id = residentState[0x9680 + i];
	if (!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
			residentState.data(), residentState.size())) return false;
	const byte *name = residentState.data() + 0x9e0e;
	uint length = 0;
	while (length < 16 && name[length]) ++length;
	if (length == 16) --length;
	uint trimmed = length;
	while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
	Common::String text;
	if (i == 10) {
		const byte reserve = residentState[0x508] - 10;
		text = Common::String::format("+%u ", reserve);
		for (uint n = 0; n < trimmed; ++n) text += char(name[n]);
		if (reserve != 1) {
			if (!trimmed) return false;
			if (name[trimmed - 1] != 's') text += 's';
		}
		text += ' ';
	} else {
		text += char(i < residentState[0x9fc5] ? 0x17 : ' ');
		text += char('A' + i);
		text += ") ";
		const byte status = residentState[0x9f86 + i];
		const uint printed = status ? trimmed : length;
		for (uint n = 0; n < printed; ++n) text += char(name[n]);
		if (!status) {
			text += "     ";
		} else {
			for (uint n = trimmed; n < 14; ++n) text += '.';
			text += '/';
			byte bits = status;
			uint index = 0;
			while (bits < 0x80) { bits <<= 1; ++index; }
			text += statusNames[MIN<uint>(index, 7)];
		}
	}
	_monsterRows[i] = text;
	engine.drawText(0x10, i + 3, text, textColor, false);
	return true;
}

bool Combat::redrawCombatMonsters() {
	for (uint i = 0; i < 11; ++i)
		if (!drawMonsterRow(i)) return false;
	return true;
}

bool Combat::redrawCombatParty() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	for (uint i = 0; i < 8; ++i) {
		const uint column = (i & 1) ? 0x14 : 1;
		const uint row = 0x13 + i / 2;
		if (i >= READ_LE_UINT16(&residentState[0x426])) {
			engine.clearMenu2Cells(column, row, column + 0x12, row);
			continue;
		}
		const uint slot = READ_LE_UINT16(&residentState[0x416 + 2 * i]);
		if (slot >= 48) return false;
		const byte *character = residentState.data() + 0x7e20 + 0x82 * slot;
		Common::String name;
		for (uint j = 0; j < 0x82 && character[j]; ++j) name += char(character[j]);
		const Common::String prefix = Gfx::glyphString(i < residentState[0x549d] ? 0x17 : ' ') +
			Common::String::format("%u)", i + 1);
		const Common::String label = " " + name + " ";
		engine.drawText(column, row, prefix, textColor, false);
		if (character[0x26])
			engine.drawText(column + 3, row, label, 0, textColor, false);
		else
			engine.drawText(column + 3, row, label, textColor, false);
		const uint hp = READ_LE_UINT16(character + 0x5e);
		const Common::String hpText = hp < 1000 ? Common::String::format("/%-3u", hp) : "/+++";
		engine.drawText(column + 3 + label.size(), row, hpText, textColor, false);
	}
	return true;
}

bool Combat::applySpellMonsters(byte count, byte first, byte kind, const Common::String &casterName, bool monster) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	const byte textColor = residentState[0x346];
	if (state[0x508] < count) count = state[0x508];
	const byte end = state[0x9fca] ? 11 : 10;
	if (state[0x9fc3] == 2) state[0x9fc3] = 0;
	else {
		engine.clearMenu2Cells(1, 15, 38, 17);
		const Common::String message = casterName + " casts a spell:";
		if (!engine.drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
	}
	_hits.count = count;
	_hits.first = first;
	_hits.kind = kind;
	_hits.end = end;
	_hits.monster = monster;
	_hits.damage = READ_LE_UINT16(state + 0x9fc6);
	_hits.mode = state[0x9fc3];
	return nextSpellHit();
}

bool Combat::nextSpellHit() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[0x346];
	byte &first = _hits.first;
	const byte kind = _hits.kind;
	static const char *const effects[] = {"silenced", "weakened", "frightened", "slept", "held", "mindless", "encased", "killed", "disintegrated"};
	static const byte masks[] = {2, 4, 8, 16, 32, 64, 128};
	if (first > 10) return false;
	engine.clearMenu2Cells(1, 16, 38, 17);
	state[0x9fce] = first;
	const uint id = state[0x9680 + first];
	if ((id + 1) * 26 > encounterMonsters.size() ||
			!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26, state, residentState.size())) return false;
	bool resisted = false;
	ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
	auto roll = [&](uint16 low, uint16 high, uint16 &value) {
		const bool valid = rng.range(low, high, value);
		WRITE_LE_UINT16(state + 0x4a14, rng.seed());
		return valid;
	};
	uint16 value;
	const uint16 caster = READ_LE_UINT16(state + 0x5dd6);
	if (caster > 0xff8e) return false;
	if (!state[0x9fc0]) {
		if (state[0x9e31]) {
			if (!roll(state[caster + 0x71], 90, value)) return false;
			resisted = byte(value) < state[0x9e31];
		}
		if (!resisted && kind) resisted = state[0x9e35 + kind] != 0;
		if (!resisted) {
			if (!roll(1, 191, value)) return false;
			if (byte(value) <= state[0x9680 + first]) {
				if (!state[0x9fc3]) WRITE_LE_UINT16(state + 0x9fc6, READ_LE_UINT16(state + 0x9fc6) >> 1);
				else if (state[0x9fc3] == 1) {
					if (state[0x9fc2] < 9) resisted = true;
					else { WRITE_LE_UINT16(state + 0x9fc6, 50); state[0x9fc3] = 0; }
				}
			}
		}
	}
	if (!resisted && !state[0x9fc3] && !READ_LE_UINT16(state + 0x9fc6)) resisted = true;
	Common::String name;
	uint length = 0;
	while (length < 14 && state[0x9e0e + length]) ++length;
	while (length > 1 && state[0x9e0e + length - 1] == ' ') --length;
	for (uint i = 0; i < length; ++i) name += char(state[0x9e0e + i]);
	Common::String message = name;
	bool death = false;
	if (resisted) message += " is not affected!";
	else if (!state[0x9fc3]) {
		const uint16 points = READ_LE_UINT16(state + 0x9fc6);
		message += Common::String::format(" takes %u Pt%s", points, points > 1 ? "s" : "");
		WRITE_LE_UINT16(state + 0x9fd4, points);
		if (!Game::applyCombatMonsterDamage(state, residentState.size(), death)) return false;
	} else {
		const byte effect = --state[0x9fc2];
		if (effect >= ARRAYSIZE(effects)) return false;
		message += Common::String(" is ") + effects[effect] + "!";
		if (effect < 7) state[0x9f86 + first] |= masks[effect];
		else { state[0x9fcc] = 1; death = true; }
		++state[0x9fc2];
	}
	if (!engine.drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0)) return false;
	if (death) {
		if (!Game::addCombatMonsterRewards(state, residentState.size())) return false;
		if (!state[0x9fcc]) {
			const Common::String removal = name + (state[0x54a6] ? " runs away!" : " goes down!");
			if (!engine.drawPlayWrappedText(removal.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
		}
		if (!Game::removeCombatMonsterSlot(state, residentState.size()) || !redrawCombatMonsters()) return false;
		return playSound(8, [this]() {
			auto &resident = g_engine->playResidentState();
			if (!Game::finishCombatReserveDeath(resident.data(), resident.size(), !resident[0x9fc3])) return false;
			resident[0x9fcc] = 0;
			--_hits.first;
			return finishSpellTarget(false);
		});
	}
	return finishSpellTarget(resisted);
}

bool Combat::finishSpellTarget(bool resisted) {
	byte *state = g_engine->playResidentState().data();
	if (!resisted && !redrawCombatMonsters()) return false;
	WRITE_LE_UINT16(state + 0x9fc6, _hits.damage);
	state[0x9fc3] = _hits.mode;
	--_hits.count;
	++_hits.first;
	g_engine->updateScreen();
	return pace(kSpellHit);
}

bool Combat::finishSpellHit() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (_hits.count && _hits.first != _hits.end && _hits.first < residentState[0x508]) return nextSpellHit();
	residentState[0x9fca] = 0;
	residentState[0x9fce] = 0;
	return _hits.monster ? endMonster(true) : finishOffense();
}

bool Combat::pace(Phase next) {
	while (pollKey()) {}
	_phase = next;
	return waitKeyboard(uint16(g_engine->playResidentState()[0x3d3] * 25 + 1));
}

bool Combat::showCombatVictory() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	residentState[0x509] = 1;
	residentState[0x434] = 0;
	if (residentState[0x5494] || residentState[0x5497]) {
		if (!g_engine->resources().loadItemRecords(residentState.data(), residentState.size()) ||
				!Game::generateVictoryItems(residentState.data(), residentState.size())) return false;
	}
	if (!Game::shareCombatExperience(residentState.data(), residentState.size())) return false;
	engine.clearMenu2Cells(0x10, 3, 0x26, 0x0d);
	for (uint column = 0x10; column <= 0x26; ++column) {
		engine.drawText(column, 4, Gfx::glyphString(5), residentState[0x341], false);
		engine.drawText(column, 0x0c, Gfx::glyphString(5), residentState[0x341], false);
	}
	engine.drawText(0x18, 5, "Victory!", textColor, false);
	engine.drawText(0x10, 7, "Your party has won its", textColor, false);
	const uint16 counter = READ_LE_UINT16(&residentState[0x410]) + 1;
	WRITE_LE_UINT16(&residentState[0x410], counter);
	const int remainder = int16(counter) % 10;
	const char *suffix = remainder == 1 && counter != 11 ? "st" :
		remainder == 2 && counter != 12 ? "nd" : remainder == 3 && counter != 13 ? "rd" : "th";
	engine.drawText(0x16, 8, Common::String::format("%u%s battle.", counter, suffix), textColor, false);
	engine.drawText(0x10, 10, "Each survivor receives", textColor, false);
	const uint32 experience = READ_LE_UINT32(&residentState[0xfbe]);
	engine.drawText(0x10, 11, Common::String::format("%u experience p%s", experience,
		experience < 100000 ? "oints" : "ts"), textColor, false);
	g_engine->updateScreen();
	return playSound(3, [this]() { _phase = kVictory; return waitKeyboard(50); });
}

bool Combat::finishBattle() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (!residentState[0x508]) return showCombatVictory();
	if ((residentState[0x547e] || residentState[0x9fc8]) &&
			!Game::applyPartyRetreat(residentState.data(), residentState.size())) return false;
	return leave();
}

bool Combat::leave() {
	MetaEngine::setKeybindingMode(_previousMode);
	return endDialog();
}

bool Combat::beginRound() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (!Game::beginCombatRound(residentState.data(), residentState.size()) ||
			!redrawCombatMonsters() || !redrawCombatParty()) return false;
	g_engine->updateScreen();
	_phase = kNextActor;
	return waitTicks(0);
}

bool Combat::nextActor() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Game::CombatNextTurn nextTurn;
	if (!Game::selectCombatNextTurn(residentState.data(), residentState.size(), nextTurn))
		return false;
	if (nextTurn == Game::kCombatRoundDone) {
		bool finished;
		if (!Game::checkCombatFinished(residentState.data(), residentState.size(), finished)) return false;
		if (finished) return finishBattle();
		return beginRound();
	}
	if (nextTurn == Game::kCombatMonsterTurn) return monsterTurn();
	bool canAct;
	if (!Game::beginCombatPartyTurn(residentState.data(), residentState.size(), canAct)) return false;
	return canAct ? showCommands(true) : endTurn();
}

bool Combat::endTurn() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	bool finished;
	if (!Game::checkCombatFinished(residentState.data(), residentState.size(), finished) || engine.shouldQuit()) return false;
	if (finished) return finishBattle();
	_phase = kNextActor;
	return waitTicks(0);
}

bool Combat::monsterTurn() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[0x346];
	Game::CombatMonsterTurnStage stage;
	if (!Game::beginCombatMonsterTurn(residentState.data(), residentState.size(),
			encounterMonsters.data(), encounterMonsters.size(), stage)) return false;
	engine.clearMenu2Cells(1, 15, 38, 17);
	if (stage == Game::kMonsterStatusSpell) {
		static const uint16 encaseDamage[] = {10, 20, 40, 80};
		static const byte encaseKind[] = {6, 5, 4, 5};
		byte effect = residentState[0x9fc9];
		if (effect) --effect;
		if (effect >= ARRAYSIZE(encaseDamage)) return false;
		residentState[0x9fc3] = 2;
		WRITE_LE_UINT16(&residentState[0x9fc6], encaseDamage[effect]);
		return applySpellMonsters(1, residentState[0x9fd0], encaseKind[effect], Common::String(), true);
	}
	if (stage == Game::kMonsterFlee) {
		residentState[0x54a6] = 1;
		if (!residentState[0x9fcc]) {
			Common::String name;
			uint length = 0;
			while (length < 14 && residentState[0x9e0e + length]) ++length;
			while (length > 1 && residentState[0x9e0e + length - 1] == ' ') --length;
			for (uint i = 0; i < length; ++i) name += char(residentState[0x9e0e + i]);
			name += " runs away!";
			if (!engine.drawPlayWrappedText(name.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
		}
		if (!Game::removeCombatMonsterSlot(residentState.data(), residentState.size()) ||
				!redrawCombatMonsters()) return false;
		return playSound(8, [this]() {
			g_engine->playResidentState()[0x54a6] = 0;
			g_engine->updateScreen();
			return pauseMonster();
		});
	}
	if (stage == Game::kMonsterChooseAction) {
		const byte index = residentState[0x9fd0];
		engine.drawText(0x10, index + 3, _monsterRows[index], 0, textColor, false);
		residentState[0x9fcc] = 1;
		Game::CombatMonsterAction action;
		if (!Game::chooseMonsterAction(residentState.data(), residentState.size(), action))
			return false;
		if (action == Game::kMonsterSpecial) {
			const byte effect = residentState[0x9e24];
			const bool area = effect < 2 || (effect >= 3 && effect <= 9) || effect == 14 || effect == 17 ||
				effect == 18 || effect == 22 || effect == 24 || effect == 26 || effect == 29 || effect == 31;
			if (Game::isMonsterSpellBlocked(effect, residentState[0x9f86 + index],
					residentState[0x59c8])) {
				engine.clearMenu2Cells(1, 15, 38, 17);
				if (!engine.drawPlayWrappedText("*** Spell Failed ***", 0, 0, 39, 24, 15, 16, 0, textColor, 0)) return false;
				return playSound(9, [this]() { g_engine->updateScreen(); return pauseMonster(); });
			} else if (area || effect == 2 || (effect >= 10 && effect <= 13) || effect == 15 || effect == 16 ||
					effect == 19 || effect == 20 || effect == 21 || effect == 23 || effect == 25 ||
					effect == 27 || effect == 28 || effect == 30) {
				engine.clearMenu2Cells(1, 15, 38, 17);
				const byte *name = residentState.data() + 0x9e0e;
				uint length = 0;
				while (length < 14 && name[length]) ++length;
				while (length > 1 && name[length - 1] == ' ') --length;
				Common::String message;
				for (uint i = 0; i < length; ++i) message += char(name[i]);
				static const char *const areaNames[] = {"sprays poison", "sprays acid", "", "breathes fire",
					"breathes lightning", "breathes cold", "breathes energy", "breathes gas", "breathes acid"};
				if (area) {
					const char *areaName = effect <= 8 ? areaNames[effect] : effect == 9 ? "explodes" : effect == 14 ? "juggles party" : effect == 17 ? "lightning bolts" :
						effect == 18 ? "fireballs" : effect == 22 ? "dancing sword" : effect == 24 ? "and invokes power" :
						effect == 26 ? "inferno" : effect == 29 ? "frenzies" : "swarms";
					message += effect >= 15 && effect <= 30 && effect != 29 ? " casts " : " ";
					message += areaName;
					message += '!';
				} else message += effect == 2 ? " casts a curse!" : effect == 10 ? " gazes!" :
					effect == 11 ? " drains magic!" : effect == 12 ? " drains spell level!" :
					effect == 13 ? " vaporizes valuables!" : effect == 15 ? " casts energy blast!" : effect == 16 ? " casts sleep!" :
					effect == 19 ? " casts fingers of death!" : effect == 20 ? " casts disintegrate!" :
					effect == 21 ? " casts super shock!" : effect == 23 ? " casts incinerate!" :
					effect == 25 ? " casts implosion!" : effect == 27 ? " casts pain!" :
					effect == 28 ? " casts silence!" : " casts paralyze!";
				if (!engine.drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
				if (effect == 2 || (effect >= 11 && effect <= 13)) {
					const bool applied = effect == 2 ? Game::applyMonsterCurse(residentState.data(), residentState.size()) :
						Game::applyPartySpecial(residentState.data(), residentState.size());
					if (!applied) return false;
				} else if (area || effect == 15 || effect == 21 || effect == 23 || effect == 25 || effect == 27) {
					if (!Game::prepareMonsterSpecial(residentState.data(), residentState.size(), effect)) return false;
					byte juggleCount = 0;
					if (effect == 14) {
						ResidentRandom juggleRng(READ_LE_UINT16(&residentState[0x4a14]));
						uint16 roll;
						if (!juggleRng.range(1, 8, roll)) return false;
						WRITE_LE_UINT16(&residentState[0x4a14], juggleRng.seed());
						juggleCount = byte(roll);
					}
					if (effect == 9) {
						WRITE_LE_UINT16(&residentState[0x9fd4],
							(READ_LE_UINT16(&residentState[0x9faa + index * 2]) >> 1) + 1);
					} else if (effect == 29) {
						if (!Game::rollFrenzyDamage(residentState.data(), residentState.size())) return false;
					} else if (effect == 25) WRITE_LE_UINT16(&residentState[0x9fd4], 1000);
					else if (effect == 27) {
						ResidentRandom damageRng(READ_LE_UINT16(&residentState[0x4a14]));
						uint16 roll;
						if (!damageRng.range(1, 15, roll)) return false;
						WRITE_LE_UINT16(&residentState[0x4a14], damageRng.seed());
						WRITE_LE_UINT16(&residentState[0x9fd4], roll + 1);
					} else if ((!area || effect == 14 || effect == 17 || effect == 18 || effect == 22 || effect == 26) &&
							!Game::rollSpecialDamage(residentState.data(), residentState.size(),
							effect == 14 ? 3 : effect == 15 || effect == 17 || effect == 18 ? 6 : effect == 22 ? 12 : effect == 26 ? 20 : effect == 21 ? 40 : 50)) return false;
					_targets = PartyTargets();
					_targets.effect = effect;
					_targets.area = area;
					_targets.juggle = juggleCount;
					_targets.damage = READ_LE_UINT16(&residentState[0x9fd4]);
					_targets.savedTarget = residentState[0x9fcf];
					_targets.reduction = residentState[0x54ac];
					_targets.magic = residentState[0x54a8];
					_targets.resistance = residentState[0x54ad];
					_targets.count = 1;
					if (area) {
						if (!Game::selectSpecialArea(residentState.data(), residentState.size(), _targets.members, _targets.count)) return false;
					} else {
						if (!Game::selectRandomPartyTarget(residentState.data(), residentState.size())) return false;
						_targets.members[0] = residentState[0x9fcf];
					}
					return nextAreaHit();
				} else {
					if (!Game::prepareMonsterSpecial(residentState.data(), residentState.size(), effect)) return false;
					_targets = PartyTargets();
					_targets.effect = effect;
					_targets.resistance = residentState[0x54ad];
					_targets.mask = effect == 10 ? 0x82 : effect == 16 ? 0x10 : effect == 19 ? 0x81 :
						effect == 20 ? 0xff : effect == 28 ? 2 : 0x20;
					_targets.savedTarget = residentState[0x9fcf];
					if (residentState[0x426] > 8) return false;
					_targets.area = effect != 19 && effect != 20;
					_targets.count = _targets.area ? residentState[0x426] : 1;
					if (!_targets.area && !Game::selectSpecialTarget(residentState.data(), residentState.size())) return false;
					for (byte i = 0; i < _targets.count; ++i) _targets.members[i] = _targets.area ? i : residentState[0x9fcf];
					return nextConditionHit();
				}
				if (effect >= 11 && effect <= 13) {
					g_engine->updateScreen();
					return pauseMonster();
				}
			} else {
				return false;
			}
		}
		if (action == Game::kMonsterAdvance) {
			engine.clearMenu2Cells(1, 15, 38, 17);
			Game::CombatAdvanceResult result;
			if (!Game::advanceCombatMonster(residentState.data(), residentState.size(),
					encounterMonsters.data(), encounterMonsters.size(), result)) return false;
			if (result == Game::kCombatAdvanceSwap) {
				const byte moved = residentState[0x9fd0];
				if (!drawMonsterRow(moved)) return false;
				engine.drawText(0x10, moved + 3, _monsterRows[moved], 0, textColor, false);
				residentState[0x9fcc] = 1;
				engine.clearMenu2Cells(1, 15, 38, 17);
				const byte id = residentState[0x9680 + moved];
				if (!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
						residentState.data(), residentState.size())) return false;
			}
			const byte *name = residentState.data() + 0x9e0e;
			uint length = 0;
			while (length < 14 && name[length]) ++length;
			while (length > 1 && name[length - 1] == ' ') --length;
			Common::String message;
			for (uint i = 0; i < length; ++i) message += char(name[i]);
			message += result == Game::kCombatAdvanceSwap ? " advances!" :
				result == Game::kCombatAdvanceExpand ? " adds friends!" : " waits for opening!";
			if (!engine.drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
			if (result != Game::kCombatAdvanceWait && !redrawCombatMonsters()) return false;
			g_engine->updateScreen();
			return pauseMonster();
		}
		if (action == Game::kMonsterMelee || action == Game::kMonsterRanged) {
			const bool rangedAttack = action == Game::kMonsterRanged;
			residentState[0x54a4] = rangedAttack;
			if (rangedAttack && !Game::selectRandomPartyTarget(residentState.data(), residentState.size()))
				return false;
			residentState[0x9fc3] = 0;
			if ((!rangedAttack && !Game::selectCombatMeleeTarget(residentState.data(), residentState.size())) ||
					!Game::rollMonsterWeaponAttack(residentState.data(), residentState.size()))
				return false;
			const uint target = residentState[0x9fcf];
			const uint16 slot = READ_LE_UINT16(&residentState[0x416 + target * 2]);
			if (slot >= 48) return false;
			const uint16 record = 0x7e20 + slot * 0x82;
			Common::String monsterName;
			uint nameLength = 0;
			while (nameLength < 14 && residentState[0x9e0e + nameLength]) ++nameLength;
			while (nameLength > 1 && residentState[0x9e0e + nameLength - 1] == ' ') --nameLength;
			for (uint i = 0; i < nameLength; ++i) monsterName += char(residentState[0x9e0e + i]);
			Common::String targetName;
			uint targetLength = 0;
			while (targetLength < 0x82 && residentState[record + targetLength])
				targetName += char(residentState[record + targetLength++]);
			if (targetLength == 0x82) return false;
			static const char *const verbs[] = {"attacks", "fights", "charges", "battles",
				"thrusts at", "slashes at", "strikes at", "engages"};
			const char *verb = "shoots";
			if (!rangedAttack) {
				ResidentRandom verbRng(READ_LE_UINT16(&residentState[0x4a14]));
				uint16 verbIndex;
				const bool validVerb = verbRng.range(1, 8, verbIndex);
				WRITE_LE_UINT16(&residentState[0x4a14], verbRng.seed());
				if (!validVerb) return false;
				verb = verbs[verbIndex - 1];
			}
			const Common::String attackMessage = monsterName + " " + verb + " " + targetName;
			if (!engine.drawPlayWrappedText(attackMessage.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
			const uint swings = residentState[0x549c];
			const uint hits = residentState[0x549a];
			uint16 damage = READ_LE_UINT16(&residentState[0x9fd4]);
			Common::String summary = Common::String::format("%u time%s and ", swings, swings > 1 ? "s" : "");
			if (!damage) summary += "missed!";
			else summary += Common::String::format("hit %u time%s for %u Pt%s", hits, hits > 1 ? "s" : "", damage, damage > 1 ? "s" : "");
			if (!engine.drawPlayWrappedText(summary.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0)) return false;
			g_engine->updateScreen();
			if (!damage) {
				return pauseMonster();
			} else {
				residentState[0x9fd1] = 0;
				if (residentState[0x3e6]) damage >>= 1;
				if (!rangedAttack && residentState[0x3e5]) damage >>= 1;
				WRITE_LE_UINT16(&residentState[0x9fd4], damage);
				byte reduction = 0, magic = 0, resistance = 0xff;
				if (!Game::applyCharacterDamage(residentState.data(), residentState.size(),
						record, damage, reduction, magic, resistance)) return false;
				const bool fallMessageShown = residentState[record + 0x26] >= 0x40;
				if (fallMessageShown) {
					uint trimmed = targetName.size();
					while (trimmed > 1 && targetName[trimmed - 1] == ' ') --trimmed;
					const Common::String fall = targetName.substr(0, trimmed) +
						(residentState[record + 0x26] >= 0x80 ? " is killed!" : " goes down!");
					if (!engine.drawPlayWrappedText(fall.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
					if (residentState[0x549d] < residentState[0x508]) ++residentState[0x549d];
					if (!redrawCombatParty()) return false;
					return playSound(6, [this, record, targetName]() { return finishMonsterTouch(record, targetName, true); });
				}
				return finishMonsterTouch(record, targetName, false);
			}
		}
	}
	return endMonster(stage == Game::kMonsterStatusSpell);
}

bool Combat::finishMonsterTouch(uint16 record, const Common::String &targetName, bool fallMessageShown) {
	auto &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	bool touch;
	if (!Game::checkCombatMonsterTouch(residentState.data(), residentState.size(), record, touch))
		return false;
	if (touch) {
		bool applied;
		const byte effect = residentState[0x9e27];
		const bool theft = effect == 1 || effect == 2 || (effect >= 15 && effect <= 19);
		const bool drain = effect >= 20 && effect <= 27;
		const bool item = effect == 13 || effect == 14 || effect == 28;
		const bool resolved = theft ?
			Game::resolveTheftTouch(residentState.data(), residentState.size(), record, applied) :
			drain ? Game::resolveDrainTouch(residentState.data(), residentState.size(), record, applied) :
			item ? Game::resolveItemTouch(residentState.data(), residentState.size(), record, applied) :
			Game::resolveStatusTouch(residentState.data(), residentState.size(), record, applied);
		if (!resolved)
			return false;
		if (applied && !fallMessageShown) {
			static const char *const messages[] = {"is poisoned", "is diseased", "falls asleep",
				"is cursed", "is silenced", "is paralyzed", "collapses"};
			uint trimmed = targetName.size();
			while (trimmed > 1 && targetName[trimmed - 1] == ' ') --trimmed;
			static const char *const theftMessages[] = {"lost food", "lost all food", "lost all gold", "lost all gems", "lost valuables"};
			const char *effectMessage = effect == 1 ? "lost gold" : effect == 2 ? "lost gems" :
				 theft ? theftMessages[effect - 15] : drain ? (effect <= 21 ? "is aged" :
				 effect <= 24 ? "lost statistics" : effect <= 26 ? "lost level" : "lost experience") :
				 item ? (effect == 13 ? "lost item" : effect == 14 ? "lost backpack" : "items scrambled") :
				 effect == 29 ? "lost spell points" :
				 effect == 30 ? "is assassinated" : messages[effect - 3];
			const Common::String message = targetName.substr(0, trimmed) + " " + effectMessage + "!";
			if (!g_engine->drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
		}
		if (!redrawCombatParty()) return false;
		return playSound(9, [this]() { return showMonsterDamage(); });
	}
	return showMonsterDamage();
}

bool Combat::showMonsterDamage() {
	if (!redrawCombatParty()) return false;
	g_engine->updateScreen();
	return pauseMonster();
}

bool Combat::nextAreaHit() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[0x346];
	if (_targets.restore) {
		WRITE_LE_UINT16(&residentState[0x9fd4], _targets.damage);
		if (_targets.area) {
			residentState[0x54ac] = _targets.reduction;
			residentState[0x54a8] = _targets.magic;
			residentState[0x54ad] = _targets.resistance;
		}
		_targets.restore = false;
	}
	if (_targets.next < _targets.count) {
		const byte target = _targets.members[_targets.next++];
		residentState[0x9fcf] = target;
		if (target >= 8) return false;
		if (_targets.area && target >= residentState[0x426]) return pace(kAreaHit);
		const uint16 slot = READ_LE_UINT16(&residentState[0x416 + residentState[0x9fcf] * 2]);
		if (slot >= 48) return false;
		const uint16 record = 0x7e20 + slot * 0x82;
		if (_targets.area && residentState[record + 0x26] >= 0x80) return pace(kAreaHit);
		uint16 damage = _targets.damage;
		if (residentState[0x3e6]) damage >>= 1;
		if (!residentState[0x54a4] && residentState[0x3e5]) damage >>= 1;
		WRITE_LE_UINT16(&residentState[0x9fd4], damage);
		if (!Game::applyCharacterDamage(residentState.data(), residentState.size(),
				record, damage, residentState[0x54ac], residentState[0x54a8], residentState[0x54ad])) return false;
		engine.clearMenu2Cells(1, 16, 38, 17);
		Common::String targetName;
		uint nameLength = 0;
		while (nameLength < 14 && residentState[record + nameLength]) ++nameLength;
		while (nameLength > 1 && residentState[record + nameLength - 1] == ' ') --nameLength;
		for (uint nameIndex = 0; nameIndex < nameLength; ++nameIndex) targetName += char(residentState[record + nameIndex]);
		Common::String result = targetName;
		if (residentState[0x54a8]) result += " is not affected!";
		else {
			if (residentState[0x54ac] || residentState[0x54ad]) result += " resisted and";
			result += Common::String::format(" takes %u pts", READ_LE_UINT16(&residentState[0x9fd4]));
		}
		if (!engine.drawPlayWrappedText(result.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0)) return false;
		residentState[0x9fd1] = 1;
		if (residentState[record + 0x26] >= 0x40) {
			const Common::String fall = targetName + (residentState[record + 0x26] >= 0x80 ? " is killed!" : " goes down!");
			if (!engine.drawPlayWrappedText(fall.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
			if (residentState[0x549d] < residentState[0x508]) ++residentState[0x549d];
			if (!redrawCombatParty()) return false;
			return playSound(6, [this]() { return finishAreaTarget(); });
		}
		return finishAreaTarget();
	}
	const byte effect = _targets.effect;
	residentState[0x9fcf] = _targets.savedTarget;
	if (effect == 14 && (!Game::juggleCombatParty(residentState.data(), residentState.size(), _targets.juggle) ||
			!redrawCombatParty())) return false;
	if (effect == 9 || effect == 29) {
		residentState[0x9fce] = residentState[0x9fd0];
		residentState[0x9fcc] = 0;
		if (!Game::addCombatMonsterRewards(residentState.data(), residentState.size())) return false;
		const byte id = residentState[0x9680 + residentState[0x9fce]];
		if (!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
				residentState.data(), residentState.size())) return false;
		Common::String fallen;
		uint fallenLength = 0;
		while (fallenLength < 14 && residentState[0x9e0e + fallenLength]) ++fallenLength;
		while (fallenLength > 1 && residentState[0x9e0e + fallenLength - 1] == ' ') --fallenLength;
		for (uint nameIndex = 0; nameIndex < fallenLength; ++nameIndex) fallen += char(residentState[0x9e0e + nameIndex]);
		fallen += residentState[0x54a6] ? " runs away!" : " goes down!";
		if (!engine.drawPlayWrappedText(fallen.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0) ||
				!Game::removeCombatMonsterSlot(residentState.data(), residentState.size()) ||
				!redrawCombatMonsters()) return false;
		return playSound(8, [this]() { return redrawCombatMonsters() && endMonster(false); });
	}
	return endMonster(false);
}

bool Combat::finishAreaTarget() {
	if (!redrawCombatParty()) return false;
	g_engine->updateScreen();
	_targets.restore = true;
	return pace(kAreaHit);
}

bool Combat::nextConditionHit() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	if (_targets.next && _targets.area) {
		engine.clearMenu2Cells(1, 16, 38, 17);
		residentState[0x54ac] = residentState[0x54a8] = 1;
		residentState[0x54ad] = _targets.resistance;
	}
	if (_targets.next == _targets.count) {
		residentState[0x9fcf] = _targets.savedTarget;
		return endMonster(false);
	}
	const byte effect = _targets.effect;
	const byte member = _targets.members[_targets.next++];
	const uint16 slot = READ_LE_UINT16(&residentState[0x416 + member * 2]);
	if (slot >= 48) return false;
	const uint16 record = 0x7e20 + slot * 0x82;
	residentState[0x9fcf] = member;
	Game::SpecialConditionResult result;
	if (!Game::applySpecialCondition(residentState.data(), residentState.size(), record, _targets.mask, result)) return false;
	Common::String memberName;
	uint nameLength = 0;
	while (nameLength < 14 && residentState[record + nameLength]) ++nameLength;
	while (nameLength > 1 && residentState[record + nameLength - 1] == ' ') --nameLength;
	for (uint nameIndex = 0; nameIndex < nameLength; ++nameIndex) memberName += char(residentState[record + nameIndex]);
	memberName += result == Game::kSpecialUnaffected ? " is not affected!" :
		result == Game::kSpecialResisted ? " resisted!" : effect == 10 ? " turns to stone" :
		effect == 16 ? " falls asleep" : effect == 19 ? " dies" : effect == 20 ? " is eradicated!!" :
		effect == 28 ? " is silenced" : " is paralyzed";
	if (!engine.drawPlayWrappedText(memberName.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0) || !redrawCombatParty()) return false;
	g_engine->updateScreen();
	return pace(kConditionHit);
}

bool Combat::pauseMonster() {
	return pace(kMonsterResult);
}

bool Combat::endMonster(bool statusSpell) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	if (!statusSpell) {
		residentState[0x54a4] = 0;
		if (residentState[0x9fcc]) {
			const byte index = residentState[0x9fd0];
			engine.drawText(0x10, index + 3, _monsterRows[index], textColor, 0, false);
		}
		residentState[0x9fcc] = 0;
	}
	g_engine->updateScreen();
	return endTurn();
}

byte *Combat::activeCharacter() const {
	auto &state = g_engine->playResidentState();
	const byte index = state[0x9fd2];
	if (index >= 8 || index >= READ_LE_UINT16(&state[0x426])) return nullptr;
	const uint16 slot = READ_LE_UINT16(&state[0x416 + index * 2]);
	return slot < 48 ? state.data() + 0x7e20 + slot * 0x82 : nullptr;
}

bool Combat::showCommands(bool redraw) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	byte *character = activeCharacter();
	if (!character) return false;
	Common::String name;
	for (uint i = 0; i < 0x82 && character[i]; ++i) name += char(character[i]);
	if (redraw) {
		if (!Game::preparePartyCommands(residentState.data(), residentState.size())) return false;
		engine.clearMenu2Cells(1, 15, 38, 17);
		engine.drawText(1, 15, " Options for:", textColor, false);
		engine.drawText(2, 16, name, textColor, false);
		static const char *const options[] = {"A-Attack", "F-Fight", "S-Shoot", "C-Cast",
			"U-Use", "B-Block", "R-Run", "E-Exch", "V-View"};
		static const byte columns[] = {15, 15, 15, 24, 24, 24, 32, 32, 32};
		static const byte rows[] = {15, 16, 17, 15, 16, 17, 15, 16, 17};
		uint position = 0;
		auto drawOption = [&](uint option) {
			engine.drawText(columns[position], rows[position], options[option], textColor, false);
			++position;
		};
		if (residentState[0x5495]) { drawOption(0); drawOption(1); }
		if (residentState[0x548b]) drawOption(2);
		if (residentState[0x54a0]) drawOption(3);
		for (uint i = 4; i < 9; ++i) drawOption(i);
		g_engine->updateScreen();
	}
	residentState[0x50ff] = 0xfd;
	_phase = kCommand;
	return waitMonster();
}

bool Combat::handleInput(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	ScriptServices &scriptServices = scripts();
	const byte textColor = residentState[0x346];
	switch (_phase) {
	case kSpellHit: return finishSpellHit();
	case kBanish: return banishNext();
	case kAreaHit: return nextAreaHit();
	case kConditionHit: return nextConditionHit();
	case kCastError:
		scriptServices.drawPlayStatusSeparator();
		return showCommands(true);
	case kShowCommands: return showCommands(true);
	case kCastResult: return finishSpell();
	case kItemResult: return finishItem();
	case kItemCancelled: return cancelItem();
	case kSecondFailure:
		scriptServices.drawPlayStatusSeparator();
		if (_cast.firstOverlay) {
			WRITE_LE_UINT16(&residentState[0x9e0c], 0);
			WRITE_LE_UINT16(&residentState[0x9e46], 0);
		}
		return spellMessage(false, kCastResult);
	case kIdentify:
		if (_cast.item) residentState[0x428] = 1;
		return finishSpell();
	case kSpellReply:
		if (_cast.input == kWithMonster && (residentState[uint16(0x482b + key)] & 2)) key -= 0x20;
		if (_cast.input != kWithMonster) key = byte(key);
		if (key != 0x1b && (key < _cast.first || key > _cast.last)) return waitSpellReply();
		return replyToSpell(key);
	case kNextActor: return nextActor();
	case kMonsterResult: return endMonster(false);
	case kWeaponResult: return endTurn();
	case kVictory: return leave();
	case kCommand:
		if (residentState[uint16(0x482b + key)] & 2) key -= 0x20;
		if (!Game::isPartyCommandAvailable(residentState.data(), residentState.size(), key))
			return waitMonster();
		return chooseCommand(key);
	case kWeaponTarget:
		if (residentState[uint16(0x482b + key)] & 2) key -= 0x20;
		if (key != 0x1b && (key < 'A' || key >= 'A' + _targetCount)) return waitMonster();
		scriptServices.drawPlayStatusSeparator();
		return key == 0x1b ? showCommands(true) : weaponAttack(key - 'A');
	case kProtection:
		if (key != 0x1b) return waitMonster();
		scriptServices.drawPlayStatusSeparator();
		return redrawCombatMonsters() && showCommands(false);
	case kExchange: {
		const PartyOrder &party = engine._views->_partyOrder;
		if (!party.exchanged()) return showCommands(false);
		return Game::exchangeCombatParty(residentState.data(), residentState.size(), party.first(), party.second()) &&
			redrawCombatParty() && endTurn();
	}
	case kPanel:
		engine.setActiveDisplayPage(0);
		return showCommands(false);
	case kItem: {
		const byte *character = activeCharacter();
		if (!character) return false;
		if (residentState[uint16(0x482b + key)] & 2) key -= 0x20;
		if (key != 0x1b && !((key >= '1' && key <= '6' && character[0x28 + key - '1']) ||
				(key >= 'A' && key <= 'F' && character[0x3a + key - 'A']))) return waitMonster();
		scriptServices.drawPlayStatusSeparator();
		return key == 0x1b ? showCommands(true) : useItem(key);
	}
	case kLevel:
	case kSpell: {
		const byte *character = activeCharacter();
		if (!character) return false;
		const bool level = _phase == kLevel;
		if (key == 0x1b) {
			scriptServices.drawPlayStatusSeparator();
			return showCommands(true);
		}
		if (key < '1' || key > (level ? character[0x72] + '0' : '7'))
			return waitCursor(20, level ? 15 : 16);
		uint16 spellId = 0;
		if (!level && !Game::getKnownSpellId(character, 0x82, _level, key - '0', spellId))
			return waitCursor(20, 16);
		uint16 flags = READ_LE_UINT16(&residentState[0x4964]);
		Gfx::TextWindowState window{0, 0, 39, 24, 20, byte(level ? 15 : 16), true};
		ScriptServices::WindowInput input(scriptServices, flags, window, textColor, 0);
		if (!input.writeCharacter(key)) return false;
		if (!level) return castSpell(spellId);
		_level = key - '0';
		if (_level > 9) return false;
		engine.drawText(12, 16, "Number: ", textColor, false);
		g_engine->updateScreen();
		_phase = kSpell;
		return waitCursor(20, 16);
	}
	}
	return false;
}

bool Combat::chooseCommand(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	RuntimeServices &services = *engine.play()._playServices;
	const byte textColor = residentState[0x346];
	const uint index = residentState[0x9fd2];
	if (key == 'A' || key == 'F' || key == 'S' ||
			(key == 1 && (residentState[0x548b] || residentState[0x5495]))) {
		const bool ranged = key == 'S' || (key == 1 && residentState[0x548b]);
		residentState[0x54a4] = ranged;
		_targetCount = MIN<byte>(ranged ? residentState[0x508] : residentState[0x9fc5], 10);
		if ((key == 'F' || key == 'S') && _targetCount >= 2) {
			residentState[0x0c40] = byte('A' + _targetCount - 1);
			engine.clearMenu2Cells(1, 15, 38, 17);
			const Common::String prompt = Common::String::format("%s which (A - %c)?",
				ranged ? "Shoot" : "Fight", 'A' + _targetCount - 1);
			if (!engine.drawPlayWrappedText(prompt.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
			engine.drawText(11, 23, "('ESC' to go back)", textColor, false);
			g_engine->updateScreen();
			_phase = kWeaponTarget;
			return waitMonster();
		}
		return weaponAttack(0);
	} else if (key == 'C') {
		engine.drawText(11, 23, "('ESC' to go back)", textColor, false);
		engine.clearMenu2Cells(1, 15, 38, 17);
		residentState[0x428] = 0;
		engine.drawText(2, 15, "Cast Spell Level: ", textColor, false);
		g_engine->updateScreen();
		_phase = kLevel;
		return waitCursor(20, 15);
	} else if (key == 'D' || key == 'Q' || key == 'V') {
		_phase = kPanel;
		waitChild();
		return key == 'D' ? services.performPlayCommandAction(Game::kPlayGameOptions, 0) :
			services.performPlayCommandAction(Game::kPlayCharacterDetails, key == 'V' ? '1' + index : key);
	} else if (key == 'P') {
		engine.clearMenu2Cells(0x10, 3, 0x26, 0x0d);
		engine.drawText(0x13, 3, "Protection Spells", textColor, false);
		static const char *const protectionNames[] = {
			"Bless", "Invisibility", "Shield", "Power Shield", "Holy Bonus +"
		};
		uint row = 5;
		for (uint i = 0; i < ARRAYSIZE(protectionNames); ++i) {
			const byte value = residentState[0x3e3 + i];
			if (!value) continue;
			Common::String label(protectionNames[i]);
			if (i == 4) label += Common::String::format("%u", value);
			engine.drawText(0x11, row++, label, textColor, false);
		}
		engine.drawText(0x11, row++, Common::String::format("Magic  %u%%", residentState[0x3d6]), textColor, false);
		engine.drawText(0x11, row++, Common::String::format("Forces %u%%", residentState[0x3d7]), textColor, false);
		if (residentState[0x3db])
			engine.drawText(0x11, row, Common::String::format("Cursed -%u to Attacks!", residentState[0x3db]), textColor, false);
		engine.drawText(11, 23, "('ESC' to go back)", textColor, false);
		g_engine->updateScreen();
		_phase = kProtection;
		return waitMonster();
	} else if (key == 'U') {
		byte *state = residentState.data();
		if (!g_engine->resources().loadItemRecords(state, residentState.size())) return false;
		state[0x694e] = 0; state[0x428] = 0;
		engine.clearMenu2Cells(1, 15, 38, 17);
		engine.drawText(9, 15, "Use Which (A-F)/(1-6)?", textColor, false);
		engine.drawText(11, 23, "('ESC' to go back)", textColor, false);
		g_engine->updateScreen();
		_phase = kItem;
		return waitMonster();
	} else if (key == 'R') {
		bool escaped;
		if (!Game::attemptCombatEscape(residentState.data(), residentState.size(), escaped)) return false;
		if (escaped && READ_LE_UINT16(&residentState[0x426]) && !redrawCombatParty()) return false;
	} else if (key == 'E') {
		_phase = kExchange;
		waitChild();
		return engine._views->_partyOrder.reorder(index);
	} else if (key != 'B' && key != 1) return false;
	return endTurn();
}

bool Combat::weaponAttack(byte target) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[0x346];
	const uint index = residentState[0x9fd2];
	const uint slot = READ_LE_UINT16(&residentState[0x416 + index * 2]);
	byte *character = residentState.data() + 0x7e20 + slot * 0x82;
	Common::String name;
	for (uint i = 0; i < 0x82 && character[i]; ++i) name += char(character[i]);
	const bool ranged = residentState[0x54a4] != 0;
	if (!Game::rollPartyWeaponAttack(residentState.data(), residentState.size(),
			encounterMonsters.data(), encounterMonsters.size(), target, ranged)) return false;
	engine.clearMenu2Cells(1, 15, 38, 17);
	uint trimmed = name.size();
	while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
	Common::String monsterName;
	uint monsterLength = 0;
	while (monsterLength < 14 && residentState[0x9e0e + monsterLength]) ++monsterLength;
	while (monsterLength > 1 && residentState[0x9e0e + monsterLength - 1] == ' ') --monsterLength;
	for (uint i = 0; i < monsterLength; ++i) monsterName += char(residentState[0x9e0e + i]);
	class AttackWindow : public Gfx::WrappedTextServices, public Gfx::TextWindowServices {
		MM2Engine &_engine;
		byte _color;
		bool _highlight = false;
		Gfx::TextWindowState _state{0, 0, 39, 24, 1, 15, true};
	public:
		AttackWindow(MM2Engine &engine, byte color) : _engine(engine), _color(color) {}
		byte cursorColumn() const override { return _state.column; }
		byte cursorRow() const override { return _state.row; }
		bool setCursor(byte column, byte row) override { _state.setCursor(column, row); return true; }
		bool writeCharacter(byte character) override { return _state.writeCharacter(character, *this); }
		bool drawCharacter(byte column, byte row, byte character) override {
			_engine.drawText(column, row, Gfx::glyphString(character), _highlight ? 0 : _color,
				_highlight ? _color : 0, false);
			return true;
		}
		bool scrollWindow() override { return _engine.scrollPlayTextWindow(0, 0, 39, 24, 0); }
		void setHighlight(bool enabled) { _highlight = enabled; }
		bool writeText(const char *text) {
			return Gfx::writeWrappedText(text, Common::String(text).size() + 1, 39, 0, *this);
		}
	} attackWindow(engine, textColor);
	for (uint i = 0; i < trimmed; ++i)
		if (!attackWindow.writeCharacter(byte(name[i]))) return false;
	if (!ranged && residentState[0x5496]) {
		if (!attackWindow.writeCharacter(' ')) return false;
		attackWindow.setHighlight(true);
		if (!attackWindow.writeText(residentState[0x5496] == 1 ? "back stabs" : "criticals")) return false;
		attackWindow.setHighlight(false);
		if (!attackWindow.writeCharacter(' ')) return false;
	} else if (!attackWindow.writeText(ranged ? " shoots " : " attacks ")) return false;
	for (uint i = 0; i < monsterLength; ++i)
		if (!attackWindow.writeCharacter(byte(monsterName[i]))) return false;
	const byte restriction = residentState[0x9e30];
	const bool immune = (restriction && character[0x0c] == byte(restriction - 1)) || residentState[0x9e3c];
	const uint16 damage = READ_LE_UINT16(&residentState[0x9fd4]);
	Common::String summary;
	if (immune) summary = monsterName + " is not affected!";
	else {
		const uint swings = residentState[0x549c], hits = residentState[0x549a];
		summary = Common::String::format("%u time%s and ", swings, swings > 1 ? "s" : "");
		if (!damage) summary += "missed!";
		else summary += Common::String::format("hit %u time%s for %u Pt%s", hits, hits > 1 ? "s" : "", damage, damage > 1 ? "s" : "");
	}
	if (!engine.drawPlayWrappedText(summary.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0)) return false;
	if (!immune && damage) {
		bool lethal;
		if (!Game::applyCombatMonsterDamage(residentState.data(), residentState.size(), lethal)) return false;
		if (lethal) {
			if (!Game::addCombatMonsterRewards(residentState.data(), residentState.size())) return false;
			if (!residentState[0x9fcc]) {
				const Common::String fall = monsterName + " goes down!";
				if (!engine.drawPlayWrappedText(fall.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
			}
			if (!Game::removeCombatMonsterSlot(residentState.data(), residentState.size()) ||
					!redrawCombatMonsters()) return false;
			return playSound(8, [this]() {
				auto &state = g_engine->playResidentState();
				return Game::finishCombatReserveDeath(state.data(), state.size()) && redrawCombatMonsters() && showWeaponResult();
			});
		}
		if (!redrawCombatMonsters()) return false;
	}
	return showWeaponResult();
}

bool Combat::showWeaponResult() {
	g_engine->updateScreen();
	return pace(kWeaponResult);
}

bool Combat::castSpell(uint16 spellId) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	byte *character = activeCharacter();
	if (!character) return false;
	const byte *attributes = engine._mapData.attributesForMap(engine._playState.mapId);
	if (!attributes || engine._playState.x > 15 || engine._playState.y > 15) return false;
	const bool ceiling = (attributes[0x20 + engine._playState.y * 2 + (engine._playState.x > 7)] & (1 << (engine._playState.x & 7))) != 0;
	byte spellError;
	if (!Game::checkSpellRequirements(residentState.data(), residentState.size(), character, 0x82,
			residentState.data() + 0x7d60 + spellId * 2, spellId, ceiling, spellError)) {
		if (spellError) {
			if (spellError > 6) return false;
			engine.windows().setTextColor(textColor);
			engine.panels().drawSpellCastError(spellError);
			_phase = kCastError;
			return waitKeyboard(50);
		}
		scripts().drawPlayStatusSeparator();
		return showCommands(true);
	}
	return startSpell(spellId, false);
}

bool Combat::useItem(uint16 selection) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	const byte textColor = residentState[0x346];
	byte *member = activeCharacter();
	if (!member) return false;
	const bool backpack = selection >= 'A';
	const uint itemSlot = selection - (backpack ? 'A' : '1');
	const byte itemId = member[(backpack ? 0x3a : 0x28) + itemSlot];
	const byte effect = state[uint16(0x696f + itemId * 0x14)];
	byte &charges = member[(backpack ? 0x40 : 0x2e) + itemSlot];
	const char *message = nullptr;
	if (!effect) message = "No special power";
	else if (!charges) message = "No charges";
	else {
		--charges;
		if (!charges) {
			member[(backpack ? 0x3a : 0x28) + itemSlot] = 0xff;
			member[(backpack ? 0x46 : 0x34) + itemSlot] = 0;
		}
		if (backpack || charges) {
			if (effect & 0x80) {
				const byte itemSpell = byte((effect & 0x7f) - 1);
				const byte *metadata = state + 0x7d60 + itemSpell * 2;
				const byte restriction = metadata[0] >> 6;
				if (restriction == 3) return showCommands(true);
				byte spellError = restriction == 2 ? 2 : 0;
				if (!spellError && (metadata[1] & 0x80) && state[0x39d] != 1) {
					const byte *attributes = engine._mapData.attributesForMap(state[0x392]);
					if (!attributes || state[0x393] > 15 || state[0x394] > 15) return false;
					if (attributes[0x20 + state[0x394] * 2 + (state[0x393] > 7)] &
							(1 << (state[0x393] & 7))) spellError = 4;
				}
				if (spellError) {
					engine.windows().setTextColor(textColor);
					engine.panels().drawSpellCastError(spellError);
					_phase = kShowCommands;
					return waitKeyboard(50);
				}
				return startSpell(itemSpell, true);
			} else {
				static const byte targets[] = {0x75, 0x6b, 0x6e, 0x6f, 0x6a, 0x71, 0x72, 0x58};
				const byte increment = byte(member[(backpack ? 0x46 : 0x34) + itemSlot] + (effect & 15));
				byte &target = member[targets[(effect >> 4) & 7]];
				target = byte(MIN<uint>(uint(target) + increment, 255));
				message = " Done "; state[0x694e] = 1;
			}
		}
	}
	if (message) {
		engine.clearMenu2Cells(1, 15, 38, 17);
		const Common::String text = Common::String("* ") + message + " *";
		engine.drawText((40 - text.size()) / 2, 16, text, textColor, false);
		g_engine->updateScreen();
		_phase = kItemResult;
		return waitKeyboard(50);
	}
	return finishItem();
}

bool Combat::startSpell(uint16 spellId, bool item) {
	auto &state = g_engine->playResidentState();
	byte *caster = activeCharacter();
	if (!caster) return false;
	_cast = SpellAction();
	_cast.id = spellId;
	_cast.item = item;
	const bool healing = spellId == 51 || spellId == 53 || spellId == 55 || spellId == 64 ||
		spellId == 70 || spellId == 78 || spellId == 81 || spellId == 87;
	_cast.firstOverlay = healing || spellId == 0 || spellId == 13 || spellId == 49 || spellId == 59;
	const bool secondOverlay = spellId == 16 || spellId == 24 || spellId == 25 || spellId == 32 ||
		spellId == 43 || spellId == 50 || spellId == 73 || spellId == 92;
	if (item) state[0x694e] = 1;
	WRITE_LE_UINT16(&state[0x9fc6], 0);
	state[0x9fc3] = 0;
	WRITE_LE_UINT16(&state[0x5dd6], uint16(caster - state.data()));
	state[0x396] = 1;
	if (spellId == 54 || spellId == 93) {
		_cast.kind = kTurnUndead;
		if (spellId == 93) state[0x9fca] = 1;
	} else if (Game::getCombatSpellEffect(spellId, _cast.effect)) {
		_cast.kind = kOffense;
		_cast.available = MIN<byte>(state[0x508], 10);
	} else if (healing || spellId == 56 || spellId == 76) {
		_cast.kind = kPartyTarget;
		const uint16 count = READ_LE_UINT16(&state[0x426]);
		if (!count || count > 8) return false;
		_cast.available = count;
		_cast.healing = spellId == 51 ? 8 : 15;
		if (spellId == 53 && !Game::rollSpellHealing(state.data(), state.size(), caster[0x71], _cast.healing)) return false;
	} else if (!_cast.firstOverlay && !secondOverlay) {
		state[0x396] = 0;
		if (item) {
			state[0x694e] = state[0x428];
			if (!redrawCombatParty()) return false;
		} else scripts().drawPlayStatusSeparator();
		return showCommands(true);
	}
	if (!item && _cast.kind != kPartyWide) state[0x428] = 0;
	_cast.single = _cast.kind == kOffense ? !_cast.effect.selectMonster || _cast.available == 1 :
		_cast.kind != kPartyTarget || _cast.available == 1;
	if (item && _cast.single) return replyToSpell(13);
	const byte color = state[0x346];
	if (_cast.single) {
		_cast.first = _cast.last = 13;
		g_engine->drawText(22, 15, "'Return' to cast", color, false);
	} else if (_cast.kind == kOffense) {
		_cast.first = 'A';
		_cast.last = byte('A' + _cast.available - 1);
		g_engine->drawText(23, 16, Common::String::format("On which (A-%c)?", _cast.last), color, false);
	} else {
		_cast.first = '1';
		_cast.last = '0' + _cast.available;
		g_engine->drawText(24, item && _cast.firstOverlay ? 16 : 15,
			Common::String::format("On whom (1-%u)?", _cast.available), color, false);
	}
	_cast.input = _cast.kind == kOffense && !_cast.single ? kWithMonster :
		_cast.firstOverlay || item ? kPlain : kAtCursor;
	g_engine->updateScreen();
	return waitSpellReply();
}

bool Combat::waitSpellReply() {
	_phase = kSpellReply;
	if (_cast.input == kWithMonster) return waitMonster();
	return _cast.input == kAtCursor ? waitCursor(38, 15) : waitKey();
}

bool Combat::replyToSpell(uint16 key) {
	auto &state = g_engine->playResidentState();
	const bool item = _cast.item;
	const bool cancelled = key == 0x1b;
	const bool blocked = !cancelled && (state[0x59c8] & 2);
	if (_cast.kind == kTurnUndead) {
		if (!item) state[0x428] = !cancelled;
		scripts().drawPlayStatusSeparator();
		if (cancelled) return finishSpell();
		if (blocked || state[0x9fcb]) return spellMessage(false, kCastResult);
		return beginBanish();
	}
	if (_cast.kind == kOffense) {
		const byte target = _cast.single ? 0 : key - 'A';
		if (!cancelled && (!item || (_cast.effect.selectMonster && (!_cast.single || !blocked))))
			state[0x428] = 1;
		if (item || _cast.single) scripts().drawPlayStatusSeparator();
		if (!item && _cast.single && blocked)
			return spellMessage(false, _cast.effect.selectMonster ? kSecondFailure : kCastResult);
		if (!item && _cast.effect.selectMonster) scripts().drawPlayStatusSeparator();
		if (cancelled) return finishSpell();
		if (blocked) return spellMessage(false, kCastResult);
		if (!_cast.available && !(item && _cast.id == 9)) {
			state[0x428] = 0;
			return finishSpell();
		}
		if (_cast.effect.rearOnly && target < state[0x9fc5]) {
			state[0x428] = 1;
			return spellMessage(false, kCastResult);
		}
		return beginOffense(target);
	}
	if (_cast.kind == kPartyTarget) {
		if (item && _cast.single && blocked) return spellMessage(false, kItemCancelled);
		if (!item && _cast.single && !_cast.firstOverlay) scripts().drawPlayStatusSeparator();
		if (!item && !cancelled) state[0x428] = 1;
		if (!item && _cast.single && blocked) return spellMessage(false, kSecondFailure);
		if (item && cancelled) return cancelItem();
		scripts().drawPlayStatusSeparator();
		if (cancelled) {
			if (_cast.firstOverlay) {
				WRITE_LE_UINT16(&state[0x9e0c], 0);
				WRITE_LE_UINT16(&state[0x9e46], 0);
			}
			return finishSpell();
		}
		state[0x428] = 1;
		if (blocked) return spellMessage(false, kCastResult);
		return castOnParty(_cast.single ? 0 : key - '1');
	}
	if (!item) state[0x428] = !cancelled;
	if (cancelled) return finishSpell();
	if (!_cast.firstOverlay) scripts().drawPlayStatusSeparator();
	return castOnAll();
}

bool Combat::cancelItem() {
	auto &state = g_engine->playResidentState();
	scripts().drawPlayStatusSeparator();
	if (_cast.firstOverlay) {
		WRITE_LE_UINT16(&state[0x9e0c], 0);
		WRITE_LE_UINT16(&state[0x9e46], 0);
	}
	state[0x694e] = 0;
	state[0x396] = 0;
	return redrawCombatParty() && showCommands(true);
}

bool Combat::spellMessage(bool success, Phase next) {
	auto &state = g_engine->playResidentState();
	g_engine->clearMenu2Cells(1, 15, 38, 17);
	g_engine->drawText(success ? (_cast.firstOverlay ? 17 : 15) : (_cast.firstOverlay ? 12 : 14), 16,
		success ? "* Done *" : "* Spell Failed *", state[0x346], false);
	if (!success) return playSound(9, [this, next]() { return waitSpellResult(next); });
	return waitSpellResult(next);
}

bool Combat::waitSpellResult(Phase next) {
	g_engine->updateScreen();
	_phase = next;
	return waitKeyboard(50);
}

bool Combat::finishSpell() {
	auto &state = g_engine->playResidentState();
	if (_cast.kind == kTurnUndead) state[0x9fca] = 0;
	if (_cast.item) {
		state[0x694e] = state[0x428];
		state[0x396] = 0;
		if (!redrawCombatParty()) return false;
		return _cast.kind == kTurnUndead ? showCommands(true) : finishItem();
	}
	if (state[0x428]) {
		byte *caster = activeCharacter();
		if (!caster || !Game::applySpellCosts(state.data(), state.size(), caster, 0x82) || !redrawCombatParty()) return false;
	}
	state[0x396] = 0;
	scripts().drawPlayStatusSeparator();
	return state[0x428] ? endTurn() : showCommands(true);
}

bool Combat::finishItem() {
	auto &state = g_engine->playResidentState();
	if (!state[0x694e]) return showCommands(true);
	state[0x694e] = 0;
	return endTurn();
}

bool Combat::beginOffense(byte target) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[0x346];
	byte *character = activeCharacter();
	if (!character) return false;
	Common::String name;
	for (uint i = 0; i < 0x82 && character[i]; ++i) name += char(character[i]);
	const uint16 spellId = _cast.id;
	if (spellId == 9) {
		const uint id = residentState[0x9680 + target];
		if ((id + 1) * 26 > encounterMonsters.size() ||
				!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
						residentState.data(), residentState.size())) return false;
		Common::String monsterName;
		uint length = 0;
		while (length < 14 && residentState[0x9e0e + length]) ++length;
		while (length > 1 && residentState[0x9e0e + length - 1] == ' ') --length;
		for (uint i = 0; i < length; ++i) monsterName += char(residentState[0x9e0e + i]);
		engine.clearMenu2Cells(1, 15, 38, 17);
		engine.drawText(1, 15, Common::String::format("#%u ", id) + monsterName + ":", textColor, false);
		engine.drawText(1, 16, Common::String::format("HP = %u", READ_LE_UINT16(&residentState[0x9faa + target * 2])), textColor, false);
		engine.drawText(10, 16, Common::String::format("AC = %u", residentState[0x9e2c]), textColor, false);
		engine.drawText(1, 17, Common::String::format("Undead (%c)", residentState[0x9e33] ? 'Y' : 'N'), textColor, false);
		engine.drawText(22, 15, Common::String::format("Special Power (%c)", residentState[0x9e26] ? 'Y' : 'N'), textColor, false);
		engine.drawText(21, 16, Common::String::format("Bonus on Touch (%c)", residentState[0x9e27] ? 'Y' : 'N'), textColor, false);
		engine.drawText(19, 17, Common::String::format("Magic Resistance (%c)", residentState[0x9e31] ? 'Y' : 'N'), textColor, false);
		g_engine->updateScreen();
		_phase = kIdentify;
		return waitMonster();
	}
	const Game::CombatSpellEffect &effect = _cast.effect;
	byte spellCount = effect.count, spellKind = effect.kind, sides = effect.sides, bonus = effect.bonus, status = effect.status;
	const uint16 fixedDamage = effect.fixedDamage, randomLow = effect.randomLow, randomHigh = effect.randomHigh, randomBonus = effect.randomBonus;
	ResidentRandom rng(READ_LE_UINT16(&residentState[0x4a14]));
	uint16 rolled = fixedDamage;
	if (sides || bonus) {
		rolled = 0;
		for (uint levelIndex = 0; levelIndex < character[0x71]; ++levelIndex) {
			uint16 die = 0;
			if (sides && !rng.range(1, sides, die)) return false;
			rolled = uint16(rolled + die + bonus);
		}
	} else if (randomHigh) {
		if (!rng.range(randomLow, randomHigh, rolled)) return false;
		rolled = uint16(rolled + randomBonus);
	}
	if (spellId == 90) rolled = READ_LE_UINT16(&residentState[0x9faa + target * 2]) >> 1;
	if (status == 0xff) {
		uint16 statusRoll;
		if (!rng.range(1, 9, statusRoll)) return false;
		status = byte(statusRoll);
		if (status == 7) {
			if (!rng.range(1, 4, statusRoll)) return false;
			residentState[0x9fc9] = byte(statusRoll);
		}
	}
	WRITE_LE_UINT16(&residentState[0x4a14], rng.seed());
	if (status) {
		residentState[0x9fc2] = status;
		residentState[0x9fc3] = 1;
		if (spellId == 74 || spellId == 82 || spellId == 84 || spellId == 88)
			residentState[0x9fc9] = spellId == 74 ? 1 : spellId == 82 ? 2 : spellId == 84 ? 3 : 4;
	}
	if (!spellCount) {
		const byte levelValue = character[0x71];
		spellCount = levelValue < 7 ? levelValue + 4 : levelValue >= _cast.available ? 11 : 10;
	}
	if (effect.areaReserve) { ++residentState[0x9fca]; spellCount = residentState[0x508]; }
	WRITE_LE_UINT16(&residentState[0x9fc6], rolled);
	uint trimmed = name.size();
	while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
	Common::String casterName;
	for (uint i = 0; i < trimmed; ++i) casterName += name[i];
	return applySpellMonsters(spellCount, target, spellKind, casterName);
}

bool Combat::finishOffense() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	if (_cast.id == 86) {
		const int16 count = int16(READ_LE_UINT16(&residentState[0x426]));
		if (count > 8) return false;
		ResidentRandom healingRng(READ_LE_UINT16(&residentState[0x4a14]));
		for (int i = 0; i < count; ++i) {
			const uint16 memberSlot = READ_LE_UINT16(&residentState[0x416 + i * 2]);
			if (memberSlot >= 48) return false;
			byte *member = residentState.data() + 0x7e20 + memberSlot * 0x82;
			uint16 healing;
			if (!healingRng.range(1, 91, healing)) return false;
			healing += 9;
			WRITE_LE_UINT16(&residentState[0x9fc6], healing);
			if (member[0x26] < 0x80) {
				member[0x26] &= 0x2f;
				const uint16 hp = uint16(READ_LE_UINT16(member + 0x5e) + healing);
				WRITE_LE_UINT16(member + 0x5e, MIN<uint16>(hp, READ_LE_UINT16(member + 0x74)));
			}
		}
		WRITE_LE_UINT16(&residentState[0x4a14], healingRng.seed());
	}
	if (_cast.item) residentState[0x428] = 1;
	return finishSpell();
}

bool Combat::castOnParty(byte target) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *character = activeCharacter();
	if (!character) return false;
	Common::String name;
	for (uint i = 0; i < 0x82 && character[i]; ++i) name += char(character[i]);
	const uint16 spellId = _cast.id;
	if (!_cast.firstOverlay) {
		const uint16 targetSlot = READ_LE_UINT16(&residentState[0x416 + target * 2]);
		if (targetSlot >= 48) return false;
		byte *member = residentState.data() + 0x7e20 + targetSlot * 0x82;
		if (spellId == 56) {
			member[0x71] += 6;
			return spellMessage(true, kCastResult);
		}
		if (!residentState[0x9fc1]) {
			++residentState[0x9fc1];
			if (!member[0x26]) {
				member[0x26] = 0x40;
				if (member[0x73]) {
					--member[0x73];
					WRITE_LE_UINT16(member + 0x5e, 0);
					WRITE_LE_UINT16(&residentState[0x9fc6], (uint16(member[0x4c]) + member[0x4d] + 10) * 2);
					++residentState[0x9fc0];
					uint trimmed = name.size();
					while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
					Common::String casterName;
					for (uint i = 0; i < trimmed; ++i) casterName += name[i];
					return applySpellMonsters(10, 0, 0, casterName);
				}
			}
		}
		return spellMessage(false, kCastResult);
	}
	bool applied;
	if (spellId == 51 || spellId == 53 || spellId == 55) {
		if (!Game::healSpellTarget(residentState.data(), residentState.size(),
				target, _cast.healing, applied)) return false;
	} else if (spellId == 87) {
		if (!Game::raiseSpellTarget(residentState.data(), residentState.size(), target, applied)) return false;
	} else if (!Game::cureSpellTarget(residentState.data(), residentState.size(),
			target, spellId, applied)) return false;
	return spellMessage(applied, kCastResult);
}

bool Combat::castOnAll() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	const byte textColor = residentState[0x346];
	byte *character = activeCharacter();
	if (!character) return false;
	const bool cast2 = !_cast.firstOverlay;
	const uint16 spellId = _cast.id;
	const bool divineSuccess = spellId == 92 && !(residentState[0x59c8] & 2) && !residentState[0x9fcd];
	if (!divineSuccess) engine.clearMenu2Cells(1, 15, 38, 17);
	if (residentState[0x59c8] & 2) {
		engine.drawText(cast2 ? 14 : 12, 16, "* Spell Failed *", textColor, false);
		return playSound(9, [this]() { return waitSpellResult(kCastResult); });
	} else {
		bool succeeded = true;
		if (spellId == 92) {
			if (residentState[0x9fcd]) succeeded = false;
			else {
				++residentState[0x9fcd];
				character[0x21] = byte(character[0x21] + 5);
				if (character[0x21] > 200) character[0x21] = 200;
				const int16 count = int16(READ_LE_UINT16(&residentState[0x426]));
				if (count > 8) return false;
				for (int i = 0; i < count; ++i) {
					const uint16 memberSlot = READ_LE_UINT16(&residentState[0x416 + i * 2]);
					if (memberSlot >= 48) return false;
					byte *member = residentState.data() + 0x7e20 + memberSlot * 0x82;
					if (member[0x26] != 0xff) member[0x26] = 0;
					WRITE_LE_UINT16(member + 0x5e, READ_LE_UINT16(member + 0x74));
				}
			}
		} else if (cast2) {
			if (!Game::applyCombatSpell(residentState.data(), residentState.size(),
					character, 0x82, spellId, succeeded)) return false;
		} else if (spellId == 0 || spellId == 49) {
			if (!Game::awakenSpellParty(residentState.data(), residentState.size())) return false;
		} else if (!Game::setSpellProtection(residentState.data(), residentState.size(),
				character, 0x82, spellId)) return false;
		if (_cast.item) residentState[0x428] = 1;
		if (succeeded && spellId != 92)
			engine.drawText(cast2 ? 15 : 17, 16, "* Done *", textColor, false);
		else if (!succeeded) {
			engine.drawText(14, 16, "* Spell Failed *", textColor, false);
			return playSound(9, [this]() { return waitSpellResult(kCastResult); });
		}
	}
	if (divineSuccess) return finishSpell();
	g_engine->updateScreen();
	_phase = kCastResult;
	return waitKeyboard(50);
}

bool Combat::beginBanish() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *character = activeCharacter();
	if (!character) return false;
	if (!residentState[0x508]) {
		residentState[0x428] = 0;
		return finishSpell();
	}
	++residentState[0x9fcb];
	_undead = UndeadTargets();
	_undead.strength = _cast.id == 93 ? 0 : character[0x71];
	if (_cast.id == 54 && _undead.strength < 16) _undead.strength <<= 4;
	_undead.remaining = residentState[0x508];
	if (_undead.strength && _undead.remaining > 10) _undead.remaining = 10;
	return banishNext();
}

bool Combat::banishNext() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	Common::Array<byte> &encounterMonsters = engine._playState.encounterMonsters;
	const byte textColor = residentState[0x346];
	while (_undead.remaining) {
		const byte target = _undead.target;
		--_undead.remaining;
		if (target > 10) return false;
		const uint id = residentState[0x9680 + target];
		if ((id + 1) * 26 > encounterMonsters.size() ||
				!Data::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
						residentState.data(), residentState.size())) return false;
		if (residentState[0x9e33]) {
			uint16 threshold = 0xff;
			if (_undead.strength) {
				ResidentRandom rng(READ_LE_UINT16(&residentState[0x4a14]));
				if (!rng.range(1, _undead.strength, threshold)) return false;
				WRITE_LE_UINT16(&residentState[0x4a14], rng.seed());
			}
			if (id <= byte(threshold)) {
				++_undead.removed;
				Common::String monsterName;
				uint length = 0;
				while (length < 14 && residentState[0x9e0e + length]) ++length;
				while (length > 1 && residentState[0x9e0e + length - 1] == ' ') --length;
				for (uint i = 0; i < length; ++i) monsterName += char(residentState[0x9e0e + i]);
				engine.clearMenu2Cells(1, 15, 38, 17);
				const Common::String message = monsterName + " is eradicated!";
				if (!engine.drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
				residentState[0x9fcc] = 1;
				residentState[0x9fce] = target;
				if (!Game::addCombatMonsterRewards(residentState.data(), residentState.size()) ||
						!Game::removeCombatMonsterSlot(residentState.data(), residentState.size()) ||
						!redrawCombatMonsters()) return false;
				return playSound(8, [this]() {
					auto &state = g_engine->playResidentState();
					if (!Game::finishCombatReserveDeath(state.data(), state.size(), false)) return false;
					state[0x9fcc] = 0;
					g_engine->updateScreen();
					return pace(kBanish);
				});
			}
		}
		if (++_undead.target == 11) break;
	}
	return _undead.removed ? finishSpell() : spellMessage(false, kCastResult);
}

} // namespace Views
} // namespace MM2
} // namespace MM
