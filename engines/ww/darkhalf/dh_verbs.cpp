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
	if (_verbNumber == 0 && guess_handleLookCloseup())
		return;

	// The phone rings in the living room and the bedroom: nothing can be done but answering it (object 4, the telephone)
	if ((_roomNumber == 0 || _roomNumber == 1) && (_gameFlags2 & 1) && _hotspotTextId != 4) {
		phoneRings();
		return;
	}

	// Same in Rick's office, except for the object 258 (the telephone)
	if (_roomNumber == 26 && (_gameFlags3 & 0x4000) && _hotspotTextId != 258) {
		phoneRings();
		return;
	}

	// Look at an inventory item: the descriptions start at 1000 in response.txt
	if (_hotspotTextId < 0 && _verbNumber == 0) {
		if (_hotspotTextId == inventoryHotspotId(4)) {
			// Money: depends on the amount left
			if (_moneyAmount == 6)
				displayText(1004);
			else if (_moneyAmount == 9)
				displayText(1041);
			else if (_moneyAmount == 15)
				displayText(1042);
			else if (_moneyAmount == 3)
				displayText(1115);
		} else if (_hotspotTextId == inventoryHotspotId(1)) {
			// Quarters
			if (_quarterCount == 3)
				displayText(1001);
			else if (_quarterCount == 2)
				displayText(1080);
			else
				displayText(1081);
		} else if (_hotspotTextId == inventoryHotspotId(39) && (_gameFlags1 & 0x10)) {
			// Pistol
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

	if (_hotspotTextId == inventoryHotspotId(2) && _verbNumber == kVerbOpen) {
		// Open the camera: the film is inside
		if (_gameFlags2 & 0x100) {
			displayText(1116);
		} else if (_gameFlags0 & 0x800) {
			displayText(1068);
		} else {
			displayText(1067);
			_gameFlags0 |= 0x800;
			_hotspotTextId = -1;
			_inventoryItems[10].locationId = -1;
			_isInventoryOpen = false;
			guess_toggleInventory();
		}
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(13) && _verbNumber == kVerbOpen) {
		// Open the first aid kit: the gauze is inside
		if (_gameFlags7 & 0x800) {
			displayText(1134);
		} else {
			displayText(1135);
			_gameFlags7 |= 0x800;
			_hotspotTextId = -1;
			_inventoryItems[37].locationId = -1;
			_isInventoryOpen = false;
			guess_toggleInventory();
		}
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(2) && _isSecondObjectMode && _firstObjectId == inventoryHotspotId(35) && _verbNumber == kVerbUse) {
		// Use the new film with the camera
		displayText(1110);
		_gameFlags2 |= 0x100;
		_inventoryItems[35].locationId = -2;
		guess_toggleInventory();
		guess_toggleInventory();
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(18) && _isSecondObjectMode && _firstObjectId == inventoryHotspotId(37) && _verbNumber == kVerbUse) {
		// Use the gauze with the bloody whiskey bottle: bottle with wick
		displayText(1065);
		_inventoryItems[37].locationId = -2;
		_inventoryItems[18].locationId = -2;
		_inventoryItems[9].locationId = -1;
		guess_toggleInventory();
		guess_toggleInventory();
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(9) && _isSecondObjectMode && _firstObjectId == inventoryHotspotId(38) && _verbNumber == kVerbUse) {
		// Use the cigarette lighter with the bottle with wick: molotov cocktail
		displayText(1029);
		_inventoryItems[9].locationId = -2;
		_inventoryItems[29].locationId = -1;
		guess_toggleInventory();
		guess_toggleInventory();
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(19) && _verbNumber == kVerbOpen) {
		// Open the wad of tissue: tissue with eyeball
		displayText(1099);
		_hotspotTextId = -1;
		_inventoryItems[20].locationId = -1;
		_inventoryItems[19].locationId = -2;
		_isInventoryOpen = false;
		guess_toggleInventory();
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(5) && _verbNumber == kVerbUse) {
		// Use the clean shirt
		if (_gameFlags1 & 0x8000) {
			displayText(1095);
			_hotspotTextId = -1;
			_gameFlags1 &= ~0x8000;
			_inventoryItems[5].locationId = -2;
		} else {
			displayText(1096);
		}
		return;
	}

	if (_hotspotTextId == inventoryHotspotId(22) && _verbNumber == kVerbUse) {
		// Use the bird whistle
		displayText(1108);
		return;
	}

	if (_verbNumber == 0 && _hotspotTextId == 260) {
		r26_lookAtBook();
		return;
	}

	switch (_roomNumber) {
	case 0:
		// TODO: r0_handleVerb
		guess_tempLookAtFallback();
		break;
	case 1:
		// TODO: r1_handleVerb
		guess_tempLookAtFallback();
		break;
	case 2:
		r2_handleVerb();
		break;
	case 3:
		// TODO: r3_handleVerb
		guess_tempLookAtFallback();
		break;
	case 4:
	case 24:
	case 25:
		// TODO: r4_r24_r25_handleVerb
		guess_tempLookAtFallback();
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
		// TODO: r14_r22_r23_handleVerb
		guess_tempLookAtFallback();
		break;
	case 15:
	case 27:
		// TODO: r15_r27_handleVerb
		guess_tempLookAtFallback();
		break;
	case 16:
		r16_handleVerb();
		break;
	case 20:
		r20_handleVerb();
		break;
	case 21:
		// TODO: r21_handleVerb
		guess_tempLookAtFallback();
		break;
	case 26:
	case 28:
		// TODO: r26_r28_handleVerb
		guess_tempLookAtFallback();
		break;
	case 31:
		// TODO: r31_handleVerb
		guess_tempLookAtFallback();
		break;
	case 32:
		// TODO: r32_handleVerb
		guess_tempLookAtFallback();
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

// Temporary, until all the room handlers are implemented: the default "look at" of the room handlers
void GameDarkHalf::guess_tempLookAtFallback() {
	if (_verbNumber == 0)
		displayText(_hotspotTextId);
}

// TODO: close-ups displayed when looking at some objects (bigliz.pcx, wedphoto.pcx, picture.pcx, book.pcx, liznote.pcx,
// gnote.pcx, cnotes.pcx...). Returns true when the object was handled.
bool GameDarkHalf::guess_handleLookCloseup() {
	return false;
}

// TODO
void GameDarkHalf::guess_toggleInventory() {
	warning("guess_toggleInventory: not implemented yet");
}

// TODO
void GameDarkHalf::r0_copsCatchThadSneakingOut() {
	warning("r0_copsCatchThadSneakingOut: not implemented yet");
}

// Also called by refreshBackground when entering rooms 0, 1 and 26 while the phone rings
void GameDarkHalf::phoneRings() {
	_vm->playSound("tring.snd", true, 15000);
	guess_beginDialog("misc.txt");
	CursorMan.showMouse(false);
	guess_displayDialog(66, false, 0, false, nullptr, 0);
	_vm->waitMillis(2000);

	if (_chapter == 3)
		guess_displayDialog(67, true, 0, false, nullptr, 1);
	else if (_gameFlags3 & 0x200)
		guess_displayDialog(118, true, 0, false, nullptr, 1);
	else if (_gameFlags3 & 0x4000)
		guess_displayDialog(121, true, 0, false, nullptr, 1);

	_vm->waitMillis(2000);
	guess_endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

void GameDarkHalf::r26_lookAtBook() {
	CursorMan.showMouse(false);
	guess_beginDialog("misc.txt");
	guess_displayDialog(122, false, 0, false, nullptr, 0);
	_vm->waitMillis(4000);
	guess_displayDialog(120, false, 0, false, nullptr, 0);
	_vm->waitMillis(8000);
	guess_endDialog();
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
			if (_hotspotTextId == 60) {
				r6_scrollToRoom7();
			} else if (_hotspotTextId == 59) {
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
			if (_hotspotTextId == 63)
				r7_talkToDigger();
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == 62)
				r7_scrollToRoom6();
			else if (_hotspotTextId == 61 && (_gameFlags0 & 4))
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
			if (_hotspotTextId == 64)
				displayText(1141);
			else if (_hotspotTextId == 63)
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
			if (_hotspotTextId == 67)
				r30_pickUpRopeOrFlashlight(true);
			else if (_hotspotTextId == 68)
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

// TODO
void GameDarkHalf::r7_talkToDigger() {
	warning("r7_talkToDigger: not implemented yet");
}

void GameDarkHalf::r30_pickUpRopeOrFlashlight(bool isRope) {
	GxlArchive *kra07Gxl = new GxlArchive("kra07");
	displayText(1065);
	CursorMan.showMouse(false);

	// Objects 67 and 68 are the rope and the flashlight
	if (isRope) {
		drawRoomImage(kra07Gxl, "ropespot.pcx", 80, 45);
		_inventoryItems[15].locationId = -1;
		moveObjectToRoom(67, -1);
	} else {
		drawRoomImage(kra07Gxl, "litespot.pcx", 191, 40);
		_inventoryItems[25].locationId = -1;
		moveObjectToRoom(68, -1);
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
		if (_hotspotTextId == 140)
			refreshBackground(6, 5, 125, 5, true);
		else if (_hotspotTextId == 141)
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
		_inventoryItems[2].locationId = -1;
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
			if (_hotspotTextId == 79) {
				// Restaurant door
				refreshBackground(16, 315, 115, 1, true);
			} else if (_hotspotTextId == 84) {
				// Barber shop door
				if (_gameFlags6 & 0x800)
					displayText(1190);
				else
					refreshBackground(20, 315, 105, 1, true);
			} else if (_hotspotTextId == 86) {
				// Hardware store door
				if (_chapter > 2 && !(_gameFlags3 & 4)) {
					displayCloseupPicture("sign.pcx");
					displayText(1181);
				} else {
					refreshBackground(21, 185, 95, 1, true);
				}
			} else if (_hotspotTextId == 83) {
				r10_r11_openPhoneBooth();
			} else if (_hotspotTextId == 80) {
				// Tavern door
				displayText(1189);
			}
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == 85)
				refreshBackground(14, 265, 85, 2, true);
			else if (_hotspotTextId == 81)
				refreshBackground(8, 15, 125, 3, true);
			break;
		case kVerbUse:
			if (_hotspotTextId == 82)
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
			if (_hotspotTextId == 88) {
				// Photo shop door
				refreshBackground(13, 245, 95, 1, true);
			} else if (_hotspotTextId == 91) {
				// Barber shop door
				if (_gameFlags6 & 0x800)
					displayText(1190);
				else
					refreshBackground(20, 315, 105, 1, true);
			} else if (_hotspotTextId == 87) {
				// Hardware store door
				if (_chapter > 2 && !(_gameFlags3 & 4)) {
					displayCloseupPicture("sign.pcx");
					displayText(1181);
				} else {
					refreshBackground(21, 185, 95, 1, true);
				}
			} else if (_hotspotTextId == 90) {
				r10_r11_openPhoneBooth();
			}
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == 92)
				refreshBackground(14, 265, 85, 2, true);
			break;
		case kVerbUse:
			if (_hotspotTextId == 89)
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
			if (_hotspotTextId == 95) {
				// Tavern door
				refreshBackground(2, 45, 95, 0, true);
			} else if (_hotspotTextId == 94) {
				// Restaurant door
				refreshBackground(16, 315, 115, 1, true);
			} else if (_hotspotTextId == 97) {
				// Telephone booth
				displayText(1082);
			} else if (_hotspotTextId == 98) {
				// Barber shop door
				displayText(1052);
			}
		} else if (_verbNumber == kVerbUse) {
			if (_hotspotTextId == 97)
				displayText(1082);
		}
		break;

	case 18:
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbSearch:
			if (_hotspotTextId == 104)
				r18_searchTruck(0);
			else
				displayText(105);	// Description of the truck bed (object 105)
			break;
		case kVerbOpen:
			if (_hotspotTextId == 104)
				r18_searchTruck(0);
			else if (_hotspotTextId == 101)
				displayText(1082);
			else if (_hotspotTextId == 102 || _hotspotTextId == 100)
				displayText(1052);
			break;
		case kVerbUse:
			if (_hotspotTextId == 101)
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
	if (_firstObjectId != inventoryHotspotId(1)) {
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

	guess_phoneCallCutscene();
	--_quarterCount;
	_gameFlags1 &= ~0x100;
	_gameFlags1 |= 0x200 | 0x400 | 0x800;
	refreshBackground(_roomNumber, thadX, 125, 1, true);
}

// TODO: kra31 (botspot.pcx, buttspot.pcx, penspot.pcx), room 31
void GameDarkHalf::r18_searchTruck(int arg) {
	warning("r18_searchTruck(%d): not implemented yet", arg);
}

// TODO: called after dialing in the telephone booth
void GameDarkHalf::guess_phoneCallCutscene() {
	warning("guess_phoneCallCutscene: not implemented yet");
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
	// Objects 117/128: pistol, 118/129: mailbox, 119/130: front door, 120/131: tree branches, 122/133: windows (rooms 12/19)
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbOpen:
		if (_hotspotTextId == 118 || _hotspotTextId == 129)
			r12_r19_openCloseMailbox(true);
		else if (_hotspotTextId == 119 || _hotspotTextId == 130)
			refreshBackground(0, 55, 95, 5, true);
		else if (_hotspotTextId == 122 || _hotspotTextId == 133)
			displayText(1166);
		break;
	case kVerbClose:
		if (_hotspotTextId == 118 || _hotspotTextId == 129)
			r12_r19_openCloseMailbox(false);
		break;
	case kVerbUse:
		if (_hotspotTextId == 118 || _hotspotTextId == 129) {
			if (!(_gameFlags0 & 0x40))
				displayText(1079);
			else if (_firstObjectId == inventoryHotspotId(39))
				r12_r19_putPistolInMailbox(true);
			else if (_firstObjectId == inventoryHotspotId(18))
				displayText(1040);
			else
				displayText(1063);
		}
		break;
	case kVerbPickUp:
		if (_hotspotTextId == 120 || _hotspotTextId == 131)
			displayText(1083);
		else if (_hotspotTextId == 117 || _hotspotTextId == 128)
			r12_r19_putPistolInMailbox(false);
		break;
	case kVerbPull:
		if (_hotspotTextId == 120 || _hotspotTextId == 131)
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
	if (open && _inventoryItems[39].locationId == 12) {
		moveObjectToRoom(117, 12);
		moveObjectToRoom(128, 19);
		drawRoomImage(roomGxl, "pistol.pcx", 193, 103);
	} else {
		moveObjectToNowhere(117);
		moveObjectToNowhere(128);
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
		guess_toggleInventory();

	displayCharacterSpriteAction(0, 7);
	displayText(1065);
	if (put) {
		_inventoryItems[39].locationId = 12;
		moveObjectToRoom(117, 12);
		moveObjectToRoom(128, 19);
	} else {
		_inventoryItems[39].locationId = -1;
		moveObjectToNowhere(117);
		moveObjectToNowhere(128);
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
	_inventoryItems[7].locationId = -1;
	_gameFlags7 |= 1;
	displayCharacterSpriteAction(0, 5);
}

void GameDarkHalf::r2_handleVerb() {
	// Objects 143: stein, 144: bartender, 145: exit, 146: trash can, 148: barstools, 149: glasses
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == 145)
			refreshBackground(17, 145, 75, 5, true);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == 143)
			r2_pickUpStein();
		else if (_hotspotTextId == 146)
			displayText(1063);
		else if (_hotspotTextId == 148)
			displayText(1153);
		else if (_hotspotTextId == 149)
			displayText(1154);
		break;
	case kVerbUse:
		if (_hotspotTextId == 146)
			displayText(1151);
		else
			displayText(1152);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == 144)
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
	_inventoryItems[11].locationId = -1;
	_gameFlags6 |= 2;
	moveObjectToRoom(143, -2);
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
	displayText(1065);
}

// TODO
void GameDarkHalf::r2_talkToBartender() {
	warning("r2_talkToBartender: not implemented yet");
}

void GameDarkHalf::r16_handleVerb() {
	// Objects 159: glass, 160: quarters, 161: lighter, 162: seat cushion, 163: booth, 164: exit
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == 159)
			r16_pickUpGlass();
		else if (_hotspotTextId == 160)
			r16_pickUpQuartersOrLighter(true);
		else if (_hotspotTextId == 161)
			r16_pickUpQuartersOrLighter(false);
		break;
	case kVerbPull:
		if (_hotspotTextId == 162)
			guess_r16_moveCushion(1);
		break;
	case kVerbUse:
		if (_hotspotTextId == 163) {
			guess_r16_useBooth(1);
		} else if (_hotspotTextId == inventoryHotspotId(3) && _firstObjectId == inventoryHotspotId(38)) {
			r16_lightCigaretteButt();
		} else if (_hotspotTextId == inventoryHotspotId(26) && _firstObjectId == inventoryHotspotId(31)) {
			// Pencil and blank piece of paper
			if (!(_gameFlags4 & 0x8000))
				guess_writeInTrance();
			else
				displayText(1183);
		} else {
			displayText(1063);
		}
		break;
	case kVerbWalkTo:
		if (_hotspotTextId == 164) {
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
	_inventoryItems[12].locationId = -1;
	_gameFlags6 |= 4;
	moveObjectToNowhere(159);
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
		_inventoryItems[1].locationId = -1;
		moveObjectToNowhere(160);
	} else {
		_gameFlags6 |= 0x400;
		_inventoryItems[38].locationId = -1;
		moveObjectToNowhere(161);
	}

	refreshBackground(_roomNumber, _thadX, _thadY, 4, false);
	displayText(1065);
	if ((_gameFlags6 & 0x200) && (_gameFlags6 & 0x400))
		guess_r16_moveCushion(0);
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

// TODO: cush*.pcx
void GameDarkHalf::guess_r16_moveCushion(int arg) {
	warning("guess_r16_moveCushion(%d): not implemented yet", arg);
}

// TODO: sitthad*.pcx
void GameDarkHalf::guess_r16_useBooth(int arg) {
	warning("guess_r16_useBooth(%d): not implemented yet", arg);
}

// TODO
void GameDarkHalf::guess_writeInTrance() {
	warning("guess_writeInTrance: not implemented yet");
}

// Displays the whole background
void GameDarkHalf::displayBackground() {
	_vm->_screen->drawSurface(_backgroundSurface, 0, 0);
}

void GameDarkHalf::r5_r8_handleVerb() {
	if (_roomNumber == 5) {
		// Objects 248: window, 249: chairs, 251: door, 253: books, 254: projector
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == 248)
				displayText(1053);
			else if (_hotspotTextId == 251)
				displayText(1122);
			break;
		case kVerbClose:
			if (_hotspotTextId == 248)
				displayText(1120);
			break;
		case kVerbUse:
			if (_hotspotTextId == 249)
				displayText(1121);
			else if (_hotspotTextId == 253)
				displayText(1123);
			else if (_hotspotTextId == 254)
				displayText(1124);
			else if (_hotspotTextId == 248)
				guess_r5_climbOutWindow();
			else if (_hotspotTextId == inventoryHotspotId(8))
				guess_r5_putOnDisguise();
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
		// Objects 242: window, 243: tree, 244: door, 246: bench, 247: town
		switch (_verbNumber) {
		case kVerbLook:
			displayText(_hotspotTextId);
			break;
		case kVerbOpen:
			if (_hotspotTextId == 244)
				displayText(1118);
			else if (_hotspotTextId == 242)
				displayText(1119);
			break;
		case kVerbUse:
			if (_hotspotTextId == 246)
				displayText(1117);
			else if (_hotspotTextId == 243 && _firstObjectId == inventoryHotspotId(15))
				guess_r8_useRopeOnTree();
			else
				displayText(1063);
			break;
		case kVerbWalkTo:
			if (_hotspotTextId == 247)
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

// TODO: thadgo0.pcx, dthadgo0.pcx, climb18.pcx, kra08
void GameDarkHalf::guess_r5_climbOutWindow() {
	warning("guess_r5_climbOutWindow: not implemented yet");
}

// TODO: fdisg.pcx (kua02)
void GameDarkHalf::guess_r5_putOnDisguise() {
	warning("guess_r5_putOnDisguise: not implemented yet");
}

// TODO: climb0.pcx, text 1170
void GameDarkHalf::guess_r8_useRopeOnTree() {
	warning("guess_r8_useRopeOnTree: not implemented yet");
}

void GameDarkHalf::r13_handleVerb() {
	// Objects 107: front door, 108: photos, 109: salesman (the manager), 110: salesman (the kid), 111: film, 112: sign
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbOpen:
		if (_hotspotTextId == 107)
			refreshBackground(11, 165, 125, 2, true);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == 109) {
			if (_chapter > 2)
				r13_managerRefusesToTalk();
			else
				guess_r13_talkToManager();
		} else if (_hotspotTextId == 110) {
			if (_chapter == 2) {
				// Film (item 10) left at the photo store or not
				if (_inventoryItems[10].locationId == 13)
					guess_r13_kidDialog(2);
				else
					guess_r13_kidDialog(3);
			} else if (_chapter >= 3) {
				guess_r13_kidDialog(4);
			}
		}
		break;
	case kVerbGiveTo:
		if (_hotspotTextId == 110) {
			if (_firstObjectId == inventoryHotspotId(2))
				guess_r13_kidDialog(0);
			else if (_firstObjectId == inventoryHotspotId(10))
				guess_r13_kidDialog(1);
			else if (_firstObjectId == inventoryHotspotId(17))
				guess_r13_giveBookToKid();
			else if (_firstObjectId == inventoryHotspotId(4))
				guess_r13_giveMoneyToKid();
			else
				displayText(1075);
		} else if (_hotspotTextId == 109) {
			if (_firstObjectId == inventoryHotspotId(4))
				guess_r13_giveMoneyToManager();
			else
				displayText(1063);
		}
		break;
	case kVerbPickUp:
		if (_hotspotTextId == 111)
			r13_pickUpFilm();
		else if (_hotspotTextId == 108)
			r13_pickUpPhotos();
		else if (_hotspotTextId == 112)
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
	guess_beginDialog("misc.txt");
	CursorMan.showMouse(false);
	guess_displayDialog(82, false, 0, false, nullptr, 0);
	_vm->waitMillis(4000);
	guess_endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// The new film, bought at the photo store
void GameDarkHalf::r13_pickUpFilm() {
	displayText(1065);
	_gameFlags6 |= 0x8000;
	moveObjectToNowhere(111);
	_inventoryItems[35].locationId = -1;
	refreshBackground(_roomNumber, _thadX, _thadY, 3, false);
}

// The photos: picture of the killer (item 32)
void GameDarkHalf::r13_pickUpPhotos() {
	displayText(1065);
	displayCharacterSpriteAction(1, 1);
	_gameFlags7 |= 0x200;
	_inventoryItems[32].locationId = -1;
	moveObjectToNowhere(108);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

// TODO
void GameDarkHalf::guess_r13_talkToManager() {
	warning("guess_r13_talkToManager: not implemented yet");
}

// TODO
void GameDarkHalf::guess_r13_kidDialog(int arg) {
	warning("guess_r13_kidDialog(%d): not implemented yet", arg);
}

// TODO
void GameDarkHalf::guess_r13_giveBookToKid() {
	warning("guess_r13_giveBookToKid: not implemented yet");
}

// TODO
void GameDarkHalf::guess_r13_giveMoneyToKid() {
	warning("guess_r13_giveMoneyToKid: not implemented yet");
}

// TODO
void GameDarkHalf::guess_r13_giveMoneyToManager() {
	warning("guess_r13_giveMoneyToManager: not implemented yet");
}

void GameDarkHalf::r20_handleVerb() {
	// Objects 165: barber, 166: razor, 167: door, 169: chair, 171: hair dryer, 172: hair products
	switch (_verbNumber) {
	case kVerbLook:
		displayText(_hotspotTextId);
		break;
	case kVerbPickUp:
		if (_hotspotTextId == 166)
			r20_pickUpRazor();
		else
			displayText(1060);
		break;
	case kVerbTalkTo:
		if (_hotspotTextId == 165) {
			if (_chapter == 2)
				guess_r20_talkToBarberChapter2();
			else if (_chapter == 3)
				guess_r20_talkToBarberChapter3();
		} else {
			displayText(1164);
		}
		break;
	case kVerbOpen:
		if (_hotspotTextId == 167) {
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
		if (_hotspotTextId == 169)
			displayText(1160);
		else if (_hotspotTextId == 171)
			displayText(1162);
		else if (_hotspotTextId == 172)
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
	_inventoryItems[28].locationId = -1;
	moveObjectToNowhere(166);
	refreshBackground(_roomNumber, _thadX, _thadY, 1, false);
}

// TODO
void GameDarkHalf::guess_r20_talkToBarberChapter2() {
	warning("guess_r20_talkToBarberChapter2: not implemented yet");
}

// TODO
void GameDarkHalf::guess_r20_talkToBarberChapter3() {
	warning("guess_r20_talkToBarberChapter3: not implemented yet");
}

} // End of namespace DarkHalf
} // End of namespace WW
