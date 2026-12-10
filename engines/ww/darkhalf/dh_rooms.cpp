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

#include "common/system.h"
#include "graphics/cursorman.h"

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/gxlarchive.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// First switch of refreshBackground: draws the parts of the room that depend on the game state over backg.pcx
void GameDarkHalf::refreshRoomBackgroundProc(GxlArchive *roomGxl, int previousRoomNumber) {
	switch (_roomNumber) {
	case 7:
		r7_refreshRoomBackground_proc(roomGxl);
		if (!(_gameFlags0 & 0x10))
			r7_loadDiggerAnimation();
		break;
	case 8:
		r8_refreshRoomBackground_proc(roomGxl);
		break;
	case 9:
		r9_refreshRoomBackground_proc(roomGxl);
		break;
	case 18:
		r18_refreshRoomBackground_proc(roomGxl);
		break;
	case 10:
	case 15:
		r10_15_refreshRoomBackground_proc(roomGxl);
		break;
	case 12:
	case 19:
		r12_19_refreshRoomBackground_proc(roomGxl);
		break;
	case 14:
		r14_refreshRoomBackground_proc(roomGxl);
		break;
	case 16:
		r16_refreshRoomBackground_proc(roomGxl);
		break;
	case 26:
		r26_refreshRoomBackground_proc(roomGxl);
		break;
	case 27:
		r27_refreshRoomBackground_proc(roomGxl);
		break;
	case 2:
		r2_refreshRoomBackground_proc(roomGxl);
		r2_loadBartenderAnimation();
		break;
	case 5:
		r5_refreshRoomBackground_proc(roomGxl);
		break;
	case 13:
		r13_refreshRoomBackground_proc(roomGxl);
		break;
	case 21:
		r21_refreshRoomBackground_proc(roomGxl);
		break;
	case 1:
		r1_refreshRoomBackground_proc(roomGxl);
		break;
	case 3:
		r3_refreshRoomBackground_proc(roomGxl);
		break;
	case 20:
		r20_refreshRoomBackground_proc(roomGxl);
		break;
	case 28:
		r28_refreshRoomBackground_proc(roomGxl, previousRoomNumber);
		break;
	case 0:
		r0_refreshRoomBackground_proc(roomGxl);
		break;
	case 4:
		// The original first calls r4_loadAnimation, which is empty (push bp / mov bp, sp / pop bp / retf).
		// It's the room 4 counterpart of r2_loadBartenderAnimation and r7_loadDiggerAnimation, which are called
		// with it in sub_201EA and guess_gameMenu. Room 4 probably had an animation which was removed.
		// TODO: kra04.gxl contains two unused series: fish0-6.pcx (45x15, fits the fishtank at (213,61), probably the
		// animation loaded here) and shoot0-2.pcx (74x62, Thad shooting George with the pistol, same framing as fight0-7.pcx
		// at (238,42)). Check at the end if they're still completely unused, and how they would look in game.
		r4_refreshRoomBackground_proc(roomGxl);
		break;
	case 22:
		r22_refreshRoomBackground_proc(roomGxl, previousRoomNumber);
		break;
	case 23:
		r23_refreshRoomBackground_proc(roomGxl);
		break;
	case 25:
		r25_refreshRoomBackground_proc(roomGxl, previousRoomNumber);
		break;
	case 6:
	case 11:
	case 17:
	case 24:
		// No specific drawing
		break;
	default:
		error("Unexpected room number %d", _roomNumber);
	}
}

// pcxLibVirtual of a picture of the room library into the background
void GameDarkHalf::drawRoomImage(GxlArchive *roomGxl, const char *filename, int x, int y) {
	_vm->drawImageToSurface(roomGxl, filename, _backgroundSurface, x, y);
}

// Picture of the room library drawn with transparency (fxCreateImage + fxImageVirtual)
void GameDarkHalf::drawRoomImageTransparent(GxlArchive *roomGxl, const char *filename, int x, int y) {
	_vm->drawImageToSurfaceIntern(roomGxl, filename, _backgroundSurface, x, y, true);
}

// Shed: the door, and the lock with Digger until he has opened it
void GameDarkHalf::r7_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags0 & 4)
		drawRoomImage(roomGxl, "door.pcx", 281, 65);
	if (!(_gameFlags0 & 0x10)) {
		drawRoomImage(roomGxl, "lock.pcx", 306, 96);
		drawRoomImage(roomGxl, "dkneel0.pcx", 168, 95);
	}
}

// University
void GameDarkHalf::r8_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags2 & 0x4000)
		drawRoomImage(roomGxl, "climb19.pcx", 261, 8);
}

