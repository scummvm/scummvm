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

#include "graphics/cursorman.h"

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/gxlarchive.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// The inventory items have a negative hotspot text id: -(item + 2)
static int inventoryHotspotId(int item) {
	return -(item + 2);
}

// Called when a verb is applied to an object: walks to it, then handles the inventory items and the room handlers
void GameDarkHalf::handleVerb() {
	if (_verbNumber == 0 && handleLookCloseup())
		return;

	// The phone rings in the living room and the bedroom: nothing can be done but answering it
	if ((_roomNumber == 0 || _roomNumber == 1) && (_gameFlags2 & 1) && _hotspotTextId != kObjR00Telephone) {
		phoneRings();
		return;
	}

	// Same in Rick's office
	if (_roomNumber == 26 && (_gameFlags3 & 0x4000) && _hotspotTextId != kObjR26Telephone) {
		phoneRings();
		return;
	}

	// Look at an inventory item: the descriptions start at 1000 in response.txt
	if (_hotspotTextId < 0 && _verbNumber == 0) {
		if (_hotspotTextId == inventoryHotspotId(kItemMoney)) {
			// Money: depends on the amount left
			if (_moneyAmount == 6)
				displayText(1004);
			else if (_moneyAmount == 9)
				displayText(1041);
			else if (_moneyAmount == 15)
				displayText(1042);
			else if (_moneyAmount == 3)
				displayText(1115);
		} else if (_hotspotTextId == inventoryHotspotId(kItemQuarters)) {
			if (_quarterCount == 3)
				displayText(1001);
			else if (_quarterCount == 2)
				displayText(1080);
			else
				displayText(1081);
		} else if (_hotspotTextId == inventoryHotspotId(kItemPistol) && (_gameFlags1 & 0x10)) {
			displayText(1187);
		} else {
			displayText(998 - _hotspotTextId);
		}
		_hotspotTextId = -1;
		return;
	}

	// Rooms 30 to 32 are close-ups: Thad doesn't walk
	if (_hotspotTextId >= 0 && _roomNumber != 30 && _roomNumber != 31 && _roomNumber != 32) {
		if (walkTo(_hotspotWalkX, _hotspotWalkY))
			displayCharacterSpriteAction(_hotspotDirection, 0);
	}

	if (_hotspotTextId == inventoryHotspotId(kItemCamera) && _verbNumber == kVerbOpen) {
		// Open the camera: the film is inside
		if (_gameFlags2 & 0x100) {
			displayText(1116);
		} else if (_gameFlags0 & 0x800) {
			displayText(1068);
		} else {
			displayText(1067);
			_gameFlags0 |= 0x800;
			_hotspotTextId = -1;
			_inventoryItems[kItemFilm].locationId = -1;
			_isInventoryOpen = false;
			toggleInventory();
		}
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(kItemFirstAidKit) && _verbNumber == kVerbOpen) {
		// Open the first aid kit: the gauze is inside
		if (_gameFlags7 & 0x800) {
			displayText(1134);
		} else {
			displayText(1135);
			_gameFlags7 |= 0x800;
			_hotspotTextId = -1;
			_inventoryItems[kItemGauze].locationId = -1;
			_isInventoryOpen = false;
			toggleInventory();
		}
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(kItemCamera) && _isSecondObjectMode && _firstObjectId == inventoryHotspotId(kItemNewFilm) && _verbNumber == kVerbUse) {
		displayText(1110);
		_gameFlags2 |= 0x100;
		_inventoryItems[kItemNewFilm].locationId = -2;
		toggleInventory();
		toggleInventory();
		// Original bug (fixed): the original returns here without clearing the "use X with Y" mode, as the end of
		// handleVerb does. The film stayed selected, so the next click became "use new film on <object>"
		_isSecondObjectMode = false;
		_hotspotTextId = -1;
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(kItemBloodyWhiskeyBottle) && _isSecondObjectMode && _firstObjectId == inventoryHotspotId(kItemGauze) && _verbNumber == kVerbUse) {
		// Use the gauze with the bloody whiskey bottle: bottle with wick
		displayText(1065);
		_inventoryItems[kItemGauze].locationId = -2;
		_inventoryItems[kItemBloodyWhiskeyBottle].locationId = -2;
		_inventoryItems[kItemBottleWithWick].locationId = -1;
		toggleInventory();
		toggleInventory();
		// Original bug (fixed): the "use X with Y" mode isn't cleared in the original (see the camera above)
		_isSecondObjectMode = false;
		_hotspotTextId = -1;
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(kItemBottleWithWick) && _isSecondObjectMode && _firstObjectId == inventoryHotspotId(kItemCigaretteLighter) && _verbNumber == kVerbUse) {
		// Use the cigarette lighter with the bottle with wick: molotov cocktail
		displayText(1029);
		_inventoryItems[kItemBottleWithWick].locationId = -2;
		_inventoryItems[kItemMolotovCocktail].locationId = -1;
		toggleInventory();
		toggleInventory();
		// Original bug (fixed): the "use X with Y" mode isn't cleared in the original (see the camera above)
		_isSecondObjectMode = false;
		_hotspotTextId = -1;
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(kItemWadOfTissue) && _verbNumber == kVerbOpen) {
		// Open the wad of tissue: tissue with eyeball
		displayText(1099);
		_hotspotTextId = -1;
		_inventoryItems[kItemTissueWithEyeball].locationId = -1;
		_inventoryItems[kItemWadOfTissue].locationId = -2;
		_isInventoryOpen = false;
		toggleInventory();
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(kItemCleanShirt) && _verbNumber == kVerbUse) {
		if (_gameFlags1 & 0x8000) {
			displayText(1095);
			_hotspotTextId = -1;
			_gameFlags1 &= ~0x8000;
			_inventoryItems[kItemCleanShirt].locationId = -2;
		} else {
			displayText(1096);
		}
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(kItemBirdWhistle) && _verbNumber == kVerbUse) {
		displayText(1108);
		return;
	}

	if (_verbNumber == 0 && _hotspotTextId == kObjR26Book) {
		r26_lookAtBook();
		return;
	}

	switch (_roomNumber) {
	case 0:
		r0_handleVerb();
		break;
	case 1:
		r1_handleVerb();
		break;
	case 2:
		r2_handleVerb();
		break;
	case 3:
		r3_handleVerb();
		break;
	case 4:
	case 24:
	case 25:
		r4_r24_r25_handleVerb();
		break;
	case 5:
	case 8:
		r5_r8_handleVerb();
		break;
	case 6:
	case 7:
	case 30:
		r6_r7_r30_handleVerb();
		break;
	case 9:
		r9_handleVerb();
		break;
	case 10:
	case 11:
	case 17:
	case 18:
		r10_r11_r17_r18_handleVerb();
		break;
	case 12:
	case 19:
		r12_r19_handleVerb();
		break;
	case 13:
		r13_handleVerb();
		break;
	case 14:
	case 22:
	case 23:
		r14_r22_r23_handleVerb();
		break;
	case 15:
	case 27:
		r15_r27_handleVerb();
		break;
	case 16:
		r16_handleVerb();
		break;
	case 20:
		r20_handleVerb();
		break;
	case 21:
		r21_handleVerb();
		break;
	case 26:
	case 28:
		r26_r28_handleVerb();
		break;
	case 31:
		r31_handleVerb();
		break;
	case 32:
		r32_handleVerb();
		break;
	default:
		break;
	}

	_isSecondObjectMode = false;
	_hotspotTextId = -1;

	if (guess_copsCatchPending) {
		r0_copsCatchThadSneakingOut();
		guess_copsCatchPending = false;
	}

	if (_gameFlags3 & 0x2000)
		guess_copsCatchPending = true;
}

// Look at some objects: a close-up is displayed instead of the description. Returns true when the object was handled.
bool GameDarkHalf::handleLookCloseup() {
	const char *filename = nullptr;
	bool fullScreen = false;

	switch (_hotspotTextId) {
	case kObjR00Liz:
		fullScreen = true;
		filename = "bigliz.pcx";
		break;
	case kObjR04Picture:
		walkTo(295, 105);
		displayCharacterSpriteAction(4, 0);
		fullScreen = true;
		filename = "wedphoto.pcx";
		break;
	case -(kItemPictureOfKiller + 2):
		fullScreen = true;
		filename = "picture.pcx";
		break;
	case -(kItemBook + 2):
		fullScreen = true;
		filename = "book.pcx";
		break;
	case -(kItemNoteFromLiz + 2):
		filename = "liznote.pcx";
		break;
	case -(kItemNoteFromGeorge + 2):
		filename = "gnote.pcx";
		break;
	case -(kItemNotes + 2):
		filename = "cnotes.pcx";
		break;
	case -(kItemPaperWithMessage + 2):
		CursorMan.showMouse(false);
		if (_gameFlags5 & 0x10)
			displayTrancePaper3(false);
		else if (_gameFlags5 & 8)
			displayTrancePaper2(false);
		else
			displayTrancePaper1(false);
		CursorMan.showMouse(true);
		return true;
	default:
		return false;
	}

	if (fullScreen)
		displayFullScreenCloseup(filename, 15, 0);
	else
		displayCloseupPicture(filename);
	return true;
}

// Full screen close-up of kua04.gxl, between two fades, then the room is displayed again
void GameDarkHalf::displayFullScreenCloseup(const char *filename, int x, int y) {
	CursorMan.showMouse(false);
	_vm->paletteFadeOut(0, 256, 8);
	_vm->_screen->clear(0);
	// Original bug: the library is never closed
	GxlArchive *kua04Gxl = new GxlArchive("kua04");
	_vm->drawImageToScreen(kua04Gxl, filename, x, y);
	delete kua04Gxl;
	_vm->paletteFadeIn(0, 256, 8);
	_vm->waitMillis(5000);
	_hotspotTextId = -1;
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
	CursorMan.showMouse(true);
}

// Opens the inventory: the icons of the items Thad carries (location -1) are drawn over the top of the room, 12 per row.
// Closes it: the room (or the close-up) is redrawn.
void GameDarkHalf::toggleInventory() {
	CursorMan.showMouse(false);

	if (!_isInventoryOpen) {
		for (int i = 0; i < kInventoryItemsCount; ++i)
			_inventorySlots[i] = -1;

		GxlArchive *kua01Gxl = new GxlArchive("kua01");
		int x = 0;
		int y = 0;
		int slot = 0;
		_inventoryBottomY = 20;
		for (int i = 0; i < kInventoryItemsCount; ++i) {
			if (_inventoryItems[i].locationId != -1)
				continue;

			_vm->drawImageToScreen(kua01Gxl, _inventoryItems[i].iconName.c_str(), x, y);
			x += 26;
			if (x > 300) {
				// Original quirk: with exactly 12, 24 or 36 items, the bottom of the inventory is a row too low
				x = 0;
				_inventoryBottomY += 20;
				y += 20;
			}
			_inventorySlots[slot++] = i;
		}
		delete kua01Gxl;
		_isInventoryOpen = true;
	} else {
		if (_roomNumber != 30 && _roomNumber != 31 && _roomNumber != 32)
			refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
		else if (_roomNumber == 30)
			drawCloseup_shedInterior(1);
		else if (_roomNumber == 31)
			r31_displayTruckCloseup(1);
		else if (_roomNumber == 32)
			// Original bug: called without its argument (see r27 search)
			r32_displayDrawerCloseup(0);	// CHECKME
		_isInventoryOpen = false;
	}

	CursorMan.showMouse(true);
}

// After the third interrogation, a cop checks on Thad after his next action (bit 0x2000 of _gameFlags3).
// If Thad is at the left exit, he sneaks out while the cop walks in. Otherwise, the cop catches him and leaves.
void GameDarkHalf::r0_copsCatchThadSneakingOut() {
	CursorMan.showMouse(false);
	WWSurface *frameSurface = new WWSurface(107, 87);
	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	_gameFlags3 &= ~0x2000;

	// Each frame is built in a virtual: the background, the cop, Thad (standing sprite), then the static objects
	auto drawFrame = [&](const char *filename) {
		frameSurface->copyRectToSurface(*_backgroundSurface, 0, 0, Common::Rect(0, 0, 107, 87));
		_vm->drawImageToSurface(kra00Gxl, filename, frameSurface, 59, 39);
		frameSurface->drawSurfaceTransparent(_standingSprites[_thadDirection], _thadX - 25, _thadY - 50);
		drawStaticRoomObjects(frameSurface);
		_vm->_screen->drawSurface(frameSurface, 0, 0);
		// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
		_vm->waitMillis(80);	// CHECKME: delay
	};

	for (int i = 0; i < 3; ++i)
		drawFrame(Common::String::format("c2walk%d.pcx", i).c_str());

	if (_thadY == 105 && (_thadX == 5 || _thadX == 15)) {
		_vm->waitMillis(2000);
		for (int i = 3; i < 8; ++i)
			drawFrame(Common::String::format("c2walk%d.pcx", i).c_str());
		refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
		_gameFlags3 &= ~0x800;
		guess_townMapLocations[1] = 1;
		guess_townMapLocations[0] = 1;
		guess_townMapLocations[2] = 1;
		guess_townMapLocations[4] = 1;
		_gameFlags3 |= 0x4000;
	} else {
		// The dialog ends at once, the text stays on the screen while the cop talks
		beginDialog("misc.txt");
		displayDialog(119, false, 0, false, nullptr, 0);
		endDialog();
		for (int i = 0; i < 10; ++i) {
			drawFrame("c2talk.pcx");
			drawFrame("c2walk2.pcx");
		}
		_vm->waitMillis(3000);
		for (int i = 0; i < 4; ++i)
			drawFrame(Common::String::format("c2walko%d.pcx", i).c_str());
		refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
		displayKeybdn();
	}

	delete kra00Gxl;
	delete frameSurface;
	CursorMan.showMouse(true);
}

// Also called by refreshBackground when entering rooms 0, 1 and 26 while the phone rings
void GameDarkHalf::phoneRings() {
	_vm->playSound("tring.snd", true, 15000);
	beginDialog("misc.txt");
	CursorMan.showMouse(false);
	displayDialog(66, false, 0, false, nullptr, 0);
	_vm->waitMillis(2000);

	if (_chapter == 3)
		displayDialog(67, true, 0, false, nullptr, 1);
	else if (_gameFlags3 & 0x200)
		displayDialog(118, true, 0, false, nullptr, 1);
	else if (_gameFlags3 & 0x4000)
		displayDialog(121, true, 0, false, nullptr, 1);

	_vm->waitMillis(2000);
	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

void GameDarkHalf::r26_lookAtBook() {
	CursorMan.showMouse(false);
	beginDialog("misc.txt");
	displayDialog(122, false, 0, false, nullptr, 0);
	_vm->waitMillis(4000);
	displayDialog(120, false, 0, false, nullptr, 0);
	_vm->waitMillis(8000);
	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
	_hotspotTextId = -1;
}

void GameDarkHalf::r6_r7_r30_handleVerb() {
	if (_roomNumber == 6) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR06Shed) {
				r6_scrollToRoom7();
			} else if (_hotspotTextId == kObjR06Road) {
				if (!(_gameFlags3 & 2))
					cutscene_meanwhileHomer();
				refreshBackground(9, 15, 125, 4, true);
			}
			break;
		case kVerbPush:
		case kVerbPull:
			displayText(1141);
			break;
		case kVerbPickUp:
			displayText(1048);
			break;
		case kVerbSearch:
			displayText(1051);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 7) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbTalkTo:
			if (_hotspotTextId == kObjR07Digger)
				r7_talkToDigger();
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR07Cemetery)
				r7_scrollToRoom6();
			else if (_hotspotTextId == kObjR07ShedDoor && (_gameFlags0 & 4))
				drawCloseup_shedInterior(0);
			break;
		case kVerbOpen:
			if (_gameFlags0 & 0x10)
				r7_openCloseShedDoor(true);
			else
				displayText(1062);
			break;
		case kVerbClose:
			r7_openCloseShedDoor(false);
			break;
		case kVerbPush:
		case kVerbPull:
			if (_hotspotTextId == kObjR07Gravestone)
				displayText(1141);
			else if (_hotspotTextId == kObjR07Digger)
				displayText(1142);
			else
				displayText(1140);
			break;
		case kVerbSearch:
			displayText(1143);
			break;
		case kVerbPickUp:
			displayText(1048);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 30) {
		if (_verbNumber == kVerbLook) {
			displayText(_hotspotTextId);
		} else if (_verbNumber == kVerbUse) {
			displayText(1061);
		} else if (_verbNumber == kVerbPickUp) {
			if (_hotspotTextId == kObjR30Rope)
				r30_pickUpRopeOrFlashlight(true);
			else if (_hotspotTextId == kObjR30Flashlight)
				r30_pickUpRopeOrFlashlight(false);
			else
				displayText(1060);
		}
	}
}

void GameDarkHalf::r7_openCloseShedDoor(bool open) {
	if ((_gameFlags0 & 4) && open) {
		displayText(1053);
		return;
	}
	if (!(_gameFlags0 & 4) && !open) {
		displayText(1054);
		return;
	}

	displayCharacterSpriteAction(0, 5);
	if (open)
		_gameFlags0 |= 4;
	else
		_gameFlags0 &= ~4;
	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
	displayText(1065);
}

// Talk to Digger. The third choice makes him walk to the shed and remove the lock.
void GameDarkHalf::r7_talkToDigger() {
	static const int16 kChoices[3] = { 15, 16, 17 };

	CursorMan.showMouse(false);
	beginDialog("misc2.txt");
	_vm->_screen->fillRect(0, 132, 320, 200, 0);
	displayDialog(kChoices[0], false, 1, false, kChoices, 1);
	const int choice = selectDialogChoice(kChoices);
	displayDialog(choice, false, 0, true, nullptr, 1);
	_vm->waitMillis(3000);

	if (choice != 17) {
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		_vm->waitMillis(4000);
		displayKeybdn();
		endDialog();
		CursorMan.showMouse(true);
		return;
	}

	freeAnimationVirtuals(2);
	GxlArchive *kra07Gxl = new GxlArchive("kra07");

	// Digger walks to the shed: dwalk0.pcx to dwalk3.pcx, he talks, then dwalk4.pcx to dwalk15.pcx
	for (int i = 0; i < 4; ++i) {
		r7_displayDiggerWalking(kra07Gxl, i);
	}
	displayDialog(20, true, 0, false, nullptr, 0);
	_vm->waitMillis(4000);
	for (int i = 4; i < 16; ++i) {
		r7_displayDiggerWalking(kra07Gxl, i);
	}

	// He removes the lock
	for (int i = 0; i < 10; ++i) {
		_vm->drawImageToScreen(kra07Gxl, "digstd0.pcx", 286, 80);
		_vm->waitMillis(100);
		_vm->drawImageToScreen(kra07Gxl, "digstd1.pcx", 286, 80);
		_vm->waitMillis(100);
	}
	_vm->drawImageToScreen(kra07Gxl, "digstd2.pcx", 286, 80);
	displayDialog(22, false, 0, false, nullptr, 0);
	_vm->waitMillis(4000);
	_vm->drawImageToScreen(kra07Gxl, "digstd3.pcx", 286, 80);
	// Possible improvement compared to the original: there's no delay in the original, digstd3.pcx stays visible
	// during the time taken by refreshBackground to load the room from the disk, about a second
	_vm->waitMillis(900);	// CHECKME: delay
	delete kra07Gxl;

	_gameFlags0 |= 0x10;
	moveObjectToNowhere(kObjR07Digger);
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// A picture of Digger walking, displayed at (169,71) and cut at the bottom of the room (y = 131).
// Not a function of the original: the code is repeated in the two loops of r7_talkToDigger.
void GameDarkHalf::r7_displayDiggerWalking(GxlArchive *kra07Gxl, int frame) {
	WWSurface *frameSurface = new WWSurface(151, 61);
	_vm->drawImageToSurface(kra07Gxl, Common::String::format("dwalk%d.pcx", frame).c_str(), frameSurface, 0, 0);
	const Graphics::Surface part = frameSurface->getSubArea(Common::Rect(0, 0, 151, 132 - 71));
	_vm->_screen->drawSurface(&part, 169, 71);
	delete frameSurface;
	// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
	_vm->waitMillis(80);	// CHECKME: delay
}

void GameDarkHalf::r30_pickUpRopeOrFlashlight(bool isRope) {
	GxlArchive *kra07Gxl = new GxlArchive("kra07");
	displayText(1065);
	CursorMan.showMouse(false);

	if (isRope) {
		drawRoomImage(kra07Gxl, "ropespot.pcx", 80, 45);
		_inventoryItems[kItemRope].locationId = -1;
		moveObjectToRoom(kObjR30Rope, -1);
	} else {
		drawRoomImage(kra07Gxl, "litespot.pcx", 191, 40);
		_inventoryItems[kItemFlashlight].locationId = -1;
		moveObjectToRoom(kObjR30Flashlight, -1);
	}

	displayBackground();
	CursorMan.showMouse(true);
	delete kra07Gxl;
}

void GameDarkHalf::r9_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbSearch:
		r9_searchForCamera();
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == kObjR09Cemetery)
			refreshBackground(6, 5, 125, 5, true);
		else if (_hotspotTextId == kObjR09Town)
			r9_travelToTown();
		break;
	default:
		break;
	}
}

void GameDarkHalf::r9_searchForCamera() {
	if (_gameFlags6 & 1) {
		displayText(1051);
	} else {
		displayText(1064);
		_inventoryItems[kItemCamera].locationId = -1;
		_gameFlags6 |= 1;
	}
}

