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
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/spell_casting.h"

namespace MM {
namespace MM2 {
namespace Game {

const byte kFirstSpellByLevel[] = {0, 7, 14, 20, 26, 31, 36, 40, 44};
static const byte kSpellsPerLevel[] = {7, 7, 6, 6, 5, 5, 4, 4, 4};

bool getKnownSpellId(const byte *character, uint size, byte level, byte number, uint16 &spellId) {
	if (!character || size <= Data::kCurrentSpellLevel || level == 0 || level > 9 || number == 0 || number > kSpellsPerLevel[level - 1])
		return false;
	const byte index = kFirstSpellByLevel[level - 1] + number - 1;
	if (!(character[Data::kKnownSpells + index / 8] & (1 << (index % 8))))
		return false;
	spellId = index + ((character[Data::kClass] == Data::kArcher || character[Data::kClass] == Data::kSorcerer) ? 0 : kSpellsPerSchool);
	return true;
}

uint16 computeSpellPointCost(byte encoding, byte currentLevel, byte effectiveLevel, uint16 spellId) {
	const uint16 fixedCost = encoding & 0x0f;
	if (fixedCost)
		return fixedCost;
	const uint16 multiplier = (encoding & 0x30) >> 4;
	if (multiplier)
		return currentLevel * multiplier;
	if (effectiveLevel > 10 && spellId != kMeteorShower && spellId != kStarBurst)
		effectiveLevel = 10;
	return ((encoding & 0x40) ? 10 : 8) + effectiveLevel;
}

bool allowsSpellHere(const byte *metadata, bool combat, bool indoorsWithCeiling, byte &error) {
	error = 0;
	const byte restriction = metadata[0] >> 6;
	if (restriction == 3)
		return false;
	if (restriction == 1 && !combat) {
		error = 3;
		return false;
	}
	if (restriction == 2 && combat) {
		error = 2;
		return false;
	}
	if ((metadata[1] & 0x80) && indoorsWithCeiling) {
		error = 4;
		return false;
	}
	return true;
}

bool checkSpellRequirements(byte *resident, uint residentSize, const byte *character, uint characterSize,
		const byte *metadata, uint16 spellId, bool ceiling, byte &error) {
	if (!resident || residentSize < 0x10000 || !character || characterSize < 0x73 || !metadata)
		return false;
	const uint16 pointCost = computeSpellPointCost(metadata[1], character[Data::kCurrentLevel], resident[Data::kEncounterMonsterCount], spellId);
	WRITE_LE_UINT16(resident + Data::kSelectedSpellPointCost, pointCost);
	if (!allowsSpellHere(metadata, resident[Data::kPanelMode] == Data::kCombatPanel,
			resident[Data::kOutdoors] != 1 && ceiling, error))
		return false;
	uint16 gemCost = metadata[0] & 0x3f;
	if (gemCost > 50)
		gemCost = 100;
	WRITE_LE_UINT16(resident + Data::kSelectedSpellGemCost, gemCost);
	if (gemCost > READ_LE_UINT16(character + Data::kGems)) {
		error = 5;
		return false;
	}
	if (pointCost > READ_LE_UINT16(character + Data::kSpellPoints)) {
		error = 6;
		return false;
	}
	return true;
}

bool applySpellCosts(byte *resident, uint residentSize, byte *character, uint characterSize) {
	if (!resident || residentSize < 0x10000 || !character || characterSize < 0x5e)
		return false;
	const uint16 gems = READ_LE_UINT16(character + Data::kGems);
	const uint16 points = READ_LE_UINT16(character + Data::kSpellPoints);
	const uint16 gemCost = READ_LE_UINT16(resident + Data::kSelectedSpellGemCost);
	const uint16 pointCost = READ_LE_UINT16(resident + Data::kSelectedSpellPointCost);
	WRITE_LE_UINT16(character + Data::kGems, (uint16)(gems - gemCost));
	if (pointCost <= points)
		WRITE_LE_UINT16(character + Data::kSpellPoints, points - pointCost);
	clearSpellCosts(resident);
	if (!resident[Data::kPlayExitState])
		resident[Data::kRefreshCharacterSheet] = 1;
	return true;
}

void clearSpellCosts(byte *resident) {
	WRITE_LE_UINT16(resident + Data::kSelectedSpellPointCost, 0);
	WRITE_LE_UINT16(resident + Data::kSelectedSpellGemCost, 0);
}

bool settlePartySpell(byte *resident, uint size, byte *caster, bool fromItem) {
	if (fromItem || !resident[Data::kSpellActed])
		return true;
	if (!applySpellCosts(resident, size, caster, Data::kCharacterRecordSize))
		return false;
	resident[Data::kSpellActed] = 0;
	resident[Data::kCastingSpell] = 0;
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