// Road to town: the road is drawn with transparency, and Homer's body is there in the first chapter
void GameDarkHalf::r9_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	drawRoomImageTransparent(roomGxl, "road.pcx", 0, 0);
	if (_chapter == 1 && !(_gameFlags5 & 0x20))
		drawRoomImage(roomGxl, "homer.pcx", 62, 88);
}

// Town: Homer's truck is there in the first chapter
void GameDarkHalf::r18_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_chapter == 1)
		drawRoomImage(roomGxl, "truck.pcx", 254, 73);
}

// Town and outside the hospital: in the last chapter, until bit 0x40 of _gameFlags5 is set
void GameDarkHalf::r10_15_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (!(_gameFlags5 & 0x40) && _chapter == 4)
		drawRoomImage(roomGxl, "nowmorn.pcx", 2, 3);
}

// Outside Thad's house: the mailbox (open, possibly with the pistol in it) and the van
void GameDarkHalf::r12_19_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags0 & 0x40) {
		drawRoomImageTransparent(roomGxl, "openbox.pcx", 190, 96);
		r12_setMailboxStaticObject(true);
		// The location of an inventory item is the room where it lies
		if (_inventoryItems[kItemPistol].locationId == 12)
			drawRoomImage(roomGxl, "pistol.pcx", 193, 103);
	} else {
		r12_setMailboxStaticObject(false);
	}

	if ((_gameFlags3 & 0x400) && !(_gameFlags0 & 0x20))
		drawRoomImage(roomGxl, "van.pcx", 38, 57);
	if (_gameFlags4 & 0x40)
		drawRoomImage(roomGxl, "van.pcx", 38, 59);
}

// Second static object of room 12: the open or the closed mailbox. As in the original, only room 12 is changed, also from room 19
void GameDarkHalf::r12_setMailboxStaticObject(bool isOpen) {
	_staticRoomObjects[12][1].name = isOpen ? "openbox" : "mbox";
}

// Outside Fred's apartment: the car, and the paper
void GameDarkHalf::r14_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (!(_gameFlags6 & 0x4000))
		drawRoomImage(roomGxl, "car.pcx", 0, 62);
	if (!(_gameFlags7 & 0x20))
		drawRoomImage(roomGxl, "paper.pcx", 201, 121);
}

// Restaurant
void GameDarkHalf::r16_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (!(_gameFlags6 & 4))
		drawRoomImage(roomGxl, "glass.pcx", 41, 68);

	// The customers are only there in the first chapter
	if (_chapter == 1) {
		drawRoomImageTransparent(roomGxl, "fbooth.pcx", 65, 63);
		drawRoomImage(roomGxl, "cust0.pcx", 165, 55);
		drawRoomImage(roomGxl, "cust1.pcx", 275, 70);
		drawRoomImage(roomGxl, "cust2.pcx", 290, 85);
	}

	// The cushion of the booth, with the quarter and the lighter under it
	if (_gameFlags0 & 0x1000) {
		drawRoomImageTransparent(roomGxl, "cushfin.pcx", 168, 71);
		if (!(_gameFlags6 & 0x200))
			drawRoomImageTransparent(roomGxl, "quarter.pcx", 184, 100);
		if (!(_gameFlags6 & 0x400))
			drawRoomImage(roomGxl, "lighter.pcx", 193, 100);
	}

	// The waitress
	drawRoomImageTransparent(roomGxl, "wstandr.pcx", 134, 72);
}

// Rick's office
void GameDarkHalf::r26_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags7 & 0x400)
		drawRoomImage(roomGxl, "floor.pcx", 256, 102);
}

// Inside the hospital: Dr. Pritchard, and the open drawer
void GameDarkHalf::r27_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags4 & 1)
		drawRoomImage(roomGxl, "docstd.pcx", 162, 64);
	if (_gameFlags4 & 2)
		drawRoomImage(roomGxl, "opendraw.pcx", 245, 86);
}

// Tavern: Henry the bartender, and the beer mug until it's taken
void GameDarkHalf::r2_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	drawRoomImage(roomGxl, "btwipe1.pcx", 164, 53);
	if (!(_gameFlags6 & 2))
		drawRoomImage(roomGxl, "stein.pcx", 217, 76);
}

// Reggie's office: Reggie, regcom0.pcx until bit 0x80 of _gameFlags4 is set, regstd.pcx (standing) afterwards
void GameDarkHalf::r5_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	drawRoomImageTransparent(roomGxl, (_gameFlags4 & 0x80) ? "regstd.pcx" : "regcom0.pcx", 149, 55);
	guess_resetTownMapLocations();
}

