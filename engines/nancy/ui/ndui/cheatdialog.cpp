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

#include "common/algorithm.h"
#include "common/util.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/cheatsheet.h"
#include "engines/nancy/input.h"
#include "engines/nancy/enginedata.h"
#include "engines/nancy/puzzledata.h"

#include "engines/nancy/state/scene.h"

#include "engines/nancy/ui/ndui/button.h"
#include "engines/nancy/ui/ndui/cheatdialog.h"

#ifdef ENABLE_NANCY_V4
#include "engines/nancy/script/api.h"
#include "engines/nancy/script/scenecontext.h"
#endif

namespace Nancy {
namespace UI {
namespace NDUI {

// The two levels the game can be played at, as the scripts know them
static const uint kDifficultyJunior = 0;
static const uint kDifficultySenior = 2;

// The lines of the items and flags that are set start with this; the others
// with three spaces
static const char *const kSetLinePrefix = "X ";
static const char *const kClearLinePrefix = "   ";

// Taken over while the dialog is open. Nancy17-18 only take the items.
static const char *const kTakenTargets[] = { "Engine_Inv", "Engine_Flags", "Engine_Index" };
static const char *const kOwnTargets[] = { "Engine_Cheat", "Engine_Scene", "Engine_Stream", "Engine_Time", "Engine_PlayerDiff", "Engine_FlagSearch" };

static uint getNumTakenTargets() {
	return g_nancy->getGameType() >= kGameTypeNancy19 ? ARRAYSIZE(kTakenTargets) : 1;
}

CheatDialog::CheatDialog(Manager &ui) : _ui(ui) {
	for (const char *target : kOwnTargets) {
		_ui.addEngineTarget(target, this);
	}
}

CheatDialog::~CheatDialog() {
	for (const char *target : kOwnTargets) {
		_ui.removeEngineTarget(target);
	}

	if (_isOpen) {
		for (uint i = 0; i < getNumTakenTargets(); ++i) {
			_ui.removeEngineTarget(kTakenTargets[i]);
		}
	}
}

// Ctrl+Shift+Tab turns the cheat keys on or off, which also is the cheat mode
// the scripts ask for. With them on, C opens the dialog while the game runs.
// Esc closes it, and nothing else gets that press.
void CheatDialog::handleInput(NancyInput &input) {
	for (uint i = 0; i < input.otherKbdInput.size(); ++i) {
		const Common::KeyState key = input.otherKbdInput[i];
		if (key.keycode == Common::KEYCODE_ESCAPE) {
			if (_isOpen) {
				close();
				g_nancy->_input->eatMainMenuKey();
				input.eatMainMenuKey();
				return;
			}
		} else if (key.keycode == Common::KEYCODE_TAB && (key.flags & Common::KBD_CTRL) && (key.flags & Common::KBD_SHIFT)) {
			NancySceneState.setCheatMode(!NancySceneState.isCheatMode());
		} else if (key.keycode == Common::KEYCODE_c && NancySceneState.isCheatMode() && !NancySceneState.isGamePaused()) {
			open();
		}
	}
}

void CheatDialog::onEngineAction(const Action &action) {
	if (action.target.equalsIgnoreCase("Engine_Scene")) {
		onSceneAction(action);
	} else if (action.target.equalsIgnoreCase("Engine_Stream")) {
		onStreamAction(action);
	} else if (action.target.equalsIgnoreCase("Engine_Inv")) {
		onInventoryAction(action);
	} else if (action.target.equalsIgnoreCase("Engine_Time") || action.target.equalsIgnoreCase("Engine_PlayerDiff")) {
		onTimeAction(action);
#ifdef ENABLE_NANCY_V4
	} else if (action.target.equalsIgnoreCase("Engine_Flags")) {
		onFlagsAction(action);
	} else if (action.target.equalsIgnoreCase("Engine_FlagSearch")) {
		onFlagSearchAction(action);
	} else if (action.target.equalsIgnoreCase("Engine_Index")) {
		onValuesAction(action);
#endif
	} else {
		// The buttons at the bottom: OK applies the changes and closes, Cancel
		// closes, and Save also applies them first. Nancy22 closes after Save.
		switch (action.type) {
		case kActionShow:
			open();
			break;
		case kActionHide:
			close();
			break;
		case kActionExpand:
			close();
			load();
			break;
		case kActionCollapse:
			apply();
			if (g_nancy->getGameType() >= kGameTypeNancy22) {
				close();
			}

			save();
			break;
		case kActionSetValue:
			apply();
			break;
		case kActionQuery:
			if (g_nancy->getGameType() <= kGameTypeNancy18) {
				openCheatSheet(action.sender);
			}

			break;
		default:
			break;
		}
	}
}

// The tabs show the game as it is now, and the game stands still until the
// dialog is closed. The items, flags and values the tabs list are asked for
// by the dialog, instead of by the rest of the UI.
void CheatDialog::open() {
	if (_isOpen) {
		return;
	}

	_isOpen = true;
#ifdef ENABLE_NANCY_V4
	fillManagers();
#endif

	for (uint i = 0; i < getNumTakenTargets(); ++i) {
		_ui.addEngineTarget(kTakenTargets[i], this);
	}

	_ui.takeAction(kActionShow, "CheatDialog", 0.0);
	fillStreams();
	fillInventory();

	if (g_nancy->getGameType() >= kGameTypeNancy19) {
#ifdef ENABLE_NANCY_V4
		fillFlags();
		fillValues();
#endif
		fillTime();
	}
}

// What wasn't applied gets forgotten
void CheatDialog::close() {
	if (!_isOpen) {
		return;
	}

	for (const Common::String &name : _managerNames) {
		_ui.destroyObject(name);
	}

	_managerNames.clear();

	for (uint i = 0; i < getNumTakenTargets(); ++i) {
		_ui.removeEngineTarget(kTakenTargets[i]);
	}

	static const char *const kLists[] = { "StreamList", "CheatInvList", "CheatFlagList", "CheatVarList" };
	const uint numLists = g_nancy->getGameType() >= kGameTypeNancy19 ? ARRAYSIZE(kLists) : 2;
	for (uint i = 0; i < numLists; ++i) {
		_ui.takeAction(kActionCollapse, kLists[i], 0.0);
	}

	_newScenes.clear();
	_items.clear();
	_flags.clear();
	_values.clear();
	_isTimeChanged = false;
	_isDifficultyChanged = false;

	_ui.takeAction(kActionHide, "CheatDialog", 0.0);
	_isOpen = false;
}

void CheatDialog::apply() {
	const uint character = g_nancy->getPlayerCharacter();
	for (const Line &item : _items) {
		const bool hasItem = NancySceneState.hasItem(item.id) == g_nancy->_true;
		if (item.isSet && !hasItem) {
			NancySceneState.giveItemToCharacter(character, item.id, false, false);
		} else if (!item.isSet && hasItem) {
			NancySceneState.getStreams().dropViewedItem(item.id);
			NancySceneState.removeItemFromCharacterInventory(character, item.id);
		}
	}

#ifdef ENABLE_NANCY_V4
	for (const Line &flag : _flags) {
		bool isSet = false;
		if (Script::getFlagByName(flag.name, isSet) && isSet != flag.isSet) {
			Script::setFlagByName(flag.name, flag.isSet);
		}
	}

	ScriptValueData *values = (ScriptValueData *)NancySceneState.getPuzzleData(ScriptValueData::getTag());
	if (values) {
		for (const Line &value : _values) {
			if (values->values.getValOrDefault(value.name, 0) != (int32)value.value) {
				values->values.setVal(value.name, (int32)value.value);
			}
		}
	}
#endif

	for (const auto &scene : _newScenes) {
		const Common::String sceneName = getSceneName(scene._value);
		if (!sceneName.empty()) {
			NancySceneState.getStreams().changeScene(scene._key, sceneName, 0);
		}
	}

	_newScenes.clear();

	if (_isTimeChanged) {
		NancySceneState.setPlayerClock((uint32)_day * 86400000 + (uint32)_hours * 3600000 + (uint32)_minutes * 60000);
	}

	if (_isDifficultyChanged) {
		NancySceneState.setDifficulty(_isSenior ? kDifficultySenior : kDifficultyJunior);
	}
}

void CheatDialog::save() {
	_ui.requestSave(CheatSheet::getCheatSaveName());
}

void CheatDialog::load() {
	if (_ui.hasSave(CheatSheet::getCheatSaveName())) {
		_ui.requestLoad(CheatSheet::getCheatSaveName());
	}
}

void CheatDialog::openCheatSheet(const Common::String &button) {
	CheatSheet::Page page = CheatSheet::kPageGeneral;
	if (button.equalsIgnoreCase("FlagsTabBtn")) {
		page = CheatSheet::kPageEvents;
	} else if (button.equalsIgnoreCase("VarTabBtn")) {
		page = CheatSheet::kPageValues;
	}

	NancySceneState.requestCheatSheet(page);
	close();
}

// Nancy17-18 add "s" to the number of a scene, and Nancy22 also "_SC" to a name.
// Nancy19-21 go to the scene as it was typed.
Common::String CheatDialog::getSceneName(const Common::String &typedName) const {
	if (typedName.empty()) {
		return typedName;
	}

	const GameType gameType = g_nancy->getGameType();
	if (gameType >= kGameTypeNancy19 && gameType < kGameTypeNancy22) {
		return typedName;
	}

	if (Common::isDigit(typedName[0])) {
		return "s" + typedName;
	}

	if (gameType < kGameTypeNancy22) {
		return typedName;
	}

	bool isNumbered = typedName.size() > 1 && (typedName[0] == 's' || typedName[0] == 'S');
	for (uint i = 1; isNumbered && i < typedName.size(); ++i) {
		isNumbered = Common::isDigit(typedName[i]);
	}

	if (isNumbered || typedName.hasSuffixIgnoreCase("_SC")) {
		return typedName;
	}

	return typedName + "_SC";
}

// The streams, the main one picked
void CheatDialog::fillStreams() {
	Common::Array<Common::String> names;
	NancySceneState.getStreams().getStreamNames(names, false);

	uint mainStream = 0;
	for (uint i = 0; i < names.size(); ++i) {
		_ui.takeAction(kActionAddText, "StreamList", names[i]);
		if (names[i].equalsIgnoreCase(State::SceneStreamManager::getMainStreamName())) {
			mainStream = i;
		}
	}

	_ui.takeAction(kActionSetValue, "StreamList", (double)mainStream);
}

// Every item, with whether the player has it, by its name in upper case
void CheatDialog::fillInventory() {
	const INVD *items = GetEngineData(INVD);
	_items.clear();
	for (uint i = 0; items && i < items->items.size(); ++i) {
		Line line;
		line.name = items->items[i].name;
		line.name.toUppercase();
		line.id = items->items[i].id;
		line.isSet = NancySceneState.hasItem(line.id) == g_nancy->_true;
		_items.push_back(line);
	}

	Common::sort(_items.begin(), _items.end(), compareLineNames);
	for (const Line &line : _items) {
		_ui.takeAction(kActionAddText, "CheatInvList", getLineText(line));
	}

	_ui.takeAction(kActionSetValue, "CheatInvList", 0.0);
}

void CheatDialog::fillTime() {
	const Time time = NancySceneState.getPlayerTime();
	_day = time.getDays();
	_hours = time.getHours();
	_minutes = time.getMinutes();
	_isSenior = NancySceneState.getDifficulty() == kDifficultySenior;

	_ui.takeAction(kActionSetText, "CheatPlayerDayEditBox", Common::String::format("%d", _day));
	_ui.takeAction(kActionSetText, "CheatPlayerHourEditBox", Common::String::format("%d", _hours));
	_ui.takeAction(kActionSetText, "CheatPlayerMinuteEditBox", Common::String::format("%d", _minutes));
	_ui.takeAction(kActionSetValue, "CheatPlayerDiffCheck", _isSenior ? 1.0 : 0.0);
}

// The scene typed in for the stream that is picked, which it goes to with OK
void CheatDialog::onSceneAction(const Action &action) {
	if (action.type == kActionSetText && !_selectedStream.empty()) {
		_newScenes.setVal(_selectedStream, action.text);
	}
}

// Picking a stream shows where it is, and has its scene typed in
void CheatDialog::onStreamAction(const Action &action) {
	if (action.type != kActionSetText) {
		return;
	}

	State::SceneStreamManager &streams = NancySceneState.getStreams();
	const Common::String sceneName = streams.getSceneName(action.text);
	if (sceneName.empty()) {
		return;
	}

	_selectedStream = action.text;

	// Nancy17-18 show the time of the scene in minutes and seconds
	const double sceneTime = streams.getSceneTime(_selectedStream);
	Common::String timeText;
	if (g_nancy->getGameType() <= kGameTypeNancy18) {
		const int seconds = MAX((int)sceneTime, 0);
		timeText = Common::String::format("%d:%02d", seconds / 60, seconds % 60);
	} else {
		timeText = Common::String::format("%.2f", sceneTime);
	}

	setText("StreamDetailHeaders", "Frame:<n>Bg:<n>Time:<n>Creator:");
	setText("StreamDetails", Common::String::format("%d<n>%s<n>%s<n>%s",
		streams.getSceneFrame(_selectedStream),
		streams.getBackgroundName(_selectedStream).c_str(),
		timeText.c_str(),
		streams.getCreatorName(_selectedStream).c_str()));

	// All of the name gets picked, so that typing replaces it
	setText("SceneName", sceneName, 1.0);
}

// Picking an item shows what it does. Double clicking it, or the check box,
// gives it to the player or takes it away.
void CheatDialog::onInventoryAction(const Action &action) {
	switch (action.type) {
	case kActionShow:
	case kActionHide:
	case kActionToggle: {
		Line *line = findLine(_items, _selectedItem);
		if (!line) {
			return;
		}

		line->isSet = !line->isSet;
		if (!action.sender.equalsIgnoreCase("CheatInvCheckbox")) {
			_ui.takeAction(kActionSetValue, "CheatInvCheckbox", line->isSet ? 1.0 : 0.0);
		}

		setText("CheatInvList", getLineText(*line), _selectedItemLine);
		break;
	}
	case kActionSetText: {
		_selectedItem = getLineName(action.text);
		_selectedItemLine = (int)action.value;

		const Line *line = findLine(_items, _selectedItem);
		const INVD *items = GetEngineData(INVD);
		if (!line || !items || line->id < 0 || (uint)line->id >= items->items.size()) {
			return;
		}

		// Nancy17-18 number the value of a counted scene, and show nothing for
		// the kinds of item they don't name. Nancy19 and later name the value,
		// which the original prints as a number.
		const INVD::Item &item = items->items[line->id];
		const bool isNancy17 = g_nancy->getGameType() <= kGameTypeNancy18;
		Common::String headers = "Type:";
		Common::String details;
		switch (item.kind) {
		case InvButton::kItemView:
			headers += "<n>Scene:";
			details = "Viewable<n>" + item.sceneName.toString();
			break;
		case InvButton::kItemOpenCountedScene:
			headers += "<n>Index:";
			details = isNancy17 ? Common::String::format("Index<n>TABLE_INDEX%d", item.valueIndex) : "Index<n>" + item.valueName;
			break;
		case InvButton::kItemOpenScene:
			headers += "<n>Scene:";
			details = "RunScene<n>" + item.sceneName.toString();
			break;
		default:
			if (!isNancy17 || item.kind == InvButton::kItemPickUp) {
				details = "KeepInHand";
			}

			break;
		}

		setText("CheatInvDetailHeaders", headers);
		setText("CheatInvDetails", details);
		_ui.takeAction(kActionSetValue, "CheatInvCheckbox", line->isSet ? 1.0 : 0.0);
		break;
	}
	default:
		break;
	}
}

// The day, hours and minutes of the player's time, and the check box of the
// senior detective difficulty
void CheatDialog::onTimeAction(const Action &action) {
	if (action.type == kActionSetText) {
		if (action.sender.equalsIgnoreCase("CheatPlayerDayEditBox")) {
			_day = atoi(action.text.c_str());
		} else if (action.sender.equalsIgnoreCase("CheatPlayerHourEditBox")) {
			_hours = atoi(action.text.c_str());
		} else if (action.sender.equalsIgnoreCase("CheatPlayerMinuteEditBox")) {
			_minutes = atoi(action.text.c_str());
		} else {
			return;
		}

		_isTimeChanged = true;
	} else if (action.type == kActionSetValue) {
		_isSenior = action.value == 1.0;
		_isDifficultyChanged = true;
	}
}

#ifdef ENABLE_NANCY_V4
void CheatDialog::fillFlags() {
	const EVNT *flags = GetEngineData(EVNT);
	_flags.clear();
	for (uint i = 0; flags && i < flags->eventFlagNames.size(); ++i) {
		Line line;
		line.name = flags->eventFlagNames[i];
		line.name.toUppercase();
		if (line.name.empty() || !Script::getFlagByName(line.name, line.isSet)) {
			continue;
		}

		_flags.push_back(line);
	}

	Common::sort(_flags.begin(), _flags.end(), compareLineNames);

	_ui.takeAction(kActionSetValue, "CheatFlagTrueCheckbox", _listsSetFlags ? 1.0 : 0.0);
	_ui.takeAction(kActionSetValue, "CheatFlagFalseCheckbox", _listsClearFlags ? 1.0 : 0.0);
	listFlags();
}

// The flags whose name has the search text in it, the first one that starts
// with it picked. The two check boxes say whether the flags that are set and
// the ones that aren't get listed.
void CheatDialog::listFlags() {
	_ui.takeAction(kActionCollapse, "CheatFlagList", -1.0);

	Common::String search = _flagSearch;
	search.toUppercase();

	int picked = -1;
	bool hasMatch = false;
	for (const Line &line : _flags) {
		if (!line.name.contains(search) || !(line.isSet ? _listsSetFlags : _listsClearFlags)) {
			continue;
		}

		const int order = line.name.substr(0, search.size()).compareTo(search);
		if (order < 0 || (order == 0 && !hasMatch)) {
			++picked;
			hasMatch |= order == 0;
		}

		_ui.takeAction(kActionAddText, "CheatFlagList", getLineText(line));
	}

	_ui.takeAction(kActionSetValue, "CheatFlagList", search.empty() ? 0.0 : (double)picked);
}

// The values of the scripts. Nancy1New names all of them; the older games have
// the ones their scripts set so far.
void CheatDialog::fillValues() {
	const ScriptValueData *values = (const ScriptValueData *)NancySceneState.getPuzzleData(ScriptValueData::getTag());
	_values.clear();

	Common::Array<Common::String> names;
	const ScriptBootData *boot = GetEngineData(ScriptBootData);
	if (boot && g_nancy->getGameType() >= kGameTypeNancy1New) {
		for (const auto &name : boot->valueNames) {
			names.push_back(name._key);
		}
	} else if (values) {
		for (const auto &value : values->values) {
			names.push_back(value._key);
		}
	}

	for (const Common::String &name : names) {
		Line line;
		line.name = name;
		line.value = values ? values->values.getValOrDefault(name, 0) : 0;
		_values.push_back(line);
	}

	Common::sort(_values.begin(), _values.end(), compareLineNames);
	for (const Line &line : _values) {
		_ui.takeAction(kActionAddText, "CheatVarList", getValueLineText(line));
	}

	_ui.takeAction(kActionSetValue, "CheatVarList", 0.0);
}

// Nancy22: a text for each manager of the scripts, with what it says about itself
void CheatDialog::fillManagers() {
	if (g_nancy->getGameType() < kGameTypeNancy22) {
		return;
	}

	State::SceneStream *stream = NancySceneState.getStreams().find(State::SceneStreamManager::getManagerStreamName());
	Script::SceneContext *managers = stream ? stream->getScriptScene() : nullptr;
	if (!managers) {
		return;
	}

	managers->getManagerNames(_managerNames);
	for (const Common::String &name : _managerNames) {
		Common::String text;
		managers->describeManager(name, text);
		_ui.createObject(name, "Manager", "CheatManagerTab");
		_ui.takeAction(kActionSetText, name, text);
	}
}

// Double clicking a flag sets it or clears it. Anything else asking for a flag
// while the dialog is open hears that it isn't set.
void CheatDialog::onFlagsAction(const Action &action) {
	switch (action.type) {
	case kActionToggle:
	case kActionToggleEnabled: {
		Line *line = findLine(_flags, _selectedFlag);
		if (line) {
			line->isSet = !line->isSet;
			setText("CheatFlagList", getLineText(*line), _selectedFlagLine);
		}

		break;
	}
	case kActionSetText:
		_selectedFlag = getLineName(action.text);
		_selectedFlagLine = (int)action.value;
		break;
	case kActionQuery:
		_ui.takeAction(kActionSetValue, action.sender, 0.0);
		break;
	default:
		break;
	}
}

// The search text, and the two check boxes: "show" and "hide" for the flags that
// are set, "enable" and "disable" for the ones that aren't
void CheatDialog::onFlagSearchAction(const Action &action) {
	switch (action.type) {
	case kActionShow:
		_listsSetFlags = true;
		break;
	case kActionHide:
		_listsSetFlags = false;
		break;
	case kActionEnable:
		_listsClearFlags = true;
		break;
	case kActionDisable:
		_listsClearFlags = false;
		break;
	case kActionSetText:
		_flagSearch = action.text;
		break;
	default:
		return;
	}

	listFlags();
}

// Picking a value puts it in the edit box, which changes it
void CheatDialog::onValuesAction(const Action &action) {
	if (action.type != kActionSetText) {
		return;
	}

	if (action.sender.equalsIgnoreCase("CheatVarList")) {
		const size_t space = action.text.findFirstOf(' ');
		_selectedValue = space == Common::String::npos ? action.text : action.text.substr(0, space);
		_selectedValueLine = (int)action.value;

		const Line *line = findLine(_values, _selectedValue);
		if (line) {
			setText("CheatVarValEditBox", Common::String::format("%f", line->value));
		}
	} else if (action.sender.equalsIgnoreCase("CheatVarValEditBox")) {
		Line *line = findLine(_values, _selectedValue);
		if (line) {
			line->value = atof(action.text.c_str());
			setText("CheatVarList", getValueLineText(*line), _selectedValueLine);
		}
	}
}
#endif

void CheatDialog::setText(const char *target, const Common::String &text, double value) {
	Action action;
	action.type = kActionSetText;
	action.target = target;
	action.hasValue = true;
	action.value = value;
	action.text = text;
	_ui.takeAction(action);
}

// The lists are in the order of the names
bool CheatDialog::compareLineNames(const Line &a, const Line &b) {
	return a.name < b.name;
}

Common::String CheatDialog::getLineText(const Line &line) {
	return (line.isSet ? kSetLinePrefix : kClearLinePrefix) + line.name;
}

Common::String CheatDialog::getValueLineText(const Line &line) {
	return Common::String::format("%s %f", line.name.c_str(), line.value);
}

Common::String CheatDialog::getLineName(const Common::String &text) {
	if (text.hasPrefix(kSetLinePrefix)) {
		return text.substr(strlen(kSetLinePrefix));
	}

	if (text.hasPrefix(kClearLinePrefix)) {
		return text.substr(strlen(kClearLinePrefix));
	}

	return text;
}

CheatDialog::Line *CheatDialog::findLine(Common::Array<Line> &lines, const Common::String &name) {
	for (Line &line : lines) {
		if (line.name.equalsIgnoreCase(name)) {
			return &line;
		}
	}

	return nullptr;
}

} // End of namespace NDUI
} // End of namespace UI
} // End of namespace Nancy
