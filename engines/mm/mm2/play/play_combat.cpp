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
#include <functional>
#include "mm/mm2/play/play_services.h"

namespace MM {
namespace MM2 {

bool MM2Engine::startCombatRound() {
	KeybindingModeScope keybindingMode(KBMODE_COMBAT);
	Common::Array<byte> &encounterMonsters = _encounterMonsters;
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	MonsterAnimationServices &monsterAnimationServices = *_monsterAnimationServices;
	_playResidentState[0x3ce] = 2;
	_playResidentState[0x54a6] = 0;
	_playResidentState[0x9fcc] = 0;
	clearMenu2Cells(1, 1, 0x26, 0x11);
	const byte border = _playResidentState[0x33e];
	drawTextHorizontalBorder(0, 0x27, 0x0e, border);
	drawTextVerticalBorder(0, 0x0e, 0x0f, border);
	drawTextHorizontalBorder(0x0f, 0x27, 2, border);
	drawText(0, 0x10, glyphString(0x0b), border, false);
	drawText(0x27, 0x10, glyphString(0x0b), border, false);
	drawText(0x27, 9, glyphString(0x0b), border, false);
	drawText(0x1b, 0, glyphString(5), border, false);
	drawText(0x10, 1, "D-Delay P-Prot Q-Quick", _playResidentState[0x346], false);
	const byte frameColor = _playResidentState[0x345];
	drawText(1, 1, glyphString(0x10), frameColor, false);
	drawText(0x0e, 1, glyphString(0x11), frameColor, false);
	drawText(1, 0x0d, glyphString(0x12), frameColor, false);
	drawText(0x0e, 0x0d, glyphString(0x13), frameColor, false);
	for (uint column = 2; column < 0x0e; ++column) {
		drawText(column, 1, glyphString(0x0e), frameColor, false);
		drawText(column, 0x0d, glyphString(0x0f), frameColor, false);
	}
	for (uint row = 2; row < 0x0d; ++row) {
		drawText(1, row, glyphString(0x14), frameColor, false);
		drawText(0x0e, row, glyphString(0x15), frameColor, false);
	}
	if (!Formats::setupCombatFrontRanks(_playResidentState.data(), _playResidentState.size()) ||
			!Formats::setupCombatMonsterSlots(_playResidentState.data(), _playResidentState.size(),
				encounterMonsters.data(), encounterMonsters.size()))
		return false;
	{
		Formats::ResidentRandom rng(READ_LE_UINT16(&_playResidentState[0x4a14]));
		uint16 first;
		const bool valid = rng.range(1, READ_LE_UINT16(&_playResidentState[0x426]), first);
		WRITE_LE_UINT16(&_playResidentState[0x4a14], rng.seed());
		if (!valid) return false;
		_playResidentState[0x9fcf] = byte(first - 1);
	}
	if (!monsterAnimationServices.drawAnimationFrame(0, 0x10, 0x0c)) return false;
	static const char *const statusNames[] = {"Enca", "Mdls", "Held", "Aslp", "Afrd", "Weak", "Siln", "Hurt"};
	const byte textColor = _playResidentState[0x346];
	Common::String monsterRows[11];
	auto redrawCombatMonsterRow = [&](uint i) {
		if (i >= _playResidentState[0x508]) {
			clearMenu2Cells(0x10, i + 3, 0x26, i + 3);
			return true;
		}
		const uint id = _playResidentState[0x9680 + i];
		if (!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
				_playResidentState.data(), _playResidentState.size())) return false;
		const byte *name = _playResidentState.data() + 0x9e0e;
		uint length = 0;
		while (length < 16 && name[length]) ++length;
		if (length == 16) --length;
		uint trimmed = length;
		while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
		Common::String text;
		if (i == 10) {
			const byte reserve = _playResidentState[0x508] - 10;
			text = Common::String::format("+%u ", reserve);
			for (uint n = 0; n < trimmed; ++n) text += char(name[n]);
			if (reserve != 1) {
				if (!trimmed) return false;
				if (name[trimmed - 1] != 's') text += 's';
			}
			text += ' ';
		} else {
			text += char(i < _playResidentState[0x9fc5] ? 0x17 : ' ');
			text += char('A' + i);
			text += ") ";
			const byte status = _playResidentState[0x9f86 + i];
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
		monsterRows[i] = text;
		drawText(0x10, i + 3, text, textColor, false);
	return true;
	};
	auto redrawCombatMonsters = [&]() {
		for (uint i = 0; i < 11; ++i)
			if (!redrawCombatMonsterRow(i)) return false;
		return true;
	};
	auto redrawCombatParty = [&]() {
	for (uint i = 0; i < 8; ++i) {
		const uint column = (i & 1) ? 0x14 : 1;
		const uint row = 0x13 + i / 2;
		if (i >= READ_LE_UINT16(&_playResidentState[0x426])) {
			clearMenu2Cells(column, row, column + 0x12, row);
			continue;
		}
		const uint slot = READ_LE_UINT16(&_playResidentState[0x416 + 2 * i]);
		if (slot >= 48) return false;
		const byte *character = _playResidentState.data() + 0x7e20 + 0x82 * slot;
		Common::String name;
		for (uint j = 0; j < 0x82 && character[j]; ++j) name += char(character[j]);
		const Common::String prefix = glyphString(i < _playResidentState[0x549d] ? 0x17 : ' ') +
			Common::String::format("%u)", i + 1);
		const Common::String label = " " + name + " ";
		drawText(column, row, prefix, textColor, false);
		if (character[0x26])
			drawText(column + 3, row, label, 0, textColor, false);
		else
			drawText(column + 3, row, label, textColor, false);
		const uint hp = READ_LE_UINT16(character + 0x5e);
		const Common::String hpText = hp < 1000 ? Common::String::format("/%-3u", hp) : "/+++";
		drawText(column + 3 + label.size(), row, hpText, textColor, false);
	}
	return true;
	};
	auto applySpellMonsters = [&](byte count, byte first, byte kind, const Common::String &casterName) {
		byte *state = _playResidentState.data();
		if (state[0x508] < count) count = state[0x508];
		const byte end = state[0x9fca] ? 11 : 10;
		if (state[0x9fc3] == 2) state[0x9fc3] = 0;
		else {
			clearMenu2Cells(1, 15, 38, 17);
			const Common::String message = casterName + " casts a spell:";
			if (!drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
		}
		const uint16 damage = READ_LE_UINT16(state + 0x9fc6);
		const byte mode = state[0x9fc3];
		static const char *const effects[] = {"silenced", "weakened", "frightened", "slept", "held", "mindless", "encased", "killed", "disintegrated"};
		static const byte masks[] = {2, 4, 8, 16, 32, 64, 128};
		do {
			if (first > 10) return false;
			clearMenu2Cells(1, 17, 38, 17);
			state[0x9fce] = first;
			const uint id = state[0x9680 + first];
			if ((id + 1) * 26 > encounterMonsters.size() ||
					!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26, state, _playResidentState.size())) return false;
			bool resisted = false;
			Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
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
				if (!Formats::applyCombatMonsterDamage(state, _playResidentState.size(), death)) return false;
			} else {
				const byte effect = --state[0x9fc2];
				if (effect >= ARRAYSIZE(effects)) return false;
				message += Common::String(" is ") + effects[effect] + "!";
				if (effect < 7) state[0x9f86 + first] |= masks[effect];
				else { state[0x9fcc] = 1; death = true; }
				++state[0x9fc2];
			}
			if (!drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
			if (death) {
				if (!Formats::addCombatMonsterRewards(state, _playResidentState.size())) return false;
				if (!state[0x9fcc]) {
					const Common::String removal = name + (state[0x54a6] ? " runs away!" : " goes down!");
					if (!drawPlayWrappedText(removal.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
				}
				if (!Formats::removeCombatMonsterSlot(state, _playResidentState.size()) || !redrawCombatMonsters()) return false;
				playPlaySoundEffect(8);
				if (!Formats::finishCombatReserveDeath(state, _playResidentState.size(), !state[0x9fc3])) return false;
				state[0x9fcc] = 0;
				--first;
			}
			if (!resisted && !redrawCombatMonsters()) return false;
			WRITE_LE_UINT16(state + 0x9fc6, damage);
			state[0x9fc3] = mode;
			--count;
			++first;
			g_engine->updateScreen();
			while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
			waitPlayKeyboard(uint16(state[0x3d3] * 25 + 1));
		} while (count && first != end && first < state[0x508]);
		state[0x9fca] = 0;
		state[0x9fce] = 0;
		return !shouldQuit();
	};
	auto showCombatVictory = [&]() {
		_playResidentState[0x509] = 1;
		_playResidentState[0x434] = 0;
		if (_playResidentState[0x5494] || _playResidentState[0x5497]) {
			if (!Formats::WorldData::loadResidentItemRecords(_playResidentState.data(), _playResidentState.size()) ||
					!Formats::generateVictoryItems(_playResidentState.data(), _playResidentState.size())) return false;
		}
		if (!Formats::shareCombatExperience(_playResidentState.data(), _playResidentState.size())) return false;
		clearMenu2Cells(0x10, 3, 0x26, 0x0d);
		for (uint column = 0x10; column <= 0x26; ++column) {
			drawText(column, 4, glyphString(5), _playResidentState[0x341], false);
			drawText(column, 0x0c, glyphString(5), _playResidentState[0x341], false);
		}
		drawText(0x18, 5, "Victory!", textColor, false);
		drawText(0x10, 7, "Your party has won its", textColor, false);
		const uint16 counter = READ_LE_UINT16(&_playResidentState[0x410]) + 1;
		WRITE_LE_UINT16(&_playResidentState[0x410], counter);
		const int remainder = int16(counter) % 10;
		const char *suffix = remainder == 1 && counter != 11 ? "st" :
			remainder == 2 && counter != 12 ? "nd" : remainder == 3 && counter != 13 ? "rd" : "th";
		drawText(0x16, 8, Common::String::format("%u%s battle.", counter, suffix), textColor, false);
		drawText(0x10, 10, "Each survivor receives", textColor, false);
		const uint32 experience = READ_LE_UINT32(&_playResidentState[0xfbe]);
		drawText(0x10, 11, Common::String::format("%u experience p%s", experience,
			experience < 100000 ? "oints" : "ts"), textColor, false);
		g_engine->updateScreen();
		playPlaySoundEffect(3);
		waitPlayKeyboard(50);
		return !shouldQuit();
	};
	auto finishCombatRound = [&]() {
		if (!_playResidentState[0x508]) return showCombatVictory();
		if ((_playResidentState[0x547e] || _playResidentState[0x9fc8]) &&
				!Formats::WorldData::applyPartyRetreat(_playResidentState.data(), _playResidentState.size())) return false;
		return true;
	};
	for (;;) {
	if (shouldQuit()) return false;
	if (!Formats::beginCombatRound(_playResidentState.data(), _playResidentState.size()) ||
			!redrawCombatMonsters() || !redrawCombatParty()) return false;
	g_engine->updateScreen();
	for (;;) {
	Formats::CombatNextTurn nextTurn;
	if (!Formats::selectCombatNextTurn(_playResidentState.data(), _playResidentState.size(), nextTurn))
		return false;
	if (nextTurn == Formats::kCombatRoundDone) {
		bool finished;
		if (!Formats::checkCombatFinished(_playResidentState.data(), _playResidentState.size(), finished)) return false;
		if (finished) return finishCombatRound();
		break;
	}
	if (nextTurn == Formats::kCombatMonsterTurn) {
		Formats::CombatMonsterTurnStage stage;
		if (!Formats::beginCombatMonsterTurn(_playResidentState.data(), _playResidentState.size(),
				encounterMonsters.data(), encounterMonsters.size(), stage)) return false;
		clearMenu2Cells(1, 15, 38, 17);
		if (stage == Formats::kMonsterStatusSpell) {
			static const uint16 encaseDamage[] = {10, 20, 40, 80};
			static const byte encaseKind[] = {6, 5, 4, 5};
			byte effect = _playResidentState[0x9fc9];
			if (effect) --effect;
			if (effect >= ARRAYSIZE(encaseDamage)) return false;
			_playResidentState[0x9fc3] = 2;
			WRITE_LE_UINT16(&_playResidentState[0x9fc6], encaseDamage[effect]);
			if (!applySpellMonsters(1, _playResidentState[0x9fd0], encaseKind[effect], Common::String())) return false;
		}
		if (stage == Formats::kMonsterFlee) {
			_playResidentState[0x54a6] = 1;
			if (!_playResidentState[0x9fcc]) {
				Common::String name;
				uint length = 0;
				while (length < 14 && _playResidentState[0x9e0e + length]) ++length;
				while (length > 1 && _playResidentState[0x9e0e + length - 1] == ' ') --length;
				for (uint i = 0; i < length; ++i) name += char(_playResidentState[0x9e0e + i]);
				name += " runs away!";
				if (!drawPlayWrappedText(name.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
			}
			if (!Formats::removeCombatMonsterSlot(_playResidentState.data(), _playResidentState.size()) ||
					!redrawCombatMonsters()) return false;
			playPlaySoundEffect(8);
			_playResidentState[0x54a6] = 0;
			g_engine->updateScreen();
			while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
			waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
		}
		if (stage == Formats::kMonsterChooseAction) {
			const byte index = _playResidentState[0x9fd0];
			drawText(0x10, index + 3, monsterRows[index], 0, textColor, false);
			_playResidentState[0x9fcc] = 1;
			Formats::CombatMonsterAction action;
			if (!Formats::chooseMonsterAction(_playResidentState.data(), _playResidentState.size(), action))
				return false;
			if (action == Formats::kMonsterSpecial) {
				const byte effect = _playResidentState[0x9e24];
				const bool area = effect < 2 || (effect >= 3 && effect <= 9) || effect == 14 || effect == 17 ||
					effect == 18 || effect == 22 || effect == 24 || effect == 26 || effect == 29 || effect == 31;
				if (Formats::isMonsterSpellBlocked(effect, _playResidentState[0x9f86 + index],
						_playResidentState[0x59c8])) {
					clearMenu2Cells(1, 15, 38, 17);
					if (!drawPlayWrappedText("*** Spell Failed ***", 0, 0, 39, 24, 15, 16, 0, textColor, 0)) return false;
					playPlaySoundEffect(9);
					g_engine->updateScreen();
					while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
					waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
				} else if (area || effect == 2 || (effect >= 10 && effect <= 13) || effect == 15 || effect == 16 ||
						effect == 19 || effect == 20 || effect == 21 || effect == 23 || effect == 25 ||
						effect == 27 || effect == 28 || effect == 30) {
					clearMenu2Cells(1, 15, 38, 17);
					const byte *name = _playResidentState.data() + 0x9e0e;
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
					if (!drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
					if (effect == 2 || (effect >= 11 && effect <= 13)) {
						const bool applied = effect == 2 ? Formats::applyMonsterCurse(_playResidentState.data(), _playResidentState.size()) :
							Formats::applyPartySpecial(_playResidentState.data(), _playResidentState.size());
						if (!applied) return false;
					} else if (area || effect == 15 || effect == 21 || effect == 23 || effect == 25 || effect == 27) {
						if (!Formats::prepareMonsterSpecial(_playResidentState.data(), _playResidentState.size(), effect)) return false;
						byte juggleCount = 0;
						if (effect == 14) {
							Formats::ResidentRandom juggleRng(READ_LE_UINT16(&_playResidentState[0x4a14]));
							uint16 roll;
							if (!juggleRng.range(1, 8, roll)) return false;
							WRITE_LE_UINT16(&_playResidentState[0x4a14], juggleRng.seed());
							juggleCount = byte(roll);
						}
						if (effect == 9) {
							WRITE_LE_UINT16(&_playResidentState[0x9fd4],
								(READ_LE_UINT16(&_playResidentState[0x9faa + index * 2]) >> 1) + 1);
						} else if (effect == 29) {
							if (!Formats::rollFrenzyDamage(_playResidentState.data(), _playResidentState.size())) return false;
						} else if (effect == 25) WRITE_LE_UINT16(&_playResidentState[0x9fd4], 1000);
						else if (effect == 27) {
							Formats::ResidentRandom damageRng(READ_LE_UINT16(&_playResidentState[0x4a14]));
							uint16 roll;
							if (!damageRng.range(1, 15, roll)) return false;
							WRITE_LE_UINT16(&_playResidentState[0x4a14], damageRng.seed());
							WRITE_LE_UINT16(&_playResidentState[0x9fd4], roll + 1);
						} else if ((!area || effect == 14 || effect == 17 || effect == 18 || effect == 22 || effect == 26) &&
								!Formats::rollSpecialDamage(_playResidentState.data(), _playResidentState.size(),
								effect == 14 ? 3 : effect == 15 || effect == 17 || effect == 18 ? 6 : effect == 22 ? 12 : effect == 26 ? 20 : effect == 21 ? 40 : 50)) return false;
						const uint16 originalDamage = READ_LE_UINT16(&_playResidentState[0x9fd4]);
						const byte savedTarget = _playResidentState[0x9fcf];
						const byte savedReduction = _playResidentState[0x54ac], savedMagic = _playResidentState[0x54a8], savedResistance = _playResidentState[0x54ad];
						byte targets[8] = {}, targetCount = 1;
						if (area) {
							if (!Formats::selectSpecialArea(_playResidentState.data(), _playResidentState.size(), targets, targetCount)) return false;
						} else {
							if (!Formats::selectRandomPartyTarget(_playResidentState.data(), _playResidentState.size())) return false;
							targets[0] = _playResidentState[0x9fcf];
						}
						for (byte targetIndex = 0; targetIndex < targetCount; ++targetIndex) {
						_playResidentState[0x9fcf] = targets[targetIndex];
						if (area && (targets[targetIndex] >= _playResidentState[0x426] ||
								_playResidentState[0x7e20 + READ_LE_UINT16(&_playResidentState[0x416 + targets[targetIndex] * 2]) * 0x82 + 0x26] >= 0x80)) {
							while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
							waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
							continue;
						}
						const uint16 slot = READ_LE_UINT16(&_playResidentState[0x416 + _playResidentState[0x9fcf] * 2]);
						if (slot >= 48) return false;
						const uint16 record = 0x7e20 + slot * 0x82;
						uint16 damage = originalDamage;
						if (_playResidentState[0x3e6]) damage >>= 1;
						if (!_playResidentState[0x54a4] && _playResidentState[0x3e5]) damage >>= 1;
						WRITE_LE_UINT16(&_playResidentState[0x9fd4], damage);
						if (!Formats::WorldData::applyCharacterDamage(_playResidentState.data(), _playResidentState.size(),
								record, damage, _playResidentState[0x54ac], _playResidentState[0x54a8], _playResidentState[0x54ad])) return false;
						clearMenu2Cells(1, 16, 38, 17);
						Common::String targetName;
						uint nameLength = 0;
						while (nameLength < 14 && _playResidentState[record + nameLength]) ++nameLength;
						while (nameLength > 1 && _playResidentState[record + nameLength - 1] == ' ') --nameLength;
						for (uint nameIndex = 0; nameIndex < nameLength; ++nameIndex) targetName += char(_playResidentState[record + nameIndex]);
						Common::String result = targetName;
						if (_playResidentState[0x54a8]) result += " is not affected!";
						else {
							if (_playResidentState[0x54ac] || _playResidentState[0x54ad]) result += " resisted and";
							result += Common::String::format(" takes %u pts", READ_LE_UINT16(&_playResidentState[0x9fd4]));
						}
						if (!drawPlayWrappedText(result.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0)) return false;
						_playResidentState[0x9fd1] = 1;
						if (_playResidentState[record + 0x26] >= 0x40) {
							const Common::String fall = targetName + (_playResidentState[record + 0x26] >= 0x80 ? " is killed!" : " goes down!");
							if (!drawPlayWrappedText(fall.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
							if (_playResidentState[0x549d] < _playResidentState[0x508]) ++_playResidentState[0x549d];
							if (!redrawCombatParty()) return false;
							playPlaySoundEffect(6);
						}
						if (!redrawCombatParty()) return false;
						g_engine->updateScreen();
						while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
						waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
						WRITE_LE_UINT16(&_playResidentState[0x9fd4], originalDamage);
						if (area) {
							_playResidentState[0x54ac] = savedReduction;
							_playResidentState[0x54a8] = savedMagic;
							_playResidentState[0x54ad] = savedResistance;
						}
						}
						_playResidentState[0x9fcf] = savedTarget;
						if (effect == 14 && (!Formats::juggleCombatParty(_playResidentState.data(), _playResidentState.size(), juggleCount) ||
								!redrawCombatParty())) return false;
						if (effect == 9 || effect == 29) {
							_playResidentState[0x9fce] = _playResidentState[0x9fd0];
							_playResidentState[0x9fcc] = 0;
							if (!Formats::addCombatMonsterRewards(_playResidentState.data(), _playResidentState.size())) return false;
							const byte id = _playResidentState[0x9680 + _playResidentState[0x9fce]];
							if (!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
									_playResidentState.data(), _playResidentState.size())) return false;
							Common::String fallen;
							uint fallenLength = 0;
							while (fallenLength < 14 && _playResidentState[0x9e0e + fallenLength]) ++fallenLength;
							while (fallenLength > 1 && _playResidentState[0x9e0e + fallenLength - 1] == ' ') --fallenLength;
							for (uint nameIndex = 0; nameIndex < fallenLength; ++nameIndex) fallen += char(_playResidentState[0x9e0e + nameIndex]);
							fallen += _playResidentState[0x54a6] ? " runs away!" : " goes down!";
							if (!drawPlayWrappedText(fallen.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0) ||
									!Formats::removeCombatMonsterSlot(_playResidentState.data(), _playResidentState.size()) ||
									!redrawCombatMonsters()) return false;
							playPlaySoundEffect(8);
							if (!redrawCombatMonsters()) return false;
						}
					} else {
						if (!Formats::prepareMonsterSpecial(_playResidentState.data(), _playResidentState.size(), effect)) return false;
						const byte resistOffset = _playResidentState[0x54ad];
						const byte mask = effect == 10 ? 0x82 : effect == 16 ? 0x10 : effect == 19 ? 0x81 :
							effect == 20 ? 0xff : effect == 28 ? 2 : 0x20;
						const byte savedTarget = _playResidentState[0x9fcf];
						const byte partyCount = _playResidentState[0x426];
						if (partyCount > 8) return false;
						const bool single = effect == 19 || effect == 20;
						if (single && !Formats::selectSpecialTarget(_playResidentState.data(), _playResidentState.size())) return false;
						const byte target = _playResidentState[0x9fcf];
						for (byte i = 0; i < (single ? 1 : partyCount); ++i) {
							const byte member = single ? target : i;
							const uint16 slot = READ_LE_UINT16(&_playResidentState[0x416 + member * 2]);
							if (slot >= 48) return false;
							const uint16 record = 0x7e20 + slot * 0x82;
							_playResidentState[0x9fcf] = member;
							Formats::SpecialConditionResult result;
							if (!Formats::applySpecialCondition(_playResidentState.data(), _playResidentState.size(), record, mask, result)) return false;
							Common::String memberName;
							uint nameLength = 0;
							while (nameLength < 14 && _playResidentState[record + nameLength]) ++nameLength;
							while (nameLength > 1 && _playResidentState[record + nameLength - 1] == ' ') --nameLength;
							for (uint nameIndex = 0; nameIndex < nameLength; ++nameIndex) memberName += char(_playResidentState[record + nameIndex]);
							memberName += result == Formats::kSpecialUnaffected ? " is not affected!" :
								result == Formats::kSpecialResisted ? " resisted!" : effect == 10 ? " turns to stone" :
								effect == 16 ? " falls asleep" : effect == 19 ? " dies" : effect == 20 ? " is eradicated!!" :
								effect == 28 ? " is silenced" : " is paralyzed";
							if (!drawPlayWrappedText(memberName.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0) || !redrawCombatParty()) return false;
							g_engine->updateScreen();
							while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
							waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
							if (!single) {
								clearMenu2Cells(1, 16, 38, 17);
								_playResidentState[0x54ac] = _playResidentState[0x54a8] = 1;
								_playResidentState[0x54ad] = resistOffset;
							}
						}
						_playResidentState[0x9fcf] = savedTarget;
					}
					if (effect >= 11 && effect <= 13) {
						g_engine->updateScreen();
						while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
						waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
					}
				} else {
					return false;
				}
			}
			if (action == Formats::kMonsterAdvance) {
				clearMenu2Cells(1, 15, 38, 17);
				Formats::CombatAdvanceResult result;
				if (!Formats::advanceCombatMonster(_playResidentState.data(), _playResidentState.size(),
						encounterMonsters.data(), encounterMonsters.size(), result)) return false;
				if (result == Formats::kCombatAdvanceSwap) {
					const byte moved = _playResidentState[0x9fd0];
					if (!redrawCombatMonsterRow(moved)) return false;
					drawText(0x10, moved + 3, monsterRows[moved], 0, textColor, false);
					_playResidentState[0x9fcc] = 1;
					clearMenu2Cells(1, 15, 38, 17);
					const byte id = _playResidentState[0x9680 + moved];
					if (!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
							_playResidentState.data(), _playResidentState.size())) return false;
				}
				const byte *name = _playResidentState.data() + 0x9e0e;
				uint length = 0;
				while (length < 14 && name[length]) ++length;
				while (length > 1 && name[length - 1] == ' ') --length;
				Common::String message;
				for (uint i = 0; i < length; ++i) message += char(name[i]);
				message += result == Formats::kCombatAdvanceSwap ? " advances!" :
					result == Formats::kCombatAdvanceExpand ? " adds friends!" : " waits for opening!";
				if (!drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
				if (result != Formats::kCombatAdvanceWait && !redrawCombatMonsters()) return false;
				g_engine->updateScreen();
				while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
				waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
			}
			if (action == Formats::kMonsterMelee || action == Formats::kMonsterRanged) {
				const bool rangedAttack = action == Formats::kMonsterRanged;
				_playResidentState[0x54a4] = rangedAttack;
				if (rangedAttack && !Formats::selectRandomPartyTarget(_playResidentState.data(), _playResidentState.size()))
					return false;
				_playResidentState[0x9fc3] = 0;
				if ((!rangedAttack && !Formats::selectCombatMeleeTarget(_playResidentState.data(), _playResidentState.size())) ||
						!Formats::rollMonsterWeaponAttack(_playResidentState.data(), _playResidentState.size()))
					return false;
				const uint target = _playResidentState[0x9fcf];
				const uint16 slot = READ_LE_UINT16(&_playResidentState[0x416 + target * 2]);
				if (slot >= 48) return false;
				const uint16 record = 0x7e20 + slot * 0x82;
				Common::String monsterName;
				uint nameLength = 0;
				while (nameLength < 14 && _playResidentState[0x9e0e + nameLength]) ++nameLength;
				while (nameLength > 1 && _playResidentState[0x9e0e + nameLength - 1] == ' ') --nameLength;
				for (uint i = 0; i < nameLength; ++i) monsterName += char(_playResidentState[0x9e0e + i]);
				Common::String targetName;
				uint targetLength = 0;
				while (targetLength < 0x82 && _playResidentState[record + targetLength])
					targetName += char(_playResidentState[record + targetLength++]);
				if (targetLength == 0x82) return false;
				static const char *const verbs[] = {"attacks", "fights", "charges", "battles",
					"thrusts at", "slashes at", "strikes at", "engages"};
				const char *verb = "shoots";
				if (!rangedAttack) {
					Formats::ResidentRandom verbRng(READ_LE_UINT16(&_playResidentState[0x4a14]));
					uint16 verbIndex;
					const bool validVerb = verbRng.range(1, 8, verbIndex);
					WRITE_LE_UINT16(&_playResidentState[0x4a14], verbRng.seed());
					if (!validVerb) return false;
					verb = verbs[verbIndex - 1];
				}
				const Common::String attackMessage = monsterName + " " + verb + " " + targetName;
				if (!drawPlayWrappedText(attackMessage.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
				const uint swings = _playResidentState[0x549c];
				const uint hits = _playResidentState[0x549a];
				uint16 damage = READ_LE_UINT16(&_playResidentState[0x9fd4]);
				Common::String summary = Common::String::format("%u time%s and ", swings, swings > 1 ? "s" : "");
				if (!damage) summary += "missed!";
				else summary += Common::String::format("hit %u time%s for %u Pt%s", hits, hits > 1 ? "s" : "", damage, damage > 1 ? "s" : "");
				if (!drawPlayWrappedText(summary.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0)) return false;
				g_engine->updateScreen();
				if (!damage) {
					while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
					waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
				} else {
					_playResidentState[0x9fd1] = 0;
					if (_playResidentState[0x3e6]) damage >>= 1;
					if (!rangedAttack && _playResidentState[0x3e5]) damage >>= 1;
					WRITE_LE_UINT16(&_playResidentState[0x9fd4], damage);
					byte reduction = 0, magic = 0, resistance = 0xff;
					if (!Formats::WorldData::applyCharacterDamage(_playResidentState.data(), _playResidentState.size(),
							record, damage, reduction, magic, resistance)) return false;
					const bool fallMessageShown = _playResidentState[record + 0x26] >= 0x40;
					if (fallMessageShown) {
						uint trimmed = targetName.size();
						while (trimmed > 1 && targetName[trimmed - 1] == ' ') --trimmed;
						const Common::String fall = targetName.substr(0, trimmed) +
							(_playResidentState[record + 0x26] >= 0x80 ? " is killed!" : " goes down!");
						if (!drawPlayWrappedText(fall.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
						if (_playResidentState[0x549d] < _playResidentState[0x508]) ++_playResidentState[0x549d];
						if (!redrawCombatParty()) return false;
						playPlaySoundEffect(6);
					}
					bool touch;
					if (!Formats::checkCombatMonsterTouch(_playResidentState.data(), _playResidentState.size(), record, touch))
						return false;
					if (touch) {
						bool applied;
						const byte effect = _playResidentState[0x9e27];
						const bool theft = effect == 1 || effect == 2 || (effect >= 15 && effect <= 19);
						const bool drain = effect >= 20 && effect <= 27;
						const bool item = effect == 13 || effect == 14 || effect == 28;
						const bool resolved = theft ?
							Formats::resolveTheftTouch(_playResidentState.data(), _playResidentState.size(), record, applied) :
							drain ? Formats::resolveDrainTouch(_playResidentState.data(), _playResidentState.size(), record, applied) :
							item ? Formats::resolveItemTouch(_playResidentState.data(), _playResidentState.size(), record, applied) :
							Formats::resolveStatusTouch(_playResidentState.data(), _playResidentState.size(), record, applied);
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
							if (!drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
						}
						if (!redrawCombatParty()) return false;
						playPlaySoundEffect(9);
					}
					if (!redrawCombatParty()) return false;
					g_engine->updateScreen();
					while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
					waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
				}
			}
		}
		if (stage != Formats::kMonsterStatusSpell) {
			_playResidentState[0x54a4] = 0;
			if (_playResidentState[0x9fcc]) {
				const byte index = _playResidentState[0x9fd0];
				drawText(0x10, index + 3, monsterRows[index], textColor, 0, false);
			}
			_playResidentState[0x9fcc] = 0;
		}
		g_engine->updateScreen();
	}
	if (nextTurn == Formats::kCombatPartyTurn) {
		bool canAct;
		if (!Formats::beginCombatPartyTurn(_playResidentState.data(), _playResidentState.size(), canAct)) return false;
		if (canAct) {
		for (;;) {
			if (!Formats::preparePartyCommands(_playResidentState.data(), _playResidentState.size())) return false;
			clearMenu2Cells(1, 15, 38, 17);
			drawText(1, 15, " Options for:", textColor, false);
			const uint index = _playResidentState[0x9fd2];
			const uint slot = READ_LE_UINT16(&_playResidentState[0x416 + index * 2]);
			byte *character = _playResidentState.data() + 0x7e20 + slot * 0x82;
			Common::String name;
			for (uint i = 0; i < 0x82 && character[i]; ++i) name += char(character[i]);
			drawText(2, 16, name, textColor, false);
			static const char *const options[] = {"A-Attack", "F-Fight", "S-Shoot", "C-Cast",
				"U-Use", "B-Block", "R-Run", "E-Exch", "V-View"};
			static const byte columns[] = {15, 15, 15, 24, 24, 24, 32, 32, 32};
			static const byte rows[] = {15, 16, 17, 15, 16, 17, 15, 16, 17};
			uint position = 0;
			auto drawOption = [&](uint option) {
				drawText(columns[position], rows[position], options[option], textColor, false);
				++position;
			};
			if (_playResidentState[0x5495]) { drawOption(0); drawOption(1); }
			if (_playResidentState[0x548b]) drawOption(2);
			if (_playResidentState[0x54a0]) drawOption(3);
			for (uint i = 4; i < 9; ++i) drawOption(i);
			g_engine->updateScreen();
			_playResidentState[0x50ff] = 0xfd;
			uint16 key;
			do {
				if (!scriptServices.animateMonsterInput(key)) return false;
				if (_playResidentState[uint16(0x482b + key)] & 2) key -= 0x20;
			} while (!Formats::isPartyCommandAvailable(_playResidentState.data(), _playResidentState.size(), key));
			if (key == 'A' || key == 'F' || key == 'S' ||
					(key == 1 && (_playResidentState[0x548b] || _playResidentState[0x5495]))) {
				const bool ranged = key == 'S' || (key == 1 && _playResidentState[0x548b]);
				byte target = 0;
				const byte targetCount = MIN<byte>(ranged ? _playResidentState[0x508] : _playResidentState[0x9fc5], 10);
				if ((key == 'F' || key == 'S') && targetCount >= 2) {
					_playResidentState[0x0c40] = byte('A' + targetCount - 1);
					clearMenu2Cells(1, 15, 38, 17);
					const Common::String prompt = Common::String::format("%s which (A - %c)?",
						ranged ? "Shoot" : "Fight", 'A' + targetCount - 1);
					if (!drawPlayWrappedText(prompt.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
					drawText(11, 23, "('ESC' to go back)", textColor, false);
					g_engine->updateScreen();
					uint16 selection;
					do {
						if (!scriptServices.animateMonsterInput(selection)) return false;
						if (_playResidentState[uint16(0x482b + selection)] & 2) selection -= 0x20;
					} while (selection != 0x1b && (selection < 'A' || selection >= 'A' + targetCount));
					scriptServices.drawPlayStatusSeparator();
					if (selection == 0x1b) continue;
					target = byte(selection - 'A');
				}
				if (!Formats::rollPartyWeaponAttack(_playResidentState.data(), _playResidentState.size(),
						encounterMonsters.data(), encounterMonsters.size(), target, ranged)) return false;
				clearMenu2Cells(1, 15, 38, 17);
				uint trimmed = name.size();
				while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
				Common::String monsterName;
				uint monsterLength = 0;
				while (monsterLength < 14 && _playResidentState[0x9e0e + monsterLength]) ++monsterLength;
				while (monsterLength > 1 && _playResidentState[0x9e0e + monsterLength - 1] == ' ') --monsterLength;
				for (uint i = 0; i < monsterLength; ++i) monsterName += char(_playResidentState[0x9e0e + i]);
				class AttackWindow : public Formats::WrappedTextServices, public Formats::TextWindowServices {
					MM2Engine &_engine;
					byte _color;
					bool _highlight = false;
					Formats::TextWindowState _state{0, 0, 39, 24, 1, 15, true};
				public:
					AttackWindow(MM2Engine &engine, byte color) : _engine(engine), _color(color) {}
					byte cursorColumn() const override { return _state.column; }
					byte cursorRow() const override { return _state.row; }
					bool setCursor(byte column, byte row) override { _state.setCursor(column, row); return true; }
					bool writeCharacter(byte character) override { return _state.writeCharacter(character, *this); }
					bool drawCharacter(byte column, byte row, byte character) override {
						_engine.drawText(column, row, glyphString(character), _highlight ? 0 : _color,
							_highlight ? _color : 0, false);
						return true;
					}
					bool scrollWindow() override { return _engine.scrollPlayTextWindow(0, 0, 39, 24, 0); }
					void setHighlight(bool enabled) { _highlight = enabled; }
					bool writeText(const char *text) {
						return Formats::writeWrappedText(text, Common::String(text).size() + 1, 39, 0, *this);
					}
				} attackWindow(*this, textColor);
				for (uint i = 0; i < trimmed; ++i)
					if (!attackWindow.writeCharacter(byte(name[i]))) return false;
				if (!ranged && _playResidentState[0x5496]) {
					if (!attackWindow.writeCharacter(' ')) return false;
					attackWindow.setHighlight(true);
					if (!attackWindow.writeText(_playResidentState[0x5496] == 1 ? "back stabs" : "criticals")) return false;
					attackWindow.setHighlight(false);
					if (!attackWindow.writeCharacter(' ')) return false;
				} else if (!attackWindow.writeText(ranged ? " shoots " : " attacks ")) return false;
				for (uint i = 0; i < monsterLength; ++i)
					if (!attackWindow.writeCharacter(byte(monsterName[i]))) return false;
				const byte restriction = _playResidentState[0x9e30];
				const bool immune = (restriction && character[0x0c] == byte(restriction - 1)) || _playResidentState[0x9e3c];
				const uint16 damage = READ_LE_UINT16(&_playResidentState[0x9fd4]);
				Common::String summary;
				if (immune) summary = monsterName + " is not affected!";
				else {
					const uint swings = _playResidentState[0x549c], hits = _playResidentState[0x549a];
					summary = Common::String::format("%u time%s and ", swings, swings > 1 ? "s" : "");
					if (!damage) summary += "missed!";
					else summary += Common::String::format("hit %u time%s for %u Pt%s", hits, hits > 1 ? "s" : "", damage, damage > 1 ? "s" : "");
				}
				if (!drawPlayWrappedText(summary.c_str(), 0, 0, 39, 24, 1, 16, 0, textColor, 0)) return false;
				if (!immune && damage) {
					bool lethal;
					if (!Formats::applyCombatMonsterDamage(_playResidentState.data(), _playResidentState.size(), lethal)) return false;
					if (lethal) {
						if (!Formats::addCombatMonsterRewards(_playResidentState.data(), _playResidentState.size())) return false;
						if (!_playResidentState[0x9fcc]) {
							const Common::String fall = monsterName + " goes down!";
							if (!drawPlayWrappedText(fall.c_str(), 0, 0, 39, 24, 1, 17, 0, textColor, 0)) return false;
						}
						if (!Formats::removeCombatMonsterSlot(_playResidentState.data(), _playResidentState.size()) ||
								!redrawCombatMonsters()) return false;
						playPlaySoundEffect(8);
						if (!Formats::finishCombatReserveDeath(_playResidentState.data(), _playResidentState.size())) return false;
					}
					if (!redrawCombatMonsters()) return false;
				}
				g_engine->updateScreen();
				while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
				waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
			} else if (key == 'C') {
				drawText(11, 23, "('ESC' to go back)", textColor, false);
				clearMenu2Cells(1, 15, 38, 17);
				_playResidentState[0x428] = 0;
				drawText(2, 15, "Cast Spell Level: ", textColor, false);
				g_engine->updateScreen();
				Formats::TextWindowState window{0, 0, 39, 24, 20, 15, true};
				uint16 flags = READ_LE_UINT16(&_playResidentState[0x4964]);
				uint16 frameIndex = READ_LE_UINT16(&_playResidentState[0x512]);
				ScriptServices::WindowInput input(scriptServices, flags, window, textColor, 0);
				auto readRange = [&](byte firstKey, byte lastKey, byte &result) {
					uint16 word;
					do {
						const bool read = Formats::readAnimatedKey(flags, frameIndex, word, input);
						WRITE_LE_UINT16(&_playResidentState[0x4964], flags);
						WRITE_LE_UINT16(&_playResidentState[0x512], frameIndex);
						if (!read) return false;
						result = byte(word);
					} while (result != 0x1b && (result < firstKey || result > lastKey));
					return true;
				};
				byte levelKey;
				if (!readRange('1', byte(character[0x72] + '0'), levelKey)) return false;
				if (levelKey == 0x1b) { scriptServices.drawPlayStatusSeparator(); continue; }
				if (!input.writeCharacter(levelKey)) return false;
				const byte level = levelKey - '0';
				if (level > 9) return false;
				drawText(12, 16, "Number: ", textColor, false);
				g_engine->updateScreen();
				window.column = 20;
				window.row = 16;
				byte numberKey;
				uint16 spellId;
				do {
					if (!readRange('1', '7', numberKey)) return false;
					if (numberKey == 0x1b) break;
				} while (!Formats::getKnownSpellId(character, 0x82, level, numberKey - '0', spellId));
				if (numberKey == 0x1b) { scriptServices.drawPlayStatusSeparator(); continue; }
				if (!input.writeCharacter(numberKey)) return false;
				const byte *attributes = _worldData.attributesForMap(_playMap);
				if (!attributes || _playX > 15 || _playY > 15) return false;
				const bool ceiling = (attributes[0x20 + _playY * 2 + (_playX > 7)] & (1 << (_playX & 7))) != 0;
				byte spellError;
				if (!Formats::checkSpellRequirements(_playResidentState.data(), _playResidentState.size(), character, 0x82,
						_playResidentState.data() + 0x7d60 + spellId * 2, spellId, ceiling, spellError)) {
					if (spellError) {
						static const char *const messages[] = {"", "", "Not in Combat", "Combat Only", "Outdoors Only", "Not Enough Gems", "Not Enough Pts"};
						if (spellError >= ARRAYSIZE(messages)) return false;
						clearMenu2Cells(1, 15, 38, 17);
						const Common::String message = Common::String("*** ") + messages[spellError] + " ***";
						drawText(16 - strlen(messages[spellError]) / 2, 16, message, textColor, false);
						g_engine->updateScreen();
						waitPlayKeyboard(50);
					}
					scriptServices.drawPlayStatusSeparator();
					continue;
				}
				if (spellId == 54 || spellId == 93) {
					WRITE_LE_UINT16(&_playResidentState[0x9fc6], 0);
					_playResidentState[0x9fc3] = 0;
					_playResidentState[0x396] = 1;
					WRITE_LE_UINT16(&_playResidentState[0x5dd6], 0x7e20 + slot * 0x82);
					if (spellId == 93) _playResidentState[0x9fca] = 1;
					_playResidentState[0x428] = 0;
					drawText(22, 15, "'Return' to cast", textColor, false);
					g_engine->updateScreen();
					uint16 castKey;
					if (!scriptServices.readAnimatedKeyRange(38, 15, 13, 13, castKey)) return false;
					_playResidentState[0x428] = castKey == 13;
					scriptServices.drawPlayStatusSeparator();
					auto failTurn = [&]() {
						clearMenu2Cells(1, 15, 38, 17);
						drawText(14, 16, "* Spell Failed *", textColor, false);
						playPlaySoundEffect(9);
						g_engine->updateScreen();
						waitPlayKeyboard(50);
					};
					if (castKey == 13) {
						if (_playResidentState[0x59c8] & 2) failTurn();
						else if (_playResidentState[0x9fcb]) failTurn();
						else if (!_playResidentState[0x508]) {
							_playResidentState[0x428] = 0;
						} else {
							++_playResidentState[0x9fcb];
							byte strength = spellId == 93 ? 0 : character[0x71];
							if (spellId == 54 && strength < 16) strength <<= 4;
							byte remaining = _playResidentState[0x508];
							if (strength && remaining > 10) remaining = 10;
							byte target = 0, eradicated = 0;
							do {
								if (target > 10) return false;
								const uint id = _playResidentState[0x9680 + target];
								if ((id + 1) * 26 > encounterMonsters.size() ||
										!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
												_playResidentState.data(), _playResidentState.size())) return false;
								if (_playResidentState[0x9e33]) {
									uint16 threshold = 0xff;
									if (strength) {
										Formats::ResidentRandom rng(READ_LE_UINT16(&_playResidentState[0x4a14]));
										if (!rng.range(1, strength, threshold)) return false;
										WRITE_LE_UINT16(&_playResidentState[0x4a14], rng.seed());
									}
									if (id <= byte(threshold)) {
										++eradicated;
										Common::String monsterName;
										uint length = 0;
										while (length < 14 && _playResidentState[0x9e0e + length]) ++length;
										while (length > 1 && _playResidentState[0x9e0e + length - 1] == ' ') --length;
										for (uint i = 0; i < length; ++i) monsterName += char(_playResidentState[0x9e0e + i]);
										clearMenu2Cells(1, 15, 38, 17);
										const Common::String message = monsterName + " is eradicated!";
										if (!drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
										_playResidentState[0x9fcc] = 1;
										_playResidentState[0x9fce] = target;
										if (!Formats::addCombatMonsterRewards(_playResidentState.data(), _playResidentState.size()) ||
												!Formats::removeCombatMonsterSlot(_playResidentState.data(), _playResidentState.size()) ||
												!redrawCombatMonsters()) return false;
										playPlaySoundEffect(8);
										if (!Formats::finishCombatReserveDeath(_playResidentState.data(), _playResidentState.size(), false)) return false;
										_playResidentState[0x9fcc] = 0;
										--target;
										g_engine->updateScreen();
										while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
										waitPlayKeyboard(uint16(_playResidentState[0x3d3] * 25 + 1));
									}
								}
								++target;
								if (target == 11) remaining = 1;
								--remaining;
							} while (remaining);
							if (!eradicated) failTurn();
						}
					}
					_playResidentState[0x9fca] = 0;
					if (_playResidentState[0x428] &&
							(!Formats::applySpellCosts(_playResidentState.data(), _playResidentState.size(), character, 0x82) || !redrawCombatParty())) return false;
					_playResidentState[0x396] = 0;
					scriptServices.drawPlayStatusSeparator();
					if (!_playResidentState[0x428]) continue;
					break;
				}
				Formats::CombatSpellEffect effect;
				const bool monsterSpell = Formats::getCombatSpellEffect(spellId, effect);
				const bool selectMonster = effect.selectMonster, rearOnly = effect.rearOnly, areaReserve = effect.areaReserve;
				byte spellCount = effect.count, spellKind = effect.kind, sides = effect.sides, bonus = effect.bonus, status = effect.status;
				const uint16 fixedDamage = effect.fixedDamage, randomLow = effect.randomLow, randomHigh = effect.randomHigh, randomBonus = effect.randomBonus;
				if (monsterSpell) {
					WRITE_LE_UINT16(&_playResidentState[0x9fc6], 0);
					_playResidentState[0x9fc3] = 0;
					_playResidentState[0x396] = 1;
					WRITE_LE_UINT16(&_playResidentState[0x5dd6], 0x7e20 + slot * 0x82);
					_playResidentState[0x428] = 0;
					const byte available = MIN<byte>(_playResidentState[0x508], 10);
					const bool single = !selectMonster || available == 1;
					if (single) drawText(22, 15, "'Return' to cast", textColor, false);
					else drawText(23, 16, Common::String::format("On which (A-%c)?", 'A' + available - 1), textColor, false);
					g_engine->updateScreen();
					uint16 inputKey;
					if (single) {
						if (!scriptServices.readAnimatedKeyRange(38, 15, 13, 13, inputKey)) return false;
					} else {
						do {
							if (!scriptServices.animateMonsterInput(inputKey)) return false;
							if (_playResidentState[uint16(0x482b + inputKey)] & 2) inputKey -= 0x20;
						} while (inputKey != 0x1b && (inputKey < 'A' || inputKey >= 'A' + available));
					}
					if (inputKey != 0x1b) _playResidentState[0x428] = 1;
					const byte target = single ? 0 : byte(inputKey - 'A');
					const bool blocked = _playResidentState[0x428] && (_playResidentState[0x59c8] & 2);
					auto failCast = [&]() {
						clearMenu2Cells(1, 15, 38, 17);
						drawText(14, 16, "* Spell Failed *", textColor, false);
						playPlaySoundEffect(9);
						g_engine->updateScreen();
						waitPlayKeyboard(50);
					};
					if (single) scriptServices.drawPlayStatusSeparator();
					if (single && blocked) failCast();
					if (selectMonster) scriptServices.drawPlayStatusSeparator();
					if (blocked && selectMonster) failCast();
					if (inputKey != 0x1b && !blocked) {
						if (!available) {
							_playResidentState[0x428] = 0;
						} else if (rearOnly && target < _playResidentState[0x9fc5]) failCast();
						else if (spellId == 9) {
							const uint id = _playResidentState[0x9680 + target];
							if ((id + 1) * 26 > encounterMonsters.size() ||
									!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
											_playResidentState.data(), _playResidentState.size())) return false;
							Common::String monsterName;
							uint length = 0;
							while (length < 14 && _playResidentState[0x9e0e + length]) ++length;
							while (length > 1 && _playResidentState[0x9e0e + length - 1] == ' ') --length;
							for (uint i = 0; i < length; ++i) monsterName += char(_playResidentState[0x9e0e + i]);
							clearMenu2Cells(1, 15, 38, 17);
							drawText(1, 15, Common::String::format("#%u ", id) + monsterName + ":", textColor, false);
							drawText(1, 16, Common::String::format("HP = %u", READ_LE_UINT16(&_playResidentState[0x9faa + target * 2])), textColor, false);
							drawText(10, 16, Common::String::format("AC = %u", _playResidentState[0x9e2c]), textColor, false);
							drawText(1, 17, Common::String::format("Undead (%c)", _playResidentState[0x9e33] ? 'Y' : 'N'), textColor, false);
							drawText(22, 15, Common::String::format("Special Power (%c)", _playResidentState[0x9e26] ? 'Y' : 'N'), textColor, false);
							drawText(21, 16, Common::String::format("Bonus on Touch (%c)", _playResidentState[0x9e27] ? 'Y' : 'N'), textColor, false);
							drawText(19, 17, Common::String::format("Magic Resistance (%c)", _playResidentState[0x9e31] ? 'Y' : 'N'), textColor, false);
							g_engine->updateScreen();
							uint16 ignoredKey;
							if (!scriptServices.animateMonsterInput(ignoredKey)) return false;
						} else {
							Formats::ResidentRandom rng(READ_LE_UINT16(&_playResidentState[0x4a14]));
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
							if (spellId == 90) rolled = READ_LE_UINT16(&_playResidentState[0x9faa + target * 2]) >> 1;
							if (status == 0xff) {
								uint16 statusRoll;
								if (!rng.range(1, 9, statusRoll)) return false;
								status = byte(statusRoll);
								if (status == 7) {
									if (!rng.range(1, 4, statusRoll)) return false;
									_playResidentState[0x9fc9] = byte(statusRoll);
								}
							}
							WRITE_LE_UINT16(&_playResidentState[0x4a14], rng.seed());
							if (status) {
								_playResidentState[0x9fc2] = status;
								_playResidentState[0x9fc3] = 1;
								if (spellId == 74 || spellId == 82 || spellId == 84 || spellId == 88)
									_playResidentState[0x9fc9] = spellId == 74 ? 1 : spellId == 82 ? 2 : spellId == 84 ? 3 : 4;
							}
							if (!spellCount) {
								const byte levelValue = character[0x71];
								spellCount = levelValue < 7 ? levelValue + 4 : levelValue >= available ? 11 : 10;
							}
							if (areaReserve) { ++_playResidentState[0x9fca]; spellCount = _playResidentState[0x508]; }
							WRITE_LE_UINT16(&_playResidentState[0x9fc6], rolled);
							uint trimmed = name.size();
							while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
							Common::String casterName;
							for (uint i = 0; i < trimmed; ++i) casterName += name[i];
							if (!applySpellMonsters(spellCount, target, spellKind, casterName)) return false;
							if (spellId == 86) {
								const int16 count = int16(READ_LE_UINT16(&_playResidentState[0x426]));
								if (count > 8) return false;
								Formats::ResidentRandom healingRng(READ_LE_UINT16(&_playResidentState[0x4a14]));
								for (int i = 0; i < count; ++i) {
									const uint16 memberSlot = READ_LE_UINT16(&_playResidentState[0x416 + i * 2]);
									if (memberSlot >= 48) return false;
									byte *member = _playResidentState.data() + 0x7e20 + memberSlot * 0x82;
									uint16 healing;
									if (!healingRng.range(1, 91, healing)) return false;
									healing += 9;
									WRITE_LE_UINT16(&_playResidentState[0x9fc6], healing);
									if (member[0x26] < 0x80) {
										member[0x26] &= 0x2f;
										const uint16 hp = uint16(READ_LE_UINT16(member + 0x5e) + healing);
										WRITE_LE_UINT16(member + 0x5e, MIN<uint16>(hp, READ_LE_UINT16(member + 0x74)));
									}
								}
								WRITE_LE_UINT16(&_playResidentState[0x4a14], healingRng.seed());
							}
						}
					}
					if (_playResidentState[0x428] &&
							(!Formats::applySpellCosts(_playResidentState.data(), _playResidentState.size(), character, 0x82) || !redrawCombatParty())) return false;
					_playResidentState[0x396] = 0;
					scriptServices.drawPlayStatusSeparator();
					if (!_playResidentState[0x428]) continue;
					break;
				}
				if (spellId == 56 || spellId == 76) {
					WRITE_LE_UINT16(&_playResidentState[0x9fc6], 0);
					_playResidentState[0x9fc3] = 0;
					_playResidentState[0x396] = 1;
					WRITE_LE_UINT16(&_playResidentState[0x5dd6], 0x7e20 + slot * 0x82);
					_playResidentState[0x428] = 0;
					const uint16 count = READ_LE_UINT16(&_playResidentState[0x426]);
					if (!count || count > 8) return false;
					const bool single = count == 1;
					if (single) drawText(22, 15, "'Return' to cast", textColor, false);
					else drawText(24, 15, Common::String::format("On whom (1-%u)?", count), textColor, false);
					g_engine->updateScreen();
					uint16 selectedKey;
					if (!scriptServices.readAnimatedKeyRange(38, 15, single ? 13 : '1', single ? 13 : byte('0' + count), selectedKey)) return false;
					const byte targetKey = byte(selectedKey);
					if (targetKey != 0x1b) _playResidentState[0x428] = 1;
					const bool blocked = _playResidentState[0x428] && (_playResidentState[0x59c8] & 2);
					if (single) scriptServices.drawPlayStatusSeparator();
					auto showCast2Failure = [&]() {
						clearMenu2Cells(1, 15, 38, 17);
						drawText(14, 16, "* Spell Failed *", textColor, false);
						playPlaySoundEffect(9);
						g_engine->updateScreen();
						waitPlayKeyboard(50);
					};
					if (single && blocked) showCast2Failure();
					scriptServices.drawPlayStatusSeparator();
					if (blocked) showCast2Failure();
					else if (targetKey != 0x1b) {
						const byte target = single ? 0 : targetKey - '1';
						const uint16 targetSlot = READ_LE_UINT16(&_playResidentState[0x416 + target * 2]);
						if (targetSlot >= 48) return false;
						byte *member = _playResidentState.data() + 0x7e20 + targetSlot * 0x82;
						if (spellId == 56) {
							member[0x71] += 6;
							clearMenu2Cells(1, 15, 38, 17);
							drawText(15, 16, "* Done *", textColor, false);
							g_engine->updateScreen();
							waitPlayKeyboard(50);
						} else {
							bool applied = false;
							if (!_playResidentState[0x9fc1]) {
								++_playResidentState[0x9fc1];
								if (!member[0x26]) {
									member[0x26] = 0x40;
									if (member[0x73]) {
										--member[0x73];
										WRITE_LE_UINT16(member + 0x5e, 0);
										WRITE_LE_UINT16(&_playResidentState[0x9fc6], (uint16(member[0x4c]) + member[0x4d] + 10) * 2);
										++_playResidentState[0x9fc0];
										uint trimmed = name.size();
										while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
										Common::String casterName;
										for (uint i = 0; i < trimmed; ++i) casterName += name[i];
										if (!applySpellMonsters(10, 0, 0, casterName)) return false;
										applied = true;
									}
								}
							}
							if (!applied) showCast2Failure();
						}
					}
					if (_playResidentState[0x428] &&
							(!Formats::applySpellCosts(_playResidentState.data(), _playResidentState.size(),
									_playResidentState.data() + 0x7e20 + slot * 0x82, 0x82) || !redrawCombatParty())) return false;
					_playResidentState[0x396] = 0;
					scriptServices.drawPlayStatusSeparator();
					if (!_playResidentState[0x428]) continue;
					break;
				}
				if (spellId == 51 || spellId == 53 || spellId == 55 || spellId == 64 || spellId == 70 || spellId == 78 || spellId == 81 || spellId == 87) {
					WRITE_LE_UINT16(&_playResidentState[0x9fc6], 0);
					_playResidentState[0x9fc3] = 0;
					_playResidentState[0x396] = 1;
					WRITE_LE_UINT16(&_playResidentState[0x5dd6], 0x7e20 + slot * 0x82);
					uint16 healing = spellId == 51 ? 8 : 15;
					if (spellId == 53 && !Formats::rollSpellHealing(_playResidentState.data(), _playResidentState.size(), character[0x71], healing)) return false;
					_playResidentState[0x428] = 0;
					const uint16 count = READ_LE_UINT16(&_playResidentState[0x426]);
					if (!count || count > 8) return false;
					const bool single = count == 1;
					if (single)
						drawText(22, 15, "'Return' to cast", textColor, false);
					else
						drawText(24, 16, Common::String::format("On whom (1-%u)?", count), textColor, false);
					g_engine->updateScreen();
					byte targetKey;
					do {
						targetKey = byte(pollPlayKeyboard());
						if (shouldQuit()) return false;
						if (!targetKey) g_engine->sleepMillis(1);
					} while (targetKey != 0x1b && (single ? targetKey != 13 : targetKey < '1' || targetKey > '0' + count));
					if (single && targetKey == 13) _playResidentState[0x428] = 1;
					const bool blocked = (_playResidentState[0x59c8] & 2) && targetKey != 0x1b;
					auto spellMessage = [&](bool success) {
						clearMenu2Cells(1, 15, 38, 17);
						drawText(success ? 17 : 12, 16, success ? "* Done *" : "* Spell Failed *", textColor, false);
						if (!success) playPlaySoundEffect(9);
						g_engine->updateScreen();
						waitPlayKeyboard(50);
					};
					if (single && blocked) spellMessage(false);
					scriptServices.drawPlayStatusSeparator();
					if (targetKey == 0x1b || (single && blocked)) {
						WRITE_LE_UINT16(&_playResidentState[0x9e0c], 0);
						WRITE_LE_UINT16(&_playResidentState[0x9e46], 0);
					} else {
						_playResidentState[0x428] = 1;
						if (blocked) {
							spellMessage(false);
						} else {
							bool applied;
							const byte target = single ? 0 : targetKey - '1';
							if (spellId == 51 || spellId == 53 || spellId == 55) {
								if (!Formats::healSpellTarget(_playResidentState.data(), _playResidentState.size(),
										target, healing, applied)) return false;
							} else if (spellId == 87) {
								if (!Formats::raiseSpellTarget(_playResidentState.data(), _playResidentState.size(), target, applied)) return false;
							} else if (!Formats::cureSpellTarget(_playResidentState.data(), _playResidentState.size(),
									target, spellId, applied)) return false;
							spellMessage(applied);
						}
					}
					if (_playResidentState[0x428] &&
							(!Formats::applySpellCosts(_playResidentState.data(), _playResidentState.size(),
									_playResidentState.data() + 0x7e20 + slot * 0x82, 0x82) || !redrawCombatParty())) return false;
					_playResidentState[0x396] = 0;
					scriptServices.drawPlayStatusSeparator();
					if (!_playResidentState[0x428]) continue;
					break;
				}
				const bool cast2 = spellId == 16 || spellId == 24 || spellId == 25 || spellId == 32 ||
					spellId == 43 || spellId == 50 || spellId == 73 || spellId == 92;
				if (!cast2 && spellId != 0 && spellId != 13 && spellId != 49 && spellId != 59) {
					WRITE_LE_UINT16(&_playResidentState[0x9fc6], 0);
					_playResidentState[0x9fc3] = 0;
					WRITE_LE_UINT16(&_playResidentState[0x5dd6], 0x7e20 + slot * 0x82);
					_playResidentState[0x396] = 0;
					scriptServices.drawPlayStatusSeparator();
					continue;
				}
				WRITE_LE_UINT16(&_playResidentState[0x9fc6], 0);
				_playResidentState[0x9fc3] = 0;
				_playResidentState[0x396] = 1;
				WRITE_LE_UINT16(&_playResidentState[0x5dd6], 0x7e20 + slot * 0x82);
				drawText(22, 15, "'Return' to cast", textColor, false);
				g_engine->updateScreen();
				byte confirm;
				if (cast2) {
					uint16 confirmKey;
					if (!scriptServices.readAnimatedKeyRange(38, 15, 13, 13, confirmKey)) return false;
					confirm = byte(confirmKey);
				} else {
					do {
						confirm = byte(pollPlayKeyboard());
						if (shouldQuit()) return false;
						if (!confirm) g_engine->sleepMillis(1);
					} while (confirm != 13 && confirm != 0x1b);
				}
				_playResidentState[0x428] = confirm == 13;
				if (confirm == 0x1b) {
					_playResidentState[0x396] = 0;
					scriptServices.drawPlayStatusSeparator();
					continue;
				}
				if (cast2) scriptServices.drawPlayStatusSeparator();
				const bool divineSuccess = spellId == 92 && !(_playResidentState[0x59c8] & 2) && !_playResidentState[0x9fcd];
				if (!divineSuccess) clearMenu2Cells(1, 15, 38, 17);
				if (_playResidentState[0x59c8] & 2) {
					drawText(cast2 ? 14 : 12, 16, "* Spell Failed *", textColor, false);
					playPlaySoundEffect(9);
				} else {
					bool succeeded = true;
					if (spellId == 92) {
						if (_playResidentState[0x9fcd]) succeeded = false;
						else {
							++_playResidentState[0x9fcd];
							character[0x21] = byte(character[0x21] + 5);
							if (character[0x21] > 200) character[0x21] = 200;
							const int16 count = int16(READ_LE_UINT16(&_playResidentState[0x426]));
							if (count > 8) return false;
							for (int i = 0; i < count; ++i) {
								const uint16 memberSlot = READ_LE_UINT16(&_playResidentState[0x416 + i * 2]);
								if (memberSlot >= 48) return false;
								byte *member = _playResidentState.data() + 0x7e20 + memberSlot * 0x82;
								if (member[0x26] != 0xff) member[0x26] = 0;
								WRITE_LE_UINT16(member + 0x5e, READ_LE_UINT16(member + 0x74));
							}
						}
					} else if (cast2) {
						if (!Formats::applyCombatSpell(_playResidentState.data(), _playResidentState.size(),
								character, 0x82, spellId, succeeded)) return false;
					} else if (spellId == 0 || spellId == 49) {
						if (!Formats::awakenSpellParty(_playResidentState.data(), _playResidentState.size())) return false;
					} else if (!Formats::setSpellProtection(_playResidentState.data(), _playResidentState.size(),
							character, 0x82, spellId)) return false;
					if (succeeded && spellId != 92)
						drawText(cast2 ? 15 : 17, 16, "* Done *", textColor, false);
					else if (!succeeded) {
						drawText(14, 16, "* Spell Failed *", textColor, false);
						playPlaySoundEffect(9);
					}
				}
				if (!divineSuccess) {
					g_engine->updateScreen();
					waitPlayKeyboard(50);
				}
				if (!Formats::applySpellCosts(_playResidentState.data(), _playResidentState.size(),
						_playResidentState.data() + 0x7e20 + slot * 0x82, 0x82) || !redrawCombatParty()) return false;
				_playResidentState[0x396] = 0;
				scriptServices.drawPlayStatusSeparator();
			} else if (key == 'D') {
				if (!services.performPlayCommandAction(Formats::kPlayGameOptions, 0)) return false;
				_activeDisplayPage = 0;
				continue;
			} else if (key == 'P') {
				clearMenu2Cells(0x10, 3, 0x26, 0x0d);
				drawText(0x13, 3, "Protection Spells", textColor, false);
				static const char *const protectionNames[] = {
					"Bless", "Invisibility", "Shield", "Power Shield", "Holy Bonus +"
				};
				uint row = 5;
				for (uint i = 0; i < ARRAYSIZE(protectionNames); ++i) {
					const byte value = _playResidentState[0x3e3 + i];
					if (!value) continue;
					Common::String label(protectionNames[i]);
					if (i == 4) label += Common::String::format("%u", value);
					drawText(0x11, row++, label, textColor, false);
				}
				drawText(0x11, row++, Common::String::format("Magic  %u%%", _playResidentState[0x3d6]), textColor, false);
				drawText(0x11, row++, Common::String::format("Forces %u%%", _playResidentState[0x3d7]), textColor, false);
				if (_playResidentState[0x3db])
					drawText(0x11, row, Common::String::format("Cursed -%u to Attacks!", _playResidentState[0x3db]), textColor, false);
				drawText(11, 23, "('ESC' to go back)", textColor, false);
				g_engine->updateScreen();
				uint16 response;
				do { if (!scriptServices.animateMonsterInput(response)) return false; } while (response != 0x1b);
				scriptServices.drawPlayStatusSeparator();
				if (!redrawCombatMonsters()) return false;
				continue;
			} else if (key == 'Q' || key == 'V') {
				if (!services.performPlayCommandAction(Formats::kPlayCharacterDetails, key == 'V' ? '1' + index : key)) return false;
				_activeDisplayPage = 0;
				continue;
			} else if (key == 'U') {
				byte *state = _playResidentState.data();
				byte *member = state + 0x7e20 + slot * 0x82;
				if (!Formats::WorldData::loadResidentItemRecords(state, _playResidentState.size())) return false;
				state[0x694e] = 0; state[0x428] = 0;
				clearMenu2Cells(1, 15, 38, 17);
				drawText(9, 15, "Use Which (A-F)/(1-6)?", textColor, false);
				drawText(11, 23, "('ESC' to go back)", textColor, false);
				g_engine->updateScreen();
				uint16 selection;
				do {
					if (!scriptServices.animateMonsterInput(selection)) return false;
					if (state[uint16(0x482b + selection)] & 2) selection -= 0x20;
				} while (selection != 0x1b && !((selection >= '1' && selection <= '6' && member[0x28 + selection - '1']) ||
						(selection >= 'A' && selection <= 'F' && member[0x3a + selection - 'A'])));
				scriptServices.drawPlayStatusSeparator();
				if (selection == 0x1b) continue;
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
							Formats::CombatSpellEffect offensive;
							const bool offensiveSpell = Formats::getCombatSpellEffect(itemSpell, offensive);
							const bool cast1Target = itemSpell == 51 || itemSpell == 53 || itemSpell == 55 || itemSpell == 64 ||
									itemSpell == 70 || itemSpell == 78 || itemSpell == 81 || itemSpell == 87;
							const bool partyTarget = cast1Target || itemSpell == 56 || itemSpell == 76;
							const bool cast1 = cast1Target || itemSpell == 0 || itemSpell == 13 || itemSpell == 49 || itemSpell == 59;
							const bool turnUndead = itemSpell == 54 || itemSpell == 93;
							const bool noHandler = !cast1 && !offensiveSpell && !turnUndead && itemSpell != 16 && itemSpell != 24 &&
									itemSpell != 25 && itemSpell != 32 && itemSpell != 43 && itemSpell != 50 && itemSpell != 56 &&
									itemSpell != 73 && itemSpell != 76 && itemSpell != 92;
							const byte *metadata = state + 0x7d60 + itemSpell * 2;
							const byte restriction = metadata[0] >> 6;
							if (restriction == 3) continue;
							byte spellError = restriction == 2 ? 2 : 0;
							if (!spellError && (metadata[1] & 0x80) && state[0x39d] != 1) {
								const byte *attributes = _worldData.attributesForMap(state[0x392]);
								if (!attributes || state[0x393] > 15 || state[0x394] > 15) return false;
								if (attributes[0x20 + state[0x394] * 2 + (state[0x393] > 7)] &
										(1 << (state[0x393] & 7))) spellError = 4;
							}
							if (spellError) {
								const char *errorText = spellError == 2 ? "Not in Combat" : "Outdoors Only";
								clearMenu2Cells(1, 15, 38, 17);
								drawText(16 - strlen(errorText) / 2, 16, Common::String("*** ") + errorText + " ***", textColor, false);
								g_engine->updateScreen(); waitPlayKeyboard(50);
								continue;
							}
							WRITE_LE_UINT16(state + 0x5dd6, uint16(member - state));
							state[0x694e] = 1; state[0x396] = 1;
							WRITE_LE_UINT16(state + 0x9fc6, 0); state[0x9fc3] = 0;
							if (noHandler) {
								state[0x694e] = state[0x428]; state[0x396] = 0;
								if (!redrawCombatParty()) return false;
								continue;
							}
							if (turnUndead) {
								if (itemSpell == 93) state[0x9fca] = 1;
								scriptServices.drawPlayStatusSeparator();
								bool failed = (state[0x59c8] & 2) || state[0x9fcb];
								if (!failed && !state[0x508]) {
									state[0x428] = 0;
								} else if (!failed) {
									++state[0x9fcb];
									byte strength = itemSpell == 93 ? 0 : member[0x71];
									if (itemSpell == 54 && strength < 16) strength <<= 4;
									byte remaining = state[0x508];
									if (strength && remaining > 10) remaining = 10;
									byte target = 0, removed = 0;
									do {
										if (target > 10) return false;
										const uint id = state[0x9680 + target];
										if ((id + 1) * 26 > encounterMonsters.size() ||
												!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26, state, _playResidentState.size())) return false;
										if (state[0x9e33]) {
											uint16 threshold = 0xff;
											if (strength) {
												Formats::ResidentRandom residentRng(READ_LE_UINT16(state + 0x4a14));
												if (!residentRng.range(1, strength, threshold)) return false;
												WRITE_LE_UINT16(state + 0x4a14, residentRng.seed());
											}
											if (id <= byte(threshold)) {
												++removed;
												Common::String monsterName;
												uint length = 0;
												while (length < 14 && state[0x9e0e + length]) ++length;
												while (length > 1 && state[0x9e0e + length - 1] == ' ') --length;
												for (uint i = 0; i < length; ++i) monsterName += char(state[0x9e0e + i]);
												clearMenu2Cells(1, 15, 38, 17);
												const Common::String text = monsterName + " is eradicated!";
												if (!drawPlayWrappedText(text.c_str(), 0, 0, 39, 24, 1, 15, 0, textColor, 0)) return false;
												state[0x9fcc] = 1; state[0x9fce] = target;
												if (!Formats::addCombatMonsterRewards(state, _playResidentState.size()) ||
														!Formats::removeCombatMonsterSlot(state, _playResidentState.size()) || !redrawCombatMonsters()) return false;
												playPlaySoundEffect(8);
												if (!Formats::finishCombatReserveDeath(state, _playResidentState.size(), false)) return false;
												state[0x9fcc] = 0; --target;
												g_engine->updateScreen();
												while (isPlayKeyPending() && !shouldQuit()) pollPlayKeyboard();
												waitPlayKeyboard(uint16(state[0x3d3] * 25 + 1));
											}
										}
										++target;
										if (target == 11) remaining = 1;
										--remaining;
									} while (remaining);
									failed = !removed;
								}
								if (failed) {
									clearMenu2Cells(1, 15, 38, 17);
									drawText(14, 16, "* Spell Failed *", textColor, false);
									playPlaySoundEffect(9); g_engine->updateScreen(); waitPlayKeyboard(50);
								}
								state[0x9fca] = 0; state[0x694e] = state[0x428]; state[0x396] = 0;
								if (!redrawCombatParty()) return false;
								continue;
							}
							if (offensiveSpell) {
								const byte available = MIN<byte>(state[0x508], 10);
								byte target = 0;
								bool cancelled = false;
								const bool chooseTarget = offensive.selectMonster && available != 1;
								if (chooseTarget) {
									drawText(23, 16, Common::String::format("On which (A-%c)?", 'A' + available - 1), textColor, false);
									g_engine->updateScreen();
									uint16 chosen;
									do {
										if (!scriptServices.animateMonsterInput(chosen)) return false;
										if (state[uint16(0x482b + chosen)] & 2) chosen -= 0x20;
									} while (chosen != 0x1b && (chosen < 'A' || chosen >= 'A' + available));
									cancelled = chosen == 0x1b;
									if (!cancelled) { target = byte(chosen - 'A'); state[0x428] = 1; }
								} else if (offensive.selectMonster && !(state[0x59c8] & 2)) {
									state[0x428] = 1;
								}
								scriptServices.drawPlayStatusSeparator();
								const bool blocked = !cancelled && (state[0x59c8] & 2);
								const bool wrongRank = !cancelled && !blocked && offensive.rearOnly && target < state[0x9fc5];
								if (blocked || wrongRank) {
									if (wrongRank) state[0x428] = 1;
									clearMenu2Cells(1, 15, 38, 17);
									drawText(14, 16, "* Spell Failed *", textColor, false);
									playPlaySoundEffect(9); g_engine->updateScreen(); waitPlayKeyboard(50);
								} else if (!cancelled && itemSpell == 9) {
									const uint id = state[0x9680 + target];
									if ((id + 1) * 26 > encounterMonsters.size() ||
											!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26, state, _playResidentState.size())) return false;
									Common::String monsterName;
									uint length = 0;
									while (length < 14 && state[0x9e0e + length]) ++length;
									while (length > 1 && state[0x9e0e + length - 1] == ' ') --length;
									for (uint i = 0; i < length; ++i) monsterName += char(state[0x9e0e + i]);
									clearMenu2Cells(1, 15, 38, 17);
									drawText(1, 15, Common::String::format("#%u ", id) + monsterName + ":", textColor, false);
									drawText(1, 16, Common::String::format("HP = %u", READ_LE_UINT16(state + 0x9faa + target * 2)), textColor, false);
									drawText(10, 16, Common::String::format("AC = %u", state[0x9e2c]), textColor, false);
									drawText(1, 17, Common::String::format("Undead (%c)", state[0x9e33] ? 'Y' : 'N'), textColor, false);
									drawText(22, 15, Common::String::format("Special Power (%c)", state[0x9e26] ? 'Y' : 'N'), textColor, false);
									drawText(21, 16, Common::String::format("Bonus on Touch (%c)", state[0x9e27] ? 'Y' : 'N'), textColor, false);
									drawText(19, 17, Common::String::format("Magic Resistance (%c)", state[0x9e31] ? 'Y' : 'N'), textColor, false);
									g_engine->updateScreen();
									uint16 ignored;
									if (!scriptServices.animateMonsterInput(ignored)) return false;
									state[0x428] = 1;
								} else if (!cancelled && !available) {
									state[0x428] = 0;
								} else if (!cancelled) {
									Formats::ResidentRandom residentRng(READ_LE_UINT16(state + 0x4a14));
									uint16 damage = offensive.fixedDamage;
									if (offensive.sides || offensive.bonus) {
										damage = 0;
										for (uint level = 0; level < member[0x71]; ++level) {
											uint16 die = 0;
											if (offensive.sides && !residentRng.range(1, offensive.sides, die)) return false;
											damage = uint16(damage + die + offensive.bonus);
										}
									} else if (offensive.randomHigh) {
										if (!residentRng.range(offensive.randomLow, offensive.randomHigh, damage)) return false;
										damage = uint16(damage + offensive.randomBonus);
									}
									if (itemSpell == 90) damage = READ_LE_UINT16(state + 0x9faa + target * 2) >> 1;
									if (offensive.status == 0xff) {
										uint16 status;
										if (!residentRng.range(1, 9, status)) return false;
										offensive.status = byte(status);
										if (status == 7) { if (!residentRng.range(1, 4, status)) return false; state[0x9fc9] = byte(status); }
									}
									WRITE_LE_UINT16(state + 0x4a14, residentRng.seed());
									if (offensive.status) {
										state[0x9fc2] = offensive.status; state[0x9fc3] = 1;
										if (itemSpell == 74 || itemSpell == 82 || itemSpell == 84 || itemSpell == 88)
											state[0x9fc9] = itemSpell == 74 ? 1 : itemSpell == 82 ? 2 : itemSpell == 84 ? 3 : 4;
									}
									if (!offensive.count) offensive.count = member[0x71] < 7 ? member[0x71] + 4 : member[0x71] >= available ? 11 : 10;
									if (offensive.areaReserve) { ++state[0x9fca]; offensive.count = state[0x508]; }
									WRITE_LE_UINT16(state + 0x9fc6, damage);
									uint trimmed = name.size();
									while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
									if (!applySpellMonsters(offensive.count, target, offensive.kind, name.substr(0, trimmed))) return false;
									if (itemSpell == 86) {
										const int16 count = int16(READ_LE_UINT16(state + 0x426));
										if (count > 8) return false;
										Formats::ResidentRandom healingRandom(READ_LE_UINT16(state + 0x4a14));
										for (int i = 0; i < count; ++i) {
											const uint16 partySlot = READ_LE_UINT16(state + 0x416 + i * 2);
											if (partySlot >= 48) return false;
											byte *partyMember = state + 0x7e20 + partySlot * 0x82;
											uint16 amount;
											if (!healingRandom.range(1, 91, amount)) return false;
											amount += 9; WRITE_LE_UINT16(state + 0x9fc6, amount);
											if (partyMember[0x26] < 0x80) {
												partyMember[0x26] &= 0x2f;
												const uint16 hp = uint16(READ_LE_UINT16(partyMember + 0x5e) + amount);
												WRITE_LE_UINT16(partyMember + 0x5e, MIN<uint16>(hp, READ_LE_UINT16(partyMember + 0x74)));
											}
										}
										WRITE_LE_UINT16(state + 0x4a14, healingRandom.seed());
									}
									state[0x428] = 1;
								}
								state[0x694e] = state[0x428]; state[0x396] = 0;
								if (!redrawCombatParty()) return false;
								if (!state[0x694e]) continue;
								state[0x694e] = 0;
								break;
							}
							uint16 healing = itemSpell == 51 ? 8 : 15;
							if (itemSpell == 53 && !Formats::rollSpellHealing(state, _playResidentState.size(), member[0x71], healing)) return false;
							uint16 targetIndex = 0;
							bool cancelled = false;
							if (partyTarget) {
								const uint16 count = READ_LE_UINT16(state + 0x426);
								if (!count || count > 8) return false;
								if (count > 1) {
									drawText(24, cast1 ? 16 : 15, Common::String::format("On whom (1-%u)?", count), textColor, false);
									g_engine->updateScreen();
									uint16 selected;
									do {
										if (shouldQuit()) return false;
										selected = byte(pollPlayKeyboard());
										if (!selected) g_engine->sleepMillis(1);
									} while (selected != 0x1b && (selected < '1' || selected > '0' + count));
									cancelled = selected == 0x1b;
									if (!cancelled) targetIndex = selected - '1';
								} else if (state[0x59c8] & 2) {
									clearMenu2Cells(1, 15, 38, 17);
									drawText(cast1 ? 12 : 14, 16, "* Spell Failed *", textColor, false);
									playPlaySoundEffect(9); g_engine->updateScreen(); waitPlayKeyboard(50);
									cancelled = true;
								}
								scriptServices.drawPlayStatusSeparator();
								if (cancelled) {
									if (cast1) { WRITE_LE_UINT16(state + 0x9e0c, 0); WRITE_LE_UINT16(state + 0x9e46, 0); }
									state[0x694e] = 0; state[0x396] = 0;
									if (!redrawCombatParty()) return false;
									continue;
								}
								state[0x428] = 1;
							} else if (!cast1) scriptServices.drawPlayStatusSeparator();
							bool succeeded = false;
							bool showResult = true;
							if (!(state[0x59c8] & 2)) {
								if (partyTarget) {
									const uint16 targetSlot = READ_LE_UINT16(state + 0x416 + targetIndex * 2);
									if (targetSlot >= 48) return false;
									byte *target = state + 0x7e20 + targetSlot * 0x82;
									if (itemSpell == 51 || itemSpell == 53 || itemSpell == 55) {
										if (!Formats::healSpellTarget(state, _playResidentState.size(), targetIndex, healing, succeeded)) return false;
									} else if (itemSpell == 87) {
										if (!Formats::raiseSpellTarget(state, _playResidentState.size(), targetIndex, succeeded)) return false;
									} else if (itemSpell == 56) {
										target[0x71] = byte(target[0x71] + 6); succeeded = true;
									} else if (itemSpell == 76) {
										if (!state[0x9fc1]) {
											++state[0x9fc1];
											if (!target[0x26]) {
												target[0x26] = 0x40;
												if (target[0x73]) {
													--target[0x73]; WRITE_LE_UINT16(target + 0x5e, 0);
													WRITE_LE_UINT16(state + 0x9fc6, (uint16(target[0x4c]) + target[0x4d] + 10) * 2);
													++state[0x9fc0];
													uint trimmed = name.size();
													while (trimmed > 1 && name[trimmed - 1] == ' ') --trimmed;
													if (!applySpellMonsters(10, 0, 0, name.substr(0, trimmed))) return false;
													succeeded = true; showResult = false;
												}
											}
										}
									} else if (!Formats::cureSpellTarget(state, _playResidentState.size(), targetIndex, itemSpell, succeeded)) return false;
								} else if (itemSpell == 0 || itemSpell == 49) {
									if (!Formats::awakenSpellParty(state, _playResidentState.size())) return false;
									succeeded = true;
								} else if (cast1) {
									if (!Formats::setSpellProtection(state, _playResidentState.size(), member, 0x82, itemSpell)) return false;
									succeeded = true;
								} else if (itemSpell == 92) {
									if (!state[0x9fcd]) {
										++state[0x9fcd];
										member[0x21] = byte(member[0x21] + 5);
										if (member[0x21] > 200) member[0x21] = 200;
										const int16 partyCount = int16(READ_LE_UINT16(state + 0x426));
										if (partyCount > 8) return false;
										for (int i = 0; i < partyCount; ++i) {
											const uint16 partySlot = READ_LE_UINT16(state + 0x416 + i * 2);
											if (partySlot >= 48) return false;
											byte *target = state + 0x7e20 + partySlot * 0x82;
											if (target[0x26] != 0xff) target[0x26] = 0;
											WRITE_LE_UINT16(target + 0x5e, READ_LE_UINT16(target + 0x74));
										}
										succeeded = true; showResult = false;
									}
								} else if (!Formats::applyCombatSpell(state, _playResidentState.size(), member, 0x82, itemSpell, succeeded)) return false;
								state[0x428] = 1;
							}
							if (showResult) {
								clearMenu2Cells(1, 15, 38, 17);
								drawText(succeeded ? (cast1 ? 17 : 15) : (cast1 ? 12 : 14), 16,
									succeeded ? "* Done *" : "* Spell Failed *", textColor, false);
								if (!succeeded) playPlaySoundEffect(9);
								g_engine->updateScreen(); waitPlayKeyboard(50);
							}
							state[0x694e] = state[0x428]; state[0x396] = 0;
							if (!redrawCombatParty()) return false;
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
					clearMenu2Cells(1, 15, 38, 17);
					const Common::String text = Common::String("* ") + message + " *";
					drawText((40 - text.size()) / 2, 16, text, textColor, false);
					g_engine->updateScreen(); waitPlayKeyboard(50);
				}
				if (!state[0x694e]) continue;
				state[0x694e] = 0;
			} else if (key == 'R') {
				bool escaped;
				if (!Formats::attemptCombatEscape(_playResidentState.data(), _playResidentState.size(), escaped)) return false;
				if (escaped && READ_LE_UINT16(&_playResidentState[0x426]) && !redrawCombatParty()) return false;
			} else if (key == 'E') {
				const byte partyCount = _playResidentState[0x426];
				if (!partyCount || partyCount > 8 || index >= partyCount) return false;
				_activeDisplayPage = 0;
				Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
				if (!screen) return false;
				if (screen->format.bytesPerPixel != 1 || screen->w < 248 || screen->h < 112) {
					g_engine->getScreen()->markAllDirty();
					return false;
				}
				Common::Array<byte> savedPixels;
				savedPixels.resize(176 * 48);
				for (uint row = 0; row < 48; ++row) {
					const byte *source = (const byte *)screen->getBasePtr(72, 64 + row);
					Common::copy(source, source + 176, savedPixels.begin() + row * 176);
				}
				g_engine->getScreen()->markAllDirty();
				const byte background = _playResidentState[0x342];
				const byte dialogColor = _playResidentState[0x345];
				fillPixelRectInclusive(72, 64, 247, 111, background);
				drawText(9, 8, glyphString(0x10), dialogColor, background, false);
				drawText(30, 8, glyphString(0x11), dialogColor, background, false);
				drawText(9, 13, glyphString(0x12), dialogColor, background, false);
				drawText(30, 13, glyphString(0x13), dialogColor, background, false);
				for (uint column = 10; column < 30; ++column) {
					drawText(column, 8, glyphString(0x0e), dialogColor, background, false);
					drawText(column, 13, glyphString(0x0f), dialogColor, background, false);
				}
				for (uint row = 9; row < 13; ++row) {
					drawText(9, row, glyphString(0x14), dialogColor, background, false);
					drawText(30, row, glyphString(0x15), dialogColor, background, false);
				}
				drawText(11, 9, Common::String::format("Exchange (1 - %c)", '0' + partyCount), dialogColor, background, false);
				drawText(15, 10, Common::String::format("with (1 - %c)", '0' + partyCount), dialogColor, background, false);
				drawText(11, 12, "('ESC' to go back)", dialogColor, background, false);
				drawText(28, 9, Common::String::format("%c", '1' + index), dialogColor, background, false);
				g_engine->updateScreen();
				Formats::TextWindowState window{9, 8, 30, 13, 19, 2, true};
				uint16 flags = READ_LE_UINT16(&_playResidentState[0x4964]);
				uint16 frameIndex = READ_LE_UINT16(&_playResidentState[0x512]);
				ScriptServices::WindowInput input(scriptServices, flags, window, dialogColor, background);
				uint16 selection;
				do {
					const bool read = Formats::readAnimatedKey(flags, frameIndex, selection, input);
					WRITE_LE_UINT16(&_playResidentState[0x4964], flags);
					WRITE_LE_UINT16(&_playResidentState[0x512], frameIndex);
					if (!read) return false;
				} while (byte(selection) < '1' || byte(selection) > byte('0' + partyCount));
				if (!input.writeCharacter(byte(selection))) return false;
				g_engine->getScreen()->copyRectToSurface(savedPixels.data(), 176, 72, 64, 176, 48);
				g_engine->updateScreen();
				if (!Formats::exchangeCombatParty(_playResidentState.data(), _playResidentState.size(), index, byte(selection) - '1') ||
						!redrawCombatParty()) return false;
			} else if (key != 'B' && key != 1) return false;
			break;
		}
		}
	}
	bool finished;
	if (!Formats::checkCombatFinished(_playResidentState.data(), _playResidentState.size(), finished) || shouldQuit()) return false;
	if (finished) return finishCombatRound();
	}
	}
}

} // namespace MM2
} // namespace MM
