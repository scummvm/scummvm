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

// Color used to clear the text area of the interface
static const byte kInterfaceColor = 101;
// Color of the text of the interface
static const byte kTextColor = 0;

// Sprites of Thad's actions (displayCharacterSpriteAction), in kua02.gxl. Action 0 uses the standing sprites
static const char *const kThadActionSpriteNames[12] = {
	nullptr, "lreach.pcx", "lkneel.pcx", "rkneel.pcx", "breach.pcx", "rreach.pcx",
	"breach_l.pcx", "rreach2.pcx", "lreach2.pcx", "rreach3.pcx", "lreach3.pcx", "bkneel.pcx"
};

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
	// Avoids the last image of the intro to reappear when the game palette is set.
	// The original game didn't have the issue as the intro was a separate binary.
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
	const byte kCursorColor = 15; // CHECKME: color set by setMouseCursorColors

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

	displayCharacterSpriteAction(_thadDirection, 0);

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

// Scale of Thad (in %), depending on his vertical position in the room
int GameDarkHalf::getThadScaleFromY(int y) const {
	// The tests are done room by room. When none matches, the original falls through to the next rooms, and ends with 100
	switch (_roomNumber) {
	case 0:
		return (y < 90) ? 80 : 100;
	case 1:
		return 100 - (115 - y) / 2;
	case 3:
		if (y < 110)
			return 83;
		if (y < 120)
			return 91;
		break;
	case 6:
	case 7:
		if (y < 70)
			return 68;
		if (y < 90)
			return 82;
		break;
	case 8:
		if (y < 80)
			return 50;
		if (y < 90)
			return 60;
		if (y < 100)
			return 73;
		if (y < 110)
			return 87;
		break;
	case 9:
		if (y < 50)
			return 30;
		if (y < 110)
			return y - 10;
		break;
	case 10:
	case 11:
	case 17:
	case 18:
		if (y < 66)
			return 10;
		if (y < 86)
			return 20;
		if (y < 96)
			return 35;
		return 45;
	case 12:
	case 19:
		if (y < 80)
			return 40;
		if (y < 90)
			return 52;
		if (y < 100)
			return 64;
		if (y < 110)
			return 76;
		if (y < 120)
			return 88;
		break;
	case 14:
		if (y < 70)
			return 65;
		if (y < 80)
			return 78;
		if (y < 100)
			return 90;
		break;
	case 15:
		return y - 25;
	case 22:
		return y - 15;
	case 23:
		return (int)(y * 0.8);
	case 24:
		if (y < 90)
			return 76;
		if (y < 100)
			return 88;
		break;
	case 25:
		return y - 5;
	case 27:
		if (y < 90)
			return 60;
		if (y < 100)
			return 75;
		if (y < 110)
			return 90;
		break;
	case 28:
		return 68;
	default:
		break;
	}
	return 100;
}

// Test of kStaticObjectGrid at a position: when set, the static room objects are drawn over Thad
bool GameDarkHalf::isStaticObjectGridSet(int x, int y) const {
	// The original computes the address in one go, without any check (see kStaticObjectGrid).
	// An out-of-range row or word reads the next row or room: this is reproduced, as long as it stays in the table
	const int index = _roomNumber * 20 + (y / 10 - 3) * 2 + x / 160;
	if (index < 0 || index >= kWalkRoomCount * 20)
		return false;
	const uint16 mask = 0x8000 >> ((x / 10) % 16);
	return (kStaticObjectGrid[0][0][index] & mask) != 0;
}

// Draws Thad, standing (action 0, using direction) or doing an action (1 to 11), over the room background, and displays the room
void GameDarkHalf::displayCharacterSpriteAction(int direction, int action) {
	WWSurface *roomSurface = new WWSurface(320, 132);
	roomSurface->drawSurface(_backgroundSurface, 0, 0);

	// The sprites are 50x60 at 100%
	const int scale = getThadScaleFromY(_thadY);
	const int spriteWidth = scale * 50 / 100;
	const int spriteHeight = scale * 60 / 100;

	if (spriteWidth > 0 && spriteHeight > 0) {
		WWSurface *thadSprite = new WWSurface(spriteWidth, spriteHeight);
		thadSprite->clear(0);

		if (action == 0) {
			thadSprite->scaleSurface(_standingSprites[direction]);
		} else if (action >= 1 && action <= 11) {
			GxlArchive *kua02Gxl = new GxlArchive("kua02");
			WWSurface *actionSprite = kua02Gxl->loadSurface(kThadActionSpriteNames[action]);
			thadSprite->scaleSurface(actionSprite);
			delete actionSprite;
			delete kua02Gxl;
		} else {
			// The original leaves the sprite uninitialized
			warning("displayCharacterSpriteAction() unexpected action %d", action);
		}

		// The position is at 50% of the height of a full-size sprite: the feet are 10% lower
		roomSurface->drawSurfaceTransparent(thadSprite, _thadX - scale * 25 / 100, _thadY - scale * 50 / 100);
		delete thadSprite;
	}

	if (isStaticObjectGridSet(_thadX, _thadY)) {
		// As in the original, only the first _staticRoomObjectsCount objects are drawn (see loadStaticRoomObjects)
		for (int i = 0; i < _staticRoomObjectsCount; ++i) {
			if (_staticRoomObjectSprites[i]) {
				const StaticRoomObject &staticObject = _staticRoomObjects[_roomNumber][i];
				roomSurface->drawSurfaceTransparent(_staticRoomObjectSprites[i], staticObject.x, staticObject.y);
			}
		}
	}

	_vm->_screen->drawSurface(roomSurface, 0, 0);
	delete roomSurface;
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
