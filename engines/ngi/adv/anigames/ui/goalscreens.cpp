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

#include "ngi/adv/anigames/model/dealtable.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/goals.h"
#include "ngi/adv/anigames/model/equipeditor.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/mapview.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/dealdialog.h"
#include "ngi/adv/anigames/ui/equipdialog.h"
#include "ngi/adv/anigames/ui/fundsdialog.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kBackground = 15710079,
	kLabelColor = 16904,
	kShortColor = 38912,
	kShadow = 65303,
	kIdApply = 0,
	kIdStop = 1,
	kIdAccounts = 3,
	kIdDeals = 6,
	kIdList = 5,
	kIdSlider = 6,
	kBar = 4210752
};

MapContext &map() {
	return *ui()->map();
}

}

ScenarioDialog *ScenarioDialog::_instances[kKinds];

// FundsView_ctor (43BD10)
FundsView::FundsView(Control *parent, const Area &area, const char *tooltipKey, int image) : FramedButton(parent, area, tooltipKey, nullptr) {
	_picture = ui()->resources().getImage(image);
	_frameHeight = 31;
	_highlight = kBackground;
}

// the code at 43BE20
void FundsView::drawFace(int left, int top, int right, int bottom) {
	Screen &screen = ui()->screen();

	_picture->setOriginX(left + 8);
	_stripTop = top + 4;
	screen.pushClipY(_stripTop, _stripTop + _frameHeight - 1);
	_picture->setOriginY(_stripTop - state() * _frameHeight);
	screen.putPicture(_picture);
	screen.popClipY();
}

// AccountsScreen_ctor (43BFC0)
AccountsScreen::AccountsScreen(Control *parent, const Area &area) : Control(parent, area) {
	map()._funds->addObserver(this);
	Resources &res = ui()->resources();

	_area._right = _area._left + 500;
	_area._bottom = _area._top + 130;
	_common = res.getText("txt_comn_acnt");
	_account = res.getText("txt_defn_acnt");
	_bill = res.getText("txt_bill_acnt");
	_sell = res.getText("txt_sell_acnt");
	_year = res.getText("txt_year_acnt");
	_now = res.getText("txt_now_col");
	_analysis = res.getText("txt_anl_col");
	_font = res.getFont(1);
	_accept = new FundsView(this, Area(_area._right - 153, _area._top + 80, _area._right - 91, _area._top + 118), "tt_accept_btn", 111);
	_stop = new FundsView(this, Area(_area._right - 78, _area._top + 80, _area._right - 16, _area._top + 118), "tt_stop_btn", 112);
}

AccountsScreen::~AccountsScreen() {
	map()._funds->removeObserver(this);
	delete _accept;
	delete _stop;
}

// AccountsScreen_draw (43C900)
void AccountsScreen::drawLine(const Common::String &label, int value, int extra, bool short_, int y) {
	Screen &screen = ui()->screen();
	const Common::String text = value == -1 ? Common::String() : formatGrouped(value);
	const int x = _area._right - screen.textWidth(_font, text.c_str()) - 184;

	_font->_info._color = kLabelColor;
	screen.text(_font, label.c_str(), _area._left + 22, y);
	_font->_info._color = short_ ? kShortColor : kLabelColor;
	_font->_shadowColor = kShadow;

	uint32 color = _font->_info._color;

	_font->_info._color = _font->_shadowColor;
	screen.text(_font, text.c_str(), x + _font->_shadowOffset, y + _font->_shadowOffset);
	_font->_info._color = color;
	screen.text(_font, text.c_str(), x, y);

	if (extra == -1)
		return;

	const Common::String second = value == -1 ? Common::String() : formatGrouped(extra);
	const int x2 = _area._right - screen.textWidth(_font, second.c_str()) - 50;

	_font->_info._color = kLabelColor;
	color = _font->_info._color;
	_font->_info._color = _font->_shadowColor;
	screen.text(_font, second.c_str(), x2 + _font->_shadowOffset, y + _font->_shadowOffset);
	_font->_info._color = color;
	screen.text(_font, second.c_str(), x2, y);
}