void GameDarkHalf::r10_r11_r17_r18_handleVerb() {
	switch (_roomNumber) {
	case 10:
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR10RestaurantDoor) {
				refreshBackground(16, 315, 115, 1, true);
			} else if (_hotspotTextId == kObjR10BarberShopDoor) {
				if (_gameFlags6 & 0x800)
					displayText(1190);
				else
					refreshBackground(20, 315, 105, 1, true);
			} else if (_hotspotTextId == kObjR10HardwareStoreDoor) {
				if (_chapter > 2 && !(_gameFlags3 & 4)) {
					displayCloseupPicture("sign.pcx");
					displayText(1181);
				} else {
					refreshBackground(21, 185, 95, 1, true);
				}
			} else if (_hotspotTextId == kObjR10TelephoneBooth) {
				r10_r11_openPhoneBooth();
			} else if (_hotspotTextId == kObjR10TavernDoor) {
				displayText(1189);
			}
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR10Fred)
				refreshBackground(14, 265, 85, 2, true);
			else if (_hotspotTextId == kObjR10University)
				refreshBackground(8, 15, 125, 3, true);
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR10Phone)
				r10_r11_usePhone();
			break;
		default:
			break;
		}
		break;

	case 11:
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR11PhotoShopDoor) {
				refreshBackground(13, 245, 95, 1, true);
			} else if (_hotspotTextId == kObjR11BarberShopDoor) {
				if (_gameFlags6 & 0x800)
					displayText(1190);
				else
					refreshBackground(20, 315, 105, 1, true);
			} else if (_hotspotTextId == kObjR11HardwareStoreDoor) {
				if (_chapter > 2 && !(_gameFlags3 & 4)) {
					displayCloseupPicture("sign.pcx");
					displayText(1181);
				} else {
					refreshBackground(21, 185, 95, 1, true);
				}
			} else if (_hotspotTextId == kObjR11TelephoneBooth) {
				r10_r11_openPhoneBooth();
			}
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR11Fred)
				refreshBackground(14, 265, 85, 2, true);
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR11Phone)
				r10_r11_usePhone();
			break;
		default:
			break;
		}
		break;

	case 17:
		if (_verbNumber == kVerbLook) {
			displayText(_hotspotTextId);
		} else if (_verbNumber == kVerbOpen) {
			if (_hotspotTextId == kObjR17TavernDoor) {
				refreshBackground(2, 45, 95, 0, true);
			} else if (_hotspotTextId == kObjR17RestaurantDoor) {
				refreshBackground(16, 315, 115, 1, true);
			} else if (_hotspotTextId == kObjR17TelephoneBooth) {
				displayText(1082);
			} else if (_hotspotTextId == kObjR17BarberShopDoor) {
				displayText(1052);
			}
		} else if (_verbNumber == kVerbUse) {
			if (_hotspotTextId == kObjR17TelephoneBooth)
				displayText(1082);
		}
		break;

	case 18:
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbSearch:
			if (_hotspotTextId == kObjR18TruckCab)
				r31_displayTruckCloseup(0);
			else
				displayText(kObjR18TruckBed);	// Description of the truck bed
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR18TruckCab)
				r31_displayTruckCloseup(0);
			else if (_hotspotTextId == kObjR18TelephoneBooth)
				displayText(1082);
			else if (_hotspotTextId == kObjR18BarberShopDoor || _hotspotTextId == kObjR18PhotoShopDoor)
				displayText(1052);
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR18TelephoneBooth)
				displayText(1082);
			break;
		default:
			break;
		}
		break;

	default:
		break;
	}
}

// Thad enters the telephone booth
void GameDarkHalf::r10_r11_openPhoneBooth() {
	static const char *const kOpenBoothPictures[4] = { "openfon0.pcx", "openfon1.pcx", "openfon2.pcx", "openfon3.pcx" };

	if (_gameFlags4 & 0x40) {
		displayText(1188);
		return;
	}
	if (_gameFlags1 & 0x100) {
		displayText(1077);
		return;
	}

	displayText(1065);
	const int x = (_roomNumber == 10) ? 198 : 51;
	// Both rooms use the pictures of kra10
	GxlArchive *kra10Gxl = new GxlArchive("kra10");
	CursorMan.showMouse(false);
	for (int i = 0; i < 4; ++i) {
		_vm->drawImageToScreen(kra10Gxl, kOpenBoothPictures[i], x, 96);
		_vm->waitMillis(200);
	}
	CursorMan.showMouse(true);
	delete kra10Gxl;
	_gameFlags1 |= 0x100;
}

// Use the quarters with the phone, from inside the booth
void GameDarkHalf::r10_r11_usePhone() {
	if (!(_gameFlags1 & 0x100)) {
		displayText(1076);
		return;
	}
	if (_firstObjectId != inventoryHotspotId(kItemQuarters)) {
		displayText(1078);
		return;
	}

	if ((_gameFlags1 & 0x200) || !(_gameFlags1 & 0x80)) {
		displayText(1082);
		return;
	}

	displayText(1065);
	const int x = (_roomNumber == 10) ? 198 : 51;
	const int thadX = (_roomNumber == 10) ? 225 : 75;

	GxlArchive *kra10Gxl = new GxlArchive("kra10");
	CursorMan.showMouse(false);
	_vm->drawImageToScreen(kra10Gxl, "usefon0.pcx", x, 96);
	_vm->playSound("dial.snd", true, 10000);
	_vm->waitMillis(2000);
	CursorMan.showMouse(true);
	// Possible original bug: the archive is never closed
	delete kra10Gxl;

	phoneCallLizPoliceAtHome();
	--_quarterCount;
	_gameFlags1 &= ~0x100;
	_gameFlags1 |= 0x200 | 0x400 | 0x800;
	refreshBackground(_roomNumber, thadX, 125, 1, true);
}

// Picture of kua04 displayed for 5 seconds over the room, then the room is redrawn
void GameDarkHalf::displayCloseupPicture(const char *filename) {
	CursorMan.showMouse(false);
	GxlArchive *kua04Gxl = new GxlArchive("kua04");
	_vm->drawImageToScreen(kua04Gxl, filename, 88, 11);
	_vm->waitMillis(5000);
	_hotspotTextId = -1;
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
	CursorMan.showMouse(true);
	// Possible original bug: the archive is never closed
	delete kua04Gxl;
}

void GameDarkHalf::r12_r19_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbOpen:
		if (_hotspotTextId == kObjR12Mailbox || _hotspotTextId == kObjR19Mailbox)
			r12_r19_openCloseMailbox(true);
		else if (_hotspotTextId == kObjR12FrontDoor || _hotspotTextId == kObjR19FrontDoor)
			refreshBackground(0, 55, 95, 5, true);
		else if (_hotspotTextId == kObjR12Windows || _hotspotTextId == kObjR19Windows)
			displayText(1166);
		break;
	case kVerbClose:
		if (_hotspotTextId == kObjR12Mailbox || _hotspotTextId == kObjR19Mailbox)
			r12_r19_openCloseMailbox(false);
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR12Mailbox || _hotspotTextId == kObjR19Mailbox) {
			if (!(_gameFlags0 & 0x40))
				displayText(1079);
			else if (_firstObjectId == inventoryHotspotId(kItemPistol))
				r12_r19_putPistolInMailbox(true);
			else if (_firstObjectId == inventoryHotspotId(kItemBloodyWhiskeyBottle))
				displayText(1040);
			else
				displayText(1063);
		}
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR12TreeBranches || _hotspotTextId == kObjR19TreeBranches)
			displayText(1083);
		else if (_hotspotTextId == kObjR12Pistol || _hotspotTextId == kObjR19Pistol)
			r12_r19_putPistolInMailbox(false);
		break;
	case kVerbPull:
		if (_hotspotTextId == kObjR12TreeBranches || _hotspotTextId == kObjR19TreeBranches)
			r12_r19_pullTreeBranch();
		break;
	case kVerbGiveTo:
		displayText(1063);
		break;
	default:
		break;
	}
}

void GameDarkHalf::r12_r19_openCloseMailbox(bool open) {
	if ((_gameFlags0 & 0x40) && open) {
		displayText(1053);
		return;
	}
	if (!(_gameFlags0 & 0x40) && !open) {
		displayText(1054);
		return;
	}

	displayText(1065);
	// The original opens kra12 or kra19, but takes the pictures from the library of the room, which is the same
	GxlArchive *roomGxl = new GxlArchive(Common::String::format("kra%02d", _roomNumber));
	displayCharacterSpriteAction(0, 7);
	drawRoomImageTransparent(roomGxl, open ? "openbox.pcx" : "mbox.pcx", 190, 96);

	// The pistol is visible when it's in the mailbox (item location 12, in both rooms)
	if (open && _inventoryItems[kItemPistol].locationId == 12) {
		moveObjectToRoom(kObjR12Pistol, 12);
		moveObjectToRoom(kObjR19Pistol, 19);
		drawRoomImage(roomGxl, "pistol.pcx", 193, 103);
	} else {
		moveObjectToNowhere(kObjR12Pistol);
		moveObjectToNowhere(kObjR19Pistol);
	}

	CursorMan.showMouse(false);
	displayCharacterSpriteAction(0, 4);
	CursorMan.showMouse(true);
	delete roomGxl;

	if (open)
		_gameFlags0 |= 0x40;
	else
		_gameFlags0 &= ~0x40;
	r12_setMailboxStaticObject(open);
	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
}

// Puts the pistol in the mailbox, or takes it back
void GameDarkHalf::r12_r19_putPistolInMailbox(bool put) {
	if (_isInventoryOpen)
		toggleInventory();

	displayCharacterSpriteAction(0, 7);
	displayText(1065);
	if (put) {
		_inventoryItems[kItemPistol].locationId = 12;
		moveObjectToRoom(kObjR12Pistol, 12);
		moveObjectToRoom(kObjR19Pistol, 19);
	} else {
		_inventoryItems[kItemPistol].locationId = -1;
		moveObjectToNowhere(kObjR12Pistol);
		moveObjectToNowhere(kObjR19Pistol);
	}
	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
}

void GameDarkHalf::r12_r19_pullTreeBranch() {
	if (_gameFlags7 & 1) {
		displayText(1085);
		return;
	}

	displayCharacterSpriteAction(0, 9);
	displayText(1084);
	_inventoryItems[kItemTreeBranch].locationId = -1;
	_gameFlags7 |= 1;
	displayCharacterSpriteAction(0, 5);
}

void GameDarkHalf::r2_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == kObjR02Exit)
			refreshBackground(17, 145, 75, 5, true);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR02Stein)
			r2_pickUpStein();
		else if (_hotspotTextId == kObjR02TrashCan)
			displayText(1063);
		else if (_hotspotTextId == kObjR02Barstools)
			displayText(1153);
		else if (_hotspotTextId == kObjR02Glasses)
			displayText(1154);
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR02TrashCan)
			displayText(1151);
		else
			displayText(1152);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == kObjR02Bartender)
			r2_talkToBartender();
		break;
	case kVerbGiveTo:
		displayText(1063);
		break;
	default:
		break;
	}
}

void GameDarkHalf::r2_pickUpStein() {
	displayCharacterSpriteAction(0, 6);
	_inventoryItems[kItemStein].locationId = -1;
	_gameFlags6 |= 2;
	moveObjectToRoom(kObjR02Stein, -2);
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	displayText(1065);
}

// Talk to Henry, the bartender: one question at a time, three in all, only in chapter 1
void GameDarkHalf::r2_talkToBartender() {
	static const int16 kChoices[3] = { 1, 2, 3 };
	static const char *const kGreetingSequence = "1a2b4a5b6c8b9a10b11a12b13a15b16c18b19a";
	static const char *const kAnswerSequence = "1c3a4b7a8b10c12b13c15a16b18a20b21c23b24a";

	const bool allAsked = _bartenderQuestionsAsked[0] && _bartenderQuestionsAsked[1] && _bartenderQuestionsAsked[2];
	if (allAsked || _chapter != 1) {
		displayText(1093);
		return;
	}

	// Original bug: 2 animation virtuals are freed instead of 3
	freeAnimationVirtuals(2);
	beginDialog("misc.txt");
	CursorMan.showMouse(false);

	// The bartender talks first, the first time only
	if (!_bartenderQuestionsAsked[0] && !_bartenderQuestionsAsked[1] && !_bartenderQuestionsAsked[2]) {
		displayDialog(0, false, 0, false, nullptr, 0);
		r2_animateBartenderTalking(20, kGreetingSequence);
		_vm->waitMillis(4000);
	}

	// Always true at this point
	if (!_bartenderQuestionsAsked[0] || !_bartenderQuestionsAsked[1] || !_bartenderQuestionsAsked[2]) {
		displayDialog(kChoices[0], false, 1, false, kChoices, 0);
		const int choice = selectDialogChoice(kChoices);
		_bartenderQuestionsAsked[choice - 1] = 1;
		// Thad's question, without its "1) ", then the answer
		displayDialog(choice, false, 0, true, nullptr, 1);
		_vm->waitMillis(2000);
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r2_animateBartenderTalking(24, kAnswerSequence);
		_vm->waitMillis(4000);
	}

	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
	_gameFlags5 |= 0x20;
	moveObjectToNowhere(kObjR09Body);
	r2_loadBartenderAnimation();
}

// Frees the first count frames of the room animation
void GameDarkHalf::freeAnimationVirtuals(int count) {
	for (int i = 0; i < count; ++i) {
		delete _animationSprites[i];
		_animationSprites[i] = nullptr;
	}
}

// Loads dkneel0.pcx and dkneel1.pcx, the frames of the room animation of the digger
void GameDarkHalf::r7_loadDiggerAnimation() {
	GxlArchive *kra07Gxl = new GxlArchive("kra07");
	for (int i = 0; i < 2; ++i) {
		delete _animationSprites[i];
		_animationSprites[i] = kra07Gxl->loadSurface(Common::String::format("dkneel%d.pcx", i).c_str());
	}
	delete kra07Gxl;
	_animationFrame = 0;
	_animationLastTime = g_system->getMillis();
}

// Room animation of the digger: he digs, unless Thad stands in front of him.
// The original handler (sub_1B5A0) displays a frame every 30 ticks of the timer (18.2 Hz), 39x24 pixels at (168, 95)
void GameDarkHalf::r7_animateDigger() {
	if (g_system->getMillis() - _animationLastTime < 30 * 1000 / 18)
		return;
	_animationLastTime = g_system->getMillis();
	if (_thadX > 160 && _thadX < 220)
		return;

	_animationFrame = (_animationFrame == 0) ? 1 : 0;
	const WWSurface *sprite = _animationSprites[_animationFrame];
	const Graphics::Surface part = sprite->getSubArea(Common::Rect(0, 0, MIN<int>(39, sprite->w), MIN<int>(24, sprite->h)));
	_vm->_screen->drawSurface(&part, 168, 95);
}

// Loads btwipe1.pcx to btwipe3.pcx, the frames of the room animation of the bartender
void GameDarkHalf::r2_loadBartenderAnimation() {
	GxlArchive *kra02Gxl = new GxlArchive("kra02");
	for (int i = 0; i < 3; ++i) {
		delete _animationSprites[i];
		_animationSprites[i] = kra02Gxl->loadSurface(Common::String::format("btwipe%1d.pcx", i + 1).c_str());
	}
	delete kra02Gxl;
	_animationFrame = 0;
	_animationLastTime = g_system->getMillis();
}

// Room animation of the bartender: he wipes the counter, unless Thad stands in front of him.
// The original handler (sub_20F1D) displays a frame every 20 ticks of the timer (18.2 Hz)
void GameDarkHalf::r2_animateBartender() {
	static const int kFrames[4] = { 0, 1, 2, 1 };

	if (g_system->getMillis() - _animationLastTime < 20 * 1000 / 18)
		return;
	_animationLastTime = g_system->getMillis();
	if (_thadX > 155 && _thadX < 215)
		return;

	_animationFrame = (_animationFrame + 1) % 4;
	_vm->_screen->drawSurface(_animationSprites[kFrames[_animationFrame]], 164, 53);
}


void GameDarkHalf::r2_animateBartenderTalking(int duration, const char *sequence) {
	static const char *const kBartenderPictures[3] = { "btlook.pcx", "bttalk.pcx", "btges.pcx" };
	playLipSyncAnimation("kra02", kBartenderPictures, 3, 164, 53, duration, sequence);
}

// Animation of a character who talks. The sequence gives the picture to display at each tick of 150 ms,
// as "<tick><letter>" pairs ('a' is the first picture): "1a2b4a..." displays the picture a at the tick 1,
// b at the tick 2, a again at the tick 4...
// Not a function of the original: each character has its own copy of this code.
void GameDarkHalf::playLipSyncAnimation(const char *libName, const char *const *frames, int frameCount, int x, int y, int duration, const char *sequence) {
	GxlArchive *gxl = new GxlArchive(libName);
	const char *p = sequence;

	int nextTick = atoi(p);
	while (*p && *p < 'a')
		++p;

	for (int tick = 1; tick <= duration; ++tick) {
		while (tick == nextTick && *p) {
			const int frame = *p++ - 'a';
			if (frame >= 0 && frame < frameCount)
				_vm->drawImageToScreen(gxl, frames[frame], x, y, true);
			// Possible original bug: at the end of the string, the original keeps on looking for a letter past its end
			nextTick = atoi(p);
			while (*p && *p < 'a')
				++p;
		}
		_vm->waitMillis(150);
	}

	delete gxl;
}

void GameDarkHalf::r16_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR16Glass)
			r16_pickUpGlass();
		else if (_hotspotTextId == kObjR16Quarters)
			r16_pickUpQuartersOrLighter(true);
		else if (_hotspotTextId == kObjR16Lighter)
			r16_pickUpQuartersOrLighter(false);
		break;
	case kVerbPull:
		if (_hotspotTextId == kObjR16SeatCushion)
			r16_moveCushion(true);
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR16Booth) {
			r16_sitInBooth(true);
		} else if (_hotspotTextId == inventoryHotspotId(kItemCigaretteButts) && _firstObjectId == inventoryHotspotId(kItemCigaretteLighter)) {
			r16_lightCigaretteButt();
		} else if (_hotspotTextId == inventoryHotspotId(kItemBlankPieceOfPaper) && _firstObjectId == inventoryHotspotId(kItemPencil)) {
			if (!(_gameFlags4 & 0x8000))
				r16_writeInTrance();
			else
				displayText(1183);
		} else {
			displayText(1063);
		}
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == kObjR16Exit) {
			if (_gameFlags0 & 0x20)
				refreshBackground(10, 95, 85, 0, true);
			else
				refreshBackground(17, 95, 85, 0, true);
		}
		break;
	case kVerbGiveTo:
		displayText(1063);
		break;
	default:
		break;
	}
}

void GameDarkHalf::r16_pickUpGlass() {
	if (_gameFlags6 & 4)
		return;

	displayCharacterSpriteAction(0, 6);
	_inventoryItems[kItemGlass].locationId = -1;
	_gameFlags6 |= 4;
	moveObjectToNowhere(kObjR16Glass);
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	displayText(1065);
}

// The quarters and the lighter are in the seat of the booth, under the cushion
void GameDarkHalf::r16_pickUpQuartersOrLighter(bool isQuarters) {
	CursorMan.showMouse(false);
	GxlArchive *kra16Gxl = new GxlArchive("kra16");
	drawRoomImageTransparent(kra16Gxl, "bendthad.pcx", 166, 76);
	delete kra16Gxl;
	displayBackground();

	if (isQuarters) {
		_quarterCount = 3;
		_gameFlags6 |= 0x200;
		_inventoryItems[kItemQuarters].locationId = -1;
		moveObjectToNowhere(kObjR16Quarters);
	} else {
		_gameFlags6 |= 0x400;
		_inventoryItems[kItemCigaretteLighter].locationId = -1;
		moveObjectToNowhere(kObjR16Lighter);
	}

	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
	displayText(1065);
	if ((_gameFlags6 & 0x200) && (_gameFlags6 & 0x400))
		r16_moveCushion(false);
	CursorMan.showMouse(true);
}

// Use the lighter with the cigarette butts: only when Thad is sitting in the booth, to write
void GameDarkHalf::r16_lightCigaretteButt() {
	if (!(_gameFlags0 & 0x2000)) {
		displayText(1071);
		return;
	}

	GxlArchive *kra16Gxl = new GxlArchive("kra16");
	_gameFlags0 |= 0x4000;
	// Possible original bug: the same picture is displayed twice
	_vm->drawImageToScreen(kra16Gxl, "smoker0.pcx", 194, 79);
	_vm->waitMillis(200);
	_vm->drawImageToScreen(kra16Gxl, "smoker0.pcx", 194, 79);
	delete kra16Gxl;
	displayText(1089);
}

// Pencil and blank piece of paper, while smoking in the booth: George writes the first message (paper1.pcx)
void GameDarkHalf::r16_writeInTrance() {
	if (!(_gameFlags0 & 0x4000)) {
		displayText(1073);
		return;
	}

	CursorMan.showMouse(false);
	GxlArchive *kra16Gxl = new GxlArchive("kra16");
	_vm->drawImageToScreen(kra16Gxl, "writer0.pcx", 194, 79);
	delete kra16Gxl;

	_inventoryItems[kItemBlankPieceOfPaper].locationId = -2;
	_inventoryItems[kItemPaperWithMessage].locationId = -1;
	tranceCutscene();
	displayTrancePaper1(true);
	_vm->waitMillis(2000);
	_gameFlags0 &= ~0x2000;
	_gameFlags4 |= 0x8000;
	cutsceneMeanwhileFred();
	refreshBackground(_roomNumber, _thadX, _thadY, 0, true);
	CursorMan.showMouse(true);
}

// Displays the whole background
void GameDarkHalf::displayBackground() {
	_vm->_screen->drawSurface(_backgroundSurface, 0, 0);
}

