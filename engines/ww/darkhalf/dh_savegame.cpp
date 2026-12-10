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

#include "common/savefile.h"
#include "common/serializer.h"
#include "common/system.h"
#include "graphics/cursorman.h"

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/gxlarchive.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// Savegames: dh01.sav to dh12.sav with the original save/load screen, dh00.sav to dh99.sav with the ScummVM ones.
// The first 700 bytes are the data of the original savegame (writeSavegame / readSavegame), followed by the
// ScummVM header (description, thumbnail, date). Savegames of the original game can be loaded.

// Names of the rooms displayed by the original save/load screen (sub_1FD15)
static const char *const kSavegameRoomNames[33] = {
	"Living room", "Bedroom", "Tavern", "Study", "Miriam's Apartment", "Reggie's Office", "Cemetery", "Cemetery",
	"University", "Road to town", "Town", "Town", "Outside Thad's house", "Photo store", "Outside Fred's Apartment",
	"Outside the hospital", "Restaurant", "Town", "Town", "Outside Thad's house", "Barber Shop", "Hardware Store",
	"Hallway of Fred's apartment", "Fred's Apartment", "Outside Miriam's apartment", "Foyer in Miriam's apartment",
	"Rick's office", "Inside the hospital", "Outside Rick's office",
	// Original bug: there's no name for room 29, which doesn't exist: the buffer still contains the filename
	nullptr,
	"Inside the toolshed", "Searching the truck", "Searching the drawer"
};

static const int kOriginalSavegameSize = 700;

static Common::String getSavegameFilename(int slot) {
	return Common::String::format("dh%02d.sav", slot);
}

// The data of the original savegame, in the original order (writeSavegame and readSavegame)
void GameDarkHalf::syncSavegame(Common::Serializer &s) {
	int16 value;

	value = _roomNumber;
	s.syncAsSint16LE(value);
	_roomNumber = value;
	value = _chapter;
	s.syncAsSint16LE(value);
	_chapter = value;
	s.syncAsUint16LE(_gameFlags0);
	for (int i = 0; i < kInventoryItemsCount; ++i)
		s.syncAsSint16LE(_inventoryItems[i].locationId);
	value = _thadDirection;
	s.syncAsSint16LE(value);
	_thadDirection = value;
	s.syncAsSint16LE(_moneyAmount);
	s.syncAsSint16LE(_quarterCount);
	value = _thadX;
	s.syncAsSint16LE(value);
	_thadX = value;
	value = _thadY;
	s.syncAsSint16LE(value);
	_thadY = value;
	s.syncAsUint16LE(_gameFlags1);
	s.syncAsUint16LE(_gameFlags2);
	s.syncAsUint16LE(_gameFlags3);
	s.syncAsUint16LE(_gameFlags4);
	s.syncAsUint16LE(_gameFlags5);
	s.syncAsUint16LE(_gameFlags6);
	s.syncAsUint16LE(_gameFlags7);
	for (int i = 0; i < 6; ++i)
		s.syncAsSint16LE(guess_townMapLocations[i]);
	// saveRoomObjects / loadRoomObjects
	for (int i = 0; i < kRoomObjectsCount; ++i)
		s.syncAsSint16LE(_roomObjectRooms[i]);
}

bool GameDarkHalf::writeSavegame(int slot, const Common::String *desc) {
	Common::OutSaveFile *saveFile = g_system->getSavefileManager()->openForSaving(getSavegameFilename(slot), false);
	if (!saveFile) {
		warning("Can't create savegame slot %d", slot);
		return false;
	}

	Common::Serializer s(nullptr, saveFile);
	syncSavegame(s);

	// The ScummVM header. When saving from the game menu, the thumbnail shows the room without the menu
	SavegameHeader header;
	Common::String saveName = desc ? *desc : Common::String::format("Unnamed savegame %2d", slot);
	// For debugging purposes - mentions by default the room number.
	// ScummVM can't prefill the description of its save dialog, so the room number is added in front of it.
	// When an existing savegame is overwritten, its previous room number is replaced.
	// The autosave slot is left alone: ScummVM checks its description before overwriting it.
	if (slot == _vm->getAutosaveSlot()) {
		header.saveName = saveName;
	} else {
		if (saveName.hasPrefix("Room ")) {
			const char *separator = strstr(saveName.c_str(), " : ");
			if (separator)
				saveName = Common::String(separator + 3);
		}
		header.saveName = Common::String::format("Room %d : %s", _roomNumber, saveName.c_str());
	}
	header.version = kWWSavegameVersion;
	_vm->writeSavegameHeader(saveFile, header, _menuScreenCopy);
	saveFile->finalize();
	delete saveFile;
	return true;
}