// AccountsScreen_onEvent (43C600)
void AccountsScreen::paint() {
	Screen &screen = ui()->screen();
	Funds &funds = *map()._funds;

	screen.rectangle(kBackground, _area._left, _area._top, _area._right, _area._bottom);
	screen.setScan(true);
	screen.line(0, _area._left + 11, _area._top + 23, _area._right - 11, _area._top + 23);
	screen.line(0, _area._left + 11, _area._top + 67, _area._right - 11, _area._top + 67);
	screen.line(0, _area._left + 210, _area._top + 3, _area._left + 210, _area._bottom - 3);
	screen.line(0, _area._left + 330, _area._top + 3, _area._left + 330, _area._bottom - 3);

	Funds::PayRequest request;

	request._account = _mode;
	request._kind = _row;
	request._fromCommon = _flag;
	funds.canPay(request);

	const int step = _font->_info._height + 9;
	const int y1 = _area._top + 30;
	const int y2 = y1 + step;
	const int y3 = y2 + step + 4;
	const int y4 = y3 + step;
	const int y5 = y4 + step;

	drawLine(_common, funds.get(Funds::kCommon), request._common, request._commonShort != 0, y1);
	drawLine(_account, _mode == 1 ? -1 : funds.get(_mode), request._own, request._ownShort != 0, y2);
	drawLine(_bill, funds.get(Funds::kPendingOnce), -1, false, y3);
	drawLine(_year, funds.get(Funds::kPendingUnit), -1, false, y4);
	drawLine(_sell, funds.get(Funds::kPendingYear), -1, false, y5);

	const int nowWidth = screen.textWidth(_font, _now.c_str());
	const int analysisWidth = screen.textWidth(_font, _analysis.c_str());

	_font->_info._color = kLabelColor;
	screen.text(_font, _now.c_str(), _area._right - nowWidth - 184, _area._top - step + 26);
	screen.text(_font, _analysis.c_str(), _area._right - analysisWidth - 50, _area._top - step + 26);
	screen.setScan(false);
	Control::paint();
}

// AccountsScreen_onAccept (43CA90)
void AccountsScreen::onCommand(Control *child, int code) {
	if (child->index() == kIdApply || child->index() == kIdStop) {
		Funds::PayRequest request;

		ui()->playSound(17, true);
		request._account = _mode;
		request._kind = _row;
		request._fromCommon = _flag;
		map()._funds->pay(request);
	}

	notifyParent(child->index());
}

// AccountsScreen_refresh (43CA70) and AccountsScreen_layout (43CB60)
void AccountsScreen::refresh() {
	Goals &goals = *map()._game->_goals;
	ScenarioState &state = *map()._state;
	Funds &funds = *map()._funds;
	Funds::PayRequest request;
	bool enabled = true;

	_dirty = true;
	request._account = _mode;
	request._kind = _row;
	request._fromCommon = _flag;
	funds.canPay(request);

	if (request._commonShort)
		enabled = false;

	if (!funds.get(Funds::kPendingOnce) && !funds.get(Funds::kPendingUnit) && !funds.get(Funds::kPendingYear))
		enabled = false;

	if (state._running && !goals.canStart(state._id))
		enabled = false;

	_accept->setEnabled(enabled);
	_stop->setEnabled(state._running && goals.isRunning(state._id));
}

// AccountsScreen_setMode (43CCC0)
void AccountsScreen::setMode(int mode) {
	_mode = mode;

	if (mode == 1)
		_flag = true;

	refresh();
}

// AccountsScreen_setRow (43CCF0)
void AccountsScreen::setRow(int row) {
	_row = row;
	refresh();
}

