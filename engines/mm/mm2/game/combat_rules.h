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

#ifndef MM_MM2_GAME_COMBAT_RULES_H
#define MM_MM2_GAME_COMBAT_RULES_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

bool chooseFirstTarget(byte *state);

uint16 recordCombatVictory(byte *state);

bool rollMonsterSpecial(byte *state, uint size, byte effect, byte index, bool area, byte &juggleCount);

bool setupCombatFrontRanks(byte *resident, uint residentSize);

bool setupCombatMonsterSlots(byte *resident, uint residentSize, const byte *monsters, uint monsterSize);

bool beginCombatRound(byte *resident, uint residentSize);

enum CombatNextTurn { kCombatRoundDone, kCombatMonsterTurn, kCombatPartyTurn };

bool selectCombatNextTurn(byte *resident, uint residentSize, CombatNextTurn &turn);

bool beginCombatPartyTurn(byte *resident, uint residentSize, bool &canAct);

bool preparePartyCommands(byte *resident, uint residentSize);

bool isPartyCommandAvailable(const byte *resident, uint residentSize, uint16 key);

bool checkCombatFinished(const byte *resident, uint residentSize, bool &finished);

enum CombatMonsterTurnStage { kMonsterStatusSpell, kMonsterSuppressed, kMonsterFlee, kMonsterChooseAction };

enum CombatMonsterAction { kMonsterSpecial, kMonsterMelee, kMonsterRanged, kMonsterAdvance };

bool attemptCombatEscape(byte *resident, uint residentSize, bool &escaped);

bool exchangeCombatParty(byte *resident, uint residentSize, byte first, byte second);

bool isMonsterSpellBlocked(byte effect, byte monsterStatus, byte mapFlags);

bool prepareMonsterSpecial(byte *resident, uint residentSize, byte effect);

bool rollSpecialDamage(byte *resident, uint residentSize, uint16 sides);

bool rollFrenzyDamage(byte *resident, uint residentSize);

bool selectSpecialArea(byte *resident, uint residentSize, byte *targets, byte &count);

bool juggleCombatParty(byte *resident, uint residentSize, byte swaps);

bool checkSpecialResist(byte *resident, uint residentSize, uint16 character);

enum SpecialConditionResult { kSpecialUnaffected, kSpecialResisted, kSpecialApplied };

bool selectSpecialTarget(byte *resident, uint residentSize);

bool applySpecialCondition(byte *resident, uint residentSize, uint16 character,
		byte mask, SpecialConditionResult &result);

bool applyMonsterCurse(byte *resident, uint residentSize);

bool applyPartySpecial(byte *resident, uint residentSize);

bool beginCombatMonsterTurn(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatMonsterTurnStage &stage);

bool chooseMonsterAction(byte *resident, uint residentSize, CombatMonsterAction &action);

bool selectCombatMeleeTarget(byte *resident, uint residentSize);

bool selectRandomPartyTarget(byte *resident, uint residentSize);

bool rollMonsterWeaponAttack(byte *resident, uint residentSize);

enum CombatAdvanceResult { kCombatAdvanceSwap, kCombatAdvanceWait, kCombatAdvanceExpand };

bool advanceCombatMonster(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatAdvanceResult &result);

bool rollPartyWeaponAttack(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte target, bool ranged);

bool applyCombatMonsterDamage(byte *resident, uint residentSize, bool &lethal);

bool addCombatMonsterRewards(byte *resident, uint residentSize);

bool removeCombatMonsterSlot(byte *resident, uint residentSize);

bool finishCombatReserveDeath(byte *resident, uint residentSize, bool damageKill = true);

bool shareCombatExperience(byte *resident, uint residentSize);

bool generateVictoryItems(byte *resident, uint residentSize);

bool restoreCombatPartyState(byte *resident, uint residentSize);

bool beginVictory(byte *state);
enum class BattleEnd { invalid, victory, leave };

void advanceMeleeRank(byte *state);

BattleEnd finishCombat(byte *state, uint size);

bool isWeaponImmune(const byte *state, const byte *character);

bool rollAttackVerb(byte *state, uint16 &verbIndex);

byte selectWeaponMode(byte *state, bool ranged);
enum class TouchKind { theft, drain, item, status };

bool applyMonsterTouch(byte *state, uint size, uint16 record, TouchKind kind, bool &applied);

TouchKind monsterTouchKind(byte effect);
enum class MonsterSpecialKind { area, damage, party, curse, condition, invalid };

MonsterSpecialKind monsterSpecialKind(byte effect);

bool finishAreaDamage(byte *state, uint16 record);

bool finishMonsterAction(byte *state);

void finishMonsterFlight(byte *state);

bool loadAdvancedMonster(byte *state, uint size, const byte *monsters, uint monsterSize, byte moved);

void resetBattleFlags(byte *state);

bool applyMonsterAttack(byte *state, uint size, uint16 record, uint16 damage, bool rangedAttack);

bool beginMonsterAttack(byte *state, uint size, bool rangedAttack, uint16 &record, uint16 &verb);

bool loadLastVisibleMonster(byte *state, uint size, const byte *monsters, uint monsterSize);

byte *actingPartyMember(byte *state);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