void GameDarkHalf::r5_r8_handleVerb() {
	if (_roomNumber == 5) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR05Window)
				displayText(1053);
			else if (_hotspotTextId == kObjR05Door)
				displayText(1122);
			break;
		case kVerbClose:
			if (_hotspotTextId == kObjR05Window)
				displayText(1120);
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR05Chairs)
				displayText(1121);
			else if (_hotspotTextId == kObjR05Books)
				displayText(1123);
			else if (_hotspotTextId == kObjR05Projector)
				displayText(1124);
			else if (_hotspotTextId == kObjR05Window)
				r5_climbOutWindow();
			else if (_hotspotTextId == inventoryHotspotId(kItemDisguise))
				r5_putOnDisguise();
			else
				displayText(1063);
			break;
		case kVerbGiveTo:
			displayText(1063);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 8) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR08Door)
				displayText(1118);
			else if (_hotspotTextId == kObjR08Window)
				displayText(1119);
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR08Bench)
				displayText(1117);
			else if (_hotspotTextId == kObjR08Tree && _firstObjectId == inventoryHotspotId(kItemRope))
				r8_useRopeOnTree();
			else
				displayText(1063);
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR08Town)
				refreshBackground(10, 25, 65, 0, true);
			break;
		case kVerbGiveTo:
			displayText(1063);
			break;
		default:
			break;
		}
	}
}

// Use the window of Reggie's office: Thad walks out (thadgo0-2.pcx, or dthadgo0-2.pcx when disguised),
// then climbs down the rope in front of the building (climb18.pcx to climb0.pcx)
void GameDarkHalf::r5_climbOutWindow() {
	static const char *const kWalkOutPictures[3] = { "thadgo0.pcx", "thadgo1.pcx", "thadgo2.pcx" };
	static const char *const kWalkOutDisguisedPictures[3] = { "dthadgo0.pcx", "dthadgo1.pcx", "dthadgo2.pcx" };
	static const char *const kClimbDownPictures[19] = {
		"climb18.pcx", "climb17.pcx", "climb16.pcx", "climb15.pcx", "climb14.pcx", "climb13.pcx", "climb12.pcx",
		"climb11.pcx", "climb10.pcx", "climb9.pcx", "climb8.pcx", "climb7.pcx", "climb6.pcx", "climb5.pcx",
		"climb4.pcx", "climb3.pcx", "climb2.pcx", "climb1.pcx", "climb0.pcx"
	};

	CursorMan.showMouse(false);
	if (_gameFlags4 & 0x40)
		playAnimation("kra05", kWalkOutDisguisedPictures, 3, 0, 49, 200);
	else
		playAnimation("kra05", kWalkOutPictures, 3, 0, 49, 200);

	if ((_gameFlags5 & 0x80) && !(_gameFlags4 & 0x40)) {
		gameOverArrested(8);
		return;
	}

	// The animation is played over the background of room 8, which is loaded in the background and work virtuals
	GxlArchive *kra08Gxl = new GxlArchive("kra08");
	_vm->drawImageToSurface(kra08Gxl, "backg.pcx", _backgroundSurface, 0, 0);
	_vm->drawImageToSurface(kra08Gxl, "backg.pcx", _workSurface, 0, 0);
	delete kra08Gxl;
	playAnimation("kra08", kClimbDownPictures, 19, 261, 8, 150);
	CursorMan.showMouse(true);

	_gameFlags2 &= ~0x4000;
	_inventoryItems[kItemRope].locationId = -1;
	refreshBackground(8, 285, 75, 0, false);
	guess_townMapLocations[0] = 1;
	if (_chapter < 4) {
		guess_townMapLocations[3] = 1;
		guess_townMapLocations[1] = 1;
	}
}

// Use the disguise: Thad's sprites are replaced by the disguised ones (one picture per direction)
void GameDarkHalf::r5_putOnDisguise() {
	r5_loadDisguiseSprites();
	_inventoryItems[kItemDisguise].locationId = -2;
	_gameFlags4 |= 0x40;
	moveObjectToRoom(kObjR12PoliceVan, 12);
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
}

// Not a function of the original: the first part of r5_putOnDisguise, also used when loading a savegame.
// The disguise pictures are only the top of the sprites (50x12 or 50x13: the head with the cap and the glasses),
// drawn over the top of the 4 walking frames and of the standing sprite of each direction
void GameDarkHalf::r5_loadDisguiseSprites() {
	static const char *const kDisguisePictures[6] = { "fdisg.pcx", "ldisg.pcx", "xdisg.pcx", "bdisg.pcx", "ddisg.pcx", "sdisg.pcx" };

	GxlArchive *kua02Gxl = new GxlArchive("kua02");
	for (int i = 0; i < 6; ++i) {
		for (int j = 0; j < 4; ++j)
			_vm->drawImageToSurface(kua02Gxl, kDisguisePictures[i], _walkingSprites[i][j], 0, 0);
		_vm->drawImageToSurface(kua02Gxl, kDisguisePictures[i], _standingSprites[i], 0, 0);
	}
	delete kua02Gxl;
}

// Use the rope with the tree in front of the university: Thad climbs up to Reggie's office
void GameDarkHalf::r8_useRopeOnTree() {
	static const char *const kClimbUpPictures[19] = {
		"climb0.pcx", "climb1.pcx", "climb2.pcx", "climb3.pcx", "climb4.pcx", "climb5.pcx", "climb6.pcx",
		"climb7.pcx", "climb8.pcx", "climb9.pcx", "climb10.pcx", "climb11.pcx", "climb12.pcx", "climb13.pcx",
		"climb14.pcx", "climb15.pcx", "climb16.pcx", "climb17.pcx", "climb18.pcx"
	};

	if (_chapter == 2) {
		displayText(1170);
		return;
	}

	if (_isInventoryOpen)
		toggleInventory();
	CursorMan.showMouse(false);
	playAnimation("kra08", kClimbUpPictures, 19, 261, 8, 150);
	CursorMan.showMouse(true);
	_gameFlags2 |= 0x4000;
	_inventoryItems[kItemRope].locationId = 8;
	refreshBackground(5, 15, 105, 5, true);
}

void GameDarkHalf::r13_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbOpen:
		if (_hotspotTextId == kObjR13FrontDoor)
			refreshBackground(11, 165, 125, 2, true);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == kObjR13SalesmanManager) {
			if (_chapter > 2)
				r13_managerRefusesToTalk();
			else
				r13_talkToManager();
		} else if (_hotspotTextId == kObjR13SalesmanKid) {
			if (_chapter == 2) {
				if (_inventoryItems[kItemFilm].locationId == 13)
					r13_kidDialog(2);
				else
					r13_kidDialog(3);
			} else if (_chapter >= 3) {
				r13_kidDialog(4);
			}
		}
		break;
	case kVerbGiveTo:
		if (_hotspotTextId == kObjR13SalesmanKid) {
			if (_firstObjectId == inventoryHotspotId(kItemCamera))
				r13_kidDialog(0);
			else if (_firstObjectId == inventoryHotspotId(kItemFilm))
				r13_kidDialog(1);
			else if (_firstObjectId == inventoryHotspotId(kItemBook))
				r13_giveBookToKid();
			else if (_firstObjectId == inventoryHotspotId(kItemMoney))
				r13_giveMoneyToKid();
			else
				displayText(1075);
		} else if (_hotspotTextId == kObjR13SalesmanManager) {
			if (_firstObjectId == inventoryHotspotId(kItemMoney))
				r13_giveMoneyToManager();
			else
				displayText(1063);
		}
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR13Film)
			r13_pickUpFilm();
		else if (_hotspotTextId == kObjR13Photos)
			r13_pickUpPhotos();
		else if (_hotspotTextId == kObjR13Sign)
			displayText(1060);
		break;
	case kVerbUse:
		displayText(1063);
		break;
	default:
		break;
	}
}

void GameDarkHalf::r13_managerRefusesToTalk() {
	beginDialog("misc.txt");
	CursorMan.showMouse(false);
	displayDialog(82, false, 0, false, nullptr, 0);
	_vm->waitMillis(4000);
	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// The new film, bought at the photo store
void GameDarkHalf::r13_pickUpFilm() {
	displayText(1065);
	_gameFlags6 |= 0x8000;
	moveObjectToNowhere(kObjR13Film);
	_inventoryItems[kItemNewFilm].locationId = -1;
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
}

// The photos: picture of the killer
void GameDarkHalf::r13_pickUpPhotos() {
	displayText(1065);
	displayCharacterSpriteAction(1, 1);
	_gameFlags7 |= 0x200;
	_inventoryItems[kItemPictureOfKiller].locationId = -1;
	moveObjectToNowhere(kObjR13Photos);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

void GameDarkHalf::r13_talkToManager() {
	static const int16 kChoices[3] = { 15, 16, 17 };
	static const char *const kSequence = "1a2b4a5b6a8b9a10b11a12b13a15b19a";

	beginDialog("misc.txt");
	CursorMan.showMouse(false);
	displayDialog(14, false, 0, false, nullptr, 0);
	r13_animateSalesmanTalking(24, kSequence, true);
	displayDialog(kChoices[0], false, 1, false, kChoices, 0);
	const int choice = selectDialogChoice(kChoices);
	displayDialog(choice, false, 0, true, nullptr, 1);
	_vm->waitMillis(2000);
	displayDialog(choice + 3, true, 0, false, nullptr, 0);
	r13_animateSalesmanTalking(24, kSequence, true);
	_vm->waitMillis(2000);
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
	displayKeybdn();
	endDialog();
	CursorMan.showMouse(true);
}

// The kid answers: 0: Thad gives him the camera, 1: the film, 2 and 3: talk in chapter 2 (film left at the store or not),
// 4: talk from chapter 3
void GameDarkHalf::r13_kidDialog(int situation) {
	static const char *const kSequence = "1c2d4e5d6c8d9c10d11c12e13c15d19c";

	if (_isInventoryOpen)
		toggleInventory();
	beginDialog("misc.txt");
	CursorMan.showMouse(false);

	int textId = -1;
	if (situation == 0) {
		textId = 21;
	} else if (situation == 1) {
		textId = 22;
		_inventoryItems[kItemFilm].locationId = 13;
	} else if (situation == 2) {
		textId = 42;
	} else if (situation == 3) {
		textId = 43;
	} else if (situation == 4) {
		if (_gameFlags2 & 0x1000) {
			// The pictures are taken
			textId = (_gameFlags2 & 0x800) ? 78 : 80;
		} else {
			if (_kidTalkCount == 0) {
				textId = 75;
			} else if (_kidTalkCount == 1) {
				textId = 76;
			} else if (_kidTalkCount == 2) {
				// He recognizes Thad as George Stark
				textId = 77;
				_gameFlags2 |= 0x800;
			} else {
				textId = 81;
			}
			++_kidTalkCount;
		}
	}
	if (textId != -1)
		displayDialog(textId, false, 0, false, nullptr, 0);

	r13_animateSalesmanTalking(24, kSequence, false);
	_vm->waitMillis(2000);
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
	displayKeybdn();
	CursorMan.showMouse(true);
	endDialog();
}

// Give the book to the kid, from chapter 3: he gives the pictures for free (or gives the money back if they were paid)
void GameDarkHalf::r13_giveBookToKid() {
	static const char *const kGetBookPictures[5] = { "getbook0.pcx", "getbook1.pcx", "getbook2.pcx", "getbook3.pcx", "getbook4.pcx" };
	static const char *const kGetFilmPictures[5] = { "getfilm0.pcx", "getfilm1.pcx", "getfilm2.pcx", "getfilm3.pcx", "man2std.pcx" };

	if (_chapter < 3) {
		displayText(1145);
		return;
	}

	if (_isInventoryOpen)
		toggleInventory();
	GxlArchive *kra13Gxl = new GxlArchive("kra13");
	CursorMan.showMouse(false);
	displayCharacterSpriteAction(1, 1);
	for (int i = 0; i < 5; ++i) {
		_vm->drawImageToScreen(kra13Gxl, kGetBookPictures[i], 17, 46);
		_vm->waitMillis(200);
	}

	beginDialog("misc.txt");
	if (!(_gameFlags2 & 0x800)) {
		displayDialog(77, false, 0, false, nullptr, 0);
		_vm->waitMillis(5000);
		_gameFlags2 |= 0x800;
	}

	// He reads the book
	for (int i = 0; i < 5; ++i) {
		_vm->drawImageToScreen(kra13Gxl, "getbook5.pcx", 17, 46);
		_vm->waitMillis(300);
		_vm->drawImageToScreen(kra13Gxl, "getbook4.pcx", 17, 46);
		_vm->waitMillis(300);
	}
	displayDialog(79, false, 0, false, nullptr, 0);
	_vm->waitMillis(3000);

	if (!(_gameFlags2 & 0x1000)) {
		for (int i = 0; i < 5; ++i) {
			_vm->drawImageToScreen(kra13Gxl, kGetFilmPictures[i], 17, 46);
			_vm->waitMillis(200);
		}
		_vm->drawImageToScreen(kra13Gxl, "photos.pcx", 59, 71);
		drawRoomImage(kra13Gxl, "photos.pcx", 59, 71);
		_gameFlags2 |= 0x1000;
		moveObjectToRoom(kObjR13Photos, 13);
	} else {
		// The pictures were already paid: the money is given back
		_moneyAmount += 6;
	}

	delete kra13Gxl;
	_vm->waitMillis(2000);
	CursorMan.showMouse(true);
	endDialog();
	displayKeybdn();
	// He keeps the book
	_inventoryItems[kItemBook].locationId = 13;
}

// Pay the pictures (six dollars), from chapter 3
void GameDarkHalf::r13_giveMoneyToKid() {
	static const char *const kGetFilmPictures[5] = { "getfilm0.pcx", "getfilm1.pcx", "getfilm2.pcx", "getfilm3.pcx", "man2std.pcx" };

	if (_isInventoryOpen)
		toggleInventory();
	if (_chapter < 3 || (_gameFlags2 & 0x1000)) {
		displayText(1114);
		return;
	}
	if (_moneyAmount < 6) {
		displayText(1112);
		return;
	}

	GxlArchive *kra13Gxl = new GxlArchive("kra13");
	CursorMan.showMouse(false);
	for (int i = 0; i < 5; ++i) {
		_vm->drawImageToScreen(kra13Gxl, kGetFilmPictures[i], 17, 46);
		_vm->waitMillis(200);
	}
	_vm->drawImageToScreen(kra13Gxl, "photos.pcx", 59, 71);
	drawRoomImage(kra13Gxl, "photos.pcx", 59, 71);

	beginDialog("misc.txt");
	displayDialog(89, false, 0, false, nullptr, 0);
	_vm->waitMillis(2000);
	endDialog();
	CursorMan.showMouse(true);
	delete kra13Gxl;
	displayKeybdn();

	// Original quirk: unlike r13_giveMoneyToManager, the money item isn't removed when there's no money left
	_moneyAmount -= 6;
	_gameFlags2 |= 0x1000;
	moveObjectToRoom(kObjR13Photos, 13);
}

// Buy the new film (six dollars)
void GameDarkHalf::r13_giveMoneyToManager() {
	static const char *const kBuyFilmPictures[4] = { "buyfilm1.pcx", "buyfilm2.pcx", "buyfilm1.pcx", "buyfilm3.pcx" };

	if (_isInventoryOpen)
		toggleInventory();
	displayText(1065);

	GxlArchive *kra13Gxl = new GxlArchive("kra13");
	CursorMan.showMouse(false);
	for (int i = 0; i < 4; ++i) {
		drawRoomImage(kra13Gxl, kBuyFilmPictures[i], 150, 39);
		displayCharacterSpriteAction(3, 0);
		_vm->waitMillis(200);
	}
	CursorMan.showMouse(true);
	drawRoomImage(kra13Gxl, "film.pcx", 175, 68);
	delete kra13Gxl;

	_gameFlags1 |= 0x40;
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	_moneyAmount -= 6;
	if (_moneyAmount == 0)
		_inventoryItems[kItemMoney].locationId = -2;
	moveObjectToRoom(kObjR13Film, 13);
}

// The two salesmen talking: man1std.pcx / man1tlk.pcx ('a', 'b') for the manager at (158,45),
// man2std.pcx / man2tlk.pcx / man2ges.pcx ('c', 'd', 'e') for the kid at (17,46)
void GameDarkHalf::r13_animateSalesmanTalking(int duration, const char *sequence, bool isManager) {
	static const char *const kPictures[5] = { "man1std.pcx", "man1tlk.pcx", "man2std.pcx", "man2tlk.pcx", "man2ges.pcx" };
	if (isManager)
		playLipSyncAnimation("kra13", kPictures, 5, 158, 45, duration, sequence);
	else
		playLipSyncAnimation("kra13", kPictures, 5, 17, 46, duration, sequence);
}

void GameDarkHalf::r20_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR20Razor)
			r20_pickUpRazor();
		else
			displayText(1060);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == kObjR20Barber) {
			if (_chapter == 2)
				r20_talkToBarberChapter2();
			else if (_chapter == 3)
				r20_talkToBarberChapter3();
		} else {
			displayText(1164);
		}
		break;
	case kVerbOpen:
		if (_hotspotTextId == kObjR20Door) {
			refreshBackground(10, 205, 75, 5, true);
			if (!(_gameFlags0 & 0x8000)) {
				_gameFlags1 &= ~1;
				_gameFlags2 &= ~0x2000;
			}
		} else {
			displayText(1161);
		}
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR20Chair)
			displayText(1160);
		else if (_hotspotTextId == kObjR20HairDryer)
			displayText(1162);
		else if (_hotspotTextId == kObjR20HairProducts)
			displayText(1163);
		break;
	case kVerbSearch:
		displayText(1161);
		break;
	default:
		break;
	}
}

// Only possible when the barber isn't cutting hair, or when the customer is hiding
void GameDarkHalf::r20_pickUpRazor() {
	if ((_gameFlags1 & 1) && !(_gameFlags0 & 0x8000))
		return;

	displayText(1065);
	displayCharacterSpriteAction(1, 8);
	_vm->waitMillis(500);
	_gameFlags6 |= 0x800;
	_inventoryItems[kItemVeryDullRazor].locationId = -1;
	moveObjectToNowhere(kObjR20Razor);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

void GameDarkHalf::r0_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == kObjR00Study || _hotspotTextId == kObjR00HoleInWall) {
			refreshBackground(3, 255, 125, 1, true);
		} else if (_hotspotTextId == kObjR00Bedroom) {
			refreshBackground(1, 315, 105, 1, true);
		} else if (_hotspotTextId == kObjR00FrontDoor) {
			if (_gameFlags0 & 0x20)
				refreshBackground(12, 285, 75, 1, true);
			else
				refreshBackground(19, 285, 75, 1, true);
		}
		break;
	case kVerbSearch:
		if ((_gameFlags0 & 1) && _hotspotTextId == kObjR00Cabinet)
			displayText((_gameFlags6 & 0x40) ? 1051 : 1174);
		else
			displayText(1051);
		break;
	case kVerbOpen:
		// Original quirk: any object other than the window opens the cabinet
		if (_hotspotTextId == kObjR00Window)
			displayText(1055);
		else
			r0_openCloseCabinet(true);
		break;
	case kVerbClose:
		// Original quirk: any object closes the cabinet
		r0_openCloseCabinet(false);
		break;
	case kVerbPush:
		// Original quirk: any object moves the bookcase
		r0_pushPullBookcase(true);
		break;
	case kVerbPull:
		r0_pushPullBookcase(false);
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR00Telephone) {
			// Answer the phone when it rings, otherwise call someone
			r0_usePhone(!(_gameFlags2 & 1));
		} else if (_hotspotTextId == kObjR00Cabinet) {
			if (_firstObjectId == inventoryHotspotId(kItemKey))
				r0_lockUnlockCabinet();
			else
				displayText(1171);
		} else if (_hotspotTextId == kObjR00Bowl && _firstObjectId == inventoryHotspotId(kItemTreeBranch)) {
			r0_putBranchInBowl();
		} else if (_hotspotTextId == kObjR00BranchInBowl && _firstObjectId == inventoryHotspotId(kItemCigaretteLighter)) {
			r0_lightBranchInBowl();
		} else if (_hotspotTextId == kObjR00Ropes && _firstObjectId == inventoryHotspotId(kItemScalpel)) {
			r0_cutRopes();
		} else if (_firstObjectId == inventoryHotspotId(kItemMolotovCocktail)) {
			r0_throwMolotovCocktail();
		} else {
			displayText(1063);
		}
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR00Plant)
			r0_liftPlant(true);
		else if (_hotspotTextId == kObjR00Key)
			r0_pickUpKey();
		else if (_hotspotTextId == kObjR00Pistol)
			r0_pickUpPistol();
		else if (_hotspotTextId == kObjR00Book)
			r0_pickUpBook();
		else if (_hotspotTextId == kObjR00Telephone)
			r0_usePhone(false);
		else if (_hotspotTextId == kObjR00BranchInBowl)
			r0_takeBranchFromBowl();
		else
			displayText(1060);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == kObjR00Liz)
			r0_talkToLiz();
		break;
	case kVerbGiveTo:
		displayText(1063);
		break;
	default:
		break;
	}
}

// The cabinet must be unlocked (bit 0x200 of _gameFlags0). The pistol is inside until it's taken.
void GameDarkHalf::r0_openCloseCabinet(bool open) {
	if (_gameFlags4 & 0x40) {
		displayText(1188);
		return;
	}
	if (!(_gameFlags0 & 0x200) && open) {
		displayText(1062);
		return;
	}
	if ((_gameFlags0 & 1) && open) {
		displayText(1053);
		return;
	}
	if (!(_gameFlags0 & 1) && !open) {
		displayText(1054);
		return;
	}

	displayText(1065);
	displayCharacterSpriteAction(2, 1);
	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	drawRoomImage(kra00Gxl, "cab1.pcx", 12, 32);
	CursorMan.showMouse(false);
	displayCharacterSpriteAction(2, 0);
	_vm->waitMillis(200);

	if (open) {
		drawRoomImage(kra00Gxl, "cab2.pcx", 12, 32);
		if (!(_gameFlags6 & 0x40)) {
			drawRoomImage(kra00Gxl, "pistol.pcx", 30, 61);
			moveObjectToRoom(kObjR00Pistol, 0);
		}
	} else {
		drawRoomImage(kra00Gxl, "cab0.pcx", 12, 32);
		moveObjectToNowhere(kObjR00Pistol);
	}

	displayCharacterSpriteAction(2, 0);
	CursorMan.showMouse(true);
	_isInventoryOpen = false;
	delete kra00Gxl;

	if (open)
		_gameFlags0 |= 1;
	else
		_gameFlags0 &= ~1;
}