ScenarioDialog::ScenarioDialog(int kind) : Dialog(Area(0, 0, 560, 480), nullptr, kCancel | kCenter | kHelp | kMinimize), _kind(kind) {
	_helpText = Common::String("hlp_") + map()._table->find(kind)->_name;

	if (!map()._state->_running)
		map()._state->begin(kind);
}

// ScenarioDialog_dtor (42C710)
ScenarioDialog::~ScenarioDialog() {
	delete _accounts;
	_accounts = nullptr;
	delete _tip;
	_tip = nullptr;

	if (!_handled)
		map()._state->end();
}

Goals &ScenarioDialog::goals() const {
	return *map()._game->_goals;
}

// Goal_select (42D080)
void ScenarioDialog::select(int kind) {
	if (kind < 0 || kind >= kKinds) {
		warning("AniGames: no dialog for the goal %d", kind);
		return;
	}

	if (!_instances[kind]) {
		switch (kind) {
		case Goals::kEducation:
		case Goals::kEmployment:
			_instances[kind] = new GoalScreenWide(kind);
			break;

		case Goals::kEvidenceClose:
			_instances[kind] = new EvidenceDialog();
			break;

		case Goals::kPatrol:
			_instances[kind] = new PatrolDialog();
			break;

		case Goals::kNursery:
			_instances[kind] = new NurseryDialog();
			break;

		case Goals::kReserve:
			_instances[kind] = new ReserveDialog();
			break;

		case Goals::kParkRestore:
		case Goals::kParkGrant:
		case Goals::kEvidence:
		case Goals::kFeedSoy:
		case Goals::kFeedSalt:
		case Goals::kFeedRoe:
		case Goals::kFeedMusk:
		case Goals::kFireTeam:
		case Goals::kFirePrepare:
		case Goals::kFireBreak:
		case Goals::kGeneral:
		case Goals::kEcoVillage:
			_instances[kind] = new ProblemDialog(kind);
			break;

		case Deals::kPrivate:
		case Deals::kCorporate:
			DealDialog::show(kind);
			return;

		case Goals::kFunds:
			FundsDialog::show();
			return;

		default:
			warning("STUB/untested: Goal_select (42D080) %d", kind);
			return;
		}
	}

	_instances[kind]->createButtons();
}

// ScenarioDialog_onShow (42C7F0)
void ScenarioDialog::createButtons() {
	Dialog::createButtons();

	Resources &res = ui()->resources();

	_accounts = new AccountsScreen(this, Area(_area._left + 30, _area._top + 24, 0, 0));
	_accounts->setMode(map()._table->find(map()._state->_id)->_account);

	_tip = new TextBox(this, Area(_area._left + 30, _minimize->area()._top + 1, _minimize->area()._left - 16, _minimize->area()._bottom - 1), nullptr);
	_tip->setVCenter(true);
	_tip->setBackground(true, kBackground);
	_tip->setTextColor(kLabelColor);
	_tip->setFont(res.getFont(1));
	_tip->setPadding(8, 0, 0, 0);
	setTitle();
	goals().computeCosts(_kind);
	_accounts->refresh();
	_tip->setText(goals().tipText(_kind).c_str());

	if (goals().isAvailable(_kind))
		_minimize->enable();
	else
		_minimize->disable();

	ui()->app().redrawMain();
}

// ScenarioDialog_onCommand (42CA70)
void ScenarioDialog::onCommand(Control *child, int code) {
	if (child->index() != kIdAccounts) {
		Dialog::onCommand(child, code);
		return;
	}

	if (code == kIdApply)
		goals().apply(_kind);
	else if (code == kIdStop)
		goals().cancel(_kind);

	goals().computeCosts(_kind);
	_accounts->refresh();
	refreshText();
	updateNext();
	ui()->app().redrawMain();
}

// the code at 42EC90
void ScenarioDialog::onClose() {
	_instances[_kind] = nullptr;
	delete this;
}

