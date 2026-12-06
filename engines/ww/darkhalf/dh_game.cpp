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

#include "common/events.h"
#include "common/file.h"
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

enum {
	kInputLeftClick = 2,
	kInputRightClick = 4
};

// Text area of the interface: (46,133)-(269,158), 3 lines of 8 pixels
static const int kTextAreaX = 46;
static const int kTextAreaY = 133;
static const int kTextAreaWidth = 224;
static const int kTextAreaHeight = 26;

// Verb numbers of the buttons and function keys, besides the 12 verbs
enum {
	kVerbUse = 4,
	kVerbTravelTo = 10,
	kVerbGiveTo = 11,
	kVerbInv = 12,
	kVerbMenu = 13,
	kVerbToggleMusic = 20,
	kVerbToggleSound = 21
};

// Preposition displayed after an inventory item used with "use"
static const struct {
	int16 objectId;
	const char *preposition;
} kUsePrepositions[] = {
	{-16, "in"}, {-20, "in"}, {-40, "on"}, {-33, "on"}, {-8, "on"}, {-32, "with"}, {-3, "in"}, {-13, "in"},
	{-14, "in"}, {-25, "in"}, {-26, "in"}, {-4, "on"}, {-35, "on"}, {-37, "in"}, {-17, "on"}, {-2, "on"},
	{-9, "in"}, {-38, "on"}, {-39, "in"}, {-31, "on"}, {-30, "on"}, {-27, "on"}
};

// Delay between two frames of Thad's walk. The original has none: the speed depended on the computer
static const uint32 kWalkStepDelay = 60;	// CHECKME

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

	while (!_vm->shouldQuit()) {
		// gameLoop
		InputEvent event;
		if (pollInput(event)) {
			updateMouseMove(event);
			handleMouseClick(event);
		}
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

	for (int i = 0; i < kRoomObjectsCount; ++i)
		_roomObjectRooms[i] = kRoomObjects[i].roomNumber;

	// As in the original (static data), the walk points start at 0
	memset(_walkPoints, 0, sizeof(_walkPoints));
	memset(_walkVisitedCells, 0, sizeof(_walkVisitedCells));

	_textAreaSurface = new WWSurface(kTextAreaWidth, kTextAreaHeight);

	_font = new GFTFont();
	_font->loadFromFile("bit5x7.gft");
	// The original sets the text color to 0 (6 when _vgaMode is not 8, which never happens in practice:
	// the text is black in the original), and the space width to 32

	initMouseCursor();
	CursorMan.showMouse(true);
}

