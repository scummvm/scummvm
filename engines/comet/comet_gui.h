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

#ifndef COMET_COMET_GUI_H
#define COMET_COMET_GUI_H

#include "graphics/surface.h"

#include "comet/comet.h"

namespace Comet {

enum GuiPageIdent {
	kGuiInventory,
	kGuiCommandBar,
	kGuiJournal,
	kGuiTownMap,
	kGuiMainMenu,
	kGuiOptionsMenu,
	kGuiPuzzle,
	kGuiSaveMenu,
	kGuiLoadMenu
};

class GuiPage {
public:
	GuiPage(CometEngine *vm) : _vm(vm) {}
	virtual ~GuiPage() {}
	virtual int run() = 0;
	virtual void draw() {
	}
protected:
	CometEngine *_vm;
	void drawIcon(int elementIndex, int x = 0, int y = 0);
	void drawAnimatedIcon(uint frameListIndex, int x, int y, uint animFrameCounter);
	void drawAnimatedInventoryIcon(uint frameListIndex, int x, int y, uint animFrameCounter);
	void drawAnimatedIconSprite(AnimationResource *animation, uint frameListIndex, int x, int y, uint animFrameCounter);
};

class GuiInventory : public GuiPage {
public:
	GuiInventory(CometEngine *vm) : GuiPage(vm) {}
	int run() override;
	// True if Down / Up can move the selection to another visible slot; otherwise the list scrolls, or nothing happens.
	static bool canMoveSelectionOnPage(bool down, int selected, int first, int itemCount);
	static bool getPointerFollowingSelection(bool down, int selected, int first, int itemCount, int x, int y, int &newX, int &newY);
protected:
	byte _selectionColor;
	void drawInventory(Common::Array<uint16> &items, uint firstItem, uint currentItem, uint animFrameCounter);
};

class GuiJournal : public GuiPage {
public:
	GuiJournal(CometEngine *vm) : GuiPage(vm) {}
	int run() override;
	// 0 if the pointer is not on the page opposite to the turn
	static int getPageTurnPointerShift(bool nextPage, int mouseX, int mouseY);
protected:
	void warpMouseByArrow(bool nextPage);
	int handleReadBook();
	int handleEarlyDemoBook();
	void drawBookPage(int pageTextIndex, int pageTextMaxIndex, byte fontColor);
	void bookTurnPage(bool turnDirection);
	void bookTurnPageTextEffect(bool turnDirection, int pageTextIndex, int pageTextMaxIndex);
};

class GuiCommandBar : public GuiPage {
public:
	GuiCommandBar(CometEngine *vm) : GuiPage(vm), _commandBarSelectedItem(0) {}
	int run() override;
	void draw() override;
	enum {
		kCBANone		= -1,
		kCBAExit		= -2,
		kCBAVerbTalk	= 0,
		kCBAVerbGet		= 1,
		kCBAUseItem		= 2,
		kCBAVerbLook	= 3,
		kCBAInventory	= 4,
		kCBAMapOrJournal = 5,	// the map on the CD, the journal on the floppy
		kCBAMenu		= 6
	};
	static int moveSelection(int selectedItem, int direction);
	static bool getPointerFollowingSelection(int selected, int direction, int x, int y, int &newX, int &newY);
	static int keyAction(bool floppy, Common::KeyCode keyCode, int &selectedItem);
protected:
	int _commandBarSelectedItem;
	uint _animFrameCounter;
	void drawCommandBar(int selectedItem);
	int handleCommandBar();
};

class GuiTownMap : public GuiPage {
public:
	GuiTownMap(CometEngine *vm) : GuiPage(vm) {}
	int run() override;
	// Where the cursor starts: the pointer position of the place the player is in (location = scene % 30). There are only 23 pointer
	// positions, so 23 to 29 take theirs from the place rectangles
	static void startCursor(int location, int &x, int &y);
	// Floppy: moves the cursor 8 pixels for each direction held this frame.
	// The limit is checked before moving and not clamped afterwards, so the cursor can end up just past it.
	static void moveCursorFloppy(int &x, int &y, int bits);
	// -1 for none
	static int findUnlockedPlace(int x, int y, uint16 unlockMask);
	// var5 and var6 are the script variables for the special scene
	static void readStatuses(const int16 *scriptVars, uint16 &unlockMask, uint16 &chapterChange, uint16 &sceneShift, uint16 &var5, uint16 &var6);
	static void destination(int place, int location, uint16 chapterChange, uint16 sceneShift, uint16 var5, uint16 var6, int16 &moduleNumber, int16 &sceneNumber);
};

// The CD's "RETURN TO DOS ?" question
class GuiQuitQuestion : public GuiPage {
public:
	GuiQuitQuestion(CometEngine *vm) : GuiPage(vm) {}
	int run() override;
	bool ask();
	enum Answer { kStay, kYes, kNo };
	static bool isYesKey(Common::Language language, Common::KeyCode keyCode);
	static int buttonAt(int x, int y);
	static Answer answer(Common::Language language, int &selected, Common::KeyCode keyCode, bool leftButton, bool rightButton, int directionBits, bool &toggled);
};

class GuiMainMenu : public GuiPage {
public:
	GuiMainMenu(CometEngine *vm) : GuiPage(vm), _mainMenuSelectedItem(0) {}
	int run() override;
	void draw() override;
	static bool isQuitYesKey(Common::Language language, Common::KeyCode keyCode);
	static bool getPointerFollowingSelection(int selected, bool down, int x, int y, int &newX, int &newY);
	bool askQuit();
protected:
	int _mainMenuSelectedItem;
	void drawMainMenu(int selectedItem);
};

class GuiOptionsMenu : public GuiPage {
public:
	GuiOptionsMenu(CometEngine *vm) : GuiPage(vm), _driveLetter(2), _shownDrive(2), _optionsMenuSelectedItem(0) {}
	int run() override;
	enum { kLangFrench, kLangEnglish, kLangSpanish, kLangGerman, kLangItalian, kLangCount };
	enum { kRowMusic, kRowSample, kRowTextSpeed, kRowGameSpeed, kRowDrive, kRowLanguage };
	enum { kCdRowMusic, kCdRowSample, kCdRowVoice, kCdRowSpeed, kCdRowLanguage, kCdRowOk, kCdOkButton };
	enum { kOptionsContinue, kOptionsAccept, kOptionsCancel };