// The bookcase hides the entrance of the study
void GameDarkHalf::r0_pushPullBookcase(bool push) {
	static const char *const kBookcasePictures[5] = { "bcase0.pcx", "bcase1.pcx", "bcase2.pcx", "bcase3.pcx", "bcase4.pcx" };

	if ((_gameFlags0 & 2) && push) {
		displayText(1053);
		return;
	}
	if (!(_gameFlags0 & 2) && !push) {
		displayText(1054);
		return;
	}
	if (_chapter == 4 && (_gameFlags5 & 0x80)) {
		displayText((_gameFlags4 & 0x400) ? 1133 : 1132);
		return;
	}

	displayText(push ? 1056 : 1057);

	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	CursorMan.showMouse(false);
	displayCharacterSpriteAction(0, 6);
	for (int i = 1; i < 5; ++i) {
		drawRoomImage(kra00Gxl, kBookcasePictures[push ? i : 4 - i], 184, 32);
		displayCharacterSpriteAction(3, 0);
		_vm->waitMillis(200);
	}
	CursorMan.showMouse(true);
	delete kra00Gxl;

	if (push) {
		_gameFlags0 |= 2;
		moveObjectToNowhere(kObjR00Bookcase);
		moveObjectToRoom(kObjR00BookcaseOpen, 0);
		moveObjectToRoom(kObjR00Study, 0);
	} else {
		_gameFlags0 &= ~2;
		moveObjectToNowhere(kObjR00Study);
		moveObjectToNowhere(kObjR00BookcaseOpen);
		moveObjectToRoom(kObjR00Bookcase, 0);
	}
}

// Use the key with the cabinet: locks or unlocks it
void GameDarkHalf::r0_lockUnlockCabinet() {
	if (_gameFlags0 & 1) {
		displayText(1176);
		return;
	}

	CursorMan.showMouse(false);
	walkTo(45, 75);
	displayCharacterSpriteAction(2, 1);
	_vm->waitMillis(1000);
	if (_gameFlags0 & 0x200) {
		displayText(1062);
		_gameFlags0 &= ~0x200;
	} else {
		displayText(1066);
		_gameFlags0 |= 0x200;
	}
	displayCharacterSpriteAction(2, 0);
	_isInventoryOpen = false;
	CursorMan.showMouse(true);
}

// The key is under the plant. Lift (or put back) the plant: puplant1.pcx to puplant4.pcx
void GameDarkHalf::r0_liftPlant(bool lift) {
	static const char *const kPlantPictures[4] = { "puplant1.pcx", "puplant2.pcx", "puplant3.pcx", "puplant4.pcx" };

	if ((_gameFlags6 & 0x10) && lift) {
		displayText(1063);
		return;
	}

	refreshBackground(_roomNumber, _thadX, _thadY, 2, false);
	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	WWSurface *plantSurface = new WWSurface(30, 55);
	CursorMan.showMouse(false);

	for (int i = 0; i < 4; ++i) {
		restoreBackgroundFromWork();
		if (lift) {
			_vm->drawImageToSurface(kra00Gxl, kPlantPictures[i], plantSurface, 0, 0);
		} else {
			_vm->drawImageToSurface(kra00Gxl, kPlantPictures[3 - i], plantSurface, 0, 0);
			// Once the key is taken, the floor is drawn over it
			if (i < 2 && (_gameFlags6 & 0x10))
				_vm->drawImageToSurface(kra00Gxl, "floor.pcx", plantSurface, 5, 48);
		}
		_backgroundSurface->drawSurfaceTransparent(plantSurface, 168, 40);
		displayBackground();
		_vm->waitMillis(200);
	}

	restoreBackgroundFromWork();
	delete plantSurface;
	CursorMan.showMouse(true);
	delete kra00Gxl;

	if (lift) {
		_gameFlags6 |= 0x20;
		moveObjectToNowhere(kObjR00Plant);
		moveObjectToRoom(kObjR00Key, 0);
		displayText(1065);
	} else {
		_gameFlags6 &= ~0x20;
		moveObjectToNowhere(kObjR00Key);
		moveObjectToRoom(kObjR00Plant, 0);
	}
}

void GameDarkHalf::r0_pickUpKey() {
	displayText(1065);
	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	WWSurface *plantSurface = new WWSurface(30, 55);
	CursorMan.showMouse(false);

	restoreBackgroundFromWork();
	_vm->drawImageToSurface(kra00Gxl, "puplant5.pcx", plantSurface, 0, 0);
	_backgroundSurface->drawSurfaceTransparent(plantSurface, 168, 40);
	displayBackground();
	_vm->waitMillis(200);

	restoreBackgroundFromWork();
	_vm->drawImageToSurface(kra00Gxl, "puplant4.pcx", plantSurface, 0, 0);
	_vm->drawImageToSurface(kra00Gxl, "floor.pcx", plantSurface, 5, 48);
	_backgroundSurface->drawSurfaceTransparent(plantSurface, 168, 40);
	displayBackground();
	_vm->waitMillis(200);

	restoreBackgroundFromWork();
	delete plantSurface;
	CursorMan.showMouse(true);
	delete kra00Gxl;

	_inventoryItems[kItemKey].locationId = -1;
	_gameFlags6 |= 0x10;
	moveObjectToNowhere(kObjR00Key);
	r0_liftPlant(false);
}

void GameDarkHalf::r0_pickUpPistol() {
	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	drawRoomImage(kra00Gxl, "cab2.pcx", 12, 32);
	delete kra00Gxl;

	displayText(1065);
	_gameFlags6 |= 0x40;
	_inventoryItems[kItemPistol].locationId = -1;
	moveObjectToNowhere(kObjR00Pistol);
	CursorMan.showMouse(false);
	displayCharacterSpriteAction(2, 1);
	_vm->waitMillis(250);
	displayCharacterSpriteAction(2, 0);
	CursorMan.showMouse(true);
}

void GameDarkHalf::r0_pickUpBook() {
	displayText(1065);
	_gameFlags6 |= 0x80;
	_inventoryItems[kItemBook].locationId = -1;
	moveObjectToNowhere(kObjR00Book);
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
}

void GameDarkHalf::r0_putBranchInBowl() {
	displayText(1065);
	_gameFlags3 |= 0x1000;
	_inventoryItems[kItemTreeBranch].locationId = 0;
	moveObjectToRoom(kObjR00BranchInBowl, 0);
	moveObjectToNowhere(kObjR00Bowl);
	displayCharacterSpriteAction(0, 7);
	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
}

void GameDarkHalf::r0_takeBranchFromBowl() {
	displayCharacterSpriteAction(0, 7);
	displayText(1065);
	_gameFlags3 &= ~0x1000;
	_inventoryItems[kItemTreeBranch].locationId = -1;
	moveObjectToRoom(kObjR00Bowl, 0);
	moveObjectToNowhere(kObjR00BranchInBowl);
	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
}

// Light the branch in the bowl with the lighter: the smoke sets off the smoke alarm, and the cops come in
void GameDarkHalf::r0_lightBranchInBowl() {
	static const char *const kSmokePictures1[3] = { "smoke0.pcx", "smoke1.pcx", "smoke2.pcx" };
	static const char *const kSmokePictures2[3] = { "smoke3.pcx", "smoke4.pcx", "smoke5.pcx" };

	if (!(_gameFlags3 & 0x800) || _chapter < 4) {
		displayText(1072);
		return;
	}

	if (_isInventoryOpen)
		toggleInventory();

	displayCharacterSpriteAction(0, 7);
	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	displayCharacterSpriteAction(5, 0);

	for (int i = 0; i < 3; ++i) {
		_vm->drawImageToScreen(kra00Gxl, kSmokePictures1[i], 117, 37);
		_vm->waitMillis(200);
	}
	for (int j = 0; j < 6; ++j) {
		for (int i = 0; i < 3; ++i) {
			_vm->drawImageToScreen(kra00Gxl, kSmokePictures2[i], 117, 37);
			_vm->waitMillis(200);
		}
	}
	for (int i = 2; i >= 0; --i) {
		_vm->drawImageToScreen(kra00Gxl, kSmokePictures1[i], 117, 37);
		_vm->waitMillis(200);
	}
	delete kra00Gxl;

	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
	_vm->playSound("alarm.snd", true, 9000);
	displayText(1128);
	_gameFlags3 |= 0x2000;
}

// Use the scalpel with the ropes: Liz is free
void GameDarkHalf::r0_cutRopes() {
	static const char *const kUntiePictures[12] = {
		"untie0.pcx", "untie1.pcx", "untie2.pcx", "untie3.pcx", "untie4.pcx", "untie5.pcx",
		"untie6.pcx", "untie7.pcx", "untie8.pcx", "untie9.pcx", "untie10.pcx", "untie11.pcx"
	};

	displayText(1138);
	playAnimation("kra00", kUntiePictures, 12, 216, 49, 75);
	_gameFlags4 |= 0x100;
	moveObjectToNowhere(kObjR00Liz);
	moveObjectToNowhere(kObjR00Ropes);
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
}

// Use the molotov cocktail with the bookcase, once Liz is free: the study blows up
void GameDarkHalf::r0_throwMolotovCocktail() {
	static const char *const kExplosionPictures[26] = {
		"xplod0.pcx", "xplod1.pcx", "xplod2.pcx", "xplod3.pcx", "xplod4.pcx", "xplod5.pcx", "xplod6.pcx",
		"xplod7.pcx", "xplod8.pcx", "xplod9.pcx", "xplod10.pcx", "xplod11.pcx", "xplod12.pcx", "xplod13.pcx",
		"xplod14.pcx", "xplod15.pcx", "xplod16.pcx", "xplod17.pcx", "xplod18.pcx", "xplod19.pcx", "xplod20.pcx",
		"xplod21.pcx", "xplod22.pcx", "xplod23.pcx", "xplod24.pcx", "xplod25.pcx"
	};

	if (_hotspotTextId != kObjR00Bookcase) {
		displayText(1137);
		return;
	}
	if (!(_gameFlags4 & 0x100)) {
		displayText(1136);
		return;
	}

	CursorMan.showMouse(false);
	walkTo(75, 95);
	displayCharacterSpriteAction(5, 0);
	// Original bug: the table of the original has 26 pictures but only 25 are played. We now use that extra frame.
	// Improvement compared to the original: the original has no delay, the speed depended on the CPU
	playAnimation("kra00", kExplosionPictures, 26, 62, 14, 50);	// CHECKME: delay
	_gameFlags4 |= 0x400;
	moveObjectToNowhere(kObjR00Plant);
	moveObjectToNowhere(kObjR00Bookcase);
	moveObjectToRoom(kObjR00HoleInWall, 0);
	moveObjectToNowhere(kObjR03Bookcase);
	moveObjectToRoom(kObjR03LivingRoom, 3);
	_inventoryItems[kItemMolotovCocktail].locationId = -2;
	displayText(1139);
	refreshBackground(_roomNumber, _thadX, _thadY, 5, false);
	CursorMan.showMouse(true);
}

void GameDarkHalf::r0_talkToLiz() {
	beginDialog("misc2.txt");
	if (_gameFlags4 & 0x200) {
		displayDialog(14, false, 0, false, nullptr, 0);
	} else {
		displayDialog(13, false, 0, false, nullptr, 0);
		_gameFlags4 |= 0x200;
	}
	_vm->waitMillis(3000);
	endDialog();
	displayKeybdn();
}

// Use the phone: dial (call Reggie or Miriam), or pick it up (answer it when it rings)
void GameDarkHalf::r0_usePhone(bool dial) {
	static const char *const kPickUpPictures[2] = { "phone0.pcx", "phone1.pcx" };
	static const char *const kEarPictures[1] = { "phone4.pcx" };
	static const char *const kHangUpPictures[2] = { "phone1.pcx", "phone0.pcx" };

	if (_gameFlags4 & 0x40) {
		displayText(1188);
		return;
	}

	int dialogTextId = 0;
	if (dial) {
		if (_chapter == 4) {
			displayText(1126);
			return;
		}
		if (_gameFlags2 & 2) {
			// Miriam: number disconnected
			displayText(1097);
			dialogTextId = 68;
		} else {
			// Reggie: answering machine
			dialogTextId = 51;
			displayText(1058);
		}
	} else {
		if (_chapter == 4)
			displayText(1125);
		else if (_gameFlags2 & 1)
			displayText(1098);
	}

	_vm->waitMillis(1000);
	CursorMan.showMouse(false);
	playAnimation("kra00", kPickUpPictures, 2, 135, 49, 300);
	if (dial)
		r0_dialPhone();
	playAnimation("kra00", kEarPictures, 1, 135, 49, 200);

	if (_gameFlags2 & 1) {
		// The phone was ringing
		_gameFlags2 &= ~1;
		if (_gameFlags3 & 0x200) {
			phoneCallGeorgeAgentDead();
		} else {
			phoneCallMiriam();
			guess_townMapLocations[3] = 1;
			guess_townMapLocations[1] = 1;
			guess_townMapLocations[0] = 1;
			_gameFlags2 |= 2;
		}
	} else if (dial) {
		beginDialog("misc.txt");
		displayDialog(dialogTextId, false, 0, false, nullptr, 0);
		_vm->waitMillis(5000);
		displayDialog(dialogTextId + 1, true, 0, false, nullptr, 1);
		_vm->waitMillis(1000);
		endDialog();
	} else {
		displayText(1017);
	}

	_vm->waitMillis(1000);
	playAnimation("kra00", kHangUpPictures, 2, 135, 49, 300);
	// The original closes the library of the room here (GXCLOSELIB(_roomLib)), which looks like an original bug
	displayKeybdn();
	CursorMan.showMouse(true);
}

void GameDarkHalf::r0_dialPhone() {
	static const char *const kDialPictures[2] = { "phone2.pcx", "phone3.pcx" };

	for (int i = 0; i < 3; ++i)
		playAnimation("kra00", kDialPictures, 2, 135, 49, 200);
	playAnimation("kra00", kDialPictures, 1, 135, 49, 200);
	_vm->playSound("dial.snd", true, 10000);
}

// Pictures of a library displayed one after the other over the room (copied each time on the work surface),
// then the room is restored
void GameDarkHalf::playAnimation(const char *libName, const char *const *frames, int count, int x, int y, int delay) {
	GxlArchive *gxl = new GxlArchive(libName);
	for (int i = 0; i < count; ++i) {
		restoreBackgroundFromWork();
		drawRoomImage(gxl, frames[i], x, y);
		displayBackground();
		_vm->waitMillis(delay);
	}
	delete gxl;
	restoreBackgroundFromWork();
}

void GameDarkHalf::restoreBackgroundFromWork() {
	_backgroundSurface->drawSurface(_workSurface, 0, 0);
}

void GameDarkHalf::r1_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		if (_hotspotTextId == kObjR01Mirror) {
			r1_lookInMirror();
		} else {
			// Improvement: The original had a bug: the test is written with '&' instead of '&&' ((id == 29) & _gameFlags1 & 0x4000),
			// so it's always false and the description of the bed was always displayed. 
			// This is fixed so that it eventually displays "Liz is already in bed" when it's the case.
			const bool isBed = (_hotspotTextId == kObjR01Bed);
			if (isBed && (_gameFlags1 & 0x4000))
				displayText(1092);
			else
				displayText(_hotspotTextId);
		}
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == kObjR01LivingRoom)
			refreshBackground(0, 95, 95, 0, true);
		break;
	case kVerbOpen:
		if (_hotspotTextId == kObjR01Drawer)
			r1_openCloseDrawer(true);
		else if (_hotspotTextId == kObjR01Closet)
			r1_openCloseCloset(true);
		else if (_hotspotTextId == kObjR01Window)
			displayText(1059);
		break;
	case kVerbClose:
		if (_hotspotTextId == kObjR01Drawer)
			r1_openCloseDrawer(false);
		else if (_hotspotTextId == kObjR01Closet)
			r1_openCloseCloset(false);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR01Shirt)
			r1_pickUpShirt();
		else if (_hotspotTextId == kObjR01WhiskeyBottle)
			r1_putBottleInCloset(false);
		else if (_hotspotTextId == kObjR01Pistol)
			r1_putPistolInCloset(false);
		else if (_hotspotTextId == kObjR01Note)
			r1_pickUpNote();
		break;
	case kVerbSearch:
		if (_hotspotTextId == kObjR01Jacket) {
			r1_searchJacket();
		} else if (_hotspotTextId == kObjR01Bed && (_gameFlags1 & 0x4000)) {
			displayText(1092);
		} else if (_hotspotTextId == kObjR01Closet) {
			if (!(_gameFlags0 & 0x400)) {
				displayText(1070);
			} else if (_inventoryItems[kItemBloodyWhiskeyBottle].locationId == 1 && _inventoryItems[kItemPistol].locationId == 1) {
				displayText(1184);
			} else if (_inventoryItems[kItemBloodyWhiskeyBottle].locationId == 1) {
				displayText(1185);
			} else if (_inventoryItems[kItemPistol].locationId == 1) {
				displayText(1186);
			} else {
				displayText(1051);
			}
		} else {
			displayText(1051);
		}
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR01Closet && _firstObjectId == inventoryHotspotId(kItemBloodyWhiskeyBottle))
			r1_putBottleInCloset(true);
		else if (_hotspotTextId == kObjR01Closet && _firstObjectId == inventoryHotspotId(kItemPistol))
			r1_putPistolInCloset(true);
		else if (_hotspotTextId == kObjR01Lamp)
			r1_turnOffLamp();
		else if (_hotspotTextId == kObjR01Bed)
			displayText(1167);
		else
			displayText(1063);
		break;
	case kVerbPush:
	case kVerbTalkTo:
		if (_hotspotTextId == kObjR01Liz)
			displayText(1156);
		break;
	case kVerbGiveTo:
		displayText(1063);
		break;
	default:
		break;
	}
}

// The reflection is drawn in the mirror while Thad is displayed, then the room is redrawn in the background
void GameDarkHalf::r1_lookInMirror() {
	GxlArchive *kra01Gxl = new GxlArchive("kra01");
	drawRoomImage(kra01Gxl, "mirror.pcx", 62, 43);
	displayCharacterSpriteAction(2, 0);
	drawRoomImage(kra01Gxl, "backg.pcx", 0, 0);
	r1_refreshRoomBackground_proc(kra01Gxl);
	delete kra01Gxl;
	displayText(_hotspotTextId);
}

void GameDarkHalf::r1_openCloseDrawer(bool open) {
	if (!open && !(_gameFlags0 & 0x100)) {
		displayText(1054);
		return;
	}
	if (open && (_gameFlags0 & 0x100)) {
		displayText(1053);
		return;
	}

	displayCharacterSpriteAction(0, 6);
	if (open) {
		_gameFlags0 |= 0x100;
		if (!(_gameFlags6 & 8)) {
			moveObjectToRoom(kObjR01Shirt, 1);
			moveObjectToNowhere(kObjR01Drawer);
		}
	} else {
		// The drawer and the shirt aren't restored
		_gameFlags0 &= ~0x100;
	}
	refreshBackground(1, _thadX, _thadY, _thadDirection, false);
	displayText(1065);
}

void GameDarkHalf::r1_openCloseCloset(bool open) {
	if (!open && !(_gameFlags0 & 0x400)) {
		displayText(1054);
		return;
	}
	if (open && (_gameFlags0 & 0x400)) {
		displayText(1053);
		return;
	}

	if (open)
		_gameFlags0 |= 0x400;
	else
		_gameFlags0 &= ~0x400;

	GxlArchive *kra01Gxl = new GxlArchive("kra01");
	if (open) {
		if (_inventoryItems[kItemBloodyWhiskeyBottle].locationId == 1)
			moveObjectToRoom(kObjR01WhiskeyBottle, 1);
		if (_inventoryItems[kItemPistol].locationId == 1)
			moveObjectToRoom(kObjR01Pistol, 1);
		if (_chapter > 2 && !(_gameFlags7 & 0x1000))
			moveObjectToRoom(kObjR01Jacket, 1);
	} else {
		moveObjectToNowhere(kObjR01WhiskeyBottle);
		moveObjectToNowhere(kObjR01Pistol);
		moveObjectToNowhere(kObjR01Jacket);
		drawRoomImage(kra01Gxl, "closet1.pcx", 136, 41);
	}

	displayCharacterSpriteAction(3, 6);
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	delete kra01Gxl;
	displayText(1065);
}

void GameDarkHalf::r1_pickUpShirt() {
	_gameFlags6 |= 8;
	_inventoryItems[kItemCleanShirt].locationId = -1;
	moveObjectToNowhere(kObjR01Shirt);
	moveObjectToRoom(kObjR01Drawer, 1);
	refreshBackground(1, _thadX, _thadY, _thadDirection, false);
	displayText(1065);
}

// Puts the bloody whiskey bottle in the closet, or takes it back
void GameDarkHalf::r1_putBottleInCloset(bool put) {
	if (!(_gameFlags0 & 0x400)) {
		displayText(1070);
		return;
	}

	displayCharacterSpriteAction(0, 4);
	if (put) {
		moveObjectToRoom(kObjR01WhiskeyBottle, 1);
		_inventoryItems[kItemBloodyWhiskeyBottle].locationId = 1;
	} else {
		moveObjectToNowhere(kObjR01WhiskeyBottle);
		_inventoryItems[kItemBloodyWhiskeyBottle].locationId = -1;
	}
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	displayText(put ? 1113 : 1065);
}

