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

/**
 * Draw a one-based party position and store its zero-based index as the initial monster target.
 */
bool chooseFirstTarget(byte *state);

/**
 * Increment the persistent victory counter and return its new 16-bit value.
 */
uint16 recordCombatVictory(byte *state);

/**
 * Prepare resistance checks and damage for the indexed monster's special. Return the number of
 * party swaps for a juggling attack, zero otherwise.
 */
bool rollMonsterSpecial(byte *state, uint size, byte effect, byte index, bool area, byte &juggleCount);

/**
 * Roll the number of opponents and party members within melee reach, adjusting for terrain,
 * surprise and available combatants.
 */
bool setupCombatFrontRanks(byte *resident, uint residentSize);

/**
 * Clear the eleven combat slots and decode hit points, speed and special uses for visible
 * monsters and the reserve entry.
 */
bool setupCombatMonsterSlots(byte *resident, uint residentSize, const byte *monsters, uint monsterSize);

/**
 * Reset both sides' turn flags and roll to clear condition bits on affected visible monsters.
 */
bool beginCombatRound(byte *resident, uint residentSize);

/**
 * Which side should act next, or whether the round needs to be restarted.
 */
enum CombatNextTurn {
	kCombatRoundDone,   ///< No further actor in this round.
	kCombatMonsterTurn, ///< Dispatch the selected monster.
	kCombatPartyTurn    ///< Ask the selected party member for a command.
};

/**
 * Compare the fastest remaining actors on both sides, favoring the party on a nonzero tie.
 * Return the next side or round end in turn.
 */
bool selectCombatNextTurn(byte *resident, uint residentSize, CombatNextTurn &turn);

/**
 * Mark the acting member's turn as taken and report in canAct whether the condition code is
 * below Asleep.
 */
bool beginCombatPartyTurn(byte *resident, uint residentSize, bool &canAct);

/**
 * Set the acting member's melee, missile and casting choices from rank, class, weapon, silence
 * and spell resources.
 */
bool preparePartyCommands(byte *resident, uint residentSize);

/**
 * Check a combat key against the prepared attack and casting flags or the always available commands.
 */
bool isPartyCommandAvailable(const byte *resident, uint residentSize, uint16 key);

/**
 * Report in finished whether one side is empty, Time Distortion is active or no member has a
 * condition code at or below Asleep.
 */
bool checkCombatFinished(const byte *resident, uint residentSize, bool &finished);

/**
 * Decision reached before a monster chooses its attack, including turns lost to conditions.
 */
enum CombatMonsterTurnStage {
	kMonsterStatusSpell, ///< Resolve the monster's pending status effect.
	kMonsterSuppressed,  ///< The monster cannot act this turn.
	kMonsterFlee,        ///< Process the monster's flight.
	kMonsterChooseAction ///< Choose a special, weapon attack or advance.
};

/**
 * Action chosen by a monster that can act this turn.
 */
enum CombatMonsterAction {
	kMonsterSpecial, ///< Resolve the monster's special ability.
	kMonsterMelee,   ///< Make a close-range attack.
	kMonsterRanged,  ///< Attack from outside melee range.
	kMonsterAdvance  ///< Try to move into striking distance.
};

/**
 * Roll escape for the acting member. On success move the last member and its turn flag into
 * the vacated position and shrink the melee rank if necessary.
 */
bool attemptCombatEscape(byte *resident, uint residentSize, bool &escaped);

/**
 * Exchange two valid party positions together with their turn flags so neither member gains an
 * extra turn.
 */
bool exchangeCombatParty(byte *resident, uint residentSize, byte first, byte second);

/**
 * Test whether monster status or map flags block a spell-like special. Frenzy is exempt.
 */
bool isMonsterSpellBlocked(byte effect, byte monsterStatus, byte mapFlags);

/**
 * Initialize damage and resistance checks for the special, deriving initial damage from
 * attacker hit points for the relevant effects.
 */
bool prepareMonsterSpecial(byte *resident, uint residentSize, byte effect);

/**
 * Add dice based on the attacking monster's tier using the supplied side count. Store twice
 * the accumulated damage plus one.
 */
bool rollSpecialDamage(byte *resident, uint residentSize, uint16 sides);

/**
 * Add one roll per monster damage die to the current attack damage and advance the random seed.
 */
bool rollFrenzyDamage(byte *resident, uint residentSize);

