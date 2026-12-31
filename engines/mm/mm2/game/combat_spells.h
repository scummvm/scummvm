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

#ifndef MM_MM2_GAME_COMBAT_SPELLS_H
#define MM_MM2_GAME_COMBAT_SPELLS_H

#include "common/scummsys.h"
#include "mm/mm2/game/combat_rules.h"
#include "mm/mm2/game/damage.h"

namespace MM {
namespace MM2 {
namespace Maps {

class MapData;

} // namespace Maps
namespace Game {

/**
 * Outcome of applying Heroism or Frenzy to a party member in combat.
 */
enum PartyBoost {
	kInvalidBoost,   ///< Invalid boost request.
	kHeroismApplied, ///< Heroism took effect.
	kFrenzyAttack,   ///< Resolve the attack granted by Frenzy.
	kBoostFailed     ///< The boost did not take effect.
};

/**
 * Apply Heroism's six-level boost or prepare a once-per-battle Frenzy attack at the cost of
 * the selected member's endurance and health.
 */
PartyBoost castCombatBoost(byte *state, byte target, uint16 spellId);

/**
 * What happened to one monster after its resistance checks.
 */
struct SpellHit {
	bool resisted = false; ///< The spell had no effect.
	bool status = false;   ///< A condition was applied instead of hit point damage.
	bool lethal = false;   ///< The target must be removed after the hit is shown.
	byte effect = 0;       ///< Zero-based condition index (0 to 8), valid for a status hit.
	uint16 points = 0;     ///< Damage after resistance, before removal of the monster.
};

/**
 * Resolve monster resistance and apply damage or a condition at the selected slot. Report
 * resistance, status and lethality in hit without removing the monster.
 */
bool resolveSpellHit(byte *state, uint size, byte first, byte kind, SpellHit &hit);

/**
 * How an offensive spell chooses monsters and rolls damage or a condition.
 * A per-level roll takes precedence over a single random roll and fixed damage.
 */
struct CombatSpellEffect {
	bool selectMonster = true; ///< Ask for a starting monster when there is a choice.
	bool rearOnly = false;     ///< Reject a target already in melee range.
	bool areaReserve = false;  ///< Include reserves and use the full encounter count.
	byte count = 1;            ///< Number of targets, or zero to derive it from caster level.
	byte kind = 0;             ///< One-based elemental resistance index; zero skips that test.
	byte sides = 0;            ///< Sides of the die rolled per caster level; zero omits the die.
	byte bonus = 0;            ///< Flat damage added per caster level.
	byte status = 0;           ///< One-based condition code, zero for damage or 0xff for a random condition.
	uint16 fixedDamage = 0;    ///< Damage when no dice or random range are used.
	uint16 randomLow = 0;      ///< Lower bound of the single damage roll.
	uint16 randomHigh = 0;     ///< Upper bound of that roll, or zero to disable it.
	uint16 randomBonus = 0;    ///< Amount added once to the single roll.
};

/**
 * How the combat view obtains targets for a cast.
 */
enum class CombatSpellKind {
	offense,     ///< Resolve hits against monsters.
	banish,      ///< Turn or destroy undead.
	partyTarget, ///< Choose one party member.
	partyWide    ///< Apply the spell without choosing an individual member.
};

/**
 * A spell prepared before the combat view asks for a target.
 */
struct CombatCast {
	uint16 id = 0;                                     ///< Spell identifier, including spells invoked by items.
	uint16 healing = 0;                                ///< Hit points to restore for a healing spell.
	CombatSpellKind kind = CombatSpellKind::partyWide; ///< Determines which target and resolution rules apply.
	CombatSpellEffect effect;                          ///< Target and damage rules for an offensive spell.
	bool item = false;                                 ///< The spell comes from an item rather than the spell book.
	bool firstOverlay = false;                         ///< Use the first of the two original combat casting paths.
	bool single = false;                               ///< No target choice is required, even if several targets will be hit.
	byte available = 0;                                ///< Selectable monsters or party members, depending on kind.
};

/**
 * Whether the combat view can start choosing targets for the requested spell.
 */
enum class CastPreparation {
	ready,       ///< The view can proceed to targeting.
	unsupported, ///< No combat casting path for this spell.
	invalid      ///< The cast could not be prepared.
};

/**
 * Next step after spell selection, including distinct cancellation rules for items.
 */
enum class CastOutcome {
	finish,        ///< End the cast without another target operation.
	failed,        ///< Show the standard spell failure.
	secondFailure, ///< Repeat the blocked spell failure after discarding its costs.
	itemFailed,    ///< Show failure for an item power.
	cancelItem,    ///< Cancel the item action.
	banish,        ///< Start turning undead.
	offense,       ///< Resolve an offensive spell against monsters.
	partyTarget,   ///< Apply the spell to the selected member.
	partyWide      ///< Apply the spell without a member selection.
};

/**
 * Discard costs for the first spell group and clear both item and casting indicators after cancellation.
 */
void cancelCombatItem(const CombatCast &cast, byte *state);

/**
 * Report whether the cast consumed the action. Clear the casting flag for regular spells; item
 * banishment skips the usual item turn check.
 */
bool completeCombatCast(const CombatCast &cast, byte *state);

/**
 * Consume the pending item action flag and return whether it was set.
 */
bool consumeItemTurn(byte *state);

/**
 * Reset the cast, record the caster and source, then determine the effect, available targets,
 * selection requirements and any healing roll.
 */
CastPreparation prepareCombatCast(CombatCast &cast, byte *state, uint size, byte *caster, uint16 spellId, bool item);

/**
 * Choose the next cast step from cancellation, tile restrictions, target rank and item source.
 * Update the action flag and clear applicable cancelled costs.
 */
CastOutcome resolveCombatCast(const CombatCast &cast, byte *state, bool cancelled, byte target);

/**
 * Clear banishment's reserve flag, report the need for a party refresh and charge only regular
 * casts that acted. Item casts update their action state instead.
 */
bool settleCombatCast(const CombatCast &cast, byte *state, uint size, byte *caster, bool &refreshParty);

/**
 * Roll 10 to 100 healing per party slot and restore nonterminal members up to their current
 * maximum. Reject invalid roster slots.
 */
bool healMoonRayParty(byte *state);

/**
 * Stage the stored encasement's follow-up damage and return its resistance kind. Reject an
 * unknown encasement.
 */
bool prepareEncasement(byte *state, byte &kind);

/**
 * Roll the spell's damage and status, using the selected monster's health for Mass Distortion.
 * Return the number of targets, including reserves where specified.
 */
bool rollOffensiveSpell(byte *state, const byte *character, uint16 spellId, byte target, byte available,
		const CombatSpellEffect &effect, byte &spellCount);

/**
 * On first use age the caster five years and refill party health without curing eradication. A
 * repeat use clears succeeded rather than failing the call.
 */
bool useDivineIntervention(byte *state, byte *character, bool &succeeded);

/**
 * Fill offensive spell parameters for the given ID, returning false when it has no offensive
 * effect definition.
 */
bool getCombatSpellEffect(uint16 spellId, CombatSpellEffect &effect);

/**
 * Update the selected battle protection or spell counter. A map restriction on Time Distortion
 * or Entrapment clears succeeded without failing the call.
 */
bool applyCombatSpell(byte *resident, uint size, const byte *character, uint characterSize,
		uint16 spellId, bool &succeeded);

/**
 * Progress of a spell that resolves and displays one monster hit at a time.
 */
struct SpellHits {
	byte count = 0;       ///< Targets still to process.
	byte first = 0;       ///< Zero-based monster slot for the next hit.
	byte kind = 0;        ///< Elemental resistance index, or zero for no elemental test.
	byte end = 0;         ///< Exclusive slot limit: 10 normally, 11 with reserves.
	byte mode = 0;        ///< Status mode restored before resolving another target.
	uint16 damage = 0;    ///< Original damage before individual resistance checks.
	bool monster = false; ///< Return to the monster turn rather than the party caster.
};

/**
 * Result retained for the combat message after resolving one monster target.
 */
struct MonsterSpellResult {
	SpellHit hit;             ///< Damage, resistance or condition of this target.
	char name[15] = {};       ///< Monster name copied for the result message.
	bool showRemoval = false; ///< Show a separate removal message after the hit.
	bool fled = false;        ///< Report flight rather than death on removal.
};

/**
 * Finish a lethal removal if needed, reload the last available monster after an unresisted hit
 * and advance the spell cursor.
 */
bool completeSpellTarget(SpellHits &hits, byte *state, uint size, const byte *monsters, uint monsterSize, const SpellHit &hit);

/**
 * Decode and name the current monster, resolve its hit and collect rewards on death. Remove
 * lethal targets before returning the display result.
 */
bool strikeSpellTarget(SpellHits &hits, byte *state, uint size, const byte *monsters, uint monsterSize, MonsterSpellResult &result);

/**
 * Progress through the encounter for Turn Undead or Holy Word.
 */
struct UndeadTargets {
	byte strength = 0;  ///< Upper bound of the turning roll; zero bypasses that roll.
	byte remaining = 0; ///< Monsters left to examine.
	byte target = 0;    ///< Next zero-based encounter slot to test.
	byte removed = 0;   ///< Number banished so far, used to distinguish success from failure.
};

/**
 * A monster attack in progress across one or more party members.
 * Saved attack values let each member make an independent resistance check.
 */
struct PartyTargets {
	byte members[8] = {}; ///< Zero-based party positions in resolution order.
	byte count = 0;       ///< Number of positions in members.
	byte next = 0;        ///< Index of the next entry to process.
	byte effect = 0;      ///< Monster special attack code.
	byte juggle = 0;      ///< Party shuffle count for the juggling attack.
	byte savedTarget = 0; ///< Original party target to restore when the action ends.
	byte reduction = 0;   ///< Saved damage reduction check flag.
	byte magic = 0;       ///< Saved magic resistance check flag.
	byte resistance = 0;  ///< Resistance selected for this attack.
	byte mask = 0;        ///< Condition bits applied on a failed save.
	uint16 damage = 0;    ///< Damage before applying individual defenses.
	bool area = false;    ///< The attack affects a group rather than one member.
	bool restore = false; ///< Restore the saved attack values before continuing.
};

/**
 * Restore the original damage and status mode, consume one hit and move to the next monster index.
 */
void advanceSpellHit(SpellHits &hits, byte *state);

/**
 * Mark banishment used and initialize the undead scan for Turn Undead or Holy Word. With no
 * opponents, cancel the action and return false.
 */
bool beginBanish(UndeadTargets &undead, byte *state, const byte *character, uint16 spell);

/**
 * Save the initial damage, status and target limits. The return value requests an
 * announcement, which the encasement follow-up skips.
 */
bool beginSpellHits(SpellHits &hits, byte *state, byte count, byte first, byte kind, bool monster);

/**
 * Check the remaining hit count and encounter bounds. On exhaustion clear reserve targeting
 * and reset the monster index.
 */
bool hasNextSpellHit(const SpellHits &hits, byte *state);

/**
 * Whether to display another removal, report the final result or stop on invalid data.
 */
enum class BanishStep {
	invalid, ///< Invalid encounter or monster data.
	removed, ///< Display the removal before continuing the scan.
	done,    ///< Finished with at least one removal.
	failed   ///< No undead were banished.
};

/**
 * Scan for the next undead monster that passes the strength check. Leave the cursor on a
 * successful target so the caller can remove it.
 */
BanishStep nextBanish(UndeadTargets &undead, byte *state, uint size, const byte *monsters, uint monsterSize);

/**
 * Roll the monster special once, save damage and resistance settings and choose the party
 * indices for one hit or an area attack.
 */
bool prepareAreaHits(PartyTargets &targets, byte *state, uint size, byte effect, byte index, bool area);

/**
 * Select the condition mask and prepare either a single party target or a pass over all
 * members. Preserve the previous target for cleanup.
 */
bool prepareConditionHits(PartyTargets &targets, byte *state, uint size, byte effect);

/**
 * Restore saved damage after a hit and reinstate the original resistance checks for an area
 * attack. Clear the pending restore flag.
 */
void restoreAreaHit(PartyTargets &targets, byte *state);

/**
 * What the combat view should report after resolving a spell on a party member.
 */
enum class PartyCastResult {
	invalid, ///< The effect could not be resolved.
	silent,  ///< Complete Divine Intervention without the normal message.
	blocked, ///< Casting was blocked.
	failed,  ///< The attempted effect failed.
	applied  ///< Report that the spell took effect.
};

/**
 * Apply the prepared heal, cure or resurrection to a party position, reporting the spell's
 * actual effect in applied.
 */
bool castCombatHealing(const CombatCast &cast, byte *state, uint size, byte target, bool &applied);

/**
 * Check local magic restrictions and resolve a party-wide cast. Distinguish invalid data, a
 * blocked or ineffective spell and a silent Divine Intervention.
 */
PartyCastResult castCombatParty(const CombatCast &cast, byte *state, uint size, byte *character);

/**
 * Restore the condition attack's resistance settings and the previous party target.
 */
void endConditionTargets(const PartyTargets &targets, byte *state);

/**
 * Apply Moon Ray's party healing after offensive hits and mark an item cast as having acted.
 */
bool finishOffensiveSpell(const CombatCast &cast, byte *state);

/**
 * Advance the condition target list, resolve the member's record offset and report whether the
 * condition was applied or resisted.
 */
bool nextConditionTarget(PartyTargets &targets, byte *state, uint size, uint16 &record, SpecialConditionResult &result);

/**
 * Final action after the last target, including effects on the attacking monster.
 */
enum class AreaEnd {
	invalid,        ///< Failed to finish the area action.
	juggled,        ///< The party order was shuffled.
	removeAttacker, ///< Remove the attacker after its special action.
	done            ///< Finish with the attacker still present.
};

/**
 * Restore the saved target, perform any party shuffle or award a self-destructing attacker and
 * request its removal.
 */
AreaEnd endAreaHits(const PartyTargets &targets, byte *state, uint size, const byte *monsters, uint monsterSize);

/**
 * Reset the spell action flag before selection and clear any prior item source when choosing
 * an item spell.
 */
void beginCastSelection(byte *state, bool item);

/**
 * Finish reserve accounting, clear pending removal and back up the hit cursor when a compacted
 * slot must be revisited.
 */
bool finishSpellRemoval(byte *state, uint size, SpellHits *hits);

/**
 * Select the given monster slot and decode its record into the resident work buffer, rejecting
 * a missing entry.
 */
bool loadSpellTarget(byte *state, uint size, byte first, const byte *monsters, uint monsterSize);

/**
 * Mark the selected banishment target for removal, award its loot and experience and compact
 * the remaining slots.
 */
bool removeBanishedMonster(byte *state, uint size, byte target);

/**
 * Whether a combat item can proceed to spell resolution.
 */
enum class ItemSpellCheck {
	invalid,     ///< Invalid spell request.
	unavailable, ///< The item spell cannot be used here.
	checked      ///< The availability check completed.
};

/**
 * Check an item's combat spell restrictions, consulting map ceiling data only when needed. A
 * checked result can still supply a spell error.
 */
ItemSpellCheck checkCombatItemSpell(const byte *state, byte itemSpell, const Maps::MapData &map, byte &spellError);

/**
 * Clear staged costs for blocked casts handled by the first spell group only.
 */
void discardBlockedCosts(const CombatCast &cast, byte *state);

/**
 * Consume the next party index and apply the prepared damage, returning the hit disposition
 * and affected record offset.
 */
AreaHit nextAreaTarget(PartyTargets &targets, byte *state, uint size, uint16 &record);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
