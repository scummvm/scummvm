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
static const int kDialogLineHeight = 9;	// CHECKME: line spacing set by txWrapText in the font structure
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
			if (_dialogTextX + width + charWidth > 320)
				break;
			if (*lineEndP == ' ')
				lastSpaceP = lineEndP;
			width += charWidth;
			++lineEndP;
		}
		if (*lineEndP && lastSpaceP)
			lineEndP = lastSpaceP;

		Common::String line(textP, lineEndP);
		_vm->_screen->drawText(_font, line.c_str(), _dialogTextX, _dialogTextY, color);
		textP = lineEndP;
		if (*textP) {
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
// The original then frees everything and exits to DOS; ScummVM quits the game.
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
	// FXSETGRAIN(1, 1, 1): no visible effect here
	endDialog();
	_vm->waitMillis(6000);

	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	_vm->quitGame();
}

} // End of namespace DarkHalf
} // End of namespace WW
