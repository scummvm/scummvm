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

#ifndef NGI_BARMALEI2000_SAVEGAME_H
#define NGI_BARMALEI2000_SAVEGAME_H

#include "common/array.h"
#include "common/stream.h"
#include "common/str.h"

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The saved variables of the stages (456FF0, 457530): a stage binds its variable to the address */
class SavedSlots {
public:
	enum {
		/** dword_4F0DF8 to dword_4F0E88: the 36 dwords that end the file */
		kBlockFirst = 0x4F0DF8,
		kBlockCount = 36
	};

	SavedSlots();

	/** The variable of a stage is the saved variable at the address of the original */
	void bind(uint32 address, int &value);
	void bind(uint32 address, bool &value);

	int get(uint32 address) const;
	void set(uint32 address, int value);
	/** The slot has a variable of a stage */
	bool isBound(uint32 address) const;

private:
	struct Slot {
		uint32 _address = 0;
		int _own = 0;
		int *_int = nullptr;
		bool *_bool = nullptr;
	};

	Slot *find(uint32 address);
	const Slot *find(uint32 address) const;

	Common::Array<Slot> _slots;
};

/** The saved variables of the stages for the game that runs */
SavedSlots &savedSlots();

/** The name of the file of a slot in the save folder: <target>.sN.var, <target>.sN.inv */
Common::String slotFileName(int slot, bool variables);
/** The same file in the folder of the game (the saves that came with it): sN.var, sN.inv */
Common::String slotGameFileName(int slot, bool variables);

/** Game_saveVariables (456FF0) and Game_loadVariables (457530) */
void saveVariables(Game &game, const Common::String &fileName);
void loadVariables(Game &game, const Common::String &fileName, const Common::String &gameFileName = Common::String());

/** SaveSlot_write (40E270): the inventory and the variables into the files of the slot */
void writeSlot(Game &game, int slot);
/** SaveSlot_load (40C500): the files of the slot are read, the stage of the file starts */
void loadSlot(Game &game, int slot);

/** SaveSlot_hitTest (40DC90): the slot at the point of the screen of the thumbnails, -1 for none */
int slotAt(int x, int y);
/** The file of the slot exists (both of its files can be opened) */
bool slotExists(int slot);
/** LevelPick_hitTest (40DE50): the picture (not the first) that has the point 3 inside its edge */
PictureObject *thumbnailAt(Scene *scene, int x, int y);
/** SaveSlot_showThumbnails (40DF20): a picture of the stage for each slot that has a saved game */
void showThumbnails(Game &game);
/** SaveSlot_removeThumbnails (40E200) */
void removeThumbnails(Game &game);
/** SaveSlot_moveCursor (40DD10): the frame goes to a picture, to the slot at the point or away */
void moveSlotCursor(Game &game, PictureObject *picture, bool anySlot, int x, int y);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
