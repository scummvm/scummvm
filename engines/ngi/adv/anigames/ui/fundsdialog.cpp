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

#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/goals.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/equipdialog.h"
#include "ngi/adv/anigames/ui/fundsdialog.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kBackground = 15710079,
	kBox = 15389611,
	kLabelColor = 16904,
	kBar = 4210752,
	kFrame = 7290624,
	kIdList = 2,
	kIdSlider = 3,
	kIdAccounts = 4,
	kIdGroups = 5,
	kIdInput = 11
};

// dword_471504: the account of a group tab
const int kTabAccounts[5] = { 2, 3, 4, 5, 6 };

// dword_47F4FC: the text of the heading of a type of the funds
const char *const kTypeKeys[6] = { nullptr, "fund_group_faml", "fund_group_corp", "fund_group_agnc", "fund_group_priv", "fund_group_gvrm" };

MapContext &map() {
	return *ui()->map();
}

FundRecords &records() {
	return *map()._game->_records;
}

}

int FundsDialog::_row = -1;
int FundsDialog::_amount = -1;
int FundsDialog::_group = 2;
FundsDialog *FundsDialog::_instance = nullptr;

// the name, the title and the description of the text fund_NN
void fundTexts(int index, Common::String &name, Common::String &title, Common::String &description) {
	TextLines parts;

	splitText(ui()->resources().getText(Common::String::format("fund_%02d", index + 1)), "|", parts);
	name = parts.size() > 0 ? parts[0] : Common::String();
	title = parts.size() > 1 ? parts[1] : Common::String();
	description = parts.size() > 2 ? parts[2] : Common::String();
}

// FundsDialog_createGroupTab (448590)
GroupTab::GroupTab(Control *parent, const Area &area) : ItemList(parent, area, nullptr) {
	setVertical(false);
	setRowSize(45);
	setStretch(false);

	for (int i = 0; i < 5; i++) {
		const AccountKind *kind = accountKind(i + 2);

		_tabs[i] = new ToggleButton(this, Area(0, 0, 21, 21), kind->_textKey, nullptr);
		_tabs[i]->setPicture(kind->_picture, 21);
	}
}

// GroupTab_paint (4486C0)
void GroupTab::paint() {
	Screen &screen = ui()->screen();

	screen.rectangle(kBackground, _area._left - 45, _area._top - 9, _area._right, _area._bottom + 7);
	ScrollList::paint();

	for (int i = 0; i < 5; i++) {
		const Area &a = _tabs[i]->area();

		if (!_tabs[i]->on())
			continue;

		int top = a._top - 3;
		int right = a._right + 2;
		int left = a._left - 3;
		int bottom = a._bottom - 2;

		screen.line(kFrame, left, top, right, top);
		screen.line(kFrame, left, bottom, right, bottom);
		screen.line(kFrame, left, top, left, bottom);
		screen.line(kFrame, right, top, right, bottom++);
		right++;
		top--;
		left--;
		screen.line(kFrame, left, top, right, top);
		screen.line(kFrame, left, bottom, right, bottom);
		screen.line(kFrame, left, top, left, bottom);
		screen.line(kFrame, right, top, right, bottom);
	}
}

// FundsDialog_selectGroupTab (448800)
void GroupTab::selectTab(int tab) {
	for (int i = 0; i < 5; i++)
		_tabs[i]->setState(i == tab);

	_dirty = true;
}

// FundRowText_ctor (44A840)
FundRowText::FundRowText(Control *parent, const Area &area) : TextBox(parent, area, nullptr) {
}

