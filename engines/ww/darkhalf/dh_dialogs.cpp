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

#include "common/array.h"
#include "common/file.h"
#include "common/system.h"
#include "graphics/cursorman.h"

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/gxlarchive.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// Dialog texts: records of 242 bytes, the text ends with a '+'
static const int kDialogRecordSize = 242;
static const int kDialogLineHeight = 8;	// CHECKME: line spacing of txWrapText (font height 7 + 1), matches the original screenshots
static const byte kDialogTextColors[2] = { 4, 11 };
static const byte kDialogDefaultTextColor = 15;

// Selects the text file of the dialog, and the colors used in the bottom part of the screen
void GameDarkHalf::beginDialog(const char *filename) {
	_isInDialog = true;
	_dialogFilename = filename;
}

void GameDarkHalf::endDialog() {
	_isInDialog = false;
}

// Displays a text of the dialog file in the bottom part of the screen.
// With append, the text is displayed 16 pixels under the previous one, without clearing the area.
// skipPrefix skips the first 3 characters of the record (the "1) " of the choices, when Thad says it).
// With highlightedChoice (1 to 3), the three choices are displayed: textId, then choices[1] and choices[2],
// the highlighted one in color 11, the others in color 15.
void GameDarkHalf::displayDialog(int textId, bool append, int highlightedChoice, bool skipPrefix, const int16 *choices, int colorIndex) {
	_dialogTextId = textId;
	_dialogHighlightedChoice = highlightedChoice;
	_dialogChoices = choices;
	_dialogTextX = 0;

	if (!append) {
		_dialogTextY = 135;
		if (highlightedChoice == 0 || colorIndex == 0)
			_vm->_screen->fillRect(0, 133, 320, 200, 0);
	} else {
		_dialogTextY += 16;
	}

	Common::File fd;
	if (!fd.open(Common::Path(_dialogFilename)))
		error("displayDialog() Could not open %s", _dialogFilename.c_str());

	fd.seek(textId * kDialogRecordSize + (skipPrefix ? 3 : 0));
	drawDialogText(fd, highlightedChoice ? highlightedChoice : colorIndex);

	if (highlightedChoice) {
		_dialogTextY += 16;
		_dialogChoice2Y = _dialogTextY;
		_dialogTextX = 0;
		fd.seek(choices[1] * kDialogRecordSize);
		drawDialogText(fd, (highlightedChoice == 2) ? 1 : 2);

		_dialogTextY += 16;
		_dialogChoice3Y = _dialogTextY;
		_dialogTextX = 0;
		fd.seek(choices[2] * kDialogRecordSize);
		drawDialogText(fd, (highlightedChoice == 3) ? 1 : 2);
	}

	fd.close();
}

// Waits for a click on one of the three choices displayed by displayDialog, and returns its text id.
// Moving the mouse over a choice highlights it.
int GameDarkHalf::selectDialogChoice(const int16 *choices) {
	int result = -1;
	CursorMan.showMouse(true);

	while (result == -1 && !_vm->shouldQuit()) {
		InputEvent event;
		if (!pollInput(event)) {
			g_system->updateScreen();
			g_system->delayMillis(10);
			continue;
		}
		if (event.y <= 133)
			continue;

		if (event.flags & kInputLeftClick) {
			if (event.y < _dialogChoice2Y)
				result = choices[0];
			else if (event.y < _dialogChoice3Y)
				result = choices[1];
			else
				result = choices[2];
		} else {
			int line;
			if (event.y < _dialogChoice2Y)
				line = 1;
			else if (event.y < _dialogChoice3Y)
				line = 2;
			else
				line = 3;
			highlightDialogChoice(line);
			_dialogHighlightedChoice = line;
		}
	}

	CursorMan.showMouse(false);
	return result;
}

// Redisplays the choices with another one highlighted (over the previous display, without clearing it)
void GameDarkHalf::highlightDialogChoice(int choice) {
	if (choice == _dialogHighlightedChoice)
		return;

	CursorMan.showMouse(false);
	displayDialog(_dialogTextId, false, choice, false, _dialogChoices, 1);
	CursorMan.showMouse(true);
}