// Photo store: the two clerks, the film until it's bought, and the photos once developed
void GameDarkHalf::r13_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	drawRoomImageTransparent(roomGxl, "man1std.pcx", 158, 45);
	drawRoomImageTransparent(roomGxl, "man2std.pcx", 17, 46);
	if ((_gameFlags1 & 0x40) && !(_gameFlags6 & 0x8000))
		drawRoomImage(roomGxl, "film.pcx", 175, 68);
	if ((_gameFlags2 & 0x1000) && !(_gameFlags7 & 0x200))
		drawRoomImage(roomGxl, "photos.pcx", 59, 71);
}

// Hardware store: the clerk (trying to open the strongbox in the first two chapters), George's note, and the crowbar
void GameDarkHalf::r21_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	drawRoomImageTransparent(roomGxl, (_chapter < 3) ? "manopen0.pcx" : "mantalk2.pcx", 47, 40);
	if (!(_gameFlags7 & 0x80) && (_gameFlags3 & 8))
		drawRoomImage(roomGxl, "note.pcx", 70, 62);
	if (_gameFlags7 & 0x100)
		drawRoomImage(roomGxl, "crowbar.pcx", 119, 56);
}

void GameDarkHalf::moveObjectToRoom(int objectId, int roomNum) {
	_roomObjectRooms[objectId] = roomNum;
}

void GameDarkHalf::moveObjectToNowhere(int objectId) {
	_roomObjectRooms[objectId] = -2;
}

// Bedroom: the closet (with the bottle and the pistol when they're in it), Liz in the bed, the note, the drawer, the window
void GameDarkHalf::r1_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags0 & 0x400) {
		drawRoomImage(roomGxl, "closet2.pcx", 136, 41);
		if (_inventoryItems[kItemBloodyWhiskeyBottle].locationId == 1)
			drawRoomImage(roomGxl, "bottle.pcx", 147, 42);
		if (_inventoryItems[kItemPistol].locationId == 1)
			drawRoomImage(roomGxl, "pistol.pcx", 137, 47);
	}

	if (_gameFlags1 & 0x4000) {
		drawRoomImageTransparent(roomGxl, "lizbed.pcx", 109, 20);
		moveObjectToRoom(kObjR01Liz, 1);
	} else {
		moveObjectToNowhere(kObjR01Liz);
	}

	if (_chapter > 2 && !(_gameFlags7 & 2))
		drawRoomImage(roomGxl, "note.pcx", 80, 47);

	if (_gameFlags0 & 0x100)
		drawRoomImage(roomGxl, (_gameFlags6 & 8) ? "drawer.pcx" : "shirt.pcx", 55, 73);

	if (_gameFlags0 & 0x20)
		drawRoomImage(roomGxl, "daywin.pcx", 0, 44);
}

// Study: the closet and the bookcase or the explosion, then George (gchair.pcx, grgstd.pcx)
void GameDarkHalf::r3_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags4 & 0x400) {
		drawRoomImage(roomGxl, "xploded.pcx", 225, 57);
	} else if (!(_gameFlags0 & 2)) {
		drawRoomImage(roomGxl, (_gameFlags6 & 0x100) ? "closbc4.pcx" : "closbc4a.pcx", 228, 57);
		moveObjectToRoom(kObjR03Door, 3);
		moveObjectToNowhere(kObjR03Bookcase);
		moveObjectToNowhere(kObjR03LivingRoom);
	} else {
		moveObjectToRoom(kObjR03Bookcase, 3);
		moveObjectToRoom(kObjR03LivingRoom, 3);
		moveObjectToNowhere(kObjR03Door);
	}

	if ((_gameFlags4 & 0x400) && !(_gameFlags4 & 0x800)) {
		drawRoomImage(roomGxl, "gchair.pcx", 149, 92);
		drawRoomImage(roomGxl, "grgstd.pcx", 54, 72);
	}
}

// Barber shop: custhide.pcx, or the barber cutting or talking, and the razor until it's taken
void GameDarkHalf::r20_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_gameFlags0 & 0x8000)
		drawRoomImage(roomGxl, "custhide.pcx", 107, 59);
	else if (!(_gameFlags1 & 1))
		drawRoomImageTransparent(roomGxl, "barcut0.pcx", 104, 55);
	else
		drawRoomImageTransparent(roomGxl, "bartalk0.pcx", 105, 56);

	if (!(_gameFlags6 & 0x800))
		drawRoomImage(roomGxl, "razor.pcx", 78, 92);
}

// Outside Rick's office: unless Thad comes from Rick's office, he arrives by taxi. The room is displayed first,
// then the taxi animation is played
void GameDarkHalf::r28_refreshRoomBackground_proc(GxlArchive *roomGxl, int previousRoomNumber) {
	if (previousRoomNumber == 26)
		return;

	_vm->paletteFadeOut(0, 256, 8);
	_vm->_screen->clear(0);
	_vm->_screen->drawSurface(_backgroundSurface, 0, 0);
	displayKeybdn();
	_vm->paletteFadeIn(0, 256, 8);

	for (int i = 0; i < 6; ++i) {
		_vm->drawImageToScreen(roomGxl, Common::String::format("usetaxi%d.pcx", i).c_str(), 92, 86);
		_vm->waitMillis(200);
	}
}