void GameDarkHalf::cleanupGame() {
	unloadStaticRoomObjects();

	delete _textAreaSurface;
	_textAreaSurface = nullptr;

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
	_isInventoryOpen = false;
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

// Test of a walk grid (kWalkGrid or kStaticObjectGrid) at a position of the current room.
// The original computes the address in one go, without any check. An out-of-range row or word reads the next row or room:
// this is reproduced, as long as it stays in the table
bool GameDarkHalf::testGrid(const uint16 grid[][10][2], int x, int y) const {
	const int index = _roomNumber * 20 + (y / 10 - 3) * 2 + x / 160;
	if (index < 0 || index >= kWalkRoomCount * 20)
		return false;
	const uint16 mask = 0x8000 >> ((x / 10) % 16);
	return (grid[0][0][index] & mask) != 0;
}

// When set, the static room objects are drawn over Thad
bool GameDarkHalf::isStaticObjectGridSet(int x, int y) const {
	return testGrid(kStaticObjectGrid, x, y);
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

	if (isStaticObjectGridSet(_thadX, _thadY))
		drawStaticRoomObjects(roomSurface);

	_vm->_screen->drawSurface(roomSurface, 0, 0);
	delete roomSurface;
}

// Draws a sprite of Thad (50x60 at 100%), scaled for the position, over the room
void GameDarkHalf::drawThadSprite(WWSurface *roomSurface, const Graphics::Surface *sprite, int x, int y) {
	const int scale = getThadScaleFromY(y);
	const int spriteWidth = scale * 50 / 100;
	const int spriteHeight = scale * 60 / 100;
	if (spriteWidth <= 0 || spriteHeight <= 0 || !sprite)
		return;

	WWSurface *scaledSprite = new WWSurface(spriteWidth, spriteHeight);
	scaledSprite->scaleSurface(sprite);
	roomSurface->drawSurfaceTransparent(scaledSprite, x - scale * 25 / 100, y - scale * 50 / 100);
	delete scaledSprite;
}

void GameDarkHalf::drawStaticRoomObjects(WWSurface *roomSurface) {
	// As in the original, only the first _staticRoomObjectsCount objects are drawn (see loadStaticRoomObjects)
	for (int i = 0; i < _staticRoomObjectsCount; ++i) {
		if (_staticRoomObjectSprites[i]) {
			const StaticRoomObject &staticObject = _staticRoomObjects[_roomNumber][i];
			roomSurface->drawSurfaceTransparent(_staticRoomObjectSprites[i], staticObject.x, staticObject.y);
		}
	}
}

bool GameDarkHalf::walkIsPixelWalkable(int x, int y) const {
	if (x < 0 || x > 320 || y < 30 || y > 130)
		return false;
	return testGrid(kWalkGrid, x, y);
}

// moves the destination to the center of its 10x10 cell, then to the nearest walkable cell
bool GameDarkHalf::walkAdjustDestPoint(int x, int y) {
	_walkDestX = x / 10 * 10 + 5;
	_walkDestY = y / 10 * 10 + 5;
	if (walkIsPixelWalkable(_walkDestX, _walkDestY))
		return true;

	for (int distance = 10; distance < 300; distance += 10) {
		for (int delta = 0; delta <= distance; delta += 10) {
			if (walkIsPixelWalkable(_walkDestX + delta, _walkDestY + distance)) {
				_walkDestX += delta;
				_walkDestY += distance;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - delta, _walkDestY + distance)) {
				_walkDestX -= delta;
				_walkDestY += distance;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX + delta, _walkDestY - distance)) {
				_walkDestX += delta;
				_walkDestY -= distance;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - delta, _walkDestY - distance)) {
				_walkDestX -= delta;
				_walkDestY -= distance;
				return true;
			}
		}
		for (int delta = 0; delta <= distance; delta += 10) {
			if (walkIsPixelWalkable(_walkDestX + distance, _walkDestY + delta)) {
				_walkDestX += distance;
				_walkDestY += delta;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX + distance, _walkDestY - delta)) {
				_walkDestX += distance;
				_walkDestY -= delta;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - distance, _walkDestY + delta)) {
				_walkDestX -= distance;
				_walkDestY += delta;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - distance, _walkDestY - delta)) {
				_walkDestX -= distance;
				_walkDestY -= delta;
				return true;
			}
		}
	}

	return false;
}

// general direction (index of kWalkStepsByDirection) of a move from a point to the destination,
// from the delta between the point and the destination (point - destination)
int GameDarkHalf::walkGetDirection(int deltaX, int deltaY) const {
	if (deltaY < 0) {
		if (deltaX < 0) {
			if (deltaX * 2 > deltaY)
				return 0;
			return (deltaY * 2 > deltaX) ? 5 : 7;
		}
		if (deltaX * -2 > deltaY)
			return 0;
		return (deltaY * -2 < deltaX) ? 1 : 6;
	}
	if (deltaX < 0) {
		if (deltaX * -2 < deltaY)
			return 3;
		return (deltaY * -2 > deltaX) ? 5 : 4;
	}
	if (deltaX * 2 < deltaY)
		return 3;
	return (deltaY * 2 < deltaX) ? 1 : 2;
}

// The original uses the index (y / 10) * 32 + x / 10 - 97, i.e. (y / 10 - 3) * 32 + x / 10 - 1:
// the cells are shifted by one, and the cell at (0, 30) is the byte before the array (the high byte of _walkDestY).
// Here, the array has one more byte at the beginning instead.
byte *GameDarkHalf::walkGetVisitedCell(int x, int y) {
	const int index = (y / 10 - 3) * 32 + x / 10 - 1 + 1;
	if (index < 0 || index >= (int)sizeof(_walkVisitedCells))
		return nullptr;
	return &_walkVisitedCells[index];
}