// Puts the pistol in the closet, or takes it back
void GameDarkHalf::r1_putPistolInCloset(bool put) {
	if (!(_gameFlags0 & 0x400)) {
		displayText(1070);
		return;
	}

	displayCharacterSpriteAction(0, 4);
	if (put) {
		moveObjectToRoom(kObjR01Pistol, 1);
		_inventoryItems[kItemPistol].locationId = 1;
	} else {
		moveObjectToNowhere(kObjR01Pistol);
		_inventoryItems[kItemPistol].locationId = -1;
	}
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	displayText(put ? 1113 : 1065);
}

// The note from Liz
void GameDarkHalf::r1_pickUpNote() {
	displayText(1091);
	moveObjectToNowhere(kObjR01Note);
	_inventoryItems[kItemNoteFromLiz].locationId = -1;
	_gameFlags7 |= 2;
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
}

// Nine dollars in the pocket of Liz's jacket
void GameDarkHalf::r1_searchJacket() {
	displayCharacterSpriteAction(0, 6);
	displayText(1090);
	moveObjectToNowhere(kObjR01Jacket);
	_moneyAmount += 9;
	_inventoryItems[kItemMoney].locationId = -1;
	_gameFlags7 |= 0x1000;
}

// Thad goes to sleep: end of the chapter
void GameDarkHalf::r1_turnOffLamp() {
	if (!(_gameFlags1 & 0x1000)) {
		displayText(1086);
		return;
	}
	if (_gameFlags1 & 0x2000) {
		displayText(1169);
		return;
	}

	displayCharacterSpriteAction(0, 7);
	CursorMan.showMouse(false);
	_vm->_screen->fillRect(0, 0, 320, 200, 0);

	if (_chapter != 3) {
		// Next morning, Liz is up
		_gameFlags0 |= 0x20;
		_gameFlags1 &= ~0x4000;
	}
	_gameFlags1 &= ~0x1000;

	if (_chapter == 1) {
		_gameFlags0 |= 8;
		guess_townMapLocations[0] = 0;
		guess_townMapLocations[1] = 0;
		guess_townMapLocations[4] = 0;
		moveObjectToNowhere(kObjR09Body);
		moveObjectToNowhere(kObjR07Digger);
	} else if (_chapter == 2) {
		guess_townMapLocations[0] = 0;
		guess_townMapLocations[4] = 0;
		moveObjectToRoom(kObjR01Jacket, 1);
		moveObjectToRoom(kObjR01Note, 1);
		// The phone rings
		_gameFlags2 |= 1;
	} else if (_chapter == 3) {
		// The phone rings at four in the morning
		_gameFlags2 |= 1;
		_gameFlags3 |= 0x200;
	}

	playChapterEndCutscene();
	++_chapter;
	if (_chapter != 4) {
		GxlArchive *kra01Gxl = new GxlArchive("kra01");
		_vm->drawImageToScreen(kra01Gxl, "text.pcx", 76, 54);
		delete kra01Gxl;
	}

	_vm->waitMillis(2000);
	refreshBackground(1, 215, 115, 0, true);
	CursorMan.showMouse(true);
}

void GameDarkHalf::playChapterEndCutscene() {
	switch (_chapter) {
	case 1:
		chapter1EndCutscene();
		break;
	case 2:
		chapter2EndCutscene();
		break;
	case 3:
		chapter3EndCutscene();
		break;
	default:
		break;
	}
}

// End of chapter (kfa04.gxl): Thad's nightmare. The black and white photo of the surgery, then the birds appear over it
// at random. From chapter 2, the wedding photo is covered with blood. In chapter 3, Liz appears.
// Not a function of the original: the beginning, common to the three chapters
void GameDarkHalf::beginChapterEndNightmare(GxlArchive *kfa04Gxl) {
	WWSurface *birdsSurface = kfa04Gxl->loadSurface("grybirds.pcx");
	_vm->_screen->clear(0);
	_vm->paletteFadeOut(0, 256, 2);
	_vm->stopMusic();
	_vm->changeMusic("o_r_.xmi");
	_vm->drawImageToScreen(kfa04Gxl, "surgbw.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 2);
	_vm->waitMillis(3000);
	_vm->drawRandomEffect(birdsSurface, 0, 15, 2, 2);
	_vm->waitMillis(3000);
	delete birdsSurface;
}

// Not a function of the original: the wedding photo covered with blood (chapters 2 and 3)
void GameDarkHalf::chapterEndBloodyWedding(GxlArchive *kfa04Gxl) {
	_vm->paletteFadeOut(0, 256, 2);
	_vm->drawImageToScreen(kfa04Gxl, "wedbw.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 2);
	_vm->waitMillis(2000);
	for (int i = 1; i <= 13; ++i) {
		_vm->drawImageToScreen(kfa04Gxl, Common::String::format("blood%d.pcx", i).c_str(), 75, 15);
		// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
		_vm->waitMillis(80);	// CHECKME: delay
	}
}

void GameDarkHalf::chapter1EndCutscene() {
	GxlArchive *kfa04Gxl = new GxlArchive("kfa04");
	beginChapterEndNightmare(kfa04Gxl);
	_vm->paletteFadeOut(0, 256, 4);
	thadWakesUp();
	delete kfa04Gxl;
}

void GameDarkHalf::chapter2EndCutscene() {
	GxlArchive *kfa04Gxl = new GxlArchive("kfa04");
	beginChapterEndNightmare(kfa04Gxl);
	chapterEndBloodyWedding(kfa04Gxl);
	_vm->paletteFadeOut(0, 256, 4);
	thadWakesUp();
	delete kfa04Gxl;
}

void GameDarkHalf::chapter3EndCutscene() {
	GxlArchive *kfa04Gxl = new GxlArchive("kfa04");
	beginChapterEndNightmare(kfa04Gxl);
	chapterEndBloodyWedding(kfa04Gxl);
	_vm->paletteFadeOut(0, 256, 2);
	_vm->drawImageToScreen(kfa04Gxl, "lizbw.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 2);
	_vm->waitMillis(2000);
	_vm->paletteFadeOut(0, 256, 4);
	thadWakesUp();
	delete kfa04Gxl;
}

// Thad wakes up after the nightmare: wakebkg.pcx, then wake1.pcx to wake3.pcx
void GameDarkHalf::thadWakesUp() {
	GxlArchive *kfa04Gxl = new GxlArchive("kfa04");
	_vm->drawImageToScreen(kfa04Gxl, "wakebkg.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 32);
	_vm->waitMillis(2000);
	// Possible improvement compared to the original: the original has no delay between these frames
	_vm->drawImageToScreen(kfa04Gxl, "wake1.pcx", 149, 44);
	_vm->waitMillis(80);	// CHECKME: delay
	_vm->drawImageToScreen(kfa04Gxl, "wake2.pcx", 150, 44);
	_vm->waitMillis(80);	// CHECKME: delay
	_vm->drawImageToScreen(kfa04Gxl, "wake3.pcx", 148, 58);
	_vm->waitMillis(2000);
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	_vm->stopMusic();
	_vm->changeMusic("bg.xmi");
	delete kfa04Gxl;
}

void GameDarkHalf::r3_handleVerb() {
	if ((_gameFlags4 & 0x4000) && _verbNumber != kVerbPickUp && _verbNumber != kVerbUse) {
		displayText(1144);
		_isSecondObjectMode = false;
		_hotspotTextId = -1;
		return;
	}

	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == kObjR03LivingRoom)
			refreshBackground(0, 205, 95, 0, true);
		break;
	case kVerbSearch:
		displayText(1051);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR03Paper)
			r3_pickUpPaper();
		else if (_hotspotTextId == kObjR03Razor)
			r3_pickUpRazor();
		else
			displayText(1060);
		break;
	case kVerbPush:
		if (_hotspotTextId == kObjR03Bookcase || _hotspotTextId == kObjR03Door)
			r3_openCloseSecretDoor(false);
		break;
	case kVerbPull:
		if (_hotspotTextId == kObjR03Bookcase || _hotspotTextId == kObjR03Door)
			r3_openCloseSecretDoor(true);
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR03Chair) {
			r3_sitOnChair();
		} else if (_hotspotTextId == kObjR03Table && _firstObjectId == inventoryHotspotId(kItemVeryDullRazor)) {
			r3_putRazorOnTable();
		} else if (_hotspotTextId == inventoryHotspotId(kItemCigaretteButts) && _firstObjectId == inventoryHotspotId(kItemCigaretteLighter)) {
			r3_lightCigaretteButt();
		} else if (_hotspotTextId == inventoryHotspotId(kItemBlankPieceOfPaper) && _firstObjectId == inventoryHotspotId(kItemPencil)) {
			if (_gameFlags1 & 0x2000)
				r3_writeInTrance(2);
			else if (_gameFlags3 & 0x100)
				r3_writeInTrance(3);
		} else {
			displayText(1063);
		}
		break;
	case kVerbGiveTo:
		displayText(1063);
		break;
	default:
		break;
	}
}

void GameDarkHalf::r3_pickUpPaper() {
	_gameFlags6 |= 0x100;
	_inventoryItems[kItemBlankPieceOfPaper].locationId = -1;
	moveObjectToNowhere(kObjR03Paper);
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	displayText(1065);
}

// George's razor: getraz.pcx and gwalkl11.pcx
void GameDarkHalf::r3_pickUpRazor() {
	GxlArchive *kra03Gxl = new GxlArchive("kra03");
	_vm->drawImageToScreen(kra03Gxl, "getraz.pcx", 148, 85);
	_vm->drawImageToScreen(kra03Gxl, "gwalkl11.pcx", 56, 79);
	delete kra03Gxl;
	_gameFlags4 &= ~0x1000;
	moveObjectToNowhere(kObjR03Razor);
}

void GameDarkHalf::r3_putRazorOnTable() {
	GxlArchive *kra03Gxl = new GxlArchive("kra03");
	_vm->drawImageToScreen(kra03Gxl, "getraz.pcx", 148, 85);
	_vm->drawImageToScreen(kra03Gxl, "gwalkl11.pcx", 56, 79);
	_vm->drawImageToScreen(kra03Gxl, "razor.pcx", 148, 94);
	delete kra03Gxl;
	_gameFlags4 |= 0x1000;
	_gameFlags4 |= 0x2000;
	moveObjectToRoom(kObjR03Razor, 3);
}

// The bookcase of the study is the secret door to the living room (bit 0x2 of _gameFlags0, as in room 0).
// The pictures with an 'a' show the paper which is still there.
void GameDarkHalf::r3_openCloseSecretDoor(bool open) {
	static const char *const kOpenPictures[5] = { "openbc0.pcx", "openbc1.pcx", "openbc2.pcx", "openbc3.pcx", "openbc4.pcx" };
	static const char *const kOpenPicturesPaper[5] = { "openbc0a.pcx", "openbc1a.pcx", "openbc2.pcx", "openbc3.pcx", "openbc4.pcx" };
	static const char *const kClosePictures[5] = { "closbc0.pcx", "closbc1.pcx", "closbc2.pcx", "closbc3.pcx", "closbc4.pcx" };
	static const char *const kClosePicturesPaper[5] = { "closbc0.pcx", "closbc1a.pcx", "closbc2a.pcx", "closbc3a.pcx", "closbc4a.pcx" };

	if ((_gameFlags0 & 2) && open) {
		displayText(1053);
		return;
	}
	if (!(_gameFlags0 & 2) && !open) {
		displayText(1054);
		return;
	}

	GxlArchive *kra03Gxl = new GxlArchive("kra03");
	CursorMan.showMouse(false);
	const bool paperTaken = (_gameFlags6 & 0x100) != 0;

	if (open) {
		walkTo(275, 125);
		_gameFlags0 |= 2;
		moveObjectToNowhere(kObjR03Paper);
		moveObjectToNowhere(kObjR03Door);
		moveObjectToRoom(kObjR03LivingRoom, 3);
		moveObjectToRoom(kObjR03Bookcase, 3);
		playAnimation("kra03", paperTaken ? kOpenPictures : kOpenPicturesPaper, 5, 228, 57, 150);
		_thadX = 235;
		_thadY = 105;
		drawRoomImage(kra03Gxl, "closbc0.pcx", 228, 57);
	} else {
		if (!paperTaken)
			moveObjectToRoom(kObjR03Paper, 3);
		moveObjectToNowhere(kObjR03LivingRoom);
		moveObjectToNowhere(kObjR03Bookcase);
		moveObjectToRoom(kObjR03Door, 3);
		for (int i = 0; i < 5; ++i) {
			drawRoomImage(kra03Gxl, paperTaken ? kClosePictures[i] : kClosePicturesPaper[i], 228, 57);
			displayCharacterSpriteAction(4, 0);
		}
		_gameFlags0 &= ~2;
	}

	CursorMan.showMouse(true);
	delete kra03Gxl;
	displayText(1065);
}

void GameDarkHalf::r3_sitOnChair() {
	static const char *const kSitPictures[6] = { "thadsit0.pcx", "thadsit1.pcx", "thadsit2.pcx", "thadsit3.pcx", "thadsit4.pcx", "thadsit5.pcx" };

	if (!(_gameFlags1 & 0x2000) && !(_gameFlags3 & 0x100)) {
		displayText(1087);
		return;
	}
	if (_gameFlags0 & 0x2000) {
		displayText(1088);
		return;
	}

	refreshBackground(_roomNumber, _thadX, _thadY, 0, false);
	displayText(1065);
	CursorMan.showMouse(false);
	playAnimation("kra03", kSitPictures, 6, 140, 68, 150);
	CursorMan.showMouse(true);
	_gameFlags0 |= 0x2000;
}

void GameDarkHalf::r3_lightCigaretteButt() {
	static const char *const kCigarettePictures[3] = { "usecig0.pcx", "usecig1.pcx", "usecig2.pcx" };

	if (!(_gameFlags0 & 0x2000)) {
		displayText(1071);
		return;
	}

	CursorMan.showMouse(false);
	playAnimation("kra03", kCigarettePictures, 3, 141, 79, 300);
	CursorMan.showMouse(true);
	_isInventoryOpen = false;
	_gameFlags0 |= 0x4000;
	displayText(1089);
}

// Pencil and blank piece of paper, while smoking at the table of the study: second (2) or third (3) message
void GameDarkHalf::r3_writeInTrance(int messageNumber) {
	if (!(_gameFlags0 & 0x4000)) {
		displayText(1073);
		return;
	}

	CursorMan.showMouse(false);
	GxlArchive *kra03Gxl = new GxlArchive("kra03");
	_vm->drawImageToScreen(kra03Gxl, "usepen.pcx", 141, 79);
	delete kra03Gxl;

	_inventoryItems[kItemBlankPieceOfPaper].locationId = -2;
	_inventoryItems[kItemPaperWithMessage].locationId = -1;
	tranceCutscene();
	if (messageNumber == 2) {
		_gameFlags1 &= ~0x2000;
		_gameFlags5 |= 8;
		displayTrancePaper2(true);
	} else {
		_gameFlags3 &= ~0x100;
		_gameFlags5 |= 0x10;
		displayTrancePaper3(true);
	}
	CursorMan.showMouse(true);
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
}

// Thad falls into a trance and writes (kfa00.gxl): his head and his arm move over trancbkg.pcx
void GameDarkHalf::tranceCutscene() {
	GxlArchive *kfa00Gxl = new GxlArchive("kfa00");
	clearWholeTextArea();
	WWSurface *backgroundSurface = kfa00Gxl->loadSurface("trancbkg.pcx");
	WWSurface *head1Surface = kfa00Gxl->loadSurface("head1.pcx");
	WWSurface *head6Surface = kfa00Gxl->loadSurface("head6.pcx");
	WWSurface *head7Surface = kfa00Gxl->loadSurface("head7.pcx");
	WWSurface *armSurface = kfa00Gxl->loadSurface("arm.pcx");

	_vm->drawSpiralEffect(backgroundSurface, 0, 0, 5, 5);

	for (int i = 0; i < 2; ++i) {
		_vm->_screen->drawSurface(backgroundSurface, 0, 0);
		_vm->waitMillis(300);
		_vm->_screen->drawSurface(armSurface, 85, 48);
		_vm->waitMillis(300);
		_vm->_screen->drawSurface(backgroundSurface, 0, 0);
		_vm->waitMillis(300);
		// Possible original bug: head1.pcx is displayed with a height of 158 lines (up to y 157), while the picture is 58 lines high
		_vm->_screen->drawSurface(head1Surface, 129, 0);
		_vm->waitMillis(300);
	}

	for (int i = 2; i <= 6; ++i) {
		_vm->drawImageToScreen(kfa00Gxl, Common::String::format("head%d.pcx", i).c_str(), 129, 0);
		// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
		_vm->waitMillis(80);	// CHECKME: delay
	}
	_vm->drawImageToScreen(kfa00Gxl, "head7.pcx", 148, 0);
	_vm->_screen->drawSurface(armSurface, 85, 48);
	_vm->waitMillis(300);
	_vm->_screen->drawSurface(backgroundSurface, 0, 0);
	_vm->waitMillis(300);

	for (int i = 0; i < 6; ++i) {
		_vm->drawImageToScreen(kfa00Gxl, "head7.pcx", 148, 0);
		_vm->_screen->drawSurface(head6Surface, 129, 0);
		_vm->waitMillis(300);
		_vm->_screen->drawSurface(head7Surface, 148, 0);
		_vm->waitMillis(50);
	}

	delete backgroundSurface;
	delete armSurface;
	delete head1Surface;
	delete head6Surface;
	delete head7Surface;
	delete kfa00Gxl;
}

// Not a function of the original: the three trance papers are displayed the same way.
// The paper rises from the bottom of the room area (y 161 to 19). When it has just been written, the pen scratches
// and the screen is cleared after it. Otherwise (look at the paper), the room is displayed again.
void GameDarkHalf::displayTrancePaper(const char *filename, bool justWritten) {
	GxlArchive *kfa00Gxl = new GxlArchive("kfa00");
	WWSurface *paperSurface = kfa00Gxl->loadSurface(filename);
	if (justWritten)
		_vm->playSound("scrat.snd", true, 9000);

	for (int y = 161; y > 18; --y) {
		const Graphics::Surface part = paperSurface->getSubArea(Common::Rect(0, 0, 224, 162 - y));
		_vm->_screen->drawSurface(&part, 46, y);
		_vm->waitMillis(50);
	}

	delete paperSurface;
	delete kfa00Gxl;
	_vm->waitMillis(4000);

	if (justWritten) {
		_vm->paletteFadeOut(0, 256, 2);
		_vm->_screen->clear(0);
		_vm->paletteFadeIn(0, 256, 2);
	} else {
		refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
		displayKeybdn();
	}
}

void GameDarkHalf::displayTrancePaper1(bool justWritten) {
	displayTrancePaper("paper1.pcx", justWritten);
}

void GameDarkHalf::displayTrancePaper2(bool justWritten) {
	displayTrancePaper("paper2.pcx", justWritten);
}

void GameDarkHalf::displayTrancePaper3(bool justWritten) {
	displayTrancePaper("paper3.pcx", justWritten);
}

// "Meanwhile" after the first trance (kfa02.gxl): the Toronado is parked outside Fred's building (misc.txt 90)
void GameDarkHalf::cutsceneMeanwhileFred() {
	CursorMan.showMouse(false);
	GxlArchive *kfa02Gxl = new GxlArchive("kfa02");
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("meanwhil.xmi");
	_vm->drawImageToScreen(kfa02Gxl, "fredbkg.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 2);
	beginDialog("misc.txt");
	displayDialog(90, false, 0, false, nullptr, 0);
	_vm->waitMillis(8000);
	endDialog();
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	delete kfa02Gxl;
	_vm->stopMusic();
	_vm->changeMusic("bg.xmi");
	CursorMan.showMouse(true);
}

void GameDarkHalf::r21_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == kObjR21HardwareGuy) {
			if (_chapter < 3 || (_gameFlags3 & 8))
				r21_talkToHardwareGuy();
			else
				r21_hardwareGuyGivesNote();
		}
		break;
	case kVerbOpen:
		if (_hotspotTextId == kObjR21Door)
			refreshBackground(10, 285, 85, 0, true);
		else
			displayText(1165);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR21Note)
			r21_pickUpNote();
		else if (_hotspotTextId == kObjR21Crowbar)
			r21_pickUpCrowbar();
		else if (_hotspotTextId == kObjR21CashRegister)
			displayText(1048);
		else if (_hotspotTextId == kObjR21Saws)
			displayText(1154);
		else if (_hotspotTextId == kObjR21Crowbars)
			displayText(1165);
		else
			displayText(1060);
		break;
	case kVerbGiveTo:
		if (_hotspotTextId == kObjR21HardwareGuy && _firstObjectId == inventoryHotspotId(kItemMoney))
			r21_buyCrowbar();
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR21CashRegister)
			displayText(1144);
		else
			displayText(1165);
		break;
	default:
		break;
	}
}