void GameDarkHalf::r0_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	// The secret passage closes again once one of these events happened
	if ((_gameFlags0 & 8) || (_gameFlags1 & 0x400) || (_gameFlags3 & 1))
		_gameFlags0 &= ~2;

	if (_gameFlags0 & 1)
		drawRoomImage(roomGxl, "cab2.pcx", 12, 32);

	if (_gameFlags0 & 2) {
		moveObjectToRoom(kObjR00Study, 0);
		moveObjectToRoom(kObjR00BookcaseOpen, 0);
		moveObjectToNowhere(kObjR00Bookcase);
		drawRoomImage(roomGxl, "bcase4.pcx", 184, 32);
	} else if (_gameFlags4 & 0x400) {
		moveObjectToRoom(kObjR00HoleInWall, 0);
		moveObjectToNowhere(kObjR00Bookcase);
	} else {
		moveObjectToRoom(kObjR00Bookcase, 0);
		moveObjectToNowhere(kObjR00Study);
		moveObjectToNowhere(kObjR00BookcaseOpen);
	}

	if (_gameFlags0 & 0x20)
		drawRoomImage(roomGxl, "daywin.pcx", 252, 31);

	if (!(_gameFlags6 & 0x80))
		drawRoomImage(roomGxl, "book.pcx", 138, 71);

	if (_gameFlags3 & 0x1000)
		drawRoomImage(roomGxl, "branch.pcx", 119, 67);

	if ((_gameFlags4 & 0x40) && !(_gameFlags4 & 0x100))
		drawRoomImage(roomGxl, "liztied0.pcx", 236, 55);

	if (_gameFlags4 & 0x100)
		drawRoomImage(roomGxl, "chair.pcx", 236, 63);

	if (_gameFlags4 & 0x400)
		drawRoomImage(roomGxl, "xploded.pcx", 155, 14);

	if (_gameFlags1 & 0x800)
		drawRoomImage(roomGxl, "lstand.pcx", 282, 56);
}

void GameDarkHalf::r4_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (!(_gameFlags2 & 8))
		drawRoomImageTransparent(roomGxl, "body.pcx", 215, 108);

	if (!(_gameFlags7 & 4))
		drawRoomImageTransparent(roomGxl, "poker.pcx", 32, 118);

	if (!(_gameFlags7 & 8))
		drawRoomImageTransparent(roomGxl, "tissue.pcx", 174, 102);

	if (_gameFlags2 & 0x80)
		drawRoomImageTransparent(roomGxl, "grgstd0.pcx", 274, 55);

	if ((_gameFlags2 & 0x20) && !(_gameFlags7 & 0x10))
		drawRoomImage(roomGxl, "whistle.pcx", 25, 92);
}

void GameDarkHalf::r22_refreshRoomBackground_proc(GxlArchive *roomGxl, int previousRoomNumber) {
	if (previousRoomNumber != 22) {
		_vm->paletteFadeOut(0, 256, 8);
		_vm->_screen->clear(0);
	}

	if (!(_gameFlags6 & 0x1000)) {
		drawRoomImageTransparent(roomGxl, "teargas.pcx", 47, 107);
		// The original also draws it on the screen, which is useless as the whole background is displayed just after
		// (when the flag is set) or by refreshBackground
		if (_gameFlags1 & 2)
			_vm->drawImageToScreen(roomGxl, "teargas.pcx", 47, 107, true);
	}

	if (_gameFlags3 & 0x10) {
		drawRoomImage(roomGxl, (_gameFlags3 & 0x20) ? "sdoor2.pcx" : "sdoor1.pcx", 58, 56);
		moveObjectToNowhere(kObjR22SealedDoor);
		moveObjectToRoom(kObjR22Door, 22);
	} else if (_gameFlags1 & 0x20) {
		drawRoomImage(roomGxl, "sdoor0.pcx", 58, 56);
		moveObjectToNowhere(kObjR22Door);
		moveObjectToRoom(kObjR22SealedDoor, 22);
	}

	if (_gameFlags1 & 2) {
		_vm->_screen->drawSurface(_backgroundSurface, 0, 0);
		displayKeybdn();
		_vm->paletteFadeIn(0, 256, 8);
		for (int i = 0; i < 10; ++i) {
			_vm->drawImageToScreen(roomGxl, Common::String::format("stair%d.pcx", i).c_str(), 219, 57);
			_vm->waitMillis(100);
		}
	}
}