// Reads the text at the current position of the file and draws it at (_dialogTextX, _dialogTextY), wrapped in the screen width
void GameDarkHalf::drawDialogText(Common::File &fd, int colorIndex) {
	const byte color = colorIndex < 2 ? kDialogTextColors[colorIndex] : kDialogDefaultTextColor;

	char buffer[301];
	memset(buffer, 0, sizeof(buffer));
	fd.read(buffer, 300);

	int length = 0;
	while (length < 300 && buffer[length] != '+')
		++length;
	buffer[length] = 0;

	// The original splits the texts longer than 127 characters in two calls to txWrapText, which can't handle more
	Common::Array<Common::String> lines;
	int x = _dialogTextX;
	const char *textP = buffer;
	while (*textP) {
		while (*textP == ' ')
			++textP;
		// Find the longest part of the text which fits in the remaining width
		const char *lineEndP = textP;
		const char *lastSpaceP = nullptr;
		int width = 0;
		while (*lineEndP) {
			const int charWidth = _font->getCharWidth(*lineEndP);
			if (x + width + charWidth > 320)
				break;
			if (*lineEndP == ' ')
				lastSpaceP = lineEndP;
			width += charWidth;
			++lineEndP;
		}
		// When the line is full on a space, it's cut there. Otherwise, at the last space
		if (*lineEndP && *lineEndP != ' ' && lastSpaceP)
			lineEndP = lastSpaceP;

		lines.push_back(Common::String(textP, lineEndP));
		textP = lineEndP;
		x = 0;
	}

	for (uint i = 0; i < lines.size(); ++i) {
		_vm->_screen->drawText(_font, lines[i].c_str(), _dialogTextX, _dialogTextY, color);
		if (i + 1 < lines.size()) {
			_dialogTextX = 0;
			_dialogTextY += kDialogLineHeight;
		}
	}
}