/**
 * Choose a target count adjusted for terminal party members and copy that many party indices
 * from a random attack order.
 */
bool selectSpecialArea(byte *resident, uint residentSize, byte *targets, byte &count);

/**
 * Randomly exchange roster positions the requested number of times without moving turn flags.
 * Parties of two or fewer are unchanged.
 */
bool juggleCombatParty(byte *resident, uint residentSize, byte swaps);

/**
 * Resolve magic resistance, saving throw and elemental protection for a character offset. Read
 * the resulting resistance flags separately from the function's success.
 */
bool checkSpecialResist(byte *resident, uint residentSize, uint16 character);

/**
 * Distinguishes immunity from a successful resistance check and an applied condition.
 */
enum SpecialConditionResult {
	kSpecialUnaffected, ///< The condition cannot affect this member.
	kSpecialResisted,   ///< The member resisted the effect.
	kSpecialApplied     ///< The member received the condition.
};

/**
 * Choose a random starting party index and scan cyclically for a member without a terminal condition.
 */
bool selectSpecialTarget(byte *resident, uint residentSize);

/**
 * Test a condition attack against the character's defenses. Apply the mask only on success and
 * distinguish immunity from resistance in result.
 */
bool applySpecialCondition(byte *resident, uint residentSize, uint16 character,
		byte mask, SpecialConditionResult &result);

/**
 * Prepare the curse special and increase the party attack penalty unless already at 255.
 */
bool applyMonsterCurse(byte *resident, uint residentSize);

/**
 * Resolve a party-wide loss of spell points, spell levels or valuables according to the acting
 * monster's special.
 */
bool applyPartySpecial(byte *resident, uint residentSize);

/**
 * Mark the monster as having acted and decode its current record. Report its turn stage after
 * checking conditions, entrapment and flight.
 */
bool beginCombatMonsterTurn(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatMonsterTurnStage &stage);

/**
 * Choose a special, melee, ranged or advance action for the active monster. Selecting a
 * special consumes one remaining use.
 */
bool chooseMonsterAction(byte *resident, uint residentSize, CombatMonsterAction &action);

/**
 * Rotate through the melee rank for a conscious target, expanding the rank if needed. Fail if
 * no eligible party member remains.
 */
bool selectCombatMeleeTarget(byte *resident, uint residentSize);

/**
 * Start at a random party position and skip terminal conditions when selecting the monster's target.
 */
bool selectRandomPartyTarget(byte *resident, uint residentSize);

/**
 * Roll the monster's weapon hits against the selected member and accumulate damage, accounting
 * for the attacker's conditions.
 */
bool rollMonsterWeaponAttack(byte *resident, uint residentSize);

/**
 * How the monster ranks change when a monster attempts to close to melee range.
 */
enum CombatAdvanceResult {
	kCombatAdvanceSwap,  ///< The acting monster exchanged places with another.
	kCombatAdvanceWait,  ///< No change to the formation.
	kCombatAdvanceExpand ///< A multiplying monster increased the group.
};

/**
 * Resolve a monster's advance as a swap into the front rank, a group expansion or a wait.
 * Report the outcome separately from a decode or roll failure.
 */
bool advanceCombatMonster(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatAdvanceResult &result);

/**
 * Load the target monster and roll the acting member's melee or missile attack. Store swing
 * count, hits, damage and any special hit type without reducing target health.
 */
bool rollPartyWeaponAttack(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte target, bool ranged);

/**
 * Update the target's condition and subtract nonlethal damage. A lethal hit is reported in
 * lethal for separate reward and removal processing.
 */
bool applyCombatMonsterDamage(byte *resident, uint residentSize, bool &lethal);

/**
 * Mark matching monster quests, roll money and gems, update loot tiers and accumulate
 * experience for the decoded target.
 */
bool addCombatMonsterRewards(byte *resident, uint residentSize);

/**
 * Decrement the enemy count and compact visible slot data, pulling in the reserve entry when
 * present. Cap melee reach at the remaining count.
 */
bool removeCombatMonsterSlot(byte *resident, uint residentSize);

/**
 * Account for a defeated reserve group and limit the remaining count to ten. Mark damage kills
 * with attack damage 0xffff.
 */
bool finishCombatReserveDeath(byte *resident, uint residentSize, bool damageKill = true);

/**
 * Split the battle experience among nonterminal members and replace the total with the
 * individual share for display.
 */
bool shareCombatExperience(byte *resident, uint residentSize);

