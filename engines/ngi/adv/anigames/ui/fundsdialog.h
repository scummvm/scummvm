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

#ifndef NGI_ANIGAMES_UI_FUNDSDIALOG_H
#define NGI_ANIGAMES_UI_FUNDSDIALOG_H

#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/list.h"
#include "ngi/adv/anigames/ui/textinput.h"

namespace NGI {

namespace AniGames {

struct Picture;
struct FundRecord;

// The texts of a fund: the name, the title and the description of fund_NN (Funds_load 44B1E0)
void fundTexts(int index, Common::String &name, Common::String &title, Common::String &description);

// The buttons of the groups of funds, five accounts (FundsDialog_createGroupTab 448590)
class GroupTab : public ItemList {
public:
	GroupTab(Control *parent, const Area &area);

	// GroupTab_paint (4486C0): the group that is on has a frame
	void paint() override;
	// FundsDialog_selectGroupTab (448800)
	void selectTab(int tab);

private:
	ToggleButton *_tabs[5];
};

// The figures of a fund: what it gives and how long it takes (FundRowText_ctor 44A840)
class FundRowText : public TextBox {
public:
	FundRowText(Control *parent, const Area &area);

	// FundRowText_paint (44A8B0)
	void paint() override;
};

// A row of a fund in the list: state, name and chance of the answer (FundCurve_ctor 44AD50)
class FundCurve : public Label {
public:
	FundCurve(Control *parent, int index);

	// FundCurve_paint (44AEE0)
	void paint() override;

private:
	// FundCurve_drawGraph (44AFF0)
	void drawGraph(float probability, bool showAmount);

	FundRecord *_record;
	Picture *_picture;
	int _frameHeight = 16;
	int _stripTop = 0;
};

// The requests to the funds: the list, the amount and the chance (FundsDialog_ctor 448940, 482E98)
class FundsDialog : public Dialog {
public:
	FundsDialog();
	// FundsDialog_dtor (448B60): the goal ends with the dialog
	~FundsDialog() override;

	// the getter of 42E780 and Screen_show
	static void show();
	static FundsDialog *instance() { return _instance; }

	// FundsDialog_createButtons (448D30)
	void createButtons() override;
	// FundsDialog_onCommand (4499E0)
	void onCommand(Control *child, int code) override;
	// FundsDialog_close (4499A0)
	void onClose() override;

	ScrollList *list() const { return _list; }
	TextInput *input() const { return _input; }
	GroupTab *groups() const { return _groups; }
	AccountsScreen *accounts() const { return _accounts; }
	TextBox *probability() const { return _probability; }
	static int row() { return _row; }
	static int amount() { return _amount; }

private:
	// FundsDialog_fillRows (449FF0): the heading of the type and the rows of its funds
	void fillRows(int type);
	// FundsDialog_selectRow (449B10)
	void selectRow();
	// FundsDialog_confirm (449C60), FundsDialog_restoreAmountText (449DD0)
	void confirm();
	void restoreAmountText();
	// FundsDialog_showProbability (449E70)
	void showProbability();

	StripedList *_list = nullptr;
	VSlider *_slider = nullptr;
	AccountsScreen *_accounts = nullptr;
	GroupTab *_groups = nullptr;
	BevelBox *_bevel = nullptr;
	TextBox *_head = nullptr;
	FundRowText *_figures = nullptr;
	TextBox *_title = nullptr;
	TextBox *_text = nullptr;
	TextInput *_input = nullptr;
	TextBox *_probability = nullptr;
	TextBox *_editLabel = nullptr;
	TextBox *_expectLabel = nullptr;

	// dword_4831C8, 4831CC, 47F4F8: the fund, the amount and the type of the last request
	static int _row;
	static int _amount;
	static int _group;
	static FundsDialog *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
