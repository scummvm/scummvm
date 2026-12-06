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

#ifndef WW_DARKHALF_DH_GAME_H
#define WW_DARKHALF_DH_GAME_H

#include "common/str.h"
#include "ww/game.h"
#include "ww/darkhalf/dh_staticdata.h"

namespace WW {

class GFTFont;
class GxlArchive;
class WWSurface;

namespace DarkHalf {

struct InventoryItem {
	Common::String name;
	Common::String iconName;
	int16 locationId;
};

class GameDarkHalf : public Game {
	friend class WW::Game;

protected:
	GameDarkHalf(WWEngine *vm) : Game(vm) {}

public:
	~GameDarkHalf() override;

	void run() override;

private:
	// Resources loaded by initDHEngine
	GxlArchive *_kua00Gxl = nullptr;
	GFTFont *_font = nullptr;
	WWSurface *_backgroundSurface = nullptr;			// Room background (320x132)
	WWSurface *_workSurface = nullptr;					// Background with the sprites drawn over it (320x132)
	WWSurface *_verbSprites[kVerbsCount] = {};			// w<verb>.pcx
	WWSurface *_verbSpritesU[kVerbsCount] = {};			// u<verb>.pcx
	WWSurface *_standingSprites[6] = {};				// s<direction>thad.pcx
	WWSurface *_walkingSprites[6][4] = {};				// w<direction>thad<1-4>.pcx
	InventoryItem _inventoryItems[kInventoryItemsCount];

	// Static room objects. Writable copy of kStaticRoomObjects: the original changes some of them during the game
	StaticRoomObject _staticRoomObjects[kWalkRoomCount][kStaticRoomObjectsPerRoom];
	WWSurface *_staticRoomObjectSprites[kStaticRoomObjectsPerRoom] = {};
	int _staticRoomObjectsCount = 0;

	// Game state
	int _roomNumber = -1;
	int _thadX = 0, _thadY = 0;
	int _thadDirection = 0;
	int _verbNumber = -1;

	void initGame();
	void cleanupGame();
	void initMouseCursor();
	void loadVerbMenuSprites();
	void initSprites();
	void initInventoryItems();

	void refreshBackground(int roomNumber, int thadX, int thadY, int thadDirection, bool fade);
	int loadStaticRoomObjects(GxlArchive *roomGxl);
	void unloadStaticRoomObjects();

	int getThadScaleFromY(int y) const;
	bool isStaticObjectGridSet(int x, int y) const;
	void displayCharacterSpriteAction(int direction, int action);

	void displayKeybdn();
	void animateTextAreaWipe();
};

} // End of namespace DarkHalf
} // End of namespace WW

#endif // WW_DARKHALF_DH_GAME_H