// The note from George
void GameDarkHalf::r21_pickUpNote() {
	displayText(1065);
	displayCharacterSpriteAction(1, 1);
	_vm->waitMillis(500);
	_gameFlags7 |= 0x80;
	_inventoryItems[kItemNoteFromGeorge].locationId = -1;
	moveObjectToNowhere(kObjR21Note);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

void GameDarkHalf::r21_pickUpCrowbar() {
	displayText(1065);
	_gameFlags7 |= 0x100;
	_inventoryItems[kItemCrowbar].locationId = -1;
	moveObjectToNowhere(kObjR21Crowbar);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

// Give the money to the hardware guy: nine dollars for a crowbar
void GameDarkHalf::r21_buyCrowbar() {
	if (_moneyAmount < 9) {
		displayText(1112);
		return;
	}

	CursorMan.showMouse(false);
	displayCharacterSpriteAction(1, 1);
	GxlArchive *kra21Gxl = new GxlArchive("kra21");
	_vm->drawImageToScreen(kra21Gxl, "tmoney.pcx", 47, 40);
	_vm->waitMillis(1000);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);

	_moneyAmount -= 9;
	if (_moneyAmount == 0)
		_inventoryItems[kItemMoney].locationId = -2;

	beginDialog("misc.txt");
	displayDialog(117, false, 0, false, nullptr, 0);
	_vm->drawImageToScreen(kra21Gxl, "point.pcx", 47, 40);
	delete kra21Gxl;
	_vm->waitMillis(1000);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
	_vm->waitMillis(4000);
	endDialog();
	displayKeybdn();
	// The crowbar can now be taken from the rack
	moveObjectToRoom(kObjR21Crowbar, 21);
	CursorMan.showMouse(true);
}

void GameDarkHalf::r21_talkToHardwareGuy() {
	static const int16 kChoicesWithPistol[3] = { 34, 35, 36 };
	static const int16 kChoices[3] = { 34, 35, 37 };
	static const int16 kChoicesChapter3[3] = { 34, 35, 115 };
	static const char *const kSequence = "1a2b4a5b6a8b9a10b11a12b13a15b19a";

	beginDialog("misc.txt");
	CursorMan.showMouse(false);
	displayDialog((_chapter > 2) ? 114 : 33, false, 0, false, nullptr, 0);
	r21_animateHardwareGuyTalking(20, kSequence);
	_vm->waitMillis(3000);

	// The third choice depends on the chapter, and on the pistol in Thad's pocket
	const int16 *choices;
	if (_chapter > 2)
		choices = kChoicesChapter3;
	else if (_inventoryItems[kItemPistol].locationId == -1)
		choices = kChoicesWithPistol;
	else
		choices = kChoices;
	displayDialog(34, false, 1, false, choices, 0);
	const int choice = selectDialogChoice(choices);

	displayDialog(choice, false, 0, true, nullptr, 1);
	_vm->waitMillis(2000);
	displayDialog((choice == 115) ? 116 : choice + 4, true, 0, false, nullptr, 0);
	r21_animateHardwareGuyTalking(10, kSequence);
	_vm->waitMillis(3000);

	endDialog();
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
	displayKeybdn();
	CursorMan.showMouse(true);
}

// From chapter 3, until the note is given (bit 0x8 of _gameFlags3)
void GameDarkHalf::r21_hardwareGuyGivesNote() {
	static const char *const kSequence = "1a2b4a5b6a8b9a10b11a12b13a";

	CursorMan.showMouse(false);
	beginDialog("misc.txt");
	displayDialog(113, false, 0, false, nullptr, 0);
	r21_animateHardwareGuyTalking(13, kSequence);
	endDialog();
	r21_hardwareGuyHandsNote();
	_vm->waitMillis(4000);
	displayKeybdn();
	CursorMan.showMouse(true);
}

// given0.pcx to given2.pcx, then the note is on the counter
void GameDarkHalf::r21_hardwareGuyHandsNote() {
	static const char *const kGivePictures[3] = { "given0.pcx", "given1.pcx", "given2.pcx" };

	GxlArchive *kra21Gxl = new GxlArchive("kra21");
	CursorMan.showMouse(false);
	for (int i = 0; i < 3; ++i) {
		_vm->drawImageToScreen(kra21Gxl, kGivePictures[i], 47, 40);
		_vm->waitMillis(200);
	}
	drawRoomImage(kra21Gxl, "note.pcx", 70, 62);
	delete kra21Gxl;
	CursorMan.showMouse(true);

	_gameFlags3 |= 8;
	moveObjectToRoom(kObjR21Note, 21);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

// mantalk0.pcx / mantalk1.pcx, or mantalk2.pcx / mantalk3.pcx from chapter 3
void GameDarkHalf::r21_animateHardwareGuyTalking(int duration, const char *sequence) {
	static const char *const kPictures[2] = { "mantalk0.pcx", "mantalk1.pcx" };
	static const char *const kPicturesChapter3[2] = { "mantalk2.pcx", "mantalk3.pcx" };
	playLipSyncAnimation("kra21", (_chapter < 3) ? kPictures : kPicturesChapter3, 2, 47, 40, duration, sequence);
}

void GameDarkHalf::r4_r24_r25_handleVerb() {
	if (_roomNumber == 24) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR24Door) {
				// The foyer is displayed with the arrival of the elevator
				displayCharacterSpriteAction(0, 6);
				_gameFlags2 |= 4;
				refreshBackground(25, 215, 85, 1, false);
				_gameFlags2 &= ~4;
			}
			break;
		case kVerbClose:
			if (_hotspotTextId == kObjR24Door)
				displayText(1054);
			break;
		case kVerbSearch:
			if (_hotspotTextId == kObjR24Flowerbed)
				displayText(1051);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 25) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR25Door)
				refreshBackground(4, 295, 105, 1, true);
			else if (_hotspotTextId == kObjR25SealedDoor)
				displayText(1062);
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR25Elevator)
				displayText(1178);
			else if (_hotspotTextId == kObjR25SealedDoor && _firstObjectId == inventoryHotspotId(kItemCrowbar))
				r25_breakSeal();
			else if (_hotspotTextId == kObjR25Couch)
				displayText(1173);
			else
				displayText(1063);
			break;
		case kVerbClose:
			if (_hotspotTextId == kObjR25Door)
				displayText(1054);
			break;
		case kVerbPickUp:
			if (_hotspotTextId == kObjR25Paper)
				r25_pickUpPaper();
			else if (_hotspotTextId == kObjR25Plant)
				displayText(1172);
			break;
		case kVerbPush:
			if (_hotspotTextId == kObjR25Button)
				r25_takeElevator();
			break;
		case kVerbGiveTo:
			displayText(1063);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 4) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbPickUp:
			if (_hotspotTextId == kObjR04Tissue)
				r4_pickUpTissue();
			else if (_hotspotTextId == kObjR04FireplacePoker)
				r4_pickUpPoker();
			else if (_hotspotTextId == kObjR04Vase)
				displayText(1048);
			else if (_hotspotTextId == kObjR04BirdWhistle)
				r4_pickUpBirdWhistle();
			break;
		case kVerbTalkTo:
			if (_hotspotTextId == kObjR04George)
				r4_talkToGeorge();
			break;
		case kVerbUse: {
			const bool isWaterContainer = _firstObjectId == inventoryHotspotId(kItemGlass) || _firstObjectId == inventoryHotspotId(kItemStein)
				|| _firstObjectId == inventoryHotspotId(kItemGlassOfWater) || _firstObjectId == inventoryHotspotId(kItemSteinOfWater);
			if (_hotspotTextId == kObjR04Fishtank) {
				if (isWaterContainer)
					r4_fillWithWater();
				else
					displayText(1063);
			} else if (_hotspotTextId == kObjR04Vase) {
				if (isWaterContainer)
					r4_pourWaterInVase();
				else
					displayText(1063);
			} else if (_hotspotTextId == kObjR04George) {
				if (_firstObjectId == inventoryHotspotId(kItemCamera))
					r4_photographGeorge();
				else if (_firstObjectId == inventoryHotspotId(kItemFireplacePoker))
					r4_hitGeorgeWithPoker();
				else
					displayText(1063);
			} else {
				displayText(1063);
			}
			break;
		}
		case kVerbOpen:
			if (_hotspotTextId == kObjR04Door) {
				if (_gameFlags2 & 0x80) {
					displayText(1109);
				} else if (_gameFlags2 & 0x40) {
					refreshBackground(25, 125, 105, 3, false);
					displayKeybdn();
				} else {
					r4_georgeAppears();
				}
			}
			break;
		case kVerbGiveTo:
			displayText(1063);
			break;
		case kVerbSearch:
			if (_hotspotTextId == kObjR04Vase)
				displayText((_gameFlags7 & 0x10) ? 1023 : 1179);
			break;
		default:
			break;
		}
	}
}

// Use the crowbar with the sealed door of Miriam's apartment
void GameDarkHalf::r25_breakSeal() {
	displayText(1065);
	_gameFlags3 |= 0x80;
	moveObjectToNowhere(kObjR25SealedDoor);
	moveObjectToRoom(kObjR25Door, 25);
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
}

void GameDarkHalf::r25_pickUpPaper() {
	displayCharacterSpriteAction(0, 2);
	displayText(1065);
	_gameFlags7 |= 0x40;
	_inventoryItems[kItemBlankPieceOfPaper].locationId = -1;
	moveObjectToNowhere(kObjR25Paper);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

// Push the button: the elevator takes Thad back to the street. The first time, the police seal Miriam's door.
void GameDarkHalf::r25_takeElevator() {
	static const char *const kPushButtonPictures[3] = { "pushbtn0.pcx", "pushbtn1.pcx", "pushbtn2.pcx" };
	static const char *const kEnterElevatorPictures[10] = {
		"enterel0.pcx", "enterel1.pcx", "enterel2.pcx", "enterel3.pcx", "enterel4.pcx",
		"enterel5.pcx", "enterel6.pcx", "enterel7.pcx", "enterel8.pcx", "enterel9.pcx"
	};
	static const char *const kCloseElevatorPictures[6] = { "openel5.pcx", "openel4.pcx", "openel3.pcx", "openel2.pcx", "openel1.pcx", "openel0.pcx" };

	CursorMan.showMouse(false);
	playAnimation("kra25", kPushButtonPictures, 3, 207, 32, 150);
	_vm->waitMillis(2000);
	playAnimation("kra25", kEnterElevatorPictures, 10, 207, 32, 150);
	playAnimation("kra25", kCloseElevatorPictures, 6, 207, 32, 150);
	CursorMan.showMouse(true);
	_vm->waitMillis(1000);

	if (!(_gameFlags2 & 2)) {
		moveObjectToNowhere(kObjR25Door);
		moveObjectToRoom(kObjR25SealedDoor, 25);
		_gameFlags3 |= 0x40;
		guess_townMapLocations[3] = 1;
		guess_townMapLocations[1] = 1;
		guess_townMapLocations[0] = 1;
		_gameFlags2 |= 8;
	}

	refreshBackground(24, 195, 95, 0, false);
}

void GameDarkHalf::r4_pickUpTissue() {
	walkTo(195, 115);
	displayCharacterSpriteAction(0, 2);
	displayText(1065);
	_gameFlags7 |= 8;
	_inventoryItems[kItemWadOfTissue].locationId = -1;
	moveObjectToNowhere(kObjR04Tissue);
	refreshBackground(_roomNumber, _thadX, _thadY, 0, false);
}

void GameDarkHalf::r4_pickUpPoker() {
	walkTo(55, 125);
	displayCharacterSpriteAction(0, 2);
	displayText(1065);
	_gameFlags7 |= 4;
	_inventoryItems[kItemFireplacePoker].locationId = -1;
	moveObjectToNowhere(kObjR04FireplacePoker);
	refreshBackground(_roomNumber, _thadX, _thadY, 0, false);
}

void GameDarkHalf::r4_pickUpBirdWhistle() {
	displayCharacterSpriteAction(0, 8);
	displayText(1065);
	_gameFlags7 |= 0x10;
	_inventoryItems[kItemBirdWhistle].locationId = -1;
	moveObjectToNowhere(kObjR04BirdWhistle);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

// Use a glass or a stein with the fishtank: fwater0.pcx to fwater4.pcx
void GameDarkHalf::r4_fillWithWater() {
	static const char *const kFillPictures[5] = { "fwater0.pcx", "fwater1.pcx", "fwater2.pcx", "fwater3.pcx", "fwater4.pcx" };

	if (_gameFlags2 & 0x10) {
		displayText(1101);
		return;
	}
	if (_vaseWaterCount >= 2) {
		displayText(1102);
		return;
	}

	CursorMan.showMouse(false);
	if (_isInventoryOpen)
		toggleInventory();
	playAnimation("kra04", kFillPictures, 5, 233, 48, 200);
	CursorMan.showMouse(true);
	_gameFlags2 |= 0x10;

	// Original quirk: with a glass or a stein which is already full, the animation is played but nothing changes
	if (_firstObjectId == inventoryHotspotId(kItemGlass)) {
		_inventoryItems[kItemGlass].locationId = -2;
		_inventoryItems[kItemGlassOfWater].locationId = -1;
	} else if (_firstObjectId == inventoryHotspotId(kItemStein)) {
		_inventoryItems[kItemStein].locationId = -2;
		_inventoryItems[kItemSteinOfWater].locationId = -1;
	}
	refreshBackground(_roomNumber, _thadX, _thadY, 2, false);
	displayText(1100);
}

void GameDarkHalf::r4_talkToGeorge() {
	CursorMan.showMouse(false);
	beginDialog("misc.txt");
	displayDialog(72, false, 0, false, nullptr, 1);
	_vm->waitMillis(2000);
	if (_gameFlags2 & 0x200) {
		displayDialog(74, true, 0, false, nullptr, 0);
	} else {
		displayDialog(73, true, 0, false, nullptr, 0);
		_gameFlags2 |= 0x200;
	}
	_vm->waitMillis(3000);
	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// Use a glass or a stein of water with the vase: the first time, the bird whistle floats up, the second time Thad can reach it
void GameDarkHalf::r4_pourWaterInVase() {
	static const char *const kPourPictures[3] = { "vwater0.pcx", "vwater1.pcx", "vwater2.pcx" };
	// Original bug: the array only contains 2 names but the animation is played with 3 frames.
	// The third one is read in the next array on the stack, which is "vwater0.pcx".
	static const char *const kFloatPictures[3] = { "vwater1.pcx", "vwater0.pcx", "vwater0.pcx" };
	static const char *const kFullPictures[3] = { "vwater3.pcx", "vwater4.pcx", "vwater5.pcx" };

	if (_vaseWaterCount >= 2) {
		displayText(1104);
		return;
	}
	if (!(_gameFlags2 & 0x10)) {
		displayText(1103);
		return;
	}
	if (_firstObjectId == inventoryHotspotId(kItemStein) || _firstObjectId == inventoryHotspotId(kItemGlass)) {
		displayText(1107);
		return;
	}

	CursorMan.showMouse(false);
	if (_isInventoryOpen)
		toggleInventory();
	++_vaseWaterCount;
	playAnimation("kra04", kPourPictures, 3, 22, 66, 200);
	_vm->waitMillis(1000);
	if (_vaseWaterCount == 2) {
		playAnimation("kra04", kFullPictures, 3, 22, 66, 200);
		displayText(1106);
		_gameFlags2 |= 0x20;
		moveObjectToRoom(kObjR04BirdWhistle, 4);
	} else {
		playAnimation("kra04", kFloatPictures, 3, 22, 66, 200);
		displayText(1105);
	}
	CursorMan.showMouse(true);
	_gameFlags2 &= ~0x10;

	if (_firstObjectId == inventoryHotspotId(kItemGlassOfWater)) {
		_inventoryItems[kItemGlassOfWater].locationId = -2;
		_inventoryItems[kItemGlass].locationId = -1;
	} else if (_firstObjectId == inventoryHotspotId(kItemSteinOfWater)) {
		_inventoryItems[kItemSteinOfWater].locationId = -2;
		_inventoryItems[kItemStein].locationId = -1;
	}
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

// Use the camera with George: camthad.pcx, then a white flash on the room area
void GameDarkHalf::r4_photographGeorge() {
	static const char *const kCameraPictures[1] = { "camthad.pcx" };

	if (!(_gameFlags2 & 0x100)) {
		displayText(1111);
		return;
	}
	if (_gameFlags2 & 0x400) {
		displayText(1180);
		return;
	}

	CursorMan.showMouse(false);
	playAnimation("kra04", kCameraPictures, 1, 242, 55, 200);
	_vm->waitMillis(1000);
	// GRDRAWRECT(0, 0, 319, 131) filled with color 15, then the fill color is set back to the interface color.
	// CHECKME: there's no delay in the original, the flash only lasts the time needed by refreshBackground
	_vm->_screen->fillRect(0, 0, 320, 132, 15);
	CursorMan.showMouse(true);
	refreshBackground(_roomNumber, 255, 105, 5, false);
	_gameFlags2 |= 0x400;
	displayText(1084);
}

// Use the fireplace poker with George: fight0-4.pcx. If he has been photographed, he vanishes,
// otherwise George wins the fight (fight5-7.pcx)
void GameDarkHalf::r4_hitGeorgeWithPoker() {
	static const char *const kFightPictures[5] = { "fight0.pcx", "fight1.pcx", "fight2.pcx", "fight3.pcx", "fight4.pcx" };
	static const char *const kLostFightPictures[3] = { "fight5.pcx", "fight6.pcx", "fight7.pcx" };

	if (_gameFlags2 & 0x400) {
		_gameFlags2 &= ~0x80;
		_gameFlags2 &= ~0x2;
		moveObjectToNowhere(kObjR04George);
	}

	CursorMan.showMouse(false);
	playAnimation("kra04", kFightPictures, 5, 238, 42, 150);
	if (_gameFlags2 & 0x400) {
		refreshBackground(_roomNumber, 275, 105, 5, false);
	} else {
		playAnimation("kra04", kLostFightPictures, 3, 238, 42, 150);
		refreshBackground(_roomNumber, 255, 105, 5, false);
	}
	CursorMan.showMouse(true);
}

// Open the door of Miriam's apartment the first time: George appears and blocks the way
void GameDarkHalf::r4_georgeAppears() {
	_gameFlags2 |= 0x80;
	_gameFlags2 |= 0x40;
	moveObjectToRoom(kObjR04George, 4);

	GxlArchive *kra04Gxl = new GxlArchive("kra04");
	CursorMan.showMouse(false);
	_vm->paletteFadeOut(0, 256, 8);
	_vm->_screen->clear(0);
	_vm->drawImageToScreen(kra04Gxl, "george.pcx", 0, 0);
	delete kra04Gxl;
	_vm->paletteFadeIn(0, 256, 8);
	_vm->playSound("laugh.snd", true, 10000);

	beginDialog("misc.txt");
	displayDialog(70, false, 0, false, nullptr, 0);
	_vm->waitMillis(3000);
	_vm->paletteFadeOut(0, 256, 8);
	refreshBackground(_roomNumber, 255, 105, 5, false);
	_vm->paletteFadeIn(0, 256, 8);
	displayDialog(71, true, 0, false, nullptr, 1);
	_vm->waitMillis(3000);
	endDialog();
	refreshBackground(_roomNumber, 255, 105, 5, false);
	displayKeybdn();
	CursorMan.showMouse(true);
}

void GameDarkHalf::r14_r22_r23_handleVerb() {
	if (_roomNumber == 22) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR22Door) {
				// From chapter 3, the door has to be opened first
				if (_chapter < 3 || (_gameFlags3 & 0x20))
					refreshBackground(23, 85, 75, 0, true);
				else
					displayText(1052);
			} else if (_hotspotTextId == kObjR22Stairs) {
				refreshBackground(14, 255, 65, 0, true);
			}
			break;
		case kVerbPickUp:
			if (_hotspotTextId == kObjR22Canister)
				r22_pickUpTearGas();
			break;
		case kVerbClose:
			if (_hotspotTextId == kObjR22Door) {
				if (!(_gameFlags3 & 0x20)) {
					displayText(1054);
				} else {
					_gameFlags3 &= ~0x20;
					refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
				}
			}
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR22SealedDoor) {
				displayText(1062);
			} else if (_hotspotTextId == kObjR22Door) {
				if ((_gameFlags3 & 0x20) || _chapter < 3) {
					displayText(1053);
				} else {
					_gameFlags3 |= 0x20;
					refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
				}
			}
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR22SealedDoor && _firstObjectId == inventoryHotspotId(kItemCrowbar))
				r22_breakSeal();
			else
				displayText(1063);
			break;
		case kVerbGiveTo:
			displayText(1063);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 14) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR14FrontDoor) {
				// The hallway is displayed with Thad climbing the stairs
				_gameFlags1 |= 2;
				refreshBackground(22, 255, 105, 0, false);
				_gameFlags1 &= ~2;
			} else if (_hotspotTextId == kObjR14TrashCan) {
				displayText(1157);
			} else if (_hotspotTextId == kObjR14WindowMiddle || _hotspotTextId == kObjR14WindowLeft || _hotspotTextId == kObjR14WindowRight) {
				displayText(1158);
			}
			break;
		case kVerbPickUp:
			if (_hotspotTextId == kObjR14Paper)
				r14_pickUpPaper();
			else if (_hotspotTextId == kObjR14TrashCan || _hotspotTextId == kObjR14Trash)
				displayText(1157);
			break;
		case kVerbPush:
		case kVerbPull:
			if (_hotspotTextId == kObjR14OldLady)
				displayText(1156);
			break;
		case kVerbSearch:
			if (_hotspotTextId == kObjR14Car)
				displayText(1159);
			break;
		case kVerbTalkTo:
			if (_hotspotTextId == kObjR14OldLady)
				r14_talkToOldLady();
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR14Car)
				displayText(1159);
			else
				displayText(1063);
			break;
		case kVerbGiveTo:
			displayText(1063);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 23) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR23Door) {
				refreshBackground(22, 85, 95, 5, false);
				displayKeybdn();
			}
			break;
		case kVerbPickUp:
			if (_hotspotTextId == kObjR23Pillow)
				r23_pickUpPillow();
			else if (_hotspotTextId == kObjR23Strongbox)
				displayText(1048);
			else if (_hotspotTextId == kObjR23Feathers)
				displayText(1060);
			else if (_hotspotTextId == kObjR23Money)
				r23_pickUpMoney();
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR23Closet)
				r23_openCloset();
			// Original quirk: no 'else', the test below is also done after opening the closet
			if (_hotspotTextId == kObjR23Strongbox)
				displayText(1062);
			break;
		case kVerbClose:
			if (_hotspotTextId == kObjR23Closet) {
				if (!(_gameFlags1 & 8))
					displayText(1054);
				else if (_gameFlags1 & 4)
					displayText(1182);
				else
					displayText(1146);
			}
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR23Dog && _isSecondObjectMode) {
				if (_firstObjectId == inventoryHotspotId(kItemTearGas))
					r23_useTearGasOnDog();
				else if (_firstObjectId == inventoryHotspotId(kItemPistol))
					r23_shootDog();
				else if (_firstObjectId == inventoryHotspotId(kItemFlashlight))
					displayText(1144);
				else
					displayText(1063);
			} else if (_hotspotTextId == kObjR23Strongbox && _isSecondObjectMode) {
				if (_firstObjectId == inventoryHotspotId(kItemPistol))
					r23_shootStrongbox();
				// Possible original bug: no 'else', so "I don't need to do that" is also displayed after shooting
				if (_firstObjectId == inventoryHotspotId(kItemKey))
					displayText(1046);
				else
					displayText(1063);
			} else if (_hotspotTextId == inventoryHotspotId(kItemPistol) && _isSecondObjectMode && _firstObjectId == inventoryHotspotId(kItemPillow)) {
				r23_usePillowWithPistol();
			} else if (_hotspotTextId == kObjR23DogUnconscious && _isSecondObjectMode) {
				displayText(1050);
			} else if (_hotspotTextId == kObjR23Closet && _firstObjectId == inventoryHotspotId(kItemFlashlight)) {
				r23_useFlashlightOnCloset();
			} else if (_firstObjectId == inventoryHotspotId(kItemPistol)) {
				displayText(1148);
			} else {
				displayText(1063);
			}
			break;
		case kVerbSearch:
			if (_hotspotTextId == kObjR23Closet) {
				if (!(_gameFlags1 & 8))
					displayText(1052);
				else if (!(_gameFlags1 & 4))
					displayText(1146);
				else
					displayText(1049);
			}
			break;
		case kVerbGiveTo:
			displayText(1063);
			break;
		default:
			break;
		}
	}
}

