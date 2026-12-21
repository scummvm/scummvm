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

#ifndef NGI_ANIGAMES_UI_LISTMENU_H
#define NGI_ANIGAMES_UI_LISTMENU_H

#include "ngi/adv/anigames/model/mapview.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/label.h"

namespace NGI {

namespace AniGames {

struct Picture;

// The popup menu of rows that closes with a click outside (ListMenu_ctor 42B740)
class ListMenu : public Widget, public MinWidthSink {
public:
	// ListMenu_ctor (42B740): the menu takes the mouse and stops the clock
	explicit ListMenu(const Area &area);
	// ListMenu_dtor (42B8E0): the rows go with it
	~ListMenu() override;

	// ListMenu_draw (42B9F0)
	void paint() override;
	// ListMenu_onMouseMove (42BCB0), ListMenu_onClick (42BD50), ListMenu_onClickOutside (42BDD0)
	bool onMouseMove(const MouseEvent &event) override;
	bool onLeftDown(const MouseEvent &event) override;
	bool onRightDown(const MouseEvent &event) override;
	// ListMenu_onKey (42BE00)
	bool onKeyDown(const KeyEvent &event) override;
	// ListMenu_fitWidth (42BFB0), ListMenu_layout (42BF30), ListMenu_resetRows (42BF80)
	void onTextChanged() override;
	void onChildAdded(Control *child) override;
	void onChildRemoved() override;
	// ListMenu_setMinWidth (42C010)
	void setMinWidth(int width) override;

	// slots 16 to 18: the rows are made (Screen_show 42BFA0), the menu is released, a row is chosen
	virtual void populate() {}
	virtual void release() {}
	virtual void onSelect(int row) {}

	// Dialog_close (408DA0) of the menu
	void close();
	int hoverRow() const { return _hoverRow; }

protected:
	void selectRow(int row);
	void moveHover(int row);

	int _firstRow = 0;
	int _lastRow = 0;
	int _hoverRow = -1;
	Picture *_capLeft;
	Picture *_capRight;
	int _rowHeight = 30;
};

// The row of a group of deals: the name of the account and its icon (OfficeButton_ctor 42AA10)
class OfficeButton : public AutoLabel {
public:
	OfficeButton(ListMenu *menu, int group);

	// OfficeButton_draw (42ABA0)
	void paint() override;

private:
	Picture *_icon;
};

// The row of a deal with its check box (CheckRow_ctor 42B4C0)
class CheckRow : public AutoLabel {
public:
	CheckRow(ListMenu *menu, const char *text);
	~CheckRow() override;

	// CheckRow_draw (42B5F0)
	void paint() override;

private:
	CheckBox *_check;
	Picture *_picture = nullptr;
};

// The goals of the player, by group of deals (GoalsScreen_ctor 42AC70, singleton 482E38)
class GoalsScreen : public ListMenu {
public:
	GoalsScreen();
	~GoalsScreen() override;

	// GoalsScreen_onShow (42AD00), GoalsScreen_release (42AD40), GoalsScreen_onSelect (42AD60)
	void populate() override;
	void release() override;
	void onSelect(int row) override;

	// the getter of the singleton, then Screen_show
	static void show();
	static GoalsScreen *instance() { return _instance; }

private:
	// GoalsScreen_addRow (42AD90)
	void addRow(int group);

	static GoalsScreen *_instance;
};

// The layers of the map that the deals show (DealsScreen_ctor 42B030, singleton 482E6C)
class DealsScreen : public ListMenu, public ViewFlags::Observer {
public:
	DealsScreen();
	~DealsScreen() override;

	// DealsScreen_onShow (42B290), DealsScreen_release (42B430), DealsScreen_onSelect (42B450)
	void populate() override;
	void release() override;
	void onSelect(int row) override;
	// DealsScreen_onRefresh (42B490)
	void onViewFlagsChanged(const ViewFlags *flags) override;

	static void show();
	static DealsScreen *instance() { return _instance; }

private:
	static DealsScreen *_instance;
};

// The difficulty of a new game (DifficultyMenu_ctor 42C080, singleton 482E94)
class DifficultyMenu : public ListMenu {
public:
	DifficultyMenu();
	~DifficultyMenu() override;

	// DifficultyMenu_onShow (42C100), _release (42C260), _onSelect (42C2B0)
	void populate() override;
	void release() override;
	void onSelect(int row) override;

	// DifficultyMenu_show (42C280): the menu opens beside the area
	static void show(const Area &anchor);
	static DifficultyMenu *instance() { return _instance; }

private:
	static DifficultyMenu *_instance;
};

// The advice that the player asks for (FeedbackScreen_ctor 42C320, singleton 482E3C)
class FeedbackScreen : public ListMenu {
public:
	FeedbackScreen();
	~FeedbackScreen() override;

	// FeedbackScreen_onShow (42C3B0), _release (42C4A0), _onSelect (42C4C0)
	void populate() override;
	void release() override;
	void onSelect(int row) override;

	static void show();
	static FeedbackScreen *instance() { return _instance; }

private:
	static FeedbackScreen *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
