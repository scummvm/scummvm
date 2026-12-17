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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "gob/draw.h"
#include "gob/global.h"
#include "gob/gob.h"
#include "gob/pregob/txtfile.h"
#include "gob/surface.h"
#include "gob/util.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/onceupon.h"

namespace Gob {

namespace OnceUpon {

const OnceUpon::MenuButton OnceUpon::kMainMenuDifficultyButton[] = {
	{false,  32, 21,  74, 54, 0, 0, 0, 0, 0, 0, (int)Progress::kDifficultyBeginner},
	{false, 136, 21, 178, 54, 0, 0, 0, 0, 0, 0, (int)Progress::kDifficultyIntermediate},
	{false, 244, 21, 286, 54, 0, 0, 0, 0, 0, 0, (int)Progress::kDifficultyAdvanced},
};

const OnceUpon::MenuButton OnceUpon::kSectionButtons[] = {
	{false,  33, 127,  86, 174,   0, 0,   0,  0,   0,   0,  0},
	{ true, 100, 126, 152, 174,   4, 1,  56, 49, 100, 126,  2},
	{ true, 168, 126, 224, 174,  64, 1, 120, 49, 168, 126,  6},
	{ true, 236, 126, 292, 174, 128, 1, 184, 49, 236, 126, 10}
};

const OnceUpon::MenuButton OnceUpon::kIngameButtons[] = {
	{true, 109, 84, 138, 115,   0,   0,  31,  33, 108,  83, 0},
	{true, 145, 84, 174, 115,  36,   0,  67,  33, 144,  83, 1},
	{true, 181, 84, 210, 115,  72,   0, 103,  33, 180,  83, 2}
};

OnceUpon::ScreenBackup::ScreenBackup() : screen(new Surface(320, 200, 1)), cursorVisible(false) {
}

OnceUpon::ScreenBackup::~ScreenBackup() {
}

void OnceUpon::drawLineByLine(const Surface &src, int16 left, int16 top, int16 right, int16 bottom,
		int16 x, int16 y) const {
	if (_vm->shouldQuit() || _pendingRestore)
		return;

	const int16 width  = right  - left + 1;
	const int16 height = bottom - top  + 1;

	if (width <= 0 || height <= 0)
		return;

	// Draw the even lines downwards
	for (int16 i = 0; i < height; i += 2) {
		if (_vm->shouldQuit() || _pendingRestore)
			return;

		_vm->_draw->_backSurface->blit(src, left, top + i, right, top + i, x, y + i);

		// Draw normalizes reversed bounds, so the bottom must follow this row.
		_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, x, y + i, x + width - 1, y + i);
		_vm->_draw->blitInvalidated();

		_vm->_video->waitRetrace();
		_vm->_util->processInput();
	}

	// Draw the odd lines upwards
	for (int16 i = (height & 1) ? (height - 2) : (height - 1); i >= 0; i -= 2) {
		if (_vm->shouldQuit() || _pendingRestore)
			return;

		_vm->_draw->_backSurface->blit(src, left, top + i, right, top + i, x, y + i);

		_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, x, y + i, x + width - 1, y + i);
		_vm->_draw->blitInvalidated();

		_vm->_video->waitRetrace();
		_vm->_util->processInput();
	}
}

void OnceUpon::backupScreen(ScreenBackup &backup) {
	backup.screen->blit(*_vm->_draw->_backSurface);
	backup.palette = _palette.snapshot();

	backup.cursorVisible = isCursorVisible();

	addCursor();
}

void OnceUpon::restoreScreen(ScreenBackup &backup, bool keepBlack) {
	// A pending replacement owns the next raster and palette publication.
	// Cursor-stack cleanup is still required before adopting that replacement.
	if (!_vm->shouldQuit() && !_pendingRestore) {
		_vm->_draw->_backSurface->blit(*backup.screen);
		_vm->_draw->forceBlit();
		if (keepBlack)
			_palette.selectTarget(backup.palette.target, 256);
		else
			_palette.adopt(backup.palette);
	}
	if (!backup.cursorVisible)
		hideCursor();
	removeCursor();
}