// moves the position by one step, if the new cell isn't already in the path (points 0 to pointsCount - 1),
// isn't marked as a dead end, and is walkable. Note: the walk grid is tested without the bounds of walkIsPixelWalkable
bool GameDarkHalf::walkStep(int &x, int &y, int step, int pointsCount) {
	int newX = x, newY = y;
	switch (step) {
	case 0:
		newY += 10;
		break;
	case 1:
		newX -= 10;
		break;
	case 2:
		newX -= 10;
		newY -= 10;
		break;
	case 3:
		newY -= 10;
		break;
	case 4:
		newX += 10;
		newY -= 10;
		break;
	case 5:
		newX += 10;
		break;
	case 6:
		newX -= 10;
		newY += 10;
		break;
	case 7:
		newX += 10;
		newY += 10;
		break;
	default:
		break;
	}

	for (int i = 0; i < pointsCount; ++i) {
		if (_walkPoints[i].x == newX && _walkPoints[i].y == newY)
			return false;
	}

	const byte *visitedCell = walkGetVisitedCell(newX, newY);
	if (visitedCell && *visitedCell)
		return false;

	if (!testGrid(kWalkGrid, newX, newY))
		return false;

	x = newX;
	y = newY;
	return true;
}

void GameDarkHalf::walkSetPoint(int x, int y, int step, int pointIndex) {
	WalkPoint &walkPoint = _walkPoints[pointIndex];
	// The diagonal steps down (6 and 7) use the sprites facing the player
	walkPoint.direction = (step > 5) ? 0 : step;
	walkPoint.x = x;
	walkPoint.y = y;
	walkPoint.isBehindStaticObjects = isStaticObjectGridSet(x, y);
}

// depth-first search of a path from (x, y) to (_walkDestX, _walkDestY), one 10-pixel step at a time.
// Returns the index of the last point of the path, or 0 when no path is found (as when the first step is the last one)
int GameDarkHalf::walkCalcPath(int x, int y, int previousStep, int depth) {
	if (depth > 35)
		return 0;

	const int direction = walkGetDirection(x - _walkDestX, y - _walkDestY);
	for (int i = 0; i < 5; ++i) {
		const int step = kWalkStepsByDirection[direction][i];
		// Never go back
		if (step == kOppositeWalkSteps[previousStep])
			continue;
		if (!walkStep(x, y, step, depth))
			continue;

		walkSetPoint(x, y, step, depth);
		if (x == _walkDestX && y == _walkDestY)
			return depth;

		const int lastPoint = walkCalcPath(x, y, step, depth + 1);
		if (lastPoint != 0)
			return lastPoint;

		// Dead end: go back to the previous cell. With pointsCount -1, the path isn't checked
		walkStep(x, y, kOppositeWalkSteps[step], -1);
	}

	byte *visitedCell = walkGetVisitedCell(x, y);
	if (visitedCell)
		*visitedCell = 1;
	return 0;
}

