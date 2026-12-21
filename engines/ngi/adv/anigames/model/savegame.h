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


#ifndef NGI_ANIGAMES_MODEL_SAVEGAME_H
#define NGI_ANIGAMES_MODEL_SAVEGAME_H

#include "common/stream.h"
#include "common/str.h"

namespace NGI {

namespace AniGames {

class LeoGame;

// The 24 bytes at the start of a saved game (Archive_open 42A080, Archive_checkHeader 42A350)
struct SaveHeader {
	enum {
		kSize = 24,
		kMagic0 = 977688407,
		kMagic1 = 812606796
	};

	uint32 _magic0 = kMagic0;
	uint32 _magic1 = kMagic1;
	int32 _reserved = 0;
	// round(LeoStatus_getTotal)
	int32 _leopards = 0;
	// the month and the year of the clock (+52, +48)
	int32 _month = 0;
	int32 _year = 0;

	bool valid() const { return _magic0 == kMagic0 && _magic1 == kMagic1; }
};

// Archive_open (42A080) of a write: the header of the game that is going
SaveHeader makeSaveHeader(const LeoGame &game);
// Archive_checkHeader (42A350): the header is read, the result tells the magic is right
bool readSaveHeader(Common::ReadStream &stream, SaveHeader &header);
void writeSaveHeader(Common::WriteStream &stream, const SaveHeader &header);

// Game_saveLoad (4217F0) without the screens: the header, then Game_serialize (4215B0)
void writeGame(LeoGame &game, Common::WriteStream &stream);
// the load: Game_resetForLoad (4213B0) first, false when the file is not a saved game or is cut,
// the game stays as it was then
bool readGame(LeoGame &game, Common::SeekableReadStream &stream);

// The saved games of the engine: the six slots of the screens are the slots 1 to 6, the file is
// the extended format of ScummVM with the game as in writeGame in front of the footer
bool saveToSlot(LeoGame &game, int slot, const Common::String &description, bool autosave);
bool loadFromSlot(LeoGame &game, int slot);
// the header of a slot, false when there is no saved game
bool slotHeader(int slot, SaveHeader &header);
// the text of a saved game in the list of the engine: the date of the game and the leopards
Common::String describeGame(const LeoGame &game);

} // End of namespace AniGames

} // End of namespace NGI

#endif