// FundRowText_paint (44A8B0)
void FundRowText::paint() {
	Screen &screen = ui()->screen();
	const FundRecord &record = records().record(_data);
	Resources &res = ui()->resources();

	TextBox::paint();

	const Common::String perYear = Common::String(" ") + res.getText("fund_per_year");
	Common::String lines[4];

	lines[0] = formatGrouped(record._amountMin);
	lines[1] = formatGrouped(record._amountMax);

	if (record._yearly) {
		lines[0] += perYear;
		lines[1] += perYear;
	}

	lines[2] = formatPeriod(record._waitDays / 30);

	const int months = record._payDays / 30;

	lines[3] = months >= 360 ? res.getText("fund_more_30") : formatPeriod(months);

	int y = _padTop + _area._top;

	for (int i = 0; i < 4; i++) {
		screen.text(_font, lines[i].c_str(), _area._right - _padRight - screen.textWidth(_font, lines[i].c_str()), y);
		y += _font->_info._height + _lineGap;
	}
}

// FundCurve_ctor (44AD50)
FundCurve::FundCurve(Control *parent, int index) : Label(parent, nullptr), _record(&records().record(index)) {
	Common::String name, title, description;

	_data = index;
	fundTexts(index, name, title, description);
	setText((Common::String("_") + name).c_str());
	_font = ui()->resources().getFont(1);
	_picture = ui()->resources().getImage(114);
}

// FundCurve_paint (44AEE0)
void FundCurve::paint() {
	Screen &screen = ui()->screen();
	float probability = 0;
	bool showAmount = false;

	if (_record->_state == 0) {
		probability = records().acceptProbability(_data, (_record->_amountMin + _record->_amountMax) / 2);
	} else if (_record->_state > 0 && _record->_state <= 3) {
		probability = records().acceptProbability(_data, _record->_amount);
		showAmount = true;
	}

	_picture->setOriginX(_area._left + 8);
	_stripTop = (_font->_info._height + 2 * _area._top) / 2;
	screen.pushClipY(_stripTop, _stripTop + _frameHeight - 1);
	_picture->setOriginY(_stripTop - _record->_state * _frameHeight);
	screen.putPicture(_picture);
	screen.popClipY();
	_font->_info._color = _color;
	screen.text(_font, _text.c_str(), _area._left + 30, _area._top + 8);
	drawGraph(probability, showAmount);
	Control::paint();
}

// FundCurve_drawGraph (44AFF0)
void FundCurve::drawGraph(float probability, bool showAmount) {
	Screen &screen = ui()->screen();
	const int bottom = _area._bottom - 6;
	const int left = _area._left + 30;
	const int right = _area._left + 134;
	const int top = _area._bottom - 16;

	screen.line(kBar, left, top, right, top);
	screen.line(kBar, left, bottom, right, bottom);
	screen.line(kBar, left, top, left, bottom);
	screen.line(kBar, right, top, right, bottom);
	screen.rectangle(kBar, left + 2, top + 2, (int)(probability * 100.0 + 0.5) + left + 2, bottom - 2);
	_font->_info._color = 0;
	screen.text(_font, "%", right + 4, (bottom + top - _font->_info._height) / 2 + 1);

	if (!showAmount)
		return;

	const int boxTop = bottom - 13;
	const int boxBottom = bottom + 3;

	screen.line(kBar, right + 38, boxTop, right + 138, boxTop);
	screen.line(kBar, right + 38, boxBottom, right + 138, boxBottom);
	screen.line(kBar, right + 38, boxTop, right + 38, boxBottom);
	screen.line(kBar, right + 138, boxTop, right + 138, boxBottom);

	const Common::String amount = formatGrouped(_record->_amount);

	_font->_info._color = kLabelColor;
	screen.text(_font, amount.c_str(), (right + 38 + right + 138 - screen.textWidth(_font, amount.c_str())) / 2, (boxTop + boxBottom - _font->_info._height) / 2 + 2);
}

// FundsDialog_ctor (448940)
FundsDialog::FundsDialog() : Dialog(Area(0, 0, 912, 590), "dt_fund", kHelp | kCenterFull | kFullScreen | kCancel) {
	ScenarioState &state = *map()._state;

	_helpText = "hlp_funds";

	if (state._running) {
		_amount = state._value32;
		_group = state._value40;
	} else {
		state.begin(Goals::kFunds);
	}

	_row = state._value28;
}