// guess_walkTo
bool GameDarkHalf::walkTo(int destX, int destY) {
	// TODO: return false when bit 0x4000 of word_41808 is set

	// In the bedroom, coming from the top left part, Thad first goes around the bed
	if (_roomNumber == 1 && _thadY < 90 && _thadX < 180 && destX > 150)
		walkTo(95, 95);

	memset(_walkVisitedCells, 0, sizeof(_walkVisitedCells));

	// TODO: sub_17AAA changes the destination in rooms 23 and 20, depending on the game state

	if (!walkAdjustDestPoint(destX, destY))
		return false;
	if (_walkDestX == _thadX && _walkDestY == _thadY)
		return false;

	// TODO: room 23: bit 0x80 of word_41800 is cleared
	_isInventoryOpen = false;
	// TODO: depending on the game state, sub_19C61, sub_22011 or sub_21C80 are called, and bit 0x100 of word_41802 is cleared
	// TODO: room 4: when bit 0x80 of word_41804 is set, _walkDestX is limited to 255

	const int lastPoint = walkCalcPath(_thadX, _thadY, 8, 0);
	_thadX = _walkPoints[lastPoint].x;
	_thadY = _walkPoints[lastPoint].y;
	// TODO: word_41824 = 1 during the walk

	for (int i = 0; i <= lastPoint; ++i) {
		const WalkPoint &walkPoint = _walkPoints[i];
		WWSurface *roomSurface = new WWSurface(320, 132);
		roomSurface->drawSurface(_backgroundSurface, 0, 0);
		drawThadSprite(roomSurface, _walkingSprites[walkPoint.direction][i % 4], walkPoint.x, walkPoint.y);
		if (walkPoint.isBehindStaticObjects)
			drawStaticRoomObjects(roomSurface);
		_vm->_screen->drawSurface(roomSurface, 0, 0);
		delete roomSurface;
		_vm->waitMillis(kWalkStepDelay);
	}

	_thadDirection = _walkPoints[lastPoint].direction;
	if (_hotspotTextId == -1) {
		// TODO: sub_187EF, which also handles the exits of the rooms
		displayCharacterSpriteAction(_thadDirection, 0);
	} else {
		displayCharacterSpriteAction(_thadDirection, 0);
	}

	// TODO: word_41824 = 0, events of room 20 (sub_23959...) and word_45C7E (sub_196F9)
	return true;
}

void GameDarkHalf::displayKeybdn() {
	_verbNumber = -1;
	_textLine = 0;

	WWSurface *keybdn = _kua00Gxl->loadSurface("keybdn.pcx");
	_vm->_screen->drawSurface(keybdn, 0, 132);
	// Keep a copy of the text area, which is then only changed by the text functions
	_textAreaSurface->copyRectToSurface(*keybdn, 0, 0, Common::Rect(kTextAreaX, kTextAreaY - 132, kTextAreaX + kTextAreaWidth, kTextAreaY - 132 + kTextAreaHeight));
	delete keybdn;

	animateTextAreaWipe();
}

// Clears the text area of the interface line by line, from the bottom up
void GameDarkHalf::animateTextAreaWipe() {
	for (int y = 149; y >= 133; --y) {
		_textAreaSurface->fillRect(0, y - kTextAreaY, kTextAreaWidth, y - kTextAreaY + 1, kInterfaceColor);
		refreshTextArea();
		_vm->waitMillis(30);
	}
}

// builds an event from the mouse and the keyboard
bool GameDarkHalf::pollInput(InputEvent &event) {
	Common::Event scummEvent;
	if (!g_system->getEventManager()->pollEvent(scummEvent))
		return false;

	const Common::Point mousePos = g_system->getEventManager()->getMousePos();
	event = InputEvent();
	event.x = mousePos.x;
	event.y = mousePos.y;

	switch (scummEvent.type) {
	case Common::EVENT_MOUSEMOVE:
		event.x = scummEvent.mouse.x;
		event.y = scummEvent.mouse.y;
		break;
	case Common::EVENT_LBUTTONDOWN:
		event.x = scummEvent.mouse.x;
		event.y = scummEvent.mouse.y;
		event.flags |= kInputLeftClick;
		break;
	case Common::EVENT_RBUTTONDOWN:
		event.x = scummEvent.mouse.x;
		event.y = scummEvent.mouse.y;
		event.flags |= kInputRightClick;
		break;
	case Common::EVENT_KEYDOWN:
		handleKey(scummEvent.kbd, event);
		break;
	default:
		break;
	}

	return true;
}

