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

class Combat : public ServiceDialog {
public:
	Combat() : ServiceDialog("Combat") {}
	using ServiceDialog::beginDialog;

	void draw() override;

private:
	enum Phase { kNextActor, kMonsterResult, kWeaponResult, kVictory, kCommand, kWeaponTarget,
		kProtection, kPanel, kExchange, kItem, kLevel, kSpell, kSpellReply, kCastResult,
		kCastError, kShowCommands, kSecondFailure, kIdentify, kSpellHit, kBanish, kAreaHit,
		kConditionHit, kItemCancelled, kItemResult };
	enum SpellInput { kPlain, kAtCursor, kWithMonster };
	struct SpellAction : Game::CombatCast {
		SpellInput input = kPlain;
		byte first = 0, last = 0;
	};
	SpellAction _cast;
	Game::SpellHits _hits;
	Game::UndeadTargets _undead;
	Game::PartyTargets _targets;
	Phase _phase = kNextActor;
	KeybindingMode _previousMode = KBMODE_ENCOUNTER;
	Common::String _monsterRows[11];
	byte _targetCount = 0, _level = 0;
	enum class Display {
		none, frame, commands, weapon, protection, item, level, spell, reply,
		error, notice, identify, victory, results
	};
	Display _display = Display::frame;
	uint16 _victories = 0;
	byte _spellError = 0, _identified = 0;
	Common::String _notice;
	byte _noticeColumn = 0;
	Common::String _resultLines[3];
	Common::String _attacker, _defender;
	byte _hitKind = 0;
	bool _ranged = false;
	bool _resultDrawn = false;

	byte *activeCharacter() const;

	bool applySpellMonsters(byte count, byte first, byte kind, const Common::String &casterName, bool monster = false);

	bool banishNext();

	bool beginBanish();

	bool beginOffense(byte target);

	bool beginRound();

	bool cancelItem();

	bool castOnAll();

	bool castOnParty(byte target);

	bool castSpell(uint16 spellId);

	bool chooseCommand(uint16 key);

	void clearResults(bool keepHeading = false);

	bool drawAttack();

	void drawCommands();

	void drawFrame();

	void drawIdentification();

	bool drawMonsterList();

	bool drawMonsterRow(uint i);

	void drawProtection();

	bool drawResults();

	void drawVictory();

	bool endMonster(bool statusSpell);

	bool endTurn();

	bool finishAreaTarget();

	bool finishBattle();

	bool finishItem();

	bool finishMonsterTouch(uint16 record, const Common::String &targetName, bool fallen);

	bool finishOffense();

	bool finishSpell();

	bool finishSpellHit();

	bool finishSpellTarget(const Game::SpellHit &hit);

	bool handleInput(uint16 key) override;

	bool leave();

	bool monsterTurn();

	bool nextActor();

	bool nextAreaHit();

	bool nextConditionHit();

	bool nextSpellHit();

	bool pace(Phase next);

	bool redrawCombatParty();

	bool refreshMonsterList();

	bool replyToSpell(uint16 key);

	bool setResult(uint line, const Common::String &text);

	void show(Display display);

	bool showCombatVictory();

	bool showCommands(bool redraw);

	bool showMonsterDamage();

	bool showWeaponResult();

	bool spellMessage(bool success, Phase next);

	bool startDialog() override;

	bool startSpell(uint16 spellId, bool item);

	bool useItem(uint16 selection);

	bool waitSpellReply();

	bool waitSpellResult(Phase next);

	bool weaponAttack(byte target);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