void GameDarkHalf::r23_refreshRoomBackground_proc(GxlArchive *roomGxl) {
	if (_chapter == 2)
		drawRoomImageTransparent(roomGxl, "body.pcx", 0, 81);
	else
		moveObjectToNowhere(kObjR23Body);

	if (_inventoryItems[kItemPillow].locationId == 23)
		drawRoomImageTransparent(roomGxl, "pillow.pcx", 33, 116);

	if (_gameFlags1 & 8) {
		drawRoomImageTransparent(roomGxl, "opendoor.pcx", 236, 43);
		if (!(_gameFlags1 & 4))
			drawRoomImageTransparent(roomGxl, "dog0.pcx", 228, 72);
	}

	if ((_gameFlags1 & 4) && _chapter < 3)
		drawRoomImageTransparent(roomGxl, "dogout.pcx", 216, 88);
}

void GameDarkHalf::r25_refreshRoomBackground_proc(GxlArchive *roomGxl, int previousRoomNumber) {
	guess_resetTownMapLocations();

	if (previousRoomNumber != 25) {
		_vm->paletteFadeOut(0, 256, 8);
		_vm->_screen->clear(0);
	}

	if (_gameFlags3 & 0x80) {
		drawRoomImage(roomGxl, "sdoor1.pcx", 39, 55);
		moveObjectToNowhere(kObjR25SealedDoor);
		moveObjectToRoom(kObjR25Door, 25);
	} else if (_gameFlags3 & 0x40) {
		drawRoomImage(roomGxl, "sdoor0.pcx", 39, 55);
		moveObjectToNowhere(kObjR25Door);
		moveObjectToRoom(kObjR25SealedDoor, 25);
	}

	if (!(_gameFlags7 & 0x40))
		drawRoomImageTransparent(roomGxl, "paper.pcx", 36, 91);

	// Thad arrives by the elevator
	if (_gameFlags2 & 4) {
		_vm->_screen->drawSurface(_backgroundSurface, 0, 0);
		displayKeybdn();
		_vm->paletteFadeIn(0, 256, 4);
		for (int i = 0; i < 6; ++i) {
			_vm->drawImageToScreen(roomGxl, Common::String::format("openel%d.pcx", i).c_str(), 207, 32);
			_vm->waitMillis(150);
		}
		for (int i = 0; i < 11; ++i) {
			_vm->drawImageToScreen(roomGxl, Common::String::format("exitel%d.pcx", i).c_str(), 207, 32);
			_vm->waitMillis(150);
		}
	}
}

void GameDarkHalf::guess_resetTownMapLocations() {
	for (int i = 0; i < 6; ++i)
		guess_townMapLocations[i] = 0;
}

