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
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/model/mapview.h"
#include "ngi/adv/anigames/resources.h"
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
	kIdDeals = 6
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