void GameDarkHalf::handleKey(const Common::KeyState &keyState, InputEvent &event) {
	int deltaX = 0, deltaY = 0;

	switch (keyState.keycode) {
	// The arrows and the digits of the numeric keypad move the mouse by 7 pixels
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_KP4:
		deltaX = -7;
		break;
	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_KP6:
		deltaX = 7;
		break;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_KP8:
		deltaY = -7;
		break;
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_KP2:
		deltaY = 7;
		break;
	case Common::KEYCODE_KP1:
		deltaX = -7;
		deltaY = 7;
		break;
	case Common::KEYCODE_KP3:
		deltaX = 7;
		deltaY = 7;
		break;
	case Common::KEYCODE_KP7:
		deltaX = -7;
		deltaY = -7;
		break;
	case Common::KEYCODE_KP9:
		deltaX = 7;
		deltaY = -7;
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		// TODO: in a dialog (word_4182E), Enter selects the current choice
		event.flags |= kInputLeftClick;
		return;
	default:
		if (keyState.keycode >= Common::KEYCODE_F1 && keyState.keycode <= Common::KEYCODE_F10) {
			// Scan codes 3Bh to 44h, plus 100
			event.key = 159 + (keyState.keycode - Common::KEYCODE_F1);
		} else {
			event.key = keyState.ascii;
		}
		return;
	}

	event.x = CLIP(event.x + deltaX, 0, 319);
	event.y = CLIP(event.y + deltaY, 0, 199);
	g_system->warpMouse(event.x, event.y);
}

// Highlights the verb under the mouse, and shows the name of the object under the mouse
void GameDarkHalf::updateMouseMove(const InputEvent &event) {
	const int x = event.x;
	const int y = event.y;
	int rowY = 0;

	_previousHoverVerb = _hoverVerb;

	if (y < 159 && y > 133 && x < 35 && x > 18) {
		_hoverVerb = kVerbMenu;
	} else if (y < 178 || y > 199) {
		_hoverVerb = -1;
	} else if (y < 189) {
		// First row of verbs. Left of the first verb, the previous value is kept
		rowY = 179;
		if (x >= kVerbs[0].x1) {
			if (x < kVerbs[1].x1)
				_hoverVerb = 0;
			else if (x < kVerbs[2].x1)
				_hoverVerb = 1;
			else if (x < kVerbs[4].x1)
				_hoverVerb = 2;
			else if (x < kVerbs[9].x1)
				_hoverVerb = 4;
			else if (x < kVerbs[10].x1)
				_hoverVerb = 9;
			else if (x < kVerbs[10].x1 + 72)
				_hoverVerb = 10;
			else
				_hoverVerb = -1;
		}
	} else {
		// Second row of verbs
		rowY = 190;
		if (x >= kVerbs[6].x1) {
			if (x < kVerbs[5].x1)
				_hoverVerb = 6;
			else if (x < kVerbs[3].x1)
				_hoverVerb = 5;
			else if (x < kVerbs[7].x1)
				_hoverVerb = 3;
			else if (x < kVerbs[8].x1)
				_hoverVerb = 7;
			else if (x < kVerbs[11].x1)
				_hoverVerb = 8;
			else if (x < kVerbs[12].x1)
				_hoverVerb = 11;
			else if (x < kVerbs[12].x1 + 39)
				_hoverVerb = 12;
			else
				_hoverVerb = -1;
		}
	}

	if (_hoverVerb != _previousHoverVerb) {
		if (_previousHoverVerb != -1)
			displayVerbSprite(_previousHoverVerb, _hoverVerbRowY, false);
		if (_hoverVerb != -1)
			displayVerbSprite(_hoverVerb, rowY, true);
		// As in the original, rowY isn't set for the menu button
		_hoverVerbRowY = rowY;
	}

	if (_hoverVerb != -1 || _verbNumber == -1 || _textLine != 0)
		return;

	const int previousHotspotTextId = _hotspotTextId;
	findHotspotAtMouse(x, y);
	if (previousHotspotTextId == _hotspotTextId)
		return;

	if (_isSecondObjectMode) {
		clearTextArea(_secondObjectTextX, _textLine, 257);
		if (!_hotspotName.empty())
			drawTextAreaText(_hotspotName.c_str(), _secondObjectTextX, _textLine);
	} else {
		const int verbTextWidth = _font->getTextWidth(kVerbs[_verbNumber].name);
		clearTextArea(verbTextWidth + 50, _textLine, 257);
		if (!_hotspotName.empty())
			drawTextAreaText(_hotspotName.c_str(), verbTextWidth + 54, _textLine);
	}
}

