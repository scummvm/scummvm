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

// Text area of the interface: (46,133)-(269,158), 3 lines of 8 pixels
static const int kTextAreaX = 46;
static const int kTextAreaY = 133;
static const int kTextAreaWidth = 224;
static const int kTextAreaHeight = 26;

// Preposition displayed after an inventory item used with "use"
static const struct {
	int16 objectId;
	const char *preposition;
} kUsePrepositions[] = {
	{-16, "in"}, {-20, "in"}, {-40, "on"}, {-33, "on"}, {-8, "on"}, {-32, "with"}, {-3, "in"}, {-13, "in"},
	{-14, "in"}, {-25, "in"}, {-26, "in"}, {-4, "on"}, {-35, "on"}, {-37, "in"}, {-17, "on"}, {-2, "on"},
	{-9, "in"}, {-38, "on"}, {-39, "in"}, {-31, "on"}, {-30, "on"}, {-27, "on"}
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
	if (_vm->getLoadSaveSlot() >= 0 && readSavegame(_vm->getLoadSaveSlot())) {
		refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
	} else {
		// The game starts in the cemetery
		refreshBackground(6, 155, 115, 0, true);
	}

	while (!_vm->shouldQuit())
		gameLoop();

	cleanupGame();
}

// One iteration of the main loop. Also used during the ending, when George goes to get another pencil
void GameDarkHalf::gameLoop() {
	InputEvent event;
	// The ScummVM save and load dialogs can be opened from the ScummVM menu while polling here
	_isSaveLoadAllowed = true;
	const bool hasEvent = pollInput(event);
	_isSaveLoadAllowed = false;

	// A savegame was loaded with the ScummVM dialog
	if (_isRoomRefreshPending) {
		_isRoomRefreshPending = false;
		// The close-ups (rooms 30 to 32) aren't rooms: they are displayed again as when Thad enters them
		if (_roomNumber == 30)
			drawCloseup_shedInterior(0);
		else if (_roomNumber == 31)
			r31_displayTruckCloseup(0);
		else if (_roomNumber == 32)
			r32_displayDrawerCloseup(0);
		else
			refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
		return;
	}

	if (hasEvent) {
		updateMouseMove(event);
		handleMouseClick(event);
	}

	// Improvement compared to the original: the room animations of the digger and the bartender exist in the original,
	// as timer interrupt handlers (sub_1B5A0 and sub_20F1D), but they are never installed, so the rooms stay static.
	// Here, they are played from the main loop, except while the inventory is open, as it can cover them.
	if (!_isInventoryOpen) {
		if (_roomNumber == 7 && _animationSprites[0])
			r7_animateDigger();
		else if (_roomNumber == 2 && _animationSprites[0])
			r2_animateBartender();
	}
	g_system->updateScreen();
	g_system->delayMillis(10);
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
	freeAnimationVirtuals(3);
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
	const byte kCursorColor = 15;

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
	// Code specific to the room Thad leaves
	if (_roomNumber == 7) {
		// When going to room 6, r7_scrollToRoom6 frees them
		if (roomNumber != 6)
			freeAnimationVirtuals(2);
	} else if (_roomNumber == 2) {
		freeAnimationVirtuals(3);
	} else if (_roomNumber == 14) {
		// Once the six dollars are taken in Fred's apartment, the police seal the door (see r22_refreshRoomBackground_proc)
		if (_gameFlags6 & 0x4000)
			_gameFlags1 |= 0x20;
	}

	CursorMan.showMouse(false);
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

	refreshRoomBackgroundProc(roomGxl, previousRoomNumber);

	_workSurface->drawSurface(_backgroundSurface, 0, 0);
	_staticRoomObjectsCount = loadStaticRoomObjects(roomGxl);
	delete roomGxl;

	displayCharacterSpriteAction(_thadDirection, 0);

	if (fade || (_roomNumber == 22 && previousRoomNumber == 23) || (_roomNumber == 25 && previousRoomNumber == 4) || (_roomNumber == 28 && previousRoomNumber == 26)) {
		_vm->paletteFadeIn(0, 256, 8);
		if (fade)
			displayKeybdn();
	}

	CursorMan.showMouse(true);
	roomEvents(previousRoomNumber);
}

