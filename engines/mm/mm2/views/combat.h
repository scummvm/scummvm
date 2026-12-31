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

#ifndef MM_MM2_VIEWS_COMBAT_H
#define MM_MM2_VIEWS_COMBAT_H

#include "mm/mm2/game/combat_spells.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Advances a fight between turns, pausing for commands, target choices and results.
 */
class Combat : public ServiceDialog {
public:
	/**
	 * Register the turn-based combat view.
	 */
	Combat() : ServiceDialog("Combat") {}

	/**
	 * Allow the encounter view to start a battle.
	 */
	using ServiceDialog::beginDialog;

	/**
	 * Paint the active battle display, retaining the current result drawing status for the caller.
	 */
	void draw() override;

private:
	/**
	 * Where the combat turn resumes after input, a child view or a timed result message.
	 */
	enum Phase {
		kNextActor,     ///< Select the next actor in initiative order.
		kMonsterResult, ///< Finish the monster's turn after showing its result.
		kWeaponResult,  ///< End the party member's turn after a weapon attack.
		kVictory,       ///< Leave combat after the victory display.
		kCommand,       ///< Choose an available action for the acting character.
		kWeaponTarget,  ///< Choose a monster by letter or cancel the attack.
		kProtection,    ///< Wait for Escape to close the protection display.
		kPanel,         ///< Return from the auxiliary panel to combat commands.
		kExchange,      ///< Apply the positions chosen in the party order dialog.
		kItem,          ///< Choose an item to use.
		kLevel,         ///< Read the spell level.
		kSpell,         ///< Read a spell number within that level.
		kSpellReply,    ///< Accept a target key or cancel the pending spell.
		kCastResult,    ///< Complete the spell after displaying its result.
		kCastError,     ///< Return to the commands after a casting error.
		kShowCommands,  ///< Redisplay commands without resolving another attack.
		kSecondFailure, ///< Discard blocked spell costs before repeating the failure message.
		kIdentify,      ///< Close the monster identification display.
		kSpellHit,      ///< Resolve the next monster hit by the spell.
		kBanish,        ///< Continue the undead removal sequence.
		kAreaHit,       ///< Resolve the next party member affected by area damage.
		kConditionHit,  ///< Process the next condition target.
		kItemCancelled, ///< Return from a cancelled item selection.
		kItemResult     ///< Complete the item action after its result.
	};

	/**
	 * How the combat view polls for a spell target while the scene is visible.
	 */
	enum SpellInput {
		kPlain,      ///< Read the selection directly.
		kAtCursor,   ///< Poll with the input cursor visible.
		kWithMonster ///< Animate the monster while choosing a target.
	};

	/**
	 * Input still needed by the combat view for a prepared cast.
	 */
	struct SpellAction : Game::CombatCast {
		SpellInput input = kPlain; ///< How to display and poll the target prompt.
		byte first = 0;            ///< Lowest accepted key: A for monsters, 1 for party members, Return for confirmation.
		byte last = 0;             ///< Highest accepted key, inclusive.
	};
	SpellAction _cast;                               ///< Spell and input range retained while selecting a target.
	Game::SpellHits _hits;                           ///< Progress through monsters affected by a spell.
	Game::UndeadTargets _undead;                     ///< Progress of Turn Undead or Holy Word.
	Game::PartyTargets _targets;                     ///< Party members still to resolve for a monster attack.
	Phase _phase = kNextActor;                       ///< Point in the turn sequence to resume after input or a result.
	KeybindingMode _previousMode = KBMODE_ENCOUNTER; ///< Keymap mode to restore after combat.
	Common::String _monsterRows[11];                 ///< Cached text for each displayed monster row.
	byte _targetCount = 0;                           ///< Number of letter choices for the current weapon attack.
	byte _level = 0;                                 ///< Spell level selected before choosing a spell.

