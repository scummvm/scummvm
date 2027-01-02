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

#ifndef TWINE_MENUOPTIONS_H
#define TWINE_MENUOPTIONS_H

#include "common/rect.h"
#define ONSCREENKEYBOARD_WIDTH 14
#define ONSCREENKEYBOARD_HEIGHT 5

#include "common/scummsys.h"
#include "twine/scene/actor.h"

namespace TwinE {

class MenuOptions {
private:
	TwinEEngine *_engine;

	uint8 _onScreenKeyboardDirty[ONSCREENKEYBOARD_WIDTH * ONSCREENKEYBOARD_HEIGHT] { 0 };

	int _onScreenKeyboardX = 0;
	int _onScreenKeyboardY = 0;
	bool _onScreenKeyboardLeaveViaOkButton = false;

	void setOnScreenKeyboard(int x, int y);

	bool enterText(TextId textIdx, char *textTargetBuf, size_t bufSize);
	void drawSelectableCharacters();
	void drawInputText(int32 centerx, int32 top, int32 type, const char *text);
	void showLba2Credits(bool ending);
	void drawSelectableCharacter(int32 x, int32 y);
	int chooseSave(TextId textIdx);

public:
	static constexpr int kNumMenuSaveSlots = 6;

	MenuOptions(TwinEEngine *engine) : _engine(engine) {}

	void showEndSequence();
	bool showLba2Slideshow();
	void showLba2DemoLogo();
	void showCredits();
	bool flagCredits = false;

	char _saveGameName[32] {'\0'};

	/** Main menu new game options */
	bool newGameMenu();
	void newGame();

	/** Main menu continue game options */
	bool continueGameMenu();
	bool saveGameMenu();
	bool deleteSaveMenu();
};

} // namespace TwinE

#endif
