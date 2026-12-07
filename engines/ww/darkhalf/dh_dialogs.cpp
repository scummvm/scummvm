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
#include "graphics/cursorman.h"

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// Dialog texts: records of 242 bytes, the text ends with a '+'
static const int kDialogRecordSize = 242;
static const int kDialogLineHeight = 9;	// CHECKME: line spacing set by txWrapText in the font structure
static const byte kDialogTextColors[2] = { 4, 11 };
static const byte kDialogDefaultTextColor = 15;

// Selects the text file of the dialog, and the colors used in the bottom part of the screen
void GameDarkHalf::guess_beginDialog(const char *filename) {
	guess_isInDialog = true;
	_dialogFilename = filename;
}

void GameDarkHalf::guess_endDialog() {
	guess_isInDialog = false;
}

// Displays a text of the dialog file in the bottom part of the screen.
// With append, the text is displayed 16 pixels under the previous one, without clearing the area.
// skipPrefix skips the first 3 characters of the record.
// TODO: the choices of the dialogs (choiceCount and choiceTextIds), not used yet
void GameDarkHalf::guess_displayDialog(int textId, bool append, int choiceCount, bool skipPrefix, const int16 *choiceTextIds, int colorIndex) {
	_dialogTextX = 0;
	if (!append) {
		_dialogTextY = 135;
		if (choiceCount == 0 || colorIndex == 0)
			_vm->_screen->fillRect(0, 133, 320, 200, 0);
	} else {
		_dialogTextY += 16;
	}

	if (choiceCount != 0)
		warning("guess_displayDialog: choices not implemented yet");

	Common::File fd;
	if (!fd.open(Common::Path(_dialogFilename)))
		error("guess_displayDialog() Could not open %s", _dialogFilename.c_str());

	fd.seek(textId * kDialogRecordSize + (skipPrefix ? 3 : 0));
	guess_drawDialogText(fd, choiceCount ? choiceCount : colorIndex);
	fd.close();
}

// Reads the text at the current position of the file and draws it at (_dialogTextX, _dialogTextY), wrapped in the screen width
void GameDarkHalf::guess_drawDialogText(Common::File &fd, int colorIndex) {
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
	guess_beginDialog("misc2.txt");
	guess_displayDialog(textId, false, 0, false, nullptr, 1);
	_vm->waitMillis(seconds * 1000);
	guess_endDialog();
	displayKeybdn();
	CursorMan.showMouse(true);
}

// TODO
void GameDarkHalf::guess_gameOver_Arrested(int reason) {
	warning("guess_gameOver_Arrested(%d): not implemented yet", reason);
}

} // End of namespace DarkHalf
} // End of namespace WW