// ScenarioDialog_markHandled (42CB20)
void ScenarioDialog::onMinimize() {
	_handled = true;
	close();
}

// ScenarioDialog_setTitle (42CBD0)
void ScenarioDialog::setTitle() {
	const Common::String key = Common::String("desc_") + map()._table->find(_kind)->_name;

	setText(ui()->resources().getText(key).c_str());
}

// ScenarioDialog_refreshText (42CB30)
void ScenarioDialog::refreshText() {
	_tip->setText(goals().tipText(_kind).c_str());
}

// ScenarioDialog_updateNext (42CD50)
void ScenarioDialog::updateNext() {
	if (goals().isAvailable(_kind))
		_minimize->enable();
	else
		_minimize->disable();
}

// ScenarioDialog_firstStep (42CD20)
void ScenarioDialog::firstStep() {
	goals().computeCosts(_kind);
	_accounts->refresh();
}

// ProblemDialog_ctor (42F3C0)
ProblemDialog::ProblemDialog(int kind) : ScenarioDialog(kind) {
}

// ProblemDialog_dtor (42F400)
ProblemDialog::~ProblemDialog() {
	delete _text;
	_text = nullptr;
}

// EquipListScreen_layout (42F470)
void ProblemDialog::createButtons() {
	ScenarioDialog::createButtons();

	_text = new TextBox(this, Area(_area._left + 30, _area._top + 180, _area._right - 30, _area._top + 340), nullptr);
	_text->setMultiline(true);
	_text->setFont(ui()->resources().getFont(3));
	_text->setTextColor(0);
	_text->setText(ui()->resources().getText(Common::String("short_") + map()._table->find(_kind)->_name).c_str());
}

// GoalScreenWide_ctor (4311E0)
GoalScreenWide::GoalScreenWide(int kind) : ProblemDialog(kind), _listTop(kind == Goals::kEmployment ? 60 : 0) {
}

// GoalScreenWide_dtor (431230)
GoalScreenWide::~GoalScreenWide() {
	delete _list;
	_list = nullptr;
}

// GoalScreenWide_layout (4312A0)
void GoalScreenWide::createButtons() {
	ProblemDialog::createButtons();

	const int top = _area._top + _listTop;

	_list = new ItemList(this, Area(_area._left + 30, top + 260, _area._right - 30, top + 460), nullptr);
	_list->setRowSize(30);
	drawDesc();
}

// GoalScreenWide_drawDesc (431360)
void GoalScreenWide::drawDesc() {
	DealTable &table = *map()._table;
	const bool poachers = goals().selectedVillages() != 0;
	int index = table.indexOf(_kind) + 1;

	_list->clear();

	while (index < DealTable::kCount && table.get(index)._objectFlag) {
		const DealInfo &deal = table.get(index);
		CheckBox *box = new CheckBox(_list, Area(), nullptr, nullptr);

		box->setText(ui()->resources().getText(Common::String("desc_") + deal._name).c_str());
		box->setData(deal._objectFlag);
		box->setState((deal._objectFlag & map()._state->_value20) != 0);
		box->setEnabled(!poachers);
		index++;
	}

	_list->setDirty(true);
}

// GoalScreenWide_onEvent (4315B0)
void GoalScreenWide::onCommand(Control *child, int code) {
	if (child->index() == kIdAccounts) {
		ScenarioDialog::onCommand(child, code);
		drawDesc();
	} else if (child->index() == kIdDeals) {
		CheckBox *box = static_cast<CheckBox *>(child->child(code));

		// crash guard: the row is not there
		if (!box)
			return;

		if (box->on())
			map()._state->_value20 |= box->data();
		else
			map()._state->_value20 &= ~box->data();

		updateNext();
	} else {
		ScenarioDialog::onCommand(child, code);
	}
}

int PatrolDialog::_selected = 0;
int NurseryDialog::_selected = 0;