bool GameDarkHalf::readSavegame(int slot) {
	Common::InSaveFile *saveFile = g_system->getSavefileManager()->openForLoading(getSavegameFilename(slot));
	if (!saveFile) {
		warning("Can't read savegame slot %d", slot);
		return false;
	}

	// The music and sound settings are kept (bits 0x1 and 0x2 of _gameFlags5)
	const uint16 audioFlags = _gameFlags5 & 3;
	Common::Serializer s(saveFile, nullptr);
	syncSavegame(s);
	delete saveFile;
	_gameFlags5 = (_gameFlags5 & ~3) | audioFlags;

	// Thad's sprites: disguised or not. The original calls r5_putOnDisguise, whose refreshBackground is done by the callers here
	for (int i = 0; i < 6; ++i) {
		delete _standingSprites[i];
		_standingSprites[i] = nullptr;
		for (int j = 0; j < 4; ++j) {
			delete _walkingSprites[i][j];
			_walkingSprites[i][j] = nullptr;
		}
	}
	if (_gameFlags4 & 0x40) {
		r5_loadDisguiseSprites();
		_inventoryItems[kItemDisguise].locationId = -2;
		moveObjectToRoom(kObjR12PoliceVan, 12);
	} else {
		initSprites();
	}

	_isInventoryOpen = false;
	_verbNumber = -1;
	_hotspotTextId = -1;
	return true;
}

bool GameDarkHalf::canSaveLoadGameStateCurrently() {
	// Only between two actions or from the game menu, and not during the ending (the game menu isn't available either)
	return _isSaveLoadAllowed && !(_gameFlags4 & 0x4000);
}

Common::Error GameDarkHalf::saveGameState(int slot, const Common::String &desc) {
	return writeSavegame(slot, &desc) ? Common::kNoError : Common::kWritingFailed;
}

Common::Error GameDarkHalf::loadGameState(int slot) {
	freeAnimationVirtuals(3);
	if (!readSavegame(slot))
		return Common::kReadingFailed;

	// The room is displayed by the game loop (or by the game menu), outside of the ScummVM dialog
	_isRoomRefreshPending = true;
	return Common::kNoError;
}

// Displays the content of a slot in the text area (sub_1FD15): the location, the day and the inventory.
// Returns false if the slot is empty.
bool GameDarkHalf::displaySavegameSlot(int slot) {
	beginDialog("misc.txt");
	_vm->_screen->fillRect(0, 132, 320, 200, 0);

	const Common::String filename = getSavegameFilename(slot);
	Common::InSaveFile *saveFile = g_system->getSavefileManager()->openForLoading(filename);
	if (!saveFile) {
		_vm->_screen->drawText(_font, Common::String::format("SAVED GAME %02d", slot).c_str(), 120, 134, 15);
		_vm->_screen->drawText(_font, "Currently unused", 116, 154, 15);
		endDialog();
		return false;
	}

	const int roomNumber = saveFile->readSint16LE();
	const int chapter = saveFile->readSint16LE();
	const uint16 gameFlags0 = saveFile->readUint16LE();
	int16 locations[kInventoryItemsCount];
	for (int i = 0; i < kInventoryItemsCount; ++i)
		locations[i] = saveFile->readSint16LE();
	delete saveFile;

	const char *roomName = (roomNumber >= 0 && roomNumber < 33) ? kSavegameRoomNames[roomNumber] : nullptr;
	_vm->_screen->drawText(_font, Common::String::format("LOCATION: %s", roomName ? roomName : filename.c_str()).c_str(), 3, 134, 15);
	_vm->_screen->drawText(_font, Common::String::format("DAY #: %d (%s)", chapter, (gameFlags0 & 0x20) ? "daytime" : "nighttime").c_str(), 203, 134, 15);
	_vm->_screen->drawText(_font, "INV:", 3, 146, 15);
	endDialog();

	GxlArchive *kua01Gxl = new GxlArchive("kua01");
	int x = 30;
	int y = 146;
	for (int i = 0; i < kInventoryItemsCount; ++i) {
		if (locations[i] != -1)
			continue;
		_vm->drawImageToScreen(kua01Gxl, _inventoryItems[i].iconName.c_str(), x, y);
		x += 26;
		if (x > 300) {
			x = 4;
			y += 20;
		}
	}
	delete kua01Gxl;
	return true;
}