// FundsDialog_dtor (448B60)
FundsDialog::~FundsDialog() {
	delete _list;
	delete _slider;
	delete _accounts;
	delete _groups;
	delete _bevel;
	delete _head;
	delete _figures;
	delete _title;
	delete _text;
	delete _input;
	delete _probability;
	delete _editLabel;
	delete _expectLabel;
	map()._state->end();
}

// the getter of 42E780 and Screen_show
void FundsDialog::show() {
	if (!_instance)
		_instance = new FundsDialog();

	_instance->createButtons();
}

// FundsDialog_close (4499A0)
void FundsDialog::onClose() {
	ui()->app().host()->refreshAmbient();
	_instance = nullptr;
	delete this;
}

// FundsDialog_createButtons (448D30)
void FundsDialog::createButtons() {
	Dialog::createButtons();

	Resources &res = ui()->resources();
	const int left = _area._left;
	const int top = _area._top;

	_list = new StripedList(this, Area(left + 39, top + 88, left + 331, top + 528), nullptr);
	_list->setRowSize(40);
	_list->setKeys(true);
	_list->setWheel(true);
	_slider = new VSlider(this, Area(left + 330, top + 89, left, top + 529), nullptr);
	_slider->setRange(0, 17);
	_accounts = new AccountsScreen(this, Area(left + 372, top + 37, 0, 0));
	_accounts->setMode(_group);
	_accounts->setFlag(true);
	_groups = new GroupTab(this, Area(left + 85, top + 46, left + 349, top + 67));
	_bevel = new BevelBox(this, Area(left + 371, top + 170, left + 873, top + 528));
	_head = new TextBox(this, Area(left + 591, top + 184, left + 859, top + 211), nullptr);
	_head->setBackground(true, kBackground);
	_head->setAlign(2);
	_head->setVCenter(true);
	_head->setTextColor(0);
	_head->setFont(res.getFont(1));
	_head->setText(res.getText("fund_info_head").c_str());
	_figures = new FundRowText(this, Area(left + 591, top + 212, left + 859, top + 329));
	_figures->setMultiline(true);
	_figures->setLineGap(9);
	_figures->setPadding(16, 16, 16, 16);
	_figures->setBackground(true, kBox);
	_figures->setTextColor(0);
	_figures->setFont(res.getFont(3));
	_figures->addLine(res.getText("fund_info_text1"));
	_figures->addLine(res.getText("fund_info_text2"));
	_figures->addLine(res.getText("fund_info_text3"));
	_figures->addLine(res.getText("fund_info_text4"));
	_title = new TextBox(this, Area(left + 385, top + 348, left + 859, top + 375), nullptr);
	_title->setBackground(true, kBackground);
	_title->setAlign(2);
	_title->setVCenter(true);
	_title->setTextColor(0);
	_title->setFont(res.getFont(1));
	_text = new TextBox(this, Area(left + 385, top + 376, left + 859, top + 513), nullptr);
	_text->setMultiline(true);
	_text->setPadding(8, 8, 2, 0);
	_text->setBackground(true, kBox);
	_text->setTextColor(0);
	_text->setFont(res.getFont(3));
	_input = new TextInput(this, Area(left + 420, top + 215, left + 548, 0), nullptr, nullptr);
	_input->setAlign(2);
	_input->setNumeric(true);
	_input->setMaxLength(9);
	_input->setText(Common::String::format("%d", _amount).c_str());
	_probability = new TextBox(this, Area(left + 420, top + 280, left + 548, top + 308), nullptr);
	_probability->setVCenter(true);
	_probability->setAlign(2);
	_probability->setBackground(true, 0);
	_probability->setTextColor(0xFFFFFF);
	_editLabel = new TextBox(this, Area(left + 420, top + 195, 0, 0), "fund_edit_txt");
	_editLabel->setTextColor(0);
	_editLabel->setFont(res.getFont(1));
	_expectLabel = new TextBox(this, Area(left + 420, top + 260, 0, 0), "fund_expt_txt");
	_expectLabel->setTextColor(0);
	_expectLabel->setFont(res.getFont(1));
	records().setKindForIdle(_group);

	for (int type = 1; type <= 5; type++)
		fillRows(type);

	_slider->setValue(_list->selected() - _list->visibleCount() / 2);

	const int tab = _group - 2;

	_group = kTabAccounts[tab];
	_groups->selectTab(tab);
	_accounts->setMode(_group);
	_list->setDirty(true);
	records().setKindForIdle(_group);
	map()._state->_value40 = _group;
	showProbability();
	ui()->app().redrawMain();
	ui()->app().host()->hideAmbient(false);
}