// the strip of the state: the frame is drawn at the left edge and clipped to its height
void ObjectRow::drawStrip(int top, int frame) {
	Screen &screen = ui()->screen();

	_strip->setOriginX(_area._left + 8);
	_stripTop = top;
	screen.pushClipY(top, top + _frameHeight - 1);
	_strip->setOriginY(top - frame * _frameHeight);
	screen.putPicture(_strip);
	screen.popClipY();
}

ObjectRow::ObjectRow(Control *parent, int index, int image) : Label(parent, nullptr), _object(map()._objects->at(index)) {
	_data = index;
	_font = ui()->resources().getFont(1);
	_strip = ui()->resources().getImage(image);
}

// EquipItemView_ctor (42FAB0)
EquipItemView::EquipItemView(Control *parent, int index) : ObjectRow(parent, index, 106) {
	Resources &res = ui()->resources();

	_effect = res.getText("poa_lbi_eff");
	_cost = res.getText("poa_lbi_cost");
	_none = res.getText("poa_lbi_none");
	_button = new ImageButton(this, Area(0, 0, 37, 35), "tt_poa_equip", nullptr);
	_button->setPicture(105, 31);
}

EquipItemView::~EquipItemView() {
	delete _button;
}

// EquipItemView_draw (42FE50)
void EquipItemView::paint() {
	const bool running = (_object->_flags & MapObject::kRunning) != 0;

	drawStrip(_area._top + 8, running ? 0 : 1);

	if (running)
		drawInfo();
	else
		drawText();

	Control::paint();
}

// the code at 4301C0
void EquipItemView::onShow() {
	if (_object->_flags & MapObject::kRunning) {
		_button->enable();
		_button->show();
	}
}

// the code at 4301F0
void EquipItemView::onHide() {
	_button->disable();
	_button->hide();
}

// GoalScreen_onSelect (430170)
void EquipItemView::onCommand(Control *child, int code) {
	if (child->index() != 0)
		return;

	map()._game->_editor->reset(_data);
	EquipDialog::show();
	static_cast<PickerDialog *>(_parent->parent())->setChanged();
}

// GoalScreen28_drawInfo (42FF00)
void EquipItemView::drawInfo() {
	Screen &screen = ui()->screen();
	const int fontH = _font->_info._height;
	const int left = _area._left + 31;

	_font->_info._color = _color;
	screen.text(_font, _object->_name.c_str(), left, _area._top + 8);

	const int bottom = _area._bottom - fontH - 10;
	const int top = _area._bottom - fontH - 18;
	const int right = _area._right - 94;
	const int start = _area._right - 278;
	const double width = _object->efficiency() * 180.0;

	screen.line(kBar, start, top, right, top);
	screen.line(kBar, start, bottom, right, bottom);
	screen.line(kBar, start, top, start, bottom);
	screen.line(kBar, right, top, right, bottom);
	screen.rectangle(kBar, start + 2, top + 2, (int)(width + 0.5) + start + 2, bottom - 2);

	const Common::String cost = formatGrouped(_object->_equip->yearCost());
	const int y = _area._bottom - fontH - 3;

	_font->_info._color = kLabelColor;
	_font->_shadowColor = kShadow;

	const uint color = _font->_info._color;

	_font->_info._color = _font->_shadowColor;
	screen.text(_font, cost.c_str(), start + _font->_shadowOffset, y + _font->_shadowOffset);
	_font->_info._color = color;
	screen.text(_font, cost.c_str(), start, y);
	_font->_info._color = kLabelColor;
	screen.text(_font, _effect.c_str(), left, y - fontH - 6);
	screen.text(_font, _cost.c_str(), left, y);
	_button->move(_area._right - 46, _area._top + 8);
	_button->enable();
	_button->show();
}