// Second switch of refreshBackground: the events which happen when Thad enters a room
void GameDarkHalf::roomEvents(int previousRoomNumber) {
	switch (_roomNumber) {
	case 0:
		// Not in the original: the interrogations may end with gameOverArrested, which doesn't return in the original.
		// Without these checks, the flags of the interrogation are still set and the interrogation starts again
		if (_gameFlags0 & 8) {
			r0_copsComeIn(1);
			if (_vm->shouldQuit())
				return;
			refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
		} else if (_gameFlags1 & 0x400) {
			r0_copsComeIn(2);
			if (_vm->shouldQuit())
				return;
			refreshBackground(_roomNumber, _thadX, _thadY, 5, true);
			r0_lizComesIn();
		} else if (_gameFlags3 & 1) {
			r0_copsComeIn(3);
			if (_vm->shouldQuit())
				return;
			cutsceneMeanwhileRick();
			refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
		}
		if (_gameFlags2 & 1)
			phoneRings();
		break;
	case 1:
		if (_gameFlags2 & 1)
			phoneRings();
		break;
	case 3:
		if ((_gameFlags4 & 0x40) && !(_gameFlags0 & 0x2000)) {
			CursorMan.showMouse(false);
			r3_startEnding();
			CursorMan.showMouse(true);
		}
		break;
	case 5:
		if (!(_gameFlags2 & 0x8000))
			r5_talkToReggie();
		else if (_gameFlags4 & 0x20)
			r5_talkToReggieAgain();
		break;
	case 10:
	case 15:
		if (!(_gameFlags5 & 0x40) && _chapter == 4) {
			_gameFlags5 |= 0x40;
			_vm->waitMillis(3000);
			refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
		}
		break;
	case 11:
		// Coming out of the photo store with the new film, in chapter 2
		if ((_gameFlags6 & 0x8000) && previousRoomNumber == 13 && _chapter == 2)
			r11_beeperRings();
		break;
	case 16:
		r16_waitressComes();
		break;
	case 26:
		if (_gameFlags3 & 0x4000)
			phoneRings();
		break;
	case 27:
		if (_gameFlags4 & 1)
			r27_talkToDoctor();
		break;
	default:
		break;
	}
}

