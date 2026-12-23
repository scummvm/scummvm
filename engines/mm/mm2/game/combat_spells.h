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

enum PartyBoost { kInvalidBoost, kHeroismApplied, kFrenzyAttack, kBoostFailed };

PartyBoost castCombatBoost(byte *state, byte target, uint16 spellId);

struct SpellHit {
	bool resisted = false, status = false, lethal = false;
	byte effect = 0;
	uint16 points = 0;
};

bool resolveSpellHit(byte *state, uint size, byte first, byte kind, SpellHit &hit);

struct CombatSpellEffect {
	bool selectMonster = true;
	bool rearOnly = false;
	bool areaReserve = false;
	byte count = 1;
	byte kind = 0;
	byte sides = 0;
	byte bonus = 0;
	byte status = 0;
	uint16 fixedDamage = 0;
	uint16 randomLow = 0;
	uint16 randomHigh = 0;
	uint16 randomBonus = 0;
};

enum class CombatSpellKind { offense, banish, partyTarget, partyWide };
struct CombatCast {
	uint16 id = 0, healing = 0;
	CombatSpellKind kind = CombatSpellKind::partyWide;
	CombatSpellEffect effect;
	bool item = false, firstOverlay = false, single = false;
	byte available = 0;
};

enum class CastPreparation { ready, unsupported, invalid };
enum class CastOutcome { finish, failed, secondFailure, itemFailed, cancelItem, banish, offense, partyTarget, partyWide };

void cancelCombatItem(const CombatCast &cast, byte *state);

bool completeCombatCast(const CombatCast &cast, byte *state);

bool consumeItemTurn(byte *state);

CastPreparation prepareCombatCast(CombatCast &cast, byte *state, uint size, byte *caster, uint16 spellId, bool item);

CastOutcome resolveCombatCast(const CombatCast &cast, byte *state, bool cancelled, byte target);

bool settleCombatCast(const CombatCast &cast, byte *state, uint size, byte *caster, bool &refreshParty);

bool healMoonRayParty(byte *state);

bool prepareEncasement(byte *state, byte &kind);

bool rollOffensiveSpell(byte *state, const byte *character, uint16 spellId, byte target, byte available,
		const CombatSpellEffect &effect, byte &spellCount);

bool useDivineIntervention(byte *state, byte *character, bool &succeeded);

bool getCombatSpellEffect(uint16 spellId, CombatSpellEffect &effect);

bool applyCombatSpell(byte *resident, uint size, const byte *character, uint characterSize,
		uint16 spellId, bool &succeeded);

struct SpellHits {
	byte count = 0, first = 0, kind = 0, end = 0, mode = 0;
	uint16 damage = 0;
	bool monster = false;
};
struct MonsterSpellResult {
	SpellHit hit;
	char name[15] = {};
	bool showRemoval = false, fled = false;
};

bool completeSpellTarget(SpellHits &hits, byte *state, uint size, const byte *monsters, uint monsterSize, const SpellHit &hit);

bool strikeSpellTarget(SpellHits &hits, byte *state, uint size, const byte *monsters, uint monsterSize, MonsterSpellResult &result);

struct UndeadTargets {
	byte strength = 0, remaining = 0, target = 0, removed = 0;
};
struct PartyTargets {
	byte members[8] = {}, count = 0, next = 0, effect = 0, juggle = 0;
	byte savedTarget = 0, reduction = 0, magic = 0, resistance = 0, mask = 0;
	uint16 damage = 0;
	bool area = false, restore = false;
};

void advanceSpellHit(SpellHits &hits, byte *state);

bool beginBanish(UndeadTargets &undead, byte *state, const byte *character, uint16 spell);

bool beginSpellHits(SpellHits &hits, byte *state, byte count, byte first, byte kind, bool monster);

bool hasNextSpellHit(const SpellHits &hits, byte *state);
enum class BanishStep { invalid, removed, done, failed };

BanishStep nextBanish(UndeadTargets &undead, byte *state, uint size, const byte *monsters, uint monsterSize);

bool prepareAreaHits(PartyTargets &targets, byte *state, uint size, byte effect, byte index, bool area);

bool prepareConditionHits(PartyTargets &targets, byte *state, uint size, byte effect);

void restoreAreaHit(PartyTargets &targets, byte *state);
enum class PartyCastResult { invalid, silent, blocked, failed, applied };

bool castCombatHealing(const CombatCast &cast, byte *state, uint size, byte target, bool &applied);

PartyCastResult castCombatParty(const CombatCast &cast, byte *state, uint size, byte *character);

void endConditionTargets(const PartyTargets &targets, byte *state);

bool finishOffensiveSpell(const CombatCast &cast, byte *state);

bool nextConditionTarget(PartyTargets &targets, byte *state, uint size, uint16 &record, SpecialConditionResult &result);
enum class AreaEnd { invalid, juggled, removeAttacker, done };

AreaEnd endAreaHits(const PartyTargets &targets, byte *state, uint size, const byte *monsters, uint monsterSize);

void beginCastSelection(byte *state, bool item);

bool finishSpellRemoval(byte *state, uint size, SpellHits *hits);

bool loadSpellTarget(byte *state, uint size, byte first, const byte *monsters, uint monsterSize);

bool removeBanishedMonster(byte *state, uint size, byte target);

enum class ItemSpellCheck { invalid, unavailable, checked };

ItemSpellCheck checkCombatItemSpell(const byte *state, byte itemSpell, const Maps::MapData &map, byte &spellError);

void discardBlockedCosts(const CombatCast &cast, byte *state);

AreaHit nextAreaTarget(PartyTargets &targets, byte *state, uint size, uint16 &record);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