// Called at the end of a walk with no object under the mouse: handles the exits of the rooms
void GameDarkHalf::walkEnd(int direction) {
	switch (_roomNumber) {
	case 0:
		if (guess_copsCatchPending)
			return;
		if (_thadX > 80 && _thadX < 110 && _thadY < 100) {
			displayCharacterSpriteAction(3, 0);
			refreshBackground(1, 315, 105, 1, true);
			return;
		}
		if (_thadX > 180 && _thadX < 220 && _thadY < 100 && (_gameFlags0 & 2)) {
			displayCharacterSpriteAction(3, 0);
			refreshBackground(3, 255, 125, 1, true);
			return;
		}
		if (_thadX < 70 && _thadY < 100) {
			displayCharacterSpriteAction(2, 0);
			refreshBackground((_gameFlags0 & 0x20) ? 12 : 19, 285, 75, 1, true);
			return;
		}
		break;

	case 1:
		if (_thadX > 290) {
			displayCharacterSpriteAction(4, 0);
			refreshBackground(0, 95, 95, 0, true);
			return;
		}
		break;

	case 2:
		if (_thadY < 100) {
			freeAnimationVirtuals(3);
			displayCharacterSpriteAction(3, 0);
			refreshBackground(17, 145, 75, 5, true);
			return;
		}
		break;

	case 3:
		if (_thadX > 250 && _thadY < 120 && (_gameFlags0 & 2)) {
			displayCharacterSpriteAction(5, 0);
			refreshBackground(0, 205, 95, 0, true);
			return;
		}
		break;

	case 6:
		if (_thadX > 300) {
			displayCharacterSpriteAction(5, 0);
			r6_scrollToRoom7();
			return;
		}
		if (_thadX < 20) {
			if (!(_gameFlags3 & 2))
				cutscene_meanwhileHomer();
			refreshBackground(9, 15, 125, 4, true);
			return;
		}
		break;

	case 7:
		if (_thadX > 280 && _thadY < 130 && (_gameFlags0 & 4)) {
			displayCharacterSpriteAction(4, 0);
			drawCloseup_shedInterior(0);
			return;
		}
		if (_thadX < 20) {
			displayCharacterSpriteAction(1, 0);
			r7_scrollToRoom6();
			return;
		}
		break;

	case 8:
		if (_thadX < 10 && _thadY > 110) {
			displayCharacterSpriteAction(0, 0);
			refreshBackground(10, 25, 65, 0, true);
			return;
		}
		break;

	case 9:
		if (_thadY < 40) {
			r9_travelToTown();
			return;
		}
		if (_thadX < 30) {
			displayCharacterSpriteAction(1, 0);
			refreshBackground(6, 5, 125, 5, true);
			return;
		}
		break;

	case 10:
	case 17:
		if (_thadX > 310) {
			displayCharacterSpriteAction(5, 0);
			r10_r17_scrollToRoom11_18();
			return;
		}
		if (_thadX < 40 && _thadY < 70) {
			displayCharacterSpriteAction(3, 0);
			refreshBackground(8, 15, 125, 3, true);
			return;
		}
		break;

	case 11:
	case 18:
		if (_thadX < 10) {
			displayCharacterSpriteAction(1, 0);
			r11_r18_scrollToRoom10_17();
			return;
		}
		break;

	case 12:
	case 19:
		if (_thadY < 90 && _thadX > 250) {
			displayCharacterSpriteAction(4, 0);
			refreshBackground(0, 55, 95, 5, true);
			return;
		}
		break;

	case 14:
		if (_thadX > 300) {
			displayCharacterSpriteAction(5, 0);
			refreshBackground(10, 225, 55, 0, true);
			return;
		}
		break;

	case 15:
		if (_thadY < 80) {
			displayCharacterSpriteAction(3, 0);
			refreshBackground(27, 315, 115, 1, true);
			return;
		}
		break;

	case 16:
		if (_thadX > 300) {
			displayCharacterSpriteAction(5, 0);
			refreshBackground((_gameFlags0 & 0x20) ? 10 : 17, 95, 85, 0, true);
			return;
		}
		break;

	// As in the original, room 22 continues with the tests of room 23, and both continue with the test of room 27
	case 22:
		if (_thadX > 220 && _thadY < 110) {
			displayCharacterSpriteAction(3, 0);
			refreshBackground(14, 255, 65, 0, true);
			return;
		}
		// fall through
	case 23:
		if (_thadY < 80) {
			_verbNumber = -1;
			displayCharacterSpriteAction(3, 0);
			refreshBackground(22, 85, 95, 5, false);
			displayKeybdn();
			return;
		}
		// fall through
	case 27:
		if (_thadX > 310) {
			displayCharacterSpriteAction(5, 0);
			refreshBackground(15, 245, 75, 0, true);
			return;
		}
		break;

	case 26:
		if (_thadX > 300) {
			displayCharacterSpriteAction(5, 0);
			refreshBackground(28, 255, 115, 1, true);
			return;
		}
		break;

	default:
		break;
	}

	displayCharacterSpriteAction(direction, 0);
}

// The cemetery (room 6) and the shed (room 7) form a panorama: room 7 starts at x = 237.
// The original panorama is 556 pixels wide, one column short (237 + 320 = 557): its last frame shows one column read
// past the end of each line. Here it's 557 pixels wide.
// The original copies the current screen (GXDISPLAYVIRTUAL) into the panorama virtual, Thad included.
void GameDarkHalf::r6_scrollToRoom7() {
	WWSurface *panorama = new WWSurface(557, 132);

	CursorMan.showMouse(false);
	GxlArchive *kra07Gxl = new GxlArchive("kra07");
	_vm->drawImageToSurface(kra07Gxl, "backg.pcx", panorama, 237, 0);
	if (_gameFlags0 & 4)
		_vm->drawImageToSurface(kra07Gxl, "door.pcx", panorama, 518, 65);
	if (!(_gameFlags0 & 0x10)) {
		_vm->drawImageToSurface(kra07Gxl, "lock.pcx", panorama, 543, 96);
		_vm->drawImageToSurface(kra07Gxl, "dkneel0.pcx", panorama, 405, 95);
	}
	delete kra07Gxl;
	// The current screen is copied last, over the part shared by the two rooms, so Thad stays visible while it scrolls
	_vm->_screen->saveScreenshot();
	panorama->copyRectToSurface(*_vm->_screen->_screenCopy, 0, 0, Common::Rect(0, 0, 320, 132));

	scrollPanorama(panorama, 0, 237);
	delete panorama;

	refreshBackground(7, 65, _thadY, 5, false);
	CursorMan.showMouse(true);
}