// The original save (false) or load (true) screen (sub_201EA): 12 slots in two columns, the content of the selected
// slot in the text area, the Save or Load button at the top and Cancel at the bottom
void GameDarkHalf::saveLoadMenu(bool load) {
	static const int kColumnX[2] = { 78, 166 };

	CursorMan.showMouse(false);
	WWSurface *menuSurface = new WWSurface(178, 123);
	_vm->drawImageToSurface(_kua00Gxl, "savemenu.pcx", menuSurface, 0, 0);
	if (load)
		_vm->drawImageToSurface(_kua00Gxl, "loadbtn.pcx", menuSurface, 56, 5);
	WWSurface *slotSurfaces[12];
	for (int i = 0; i < 12; ++i)
		slotSurfaces[i] = _kua00Gxl->loadSurface(Common::String::format("savlit%02d.pcx", i + 1).c_str());

	_vm->_screen->drawSurface(menuSurface, 72, 5);
	_vm->_screen->drawSurface(slotSurfaces[0], kColumnX[0], 26);
	bool isSlotUsed = displaySavegameSlot(1);
	// The mouse is kept in the menu (72, 6) - (248, 125)
	Common::Rect mouseLimits(72, 6, 249, 126);
	g_system->warpMouse(100, 28);
	CursorMan.showMouse(true);

	int slot = 0;
	int action = 0;	// 1 load, 2 save, 3 cancel
	while (!action && !_vm->shouldQuit()) {
		InputEvent event;
		if (!pollInput(event)) {
			g_system->updateScreen();
			g_system->delayMillis(10);
			continue;
		}
		if (!mouseLimits.contains(event.x, event.y)) {
			event.x = CLIP<int>(event.x, mouseLimits.left, mouseLimits.right - 1);
			event.y = CLIP<int>(event.y, mouseLimits.top, mouseLimits.bottom - 1);
			g_system->warpMouse(event.x, event.y);
		}
		if (!(event.flags & kInputLeftClick))
			continue;

		if (event.y < 21) {
			// The Save or Load button
			if (load) {
				if (isSlotUsed)
					action = 1;
			} else if (!isSlotUsed) {
				action = 2;
			} else {
				// The slot is used: overwrt.pcx asks for a confirmation
				CursorMan.showMouse(false);
				_vm->drawImageToScreen(_kua00Gxl, "overwrt.pcx", 73, 6);
				const Common::Rect confirmLimits(73, 6, 249, 20);
				CursorMan.showMouse(true);
				bool answered = false;
				while (!answered && !_vm->shouldQuit()) {
					if (!pollInput(event)) {
						g_system->updateScreen();
						g_system->delayMillis(10);
						continue;
					}
					if (!confirmLimits.contains(event.x, event.y)) {
						event.x = CLIP<int>(event.x, confirmLimits.left, confirmLimits.right - 1);
						event.y = CLIP<int>(event.y, confirmLimits.top, confirmLimits.bottom - 1);
						g_system->warpMouse(event.x, event.y);
					}
					if (!(event.flags & kInputLeftClick))
						continue;
					if (event.x < 105) {
						// Yes
						action = 2;
						answered = true;
					} else if (event.x > 216) {
						// No: the top of the menu is displayed again
						answered = true;
						CursorMan.showMouse(false);
						const Graphics::Surface part = menuSurface->getSubArea(Common::Rect(0, 0, 176, 15));
						_vm->_screen->drawSurface(&part, 72, 5);
						CursorMan.showMouse(true);
					}
				}
			}
		} else if (event.y > 110) {
			action = 3;
		} else {
			// Selection of a slot
			int newSlot;
			if (event.y < 36)
				newSlot = 0;
			else if (event.y < 51)
				newSlot = 1;
			else if (event.y < 66)
				newSlot = 2;
			else if (event.y < 81)
				newSlot = 3;
			else if (event.y < 96)
				newSlot = 4;
			else
				newSlot = 5;
			if (event.x > 160)
				newSlot += 6;

			CursorMan.showMouse(false);
			// The previous slot is displayed again from the menu, then the new one is highlighted
			const int previousX = kColumnX[slot / 6];
			const int previousY = (slot % 6) * 15 + 26;
			const Graphics::Surface part = menuSurface->getSubArea(Common::Rect(previousX - 72, previousY - 5, previousX - 72 + 77, previousY - 5 + 5));
			_vm->_screen->drawSurface(&part, previousX, previousY);
			_vm->_screen->drawSurface(slotSurfaces[newSlot], kColumnX[newSlot / 6], (newSlot % 6) * 15 + 26);
			CursorMan.showMouse(true);
			slot = newSlot;
			isSlotUsed = displaySavegameSlot(slot + 1);
		}
	}

	delete menuSurface;
	for (int i = 0; i < 12; ++i)
		delete slotSurfaces[i];
	if (_vm->shouldQuit())
		return;

	if (action == 1) {
		readSavegame(slot + 1);
	} else if (action == 2) {
		writeSavegame(slot + 1, nullptr);
	} else if (action == 3) {
		// r4_loadAnimation is empty
		if (_roomNumber == 7 && !(_gameFlags0 & 0x10))
			r7_loadDiggerAnimation();
		else if (_roomNumber == 2)
			r2_loadBartenderAnimation();
		redrawRoomOrCloseup();
		_verbNumber = -1;
		_textLine = 0;
	}
}

} // End of namespace DarkHalf
} // End of namespace WW
