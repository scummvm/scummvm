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

#include "backends/imgui/imgui.h"
#include "backends/imgui/imgui_fonts.h"
#include "backends/imgui/imgui_internal.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/cheatsheet.h"
#include "engines/nancy/enginedata.h"
#include "engines/nancy/resource/resource.h"
#include "engines/nancy/resource/iff.h"
#include "engines/nancy/state/scene.h"

namespace Nancy {

// Nancy12 and later name the flags of the game "EV_..."; the sheet leaves that out
static const char *const kEventFlagPrefix = "EV_";

// A value of the table that was never set, which is left alone
static const char *const kUnsetValue = "---";

static const float kFontSize = 18.0f;

// The font that comes with ScummVM, which is larger than the one of ImGui
void CheatSheet::initImGui() {
	ImGuiIO &io = ImGui::GetIO();
	io.Fonts->AddFontDefault();

	ImFont *font = ImGui::addTTFFontFromArchive("LiberationSans-Regular.ttf", kFontSize);
	if (font) {
		io.FontDefault = font;
	}

	// Ctrl+Tab and Ctrl+Shift+Tab would go through the windows of ImGui, dimming
	// the game while they are held. Ctrl+Shift+Tab turns on the cheat keys instead.
	ImGuiContext &context = *ImGui::GetCurrentContext();
	context.ConfigNavWindowingKeyNext = ImGuiKey_None;
	context.ConfigNavWindowingKeyPrev = ImGuiKey_None;
}

void CheatSheet::drawClosed() {
	ImGuiIO &io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange;
}

void CheatSheet::Clock::set(uint32 milliseconds) {
	hours = milliseconds / 3600000;
	minutes = (milliseconds / 60000) % 60;
	seconds = (milliseconds / 1000) % 60;
}

uint32 CheatSheet::Clock::get() const {
	const int total = (hours * 60 + minutes) * 60 + seconds;
	return (uint32)MAX(total, 0) * 1000;
}

CheatSheet::CheatSheet(Page startPage) : _startPage(startPage) {
	if (hasPage(kPageInventory)) {
		for (uint i = 0; i < g_nancy->getStaticData().numItems; ++i) {
			_itemNames.push_back(g_nancy->getItemName(i));
		}

		_items.resize(_itemNames.size());
	}

	listFlags();

	if (hasPage(kPageValues)) {
		listValues();
	}

	fill();
}

// Every event flag by its name. Nancy12 and later list the flags of the engine
// apart: the generic flags, and in Nancy12-14 the empty ones and those that
// remember comments.
void CheatSheet::listFlags() {
	if (g_nancy->getGameType() <= kGameTypeNancy11) {
		// The flags are numbered from 1000 since Nancy3
		const int16 firstLabel = g_nancy->getGameType() >= kGameTypeNancy3 ? 1000 : 0;
		for (uint i = 0; i < g_nancy->getStaticData().numEventFlags; ++i) {
			FlagLine line;
			line.label = firstLabel + i;
			line.name = Common::String::format("%u - %s", i, g_nancy->getEventFlagName(line.label).c_str());
			_flags.push_back(line);
		}

		return;
	}

	const EVNT *names = GetEngineData(EVNT);
	for (uint i = 0; names && i < names->eventFlagNames.size(); ++i) {
		FlagLine line;
		line.label = EVNT::kFirstEventFlag + i;
		line.name = names->eventFlagNames[i];
		if (line.name.empty()) {
			continue;
		}

		if (line.name.hasPrefixIgnoreCase(kEventFlagPrefix)) {
			line.name = line.name.substr(strlen(kEventFlagPrefix));
		}

		_flags.push_back(line);
	}

	// The engine's flags go by the name of their kind and their number in it.
	// The timer flags come after those of the game.
	struct GroupName {
		const char *prefix;
		FlagGroup group;
	};

	static const GroupName kGroupNames[] = {
		{ "Timer", kGroupEvents },
		{ "Generic", kGroupGeneric },
		{ "Empty", kGroupEmpty },
		{ "Said_Comment", kGroupComment }
	};

	for (int16 label = 1000; label < EVNT::kFirstEventFlag; ++label) {
		const Common::String name = g_nancy->getEventFlagName(label);
		for (const GroupName &groupName : kGroupNames) {
			if (name.hasPrefix(groupName.prefix)) {
				FlagLine line;
				line.label = label;
				line.group = groupName.group;
				line.name = name;
				_flags.push_back(line);
				break;
			}
		}
	}
}

// Nancy8 and later: the value table, and from Nancy12 on the values of the UI
void CheatSheet::listValues() {
	const TableData *table = (const TableData *)NancySceneState.getPuzzleData(TableData::getTag());
	const bool isNancy12 = g_nancy->getGameType() >= kGameTypeNancy12;
	const bool isNancy16 = g_nancy->getGameType() >= kGameTypeNancy16;

	ValueLine line;

	// Nancy16 and later come with the values at -2 and -1, which the table
	// keeps at the byte indices 254 and 255
	if (isNancy16) {
		line.kind = ValueLine::kTable;
		line.index = 254;
		line.name = "Second Chances";
		_values.push_back(line);
		line.index = 255;
		line.name = "Current Day";
		_values.push_back(line);
	}

	// Nancy8-11 count the values from 1, the later games from 0
	for (uint i = 0; i < table->getNumSingleValues(); ++i) {
		line.kind = isNancy16 ? ValueLine::kTable : ValueLine::kSingle;
		line.index = i;
		line.name = isNancy12 ? Common::String::format("Table_Index_%u", i) : Common::String::format("TableIndex%u", i + 1);
		_values.push_back(line);
	}

	if (!isNancy16) {
		for (uint i = 0; i < table->getNumComboValues(); ++i) {
			line.kind = ValueLine::kCombo;
			line.index = i;
			line.name = isNancy12 ? Common::String::format("Combo_Index_%u", i) : Common::String::format("TableIndex%u", table->getNumSingleValues() + i + 1);
			_values.push_back(line);
		}
	}

	const UIRC *resources = GetEngineData(UIRC);
	if (resources && isNancy12 && g_nancy->getGameType() <= kGameTypeNancy16) {
		for (uint i = 0; i < resources->items.size(); ++i) {
			line.kind = ValueLine::kResource;
			line.index = i;
			line.name = Common::String::format("Resource_%u", i + 1);
			_values.push_back(line);
		}
	}
}

// The pages each game has: up to Nancy5 the games have the logic conditions,
// Nancy8 and later the values, and Nancy1-15 the slider puzzle. Nancy12-13
// leave out the items, and Nancy17 and later have the items and the scenes in
// their own cheat panel.
bool CheatSheet::hasPage(Page page) const {
	const GameType gameType = g_nancy->getGameType();
	switch (page) {
	case kPageGeneral:
	case kPageEvents:
		return true;
	case kPageInventory:
		return gameType <= kGameTypeNancy16 && gameType != kGameTypeNancy12 && gameType != kGameTypeNancy13;
	case kPageLogic:
		return gameType <= kGameTypeNancy5;
	case kPageValues:
		return gameType >= kGameTypeNancy8;
	case kPageSlider:
		return gameType >= kGameTypeNancy1 && gameType <= kGameTypeNancy15;
	}

	return false;
}

bool CheatSheet::hasSceneData() const {
	return g_nancy->getGameType() <= kGameTypeNancy16;
}

// The Vampire Diaries has neither hints nor a difficulty
bool CheatSheet::hasHints() const {
	return g_nancy->getGameType() >= kGameTypeNancy1 && g_nancy->getGameType() <= kGameTypeNancy11;
}

bool CheatSheet::hasDifficulty() const {
	return g_nancy->getGameType() >= kGameTypeNancy1;
}

bool CheatSheet::hasTimerTable() const {
	return g_nancy->getGameType() >= kGameTypeNancy11;
}

bool CheatSheet::hasTriggers() const {
	return g_nancy->getGameType() >= kGameTypeNancy12;
}

uint CheatSheet::getNumTimers() const {
	return g_nancy->getGameType() <= kGameTypeNancy13 ? 10 : TimerData::kNumTimers;
}

// Games with an end of day keep the day apart from the clock
bool CheatSheet::keepsDayApart() const {
	const BSUM *bootSummary = GetEngineData(BSUM);
	return bootSummary && bootSummary->endOfDayFlag != kEvNoEvent;
}

void CheatSheet::fill() {
	State::Scene &scene = NancySceneState;

	const SceneChangeDescription &sceneInfo = scene.getSceneInfo();
	_sceneID = _shownSceneID = sceneInfo.sceneID;
	_frameID = sceneInfo.frameID;
	_verticalOffset = sceneInfo.verticalOffset;
	_paletteID = MAX<int>(sceneInfo.paletteID, 0);

	for (uint i = 0; i < ARRAYSIZE(_hints); ++i) {
		_hints[i] = scene.getHintsRemaining(i);
	}

	const Time playerTime = scene.getPlayerTime();
	_days = keepsDayApart() ? scene._timers.playerDay : playerTime.getDays();
	_hours = playerTime.getHours();
	_minutes = playerTime.getMinutes();
	_difficulty = scene.getDifficulty();
	_playerCharacter = g_nancy->getPlayerCharacter();

	if (hasTimerTable()) {
		const TimerData *timerData = (const TimerData *)scene.getPuzzleData(TimerData::getTag());
		_timers.clear();
		for (uint i = 0; i < getNumTimers(); ++i) {
			_timers.push_back(timerData->timers[i]);
		}

		fillTimer();
	} else {
		_isTimerOn = scene._timers.timerIsActive;
		_timerTime.set(scene.getTimerTime().getTotalMilliseconds());
	}

	for (uint i = 0; i < _items.size(); ++i) {
		_items[i] = scene.hasItem(i) == g_nancy->_true;
	}

	_heldItem = scene.getHeldItem();

	for (uint i = 0; i < kNumLogicConditions; ++i) {
		_logicConditions[i] = scene.getLogicCondition(i, g_nancy->_true);
	}

	for (FlagLine &line : _flags) {
		line.isSet = scene.getEventFlag(line.label, g_nancy->_true);
	}

	if (!_values.empty()) {
		const TableData *table = (const TableData *)scene.getPuzzleData(TableData::getTag());
		for (ValueLine &line : _values) {
			Common::String text;
			switch (line.kind) {
			case ValueLine::kSingle: {
				const int16 value = table->getSingleValue(line.index);
				text = value == kNoTableValue ? Common::String(kUnsetValue) : Common::String::format("%d", value);
				break;
			}
			case ValueLine::kCombo: {
				const float value = table->getComboValue(line.index);
				text = value == (float)kNoTableValue ? Common::String(kUnsetValue) : Common::String::format("%g", value);
				break;
			}
			case ValueLine::kTable:
				// Nancy16 reads a value that was never set as 0
				text = Common::String::format("%d", table->getValueOrZero(line.index));
				break;
			case ValueLine::kResource:
				text = Common::String::format("%d", scene.getUIResource(line.index));
				break;
			}

			Common::strlcpy(line.text, text.c_str(), sizeof(line.text));
		}
	}

	if (hasPage(kPageSlider)) {
		const SliderPuzzleData *slider = (const SliderPuzzleData *)scene.getPuzzleData(SliderPuzzleData::getTag());
		_hasTriedSlider = slider->playerHasTriedPuzzle;
		for (uint y = 0; y < kSliderSize; ++y) {
			for (uint x = 0; x < kSliderSize; ++x) {
				const bool hasTile = y < slider->playerTileOrder.size() && x < slider->playerTileOrder[y].size();
				_sliderTiles[y][x] = hasTile ? slider->playerTileOrder[y][x] : 0;
			}
		}
	}
}

// The timer the arrows picked, and in Nancy12 and later its trigger
void CheatSheet::fillTimer() {
	const TimerData::Timer &timer = _timers[_shownTimer];
	_timerState = timer.state;
	_timerTime.set(timer.currentTimeMs);

	if (!hasTriggers()) {
		_isTriggered = timer.hasFired;
		_triggerTime.set(timer.durationMs);
		return;
	}

	if (_shownTrigger >= (int)timer.triggers.size()) {
		_shownTrigger = 0;
	}

	if (timer.triggers.empty()) {
		_isTriggered = false;
		_triggerType = TimerData::Trigger::kOneShot;
		_triggerTime.set(0);
		return;
	}

	const TimerData::Trigger &trigger = timer.triggers[_shownTrigger];
	_isTriggered = trigger.hasFired;
	_triggerType = trigger.type;
	_triggerTime.set(trigger.durationMs);
}

void CheatSheet::storeTimer() {
	TimerData::Timer &timer = _timers[_shownTimer];
	const uint32 oldTime = timer.currentTimeMs;

	timer.state = _timerState;
	timer.currentTimeMs = _timerTime.get();

	if (!hasTriggers()) {
		timer.hasFired = _isTriggered;
		timer.durationMs = _triggerTime.get();
		return;
	}

	if (_shownTrigger < (int)timer.triggers.size()) {
		TimerData::Trigger &trigger = timer.triggers[_shownTrigger];
		trigger.hasFired = _isTriggered;
		trigger.type = _triggerType;
		trigger.durationMs = _triggerTime.get();
	}

	// Turning a timer back lets the triggers past it go off again
	if (timer.currentTimeMs < oldTime) {
		for (TimerData::Trigger &trigger : timer.triggers) {
			if (timer.currentTimeMs < trigger.durationMs) {
				trigger.hasFired = false;
			}
		}
	}
}

bool CheatSheet::apply() {
	State::Scene &scene = NancySceneState;

	SceneChangeDescription nextScene;
	bool isSceneChanged = false;
	if (hasSceneData()) {
		nextScene.sceneID = _sceneID;
		nextScene.frameID = _frameID;
		nextScene.verticalOffset = _verticalOffset;
		if (g_nancy->getGameType() == kGameTypeVampire) {
			// One of the three palettes of the scene
			nextScene.paletteID = CLIP(_paletteID, 0, 2);
		}

		isSceneChanged =_restartScene || nextScene.sceneID != scene.getSceneInfo().sceneID;

		if (isSceneChanged) {
			IFF *iff = g_nancy->_resource->loadIFF(Common::Path(Common::String::format("S%u", nextScene.sceneID)));
			if (!iff) {
				_message = Common::String::format("There is no scene S%u", nextScene.sceneID);
				return false;
			}

			delete iff;
		}
	}

	if (hasHints()) {
		for (uint i = 0; i < ARRAYSIZE(_hints); ++i) {
			scene.setHintsRemaining(i, MAX(_hints[i], 0));
		}
	}

	const uint32 clock = (uint32)MAX(_hours, 0) * 3600000 + (uint32)MAX(_minutes, 0) * 60000;
	if (keepsDayApart()) {
		scene.setPlayerDay(_days);
		scene._timers.playerTime = clock;
	} else {
		scene._timers.playerTime = (uint32)MAX(_days, 0) * 86400000 + clock;
	}

	if (hasDifficulty()) {
		scene.setDifficulty(CLIP(_difficulty, 0, 2));
	}

	if (hasTimerTable()) {
		storeTimer();
		TimerData *timerData = (TimerData *)scene.getPuzzleData(TimerData::getTag());
		for (uint i = 0; i < _timers.size(); ++i) {
			timerData->timers[i] = _timers[i];
		}
	} else if (_isTimerOn) {
		scene._timers.timerIsActive = true;
		scene._timers.timerTime = _timerTime.get();
	} else {
		scene.stopTimer();
	}

	if (!_items.empty()) {
		// An item is either in the inventory or in the hand. One that is held
		// stays out of the inventory, and one that isn't checked can't be held.
		// The games before Nancy5 have no say in what is held.
		int16 heldItem = g_nancy->getGameType() >= kGameTypeNancy5 ? _heldItem : scene.getHeldItem();
		if (heldItem != -1 && !_items[heldItem]) {
			heldItem = -1;
		}

		if (scene.getHeldItem() != -1 && scene.getHeldItem() != heldItem) {
			scene.addItemToInventory(scene.getHeldItem());
		}

		for (uint i = 0; i < _items.size(); ++i) {
			const bool hasItem = scene.hasItem(i) == g_nancy->_true;
			if (_items[i] && !hasItem) {
				scene.addItemToInventory(i);
			} else if (!_items[i] && hasItem) {
				scene.removeItemFromInventory(i, false);
			}
		}

		if (heldItem != -1 && scene.getHeldItem() != heldItem) {
			scene.removeItemFromInventory(heldItem, true);
		}
	}

	if (hasPage(kPageLogic)) {
		for (uint i = 0; i < kNumLogicConditions; ++i) {
			scene.setLogicCondition(i, _logicConditions[i] ? g_nancy->_true : g_nancy->_false);
		}
	}

	for (const FlagLine &line : _flags) {
		if (line.isSet != scene.getEventFlag(line.label, g_nancy->_true)) {
			scene.setEventFlag(line.label, line.isSet ? g_nancy->_true : g_nancy->_false);
		}
	}

	if (!_values.empty()) {
		TableData *table = (TableData *)scene.getPuzzleData(TableData::getTag());
		for (const ValueLine &line : _values) {
			if (!strcmp(line.text, kUnsetValue)) {
				continue;
			}

			switch (line.kind) {
			case ValueLine::kSingle:
				table->setSingleValue(line.index, atoi(line.text));
				break;
			case ValueLine::kCombo:
				table->setComboValue(line.index, atof(line.text));
				break;
			case ValueLine::kTable:
				table->setValue(line.index, atoi(line.text));
				break;
			case ValueLine::kResource:
				scene.setUIResource(line.index, atoi(line.text));
				break;
			}
		}
	}

	// The puzzle takes its tiles from here once the player has tried it, so
	// they all get written then
	if (hasPage(kPageSlider)) {
		SliderPuzzleData *slider = (SliderPuzzleData *)scene.getPuzzleData(SliderPuzzleData::getTag());
		slider->playerHasTriedPuzzle = _hasTriedSlider;
		if (_hasTriedSlider) {
			slider->playerTileOrder.resize(kSliderSize);
			for (uint y = 0; y < kSliderSize; ++y) {
				slider->playerTileOrder[y].resize(kSliderSize);
				for (uint x = 0; x < kSliderSize; ++x) {
					slider->playerTileOrder[y][x] = _sliderTiles[y][x];
				}
			}
		}
	}

	// Nancy15-16 can hand the game to another character
	if (hasSceneData() && g_nancy->getNumPlayerCharacters() > 1 && (uint)_playerCharacter != g_nancy->getPlayerCharacter()) {
		scene.changePlayerCharacter(_playerCharacter);
	}

	if (isSceneChanged) {
		scene.changeScene(nextScene);
		scene.setState(State::Scene::kLoad);
	}

	return true;
}

void CheatSheet::update() {
	const Request request = _request;
	_request = kRequestNone;

	switch (request) {
	case kRequestOK:
		_message.clear();
		_isClosed = apply();
		break;
	case kRequestCancel:
		_isClosed = true;
		break;
	case kRequestApply:
		_message.clear();
		if (apply()) {
			fill();
		}

		break;
	case kRequestReload:
		_message.clear();
		fill();
		break;
	case kRequestLoadCheat:
		if (g_nancy->findSaveSlot(getCheatSaveName()) == -1) {
			_message = "ERROR - You haven't saved a CHEAT FILE yet!";
		} else {
			_isCheatLoadRequested = true;
			_isClosed = true;
		}

		break;
	case kRequestSaveCheat: {
		// The game is saved as it is, without what the pages changed
		int slot = g_nancy->findSaveSlot(getCheatSaveName());
		if (slot == -1) {
			slot = g_nancy->findFreeSaveSlot();
		}

		if (slot == -1 || !g_nancy->canSaveGameStateCurrently()) {
			_message = "The game can't be saved now";
		} else {
			g_nancy->saveGameState(slot, getCheatSaveName());
			_message = Common::String::format("Saved as %s", getCheatSaveName());
		}

		break;
	}
	default:
		break;
	}
}

void CheatSheet::draw() {
	ImGui::GetIO().ConfigFlags &= ~(ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange);
	ImGui::SetNextWindowSize(ImVec2(720, 520), ImGuiCond_FirstUseEver);

	bool isOpen = true;
	const char *title = g_nancy->getGameType() == kGameTypeVampire ? "Vampire Diaries Cheat Sheet" : "Nancy Drew Mystery : Cheat Sheet";
	if (ImGui::Begin(title, &isOpen)) {
		if (ImGui::BeginTabBar("Pages")) {
			struct PageName {
				Page page;
				const char *name;
			};

			static const PageName kPageNames[] = {
				{ kPageGeneral, "General" },
				{ kPageInventory, "Inventory" },
				{ kPageLogic, "Logic" },
				{ kPageEvents, "Events" },
				{ kPageValues, "Values" },
				{ kPageSlider, "Slider Puzzle" }
			};

			for (const PageName &pageName : kPageNames) {
				if (!hasPage(pageName.page)) {
					continue;
				}

				const ImGuiTabItemFlags flags = _isFirstDraw && pageName.page == _startPage ? ImGuiTabItemFlags_SetSelected : 0;
				if (ImGui::BeginTabItem(pageName.name, nullptr, flags)) {
					// The buttons stay below the page
					const float buttonsHeight = ImGui::GetFrameHeightWithSpacing() * 2 + ImGui::GetStyle().ItemSpacing.y;
					if (ImGui::BeginChild("Page", ImVec2(0, -buttonsHeight))) {
						switch (pageName.page) {
						case kPageGeneral:
							drawGeneral();
							break;
						case kPageInventory:
							drawInventory();
							break;
						case kPageLogic:
							drawLogic();
							break;
						case kPageEvents:
							drawEvents();
							break;
						case kPageValues:
							drawValues();
							break;
						case kPageSlider:
							drawSlider();
							break;
						}
					}

					ImGui::EndChild();
					ImGui::EndTabItem();
				}
			}

			ImGui::EndTabBar();
		}

		drawButtons();
	}

	ImGui::End();
	_isFirstDraw = false;

	if (!isOpen) {
		_request = kRequestCancel;
	}
}

void CheatSheet::drawButtons() {
	ImGui::Separator();

	if (!_message.empty()) {
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", _message.c_str());
	} else {
		ImGui::NewLine();
	}

	// The buttons of the General page: the saved cheat game, and going back to
	// what the game has. Up to Nancy5 the changes can also be made without
	// closing.
	if (ImGui::Button("Load Cheat File")) {
		_request = kRequestLoadCheat;
	}

	ImGui::SameLine();
	if (ImGui::Button("Save Cheat Settings")) {
		_request = kRequestSaveCheat;
	}

	ImGui::SameLine();
	if (ImGui::Button(g_nancy->getGameType() <= kGameTypeNancy5 ? "Load Game Settings" : "Reload Current Settings")) {
		_request = kRequestReload;
	}

	if (g_nancy->getGameType() <= kGameTypeNancy5) {
		ImGui::SameLine();
		if (ImGui::Button("Apply Cheat Settings")) {
			_request = kRequestApply;
		}
	}

	ImGui::SameLine();
	if (ImGui::Button("Cancel")) {
		_request = kRequestCancel;
	}

	ImGui::SameLine();
	if (ImGui::Button("OK")) {
		_request = kRequestOK;
	}
}

void CheatSheet::drawClock(const char *id, Clock &clock) {
	ImGui::PushID(id);
	ImGui::SetNextItemWidth(100);
	ImGui::InputInt("Hours", &clock.hours);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(100);
	ImGui::InputInt("Min", &clock.minutes);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(100);
	ImGui::InputInt("Sec", &clock.seconds);
	ImGui::PopID();
}

// The scene, the hints left, the clock and difficulty of the player, and the timers
void CheatSheet::drawGeneral() {
	if (hasSceneData()) {
		ImGui::SeparatorText("Scene Data");
		ImGui::Checkbox("Restart the Scene", &_restartScene);

		// Another scene starts at its first frame
		ImGui::SetNextItemWidth(120);
		if (ImGui::InputInt("Scene Number", &_sceneID) && _sceneID != _shownSceneID) {
			_shownSceneID = _sceneID;
			_frameID = 0;
		}

		ImGui::SetNextItemWidth(120);
		ImGui::InputInt("Frame Number", &_frameID);
		ImGui::SetNextItemWidth(120);
		ImGui::InputInt("Background Top (Y)", &_verticalOffset);

		if (g_nancy->getGameType() == kGameTypeVampire) {
			ImGui::SetNextItemWidth(120);
			ImGui::InputInt("Palette Array Element", &_paletteID);
		}
	}

	if (hasHints()) {
		ImGui::SeparatorText("Hints Remaining");
		static const char *const kDifficultyNames[] = { "Easy", "Medium", "Hard" };
		for (uint i = 0; i < ARRAYSIZE(_hints); ++i) {
			if (i) {
				ImGui::SameLine();
			}

			ImGui::SetNextItemWidth(100);
			ImGui::InputInt(kDifficultyNames[i], &_hints[i]);
		}
	}

	ImGui::SeparatorText(hasDifficulty() ? "Player Data" : "Player Time");
	ImGui::PushID("PlayerTime");
	ImGui::SetNextItemWidth(100);
	ImGui::InputInt("Days", &_days);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(100);
	ImGui::InputInt("Hours", &_hours);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(100);
	ImGui::InputInt("Min", &_minutes);
	ImGui::PopID();

	if (hasDifficulty()) {
		ImGui::SetNextItemWidth(100);
		ImGui::InputInt("Player Difficulty Level", &_difficulty);
	}

	// Nancy15-16 can hand the game to another character
	if (hasSceneData() && g_nancy->getNumPlayerCharacters() > 1) {
		for (uint i = 0; i < g_nancy->getNumPlayerCharacters(); ++i) {
			if (i) {
				ImGui::SameLine();
			}

			ImGui::RadioButton(g_nancy->getPlayerCharacterName(i).c_str(), &_playerCharacter, i);
		}
	}

	if (!hasTimerTable()) {
		ImGui::SeparatorText("Software Timer");
		ImGui::Checkbox("Timer On", &_isTimerOn);
		drawClock("Timer", _timerTime);
		return;
	}

	// Nancy11 and later: the arrows pick the timer, and in Nancy12 and later
	// the trigger of that timer
	const Common::String timerTitle = Common::String::format(hasTriggers() ? "Current Timer %d" : "Software Timer %d", _shownTimer);
	ImGui::SeparatorText(timerTitle.c_str());

	if (ImGui::ArrowButton("PrevTimer", ImGuiDir_Left)) {
		storeTimer();
		_shownTimer = (_shownTimer + _timers.size() - 1) % _timers.size();
		_shownTrigger = 0;
		fillTimer();
	}

	ImGui::SameLine();
	if (ImGui::ArrowButton("NextTimer", ImGuiDir_Right)) {
		storeTimer();
		_shownTimer = (_shownTimer + 1) % _timers.size();
		_shownTrigger = 0;
		fillTimer();
	}

	// Nancy11 also has the two states of a timer whose sound plays when it goes off
	struct StateName {
		int state;
		const char *name;
	};

	static const StateName kTimerStates[] = {
		{ TimerData::Timer::kIdle, "Stop" },
		{ TimerData::Timer::kRunning, "Run" },
		{ TimerData::Timer::kPaused, "Pause" },
		{ TimerData::Timer::kOneShot, "Sound Stop" },
		{ TimerData::Timer::kRepeating, "Sound Cont" }
	};

	const uint numStates = hasTriggers() ? 3 : ARRAYSIZE(kTimerStates);
	for (uint i = 0; i < numStates; ++i) {
		ImGui::SameLine();
		ImGui::RadioButton(kTimerStates[i].name, &_timerState, kTimerStates[i].state);
	}

	drawClock("TimerTime", _timerTime);

	if (!hasTriggers()) {
		ImGui::SeparatorText("Trigger Data:");
		ImGui::Checkbox("Triggered", &_isTriggered);
		drawClock("TriggerTime", _triggerTime);
		return;
	}

	const uint numTriggers = _timers[_shownTimer].triggers.size();
	const Common::String triggerTitle = numTriggers ?
		Common::String::format("Trigger %d:Timer %d", _shownTrigger, _shownTimer) :
		Common::String::format("No Trigger:Timer %d", _shownTimer);
	ImGui::SeparatorText(triggerTitle.c_str());

	if (!numTriggers) {
		return;
	}

	if (ImGui::ArrowButton("PrevTrigger", ImGuiDir_Left)) {
		storeTimer();
		_shownTrigger = (_shownTrigger + numTriggers - 1) % numTriggers;
		fillTimer();
	}

	ImGui::SameLine();
	if (ImGui::ArrowButton("NextTrigger", ImGuiDir_Right)) {
		storeTimer();
		_shownTrigger = (_shownTrigger + 1) % numTriggers;
		fillTimer();
	}

	// A one-shot trigger stops its timer, a repeating one lets it go on
	ImGui::SameLine();
	ImGui::Checkbox("Triggered", &_isTriggered);
	ImGui::SameLine();
	ImGui::RadioButton("Stop Timer Trigger", &_triggerType, TimerData::Trigger::kOneShot);
	ImGui::SameLine();
	ImGui::RadioButton("Continue Timer Trigger", &_triggerType, TimerData::Trigger::kRepeating);
	drawClock("TriggerTime", _triggerTime);
}

// A box for every item, and from Nancy5 on the item held in the hand
void CheatSheet::drawInventory() {
	if (g_nancy->getGameType() >= kGameTypeNancy5) {
		const char *heldName = _heldItem >= 0 && _heldItem < (int)_itemNames.size() ? _itemNames[_heldItem].c_str() : "None";
		ImGui::SetNextItemWidth(250);
		if (ImGui::BeginCombo("Inventory Cursor", heldName)) {
			if (ImGui::Selectable("None", _heldItem == -1)) {
				_heldItem = -1;
			}

			for (uint i = 0; i < _itemNames.size(); ++i) {
				ImGui::PushID(i);
				if (ImGui::Selectable(_itemNames[i].c_str(), _heldItem == (int)i)) {
					_heldItem = i;
				}

				ImGui::PopID();
			}

			ImGui::EndCombo();
		}
	}

	if (g_nancy->getGameType() == kGameTypeNancy16) {
		if (ImGui::Button("Select All")) {
			for (uint i = 0; i < _items.size(); ++i) {
				_items[i] = true;
			}
		}

		ImGui::SameLine();
		if (ImGui::Button("Select None")) {
			for (uint i = 0; i < _items.size(); ++i) {
				_items[i] = false;
			}
		}
	}

	if (ImGui::BeginTable("Items", 2)) {
		for (uint i = 0; i < _items.size(); ++i) {
			ImGui::TableNextColumn();
			ImGui::PushID(i);
			ImGui::Checkbox(_itemNames[i].c_str(), &_items[i]);
			ImGui::PopID();
		}

		ImGui::EndTable();
	}
}

// Up to Nancy5: the logic conditions
void CheatSheet::drawLogic() {
	if (ImGui::BeginTable("Logic", 3)) {
		for (uint i = 0; i < kNumLogicConditions; ++i) {
			ImGui::TableNextColumn();
			ImGui::Checkbox(Common::String::format("Logic Condition %u", i).c_str(), &_logicConditions[i]);
		}

		ImGui::EndTable();
	}
}

// The flags of the picked list that have the search text in their name
void CheatSheet::drawEvents() {
	ImGui::SetNextItemWidth(250);
	ImGui::InputText("Search:", _flagSearch, sizeof(_flagSearch));
	ImGui::SameLine();
	if (ImGui::Button("Clear Search")) {
		_flagSearch[0] = '\0';
	}

	static const char *const kFilterNames[] = { "All", "True", "False" };
	ImGui::SetNextItemWidth(100);
	ImGui::Combo("Show Events:", &_flagFilter, kFilterNames, ARRAYSIZE(kFilterNames));

	if (g_nancy->getGameType() >= kGameTypeNancy12) {
		static const char *const kGroupNames[] = { "Events", "Generic Flags", "Empty Flags", "Comment Flags" };
		const int numGroups = g_nancy->getGameType() <= kGameTypeNancy14 ? 4 : 2;
		ImGui::SameLine();
		ImGui::SetNextItemWidth(150);
		ImGui::Combo("List", &_flagGroup, kGroupNames, numGroups);
	}

	Common::String search = _flagSearch;
	search.toLowercase();

	Common::Array<uint> shown;
	for (uint i = 0; i < _flags.size(); ++i) {
		const FlagLine &line = _flags[i];
		if ((int)line.group != _flagGroup || (_flagFilter != kShowAll && line.isSet != (_flagFilter == kShowSet))) {
			continue;
		}

		if (!search.empty()) {
			Common::String name = line.name;
			name.toLowercase();
			if (!name.contains(search)) {
				continue;
			}
		}

		shown.push_back(i);
	}

	if (ImGui::BeginChild("Flags", ImVec2(0, 0), ImGuiChildFlags_Borders)) {
		ImGuiListClipper clipper;
		clipper.Begin(shown.size());
		while (clipper.Step()) {
			for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
				FlagLine &line = _flags[shown[i]];
				ImGui::PushID(shown[i]);
				ImGui::Checkbox(line.name.c_str(), &line.isSet);
				ImGui::PopID();
			}
		}
	}

