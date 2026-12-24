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

#ifndef NANCY_CHEATSHEET_H
#define NANCY_CHEATSHEET_H

#include "common/array.h"
#include "common/str.h"

#include "engines/nancy/puzzledata.h"

namespace Nancy {

// The developer cheat sheet of The Vampire Diaries and Nancy1 to Nancy18, which
// the originals show as a Windows property sheet. Ctrl+Shift+Tab, or
// Ctrl+Shift+Backspace in The Vampire Diaries, turns the cheat keys on, and C
// then opens it; Nancy17-18 open it from their cheat panel. It is an ImGui
// window, and only there in builds with ImGui. The pages edit copies of the
// game state, which OK writes back. The game stands still while the sheet is
// open.
class CheatSheet {
public:
	enum Page {
		kPageGeneral	= 0,
		kPageInventory	= 1,
		kPageLogic		= 2,
		kPageEvents		= 3,
		kPageValues		= 4,
		kPageSlider		= 5
	};

	// What the cheat save is called, which Nancy17-25 save and load as well
	static const char *getCheatSaveName() { return "_HICheatSave"; }

	// Opens on the given page, or the first one when the game has no such page
	explicit CheatSheet(Page startPage);

	// The ImGui callbacks of the engine stay set while the game runs: one loads
	// the font of the window, and a frame without the sheet lets the mouse through
	// to the game. Were ImGui left without frames, it would keep the mouse.
	static void initImGui();
	static void drawClosed();

	// Draws the window, from the ImGui callback. What the buttons ask for is
	// done by update().
	void draw();

	// Does what the buttons asked for, between two frames of the game
	void update();

	bool isClosed() const { return _isClosed; }

	// Whether the player asked for the saved cheat game, which gets loaded
	// once the sheet is closed
	bool isCheatLoadRequested() const { return _isCheatLoadRequested; }

private:
	enum Request {
		kRequestNone,
		kRequestOK,
		kRequestCancel,
		kRequestApply,
		kRequestReload,
		kRequestLoadCheat,
		kRequestSaveCheat
	};

	// The lists of flags the Events page can show. Nancy12 and later list the
	// flags of the game apart from the engine's own.
	enum FlagGroup {
		kGroupEvents	= 0,
		kGroupGeneric	= 1,
		kGroupEmpty		= 2,
		kGroupComment	= 3
	};

	enum FlagFilter {
		kShowAll	= 0,
		kShowSet	= 1,
		kShowClear	= 2
	};

	struct FlagLine {
		int16 label = -1;
		FlagGroup group = kGroupEvents;
		Common::String name;
		bool isSet = false;
	};

	struct ValueLine {
		// Nancy16 and later keep every value in one table
		enum Kind { kSingle, kCombo, kTable, kResource };

		Kind kind = kSingle;
		uint index = 0;
		Common::String name;
		char text[16] = {};
	};

	// Hours, minutes and seconds, as the pages show a time
	struct Clock {
		int hours = 0;
		int minutes = 0;
		int seconds = 0;

		void set(uint32 milliseconds);
		uint32 get() const;
	};

	void listFlags();
	void listValues();

	// Fill the pages from the game, or write them into it. apply() returns false,
	// and changes nothing, when the scene to go to doesn't exist.
	void fill();
	bool apply();

	void fillTimer();
	void storeTimer();

	void drawGeneral();
	void drawInventory();
	void drawLogic();
	void drawEvents();
	void drawValues();
	void drawSlider();
	void drawButtons();
	void drawClock(const char *id, Clock &clock);

	bool hasPage(Page page) const;
	bool hasSceneData() const;
	bool hasHints() const;
	bool hasDifficulty() const;
	bool hasTimerTable() const;
	bool hasTriggers() const;
	uint getNumTimers() const;
	bool keepsDayApart() const;

	Page _startPage;
	bool _isFirstDraw = true;
	Request _request = kRequestNone;
	Common::String _message;
	bool _isClosed = false;
	bool _isCheatLoadRequested = false;

	// General
	bool _restartScene = true;	// the originals start with it on
	int _sceneID = 0;
	int _frameID = 0;
	int _verticalOffset = 0;
	int _paletteID = 0;	// The Vampire Diaries only
	int _shownSceneID = 0;

	int _hints[3] = { 0, 0, 0 };

	int _days = 0;
	int _hours = 0;
	int _minutes = 0;
	int _difficulty = 0;
	int _playerCharacter = 0;

	// The games up to Nancy10 have one timer
	bool _isTimerOn = false;
	Clock _timerTime;

	// Nancy11 and later have a table of timers. Nancy11 keeps one time to go off
	// at in each, and later games a list of triggers.
	Common::Array<TimerData::Timer> _timers;
	int _shownTimer = 0;
	int _shownTrigger = 0;
	int _timerState = 0;
	bool _isTriggered = false;
	int _triggerType = TimerData::Trigger::kOneShot;
	Clock _triggerTime;

	// Inventory
	Common::Array<bool> _items;
	Common::Array<Common::String> _itemNames;
	int _heldItem = -1;

	// Logic
	static const uint kNumLogicConditions = 30;
	bool _logicConditions[kNumLogicConditions] = {};

	// Events
	Common::Array<FlagLine> _flags;
	char _flagSearch[64] = {};
	int _flagFilter = kShowAll;
	int _flagGroup = kGroupEvents;

	// Values
	Common::Array<ValueLine> _values;

	// Nancy1-15: the slider puzzle, whose tiles the originals keep in 6 by 6
	static const uint kSliderSize = 6;
	bool _hasTriedSlider = false;
	int _sliderTiles[kSliderSize][kSliderSize] = {};
};

} // End of namespace Nancy

#endif // NANCY_CHEATSHEET_H