void GameDarkHalf::r7_scrollToRoom6() {
	freeAnimationVirtuals(2);
	WWSurface *panorama = new WWSurface(557, 132);

	CursorMan.showMouse(false);
	GxlArchive *kra06Gxl = new GxlArchive("kra06");
	_vm->drawImageToSurface(kra06Gxl, "backg.pcx", panorama, 0, 0);
	delete kra06Gxl;
	// The current screen is copied last, over the part shared by the two rooms, so Thad stays visible while it scrolls
	_vm->_screen->saveScreenshot();
	panorama->copyRectToSurface(*_vm->_screen->_screenCopy, 237, 0, Common::Rect(0, 0, 320, 132));

	scrollPanorama(panorama, 237, 0);
	delete panorama;

	refreshBackground(6, 245, _thadY, 1, false);
	CursorMan.showMouse(true);
}

// The two parts of the town (rooms 10/11 by day, 17/18 by night) form a panorama: the right part starts at x = 147.
// As for the cemetery, the original panorama is one column short (466 pixels instead of 467).
void GameDarkHalf::r10_r17_scrollToRoom11_18() {
	WWSurface *panorama = new WWSurface(467, 132);

	CursorMan.showMouse(false);
	GxlArchive *rightGxl = new GxlArchive((_gameFlags0 & 0x20) ? "kra11" : "kra18");
	_vm->drawImageToSurface(rightGxl, "backg.pcx", panorama, 147, 0);
	// Homer's truck, in chapter 1 (always by night, so from kra18)
	if (_chapter == 1)
		_vm->drawImageToSurfaceIntern(rightGxl, "truck.pcx", panorama, 401, 73, true);
	delete rightGxl;
	// The current screen is copied last, over the part shared by the two rooms, so Thad stays visible while it scrolls
	_vm->_screen->saveScreenshot();
	panorama->copyRectToSurface(*_vm->_screen->_screenCopy, 0, 0, Common::Rect(0, 0, 320, 132));

	scrollPanorama(panorama, 0, 147);
	delete panorama;

	refreshBackground((_gameFlags0 & 0x20) ? 11 : 18, 175, _thadY, 5, false);
	CursorMan.showMouse(true);
}

void GameDarkHalf::r11_r18_scrollToRoom10_17() {
	WWSurface *panorama = new WWSurface(467, 132);

	CursorMan.showMouse(false);
	GxlArchive *leftGxl = new GxlArchive((_gameFlags0 & 0x20) ? "kra10" : "kra17");
	_vm->drawImageToSurface(leftGxl, "backg.pcx", panorama, 0, 0);
	delete leftGxl;
	// The current screen is copied last, over the part shared by the two rooms, so Thad stays visible while it scrolls
	_vm->_screen->saveScreenshot();
	panorama->copyRectToSurface(*_vm->_screen->_screenCopy, 147, 0, Common::Rect(0, 0, 320, 132));

	scrollPanorama(panorama, 147, 0);
	delete panorama;

	refreshBackground((_gameFlags0 & 0x20) ? 10 : 17, 155, _thadY, 1, false);
	CursorMan.showMouse(true);
}

// Displays the panorama from fromX to toX, one pixel at a time.
// The code is repeated in the four scroll procedures of the original and was possibly an inline function.
void GameDarkHalf::scrollPanorama(WWSurface *panorama, int fromX, int toX) {
	// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU.
	// Each step lasts 19 ms, measured from the start of the scroll, so that the speed doesn't depend on the time
	// taken by the screen updates: the cemetery panorama (237 steps) scrolls in 4.5 s, as in the original.
	const uint32 kStepMillis = 19;	// CHECKME: delay
	const uint32 startTime = g_system->getMillis();
	const int step = (toX > fromX) ? 1 : -1;
	for (int x = fromX, count = 1; ; x += step, ++count) {
		const Graphics::Surface part = panorama->getSubArea(Common::Rect(x, 0, x + 320, 132));
		_vm->_screen->drawSurface(&part, 0, 0);
		_vm->updateEvents();
		g_system->updateScreen();
		const uint32 elapsed = g_system->getMillis() - startTime;
		if (elapsed < count * kStepMillis)
			g_system->delayMillis(count * kStepMillis - elapsed);
		if (x == toX || _vm->shouldQuit())
			break;
	}
}