	/**
	 * Content to repaint without resolving the combat action again.
	 */
	enum class Display {
		none,       ///< No combat repaint pending.
		frame,      ///< Draw the combat border and layout.
		commands,   ///< Show available actions.
		weapon,     ///< Ask which monster to attack.
		protection, ///< Show active protections.
		item,       ///< Prompt for an inventory item.
		level,      ///< Prompt for spell level.
		spell,      ///< Prompt for spell number.
		reply,      ///< Show the target or confirmation prompt.
		error,      ///< Display the casting error.
		notice,     ///< Show a short notice at its saved column.
		identify,   ///< Show the identified monster's details.
		victory,    ///< Display the victory count.
		results     ///< Draw the retained action messages.
	};
	Display _display = Display::frame; ///< Portion of the combat screen requested by the next draw.
	uint16 _victories = 0;             ///< Victory counter returned by the combat rules.
	byte _spellError = 0;              ///< Spell failure code used to choose the error message.
	byte _identified = 0;              ///< Monster target selected for identification.
	Common::String _notice;            ///< Text of the current combat notification.
	byte _noticeColumn = 0;            ///< Starting text column for the notification.
	Common::String _resultLines[3];    ///< Up to three lines describing the current action.
	Common::String _attacker;          ///< Name used as the subject of the attack message.
	Common::String _defender;          ///< Name of the target in the attack message.
	byte _hitKind = 0;                 ///< Melee wording: zero for a normal hit, one for a backstab, otherwise critical.
	bool _ranged = false;              ///< Use shooting rather than melee wording.
	bool _resultDrawn = false;         ///< Whether drawing the result succeeded.

	/**
	 * Return the acting party member's mutable record or null if no valid member is acting.
	 */
	byte *activeCharacter() const;

	/**
	 * Initialize a sequence of monster hits from the first target, count and effect kind. Start
	 * its first hit with the appropriate caster heading.
	 */
	bool applySpellMonsters(byte count, byte first, byte kind, const Common::String &casterName, bool monster = false);

	/**
	 * Advance the undead scan, presenting a banishment or failure before continuing or settling
	 * the spell.
	 */
	bool banishNext();

	/**
	 * Initialize banishment for the active caster, settling immediately if no scan is needed.
	 */
	bool beginBanish();

	/**
	 * Prepare the offensive effect for the chosen monster and begin its sequence of hits.
	 */
	bool beginOffense(byte target);

	/**
	 * Initialize the round, refresh both rosters and schedule actor selection.
	 */
	bool beginRound();

	/**
	 * Cancel the active item cast and restore the party display and command menu.
	 */
	bool cancelItem();

	/**
	 * Resolve a party-wide spell and either settle it silently or display the outcome.
	 */
	bool castOnAll();

	/**
	 * Apply a spell to a party position, handling boosts and their follow-up monster effects.
	 */
	bool castOnParty(byte target);

	/**
	 * Check a selected spell before casting, showing a timed error or restoring commands when rejected.
	 */
	bool castSpell(uint16 spellId);

	/**
	 * Dispatch the acting member's command, opening target selection or a child view when required.
	 */
	bool chooseCommand(uint16 key);

	/**
	 * Clear the battle result area, optionally preserving the first line and combatant names.
	 */
	void clearResults(bool keepHeading = false);

	/**
	 * Write the attack description with wrapped, highlighted names. Return false on a text
	 * rendering failure.
	 */
	bool drawAttack();

	/**
	 * Display the acting character and available commands when a valid actor is selected.
	 */
	void drawCommands();

	/**
	 * Clear and frame the battle area with the resident border color.
	 */
	void drawFrame();

	/**
	 * Display the selected monster's identifier, name and combat details.
	 */
	void drawIdentification();

	/**
	 * Refresh all eleven visible monster rows, stopping if a row cannot be rendered.
	 */
	bool drawMonsterList();

	/**
	 * Draw the indexed monster or clear its row beyond the current group. Return false on invalid data.
	 */
	bool drawMonsterRow(uint i);

	/**
	 * Replace the monster list with the party's active protection counters.
	 */
	void drawProtection();

	/**
	 * Draw the attack heading and wrap the stored result lines. Report any rendering failure.
	 */
	bool drawResults();

	/**
	 * Replace the monster area with the victory summary.
	 */
	void drawVictory();

	/**
	 * Restore the acting monster's row when needed and advance the turn, skipping normal action
	 * cleanup for a status spell.
	 */
	bool endMonster(bool statusSpell);

	/**
	 * Check for the end of battle or schedule the next actor.
	 */
	bool endTurn();