	// The floppy's options screen, values as shown
	struct FloppyOptions {
		int row, music, sample, textPosition, speed, drive, language;
	};
	// The CD's options screen, volumes and speed as shown (0..15)
	struct CdOptions {
		int row, music, sample, speed, voice, language;
	};

	static void applyFloppyKeys(FloppyOptions &options, int bits, const bool languageAvailable[kLangCount]);
	static int textSpeedOfPosition(int position);
	static int languageIndexOf(Common::Language language);
	enum { kLanguageClick, kLanguageRight, kLanguageLeft };
	// Skips unavailable languages
	static int nextLanguage(int index, int action, const bool available[kLangCount]);
	// A language is available when its text file is in the game folder
	static void languagesAvailable(const CometEngine *vm, bool available[kLangCount]);
	static Common::Language languageOfIndex(int index);
	static int nextVoiceMode(int mode);
	// One input (a key, a click at the pointer) of that screen. pointerMoved: the arrow key moves the pointer to (pointerX, pointerY).
	// keepHeld: a held key or button goes on acting every frame (sliders)
	static int applyCdInput(CdOptions &options, Common::KeyCode key, bool leftButton, bool rightButton, int mouseX, int mouseY,
	const bool languageAvailable[kLangCount], int &pointerX, int &pointerY, bool &pointerMoved, bool &keepHeld);
protected:
	int runFloppy();
	int _driveLetter;
	int _shownDrive;
	int _optionsMenuSelectedItem;
	void drawOptionsMenu(int selectedItem, int musicVolumeDiv, int digiVolumeDiv, int textSpeed,
		int gameSpeed, int language, uint animFrameCounter, const GuiRectangle *guiRectangles);
};

/**
 * Slider puzzle on the island near the end
 */
class GuiPuzzle : public GuiPage {
public:
	GuiPuzzle(CometEngine *vm) : GuiPage(vm), _puzzleSprite(nullptr), _fingerBackground(nullptr) {}
	int run() override;
	// The board rules, without any drawing; tiles are indexed [column][row], columns and rows 1..4 are the visible ones
	static void slideColumnTiles(uint16 tiles[6][6], int column, int direction);
	static void slideRowTiles(uint16 tiles[6][6], int row, int direction);
	static bool isSolvedBoard(const uint16 tiles[6][6]);
	static void slideClip(bool rowSlide, bool tilesMoving, int &first, int &last);
	// Floppy: every direction bit held in the frame moves the selection
	static void applyDirectionBits(int &row, int &column, int bits);
	enum { kEnterNothing, kEnterSlideRow, kEnterSlideColumn };
	// `index` is the row or column to slide
	static void enterAction(int row, int column, int &kind, int &index, int &direction);
	static int cdPuzzleSelectAtPointer(int mouseX, int mouseY, int &pointerX, int &pointerY, int &row, int &column);
	static bool cdPuzzleApplyInput(const uint16 tiles[6][6], int hit, bool left, bool right, Common::KeyCode lastKey, int bits,
		int &row, int &column, int &status, int &kind, int &index, int &direction, bool &waitRelease, bool &pointerMoved, int &pointerX, int &pointerY);
	// One frame of the floppy puzzle loop (after the board was drawn): the solved test, the held direction bits, then the last key
	static void floppyFrameStep(const uint16 tiles[6][6], int &row, int &column, int bits, Common::KeyCode lastKey, int &status, int &kind, int &index, int &direction);
protected:
	uint16 _puzzleTiles[6][6];
	AnimationResource *_puzzleSprite;
	int _puzzleTableRow, _puzzleTableColumn;
	Graphics::Surface *_fingerBackground;
	int16 _prevFingerX, _prevFingerY;
	int runPuzzle();
	void loadFingerCursor();
	void drawFinger();
	void drawField();
	void drawTile(int columnIndex, int rowIndex, int xOffs, int yOffs);
	void moveTileColumn(int columnIndex, int direction);
	void moveTileRow(int rowIndex, int direction);
	void playTileSound();
};

class GuiProtection {
public:
	GuiProtection(CometEngine *vm) : _vm(vm) {}
	bool run();