void OnceUpon::finishMenu(ScreenBackup &backup, bool fade) {
#ifdef USE_TTS
	cancelNarration();
#endif
	if (!_pendingRestore) {
		if (fade)
			fadeOut();
		else
			clearIngameMenu(backup);
	}
	restoreScreen(backup, fade);
	endMenuInput();
}

void OnceUpon::doStartMenu() {
	clearScreen();

	while (!_vm->shouldQuit() && !_quit && !_pendingRestore) {
		MenuAction action = handleStartMenu();
		if (_pendingRestore)
			break;
		if (action == kMenuActionPlay)
			break;
		if (action == kMenuActionQuit) {
			_quit = true;
			break;
		}

		if (action == kMenuActionAnimals)
			handleAnimalNames();
	}
}

OnceUpon::MenuAction OnceUpon::handleStartMenu() {
	const MenuButton &animalsButton = animalNamesButton();
	beginMenuInput();
	if (_pendingRestore)
		return kMenuActionNone;
	ScreenBackup screenBackup;
	backupScreen(screenBackup);
	setGameCursor();

	fadeOut();
	setGamePalette(17);
	drawStartMenu(animalsButton);
	showCursor();
	fadeIn();
#ifdef USE_TTS
	publishMenuNarration();
#endif

	MenuAction action = kMenuActionNone;
	while (!_vm->shouldQuit() && !_pendingRestore && (action == kMenuActionNone)) {
		endFrame();
		if (_pendingRestore)
			break;

		int16 mouseX, mouseY;
		MouseButtons mouseButtons;

		int16 key = checkMenuInput(mouseX, mouseY, mouseButtons);
		if (key == kKeyEscape) {
#ifdef USE_TTS
			cancelNarration();
#endif
			action = kMenuActionQuit;
			break;
		}

		if (mouseButtons != kMouseButtonsLeft)
			continue;

#ifdef USE_TTS
		cancelNarration();
#endif
		playSound(kSoundClick);

		int diff = checkButton(kMainMenuDifficultyButton, ARRAYSIZE(kMainMenuDifficultyButton), mouseX, mouseY);
		if (diff >= 0) {
			_progress.difficulty = (Progress::Difficulty)diff;
			action      = kMenuActionPlay;

			drawStartMenu(animalsButton);
#ifdef USE_TTS
			publishMenuNarration();
#endif
			waitInputDelay(1000);
#ifdef USE_TTS
			waitMenuNarration();
#endif
		}

		if (checkButton(&animalsButton, 1, mouseX, mouseY) != -1)
			action = kMenuActionAnimals;
	}

	finishMenu(screenBackup, true);

	return action;
}

OnceUpon::MenuAction OnceUpon::handleMainMenu() {
	beginMenuInput();
	if (_pendingRestore)
		return kMenuActionNone;
	_progress.score = 0;
	ScreenBackup screenBackup;
	backupScreen(screenBackup);
	setGameCursor();

	fadeOut();
	setGamePalette(17);
	drawMainMenu();
	showCursor();
	fadeIn();
#ifdef USE_TTS
	publishMenuNarration();
#endif

	MenuAction action = kMenuActionNone;
	while (!_vm->shouldQuit() && !_pendingRestore && (action == kMenuActionNone)) {
		endFrame();
		if (_pendingRestore)
			break;

		int16 mouseX, mouseY;
		MouseButtons mouseButtons;

		int16 key = checkMenuInput(mouseX, mouseY, mouseButtons);
		if (key == kKeyEscape) {
#ifdef USE_TTS
			cancelNarration();
#endif
			action = kMenuActionQuit;
			break;
		}

		if (mouseButtons != kMouseButtonsLeft)
			continue;

#ifdef USE_TTS
		cancelNarration();
#endif
		playSound(kSoundClick);

		int diff = checkButton(kMainMenuDifficultyButton, ARRAYSIZE(kMainMenuDifficultyButton), mouseX, mouseY);
		if (diff >= 0 && diff != (int)_progress.difficulty) {
			_progress.difficulty = (Progress::Difficulty)diff;

			drawMainMenu();
#ifdef USE_TTS
			publishMenuNarration();
#endif
		}

		int section = checkButton(kSectionButtons, ARRAYSIZE(kSectionButtons), mouseX, mouseY);
		if (section >= 0 && section <= _progress.maximumSection) {
			_progress.section = section;
			_checkpoint = Checkpoint();
			action   = kMenuActionRestart;
		}
	}

	finishMenu(screenBackup, true);

	return action;
}

