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

#ifndef NANCY_UI_NDUI_CHEATDIALOG_H
#define NANCY_UI_NDUI_CHEATDIALOG_H

#include "common/array.h"
#include "common/hash-str.h"

#include "engines/nancy/ui/ndui/manager.h"

namespace Nancy {

struct NancyInput;

namespace UI {
namespace NDUI {

// Nancy17 to Nancy25: the cheat dialog the developers left in. Ctrl+Shift+Tab
// turns the cheat keys on, and then C opens it. Its panels come with the UI,
// and this is what answers them. The dialog has tabs for the scenes of the
// streams and the inventory. Nancy17-18 show the other tabs in the cheat sheet;
// from Nancy19 on the dialog has tabs for the flags, the values of the scripts,
// the time and difficulty, and from Nancy22 on what the managers of the scripts
// say about themselves. The game stands still while it is open, and what gets
// changed only takes effect with OK, or when the cheat save is made.
class CheatDialog : public EngineTarget {
public:
	CheatDialog(Manager &ui);
	~CheatDialog() override;

	bool isOpen() const { return _isOpen; }

	// Takes the keys that turn on the cheat keys, and open and close the dialog
	void handleInput(NancyInput &input);

	void onEngineAction(const Action &action) override;

private:
	struct Line {
		Common::String name;
		int16 id = -1;				// the item of an inventory line
		bool isSet = false;			// for the items and flags
		double value = 0.0;			// for the values of the scripts
	};

	typedef Common::HashMap<Common::String, Common::String, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> SceneMap;

	void open();
	void close();
	void apply();

	// The cheat save, which keeps the game as it was when it was made
	void save();
	void load();

	// Nancy17-18: the tab buttons for the flags, the values and the timers open
	// the cheat sheet on that page, and the dialog closes
	void openCheatSheet(const Common::String &button);

	void fillStreams();
	void fillInventory();
	void fillTime();

	void onSceneAction(const Action &action);
	void onStreamAction(const Action &action);
	void onInventoryAction(const Action &action);
	void onTimeAction(const Action &action);

#ifdef ENABLE_NANCY_V4
	void fillFlags();
	void fillValues();
	void fillManagers();

	// Lists the flags the search and the two check boxes let through
	void listFlags();

	void onFlagsAction(const Action &action);
	void onFlagSearchAction(const Action &action);
	void onValuesAction(const Action &action);
#endif

	void setText(const char *target, const Common::String &text, double value = 0.0);

	static bool compareLineNames(const Line &a, const Line &b);
	static Common::String getLineText(const Line &line);
	static Common::String getValueLineText(const Line &line);
	static Common::String getLineName(const Common::String &text);
	static Line *findLine(Common::Array<Line> &lines, const Common::String &name);
	Common::String getSceneName(const Common::String &typedName) const;

	Manager &_ui;
	bool _isOpen = false;

	// Scenes
	Common::String _selectedStream;
	SceneMap _newScenes;				// stream -> the scene it goes to

	// Inventory, flags and values, as the dialog changed them
	Common::Array<Line> _items;
	Common::Array<Line> _flags;
	Common::Array<Line> _values;
	Common::String _selectedItem;
	Common::String _selectedFlag;
	Common::String _selectedValue;
	int _selectedItemLine = -1;
	int _selectedFlagLine = -1;
	int _selectedValueLine = -1;

	// The flags that get listed
	Common::String _flagSearch;
	bool _listsSetFlags = true;
	bool _listsClearFlags = true;

	// Time and difficulty
	int _day = 0;
	int _hours = 0;
	int _minutes = 0;
	bool _isSenior = false;
	bool _isTimeChanged = false;
	bool _isDifficultyChanged = false;

	// Nancy22
	Common::Array<Common::String> _managerNames;
};

} // End of namespace NDUI
} // End of namespace UI
} // End of namespace Nancy

#endif // NANCY_UI_NDUI_CHEATDIALOG_H