	enum { kLetters = 11, kNumbers = 16, kCellWords = 22, kRounds = 2, kMaxWrong = 3 };
	typedef uint32 (*RandomFn)(void *context);
	// One grid: the asked reference (letter 0..10, number 0..15),
	// the cell that shows its picture, and for every cell the sheet reference it shows
	struct Grid {
		int letter, number, answerColumn, answerRow;
		int cellLetter[3][3], cellNumber[3][3];
	};
	// `n` is 0 for n < 2, else the generator's value modulo n; the answer cell draws its random numbers like any other cell
	static void makeGrid(RandomFn next, void *context, Grid &grid);
	static void applyDirectionBits(int &row, int &column, int bits);
	static void answered(bool right, int &round, int &wrong);
	static bool playing(int round, int wrong) { return round < kRounds && wrong != kMaxWrong; }
protected:
	CometEngine *_vm;
};

struct SavegameItem {
	Common::String description;
};

class GuiSaveLoadMenu : public GuiPage {
public:
	GuiSaveLoadMenu(CometEngine *vm) : GuiPage(vm), _asSaveMenu(false), _titleMode(false) {}
	int run() override;
	void setAsSaveMenu(bool value) { _asSaveMenu = value; }
	void setTitleMode(bool value) { _titleMode = value; }
protected:
	SavegameItem _savegames[10];
	bool _asSaveMenu;
	bool _titleMode;
	void drawSaveLoadMenu(int selectedItem);
	void showMessage(const byte *text, bool waitForKey = false);
	void loadSavegamesList();
	int handleEditSavegameDescription(int savegameIndex, Common::KeyCode firstKey);
	void drawSavegameDescription(Common::String &description, int savegameIndex);
};

class Gui {
public:
	Gui(CometEngine *vm);
	~Gui();
	int run(GuiPageIdent page);
	int runTitleLoadMenu();
	const byte *getGameScreen() const { return _currPage ? _gameScreen : nullptr; }
protected:
	CometEngine *_vm;
	GuiPage *_currPage;
	Common::Array<GuiPage*> _stack;
	byte *_gameScreen;
	GuiInventory *_guiInventory;
	GuiCommandBar *_guiCommandBar;
	GuiJournal *_guiJournal;
	GuiTownMap *_guiTownMap;
	GuiMainMenu *_guiMainMenu;
	GuiOptionsMenu *_guiOptionsMenu;
	GuiPuzzle *_guiPuzzle;
	GuiSaveLoadMenu *_guiSaveLoadMenu;
};

} // End of namespace Comet

#endif
