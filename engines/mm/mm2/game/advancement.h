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

#ifndef MM_MM2_GAME_ADVANCEMENT_H
#define MM_MM2_GAME_ADVANCEMENT_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Presents the training results and provides access to pooled party gold.
 */
class TrainingServices {
public:
	/**
	 * Allow service implementations to be released through the training interface.
	 */
	virtual ~TrainingServices() {}

	/**
	 * Erase an inclusive rectangle of text cells using the current window background.
	 */
	virtual void clearTrainingCells(byte left, byte top, byte right, byte bottom) = 0;

	/**
	 * Clear the numbered screen region used by the training or reward display.
	 */
	virtual void clearTrainingRegion(uint16 region) = 0;

	/**
	 * Set the column and row for subsequent training text in character cells.
	 */
	virtual void setTrainingCursor(byte x, byte y) = 0;

	/**
	 * Print the name from the resident item definition at the training cursor.
	 */
	virtual void writeItemName(byte item) = 0;

	/**
	 * Wrap a string at the current training cursor and retain the resulting position.
	 */
	virtual void writeText(const char *text) = 0;

	/**
	 * Draw one glyph using the current highlight setting and advance the training cursor.
	 */
	virtual void writeTrainingCharacter(byte value) = 0;

	/**
	 * Print a full 32-bit gold amount at the training cursor.
	 */
	virtual void writeTrainingGold(uint32 value) = 0;

	/**
	 * Print a 16-bit decimal value using the same cursor as training messages.
	 */
	virtual void writeTrainingNumber(uint16 value) = 0;

	/**
	 * Select inverse text for subsequent output when enabled.
	 */
	virtual void setTrainingHighlight(bool enabled) = 0;

	/**
	 * Show the hint for returning to the preceding selection with Escape.
	 */
	virtual void drawEscapePrompt() = 0;

	/**
	 * Restore the border intersections around the service display.
	 */
	virtual void drawTrainingJunctions() = 0;

	/**
	 * Draw the divider above the play status area.
	 */
	virtual void drawTrainingSeparator() = 0;

	/**
	 * Refresh play regions marked dirty during the visit.
	 */
	virtual void finishTrainingRegions() = 0;

	/**
	 * Pool regular adventurers' gold on the selected party member. Selecting a hireling leaves
	 * balances unchanged.
	 */
	virtual bool gatherTrainingGold(uint16 partyIndex) = 0;
};

/**
 * Compute the town's next-level fee for the given record and party position. Hirelings train
 * free. Return false for invalid storage or an unknown town rate.
 */
bool calculateTrainingCost(const byte *resident, uint residentSize, uint16 record,
		int16 partyIndex, uint32 &cost);

/**
 * Calculate the cumulative experience required for the next base level from the class table
 * and higher-level bands. Return false for an invalid record buffer.
 */
bool getTrainingExperience(const byte *resident, uint residentSize, uint16 record,
		uint32 &experience);

/**
 * Update spell proficiency, learned spells and spell points after training. The gained output
 * reports a spell level increase, not the number of spells learned.
 */
bool applyTrainingSpellGain(byte *resident, uint residentSize, uint16 record,
		uint16 &gained);

/**
 * What the trainer reports for one character. Gains and balance apply only on advancement.
 */
struct TrainingResult {
	/**
	 * Result of a valid request to train.
	 */
	enum Outcome {
		kAdvanced, ///< The character gained a level.
		kUnwell,   ///< The current condition prevents training.
		kNeedGold  ///< The character cannot pay the fee.
	};
	Outcome outcome = kAdvanced; ///< Whether training succeeded or why it was refused.
	uint16 hitPoints = 0;        ///< Hit points gained this level.
	uint16 spellLevels = 0;      ///< Spell levels gained during training.
	uint32 gold = 0;             ///< Gold held by the character after payment or reward.
};

/**
 * Apply training to a roster record. A refusal is reported in the result;
 * false indicates that the operation itself could not be completed.
 */
bool trainCharacter(byte *resident, uint residentSize, uint16 record, uint32 cost,
		TrainingResult &result);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