void GameDarkHalf::r9_travelToTown() {
	displayCharacterSpriteAction(3, 0);

	GxlArchive *kra09Gxl = new GxlArchive("kra09");
	// The room without the road
	_vm->drawImageToSurface(kra09Gxl, "backg.pcx", _workSurface, 0, 0);

	WWSurface *roadSurface = new WWSurface(320, 132);
	_vm->drawImageToSurface(kra09Gxl, "road.pcx", roadSurface, 0, 0);
	// Not the same condition as in r9_refreshRoomBackground_proc
	if (_chapter == 1 || (_gameFlags5 & 0x20))
		_vm->drawImageToSurface(kra09Gxl, "homer.pcx", roadSurface, 62, 88);

	// Thad, seen from behind and scaled down, at the end of the road
	WWSurface *thadSprite = new WWSurface(15, 18);
	thadSprite->scaleSurface(_standingSprites[3]);
	roadSurface->drawSurfaceTransparent(thadSprite, 258, 20);
	delete thadSprite;

	CursorMan.showMouse(false);

	// The road slides down out of the screen, 3 lines at a time (30 steps).
	// Improvement compared to the original: the original has no delay, but each step creates a virtual and a
	// transparent image (fxCreateImage) of the road, which was slow on the hardware of the time.
	// Each step lasts 80 ms here, measured from the start of the slide, so that the time taken by the screen
	// updates doesn't change the speed.
	const uint32 kStepMillis = 80;	// CHECKME: delay
	const uint32 startTime = g_system->getMillis();
	for (int i = 0, count = 1; i < 88; i += 3, ++count) {
		_backgroundSurface->drawSurface(_workSurface, 0, 0);
		const Graphics::Surface roadPart = roadSurface->getSubArea(Common::Rect(0, 0, 320, 132 - i));
		_backgroundSurface->drawSurfaceTransparent(&roadPart, 0, i);
		_vm->_screen->drawSurface(_backgroundSurface, 0, 0);
		_vm->updateEvents();
		g_system->updateScreen();
		const uint32 elapsed = g_system->getMillis() - startTime;
		if (elapsed < count * kStepMillis)
			g_system->delayMillis(count * kStepMillis - elapsed);
		if (_vm->shouldQuit())
			break;
	}

	delete roadSurface;
	delete kra09Gxl;
	_vm->waitMillis(3000);

	refreshBackground(17, 265, 125, 3, true);
	CursorMan.showMouse(true);
	// Thad's house, the town and the cemetery can be reached with the town map
	guess_townMapLocations[0] = 1;
	guess_townMapLocations[1] = 1;
	guess_townMapLocations[4] = 1;
}

// Close-up of the inside of the shed (room 30): the rope and the flashlight, while they are there.
// Called with 0 when entering it (the interface is redrawn), with 1 to redraw it.
void GameDarkHalf::drawCloseup_shedInterior(int arg) {
	_roomNumber = 30;
	_verbNumber = -1;
	_textLine = 0;

	GxlArchive *kra07Gxl = new GxlArchive("kra07");
	CursorMan.showMouse(false);
	_backgroundSurface->clear(0);
	drawRoomImage(kra07Gxl, "inside.pcx", 0, 0);
	if (_inventoryItems[kItemRope].locationId != 30)
		drawRoomImage(kra07Gxl, "ropespot.pcx", 80, 45);
	if (_inventoryItems[kItemFlashlight].locationId != 30)
		drawRoomImage(kra07Gxl, "litespot.pcx", 191, 40);
	displayBackground();
	delete kra07Gxl;

	if (arg == 0) {
		_vm->drawImageToScreen(_kua00Gxl, "keybdn.pcx", 0, 132);
		animateTextAreaWipe();
	}
	CursorMan.showMouse(true);
}

// "Meanwhile" with Homer (kfa02.gxl): hombkg.pcx, homshw01.pcx to homshw10.pcx, then a car squeals.
// Played once (bit 0x2 of _gameFlags3): when Thad leaves the close-up of the shed, or the cemetery by the road.
void GameDarkHalf::cutscene_meanwhileHomer() {
	static const int kShadowFrames[23] = { 3, 4, 5, 4, 5, 4, 5, 1, 2, 3, 1, 2, 3, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };

	CursorMan.showMouse(false);
	GxlArchive *kfa02Gxl = new GxlArchive("kfa02");
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("meanwhil.xmi");
	_vm->drawImageToScreen(kfa02Gxl, "hombkg.pcx", 0, 15);
	_vm->paletteFadeIn(0, 256, 2);
	_vm->waitMillis(1000);
	for (int i = 0; i < 23; ++i) {
		_vm->drawImageToScreen(kfa02Gxl, Common::String::format("homshw%02d.pcx", kShadowFrames[i]).c_str(), 203, 95);
		// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
		_vm->waitMillis(80);	// CHECKME: delay
	}
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	delete kfa02Gxl;
	_vm->playSound("squeal.snd", true, 9000);
	_vm->stopMusic();
	_vm->changeMusic("bg.xmi");
	CursorMan.showMouse(true);
	_gameFlags3 |= 2;
}

} // End of namespace DarkHalf
} // End of namespace WW