void GameDarkHalf::r22_pickUpTearGas() {
	walkTo(65, 115);
	displayCharacterSpriteAction(0, 2);
	_vm->waitMillis(1000);
	_gameFlags6 |= 0x1000;
	_inventoryItems[kItemTearGas].locationId = -1;
	moveObjectToNowhere(kObjR22Canister);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
	displayText(1065);
}

// Use the crowbar with the sealed door of Fred's apartment
void GameDarkHalf::r22_breakSeal() {
	if (_gameFlags4 & 0x40) {
		displayText(1188);
		return;
	}

	displayText(1065);
	_gameFlags3 |= 0x10;
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
	moveObjectToNowhere(kObjR22SealedDoor);
	moveObjectToRoom(kObjR22Door, 22);
}

void GameDarkHalf::r14_pickUpPaper() {
	displayCharacterSpriteAction(0, 2);
	_vm->waitMillis(300);
	displayText(1065);
	_gameFlags7 |= 0x20;
	_inventoryItems[kItemBlankPieceOfPaper].locationId = -1;
	moveObjectToNowhere(kObjR14Paper);
	refreshBackground(_roomNumber, _thadX, _thadY, 0, false);
}

void GameDarkHalf::r23_pickUpPillow() {
	displayCharacterSpriteAction(0, 2);
	_vm->waitMillis(1000);
	_gameFlags6 |= 0x2000;
	_inventoryItems[kItemPillow].locationId = -1;
	moveObjectToNowhere(kObjR23Pillow);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
	displayText(1065);
}

// Six dollars
void GameDarkHalf::r23_pickUpMoney() {
	GxlArchive *kra23Gxl = new GxlArchive("kra23");
	CursorMan.showMouse(false);
	_vm->drawImageToScreen(kra23Gxl, "nomoney.pcx", 241, 67);
	CursorMan.showMouse(true);
	delete kra23Gxl;

	moveObjectToNowhere(kObjR23Money);
	_inventoryItems[kItemMoney].locationId = -1;
	_gameFlags6 |= 0x4000;
	_moneyAmount += 6;
	displayText(1065);
	_vm->waitMillis(1000);
	_vm->playSound("squeal.snd", true, 9000);
	// The car in front of Fred's apartment leaves
	moveObjectToNowhere(kObjR14Car);
}

// Use the pistol with the dog: game over
void GameDarkHalf::r23_shootDog() {
	GxlArchive *kra23Gxl = new GxlArchive("kra23");
	CursorMan.showMouse(false);
	_vm->drawImageToScreen(kra23Gxl, "shootdog.pcx", 228, 65);
	_vm->playSound("gun.snd", true, 9000);
	_vm->waitMillis(2000);
	CursorMan.showMouse(true);
	delete kra23Gxl;
	gameOverArrested(7);
}

// Use the pistol with the strongbox: game over, unless the pistol is empty
void GameDarkHalf::r23_shootStrongbox() {
	if (_gameFlags1 & 0x10) {
		displayText(1044);
		return;
	}

	GxlArchive *kra23Gxl = new GxlArchive("kra23");
	CursorMan.showMouse(false);
	_vm->drawImageToScreen(kra23Gxl, "shootbox.pcx", 236, 43);
	_vm->playSound("gun.snd", true, 9000);
	_vm->waitMillis(2000);
	CursorMan.showMouse(true);
	delete kra23Gxl;
	gameOverArrested(7);
}

// The old lady talks once ("You must beware!..."), then she sleeps
void GameDarkHalf::r14_talkToOldLady() {
	CursorMan.showMouse(false);
	beginDialog("misc.txt");

	if (_gameFlags5 & 4) {
		displayDialog(11, false, 0, false, nullptr, 0);
	} else {
		GxlArchive *kra14Gxl = new GxlArchive("kra14");
		displayDialog(9, false, 0, false, nullptr, 0);
		for (int i = 0; i < 15; ++i) {
			_vm->drawImageToScreen(kra14Gxl, "btalk0.pcx", 193, 54);
			_vm->waitMillis(150);
			_vm->drawImageToScreen(kra14Gxl, "btalk1.pcx", 193, 54);
			_vm->waitMillis(150);
		}
		delete kra14Gxl;
		refreshBackground(_roomNumber, _thadX, _thadY, 2, false);
		_gameFlags5 |= 4;
	}

	_vm->waitMillis(3000);
	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

void GameDarkHalf::r15_r27_handleVerb() {
	if (_roomNumber == 15) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR15Entrance)
				refreshBackground(27, 315, 115, 5, true);
			break;
		case kVerbPickUp:
			if (_hotspotTextId == kObjR15Flowers)
				displayText(1168);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 27) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR27Cabinet)
				displayText(1062);
			else if (_hotspotTextId == kObjR27Drawer)
				r27_openCloseDrawer(true);
			break;
		case kVerbClose:
			if (_hotspotTextId == kObjR27Drawer)
				r27_openCloseDrawer(false);
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR27Bed)
				displayText(1131);
			else if (_hotspotTextId == kObjR27Phone)
				r27_usePhone();
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR27Entrance)
				refreshBackground(15, 245, 75, 0, true);
			break;
		case kVerbSearch:
			if (_hotspotTextId == kObjR27Drawer) {
				// Original bug: the function is called without its argument, so the value read is undefined.
				// 0 is used here: the interface is redrawn and the text area wiped.
				r32_displayDrawerCloseup(0);	// CHECKME
			}
			break;
		default:
			break;
		}
	}
}

void GameDarkHalf::r27_openCloseDrawer(bool open) {
	if (open && (_gameFlags4 & 2)) {
		displayText(1053);
		return;
	}
	if (!open && !(_gameFlags4 & 2)) {
		displayText(1054);
		return;
	}

	displayText(1065);
	if (open)
		_gameFlags4 |= 2;
	else
		_gameFlags4 &= ~2;
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
}

// The phone of the hospital: Thad calls (phone0.pcx, then phone1/phone2.pcx while dialing, then phone3.pcx)
void GameDarkHalf::r27_usePhone() {
	static const char *const kPickUpPictures[1] = { "phone0.pcx" };
	static const char *const kDialPictures[2] = { "phone1.pcx", "phone2.pcx" };
	static const char *const kEarPictures[1] = { "phone3.pcx" };

	if (!(_gameFlags4 & 8)) {
		displayText(1082);
		return;
	}

	CursorMan.showMouse(false);
	playAnimation("kra27", kPickUpPictures, 1, 11, 64, 200);
	for (int i = 0; i < 6; ++i)
		playAnimation("kra27", kDialPictures, 2, 11, 64, 200);
	playAnimation("kra27", kEarPictures, 1, 11, 64, 200);
	_vm->playSound("dial.snd", true, 10000);
	phoneCallLizFromDoctor();
	CursorMan.showMouse(true);

	_gameFlags4 &= ~8;
	_gameFlags4 |= 0x20;
	_gameFlags4 |= 0x10;
	refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, true);
}

// Close-up of the drawer of the hospital (room 32): the first aid kit and the scalpel, while they are there.
// Also called to redraw the close-up.
void GameDarkHalf::r32_displayDrawerCloseup(int arg) {
	if (!(_gameFlags4 & 2)) {
		displayText(1052);
		return;
	}

	_roomNumber = 32;
	clearWholeTextArea();
	_verbNumber = -1;
	_textLine = 0;

	GxlArchive *kra32Gxl = new GxlArchive("kra32");
	CursorMan.showMouse(false);
	drawRoomImage(kra32Gxl, "backg.pcx", 0, 0);
	// The original takes these two pictures from the library of the room (_roomLib), but they are only in kra32
	if (_inventoryItems[kItemFirstAidKit].locationId != 32)
		drawRoomImage(kra32Gxl, "nokit.pcx", 65, 59);
	if (_inventoryItems[kItemScalpel].locationId != 32)
		drawRoomImage(kra32Gxl, "noscalp.pcx", 185, 72);
	displayBackground();
	delete kra32Gxl;

	if (arg == 0) {
		_vm->drawImageToScreen(_kua00Gxl, "keybdn.pcx", 0, 132);
		animateTextAreaWipe();
	}
	CursorMan.showMouse(true);
}

void GameDarkHalf::r26_r28_handleVerb() {
	if (_roomNumber == 26) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR26FileCabinet)
				displayText(1062);
			break;
		case kVerbPickUp:
			if (_hotspotTextId == kObjR26Notes)
				r26_pickUpNotes();
			else if (_hotspotTextId == kObjR26Telephone)
				r26_answerPhone();
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR26Telephone)
				r26_answerPhone();
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == kObjR26Door)
				refreshBackground(28, 255, 115, 1, true);
			break;
		default:
			break;
		}
	} else if (_roomNumber == 28) {
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == kObjR28Door) {
				refreshBackground(26, 305, 115, 5, true);
			} else if (_hotspotTextId == kObjR28Taxi) {
				if (!(_gameFlags3 & 0x4000))
					guess_townMap();
				else
					displayText(1175);
			}
			break;
		case kVerbUse:
			if (_hotspotTextId == kObjR28Taxi) {
				if (!(_gameFlags3 & 0x4000))
					guess_townMap();
				else
					displayText(1175);
			}
			break;
		default:
			break;
		}
	}
}

void GameDarkHalf::r26_pickUpNotes() {
	displayText(1065);
	displayCharacterSpriteAction(0, 11);
	_gameFlags7 |= 0x400;
	_inventoryItems[kItemNotes].locationId = -1;
	moveObjectToNowhere(kObjR26Notes);
	refreshBackground(_roomNumber, _thadX, _thadY, 2, false);
}

// Rick's phone rings when Thad comes in (bit 0x4000 of _gameFlags3)
void GameDarkHalf::r26_answerPhone() {
	static const char *const kPickUpPictures[2] = { "phone0.pcx", "phone1.pcx" };
	static const char *const kHangUpPictures[2] = { "phone1.pcx", "phone0.pcx" };

	if (!(_gameFlags3 & 0x4000)) {
		displayText(1130);
		return;
	}

	displayText(1129);
	CursorMan.showMouse(false);
	playAnimation("kra26", kPickUpPictures, 2, 100, 55, 300);
	_vm->waitMillis(500);
	phoneCallGeorgeAtRicks();
	_vm->waitMillis(1000);
	playAnimation("kra26", kHangUpPictures, 2, 100, 55, 300);
	_vm->waitMillis(500);
	_gameFlags3 &= ~0x4000;
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
	displayKeybdn();
	CursorMan.showMouse(true);

	// Only the hospital can be reached with the town map
	guess_townMapLocations[5] = 1;
	guess_townMapLocations[4] = 0;
	guess_townMapLocations[2] = 0;
	_gameFlags3 |= 0x8000;
	_gameFlags0 |= 0x20;
	_gameFlags4 |= 1;
	_gameFlags4 |= 4;
	_gameFlags1 &= ~0x4000;
}

// Phone call cutscenes (kfa01.gxl): Thad's half of the screen on the left (thadbkg.pcx or tdetfbkg.pcx, at x 0),
// the other person on the right (at x 169), and the phone cord between them (cord.pcx, at x 155).
// Each half is displayed with an effect: the cord and one half with a spiral, then the other half at random.

static const char *const kThadFacePictures[11] = {
	"tface01.pcx", "tface02.pcx", "tface03.pcx", "tface04.pcx", "tface05.pcx", "tface06.pcx",
	"tface07.pcx", "tface08.pcx", "tface09.pcx", "tface10.pcx", "tface11.pcx"
};
static const char *const kGeorgeFacePictures[7] = { "gface01.pcx", "gface02.pcx", "gface03.pcx", "gface04.pcx", "gface05.pcx", "gface06.pcx", "gface07.pcx" };
static const char *const kLizFacePictures[7] = { "lface04.pcx", "lface05.pcx", "lface06.pcx", "lface07.pcx", "lface08.pcx", "lface09.pcx", "lface10.pcx" };

// Positions of the faces in the halves of the screen
static const int kPhoneLeftFaceX = 54;
static const int kPhoneLeftFaceY = 27;
static const int kPhoneRightFaceX = 191;
static const int kPhoneRightFaceY = 31;

// Not a function of the original: the beginning of each phone call cutscene.
// leftFirst: the left half is displayed with the spiral effect, and the right one at random. Otherwise, the opposite.
void GameDarkHalf::beginPhoneCall(const char *music, const char *leftPicture, const char *rightPicture, bool leftFirst) {
	CursorMan.showMouse(false);
	GxlArchive *kfa01Gxl = new GxlArchive("kfa01");
	_vm->paletteFadeOut(0, 256, 8);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 8);
	_vm->stopMusic();
	_vm->changeMusic(music);

	WWSurface *leftSurface = kfa01Gxl->loadSurface(leftPicture);
	WWSurface *rightSurface = kfa01Gxl->loadSurface(rightPicture);
	WWSurface *cordSurface = kfa01Gxl->loadSurface("cord.pcx");
	delete kfa01Gxl;

	_vm->drawSpiralEffect(cordSurface, 155, 0, 2, 2);
	_vm->waitMillis(500);
	if (leftFirst) {
		_vm->drawSpiralEffect(leftSurface, 0, 0, 2, 2);
		_vm->waitMillis(500);
		_vm->drawRandomEffect(rightSurface, 169, 0, 2, 2);
	} else {
		_vm->drawSpiralEffect(rightSurface, 169, 0, 2, 2);
		_vm->waitMillis(500);
		_vm->drawRandomEffect(leftSurface, 0, 0, 2, 2);
	}
	_vm->waitMillis(500);

	delete cordSurface;
	delete rightSurface;
	delete leftSurface;
}

// Not a function of the original: the end of each phone call cutscene
void GameDarkHalf::endPhoneCall() {
	_vm->paletteFadeOut(0, 256, 3);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 3);
	_vm->stopMusic();
	_vm->changeMusic("bg.xmi");
}

// Animation of a face of a phone call: the frames are displayed in a loop during count ticks of 150 ms,
// then the last frame is displayed for one more tick
void GameDarkHalf::animateFace(int count, int frameCount, int x, int y, const char *const *frames) {
	GxlArchive *kfa01Gxl = new GxlArchive("kfa01");
	for (int i = 0; i < count; ++i) {
		_vm->drawImageToScreen(kfa01Gxl, frames[i % frameCount], x, y);
		_vm->waitMillis(150);
	}
	_vm->drawImageToScreen(kfa01Gxl, frames[frameCount - 1], x, y);
	_vm->waitMillis(150);
	delete kfa01Gxl;
}

// Thad calls Liz from the telephone booth: the police are at home
void GameDarkHalf::phoneCallLizPoliceAtHome() {
	beginPhoneCall("credits.xmi", "thadbkg.pcx", "lizbkg.pcx", true);
	beginDialog("misc.txt");
	displayDialog(45, false, 0, false, nullptr, 0);
	animateFace(7, 7, kPhoneRightFaceX, kPhoneRightFaceY, kLizFacePictures);
	displayDialog(46, false, 0, false, nullptr, 1);
	animateFace(7, 11, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadFacePictures);
	displayDialog(47, false, 0, false, nullptr, 0);
	animateFace(45, 7, kPhoneRightFaceX, kPhoneRightFaceY, kLizFacePictures);
	displayDialog(48, false, 0, false, nullptr, 1);
	animateFace(11, 11, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadFacePictures);
	endPhoneCall();
	CursorMan.showMouse(true);
	endDialog();
}

// The phone rings in the living room: Miriam calls for help
void GameDarkHalf::phoneCallMiriam() {
	static const char *const kMiriamFacePictures[11] = {
		"mface01.pcx", "mface02.pcx", "mface03.pcx", "mface04.pcx", "mface05.pcx", "mface06.pcx",
		"mface07.pcx", "mface08.pcx", "mface09.pcx", "mface10.pcx", "mface11.pcx"
	};

	beginPhoneCall("meanwhil.xmi", "thadbkg.pcx", "mirbkg.pcx", false);
	beginDialog("misc.txt");
	displayDialog(30, false, 0, false, nullptr, 0);
	animateFace(60, 11, kPhoneRightFaceX, kPhoneRightFaceY, kMiriamFacePictures);
	displayDialog(31, false, 0, false, nullptr, 1);
	animateFace(30, 11, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadFacePictures);
	displayDialog(32, false, 0, false, nullptr, 0);
	animateFace(20, 11, kPhoneRightFaceX, kPhoneRightFaceY, kMiriamFacePictures);
	_vm->playSound("scream.snd", true, 10000);
	endPhoneCall();
	endDialog();
	CursorMan.showMouse(true);
}

// The phone rings in the living room after Miriam's death: George calls
void GameDarkHalf::phoneCallGeorgeAgentDead() {
	static const char *const kThadPicture[1] = { "tface02.pcx" };

	beginPhoneCall("meanwhil.xmi", "thadbkg.pcx", "grgbkg.pcx", false);
	beginDialog("misc.txt");
	displayDialog(53, false, 0, false, nullptr, 0);
	animateFace(60, 7, kPhoneRightFaceX, kPhoneRightFaceY, kGeorgeFacePictures);
	displayDialog(65, false, 0, false, nullptr, 1);
	animateFace(10, 1, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadPicture);
	endPhoneCall();
	CursorMan.showMouse(true);
	endDialog();
	_gameFlags3 &= ~0x200;
}

// The phone rings at Rick's office: George calls
void GameDarkHalf::phoneCallGeorgeAtRicks() {
	static const char *const kThadPicture[1] = { "tface02.pcx" };

	beginPhoneCall("meanwhil.xmi", "thadbkg.pcx", "grgbkg.pcx", false);
	beginDialog("misc.txt");
	displayDialog(54, false, 0, false, nullptr, 0);
	animateFace(40, 7, kPhoneRightFaceX, kPhoneRightFaceY, kGeorgeFacePictures);
	displayDialog(65, false, 0, false, nullptr, 1);
	animateFace(10, 1, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadPicture);
	endPhoneCall();
	CursorMan.showMouse(true);
	endDialog();
}

// Thad calls Liz from Dr. Pritchard's office, to tell her to leave
void GameDarkHalf::phoneCallLizFromDoctor() {
	beginPhoneCall("maintitl.xmi", "thadbkg.pcx", "lizbkg.pcx", true);
	beginDialog("misc.txt");
	displayDialog(55, false, 0, false, nullptr, 1);
	animateFace(35, 11, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadFacePictures);
	displayDialog(56, false, 0, false, nullptr, 0);
	animateFace(7, 7, kPhoneRightFaceX, kPhoneRightFaceY, kLizFacePictures);
	displayDialog(57, false, 0, false, nullptr, 1);
	animateFace(35, 11, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadFacePictures);
	displayDialog(58, false, 0, false, nullptr, 0);
	animateFace(7, 7, kPhoneRightFaceX, kPhoneRightFaceY, kLizFacePictures);
	displayDialog(59, false, 0, false, nullptr, 1);
	animateFace(20, 11, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadFacePictures);
	displayDialog(60, false, 0, false, nullptr, 0);
	animateFace(20, 7, kPhoneRightFaceX, kPhoneRightFaceY, kLizFacePictures);
	endPhoneCall();
	CursorMan.showMouse(true);
	endDialog();
}