// GoalScreen28_drawText (4300F0)
void EquipItemView::drawText() {
	Screen &screen = ui()->screen();

	_font->_info._color = _color;
	screen.text(_font, _object->_name.c_str(), _area._left + 31, _area._top + 8);
	_font->_info._color = kLabelColor;
	screen.text(_font, _none.c_str(), _area._left + 31, _area._bottom - 2 * _font->_info._height - 9);
	_button->disable();
	_button->hide();
}

// ObjectPicker_ctor (430910)
ObjectPicker::ObjectPicker(Control *parent, int index) : ObjectRow(parent, index, 106) {
}

// ObjectPicker_drawReserve (430A90)
void ObjectPicker::paint() {
	Screen &screen = ui()->screen();
	const bool running = (_object->_flags & MapObject::kRunning) != 0;
	const int span = _area._bottom + _area._top - _frameHeight;

	drawStrip(span / 2 + 1, running ? 0 : 1);

	const int y = (_area._bottom + _area._top - _font->_info._height) / 2;

	_font->_info._color = _color;
	screen.text(_font, _object->_name.c_str(), _area._left + 31, y + 1);

	const Common::String state = ui()->resources().getText(running ? "rsv_on" : "rsv_off");

	screen.text(_font, state.c_str(), _area._right - screen.textWidth(_font, state.c_str()) - 31, y);
	Control::paint();
}

// ObjectPicker2_ctor (430E70)
ReservePicker::ReservePicker(Control *parent, int index) : ObjectRow(parent, index, 113) {
}

// ObjectPicker2_drawReserve (430FF0)
void ReservePicker::paint() {
	Screen &screen = ui()->screen();
	const uint32 flags = _object->_flags;
	int frame = 0;

	if (!(flags & MapObject::kRunning))
		frame = 2 - ((flags & MapObject::kSelected) != 0);

	drawStrip((_area._bottom + _area._top - 16) / 2 + 2, frame);

	const int y = (_area._top + _area._bottom - _font->_info._height) / 2 + 2;

	_font->_info._color = 0;
	screen.text(_font, _object->_name.c_str(), _area._left + 30, y);

	const char *key = "rsv_off";

	if (flags & MapObject::kRunning)
		key = "rsv_on";
	else if (flags & MapObject::kSelected)
		key = "rsv_sel";

	const Common::String state = ui()->resources().getText(key);

	screen.text(_font, state.c_str(), _area._right - screen.textWidth(_font, state.c_str()) - 8, y);

	if (!(flags & MapObject::kRunning)) {
		const Common::String price = formatGrouped(_object->_cost);
		const int x = _area._right - screen.textWidth(_font, price.c_str()) - 186;

		_font->_info._color = kLabelColor;
		_font->_shadowColor = kShadow;
		_font->_info._color = _font->_shadowColor;
		screen.text(_font, price.c_str(), x + _font->_shadowOffset, y + 1 + _font->_shadowOffset);
		_font->_info._color = kLabelColor;
		screen.text(_font, price.c_str(), x, y + 1);
	}

	Control::paint();
}

PickerDialog::PickerDialog(int kind) : ScenarioDialog(kind) {
}

PickerDialog::~PickerDialog() {
	delete _list;
	_list = nullptr;
	delete _slider;
	_slider = nullptr;
}

// the list, the slider and the rows of the objects of a type
void PickerDialog::createList(int rowSize, int type, int selected) {
	_list = new StripedList(this, Area(_area._left + 30, _area._top + 170, _area._right - 48, _area._top + 412), nullptr);
	_list->setRowSize(rowSize);
	_list->setKeys(true);
	_list->setWheel(true);
	_slider = new VSlider(this, Area(_area._right - 49, _area._top + 170, 0, _area._top + 413), nullptr);

	MapObjects &objects = *map()._objects;

	for (uint i = 0; i < objects.size(); i++) {
		if (objects.at(i)->_type == type)
			addRow(i);
	}

	const int rest = _list->childCount() - _list->visibleCount();

	_slider->setRange(0, MAX(rest, 0));
	_slider->setDirty(true);
	_list->select(selected);
}