// Message of a text file displayed in the bottom part of the screen for a few seconds, then the interface is redrawn
void GameDarkHalf::guess_showDialogMessage(int textId, int seconds) {
	CursorMan.showMouse(false);
	beginDialog("misc2.txt");
	displayDialog(textId, false, 0, false, nullptr, 1);
	_vm->waitMillis(seconds * 1000);
	endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// Game over: Thad is arrested. The reason is a text of arrest.txt (1 to 17).
// The original then frees everything and exits to DOS; ScummVM quits the game, so the callers must return after it.
void GameDarkHalf::gameOverArrested(int reason) {
	CursorMan.showMouse(false);
	_vm->_screen->clear(0);
	_vm->paletteFadeOut(0, 256, 32);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("meanwhil.xmi");

	GxlArchive *kea00Gxl = new GxlArchive("kea00");
	_vm->drawImageToScreen(kea00Gxl, "arrest.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 4);
	_vm->playSound("police.snd", true, 9000);

	beginDialog("arrest.txt");
	displayDialog(0, false, 0, false, nullptr, 0);
	displayDialog(reason, true, 0, false, nullptr, 0);
	_vm->waitMillis(8000);
	_vm->drawImageToScreen(kea00Gxl, "gameover.pcx", 57, 83, true);
	delete kea00Gxl;
	endDialog();
	_vm->waitMillis(6000);

	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	_vm->quitGame();
	// The quit event is processed at once, so that shouldQuit() is true when returning to the caller
	_vm->updateEvents();
}

// Interrogations by the two cops in Thad's living room (interr.txt, faces in kfa03.gxl)

// Lip sync sequences of the interrogations, "<tick>:<frame><letter>" (see r0_animateInterrogation)
static const char *const kInterrogationSequences[4] = {
	"1:1z3:2z3:1a4:1z4:0a7:2z8:1z10:1b11:0b12:2z14:1z17:3a18:2z19:1z0",				// The second cop talks
	"1:2x2:1a2:3x3:3x4:0a4:2x5:3x6:1x6:1c7:3x8:0c8:1x9:2x10:1x11:3x12:0x0",			// Thad talks
	"1:2z2:1c2:3z3:3z3:0c4:2z5:3z6:1z6:1b7:3z8:0b8:1z0",								// The second cop talks
	"1:2x2:1b3:3x5:3x4:0b6:2x8:3x10:1x6:1a11:3x8:0a13:1x15:2x17:1x18:3x19:0x0"		// Thad talks
};

// The cops come in (cwalk0.pcx to cwalk12.pcx), then the interrogation starts
void GameDarkHalf::r0_copsComeIn(int interrogation) {
	CursorMan.showMouse(false);
	walkTo(135, 115);

	GxlArchive *kra00Gxl = new GxlArchive("kra00");
	WWSurface *frameSurface = new WWSurface(190, 132);
	for (int i = 0; i < 13; ++i) {
		// Each frame is built in a virtual: the background, the cops, then Thad (standing sprite 5) over them
		frameSurface->copyRectToSurface(*_backgroundSurface, 0, 0, Common::Rect(0, 0, 190, 132));
		const Common::String filename = Common::String::format("cwalk%d.pcx", i);
		if (i < 7)
			_vm->drawImageToSurface(kra00Gxl, filename.c_str(), frameSurface, 59, 47);
		else
			_vm->drawImageToSurface(kra00Gxl, filename.c_str(), frameSurface, 94, 48);
		frameSurface->drawSurfaceTransparent(_standingSprites[5], 110, 70);
		_vm->_screen->drawSurface(frameSurface, 0, 0);
		// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
		_vm->waitMillis(80);	// CHECKME: delay
	}
	delete frameSurface;
	delete kra00Gxl;
	CursorMan.showMouse(true);

	r0_interrogation(interrogation);
}

void GameDarkHalf::r0_interrogation(int interrogation) {
	CursorMan.showMouse(false);
	_kfa03Gxl = new GxlArchive("kfa03");
	_vm->_screen->clear(0);
	_vm->drawImageToScreen(_kfa03Gxl, "backg.pcx", 0, 0);
	beginDialog("interr.txt");

	switch (interrogation) {
	case 1:
		r0_interrogationHomer();
		break;
	case 2:
		r0_interrogationFred();
		break;
	case 3:
		r0_interrogationMiriam();
		break;
	default:
		break;
	}

	CursorMan.showMouse(true);
	delete _kfa03Gxl;
	_kfa03Gxl = nullptr;
	endDialog();
}

// Animation of the faces. The sequence is made of "<tick>:<frame><letter>" items: at the given tick (150 ms),
// the frame (one digit) of the picture series given by the letter is displayed:
// a, b, c: eyes of Thad, of the first cop and of the second cop. x, y, z: their mouths.
// The sequence ends with a tick 0, which is never reached.
void GameDarkHalf::r0_animateInterrogation(int duration, const char *sequence) {
	static const char *const kThadEyes[4] = { "thadeye0.pcx", "thadeye1.pcx", "thadeye2.pcx", "thadeye3.pcx" };
	static const char *const kCop1Eyes[4] = { "cop1eye0.pcx", "cop1eye1.pcx", "cop1eye2.pcx", "cop1eye3.pcx" };
	static const char *const kCop2Eyes[4] = { "cop2eye0.pcx", "cop2eye1.pcx", "cop2eye2.pcx", "cop2eye3.pcx" };
	static const char *const kThadMouth[5] = { "thadmou0.pcx", "thadmou1.pcx", "thadmou2.pcx", "thadmou3.pcx", "thadmou4.pcx" };
	static const char *const kCop1Mouth[2] = { "cop1mou0.pcx", "cop1mou1.pcx" };
	static const char *const kCop2Mouth[4] = { "cop2mou0.pcx", "cop2mou1.pcx", "cop2mou2.pcx", "cop2mou3.pcx" };

	int pos = 0;
	int nextTick = atoi(sequence);
	for (int tick = 1; tick <= duration; ++tick) {
		while (tick == nextTick) {
			while (sequence[pos++] != ':')
				;
			const int frame = atoi(sequence + pos++);
			const char series = sequence[pos++];
			const char *filename = nullptr;
			int x = 0, y = 0;
			switch (series) {
			case 'a':
				filename = kThadEyes[frame];
				x = 45;
				y = 44;
				break;
			case 'b':
				filename = kCop1Eyes[frame];
				x = 149;
				y = 30;
				break;
			case 'c':
				filename = kCop2Eyes[frame];
				x = 226;
				y = 41;
				break;
			case 'x':
				filename = kThadMouth[frame];
				x = 36;
				y = 66;
				break;
			case 'y':
				filename = kCop1Mouth[frame];
				x = 153;
				y = 47;
				break;
			case 'z':
				filename = kCop2Mouth[frame];
				x = 231;
				y = 63;
				break;
			default:
				break;
			}
			// In the original, an unknown letter displays the previous picture again
			if (filename)
				_vm->drawImageToScreen(_kfa03Gxl, filename, x, y);
			nextTick = atoi(sequence + pos);
		}
		_vm->waitMillis(150);
	}
}

// First interrogation: the murder of Homer Gamache
void GameDarkHalf::r0_interrogationHomer() {
	static const int16 kChoices1[3] = { 1, 2, 3 };
	static const int16 kChoices2[3] = { 7, 8, 9 };
	static const int16 kChoices3[3] = { 12, 13, 14 };
	static const int16 kChoices4[3] = { 18, 19, 20 };
	const char *const *seq = kInterrogationSequences;
	int arrestReason = 0;
	bool done = false;

	// Homer's blood on the shirt
	if (_gameFlags1 & 0x8000) {
		displayDialog(79, false, 0, false, nullptr, 0);
		r0_animateInterrogation(20, seq[0]);
		_vm->waitMillis(4000);
		endDialog();
		gameOverArrested(14);
		return;
	}

	displayDialog(0, false, 0, false, nullptr, 0);
	r0_animateInterrogation(20, seq[0]);
	_vm->waitMillis(2000);
	displayDialog(1, false, 1, false, kChoices1, 0);

	while (!done && !_vm->shouldQuit()) {
		int choice = selectDialogChoice(kChoices1);
		displayDialog(choice, false, 0, true, nullptr, 1);
		r0_animateInterrogation(12, seq[1]);
		if (choice == 1 || choice == 2) {
			displayDialog(choice + 3, true, 0, false, nullptr, 0);
			r0_animateInterrogation(20, seq[0]);
			_vm->waitMillis(2000);
			displayDialog(1, false, 1, false, kChoices1, 0);
		} else if (choice == 3) {
			done = true;
			displayDialog(6, true, 0, false, nullptr, 0);
			r0_animateInterrogation(20, seq[0]);
			_vm->waitMillis(2000);
			displayDialog(7, false, 1, false, kChoices2, 0);
			choice = selectDialogChoice(kChoices2);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(20, seq[3]);
			if (choice == 7) {
				displayDialog(10, true, 0, false, nullptr, 0);
				arrestReason = 10;
				r0_animateInterrogation(20, seq[0]);
				continue;
			}

			// The fingerprints
			displayDialog(11, true, 0, false, nullptr, 0);
			r0_animateInterrogation(20, seq[0]);
			_vm->waitMillis(2000);
			displayDialog(12, false, 1, false, kChoices3, 0);
			choice = selectDialogChoice(kChoices3);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(5, seq[1]);
			if (choice != 13) {
				displayDialog(choice == 12 ? 15 : 16, true, 0, false, nullptr, 0);
				arrestReason = 3;
				r0_animateInterrogation(20, seq[0]);
				_vm->waitMillis(2000);
				continue;
			}

			// "I've been framed!"
			displayDialog(17, true, 0, false, nullptr, 0);
			r0_animateInterrogation(8, seq[2]);
			_vm->waitMillis(2000);
			displayDialog(18, false, 1, false, kChoices4, 0);
			choice = selectDialogChoice(kChoices4);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(4, seq[1]);
			_vm->waitMillis(1000);
			if (choice == 19) {
				displayDialog(21, true, 0, false, nullptr, 0);
				arrestReason = 5;
				r0_animateInterrogation(20, seq[0]);
				_vm->waitMillis(2000);
			} else if (choice == 20) {
				displayDialog(16, true, 0, false, nullptr, 0);
				arrestReason = 4;
				r0_animateInterrogation(20, seq[0]);
				_vm->waitMillis(2000);
			} else if (choice == 18 && _inventoryItems[kItemBloodyWhiskeyBottle].locationId == -1) {
				displayDialog(22, true, 0, false, nullptr, 0);
				arrestReason = 6;
				r0_animateInterrogation(20, seq[0]);
				_vm->waitMillis(3000);
			} else {
				// Fred Clawson
				displayDialog(23, true, 0, false, nullptr, 0);
				r0_animateInterrogation(5, seq[0]);
				_vm->waitMillis(1000);
				displayDialog(24, false, 0, false, nullptr, 1);
				r0_animateInterrogation(20, seq[3]);
				_vm->waitMillis(3000);
				displayDialog(25, false, 0, false, nullptr, 0);
				r0_animateInterrogation(20, seq[0]);
				_vm->waitMillis(3000);
			}
		}
	}

	if (arrestReason) {
		endDialog();
		gameOverArrested(arrestReason);
		return;
	}

	guess_townMapLocations[0] = 1;
	guess_townMapLocations[1] = 1;
	_gameFlags0 &= ~8;
}

// Second interrogation: the murder of Fred Clawson
void GameDarkHalf::r0_interrogationFred() {
	static const int16 kChoices1[3] = { 27, 28, 29 };
	static const int16 kChoices2[3] = { 32, 33, 34 };
	static const int16 kChoices3[3] = { 38, 39, 40 };
	static const int16 kChoices4[3] = { 44, 45, 46 };
	const char *const *seq = kInterrogationSequences;

	if (_inventoryItems[kItemPistol].locationId == -1) {
		displayDialog(78, false, 0, false, nullptr, 0);
		r0_animateInterrogation(20, seq[0]);
		_vm->waitMillis(4000);
		endDialog();
		gameOverArrested(9);
		return;
	}

	displayDialog(26, false, 0, false, nullptr, 0);
	r0_animateInterrogation(20, seq[0]);
	displayDialog(27, false, 1, false, kChoices1, 0);
	int choice = selectDialogChoice(kChoices1);
	displayDialog(choice, false, 0, true, nullptr, 1);
	r0_animateInterrogation(12, seq[1]);
	if (choice == 27)
		displayDialog(30, true, 0, false, nullptr, 0);
	else if (choice == 28 || choice == 29)
		displayDialog(31, true, 0, false, nullptr, 0);
	r0_animateInterrogation(20, seq[0]);
	_vm->waitMillis(2000);

	bool arrested = true;
	displayDialog(32, false, 1, false, kChoices2, 0);
	choice = selectDialogChoice(kChoices2);
	displayDialog(choice, false, 0, true, nullptr, 1);
	r0_animateInterrogation(12, seq[1]);
	if (choice != 32) {
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r0_animateInterrogation(20, seq[0]);
	} else {
		displayDialog(35, true, 0, false, nullptr, 0);
		r0_animateInterrogation(20, seq[2]);
		_vm->waitMillis(2000);
		displayDialog(38, false, 1, false, kChoices3, 0);
		choice = selectDialogChoice(kChoices3);
		displayDialog(choice, false, 0, true, nullptr, 1);
		r0_animateInterrogation(12, seq[3]);
		if (choice != 40) {
			displayDialog(choice + 3, true, 0, false, nullptr, 0);
			r0_animateInterrogation(20, seq[0]);
		} else {
			// The sparrows are flying again
			displayDialog(43, true, 0, false, nullptr, 0);
			r0_animateInterrogation(20, seq[0]);
			_vm->waitMillis(4000);
			displayDialog(44, false, 1, false, kChoices4, 0);
			choice = selectDialogChoice(kChoices4);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(20, seq[3]);
			// Possible original bug: Thad can give the paper with the message without having it in the inventory
			if (choice != 44) {
				displayDialog(choice + 3, true, 0, false, nullptr, 0);
				r0_animateInterrogation(20, seq[0]);
			} else {
				displayDialog(47, true, 0, false, nullptr, 0);
				r0_animateInterrogation(20, seq[0]);
				_vm->waitMillis(2000);
				arrested = false;
			}
		}
	}

	if (arrested) {
		endDialog();
		gameOverArrested(10);
		return;
	}

	guess_townMapLocations[1] = 0;
	guess_townMapLocations[4] = 1;
	_inventoryItems[kItemPaperWithMessage].locationId = -2;
	_gameFlags1 &= ~0x400;
	_gameFlags0 &= ~0x20;
}

// Third interrogation: the murder of Miriam Cowley
void GameDarkHalf::r0_interrogationMiriam() {
	static const int16 kChoices1[3] = { 52, 53, 54 };
	static const int16 kChoices2[3] = { 60, 59, 58 };
	static const int16 kChoices3[3] = { 60, 59, 64 };
	static const int16 kChoices4[3] = { 60, 77, 64 };
	const char *const *seq = kInterrogationSequences;
	int arrestReason = 0;

	if (_inventoryItems[kItemPistol].locationId == -1) {
		displayDialog(78, false, 0, false, nullptr, 0);
		r0_animateInterrogation(20, seq[0]);
		endDialog();
		gameOverArrested(9);
		return;
	}

	displayDialog(50, false, 0, false, nullptr, 0);
	r0_animateInterrogation(20, seq[0]);
	_vm->waitMillis(5000);
	displayDialog(51, true, 0, false, nullptr, 0);
	r0_animateInterrogation(20, seq[0]);
	_vm->waitMillis(4000);
	displayDialog(52, false, 1, false, kChoices1, 0);
	int choice = selectDialogChoice(kChoices1);
	displayDialog(choice, false, 0, true, nullptr, 1);
	r0_animateInterrogation(12, seq[1]);
	displayDialog(choice + 3, true, 0, false, nullptr, 0);
	r0_animateInterrogation(20, seq[0]);
	_vm->waitMillis(2000);

	if (choice == 52) {
		arrestReason = 4;
	} else if (choice == 54) {
		arrestReason = 15;
	} else if (choice == 53) {
		// The evidence: the razor, the film or the photograph
		displayDialog(60, false, 1, false, kChoices2, 0);
		choice = selectDialogChoice(kChoices2);
		displayDialog(choice, false, 0, true, nullptr, 1);
		r0_animateInterrogation(12, seq[3]);
		displayDialog(choice + 3, true, 0, false, nullptr, 0);
		r0_animateInterrogation(26, seq[2]);
		_vm->waitMillis(2000);
		if (choice == 60) {
			arrestReason = 10;
		} else if (choice == 58) {
			// The photograph was shown, the film is still possible
			displayDialog(60, false, 1, false, kChoices3, 0);
			choice = selectDialogChoice(kChoices3);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(12, seq[1]);
			if (choice == 60) {
				displayDialog(63, true, 0, false, nullptr, 0);
				r0_animateInterrogation(26, seq[2]);
				_vm->waitMillis(2000);
				arrestReason = 10;
			} else if (choice == 64) {
				displayDialog(66, true, 0, false, nullptr, 0);
				r0_animateInterrogation(26, seq[2]);
				_vm->waitMillis(2000);
				arrestReason = 4;
			} else {
				displayDialog(62, true, 0, false, nullptr, 0);
				r0_animateInterrogation(26, seq[2]);
				_vm->waitMillis(2000);
				r0_interrogationMiriamEnd();
			}
		} else {
			// The film was shown, the photograph is still possible
			displayDialog(60, false, 1, false, kChoices4, 0);
			choice = selectDialogChoice(kChoices4);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(12, seq[1]);
			if (choice == 60) {
				displayDialog(63, true, 0, false, nullptr, 0);
				r0_animateInterrogation(16, seq[2]);
				_vm->waitMillis(2000);
				arrestReason = 10;
			} else if (choice == 64) {
				displayDialog(66, true, 0, false, nullptr, 0);
				r0_animateInterrogation(16, seq[2]);
				_vm->waitMillis(2000);
				arrestReason = 4;
			} else {
				displayDialog(61, true, 0, false, nullptr, 0);
				r0_animateInterrogation(16, seq[2]);
				_vm->waitMillis(2000);
				r0_interrogationMiriamEnd();
			}
		}
	}

	if (arrestReason) {
		endDialog();
		gameOverArrested(arrestReason);
		return;
	}
	// Not in the original: gameOverArrested doesn't return in the original
	if (_vm->shouldQuit())
		return;

	_gameFlags3 &= ~1;
	_gameFlags0 &= ~0x20;
	_gameFlags3 |= 0x100;
	_gameFlags1 |= 0x1000;
	_gameFlags1 |= 0x4000;
	_gameFlags3 |= 0x400;
	_gameFlags3 |= 0x800;
	moveObjectToRoom(kObjR19PoliceVan, 19);
	guess_townMapLocations[3] = 0;
	guess_townMapLocations[1] = 0;
	guess_townMapLocations[0] = 0;
	_inventoryItems[kItemNoteFromGeorge].locationId = -2;
	_inventoryItems[kItemTissueWithEyeball].locationId = -2;
}

// End of the third interrogation, once the photograph and the film have been shown:
// the note from George, then the eyeball
void GameDarkHalf::r0_interrogationMiriamEnd() {
	static const int16 kChoices1[3] = { 60, 65, 64 };
	static const int16 kChoices2[3] = { 68, 69, 64 };
	static const int16 kChoices3[3] = { 60, 69, 64 };
	static const int16 kChoices4[3] = { 72, 69, 64 };
	static const int16 kChoices5[3] = { 72, 69, 73 };
	const char *const *seq = kInterrogationSequences;
	int arrestReason = 0;

	displayDialog(60, false, 1, false, kChoices1, 0);
	int choice = selectDialogChoice(kChoices1);
	displayDialog(choice, false, 0, true, nullptr, 1);
	r0_animateInterrogation(12, seq[1]);

	if (choice == 60) {
		displayDialog(63, true, 0, false, nullptr, 0);
		r0_animateInterrogation(16, seq[0]);
		_vm->waitMillis(2000);
		arrestReason = 10;
	} else if (choice == 64) {
		displayDialog(66, true, 0, false, nullptr, 0);
		r0_animateInterrogation(26, seq[2]);
		_vm->waitMillis(2000);
		arrestReason = 4;
	} else if (_inventoryItems[kItemNoteFromGeorge].locationId == -1) {
		displayDialog(67, true, 0, false, nullptr, 0);
		r0_animateInterrogation(26, seq[2]);
		_vm->waitMillis(2000);
		displayDialog(68, false, 1, false, kChoices2, 0);
		choice = selectDialogChoice(kChoices2);
		displayDialog(choice, false, 0, true, nullptr, 1);
		r0_animateInterrogation(12, seq[1]);
		displayDialog(choice + 2, true, 0, false, nullptr, 0);
		r0_animateInterrogation(16, seq[2]);
		_vm->waitMillis(2000);
		if (choice != 68) {
			arrestReason = 10;
		} else if (_inventoryItems[kItemTissueWithEyeball].locationId == -1) {
			displayDialog(72, false, 1, false, kChoices5, 0);
			choice = selectDialogChoice(kChoices5);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(12, seq[1]);
			displayDialog(choice + 2, true, 0, false, nullptr, 0);
			r0_animateInterrogation(16, seq[2]);
			_vm->waitMillis(2000);
			if (choice != 73) {
				arrestReason = 10;
			} else {
				displayDialog(76, false, 0, false, nullptr, 0);
				r0_animateInterrogation(20, seq[0]);
				_vm->waitMillis(2000);
			}
		} else {
			displayDialog(72, false, 1, false, kChoices4, 0);
			// Original bug: the selected choice isn't kept, so Thad says the previous line (68) again,
			// and the answer is 70, displayed as a choice line (without its first 3 characters)
			selectDialogChoice(kChoices4);
			displayDialog(choice, false, 0, true, nullptr, 1);
			r0_animateInterrogation(12, seq[1]);
			displayDialog(choice + 2, false, 0, true, nullptr, 0);
			r0_animateInterrogation(16, seq[2]);
			_vm->waitMillis(2000);
			arrestReason = 10;
		}
	} else {
		displayDialog(67, true, 0, false, nullptr, 0);
		r0_animateInterrogation(26, seq[2]);
		_vm->waitMillis(2000);
		displayDialog(60, false, 1, false, kChoices3, 0);
		choice = selectDialogChoice(kChoices3);
		displayDialog(choice, false, 0, true, nullptr, 1);
		r0_animateInterrogation(12, seq[1]);
		displayDialog(choice == 60 ? choice + 3 : choice + 2, true, 0, false, nullptr, 0);
		r0_animateInterrogation(16, seq[2]);
		_vm->waitMillis(2000);
		arrestReason = 10;
	}

	if (arrestReason) {
		endDialog();
		gameOverArrested(arrestReason);
	}
}

} // End of namespace DarkHalf
} // End of namespace WW