// Displays the sprite of a verb, or of the menu button: highlighted (w<verb>.pcx) or not (u<verb>.pcx)
void GameDarkHalf::displayVerbSprite(int verbNum, int y, bool highlighted) {
	// After F2 or F3, the previous verb is 20 or 21: the original then displays garbage
	if (verbNum < 0 || verbNum >= kVerbsCount)
		return;

	WWSurface *sprite = highlighted ? _verbSprites[verbNum] : _verbSpritesU[verbNum];
	if (verbNum == kVerbMenu)
		_vm->_screen->drawSurface(sprite, 23, 136);
	else
		_vm->_screen->drawSurface(sprite, kVerbs[verbNum].x1, y);
}

void GameDarkHalf::handleMouseClick(const InputEvent &event) {
	const bool isLeftClick = (event.flags & kInputLeftClick) != 0;
	const bool isRightClick = (event.flags & kInputRightClick) != 0;
	const int x = event.x;
	const int y = event.y;

	if (isRightClick) {
		// "Look at" the object under the mouse
		_hoverVerbRowY = 179;
		_hoverVerb = -1;
		findHotspotAtMouse(x, y);
		if (_hotspotTextId == -1)
			return;
		_hoverVerb = 0;
		_verbNumber = _hoverVerb;
		_previousHoverVerb = _hoverVerb;
		clearTextArea(46, _textLine, 269);
		drawTextAreaText(kVerbs[_hoverVerb].name, 48, _textLine);
		drawTextAreaText(_hotspotName.c_str(), _font->getTextWidth(kVerbs[_verbNumber].name) + 54, _textLine);
		if (_textLine == 2)
			scrollTextArea();
		handleVerb();
		return;
	}

	// Function keys F1 to F9 (F10 is in the switch of the original, but filtered out by this test)
	const bool isShortcutKey = event.key > 158 && event.key < 168;
	if (!isLeftClick && !isShortcutKey)
		return;

	if (isShortcutKey) {
		_previousHoverVerb = _hoverVerb;
		switch (event.key) {
		case 159:	// F1
			_hoverVerb = kVerbMenu;
			break;
		case 160:	// F2
			_hoverVerb = kVerbToggleMusic;
			break;
		case 161:	// F3
			_hoverVerb = kVerbToggleSound;
			break;
		case 162:	// F4
			_hoverVerb = 1;
			_hoverVerbRowY = 179;
			break;
		case 163:	// F5
			_hoverVerb = 0;
			_hoverVerbRowY = 179;
			break;
		case 164:	// F6
			_hoverVerb = 2;
			_hoverVerbRowY = 179;
			break;
		case 165:	// F7
			_hoverVerb = 3;
			_hoverVerbRowY = 190;
			break;
		case 166:	// F8
			_hoverVerb = 6;
			_hoverVerbRowY = 190;
			break;
		case 167:	// F9
			_hoverVerb = 9;
			_hoverVerbRowY = 179;
			break;
		default:
			break;
		}
	}

	if (_hoverVerb != -1 && (_verbNumber != _hoverVerb || _textLine == 2)) {
		// A verb or a button
		_isSecondObjectMode = false;
		if (_hoverVerb != kVerbInv)
			_verbNumber = _hoverVerb;

		if ((_hoverVerb == kVerbGiveTo || _hoverVerb == kVerbUse) && !_isInventoryOpen) {
			// TODO: open the inventory
		}

		if (_hoverVerb == kVerbTravelTo) {
			// TODO: if bit 0x800 of word_41806 isn't set, travel. Otherwise:
			// clearWholeTextArea(); displayText(1127);
			warning("Travel to: not implemented yet");
		} else if (_hoverVerb == kVerbMenu) {
			// TODO: game menu
			warning("Game menu: not implemented yet");
		} else if (_hoverVerb == kVerbToggleMusic) {
			toggleMusic();
		} else if (_hoverVerb == kVerbToggleSound) {
			toggleSound();
		} else if (_hoverVerb == kVerbInv) {
			// TODO: inventory
			warning("Inventory: not implemented yet");
		} else {
			clearTextArea(46, _textLine, 269);
			drawTextAreaText(kVerbs[_hoverVerb].name, 48, _textLine);
			if (_textLine == 2)
				scrollTextArea();
		}
		return;
	}

	if (_hotspotTextId != -1) {
		if (_verbNumber >= 0 && !selectFirstObject(_font->getTextWidth(kVerbs[_verbNumber].name)))
			handleVerb();
		return;
	}

	if (y >= 132)
		return;

	if (_roomNumber != 30 && _roomNumber != 31 && _roomNumber != 32) {
		walkTo(x, y);
		return;
	}

	// TODO: close-up screens (rooms 30 to 32): the arrow at (283,99)-(315,128) goes back to rooms 27, 18 and 7
}

