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
 */

#ifndef MM_MM2_GAME_ADVANCEMENT_H
#define MM_MM2_GAME_ADVANCEMENT_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

class TrainingServices {
public:
	virtual ~TrainingServices() {}
	virtual void clearTrainingRegion(uint16 region) = 0;
	virtual void setTrainingCursor(byte x, byte y) = 0;
	virtual void writeTrainingString(uint16 offset) = 0;
	virtual void writeTrainingCharacter(byte value) = 0;
	virtual void writeTrainingNumber(uint16 value) = 0;
	virtual void writeTrainingGold(uint32 value) = 0;
	virtual void clearTrainingCells(byte left, byte top, byte right, byte bottom) = 0;
	virtual bool advanceTrainingAnimation() = 0;
	virtual bool readTrainingKey(uint16 &key) = 0;
	virtual void setTrainingHighlight(bool enabled) = 0;
	virtual bool trainingStartupPrompt() = 0;
	virtual void drawTrainingJunctions() = 0;
	virtual void drawTrainingEscape() = 0;
	virtual bool gatherTrainingGold(uint16 partyIndex) = 0;
	virtual void drawTrainingSeparator() = 0;
	virtual void finishTrainingRegions() = 0;
};

bool calculateTrainingCost(const byte *resident, uint residentSize, uint16 record,
		int16 partyIndex, uint32 &cost);

bool getTrainingExperience(const byte *resident, uint residentSize, uint16 record,
		uint32 &experience);

bool applyTrainingSpellGain(byte *resident, uint residentSize, uint16 record,
		uint16 &gained);

bool trainCharacter(byte *resident, uint residentSize, uint16 record, uint32 cost,
		TrainingServices &services);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
