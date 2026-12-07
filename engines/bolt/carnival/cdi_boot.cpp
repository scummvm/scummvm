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

#include "common/translation.h"

#include "bolt/carnival/carnival.h"

namespace Bolt {

bool BoltEngine::initBOLT() {
	initGraphicsCDi();
	showBumper();
	createSoundMap();
	initInterrupts();
	initColor();
	initInput();
	_xp->randomize();

	return true;
}

namespace Carnival {

void CarnivalEngine::screenSaverInt() {
	bool counting = false;

	if (_doTitleOpen || _playingDemo || _helpPlaying || _playingSodAudio || _screenSaverOn || _winningALetter) {
		if (_handlingDiscReadError)
			counting = true;
	} else {
		counting = true;
	}

	if (counting) {
		_idleCounter++;

		if (_idleCounter >= _idleLimit) {
			_screenSaverOn = 1;
			setICF(10, 10);
			cursorColor(0, CDI_CURSOR_BLINK);
		}
	}
}

void CarnivalEngine::discReadError() {
	_handlingDiscReadError = 1;
	_haveDiscError = 1;

	if (!shouldQuit()) {
		GUIErrorMessage(_("A file of the game could not be read. Check that the game files are complete and not damaged."));
		quitGame();
	}

	_handlingDiscReadError = 0;
}

void CarnivalEngine::screenSaverIntCb() {
	((CarnivalEngine *)g_engine)->screenSaverInt();
}

void CarnivalEngine::discReadErrorCb() {
	((CarnivalEngine *)g_engine)->discReadError();
}

} // End of namespace Carnival

} // End of namespace Bolt
