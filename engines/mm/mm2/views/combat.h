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

#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/game/combat_spells.h"

namespace MM {
namespace MM2 {
namespace Views {

class Combat : public ServiceDialog {
	enum Phase { kNextActor, kMonsterResult, kWeaponResult, kVictory, kCommand, kWeaponTarget,
		kProtection, kPanel, kExchange, kItem, kLevel, kSpell, kSpellReply, kCastResult,
		kCastError, kShowCommands, kSecondFailure, kIdentify, kSpellHit, kBanish, kAreaHit,
		kConditionHit, kItemCancelled, kItemResult };
	enum SpellKind { kOffense, kTurnUndead, kPartyTarget, kPartyWide };
	enum SpellInput { kPlain, kAtCursor, kWithMonster };
	struct SpellAction {
		uint16 id = 0, healing = 0;
		SpellKind kind = kPartyWide;
		SpellInput input = kPlain;
		Game::CombatSpellEffect effect;
		bool item = false, firstOverlay = false, single = false;
		byte available = 0, first = 0, last = 0;
	};
	struct SpellHits {
		byte count = 0, first = 0, kind = 0, end = 0, mode = 0;
		uint16 damage = 0;
		bool monster = false;
	};
	struct UndeadTargets {
		byte strength = 0, remaining = 0, target = 0, removed = 0;
	};
	struct PartyTargets {
		byte members[8] = {}, count = 0, next = 0, effect = 0, juggle = 0;
		byte savedTarget = 0, reduction = 0, magic = 0, resistance = 0, mask = 0;
		uint16 damage = 0;
		bool area = false, restore = false;
	};
	SpellAction _cast;
	SpellHits _hits;
	UndeadTargets _undead;
	PartyTargets _targets;
	Phase _phase = kNextActor;
	KeybindingMode _previousMode = KBMODE_ENCOUNTER;
	Common::String _monsterRows[11];
	byte _targetCount = 0, _level = 0;
	bool drawMonsterRow(uint i);
	bool redrawCombatMonsters();
	bool redrawCombatParty();
	bool applySpellMonsters(byte count, byte first, byte kind, const Common::String &casterName, bool monster = false);
	bool showCombatVictory();
	bool finishBattle();
	bool leave();
	bool beginRound();
	bool nextActor();
	bool endTurn();
	bool monsterTurn();
	bool pauseMonster();
	bool endMonster(bool statusSpell);
	bool showCommands(bool redraw);
	bool handleInput(uint16 key) override;
	bool chooseCommand(uint16 key);
	bool weaponAttack(byte target);
	byte *activeCharacter() const;
	bool startSpell(uint16 spellId, bool item);
	bool waitSpellReply();
	bool replyToSpell(uint16 key);
	bool beginOffense(byte target);
	bool finishOffense();
	bool castOnParty(byte target);
	bool castOnAll();
	bool finishSpell();
	bool finishItem();
	bool cancelItem();
	bool spellMessage(bool success, Phase next);
	bool beginBanish();
	bool banishNext();
	bool nextSpellHit();
	bool finishSpellTarget(bool resisted);
	bool finishMonsterTouch(uint16 record, const Common::String &targetName, bool fallen);
	bool showMonsterDamage();
	bool finishAreaTarget();
	bool showWeaponResult();
	bool waitSpellResult(Phase next);
	bool finishSpellHit();
	bool pace(Phase next);
	bool nextAreaHit();
	bool nextConditionHit();
	bool castSpell(uint16 spellId);
	bool useItem(uint16 selection);

public:
	Combat() : ServiceDialog("Combat") {}
	bool run();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