static const char *const kSkipLevelLabels[OnceUpon::kLanguageCount] = {
	"Passer le niveau", "\232berspringen", "Skip level", "Saltar nivel", "Salta livello"
};

static Common::Rect skipLevelButtonRect() {
	return Common::Rect(108, 118, 212, 136);
}

OnceUpon::MenuAction OnceUpon::handleIngameMenu() {
	beginMenuInput();
	if (_pendingRestore)
		return kMenuActionNone;
	ScreenBackup screenBackup;
	backupScreen(screenBackup);

	drawIngameMenu();
	if (!_pendingRestore)
		showCursor();

	MenuAction action = kMenuActionNone;
	while (!_vm->shouldQuit() && !_pendingRestore && (action == kMenuActionNone)) {
		endFrame();
		if (_pendingRestore)
			break;

		int16 mouseX, mouseY;
		MouseButtons mouseButtons;

		int16 key = checkMenuInput(mouseX, mouseY, mouseButtons);
		if (key == kKeyEscape || mouseButtons == kMouseButtonsRight)
			action = kMenuActionPlay;

		if (mouseButtons != kMouseButtonsLeft)
			continue;

		int button = checkButton(kIngameButtons, ARRAYSIZE(kIngameButtons), mouseX, mouseY);
		if (button == 0)
			action = kMenuActionQuit;
		else if (button == 1)
			action = kMenuActionMainMenu;
		else if (button == 2)
			action = kMenuActionPlay;
		else if (_sceneKind == kSceneForest && skipLevelButtonRect().contains(mouseX, mouseY))
			action = kMenuActionSkipRoom;
		if (mouseY >= 50 && mouseY <= 81) {
			if (mouseX >= 126 && mouseX <= 157)
				action = kMenuActionSave;
			else if (mouseX >= 162 && mouseX <= 193)
				action = kMenuActionLoad;
		}
	}

	finishMenu(screenBackup, false);
	// A queued load skips the old screen restoration, but the temporary
	// color bank must still leave before the replacement scene is adopted.
	_palette.restoreMenuColors(screenBackup.palette);

	return action;
}

void OnceUpon::drawStartMenu(const MenuButton &animalsButton) {
	_vm->_video->drawPackedSprite("menu2.cmp", *_vm->_draw->_backSurface);

	{
		Surface elements(320, 38, 1);
		_vm->_video->drawPackedSprite("elemenu.cmp", elements);
		_vm->_draw->_backSurface->fillRect(animalsButton.left, animalsButton.top,
		                                   animalsButton.right, animalsButton.bottom, 0);
		drawButton(elements, animalsButton);
	}

	drawMenuDifficulty();

	_vm->_draw->forceBlit();
}

void OnceUpon::drawMainMenu() {
	_vm->_video->drawPackedSprite("menu.cmp", *_vm->_draw->_backSurface);

	drawMenuDifficulty();

	Surface elements(320, 50, 1);
	_vm->_video->drawPackedSprite("elemenu.cmp", elements);

	for (uint i = 0; i < ARRAYSIZE(kSectionButtons); i++) {
		const MenuButton &button = kSectionButtons[i];

		if (!button.needDraw)
			continue;

		if (_progress.maximumSection >= (int)button.id)
			drawButton(elements, button);
	}

	_vm->_draw->forceBlit();
}

static void drawMenuTileBackground(Surface &surface, int16 x, int16 width) {
	const byte black = Palette::kMenuFirstColor;
	const byte blue = black + 1, highlight = black + 2;
	const int16 right = x + width - 1, bottom = surface.getHeight() - 1;
	surface.fillRect(x, 0, right, bottom, black);
	surface.fillRect(x + 1, 1, right - 1, bottom - 1, blue);
	surface.fillRect(x + 1, 1, right - 2, 1, highlight);
	surface.fillRect(x + 1, 1, x + 1, bottom - 2, highlight);
}

