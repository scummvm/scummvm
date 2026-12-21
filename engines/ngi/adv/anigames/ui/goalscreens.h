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

#ifndef NGI_ANIGAMES_UI_GOALSCREENS_H
#define NGI_ANIGAMES_UI_GOALSCREENS_H

#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/list.h"

namespace NGI {

namespace AniGames {

class Goals;
class MapObject;
struct Picture;

// The button of the accounts view: a picture strip of 31 pixels a frame (FundsView_ctor 43BD10)
class FundsView : public FramedButton {
public:
	FundsView(Control *parent, const Area &area, const char *tooltipKey, int image);

	// slot 20, the code at 43BE20
	void drawFace(int left, int top, int right, int bottom) override;
};

// The accounts of the goal with the buttons to start and to stop it (AccountsScreen_ctor 43BFC0)
class AccountsScreen : public Control, public Funds::Observer {
public:
	AccountsScreen(Control *parent, const Area &area);
	// the code at 43C4A0: the two buttons go
	~AccountsScreen() override;

	// AccountsScreen_onEvent (43C600), the paint of the view
	void paint() override;
	// AccountsScreen_onAccept (43CA90): the buttons pay and report the goal
	void onCommand(Control *child, int code) override;

	// AccountsScreen_refresh (43CA70): the buttons that fit the funds, AccountsScreen_layout (43CB60)
	void refresh();
	void onFundsChanged(const Funds *funds) override { refresh(); }
	// AccountsScreen_setMode (43CCC0), AccountsScreen_setRow (43CCF0), AccountsScreen_setFlag (43CD10)
	void setMode(int mode);
	void setRow(int row);
	void setFlag(bool flag) { _flag = flag; }

private:
	// AccountsScreen_draw (43C900): a line of the table
	void drawLine(const Common::String &label, int value, int extra, bool short_, int y);

	Common::String _common;
	Common::String _account;
	Common::String _bill;
	Common::String _sell;
	Common::String _year;
	Common::String _now;
	Common::String _analysis;
	FundsView *_accept;
	FundsView *_stop;
	int _mode = 0;
	int _row = 0;
	bool _flag = false;
};

// The dialog of a goal of the map (ScenarioDialog_ctor 42C540, the objects 482EA4 to 482EE8)
class ScenarioDialog : public Dialog {
public:
	enum {
		kKinds = 40
	};

	explicit ScenarioDialog(int kind);
	// ScenarioDialog_dtor (42C710): the goal ends unless the player went to the map with it
	~ScenarioDialog() override;

	// Goal_select (42D080): the dialog of the kind opens
	static void select(int kind);
	static ScenarioDialog *instance(int kind) { return _instances[kind]; }

	// ScenarioDialog_onShow (42C7F0)
	void createButtons() override;
	// ScenarioDialog_onCommand (42CA70)
	void onCommand(Control *child, int code) override;
	// the code at 42EC90: the singleton of the kind goes
	void onClose() override;
	// ScenarioDialog_markHandled (42CB20): the minimize button leaves the goal running
	void onMinimize() override;

	int kind() const { return _kind; }
	AccountsScreen *accounts() const { return _accounts; }
	TextBox *tip() const { return _tip; }

protected:
	// ScenarioDialog_setTitle (42CBD0), _refreshText (42CB30), _updateNext (42CD50)
	void setTitle();
	void refreshText();
	void updateNext();
	// ScenarioDialog_firstStep (42CD20)
	void firstStep();

	Goals &goals() const;

	int _kind;
	bool _handled = false;
	AccountsScreen *_accounts = nullptr;
	TextBox *_tip = nullptr;

private:
	static ScenarioDialog *_instances[kKinds];
};

// The goals with a short text under the accounts (ProblemDialog_ctor 42F3C0)
class ProblemDialog : public ScenarioDialog {
public:
	explicit ProblemDialog(int kind);
	~ProblemDialog() override;

	// EquipListScreen_layout (42F470)
	void createButtons() override;

protected:
	TextBox *_text = nullptr;
};

// The goals with the deals to tick (GoalScreenWide_ctor 4311E0)
class GoalScreenWide : public ProblemDialog {
public:
	explicit GoalScreenWide(int kind);
	~GoalScreenWide() override;