// GoalScreen_confirmSelection (430840)
void PickerDialog::tick() {
	if (_changed) {
		MapContext &m = map();
		Control *row = _list->child(_list->selected());

		m._query->clearSelection();

		// crash guard: no row is selected
		if (row) {
			MapObject *object = m._objects->at(row->data());
			const bool running = (object->_flags & MapObject::kRunning) != 0;

			object->setFlags(MapObject::kSelected);
			m._state->_flag24 = !running;

			if (running) {
				m._grid->clearMarks();
				object->setCellFlags(kCellMarked);
			}
		}

		firstStep();
		refreshText();
		updateNext();
		_changed = false;
		ui()->app().redrawMain();
	}

	ScenarioDialog::tick();
}

// GoalScreen1_onEvent (42FA10), GoalScreen27_onEvent (4307C0)
void PickerDialog::onCommand(Control *child, int code) {
	switch (child->index()) {
	case kIdAccounts:
		ScenarioDialog::onCommand(child, code);
		_changed = true;
		break;

	case kIdList:
		selectedRow() = code;
		_slider->setValue(_list->top());
		_changed = true;
		break;

	case kIdSlider:
		_list->setTop(code);
		break;

	default:
		ScenarioDialog::onCommand(child, code);
		break;
	}
}

// GoalScreen1_ctor (42F680)
PatrolDialog::PatrolDialog() : PickerDialog(Goals::kPatrol) {
	if (map()._state->_running) {
		MapObjects &objects = *map()._objects;
		int count = 0;
		int found = -1;

		for (uint i = 0; i < objects.size() && found < 0; i++) {
			const MapObject *object = objects.at(i);

			if (object->_type != MapObject::kPatrol)
				continue;

			if (object->_flags & MapObject::kSelected)
				found = count;
			else
				count++;
		}

		if (found != -1)
			_selected = found;
	}
}

// GoalScreen1_layout (42F7F0)
void PatrolDialog::createButtons() {
	ScenarioDialog::createButtons();
	createList(60, MapObject::kPatrol, _selected);
	_accounts->setRow(2);
}

void PatrolDialog::addRow(int index) {
	new EquipItemView(_list, index);
	map()._objects->at(index)->_equip->recalc();
}

// GoalScreen27_ctor (4304D0)
NurseryDialog::NurseryDialog() : PickerDialog(Goals::kNursery) {
}

// GoalScreen27_layout (4305B0)
void NurseryDialog::createButtons() {
	ScenarioDialog::createButtons();
	createList(48, MapObject::kNursery, _selected);
}

void NurseryDialog::addRow(int index) {
	new ObjectPicker(_list, index);
}

// GoalScreen28_ctor (430BD0)
ReserveDialog::ReserveDialog() : ScenarioDialog(Goals::kReserve) {
}

// GoalScreen28_dtor (430C10)
ReserveDialog::~ReserveDialog() {
	delete _list;
	_list = nullptr;
}

// GoalScreen28_layout (430C80)
void ReserveDialog::createButtons() {
	ScenarioDialog::createButtons();
	_list = new ItemList(this, Area(_area._left + 27, _area._top + 185, _area._right - 28, _area._top + 400), nullptr);
	_list->setStriped(true);
	_list->setRowSize(30);
	_list->disable();

	MapObjects &objects = *map()._objects;

	for (uint i = 0; i < objects.size(); i++) {
		if (objects.at(i)->_type == MapObject::kReserve)
			new ReservePicker(_list, i);
	}
}

// GoalScreen16_ctor (430410)
EvidenceDialog::EvidenceDialog() : ProblemDialog(Goals::kEvidenceClose) {
}

// GoalScreen16_openEquip (430470)
void EvidenceDialog::createButtons() {
	ProblemDialog::createButtons();

	if (!goals().evidenceVillages())
		_minimize->disable();
}

} // End of namespace AniGames

} // End of namespace NGI