static const char *const kSaveLoadLabels[OnceUpon::kLanguageCount][2] = {
	{"Sauvegarder", "Charger"},
	{"Speichern", "Laden"},
	{"Save", "Load"},
	{"Guardar", "Cargar"},
	{"Salva", "Carica"}
};

static void drawSaveLoadTile(Surface &surface, int16 x, bool save, char initial) {
	drawMenuTileBackground(surface, x, 32);
	const byte white = Palette::kMenuFirstColor + 3;
	const byte gold = Palette::kMenuFirstColor + 4, shadow = Palette::kMenuFirstColor + 5;
	// Paint the arrow shadow first, then its stem and four narrowing spans.
	for (int offset = 1; offset >= 0; --offset) {
		const byte color = offset ? shadow : gold;
		surface.fillRect(x + 14 + offset, (save ? 5 : 9) + offset,
			x + 16 + offset, (save ? 12 : 16) + offset, color);
		for (int row = 0; row < 4; ++row) {
			const int y = (save ? 13 + row : 8 - row) + offset;
			surface.fillRect(x + 12 + row + offset, y, x + 18 - row + offset, y, color);
		}
	}
	// Keep the original small lettering below the arrow; localize only its initial.
	static const char letters[] = "SLCG";
	static const byte glyphs[4][7] = {
		{15, 24, 16, 14, 1, 3, 30},  // S
		{16, 16, 16, 16, 16, 16, 31}, // L
		{14, 17, 16, 16, 16, 17, 14}, // C
		{14, 17, 16, 23, 17, 17, 14}  // G
	};
	for (uint letter = 0; letter < ARRAYSIZE(glyphs); ++letter) {
		if (letters[letter] != initial)
			continue;
		for (uint row = 0; row < 7; ++row) {
			for (uint col = 0; col < 5; ++col) {
				if (glyphs[letter][row] & (1 << (4 - col)))
					surface.putPixel(x + 13 + col, 19 + row, white);
			}
		}
	}
}

void OnceUpon::drawIngameMenu() {
	{
		Surface icons(320, 34, 1);
		setGameCursor(icons);
		for (uint i = 0; i < ARRAYSIZE(kIngameButtons); i++) {
			const MenuButton &button = kIngameButtons[i];
			drawLineByLine(icons, button.srcLeft, button.srcTop, button.srcRight, button.srcBottom,
			               button.dstX, button.dstY);
		}
	}

	if (!_pendingRestore && !_vm->shouldQuit()) {
		_vm->_draw->forceBlit();
		_vm->_video->retrace();
	}
	if (_pendingRestore || _vm->shouldQuit())
		return;
	_palette.showMenuColors();
	Surface tiles(68, 32, 1);
	tiles.blit(*_vm->_draw->_backSurface, 126, 50, 193, 81, 0, 0);
	const char *const *labels = kSaveLoadLabels[_vm->_global->_language];
	drawSaveLoadTile(tiles, 0, true, labels[0][0]);
	drawSaveLoadTile(tiles, 36, false, labels[1][0]);
	drawLineByLine(tiles, 0, 0, 67, 31, 126, 50);
	if (_sceneKind == kSceneForest && !_pendingRestore && !_vm->shouldQuit()) {
		const Common::Rect rect = skipLevelButtonRect();
		Surface button(rect.width(), rect.height(), 1);
		drawMenuTileBackground(button, 0, rect.width());
		const Common::String label(kSkipLevelLabels[_vm->_global->_language]);
		const int16 x = (rect.width() - (int)label.size() * _plettre->getCharWidth()) / 2;
		const int16 y = (rect.height() - _plettre->getCharHeight()) / 2 + 2;
		_plettre->drawString(label, x, y, Palette::kMenuFirstColor + 3, 0, true, button);
		drawLineByLine(button, 0, 0, rect.width() - 1, rect.height() - 1, rect.left, rect.top);
	}
}

