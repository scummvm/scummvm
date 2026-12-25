/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// UI for the search subscreen in Sidney.
//
#ifndef GK3_GK3_UI_SIDNEY_SIDNEYSEARCH_H
#define GK3_GK3_UI_SIDNEY_SIDNEYSEARCH_H

#include "common/str.h"
#include "common/hashmap.h"
#include "common/hash-ptr.h"
#include "common/array.h"

#include "gk3/GK3/UI/Sidney/Components/SidneyMenuBar.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "math/vector2d.h"

namespace GK3 {

class Actor;
class Font;
class PersistState;
class SidneyButton;
class SidneyPopup;
class UIButton;
class UICanvas;
class UILabel;
class UIScrollRect;
class UITextInput;
class UIWidget;

class SidneySearch {
public:
	void Init(Actor *parent);

	void Show();
	void Hide();

	void OnUpdate(float deltaTime);

	void OnPersist(PersistState &ps);

private:
	// Root of this subscreen.
	Actor *mRoot = nullptr;

	// The menu bar.
	SidneyMenuBar mMenuBar;

	// Text input field for search.
	UITextInput *mTextInput = nullptr;

	// When you hover over a link, the target web page is displayed in the bottom right corner.
	UILabel *mLinkTargetLabel = nullptr;

	// The panel that shows web page contents. Turned off when nothing to display.
	Actor *mWebPageRoot = nullptr;

	// A canvas within the web page root that contains web page widgets.
	// This is needed to mask things that go offscreen.
	UICanvas *mWebPageWidgetsCanvas = nullptr;

	// For scrolling web page contents that go offscreen.
	UIScrollRect *mWebPageScrollRect = nullptr;

	// All widgets created as part of generating a web page.
	// These need to be destroyed when no longer showing a page.
	Common::Array<UIWidget *> mWebPageWidgets;

	// A separate list of just the links on the current page, so we can detect hovering.
	Common::HashMap<UIButton *, Common::String, Common::Hash<UIButton *>> mWebPageLinks;

	// A map of search terms to web page asset names.
	string_map_ci<Common::String> mSearchTerms;

	// Back and forward buttons for navigating page history.
	SidneyButton *mHistoryBackButton = nullptr;
	SidneyButton *mHistoryForwardButton = nullptr;

	// A history of pages visited, with latest one on the back.
	static const int kMaxHistorySize = 10;
	Common::Array<Common::String> mHistory;

	// Keep track of our current position within the history when using the back/forward buttons.
	int mHistoryIndex = -1;

	// The name of the currently shown web page.
	Common::String mCurrentPageName;

	// A popup to display alerts and other messages.
	SidneyPopup *mPopup = nullptr;

	// Visiting some pages may trigger dialogue if certain conditions are met.
	// This struct tracks those conditions and what to trigger.
	struct DialogueTrigger {
		// Flag requirements to trigger this dialogue. Can include "!" for flags NOT set.
		Common::Array<Common::String> requiredFlags;

		// Requirement to be within a certain LSR step.
		int lsrMin = -1;
		int lsrMax = -1;

		// The dialogue to play when this triggers.
		Common::String licensePlate;

		// A flag to set when this triggers.
		Common::String flagToSet;
	};
	string_map_ci<DialogueTrigger> mDialogueTriggers;

	// Visiting certain pages will grant score. There's no time-based or flag-based logic to this: you can visit the pages any time.
	// Unfortunately, this is not data-driven at all (it easily could have been by putting this data in SIDSEARCH.TXT). Hardcoding it here for now.
	string_map_ci<Common::String> mWebPageScoreEvents = MakemWebPageScoreEvents();
	static string_map_ci<Common::String> MakemWebPageScoreEvents();

	// Visiting certain pages will set flags internally. There doesn't seem to be any additional logic besides visiting the page at any time.
	// Unfortunately, this is not data-driven at all. Hardcoding it here for now.
	string_map_ci<Common::String> mWebPageFlagEvents = MakemWebPageFlagEvents();
	static string_map_ci<Common::String> MakemWebPageFlagEvents();

	void ShowWebPage(const Common::String &pageName);
	void ClearWebPage();
	UILabel *CreateWebPageText(const Common::String &text, Font *font, const Math::Vector2d &pos, float width, Common::String &link);

	void TriggerWebPageEvents(const Common::String &pageName);

	void AddToHistory(const Common::String &pageName);
	void RefreshHistoryMenu();
	void RefreshHistoryButtons();

	void OnSearchButtonPressed();
	void OnResetButtonPressed();
	void OnBackButtonPressed();
	void OnForwardButtonPressed();
};

} // namespace GK3

#endif