/**
 * Roll pending item rewards from loot tiers and resident item tables, including charges and
 * attribute bonuses.
 */
bool generateVictoryItems(byte *resident, uint residentSize);

/**
 * Reset temporary combat attributes for the current party, then restore the precombat roster
 * order and count.
 */
bool restoreCombatPartyState(byte *resident, uint residentSize);

/**
 * Mark the encounter won and clear the pending treasure marker. Return whether either loot
 * tier calls for item generation.
 */
bool beginVictory(byte *state);

/**
 * Whether combat ended in victory, ended without victory or could not be resolved.
 */
enum class BattleEnd {
	invalid, ///< Failed to apply the party retreat.
	victory, ///< No monsters remain.
	leave    ///< End the battle with monsters still present.
};

/**
 * Extend the party's melee rank by one if it is smaller than the enemy count.
 */
void advanceMeleeRank(byte *state);

/**
 * Return victory if no opponents remain. Otherwise process retreat after escape or Time
 * Distortion and report a failed retreat as invalid.
 */
BattleEnd finishCombat(byte *state, uint size);

/**
 * Check the decoded monster's general weapon immunity and its immunity to attackers of a
 * particular sex.
 */
bool isWeaponImmune(const byte *state, const byte *character);

/**
 * Select a one-based attack verb from eight choices, storing the new resident seed.
 */
bool rollAttackVerb(byte *state, uint16 &verbIndex);

/**
 * Set ranged or melee attack mode and return the number of selectable monster slots, capped at ten.
 */
byte selectWeaponMode(byte *state, bool ranged);

/**
 * Family of effects applied by a monster's touch, used to select the result message.
 */
enum class TouchKind {
	theft, ///< Remove gold, gems or food.
	drain, ///< Reduce attributes, level or experience, or increase age.
	item,  ///< Destroy or alter backpack items.
	status ///< Resolve a condition or other direct character effect.
};

/**
 * Resolve a touch against a character record offset using the selected effect family. The
 * applied flag distinguishes an effect from successful processing.
 */
bool applyMonsterTouch(byte *state, uint size, uint16 record, TouchKind kind, bool &applied);

/**
 * Classify a touch code as theft, drain, inventory damage or a status effect.
 */
TouchKind monsterTouchKind(byte effect);

/**
 * How to select targets and resolve a monster's special attack.
 */
enum class MonsterSpecialKind {
	area,      ///< Affect a group of party members.
	damage,    ///< Inflict damage on a target.
	party,     ///< Apply an effect to the party as a whole.
	curse,     ///< Apply the attack curse.
	condition, ///< Resolve a condition against the selected members.
	invalid    ///< No special handler for this attack code.
};

/**
 * Select the area, party, damage or condition handler for a monster special, rejecting codes
 * outside the table.
 */
MonsterSpecialKind monsterSpecialKind(byte effect);

/**
 * Suppress a follow-up touch and return whether the affected member is unconscious or worse.
 */
bool finishAreaDamage(byte *state, uint16 record);

/**
 * Clear the ranged and pending removal flags, returning whether removal was pending.
 */
bool finishMonsterAction(byte *state);

/**
 * Clear the flight indicator after displaying the monster's departure.
 */
void finishMonsterFlight(byte *state);

/**
 * Mark removal pending and decode the monster in the moved slot, checking that its record fits
 * the supplied table.
 */
bool loadAdvancedMonster(byte *state, uint size, const byte *monsters, uint monsterSize, byte moved);

/**
 * Clear both the flight and pending removal indicators between battle actions.
 */
void resetBattleFlags(byte *state);

/**
 * Apply Power Shield and, for melee only, Shield before damaging the member at the supplied
 * record offset. Re-enable touch processing.
 */
bool applyMonsterAttack(byte *state, uint size, uint16 record, uint16 damage, bool rangedAttack);

/**
 * Select a target and roll weapon damage. Return its record offset and a melee verb index, or
 * zero for the verb on ranged attacks.
 */
bool beginMonsterAttack(byte *state, uint size, bool rangedAttack, uint16 &record, uint16 &verb);

/**
 * Decode the last remaining slot, using slot ten for reserves. An empty encounter needs no decode.
 */
bool loadLastVisibleMonster(byte *state, uint size, const byte *monsters, uint monsterSize);

/**
 * Return the acting member's resident record or null for an invalid party position or roster ID.
 */
byte *actingPartyMember(byte *state);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