void OnceUpon::drawMenuDifficulty() {
#ifdef USE_TTS
	_menuWords.clear();
	_menuNarrationPending = false;
#endif
	if (_progress.difficulty == Progress::kDifficultyCount)
		return;

	TXTFile *difficulties = loadTXT(getLocFile("diffic.tx"), TXTFile::kFormatStringPositionColor);

	// Center the difficulty name in the caption panel (x=92..222).
	TXTFile::Line &line = difficulties->getLines()[_progress.difficulty];
	line.text.trim();
	line.x = 157 - (line.text.size() * _plettre->getCharWidth()) / 2;
#ifdef USE_TTS
	_menuNarrationPending = difficulties->draw((uint) _progress.difficulty, *_vm->_draw->_backSurface, &_plettre, 1, -1, &_menuWords);
#else
	difficulties->draw((uint) _progress.difficulty, *_vm->_draw->_backSurface, &_plettre, 1, -1);
#endif

	// The native active area is inset from the difficulty's selection frame.
	MenuButton border = kMainMenuDifficultyButton[_progress.difficulty];
	border.left -= 3;
	border.top -= 3;
	border.right += 3;
	border.bottom += 3;
	drawButtonBorder(border, difficulties->getLines()[_progress.difficulty].color);

	delete difficulties;
}

void OnceUpon::clearIngameMenu(const ScreenBackup &backup) {
	if (_vm->shouldQuit())
		return;
	if (_sceneKind == kSceneForest) {
		const Common::Rect rect = skipLevelButtonRect();
		drawLineByLine(*backup.screen, rect.left, rect.top, rect.right - 1, rect.bottom - 1, rect.left, rect.top);
	}
	drawLineByLine(*backup.screen, 126, 50, 193, 81, 126, 50);
	_palette.restoreMenuColors(backup.palette);

	drawLineByLine(*backup.screen, 80, 76, 240, 123, 80, 76);
}

OnceUpon::MenuAction OnceUpon::doIngameMenu() {
	pauseGameplay();
#ifdef USE_TTS
	cancelNarration();
#endif
	MenuAction action = handleIngameMenu();
	if (_pendingRestore) {
		_clock.resume();
		return kMenuActionNone;
	}

	if (_vm->shouldQuit())
		action = kMenuActionQuit;
	else if (action == kMenuActionMainMenu)
		action = handleMainMenu();

	_clock.resume();
	return action;
}

SectionOutcome OnceUpon::sceneMenu(bool *resumePage) {
	_acceptActivations = false;
	const MenuAction action = doIngameMenu();
	if (resumePage)
		*resumePage = action == kMenuActionPlay;
	if (!_pendingRestore && !_vm->shouldQuit() && (action == kMenuActionSave || action == kMenuActionLoad)) {
		// The local menu has closed at an input boundary. Direct choosers save
		// the committed entry; accepted loads still wait for the scene to unwind.
		const YieldPoint previous = _yield;
		_yield = kInputYield;
		if (action == kMenuActionSave)
			_vm->saveGameDialog();
		else
			_vm->loadGameDialog();
		_yield = previous;
	}
	if (_pendingRestore)
		return kSectionRestore;
	pollFreshInput();
	if (_pendingRestore)
		return kSectionRestore;
	if (_vm->shouldQuit() || action == kMenuActionQuit)
		return kSectionQuit;
	_acceptActivations = true;
	if (action == kMenuActionSkipRoom)
		return kSectionSkipRoom;
	return action == kMenuActionRestart ? kSectionRestart : kSectionContinue;
}

int OnceUpon::checkButton(const MenuButton *buttons, uint count, int16 x, int16 y) const {
	for (uint i = 0; i < count; i++) {
		const MenuButton &button = buttons[i];

		if (x >= button.left && x <= button.right && y >= button.top && y <= button.bottom)
			return (int)button.id;
	}

	return -1;
}

void OnceUpon::drawButton(const Surface &src, const MenuButton &button) {
	_vm->_draw->_backSurface->blit(src, button.srcLeft, button.srcTop, button.srcRight, button.srcBottom,
	                              button.dstX, button.dstY);
}

void OnceUpon::drawButtonBorder(const MenuButton &button, uint8 color) {
	_vm->_draw->_backSurface->drawRect(button.left, button.top, button.right, button.bottom, color);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, button.left, button.top, button.right, button.bottom);
}

} // End of namespace OnceUpon

} // End of namespace Gob