// Sets _hotspotTextId and _hotspotName from the object under the mouse
void GameDarkHalf::findHotspotAtMouse(int x, int y) {
	if (_isInventoryOpen) {
		// TODO: inventory icons (12 per row, 26x20 pixels), when y < word_504D2 and x < 312
	}

	// The original reads kVerbObjectFlags[_verbNumber] without any check. With no verb selected (-1), it reads the
	// last word of kRoomObjects (the flags of the last object, 0x0180: look at and walk to), which allows
	// a right click before any verb is selected. Beyond the table, it reads 0.
	uint16 verbFlags = 0;
	if (_verbNumber == -1)
		verbFlags = kRoomObjects[kRoomObjectsCount - 1].verbFlags;
	else if (_verbNumber >= 0 && _verbNumber < ARRAYSIZE(kVerbObjectFlags))
		verbFlags = kVerbObjectFlags[_verbNumber];

	for (int i = 0; i < kRoomObjectsCount; ++i) {
		const RoomObject &roomObject = kRoomObjects[i];
		if (_roomObjectRooms[i] != _roomNumber || x < roomObject.x1 || x > roomObject.x2 || y < roomObject.y1 || y > roomObject.y2)
			continue;

		// When the object doesn't accept the verb, the name is cleared but _hotspotTextId isn't changed (as in the original)
		if (_isSecondObjectMode && !(roomObject.verbFlags & 0x1000)) {
			_hotspotName.clear();
			return;
		}
		if (!_isSecondObjectMode && !(roomObject.verbFlags & verbFlags)) {
			_hotspotName.clear();
			return;
		}

		_hotspotTextId = i;
		_hotspotDirection = roomObject.direction;
		_hotspotWalkX = roomObject.walkX;
		_hotspotWalkY = roomObject.walkY;
		_hotspotName = roomObject.name;
		return;
	}

	_hotspotTextId = -1;
	_hotspotName.clear();
}

// With "use" or "give", an inventory item becomes the first object, followed by a preposition.
// Returns true when the click selected the first object
bool GameDarkHalf::selectFirstObject(int verbTextWidth) {
	if (_isSecondObjectMode)
		return false;

	const char *preposition = nullptr;
	if (_verbNumber == kVerbUse) {
		if (_hotspotTextId == -41) {
			preposition = (_roomNumber == 12 || _roomNumber == 19) ? "in" : "on";
		} else {
			for (const auto &entry : kUsePrepositions) {
				if (entry.objectId == _hotspotTextId) {
					preposition = entry.preposition;
					break;
				}
			}
		}
	} else if (_verbNumber == kVerbGiveTo && _hotspotTextId < 0) {
		preposition = "to";
	}

	if (!preposition)
		return false;

	displayPreposition(preposition, verbTextWidth);
	_firstObjectId = _hotspotTextId;
	_isSecondObjectMode = true;
	return true;
}

void GameDarkHalf::displayPreposition(const char *preposition, int verbTextWidth) {
	_secondObjectTextX = verbTextWidth + _font->getTextWidth(_hotspotName.c_str()) + 60;
	drawTextAreaText(preposition, _secondObjectTextX, _textLine);
	_secondObjectTextX += _font->getTextWidth(preposition) + 7;
}