// The waitress comes to Thad when he enters the restaurant, in chapters 1 and 2
void GameDarkHalf::r16_waitressComes() {
	if (_chapter > 2 || _thadX < 310)
		return;

	CursorMan.showMouse(false);
	beginDialog("misc.txt");
	if (_chapter == 1)
		displayDialog(8, false, 0, false, nullptr, 0);
	else if (_chapter == 2)
		displayDialog(13, false, 0, false, nullptr, 0);

	GxlArchive *kra16Gxl = new GxlArchive("kra16");
	_vm->drawImageToScreen(kra16Gxl, "wtalkr.pcx", 134, 72, true);
	_vm->waitMillis(2000);
	_vm->drawImageToScreen(kra16Gxl, "wstandr.pcx", 134, 72, true);
	_vm->waitMillis(2000);
	delete kra16Gxl;

	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// Thad's beeper: Liz wants him to call her (once, bit 0x80 of _gameFlags1)
void GameDarkHalf::r11_beeperRings() {
	if (_gameFlags1 & 0x80)
		return;

	_gameFlags1 |= 0x80;
	_vm->playSound("beeper.snd", true, 9000);
	beginDialog("misc.txt");
	CursorMan.showMouse(false);
	displayDialog(44, false, 0, false, nullptr, 1);
	_vm->waitMillis(6000);
	CursorMan.showMouse(true);
	endDialog();
	displayKeybdn();
}

// After the second interrogation, Liz comes in (lwalk0.pcx to lwalk8.pcx), tells Thad that Regina called (misc.txt 50),
// then walks away (lwalk9.pcx to lwalk16.pcx)
void GameDarkHalf::r0_lizComesIn() {
	CursorMan.showMouse(false);
	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	for (int i = 0; i < 9; ++i) {
		_vm->drawImageToScreen(kra00Gxl, Common::String::format("lwalk%d.pcx", i).c_str(), 173, 49);
		_vm->waitMillis(100);
	}

	// The dialog ends at once, the text stays on the screen while Liz talks
	beginDialog("misc.txt");
	displayDialog(50, false, 0, false, nullptr, 0);
	endDialog();
	for (int i = 0; i < 10; ++i) {
		_vm->drawImageToScreen(kra00Gxl, "lstand1.pcx", 169, 49);
		_vm->waitMillis(100);
		_vm->drawImageToScreen(kra00Gxl, "lstand0.pcx", 169, 49);
		_vm->waitMillis(100);
	}

	WWSurface *frameSurface = new WWSurface(194, 132);
	for (int i = 9; i < 17; ++i) {
		// Each frame is built in a virtual: the background, Liz, then Thad (standing sprite 5) over her
		frameSurface->copyRectToSurface(*_backgroundSurface, 0, 0, Common::Rect(0, 0, 194, 132));
		_vm->drawImageToSurface(kra00Gxl, Common::String::format("lwalk%d.pcx", i).c_str(), frameSurface, 83, 40);
		frameSurface->drawSurfaceTransparent(_standingSprites[5], 110, 70);
		_vm->_screen->drawSurface(frameSurface, 0, 0);
		// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
		_vm->waitMillis(80);	// CHECKME: delay
	}
	delete frameSurface;
	delete kra00Gxl;

	_gameFlags1 &= ~0x800;
	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
	displayKeybdn();
	CursorMan.showMouse(true);
	_gameFlags1 |= 0x1000;
	_gameFlags1 |= 0x2000;
	_gameFlags1 |= 0x4000;
}

// "Meanwhile" at Rick's apartment (kfa02.gxl): a cop talks to Rick (misc.txt 91), then the shadow of George appears
void GameDarkHalf::cutsceneMeanwhileRick() {
	CursorMan.showMouse(false);
	GxlArchive *kfa02Gxl = new GxlArchive("kfa02");
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("meanwhil.xmi");
	_vm->drawImageToScreen(kfa02Gxl, "ricbkg.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 2);
	_vm->waitMillis(2000);

	WWSurface *copBody[2] = { kfa02Gxl->loadSurface("riccop1.pcx"), kfa02Gxl->loadSurface("riccop2.pcx") };
	WWSurface *copMouth[2] = { kfa02Gxl->loadSurface("rictk1.pcx"), kfa02Gxl->loadSurface("rictk2.pcx") };

	beginDialog("misc.txt");
	displayDialog(91, false, 0, false, nullptr, 0);
	for (int i = 0; i < 3; ++i) {
		_vm->_screen->drawSurface(copBody[0], 167, 67);
		_vm->waitMillis(200);
		for (int j = 0; j < 2; ++j) {
			_vm->_screen->drawSurface(copMouth[0], 178, 64);
			_vm->waitMillis(300);
			_vm->_screen->drawSurface(copMouth[1], 178, 64);
			_vm->waitMillis(300);
			_vm->_screen->drawSurface(copBody[1], 167, 67);
			_vm->waitMillis(300);
			_vm->_screen->drawSurface(copMouth[0], 178, 64);
			_vm->waitMillis(300);
			_vm->_screen->drawSurface(copMouth[1], 178, 64);
			_vm->waitMillis(300);
		}
	}
	_vm->waitMillis(2000);

	for (int i = 1; i <= 6; ++i) {
		_vm->drawImageToScreen(kfa02Gxl, Common::String::format("shadow%d.pcx", i).c_str(), 217, 100);
		_vm->waitMillis(100);
	}
	_vm->waitMillis(3000);

	for (int i = 0; i < 2; ++i) {
		delete copBody[i];
		delete copMouth[i];
	}
	endDialog();
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	delete kfa02Gxl;
	_vm->stopMusic();
	_vm->changeMusic("bg.xmi");
	CursorMan.showMouse(true);
}

// "Meanwhile" at Thad's house (kfa02.gxl): Liz wants to leave, but the cop won't let her (misc.txt 92 to 94)
void GameDarkHalf::cutsceneMeanwhileLiz() {
	CursorMan.showMouse(false);
	GxlArchive *kfa02Gxl = new GxlArchive("kfa02");
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("meanwhil.xmi");
	_vm->drawImageToScreen(kfa02Gxl, "lizbkg.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 2);
	_vm->waitMillis(2000);

	WWSurface *copBody[2] = { kfa02Gxl->loadSurface("lizcop1.pcx"), kfa02Gxl->loadSurface("lizcop2.pcx") };
	WWSurface *lizArm[2] = { kfa02Gxl->loadSurface("lizarm1.pcx"), kfa02Gxl->loadSurface("lizarm2.pcx") };
	WWSurface *copMouth[2] = { kfa02Gxl->loadSurface("coptk1.pcx"), kfa02Gxl->loadSurface("coptk2.pcx") };
	WWSurface *lizMouth[2] = { kfa02Gxl->loadSurface("liztk1.pcx"), kfa02Gxl->loadSurface("liztk2.pcx") };

	// The same animation is played for each line: the body (or arm) and the mouth of the one who talks
	auto talk = [&](WWSurface **body, int bodyX, int bodyY, WWSurface **mouth, int mouthX, int mouthY) {
		for (int i = 0; i < 3; ++i) {
			_vm->_screen->drawSurface(body[1], bodyX, bodyY);
			_vm->waitMillis(200);
			for (int j = 0; j < 2; ++j) {
				_vm->_screen->drawSurface(mouth[1], mouthX, mouthY);
				_vm->waitMillis(200);
				_vm->_screen->drawSurface(mouth[0], mouthX, mouthY);
				_vm->waitMillis(200);
				_vm->_screen->drawSurface(body[0], bodyX, bodyY);
				_vm->waitMillis(200);
				_vm->_screen->drawSurface(mouth[1], mouthX, mouthY);
				_vm->waitMillis(200);
				_vm->_screen->drawSurface(mouth[0], mouthX, mouthY);
				_vm->waitMillis(200);
			}
		}
		_vm->waitMillis(2000);
	};

	beginDialog("misc.txt");
	displayDialog(92, false, 0, false, nullptr, 0);
	talk(copBody, 168, 64, copMouth, 168, 54);
	displayDialog(93, false, 0, false, nullptr, 0);
	talk(lizArm, 148, 64, lizMouth, 145, 54);
	displayDialog(94, false, 0, false, nullptr, 0);
	talk(copBody, 168, 64, copMouth, 168, 54);

	for (int i = 0; i < 2; ++i) {
		delete copBody[i];
		delete lizArm[i];
		delete copMouth[i];
		delete lizMouth[i];
	}
	endDialog();
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	delete kfa02Gxl;
	_vm->stopMusic();
	_vm->changeMusic("bg.xmi");
	CursorMan.showMouse(true);
}

// First visit to Reggie's office: two series of three questions, which must all be asked
void GameDarkHalf::r5_talkToReggie() {
	static const int16 kChoices[6] = { 98, 99, 100, 106, 107, 108 };
	static const char *const kTalkSequence = "1a2b3c4a5b6a7b8a9c10b11a12b13a14c15b16a17b18a19b";
	int16 asked[3] = { 0, 0, 0 };

	CursorMan.showMouse(false);
	walkTo(125, 105);
	r5_reggieComesIn();
	beginDialog("misc.txt");
	displayDialog(95, false, 0, false, nullptr, 0);
	r5_animateReggieTalking(20, kTalkSequence);
	_vm->waitMillis(3000);
	displayDialog(96, true, 0, false, nullptr, 1);
	_vm->waitMillis(5000);
	displayDialog(97, false, 0, false, nullptr, 0);
	r5_animateReggieTalking(20, kTalkSequence);
	_vm->waitMillis(3000);

	while (!asked[0] || !asked[1] || !asked[2]) {
		displayDialog(98, false, 1, false, &kChoices[0], 0);
		const int choice = selectDialogChoice(&kChoices[0]);
		displayDialog(choice, false, 0, true, nullptr, 1);
		_vm->waitMillis(2000);
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r5_animateReggieTalking(20, kTalkSequence);
		_vm->waitMillis(6000);
		asked[choice - 98] = 1;
	}

	asked[0] = asked[1] = asked[2] = 0;
	displayDialog(104, false, 0, false, nullptr, 1);
	_vm->waitMillis(5000);
	displayDialog(105, true, 0, false, nullptr, 0);
	r5_animateReggieTalking(20, kTalkSequence);
	_vm->waitMillis(3000);

	while (!asked[0] || !asked[1] || !asked[2]) {
		displayDialog(106, false, 1, false, &kChoices[3], 0);
		const int choice = selectDialogChoice(&kChoices[3]);
		displayDialog(choice, false, 0, true, nullptr, 1);
		_vm->waitMillis(2000);
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r5_animateReggieTalking(20, kTalkSequence);
		_vm->waitMillis(6000);
		asked[choice - 106] = 1;
	}

	displayDialog(112, false, 0, false, nullptr, 0);
	r5_animateReggieTalking(20, kTalkSequence);
	_vm->waitMillis(5000);
	_gameFlags2 |= 0x8000;
	_gameFlags3 |= 4;
	endDialog();
	r5_reggieLeaves();
	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
	displayKeybdn();
	CursorMan.showMouse(true);
}

// Second visit to Reggie's office: closeup of Thad, two of the three questions must be asked.
// Then George calls, and Reggie gives Thad the disguise
void GameDarkHalf::r5_talkToReggieAgain() {
	static const int16 kChoices[3] = { 2, 3, 4 };
	static const char *const kTalkSequence = "1a2b3c4a5b6a7b8a9c10b11a12b13a14c15b16a17b18a19b";
	int16 asked[3] = { 0, 0, 0 };

	CursorMan.showMouse(false);
	walkTo(125, 105);
	r5_reggieComesIn();
	_gameFlags4 |= 0x80;
	beginDialog("misc2.txt");
	displayDialog(0, false, 0, false, nullptr, 0);
	r5_animateReggieTalking(8, kTalkSequence);
	_vm->waitMillis(4000);

	// The room area is saved, then closeup.pcx is displayed between two fades
	_vm->_screen->saveScreenshot();
	WWSurface *savedRoom = new WWSurface(320, 132);
	savedRoom->copyRectToSurface(*_vm->_screen->_screenCopy, 0, 0, Common::Rect(0, 0, 320, 132));
	GxlArchive *kra05Gxl = new GxlArchive("kra05");
	_vm->paletteFadeOut(0, 256, 8);
	_vm->_screen->clear(0);
	_vm->drawImageToScreen(kra05Gxl, "closeup.pcx", 0, 15);
	delete kra05Gxl;
	_vm->paletteFadeIn(0, 256, 8);
	_vm->waitMillis(3000);
	_vm->paletteFadeOut(0, 256, 8);
	_vm->_screen->drawSurface(savedRoom, 0, 0);
	delete savedRoom;
	// GRDRAWRECT(0, 132, 319, 199) with the fill color of the dialogs (black)
	_vm->_screen->fillRect(0, 132, 320, 200, 0);
	_vm->paletteFadeIn(0, 256, 8);

	displayDialog(1, false, 0, false, nullptr, 0);
	r5_animateReggieTalking(12, kTalkSequence);
	_vm->waitMillis(4000);

	while (asked[0] + asked[1] + asked[2] < 2) {
		displayDialog(2, false, 1, false, kChoices, 0);
		const int choice = selectDialogChoice(kChoices);
		displayDialog(choice, false, 0, true, nullptr, 1);
		_vm->waitMillis(2000);
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r5_animateReggieTalking(20, kTalkSequence);
		_vm->waitMillis(6000);
		if (choice != 4) {
			// The answers to the first two questions continue on a second screen
			displayDialog(choice + 6, false, 0, false, nullptr, 0);
			r5_animateReggieTalking(12, kTalkSequence);
			_vm->waitMillis(5000);
		}
		asked[choice - 2] = 1;
	}

	_gameFlags4 &= ~0x20;
	cutsceneMeanwhileLiz();
	r5_phoneRingsAtReggie();
	_gameFlags5 |= 0x80;
	r5_reggieGivesDisguise();
	endDialog();
	_gameFlags4 &= ~0x80;
	r5_reggieLeaves();
	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
	displayKeybdn();
	CursorMan.showMouse(true);
}

// Reggie's phone rings, it's George for Thad
void GameDarkHalf::r5_phoneRingsAtReggie() {
	static const char *const kPickUpPictures[3] = { "phone0.pcx", "phone1.pcx", "phone2.pcx" };
	static const char *const kHandOverPictures[2] = { "phone3.pcx", "phone4.pcx" };

	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
	_vm->playSound("tring.snd", true, 15000);
	beginDialog("misc2.txt");
	displayDialog(11, false, 0, false, nullptr, 0);
	GxlArchive *kra05Gxl = new GxlArchive("kra05");
	for (int i = 0; i < 3; ++i) {
		_vm->drawImageToScreen(kra05Gxl, kPickUpPictures[i], 137, 59, true);
		_vm->waitMillis(500);
	}
	displayDialog(12, false, 0, false, nullptr, 0);
	for (int i = 0; i < 6; ++i) {
		for (int j = 0; j < 2; ++j) {
			_vm->drawImageToScreen(kra05Gxl, kHandOverPictures[j], 137, 59, true);
			_vm->waitMillis(250);
		}
	}
	delete kra05Gxl;
	endDialog();
	phoneCallGeorgeAtReggies();
	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
}

// "You'd better take these, the cops are outside.": Reggie gives Thad the disguise. Liz and the ropes are put in room 0
void GameDarkHalf::r5_reggieGivesDisguise() {
	static const char *const kGivePictures[2] = { "givdis1.pcx", "givdis2.pcx" };

	_vm->waitMillis(1000);
	GxlArchive *kra05Gxl = new GxlArchive("kra05");
	_vm->drawImageToScreen(kra05Gxl, "givdis0.pcx", 132, 58, true);
	_vm->waitMillis(1000);
	beginDialog("misc2.txt");
	displayDialog(10, false, 0, false, nullptr, 0);
	endDialog();
	for (int i = 0; i < 6; ++i) {
		for (int j = 0; j < 2; ++j) {
			_vm->drawImageToScreen(kra05Gxl, kGivePictures[j], 132, 58, true);
			_vm->waitMillis(500);
		}
	}
	delete kra05Gxl;

	_gameFlags0 &= ~2;
	moveObjectToRoom(kObjR00Ropes, 0);
	moveObjectToRoom(kObjR00Liz, 0);
	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
	_inventoryItems[kItemDisguise].locationId = -1;
}

// Reggie enters his office: regcom0.pcx to regcom9.pcx
void GameDarkHalf::r5_reggieComesIn() {
	static const char *const kComeInPictures[10] = {
		"regcom0.pcx", "regcom1.pcx", "regcom2.pcx", "regcom3.pcx", "regcom4.pcx",
		"regcom5.pcx", "regcom6.pcx", "regcom7.pcx", "regcom8.pcx", "regcom9.pcx"
	};

	GxlArchive *kra05Gxl = new GxlArchive("kra05");
	CursorMan.showMouse(false);
	for (int i = 0; i < 10; ++i) {
		_vm->drawImageToScreen(kra05Gxl, kComeInPictures[i], 149, 55, true);
		_vm->waitMillis(150);
	}
	CursorMan.showMouse(true);
	delete kra05Gxl;
}

// Reggie leaves his office: reggo0.pcx to reggo7.pcx
void GameDarkHalf::r5_reggieLeaves() {
	static const char *const kLeavePictures[8] = {
		"reggo0.pcx", "reggo1.pcx", "reggo2.pcx", "reggo3.pcx", "reggo4.pcx", "reggo5.pcx", "reggo6.pcx", "reggo7.pcx"
	};

	GxlArchive *kra05Gxl = new GxlArchive("kra05");
	CursorMan.showMouse(false);
	for (int i = 0; i < 8; ++i) {
		_vm->drawImageToScreen(kra05Gxl, kLeavePictures[i], 149, 55, true);
		_vm->waitMillis(150);
	}
	CursorMan.showMouse(true);
	delete kra05Gxl;
}

void GameDarkHalf::r5_animateReggieTalking(int duration, const char *sequence) {
	static const char *const kReggiePictures[3] = { "regstd.pcx", "regtlk.pcx", "regges.pcx" };
	playLipSyncAnimation("kra05", kReggiePictures, 3, 149, 55, duration, sequence);
}

// The doctor: the conversation goes on until Thad asks about the surgery, then the doctor leaves to get the files
void GameDarkHalf::r27_talkToDoctor() {
	static const int16 kChoices[3] = { 62, 63, 64 };
	static const char *const kTalkSequence = "1b2a3b4a5c6b7a8b9a10b11a12b13a14c15b16a17b18a";

	CursorMan.showMouse(false);
	walkTo(235, 115);
	displayCharacterSpriteAction(2, 0);
	beginDialog("misc2.txt");
	displayDialog(61, false, 0, false, nullptr, 0);
	r27_animateDoctorTalking(20, kTalkSequence);
	_vm->waitMillis(3000);

	// Possible original bug: the choice is tested before the first question, without being initialized
	int choice = 0;
	while (choice != 62) {
		displayDialog(62, false, 1, false, kChoices, 0);
		choice = selectDialogChoice(kChoices);
		displayDialog(choice, false, 0, true, nullptr, 1);
		_vm->waitMillis(2000);
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r27_animateDoctorTalking(20, kTalkSequence);
		_vm->waitMillis(6000);
	}

	displayDialog(68, false, 0, false, nullptr, 0);
	r27_animateDoctorTalking(20, kTalkSequence);
	_vm->waitMillis(5000);
	displayDialog(69, true, 0, false, nullptr, 0);
	_vm->waitMillis(3000);
	endDialog();
	r27_doctorLeaves();
	_gameFlags3 &= 0x7FFF;
	_gameFlags4 &= ~1;
	refreshBackground(_roomNumber, _thadX, _thadY, 2, false);
	displayKeybdn();
	CursorMan.showMouse(true);
}

void GameDarkHalf::r27_animateDoctorTalking(int duration, const char *sequence) {
	static const char *const kDoctorPictures[3] = { "docstd.pcx", "doctlk.pcx", "docges.pcx" };
	// Original bug: the archive is never closed
	playLipSyncAnimation("kra27", kDoctorPictures, 3, 162, 64, duration, sequence);
}

// The doctor walks away to get the files: docwalk0.pcx to docwalk5.pcx
void GameDarkHalf::r27_doctorLeaves() {
	static const char *const kWalkPictures[6] = { "docwalk0.pcx", "docwalk1.pcx", "docwalk2.pcx", "docwalk3.pcx", "docwalk4.pcx", "docwalk5.pcx" };

	GxlArchive *kra27Gxl = new GxlArchive("kra27");
	CursorMan.showMouse(false);
	// Original bug: the loop displays 10 frames, but the array only contains 6 names.
	// The last 4 names are read in the stack (in the archive structure), so nothing valid is displayed.
	for (int i = 0; i < 10; ++i) {
		if (i < 6)
			_vm->drawImageToScreen(kra27Gxl, kWalkPictures[i], 160, 56, true);
		_vm->waitMillis(150);
	}
	CursorMan.showMouse(true);
	delete kra27Gxl;
}

int GameDarkHalf::loadStaticRoomObjects(GxlArchive *roomGxl) {
	// Changes depending on the game state. As in the original, they're done in the table and are permanent
	if (_roomNumber == 14 && (_gameFlags6 & 0x4000)) {
		// The car is hidden
		_staticRoomObjects[14][1].width = 0;
	}
	if (_roomNumber == 3 && (_gameFlags4 & 0x400)) {
		StaticRoomObject &chair = _staticRoomObjects[3][1];
		chair.name = "gchairpc";
		chair.width = 25;
		chair.height = 35;
		chair.x = 149;
		chair.y = 92;
	}
	if (_roomNumber == 1)
		_staticRoomObjects[1][0].name = (_gameFlags1 & 0x4000) ? "lizbed" : "bed";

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
		event.flags |= kInputLeftClick;
		if (_isInDialog) {
			// Click on the highlighted choice.
			// Possible original bug: the original then overwrites the position with the values of the other case
			event.x = 10;
			if (_dialogHighlightedChoice == 1)
				event.y = 140;
			else if (_dialogHighlightedChoice == 2)
				event.y = 164;
			else if (_dialogHighlightedChoice == 3)
				event.y = 188;
		}
		return;
	case Common::KEYCODE_TAB:
		// In a dialog, Tab highlights the next choice
		if (_isInDialog) {
			const int choice = _dialogHighlightedChoice % 3 + 1;
			highlightDialogChoice(choice);
			_dialogHighlightedChoice = choice;
			return;
		}
		event.key = keyState.ascii;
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

		if ((_hoverVerb == kVerbGiveTo || _hoverVerb == kVerbUse) && !_isInventoryOpen)
			toggleInventory();

		if (_hoverVerb == kVerbTravelTo) {
			if (!(_gameFlags3 & 0x800)) {
				guess_townMap();
			} else {
				clearWholeTextArea();
				displayText(1127);
			}
		} else if (_hoverVerb == kVerbMenu) {
			gameMenu();
		} else if (_hoverVerb == kVerbToggleMusic) {
			toggleMusic();
		} else if (_hoverVerb == kVerbToggleSound) {
			toggleSound();
		} else if (_hoverVerb == kVerbInv) {
			toggleInventory();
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

	// Close-up screens: the arrow at (283,99)-(315,128) goes back to the room.
	// As in the original, _roomNumber is changed before refreshBackground, so the previous room is the room itself.
	if (y <= 98 || y >= 129 || x <= 282 || x >= 316)
		return;

	if (_roomNumber == 32) {
		_roomNumber = 27;
	} else if (_roomNumber == 31) {
		_roomNumber = 18;
	} else if (_roomNumber == 30) {
		_roomNumber = 7;
		_thadDirection = 1;
	}

	if (_roomNumber == 27 && (_gameFlags4 & 4)) {
		cutsceneMeanwhileDoctor();
		r27_georgeDrivesAway();
		CursorMan.showMouse(false);
		refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
		displayKeybdn();
		CursorMan.showMouse(true);
		return;
	}

	if (_roomNumber == 7 && !(_gameFlags3 & 2))
		cutscene_meanwhileHomer();
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
}

// Sets _hotspotTextId and _hotspotName from the object under the mouse
void GameDarkHalf::findHotspotAtMouse(int x, int y) {
	// Inventory icons: 12 per row, 26x20 pixels, only for "look at", "open", "use" and "give"
	if (_isInventoryOpen && y < _inventoryBottomY && x < 312
		&& (_verbNumber == kVerbLook || _verbNumber == kVerbUse || _verbNumber == kVerbGiveTo || _verbNumber == kVerbOpen)) {
		const int slot = (y / 20) * 12 + x / 26;
		// Possible improvement compared to the original: the slot is checked against the size of the table
		if (slot < kInventoryItemsCount && _inventorySlots[slot] != -1) {
			const int item = _inventorySlots[slot];
			_hotspotTextId = -(item + 2);

			if (_verbNumber == kVerbOpen) {
				// Only the camera, the wad of tissue and the first aid kit can be opened
				if (item != kItemCamera && item != kItemWadOfTissue && item != kItemFirstAidKit) {
					_hotspotTextId = -1;
					_hotspotName.clear();
					return;
				}
			} else if (_verbNumber == kVerbUse && _isSecondObjectMode) {
				// Only the items which can be combined with the first object are named.
				// Otherwise the name is cleared, but _hotspotTextId is kept (as in the original)
				const bool isCombination =
					(item == kItemPistol && _firstObjectId == -(kItemPillow + 2))
					|| (item == kItemCigaretteButts && _firstObjectId == -(kItemCigaretteLighter + 2))
					|| (item == kItemBlankPieceOfPaper && _firstObjectId == -(kItemPencil + 2))
					|| (item == kItemCamera && _firstObjectId == -(kItemNewFilm + 2))
					|| (item == kItemBloodyWhiskeyBottle && _firstObjectId == -(kItemGauze + 2))
					|| (item == kItemBottleWithWick && _firstObjectId == -(kItemCigaretteLighter + 2));
				if (!isCombination) {
					_hotspotName.clear();
					return;
				}
			}

			_hotspotName = _inventoryItems[item].name;
			return;
		}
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

// The game menu (menu.pcx, kua00.gxl): 1 save, 2 load, 3 quit, 4 back to the game.
// The option under the mouse is highlighted (opt1.pcx to opt4.pcx). Not available once the ending has started.
void GameDarkHalf::gameMenu() {
	static const int kOptionY[4] = { 30, 53, 76, 99 };

	if (_gameFlags4 & 0x4000)
		return;

	if (_roomNumber == 7)
		freeAnimationVirtuals(2);
	else if (_roomNumber == 2)
		freeAnimationVirtuals(3);

	CursorMan.showMouse(false);
	// The thumbnail of a savegame shows the room, without the menu
	_vm->_screen->saveScreenshot();
	_menuScreenCopy = new Graphics::Surface();
	_menuScreenCopy->copyFrom(*_vm->_screen->_screenCopy);
	WWSurface *menuSurface = _kua00Gxl->loadSurface("menu.pcx");
	WWSurface *optionSurfaces[4];
	for (int i = 0; i < 4; ++i)
		optionSurfaces[i] = _kua00Gxl->loadSurface(Common::String::format("opt%d.pcx", i + 1).c_str());

	_vm->_screen->drawSurface(menuSurface, 96, 18);
	_vm->_screen->drawSurface(optionSurfaces[3], 114, kOptionY[3]);
	// The mouse is kept in the menu (96, 18) - (206, 115)
	g_system->warpMouse(150, 102);
	CursorMan.showMouse(true);

	int highlightedOption = 3;
	int selectedKey = 0;
	while (!(selectedKey >= '1' && selectedKey <= '4') && !_vm->shouldQuit()) {
		InputEvent event;
		if (!pollInput(event)) {
			g_system->updateScreen();
			g_system->delayMillis(10);
			continue;
		}

		if (event.x < 96 || event.x > 206 || event.y < 18 || event.y > 115) {
			event.x = CLIP(event.x, 96, 206);
			event.y = CLIP(event.y, 18, 115);
			g_system->warpMouse(event.x, event.y);
		}

		if (event.key > '0' && event.key < '5') {
			selectedKey = event.key;
			break;
		}

		int option;
		if (event.y < 43)
			option = 0;
		else if (event.y < 67)
			option = 1;
		else if (event.y < 90)
			option = 2;
		else
			option = 3;

		if (event.flags & kInputLeftClick) {
			selectedKey = '1' + option;
		} else if (option != highlightedOption) {
			CursorMan.showMouse(false);
			_vm->_screen->drawSurface(menuSurface, 96, 18);
			_vm->_screen->drawSurface(optionSurfaces[option], 114, kOptionY[option]);
			CursorMan.showMouse(true);
			highlightedOption = option;
		}
	}

	delete menuSurface;
	for (int i = 0; i < 4; ++i)
		delete optionSurfaces[i];
	if (_vm->shouldQuit()) {
		_menuScreenCopy->free();
		delete _menuScreenCopy;
		_menuScreenCopy = nullptr;
		return;
	}

	switch (selectedKey) {
	case '1':
		if (_vm->_useOriginalSaveLoad) {
			saveLoadMenu(false);
		} else {
			// The room is displayed again before the ScummVM dialog
			_vm->_screen->drawSurface(_menuScreenCopy, 0, 0);
			// Engine::saveGameDialog checks canSaveGameStateCurrently
			_isSaveLoadAllowed = true;
			_vm->saveGameDialog();
			_isSaveLoadAllowed = false;
		}
		redrawRoomOrCloseup();
		displayKeybdn();
		_verbNumber = -1;
		break;
	case '2':
		if (_vm->_useOriginalSaveLoad) {
			saveLoadMenu(true);
		} else {
			_vm->_screen->drawSurface(_menuScreenCopy, 0, 0);
			_isSaveLoadAllowed = true;
			_vm->loadGameDialog();
			_isSaveLoadAllowed = false;
		}
		_isRoomRefreshPending = false;
		if (_roomNumber != 30 && _roomNumber != 31 && _roomNumber != 32)
			refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
		else
			redrawRoomOrCloseup();
		_verbNumber = -1;
		_textLine = 0;
		displayKeybdn();
		break;
	case '3':
		_vm->quitGame();
		break;
	case '4':
	default:
		// r4_loadAnimation is empty
		if (_roomNumber == 7 && !(_gameFlags0 & 0x10))
			r7_loadDiggerAnimation();
		else if (_roomNumber == 2)
			r2_loadBartenderAnimation();
		redrawRoomOrCloseup();
		_verbNumber = -1;
		_textLine = 0;
		clearWholeTextArea();
		break;
	}

	_menuScreenCopy->free();
	delete _menuScreenCopy;
	_menuScreenCopy = nullptr;
}

// Not a function of the original: after the menu, Thad is displayed again in the room, or the close-up is displayed again
void GameDarkHalf::redrawRoomOrCloseup() {
	if (_roomNumber == 30)
		drawCloseup_shedInterior(1);
	else if (_roomNumber == 31)
		r31_displayTruckCloseup(1);
	else if (_roomNumber == 32)
		// Original bug: called without its argument (see r27 search)
		r32_displayDrawerCloseup(0);	// CHECKME
	else
		displayCharacterSpriteAction(_thadDirection, 0);
}

} // End of namespace DarkHalf
} // End of namespace WW