	// GoalScreenWide_layout (4312A0)
	void createButtons() override;
	// GoalScreenWide_onEvent (4315B0)
	void onCommand(Control *child, int code) override;

private:
	// GoalScreenWide_drawDesc (431360)
	void drawDesc();

	ItemList *_list = nullptr;
	int _listTop;
};

// A row of an object: the strip of its state and the name (EquipItemView_ctor 42FAB0)
class ObjectRow : public Label {
public:
	ObjectRow(Control *parent, int index, int image);

	int object() const { return _data; }

protected:
	// the strip of the state: the frame is drawn at the left edge and clipped to its height
	void drawStrip(int top, int frame);

	MapObject *_object;
	Picture *_strip;
	int _frameHeight = 16;
	int _stripTop = 0;
};

// A patrol with its equipment and the button of the equipment dialog (EquipItemView_ctor 42FAB0)
class EquipItemView : public ObjectRow {
public:
	EquipItemView(Control *parent, int index);
	// the code at 42FD60: the button goes
	~EquipItemView() override;

	// EquipItemView_draw (42FE50)
	void paint() override;
	// the code at 4301C0 and 4301F0: the button follows the row
	void onShow() override;
	void onHide() override;
	// GoalScreen_onSelect (430170): the button opens the equipment of the patrol
	void onCommand(Control *child, int code) override;

private:
	// GoalScreen28_drawInfo (42FF00), GoalScreen28_drawText (4300F0)
	void drawInfo();
	void drawText();

	Common::String _effect;
	Common::String _cost;
	Common::String _none;
	ImageButton *_button;
};

// A nursery with its state (ObjectPicker_ctor 430910)
class ObjectPicker : public ObjectRow {
public:
	ObjectPicker(Control *parent, int index);

	// ObjectPicker_drawReserve (430A90)
	void paint() override;
};

// A reserve with its state and its price (ObjectPicker2_ctor 430E70)
class ReservePicker : public ObjectRow {
public:
	ReservePicker(Control *parent, int index);

	// ObjectPicker2_drawReserve (430FF0)
	void paint() override;
};

// The dialogs of a list of objects and a slider: the selected row is the object of the goal
class PickerDialog : public ScenarioDialog {
public:
	explicit PickerDialog(int kind);
	~PickerDialog() override;

	// GoalScreen_confirmSelection (430840): the selected row becomes the selection of the map
	void tick() override;
	// GoalScreen1_onEvent (42FA10), GoalScreen27_onEvent (4307C0)
	void onCommand(Control *child, int code) override;

	void setChanged() { _changed = true; }

protected:
	// the list, the slider and the rows of the objects of a type
	void createList(int rowSize, int type, int selected);

	virtual void addRow(int index) = 0;
	virtual int &selectedRow() = 0;

	StripedList *_list = nullptr;
	VSlider *_slider = nullptr;
	bool _changed = false;
};

// The patrols and their equipment (GoalScreen1_ctor 42F680)
class PatrolDialog : public PickerDialog {
public:
	PatrolDialog();

	// GoalScreen1_layout (42F7F0)
	void createButtons() override;

protected:
	void addRow(int index) override;
	int &selectedRow() override { return _selected; }

private:
	static int _selected;
};

// The nurseries (GoalScreen27_ctor 4304D0)
class NurseryDialog : public PickerDialog {
public:
	NurseryDialog();

	// GoalScreen27_layout (4305B0)
	void createButtons() override;

protected:
	void addRow(int index) override;
	int &selectedRow() override { return _selected; }

private:
	static int _selected;
};

// The reserves, a list that only shows them (GoalScreen28_ctor 430BD0)
class ReserveDialog : public ScenarioDialog {
public:
	ReserveDialog();
	~ReserveDialog() override;

	// GoalScreen28_layout (430C80)
	void createButtons() override;

private:
	ItemList *_list = nullptr;
};

// The nursery of the evidence (GoalScreen16_openEquip 430470)
class EvidenceDialog : public ProblemDialog {
public:
	EvidenceDialog();

	void createButtons() override;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