void GameDarkHalf::handleVerb() {
	// TODO: guess_handleVerb. The original first handles some cases (mostly inventory items), walks to the object,
	// handles other special cases, then calls the handler of the room (rN_handleVerb).
	// For now, only the walk and the default answer of "look at" of the room handlers are done: the description in hotspot.txt
	if (_hotspotTextId >= 0 && _roomNumber != 30 && _roomNumber != 31 && _roomNumber != 32) {
		if (walkTo(_hotspotWalkX, _hotspotWalkY))
			displayCharacterSpriteAction(_hotspotDirection, 0);
	}

	if (_verbNumber == 0 && _hotspotTextId >= 0)
		displayText(_hotspotTextId);

	_isSecondObjectMode = false;
	_hotspotTextId = -1;
}

void GameDarkHalf::toggleMusic() {
	if (_vm->_isMusicEnabled) {
		_vm->stopMusic();
		_vm->_isMusicEnabled = false;
	} else {
		_vm->_isMusicEnabled = true;
		_vm->changeMusic("bg.xmi");
	}
	_verbNumber = -1;
}

void GameDarkHalf::toggleSound() {
	_vm->_isSoundEnabled = !_vm->_isSoundEnabled;
	_verbNumber = -1;
}

void GameDarkHalf::refreshTextArea() {
	_vm->_screen->drawSurface(_textAreaSurface, kTextAreaX, kTextAreaY);
}

// GRDRAWRECT(x1, 133 + 8 * line, x2, 141 + 8 * line) with the interface color
void GameDarkHalf::clearTextArea(int x1, int line, int x2) {
	const int y1 = 133 + 8 * line;
	_textAreaSurface->fillRect(MAX(x1, kTextAreaX) - kTextAreaX, y1 - kTextAreaY, MIN(x2 + 1, kTextAreaX + kTextAreaWidth) - kTextAreaX, MIN(y1 + 9 - kTextAreaY, kTextAreaHeight), kInterfaceColor);
	refreshTextArea();
}

void GameDarkHalf::clearWholeTextArea() {
	_textAreaSurface->clear(kInterfaceColor);
	refreshTextArea();
}

// TXPUTSTRING(text, x, 134 + 8 * line)
void GameDarkHalf::drawTextAreaText(const char *text, int x, int line) {
	_font->drawText(_textAreaSurface, text, x - kTextAreaX, 134 + 8 * line - kTextAreaY, kTextColor);
	refreshTextArea();
}

// scrolls the text area up by 2 lines, one pixel every 30 ms
void GameDarkHalf::scrollTextArea() {
	for (int y = 159; y > 143; --y) {
		// The rows from 134 to y move one pixel up, then the row 158 is cleared
		const int lastRow = MIN(y, kTextAreaY + kTextAreaHeight - 1) - kTextAreaY;
		for (int row = 0; row < lastRow; ++row)
			memcpy(_textAreaSurface->getBasePtr(0, row), _textAreaSurface->getBasePtr(0, row + 1), kTextAreaWidth);
		_textAreaSurface->fillRect(0, 158 - kTextAreaY, kTextAreaWidth, 159 - kTextAreaY, kInterfaceColor);
		refreshTextArea();
		_vm->waitMillis(30);
	}
	_textLine = 0;
}

// Displays a text of hotspot.txt (below 1000) or response.txt (from 1000) on the second line
void GameDarkHalf::displayText(int textId) {
	_textLine = 1;

	const char *filename = "hotspot.txt";
	if (textId > 999) {
		filename = "response.txt";
		textId -= 1000;
	}

	Common::File fd;
	if (!fd.open(Common::Path(filename)))
		error("displayText() Could not open %s", filename);

	// Records of 51 bytes, the text ends with a '+'
	char buffer[101];
	memset(buffer, 0, sizeof(buffer));
	fd.seek(textId * 51);
	fd.read(buffer, 100);
	fd.close();

	int length = 0;
	while (length < 100 && buffer[length] != '+')
		++length;
	buffer[length] = 0;

	drawTextAreaText(buffer, 48, _textLine);
	_textLine = 2;
}

} // End of namespace DarkHalf
} // End of namespace WW