	/**
	 * Refresh party damage and flag the area effect display for restoration after the combat delay.
	 */
	bool finishAreaTarget();

	/**
	 * Resolve the final battle state, reporting invalid data or proceeding to victory or departure.
	 */
	bool finishBattle();

	/**
	 * End the turn only if item use consumed it, otherwise reopen commands.
	 */
	bool finishItem();

	/**
	 * Check the struck member for a touch effect and suppress its extra message if a fall was
	 * already displayed.
	 */
	bool finishMonsterTouch(uint16 record, const Common::String &targetName, bool fallen);

	/**
	 * Finalize the offensive effect before settling the cast.
	 */
	bool finishOffense();

	/**
	 * Settle the cast, refresh affected party records and either spend the turn or return to commands.
	 */
	bool finishSpell();

	/**
	 * Continue a hit sequence or finish the monster status action or party offensive spell that
	 * started it.
	 */
	bool finishSpellHit();

	/**
	 * Commit a single hit, redrawing the monster list for an unresisted effect before the next delay.
	 */
	bool finishSpellTarget(const Game::SpellHit &hit);

	/**
	 * Resume the current battle phase after a key, timed result, sound or child dialog.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Restore the pre-battle key bindings and close combat.
	 */
	bool leave();

	/**
	 * Resolve a monster action, dispatching attacks, spell effects and timed damage messages.
	 */
	bool monsterTurn();

	/**
	 * Select the next actor, skipping incapacitated members and checking the battle outcome at
	 * round boundaries.
	 */
	bool nextActor();

	/**
	 * Process the next party target of an area attack or finish the monster action when the
	 * sequence ends.
	 */
	bool nextAreaHit();

	/**
	 * Resolve the next special condition and end the monster turn after all targets are handled.
	 */
	bool nextConditionHit();

	/**
	 * Resolve one monster spell hit and arrange any sound before committing the target result.
	 */
	bool nextSpellHit();

	/**
	 * Schedule the next phase after an interruptible wait scaled by the combat delay setting.
	 */
	bool pace(Phase next);

	/**
	 * Refresh both columns of the party display, clearing unused slots and rejecting invalid
	 * member records.
	 */
	bool redrawCombatParty();

	/**
	 * Load the last visible monster record and rebuild the monster rows on success.
	 */
	bool refreshMonsterList();

	/**
	 * Resolve the spell reply into a target, cancellation or failure, distinguishing item and
	 * caster outcomes.
	 */
	bool replyToSpell(uint16 key);

	/**
	 * Replace the indexed result line and present the result area. Return whether drawing succeeded.
	 */
	bool setResult(uint line, const Common::String &text);

	/**
	 * Select a battle display, present it and update the screen immediately.
	 */
	void show(Display display);

	/**
	 * Generate eligible loot, share experience and record the victory before playing the victory effect.
	 */
	bool showCombatVictory();

	/**
	 * Wait for the acting character's command, optionally rebuilding the choices before input.
	 */
	bool showCommands(bool redraw);

	/**
	 * Update the party rows after monster damage and pace the result.
	 */
	bool showMonsterDamage();

	/**
	 * Flush the weapon attack display and schedule the result delay.
	 */
	bool showWeaponResult();

	/**
	 * Present success or failure, playing the failure sound before waiting for the specified continuation.
	 */
	bool spellMessage(bool success, Phase next);

	/**
	 * Save the current bindings, select combat mode and initialize the battle display and first round.
	 */
	bool startDialog() override;

	/**
	 * Prepare a learned or item spell and request a reply unless the cast can proceed immediately.
	 */
	bool startSpell(uint16 spellId, bool item);

	/**
	 * Resolve the selected combat item, displaying errors or starting its spell when applicable.
	 */
	bool useItem(uint16 selection);

	/**
	 * Wait for the prepared spell's reply with the required animation, cursor or plain key input.
	 */
	bool waitSpellReply();

	/**
	 * Set the continuation phase and allow a key to interrupt the spell result delay.
	 */
	bool waitSpellResult(Phase next);

	/**
	 * Resolve the acting member's attack against a monster index and handle casualties and reserve
	 * replacements before continuing.
	 */
	bool weaponAttack(byte target);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