	ImGui::EndChild();
}

// Nancy8 and later: the value table, and from Nancy12 on the values of the UI
void CheatSheet::drawValues() {
	if (ImGui::BeginTable("Values", 3)) {
		for (uint i = 0; i < _values.size(); ++i) {
			ImGui::TableNextColumn();
			ImGui::PushID(i);
			ImGui::SetNextItemWidth(80);
			ImGui::InputText(_values[i].name.c_str(), _values[i].text, sizeof(_values[i].text));
			ImGui::PopID();
		}

		ImGui::EndTable();
	}
}

// Nancy1-15: whether the player has tried the slider puzzle, and where its
// tiles are, row by row
void CheatSheet::drawSlider() {
	ImGui::Checkbox("Player Has Tried Puzzle", &_hasTriedSlider);
	ImGui::SeparatorText("Puzzle Tile Values");

	if (ImGui::BeginTable("Tiles", kSliderSize + 1, ImGuiTableFlags_SizingFixedFit)) {
		ImGui::TableNextColumn();
		for (uint x = 0; x < kSliderSize; ++x) {
			ImGui::TableNextColumn();
			ImGui::Text("%u", x);
		}

		for (uint y = 0; y < kSliderSize; ++y) {
			ImGui::TableNextColumn();
			ImGui::Text("%u", y);
			for (uint x = 0; x < kSliderSize; ++x) {
				ImGui::TableNextColumn();
				ImGui::PushID(y * kSliderSize + x);
				ImGui::SetNextItemWidth(60);
				ImGui::InputInt("##tile", &_sliderTiles[y][x], 0);
				ImGui::PopID();
			}
		}

		ImGui::EndTable();
	}
}

} // End of namespace Nancy
