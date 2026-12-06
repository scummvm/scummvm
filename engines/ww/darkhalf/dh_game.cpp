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

#include "ww/darkhalf/dh_game.h"
#include "ww/darkhalf/dh_intro.h"
#include "ww/graphics.h"
#include "ww/gxlarchive.h"
#include "ww/sound.h"
#include "ww/ww.h"

#include "common/system.h"
#include "graphics/cursorman.h"

namespace WW {
namespace DarkHalf {

// Color used to clear the text area of the interface (kInterfaceColor in the original)
static const byte kInterfaceColor = 101;
// Color of the text of the interface
static const byte kTextColor = 0;

// Directions used in the names of Thad's sprites (s<dir>thad.pcx, w<dir>thad<n>.pcx)
static const char kThadSpriteDirections[6] = {'f', 'l', 'x', 'b', 'd', 's'};

GameDarkHalf::~GameDarkHalf() {
	cleanupGame();
}

void GameDarkHalf::run() {
	if (_vm->getLoadSaveSlot() < 0) {
		DHIntro intro(_vm);
		intro.runIntro();
	}
	_vm->_introOngoing = false;

	// gameMain
	initGame();
	_vm->changeMusic("bg.xmi");
	// The game starts in the cemetery
	refreshBackground(6, 155, 115, 0, true);

	// gameLoop
	// TODO: pollInput, updateMouseMove, handleMouseClick
	while (!_vm->shouldQuit()) {
		_vm->updateEvents();
		g_system->updateScreen();
		g_system->delayMillis(10);
	}

	cleanupGame();
}

// initDHEngine
void GameDarkHalf::initGame() {
	// The original is a separate program, which starts by setting the video mode, and thus clears the screen.
	// Without this, the last image of the intro reappears when the game palette is set
	_vm->_screen->clear(0);

	_kua00Gxl = new GxlArchive("kua00");
	_vm->loadPalette(_kua00Gxl, "keybdn.pcx");

	loadVerbMenuSprites();

	_backgroundSurface = new WWSurface(320, 132);
	_workSurface = new WWSurface(320, 132);

	initSprites();
	initInventoryItems();

	for (int roomNum = 0; roomNum < kWalkRoomCount; ++roomNum) {
		for (int i = 0; i < kStaticRoomObjectsPerRoom; ++i)
			_staticRoomObjects[roomNum][i] = kStaticRoomObjects[roomNum][i];
	}

	_font = new GFTFont();
	_font->loadFromFile("bit5x7.gft");
	// The original sets the text color to 0 (6 when _vgaMode is not 8, which never happens in practice:
	// the text is black in the original), and the space width to 32

	initMouseCursor();
	CursorMan.showMouse(true);
}

void GameDarkHalf::cleanupGame() {
	unloadStaticRoomObjects();

	for (int i = 0; i < 6; ++i) {
		delete _standingSprites[i];
		_standingSprites[i] = nullptr;
		for (int j = 0; j < 4; ++j) {
			delete _walkingSprites[i][j];
			_walkingSprites[i][j] = nullptr;
		}
	}

	for (int i = 0; i < kVerbsCount; ++i) {
		delete _verbSprites[i];
		_verbSprites[i] = nullptr;
		delete _verbSpritesU[i];
		_verbSpritesU[i] = nullptr;
	}

	delete _font;
	_font = nullptr;
	delete _workSurface;
	_workSurface = nullptr;
	delete _backgroundSurface;
	_backgroundSurface = nullptr;
	delete _kua00Gxl;
	_kua00Gxl = nullptr;
}

void GameDarkHalf::initMouseCursor() {
	// Crosshair, built from the AND mask (kMouseCursorMask) and the image (kMouseCursorImage) of the original.
	// Only the 13 pixels set in the image are visible, the rest of the 16x16 cursor is transparent.
	static const uint16 kCursorImage[16] = {
		0x0000, 0x0000, 0x0000, 0x0100, 0x0100, 0x0100, 0x0000, 0x1C70,
		0x0000, 0x0100, 0x0100, 0x0100, 0x0000, 0x0000, 0x0000, 0x0000
	};
	const byte kTransparent = 0;
	const byte kCursorColor = 15; // CHECKME: color set by guess_setMouseCursorColors

	byte cursor[16 * 16];
	for (int y = 0; y < 16; ++y) {
		for (int x = 0; x < 16; ++x)
			cursor[y * 16 + x] = (kCursorImage[y] & (0x8000 >> x)) ? kCursorColor : kTransparent;
	}
	// CHECKME: the original passes 8, 8 to the cursor function, the center of the crosshair is at 7, 7
	CursorMan.replaceCursor(cursor, 16, 16, 7, 7, kTransparent);
}

void GameDarkHalf::loadVerbMenuSprites() {
	// The original loads the 13 first entries in a loop, then wmenu.pcx and umenu.pcx separately.
	// As the last entry of kVerbs is "menu", one loop is enough.
	for (int i = 0; i < kVerbsCount; ++i) {
		_verbSprites[i] = _kua00Gxl->loadSurface(Common::String::format("w%s.pcx", kVerbs[i].spriteName).c_str());
		_verbSpritesU[i] = _kua00Gxl->loadSurface(Common::String::format("u%s.pcx", kVerbs[i].spriteName).c_str());
	}
}

void GameDarkHalf::initSprites() {
	GxlArchive *kua02Gxl = new GxlArchive("kua02");

	for (int i = 0; i < 6; ++i) {
		_standingSprites[i] = kua02Gxl->loadSurface(Common::String::format("s%cthad.pcx", kThadSpriteDirections[i]).c_str());
		for (int j = 0; j < 4; ++j)
			_walkingSprites[i][j] = kua02Gxl->loadSurface(Common::String::format("w%cthad%d.pcx", kThadSpriteDirections[i], j + 1).c_str());
	}

	delete kua02Gxl;
}

// initObjectList
void GameDarkHalf::initInventoryItems() {
	for (int i = 0; i < kInventoryItemsCount; ++i) {
		_inventoryItems[i].name = kInventoryItems[i].name;
		_inventoryItems[i].iconName = Common::String::format("icon%02d.pcx", i);
		_inventoryItems[i].locationId = kInventoryItems[i].locationId;
	}
}

void GameDarkHalf::refreshBackground(int roomNumber, int thadX, int thadY, int thadDirection, bool fade) {
	// TODO: code specific to the current room (2, 7, 14), executed before the change of room

	if (fade) {
		_vm->paletteFadeOut(0, 256, 8);
		_vm->_screen->clear(0);
	}

	const int previousRoomNumber = _roomNumber;
	_roomNumber = roomNumber;
	_thadDirection = thadDirection;
	_thadX = thadX;
	_thadY = thadY;

	GxlArchive *roomGxl = new GxlArchive(Common::String::format("kra%02d", _roomNumber));
	_vm->drawImageToSurface(roomGxl, "backg.pcx", _backgroundSurface, 0, 0);

	// TODO: call the rN_refreshRoomBackground_proc function of the room

	_workSurface->drawSurface(_backgroundSurface, 0, 0);
	_staticRoomObjectsCount = loadStaticRoomObjects(roomGxl);
	delete roomGxl;

	// TODO: displayCharacterSpriteAction draws Thad in the work surface and displays it. For now, only the room is displayed
	_vm->_screen->drawSurface(_workSurface, 0, 0);

	if (fade || (_roomNumber == 22 && previousRoomNumber == 23) || (_roomNumber == 25 && previousRoomNumber == 4) || (_roomNumber == 28 && previousRoomNumber == 26)) {
		_vm->paletteFadeIn(0, 256, 8);
		if (fade)
			displayKeybdn();
	}

	// TODO: room events (second switch of refreshBackground)
}

int GameDarkHalf::loadStaticRoomObjects(GxlArchive *roomGxl) {
	// TODO: the original changes some objects first, depending on the game state:
	// - room 14: the car is hidden (width set to 0) when bit 0x4000 of word_4180C is set
	// - room 3: the chair becomes "gchairpc" (25x35 at 149, 92) when bit 0x400 of word_41808 is set
	// - room 1: the bed is "lizbed" when bit 0x4000 of word_41802 is set, "bed" otherwise

	unloadStaticRoomObjects();

	if (_roomNumber >= kWalkRoomCount)
		return 0;

	// As in the original, the sprites keep the index of their object, while the returned value is the number
	// of objects loaded. A skipped object (width 0) followed by a loaded one would leave a gap.
	int count = 0;
	for (int i = 0; i < kStaticRoomObjectsPerRoom; ++i) {
		const StaticRoomObject &staticObject = _staticRoomObjects[_roomNumber][i];
		if (staticObject.width == 0)
			continue;
		_staticRoomObjectSprites[i] = roomGxl->loadSurface(Common::String::format("%s.pcx", staticObject.name).c_str());
		++count;
	}

	return count;
}

void GameDarkHalf::unloadStaticRoomObjects() {
	for (int i = 0; i < kStaticRoomObjectsPerRoom; ++i) {
		delete _staticRoomObjectSprites[i];
		_staticRoomObjectSprites[i] = nullptr;
	}
}

void GameDarkHalf::displayKeybdn() {
	_verbNumber = -1;
	// TODO: word_41816 = 0
	_vm->drawImageToScreen(_kua00Gxl, "keybdn.pcx", 0, 132);
	animateTextAreaWipe();
}

// Clears the text area of the interface line by line, from the bottom up
void GameDarkHalf::animateTextAreaWipe() {
	for (int y = 149; y >= 133; --y) {
		_vm->_screen->fillRect(46, y, 270, y + 1, kInterfaceColor);
		_vm->waitMillis(30);
	}
}

} // End of namespace DarkHalf
} // End of namespace WW