// George calls Thad at Reggie's office: he has Liz. Thad's half is tdetfbkg.pcx
void GameDarkHalf::phoneCallGeorgeAtReggies() {
	static const char *const kThadPictures[9] = {
		"tdetf01.pcx", "tdetf02.pcx", "tdetf03.pcx", "tdetf04.pcx", "tdetf05.pcx", "tdetf06.pcx", "tdetf07.pcx", "tdetf08.pcx", "tdetf09.pcx"
	};

	beginPhoneCall("meanwhil.xmi", "tdetfbkg.pcx", "grgbkg.pcx", false);
	beginDialog("misc.txt");
	displayDialog(61, false, 0, false, nullptr, 0);
	animateFace(20, 7, kPhoneRightFaceX, kPhoneRightFaceY, kGeorgeFacePictures);
	displayDialog(62, false, 0, false, nullptr, 1);
	animateFace(10, 9, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadPictures);
	displayDialog(63, false, 0, false, nullptr, 0);
	animateFace(30, 7, kPhoneRightFaceX, kPhoneRightFaceY, kGeorgeFacePictures);
	displayDialog(64, false, 0, false, nullptr, 1);
	animateFace(2, 9, kPhoneLeftFaceX, kPhoneLeftFaceY, kThadPictures);
	_vm->waitMillis(2000);
	endPhoneCall();
	CursorMan.showMouse(true);
	endDialog();
}

void GameDarkHalf::r31_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbUse:
		if (_hotspotTextId == kObjR31RearViewMirror || _hotspotTextId == kObjR31SteeringWheel)
			displayText(1155);
		else
			displayText(1061);
		break;
	case kVerbOpen:
		displayText(1155);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR31Pencil)
			r31_pickUpItem(kItemPencil);
		else if (_hotspotTextId == kObjR31CigaretteButts)
			r31_pickUpItem(kItemCigaretteButts);
		else if (_hotspotTextId == kObjR31WhiskeyBottle)
			r31_pickUpItem(kItemBloodyWhiskeyBottle);
		else
			displayText(1060);
		break;
	default:
		break;
	}
}

// Close-up of the cab of Homer's truck (room 31): the pencil, the cigarette butts and the bloody whiskey bottle,
// while they are there. Called with 0 when entering it (the interface is redrawn), with 1 to redraw it.
void GameDarkHalf::r31_displayTruckCloseup(int arg) {
	_roomNumber = 31;
	_verbNumber = -1;
	_textLine = 0;

	GxlArchive *kra31Gxl = new GxlArchive("kra31");
	CursorMan.showMouse(false);
	drawRoomImage(kra31Gxl, "backg.pcx", 0, 0);
	// The original takes these pictures from the library of the room (_roomLib), but they are only in kra31
	if (_inventoryItems[kItemBloodyWhiskeyBottle].locationId != 31)
		drawRoomImage(kra31Gxl, "botspot.pcx", 220, 84);
	if (_inventoryItems[kItemCigaretteButts].locationId != 31)
		drawRoomImage(kra31Gxl, "buttspot.pcx", 89, 111);
	if (_inventoryItems[kItemPencil].locationId != 31)
		drawRoomImage(kra31Gxl, "penspot.pcx", 55, 52);
	displayBackground();
	delete kra31Gxl;

	if (arg == 0) {
		_vm->drawImageToScreen(_kua00Gxl, "keybdn.pcx", 0, 132);
		animateTextAreaWipe();
	}
	CursorMan.showMouse(true);
}

// Once the three items are taken, Thad can go to bed (bit 0x1000 of _gameFlags1)
void GameDarkHalf::r31_pickUpItem(int item) {
	GxlArchive *kra31Gxl = new GxlArchive("kra31");
	CursorMan.showMouse(false);

	if (item == kItemPencil) {
		displayText(1065);
		drawRoomImage(kra31Gxl, "penspot.pcx", 55, 52);
		_inventoryItems[kItemPencil].locationId = -1;
		moveObjectToRoom(kObjR31Pencil, -1);
	} else if (item == kItemBloodyWhiskeyBottle) {
		displayText(1094);
		drawRoomImage(kra31Gxl, "botspot.pcx", 220, 84);
		_inventoryItems[kItemBloodyWhiskeyBottle].locationId = -1;
		moveObjectToRoom(kObjR31WhiskeyBottle, -1);
		// Blood on Thad's shirt
		_gameFlags1 |= 0x8000;
	} else if (item == kItemCigaretteButts) {
		displayText(1065);
		drawRoomImage(kra31Gxl, "buttspot.pcx", 89, 111);
		_inventoryItems[kItemCigaretteButts].locationId = -1;
		moveObjectToRoom(kObjR31CigaretteButts, -1);
	}

	displayBackground();
	CursorMan.showMouse(true);
	delete kra31Gxl;

	if (_inventoryItems[kItemPencil].locationId != 31 && _inventoryItems[kItemBloodyWhiskeyBottle].locationId != 31
		&& _inventoryItems[kItemCigaretteButts].locationId != 31)
		_gameFlags1 |= 0x1000;
}

void GameDarkHalf::r32_handleVerb() {
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == kObjR32FirstAidKit)
			r32_pickUpItem(kItemFirstAidKit);
		else if (_hotspotTextId == kObjR32Scalpel)
			r32_pickUpItem(kItemScalpel);
		else
			displayText(1060);
		break;
	case kVerbOpen:
		if (_hotspotTextId == kObjR32Box)
			displayText(1062);
		break;
	default:
		break;
	}
}

void GameDarkHalf::r32_pickUpItem(int item) {
	GxlArchive *kra32Gxl = new GxlArchive("kra32");
	CursorMan.showMouse(false);

	if (item == kItemFirstAidKit) {
		displayText(1065);
		drawRoomImage(kra32Gxl, "nokit.pcx", 65, 59);
		_inventoryItems[kItemFirstAidKit].locationId = -1;
		moveObjectToNowhere(kObjR32FirstAidKit);
	} else if (item == kItemScalpel) {
		displayText(1065);
		drawRoomImage(kra32Gxl, "noscalp.pcx", 185, 72);
		_inventoryItems[kItemScalpel].locationId = -1;
		moveObjectToNowhere(kObjR32Scalpel);
		moveObjectToRoom(kObjR32RubberMallet, 32);
	}

	displayBackground();
	CursorMan.showMouse(true);
	delete kra32Gxl;
}

// "Meanwhile" cutscene: meandoc.pcx (kfa02), with meanwhil.xmi
void GameDarkHalf::cutsceneMeanwhileDoctor() {
	CursorMan.showMouse(false);
	GxlArchive *kfa02Gxl = new GxlArchive("kfa02");
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("meanwhil.xmi");
	_vm->drawImageToScreen(kfa02Gxl, "meandoc.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 2);
	_vm->waitMillis(5000);
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	delete kfa02Gxl;
	_vm->stopMusic();
	_vm->changeMusic("bg.xmi");
	CursorMan.showMouse(true);
}

// Back from the drawer close-up: a car squeals outside, it's George driving to Thad's house
void GameDarkHalf::r27_georgeDrivesAway() {
	CursorMan.showMouse(false);
	refreshBackground(27, _thadX, _thadY, 3, false);
	_vm->playSound("squeal.snd", true, 9000);
	beginDialog("misc2.txt");
	displayDialog(70, false, 0, false, nullptr, 0);
	walkTo(15, 105);
	displayDialog(71, true, 0, false, nullptr, 1);
	_vm->waitMillis(5000);
	_gameFlags4 &= ~4;
	_gameFlags4 |= 8;
	endDialog();
	CursorMan.showMouse(true);
}

// When Thad walks in the left part of the barber shop, the barber leaves his customer and comes to him:
// barwalk0.pcx, barwalk1.pcx then bartalk0.pcx are drawn in the background, which keeps the last one
void GameDarkHalf::r20_barberComesToThad() {
	static const char *const kWalkPictures[3] = { "barwalk0.pcx", "barwalk1.pcx", "bartalk0.pcx" };

	CursorMan.showMouse(false);
	_gameFlags1 |= 1;
	GxlArchive *kra20Gxl = new GxlArchive("kra20");
	for (int i = 0; i < 3; ++i) {
		// The background is reloaded (sub_1829E), so what refreshRoomBackgroundProc drew over it is lost
		_vm->drawImageToSurface(kra20Gxl, "backg.pcx", _backgroundSurface, 0, 0);
		_vm->drawImageToSurfaceIntern(kra20Gxl, kWalkPictures[i], _backgroundSurface, 105, 56, true);
		if (!(_gameFlags6 & 0x800))
			_vm->drawImageToSurface(kra20Gxl, "razor.pcx", _backgroundSurface, 78, 92);
		displayCharacterSpriteAction(1, 0);
	}
	delete kra20Gxl;
	CursorMan.showMouse(true);
}

// Chapter 2. With the first message of the trance (bit 0x8000 of _gameFlags4), Thad can ask where Fred lives
void GameDarkHalf::r20_talkToBarberChapter2() {
	static const int16 kChoices[3] = { 24, 25, 26 };
	static const int16 kChoicesFred[3] = { 24, 25, 7 };
	static const char *const kSequence = "1a2b4a5b6a8b9a10b11a12b13a15b16a18b19a";

	beginDialog("misc.txt");
	CursorMan.showMouse(false);
	displayDialog(23, false, 0, false, nullptr, 0);
	r20_animateBarberTalking(20, kSequence);
	_vm->waitMillis(3000);

	const int16 *choices = (_gameFlags4 & 0x8000) ? kChoicesFred : kChoices;
	displayDialog(24, false, 1, false, choices, 0);
	const int choice = selectDialogChoice(choices);
	displayDialog(choice, false, 0, true, nullptr, 1);
	_vm->waitMillis(1000);
	displayDialog(choice + 3, true, 0, false, nullptr, 0);
	r20_animateBarberTalking(20, kSequence);
	_vm->waitMillis(4000);

	if (choice == 7) {
		// The way to Fred's apartment appears in the town
		moveObjectToRoom(kObjR10Fred, 10);
		moveObjectToRoom(kObjR11Fred, 11);
		moveObjectToRoom(kObjR17Fred, 17);
		moveObjectToRoom(kObjR18Fred, 18);
	}

	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// Chapter 3: Thad wants the razor
void GameDarkHalf::r20_talkToBarberChapter3() {
	static const int16 kChoices[3] = { 84, 85, 86 };
	static const char *const kSequence = "1a2b4a5b6a8b9a10b11a12b13a15b16a18b19a";

	// The barber warned Thad the last time
	if (_gameFlags2 & 0x2000) {
		gameOverArrested(13);
		return;
	}

	beginDialog("misc.txt");
	CursorMan.showMouse(false);
	displayDialog(83, false, 0, false, nullptr, 0);
	r20_animateBarberTalking(20, kSequence);
	_vm->waitMillis(3000);

	displayDialog(84, false, 1, false, kChoices, 0);
	const int choice = selectDialogChoice(kChoices);
	displayDialog(choice, false, 0, true, nullptr, 1);
	_vm->waitMillis(2000);

	if (choice != 86) {
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r20_animateBarberTalking(20, kSequence);
		_vm->waitMillis(4000);
		_gameFlags2 |= 0x2000;
	} else {
		r20_barberRunsAway();
	}

	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// The barber runs away (barrun0.pcx to barrun6.pcx), the customer hides (custhd0/1.pcx), then custhide.pcx
// Possible original bug: kra20 also contains barrun7.pcx, which is never displayed
void GameDarkHalf::r20_barberRunsAway() {
	static const char *const kRunPictures[7] = {
		"barrun0.pcx", "barrun1.pcx", "barrun2.pcx", "barrun3.pcx", "barrun4.pcx", "barrun5.pcx", "barrun6.pcx"
	};
	static const char *const kCustomerPictures[5] = { "custhd0.pcx", "custhd0.pcx", "custhd1.pcx", "custhd1.pcx", "custhd0.pcx" };

	_gameFlags0 |= 0x8000;
	_gameFlags1 &= ~1;
	moveObjectToNowhere(kObjR20Barber);

	GxlArchive *kra20Gxl = new GxlArchive("kra20");
	WWSurface *frameSurface = new WWSurface(82, 72);
	for (int i = 0; i < 7; ++i) {
		_vm->drawImageToSurface(kra20Gxl, kRunPictures[i], frameSurface, 0, 0);
		if (i > 1)
			_vm->drawImageToSurface(kra20Gxl, kCustomerPictures[i - 2], frameSurface, 57, 18);
		_vm->_screen->drawSurface(frameSurface, 54, 41);
		_vm->waitMillis(100);
	}
	_vm->drawImageToScreen(kra20Gxl, "custhide.pcx", 107, 59);
	delete frameSurface;
	delete kra20Gxl;

	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

void GameDarkHalf::r20_animateBarberTalking(int duration, const char *sequence) {
	static const char *const kPictures[2] = { "bartalk0.pcx", "bartalk1.pcx" };
	playLipSyncAnimation("kra20", kPictures, 2, 105, 56, duration, sequence);
}

// Lift (or put back) the seat cushion of the booth: the quarters and the lighter are under it
void GameDarkHalf::r16_moveCushion(bool lift) {
	static const char *const kCushionPictures[4] = { "cush0.pcx", "cush1.pcx", "cush2.pcx", "cush3.pcx" };

	if (_chapter == 1) {
		displayText(1072);
		return;
	}
	if (lift && (_gameFlags0 & 0x1000)) {
		displayText(1069);
		return;
	}
	if (_gameFlags4 & 0x40) {
		displayText(1188);
		return;
	}

	// Thad stands up first
	if (_gameFlags0 & 0x2000)
		r16_sitInBooth(false);

	CursorMan.showMouse(false);
	GxlArchive *kra16Gxl = new GxlArchive("kra16");
	WWSurface *frameSurface = new WWSurface(76, 52);
	for (int i = 0; i < 4; ++i) {
		_vm->waitMillis(100);
		_vm->drawImageToSurface(kra16Gxl, kCushionPictures[lift ? i : 3 - i], frameSurface, 0, 0);
		_backgroundSurface->drawSurfaceTransparent(frameSurface, 167, 71);
		displayBackground();
	}
	delete frameSurface;
	CursorMan.showMouse(true);
	delete kra16Gxl;

	if (lift) {
		if (!(_gameFlags6 & 0x200) || !(_gameFlags6 & 0x400))
			displayText(1149);
		else
			displayText(1150);
		_gameFlags0 |= 0x1000;
	} else {
		_gameFlags0 &= ~0x1000;
	}

	// Original quirk: the quarters and the lighter are also put in the room when the cushion is put back
	if (!(_gameFlags6 & 0x200))
		moveObjectToRoom(kObjR16Quarters, 16);
	if (!(_gameFlags6 & 0x400))
		moveObjectToRoom(kObjR16Lighter, 16);
	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
}

// Sit down in the booth (sitthad0.pcx to sitthad3.pcx), or stand up
void GameDarkHalf::r16_sitInBooth(bool sit) {
	static const char *const kSitPictures[4] = { "sitthad0.pcx", "sitthad1.pcx", "sitthad2.pcx", "sitthad3.pcx" };

	if (_chapter == 1) {
		displayText(1072);
		return;
	}
	// The cushion is put back first
	if (sit && (_gameFlags0 & 0x1000))
		r16_moveCushion(false);
	if (sit && (_gameFlags0 & 0x2000)) {
		displayText(1088);
		return;
	}

	CursorMan.showMouse(false);
	GxlArchive *kra16Gxl = new GxlArchive("kra16");
	WWSurface *frameSurface = new WWSurface(77, 52);
	for (int i = 0; i < 4; ++i) {
		restoreBackgroundFromWork();
		_vm->drawImageToSurface(kra16Gxl, kSitPictures[sit ? i : 3 - i], frameSurface, 0, 0);
		_backgroundSurface->drawSurfaceTransparent(frameSurface, 167, 71);
		displayBackground();
		_vm->waitMillis(200);
	}
	delete frameSurface;
	CursorMan.showMouse(true);
	delete kra16Gxl;

	_isInventoryOpen = false;
	if (sit) {
		_gameFlags0 |= 0x2000;
		displayText(1177);
	} else {
		_gameFlags0 &= ~0x2000;
		refreshBackground(_roomNumber, _thadX, _thadY, _thadDirection, false);
	}
}

// Open the closet: the dog comes out (dogout0.pcx to dogout5.pcx) and Thad steps back
void GameDarkHalf::r23_openCloset() {
	static const char *const kDogOutPictures[6] = { "dogout0.pcx", "dogout1.pcx", "dogout2.pcx", "dogout3.pcx", "dogout4.pcx", "dogout5.pcx" };

	if (_gameFlags1 & 8) {
		displayText(1053);
		return;
	}

	GxlArchive *kra23Gxl = new GxlArchive("kra23");
	CursorMan.showMouse(false);
	drawRoomImage(kra23Gxl, "opendoor.pcx", 236, 43);
	displayCharacterSpriteAction(3, 0);
	_vm->waitMillis(200);
	for (int i = 0; i < 6; ++i) {
		_vm->drawImageToScreen(kra23Gxl, kDogOutPictures[i], 228, 50);
		_vm->waitMillis(200);
	}
	_thadX = 295;
	_thadY = 105;
	_vm->playSound("growl.snd", true, 9000);
	drawRoomImage(kra23Gxl, "dog0.pcx", 228, 72);
	displayCharacterSpriteAction(2, 0);
	CursorMan.showMouse(true);
	delete kra23Gxl;

	moveObjectToRoom(kObjR23Dog, 23);
	_gameFlags1 |= 8;
	displayText(1147);
}

// Use the tear gas on the dog (macedog0.pcx to macedog6.pcx): he goes back in the closet, unconscious
void GameDarkHalf::r23_useTearGasOnDog() {
	static const char *const kMacePictures[7] = {
		"macedog0.pcx", "macedog1.pcx", "macedog2.pcx", "macedog3.pcx", "macedog4.pcx", "macedog5.pcx", "macedog6.pcx"
	};

	GxlArchive *kra23Gxl = new GxlArchive("kra23");
	CursorMan.showMouse(false);
	for (int i = 0; i < 7; ++i) {
		_vm->drawImageToScreen(kra23Gxl, kMacePictures[i], 216, 64);
		_vm->waitMillis(50);
		if (i > 2)
			_vm->waitMillis(100);
	}

	// The dog is erased from the background (copied back from the work surface), then he lies in the closet
	const Graphics::Surface workPart = _workSurface->getSubArea(Common::Rect(228, 72, 258, 101));
	_backgroundSurface->drawSurface(&workPart, 228, 72);
	drawRoomImage(kra23Gxl, "opendoor.pcx", 236, 43);
	drawRoomImageTransparent(kra23Gxl, "dogout.pcx", 216, 88);
	_gameFlags1 |= 4;
	displayCharacterSpriteAction(2, 0);
	CursorMan.showMouse(true);
	delete kra23Gxl;

	moveObjectToNowhere(kObjR23Dog);
	moveObjectToRoom(kObjR23DogUnconscious, 23);
	displayText(1043);
	if (_isInventoryOpen)
		toggleInventory();
}

// Use the flashlight on the closet, once the dog is out: the strongbox (closlit.pcx)
void GameDarkHalf::r23_useFlashlightOnCloset() {
	if (!(_gameFlags1 & 4)) {
		displayText(1146);
		return;
	}

	GxlArchive *kra23Gxl = new GxlArchive("kra23");
	CursorMan.showMouse(false);
	_vm->drawImageToScreen(kra23Gxl, "closlit.pcx", 236, 44);
	if (_gameFlags1 & 0x10) {
		// The strongbox is already open
		_vm->drawImageToScreen(kra23Gxl, "feathers.pcx", 238, 81);
		if (_gameFlags6 & 0x4000)
			_vm->drawImageToScreen(kra23Gxl, "nomoney.pcx", 241, 67);
		else
			_vm->drawImageToScreen(kra23Gxl, "money.pcx", 238, 65);
	}
	CursorMan.showMouse(true);
	delete kra23Gxl;

	if (!(_gameFlags1 & 0x10))
		moveObjectToRoom(kObjR23Strongbox, 23);
	_gameFlags0 |= 0x80;
	displayText(1045);
}

// Use the pillow with the pistol, once the strongbox is found: the pillow muffles the shot (shopil0.pcx to shopil12.pcx)
void GameDarkHalf::r23_usePillowWithPistol() {
	static const char *const kShootPictures[13] = {
		"shopil0.pcx", "shopil1.pcx", "shopil2.pcx", "shopil3.pcx", "shopil4.pcx", "shopil5.pcx", "shopil6.pcx",
		"shopil7.pcx", "shopil8.pcx", "shopil9.pcx", "shopil10.pcx", "shopil11.pcx", "shopil12.pcx"
	};

	if (!(_gameFlags0 & 0x80)) {
		displayText(1148);
		return;
	}

	CursorMan.showMouse(false);
	// The top of the room is redrawn over the inventory
	const Graphics::Surface topPart = _backgroundSurface->getSubArea(Common::Rect(0, 0, 320, 43));
	_vm->_screen->drawSurface(&topPart, 0, 0);
	_isInventoryOpen = false;

	GxlArchive *kra23Gxl = new GxlArchive("kra23");
	for (int i = 0; i < 13; ++i) {
		if (i == 5)
			_vm->playSound("gunm.snd", true, 9000);
		_vm->drawImageToScreen(kra23Gxl, kShootPictures[i], 236, 43);
		_vm->waitMillis(200);
	}
	_vm->drawImageToScreen(kra23Gxl, "closlit.pcx", 236, 44);
	_vm->drawImageToScreen(kra23Gxl, "feathers.pcx", 238, 81);
	_vm->drawImageToScreen(kra23Gxl, "money.pcx", 238, 65);
	_gameFlags1 |= 0x10;
	CursorMan.showMouse(true);
	delete kra23Gxl;

	moveObjectToNowhere(kObjR23Strongbox);
	moveObjectToRoom(kObjR23Money, 23);
	moveObjectToRoom(kObjR23Feathers, 23);
	_inventoryItems[kItemPillow].locationId = -2;
}

} // End of namespace DarkHalf
} // End of namespace WW