// FundsDialog_fillRows (449FF0)
void FundsDialog::fillRows(int type) {
	Label *heading = new Label(_list, (ui()->resources().getText(kTypeKeys[type]) + " ^").c_str());

	heading->setFont(ui()->resources().getFont(1));
	heading->disable();

	for (int i = 0; i < FundRecords::kCount; i++) {
		if (records().record(i)._type != type)
			continue;

		new FundCurve(_list, i);

		if (_row == i)
			_list->select(_list->childCount() - 1);
	}
}

// FundsDialog_selectRow (449B10)
void FundsDialog::selectRow() {
	Common::String name, title, description;

	_row = _list->child(_list->selected())->data();
	_slider->setValue(_list->top());
	_slider->setDirty(true);

	if (_list->selected() == 1)
		_list->scrollTo(0);

	const FundRecord &record = records().record(_row);

	_figures->setData(_row);
	_figures->setDirty(true);
	fundTexts(_row, name, title, description);
	_title->setText(title.c_str());
	_text->setText(description.c_str());
	map()._state->_value32 = _amount;
	map()._state->_value28 = _row;

	if (record._state) {
		_input->disable();
		_input->setText(Common::String::format("%d", record._amount).c_str());
		map()._funds->resetPending();
	} else {
		_input->enable();
		_input->setText(Common::String::format("%d", _amount).c_str());
		map()._game->_goals->computeCosts(Goals::kFunds);
	}

	showProbability();
}

// FundsDialog_showProbability (449E70)
void FundsDialog::showProbability() {
	const int index = _list->child(_list->selected())->data();
	Common::String text;

	if (!records().record(index)._state) {
		int percent = (int)(records().acceptProbability(index, _amount) * 100.0 + 0.5);

		if (percent > 100)
			percent = 100;

		text = Common::String::format("%d%%", percent);
	}

	_probability->setText(text.c_str());
}

// FundsDialog_confirm (449C60)
void FundsDialog::confirm() {
	const int amount = atoi(_input->text().c_str());

	_input->setText(Common::String::format("%d", amount).c_str());
	_amount = amount;
	showProbability();
	map()._state->_value32 = _amount;
	map()._state->_value28 = _list->child(_list->selected())->data();
	map()._game->_goals->computeCosts(Goals::kFunds);
}

// FundsDialog_restoreAmountText (449DD0)
void FundsDialog::restoreAmountText() {
	_input->setText(Common::String::format("%d", _amount).c_str());
}

// FundsDialog_onCommand (4499E0)
void FundsDialog::onCommand(Control *child, int code) {
	switch (child->index()) {
	case kIdList:
		selectRow();
		break;

	case kIdSlider:
		_list->setTop(code);
		break;

	case kIdAccounts:
		map()._game->_goals->apply(Goals::kFunds);
		_input->disable();
		_list->setDirty(true);
		break;

	case kIdGroups:
		_group = kTabAccounts[code];
		_groups->selectTab(code);
		_accounts->setMode(_group);
		_list->setDirty(true);
		records().setKindForIdle(_group);
		map()._state->_value40 = _group;
		showProbability();
		break;

	case kIdInput:
		if (code)
			confirm();
		else
			restoreAmountText();

		break;

	default:
		Dialog::onCommand(child, code);
		break;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
