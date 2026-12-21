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
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/listmenu.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kTitleColor = 41730,
	kTitleFill = 14801569,
	kRowLine = 15452323,
	kRowLight = 16773077,
	kHover = 16632467,
	kPanel = 16769471,
	kBody = 16771271,
	kEdge = 8421504,
	kClick = 16
};

// off_46ECD8: the levels of a new game
const struct {
	const char *_textKey;
	int _level;
} kLevels[] = {
	{ "level_easy", 0 },
	{ "level_med", 1 },
	{ "level_hard", 2 }
};

}

GoalsScreen *GoalsScreen::_instance = nullptr;
DealsScreen *DealsScreen::_instance = nullptr;
DifficultyMenu *DifficultyMenu::_instance = nullptr;
FeedbackScreen *FeedbackScreen::_instance = nullptr;

// ListMenu_ctor (42B740)
ListMenu::ListMenu(const Area &area) : Widget(nullptr, area, nullptr, nullptr, false) {
	_capLeft = ui()->resources().getImage(52);
	_capRight = ui()->resources().getImage(53);

	if (ui()->gameClock())
		ui()->gameClock()->pause();

	ui()->frames().add(this, true);
	ui()->dispatcher().setCapture(this);
	_font = ui()->resources().getFont(1);
}

// ListMenu_dtor (42B8E0)
ListMenu::~ListMenu() {
	_hoverRow = -1;

	while (_firstChild)
		delete _firstChild;

	_dirty = true;
	ui()->dispatcher().setCapture(nullptr);
	ui()->frames().removeLast();

	if (ui()->gameClock())
		ui()->gameClock()->resume();
}

// ListMenu_draw (42B9F0)
void ListMenu::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;

	if (!_text.empty()) {
		_capLeft->setOrigin(left - 1, top - 28);
		screen.putPicture(_capLeft);
		_capRight->setOrigin(right - 27, top - 28);
		screen.putPicture(_capRight);
		screen.rectangle(kTitleFill, left + 28, top - 27, right - 28, top - 1);
		screen.line(0, left + 28, top - 28, right - 28, top - 28);

		const int width = screen.textWidth(_font, _text.c_str());

		_font->_info._color = kTitleColor;
		screen.text(_font, _text.c_str(), (left + right - width) / 2 + 1, (top + top - 28 - _font->_info._height) / 2 + 1);
	}

	const int inner = bottom - 1;

	screen.line(kPanel, left + 1, top + 1, right - 1, top + 1);
	screen.line(kPanel, left + 1, inner, right - 1, inner);
	screen.line(kPanel, left + 1, top + 1, left + 1, bottom - 1);
	screen.line(kPanel, right - 1, top + 1, right - 1, bottom - 1);
	screen.line(0, left - 1, top, right + 1, top);
	screen.line(0, left - 1, bottom, right + 1, bottom);
	screen.line(0, left - 1, top, left - 1, bottom);
	screen.line(0, right + 1, top, right + 1, bottom);
	screen.setScan(true);
	screen.rectangle(kBody, left + 2, top + 2, right - 2, bottom - 2);
	screen.line(kEdge, left, top + 1, left, bottom - 1);
	screen.line(kEdge, right, top + 1, right, bottom - 1);

	for (int y = top + _rowHeight; y < bottom - 1; y += _rowHeight) {
		screen.line(kRowLine, left + 2, y, right - 2, y);
		screen.line(kRowLight, left + 2, y + 1, right - 2, y + 1);
	}

	if (_hoverRow != -1)
		screen.rectangle(kHover, left + 2, top + _rowHeight * _hoverRow + 2, right - 3, top + _rowHeight * (_hoverRow + 1) - 2);

	screen.setScan(false);
	Control::paint();
}

// ListMenu_onMouseMove (42BCB0)
bool ListMenu::onMouseMove(const MouseEvent &event) {
	if (event._capture != this)
		return Widget::onMouseMove(event);

	if (!hitTest(event._x, event._y)) {
		if (_hoverRow != -1) {
			_hoverRow = -1;
			_dirty = true;
		}

		return true;
	}

	moveHover((event._y - _area._top) / _rowHeight);

	return true;
}

// the row under the pointer of a menu that is the capture listener
void ListMenu::moveHover(int row) {
	if (_hoverRow == row)
		return;

	if (row == -1) {
		_hoverRow = -1;
	} else if (row >= _firstRow) {
		_hoverRow = MIN(row, _lastRow);
	} else {
		_hoverRow = _firstRow;
	}

	_dirty = true;
}

void ListMenu::selectRow(int row) {
	const Control *picked = child(row);

	// crash guard: a row that is not there is not taken
	if (!picked || !picked->enabled())
		return;

	_hoverRow = row;
	_dirty = true;
	notifyParent(row);
	onSelect(row);
	ui()->playSound(kClick, true);
}

// ListMenu_onClick (42BD50)
bool ListMenu::onLeftDown(const MouseEvent &event) {
	if (hitTest(event._x, event._y)) {
		selectRow((event._y - _area._top) / _rowHeight);
	} else {
		release();
		ui()->app().redrawMain();
	}

	return true;
}

// ListMenu_onClickOutside (42BDD0)
bool ListMenu::onRightDown(const MouseEvent &event) {
	if (!hitTest(event._x, event._y)) {
		release();
		ui()->app().redrawMain();
	}

	return true;
}

// ListMenu_onKey (42BE00)
bool ListMenu::onKeyDown(const KeyEvent &event) {
	int row;

	switch (event._wParam) {
	case 13:
		if (_hoverRow != -1)
			selectRow(_hoverRow);

		return true;

	case 27:
		release();
		ui()->app().redrawMain();

		return true;

	case 0x26:
		row = _hoverRow - 1;

		if (row < _firstRow)
			row = _hoverRow;

		moveHover(row);

		return true;

	case 0x28:
		row = _hoverRow + 1;

		if (row > _lastRow)
			row = _hoverRow;

		moveHover(row);

		return true;

	default:
		return false;
	}
}

// ListMenu_fitWidth (42BFB0)
void ListMenu::onTextChanged() {
	setMinWidth(ui()->screen().textWidth(_font, _text.c_str()) + 20);
}

// ListMenu_layout (42BF30)
void ListMenu::onChildAdded(Control *child) {
	const int count = _childCount;

	_area._bottom = _area._top + _rowHeight * count;
	_lastRow = count - 1;
	child->move(_area._left, _area._top + _rowHeight * (count - 1));
	child->resize(_area._right - _area._left, _rowHeight);
	_dirty = true;
}

// ListMenu_resetRows (42BF80)
void ListMenu::onChildRemoved() {
	_dirty = true;
	_lastRow = MAX(_childCount - 1, 0);
}

// ListMenu_setMinWidth (42C010)
void ListMenu::setMinWidth(int width) {
	if (width <= _area._right - _area._left)
		return;

	resize(width, _area._bottom - _area._top);

	for (Control *c = _firstChild; c; c = c->nextSibling())
		c->resize(width, _rowHeight);
}

// Dialog_close (408DA0)
void ListMenu::close() {
	release();
	ui()->app().redrawMain();
}

// OfficeButton_ctor (42AA10)
OfficeButton::OfficeButton(ListMenu *menu, int group) : AutoLabel(menu, nullptr, menu) {
	const AccountKind *kind = accountKind(group);

	_text = ui()->resources().getText(kind->_textKey) + " ^";
	_icon = ui()->resources().getImage(kind->_icon);
	menu->setMinWidth(ui()->screen().textWidth(_font, _text.c_str()) + 74);
}

// OfficeButton_draw (42ABA0)
void OfficeButton::paint() {
	Screen &screen = ui()->screen();

	screen.rectangle(kTitleFill, _area._left + 1, _area._top + 1, _area._right - 2, _area._bottom - 1);
	_font->_info._color = _color;
	screen.text(_font, _text.c_str(), _area._left + 58, (_area._top - _font->_info._height + _area._bottom - 1) / 2 + 2);
	_icon->setOrigin(_area._left + 8, (_area._bottom + _area._top - 25) / 2);
	screen.putPicture(_icon);
	Control::paint();
}

// CheckRow_ctor (42B4C0)
CheckRow::CheckRow(ListMenu *menu, const char *text) : AutoLabel(menu, text, menu) {
	_check = new CheckBox(this, _area, nullptr, nullptr);
	menu->setMinWidth(ui()->screen().textWidth(_font, _text.c_str()) + _check->area().width() + 62);
}

CheckRow::~CheckRow() {
	delete _check;
}

// CheckRow_draw (42B5F0)
void CheckRow::paint() {
	Screen &screen = ui()->screen();
	MapContext &map = *ui()->map();
	const DealInfo &deal = map._table->get(_data);

	_check->move(_area._left + 46, (_area._bottom + _check->area()._top - _check->area()._bottom + _area._top - 1) / 2 + 2);
	_check->setState((map._flags->flags() & deal._dialog3) != 0);

	if (!_enabled)
		_check->hide();

	_font->_info._color = _color;
	screen.text(_font, _text.c_str(), _check->area()._right + 8, (_area._top - _font->_info._height + _area._bottom - 1) / 2 + 2);

	if (!_picture && deal._dialog10)
		_picture = ui()->resources().getImage(deal._dialog10);

	if (_picture) {
		_picture->setOrigin(_area._left + 8, (_area._bottom + _area._top - 28) / 2);
		screen.putPicture(_picture);
	}

	Control::paint();
}

// GoalsScreen_ctor (42AC70)
GoalsScreen::GoalsScreen() : ListMenu(Area(220, 36, 220, 36)) {
}

GoalsScreen::~GoalsScreen() {
}

// the getter of the singleton and Screen_show (42BFA0)
void GoalsScreen::show() {
	if (!_instance)
		_instance = new GoalsScreen();

	_instance->populate();
}

// GoalsScreen_onShow (42AD00)
void GoalsScreen::populate() {
	_rowHeight = 30;

	for (int group = 2; group <= 6; group++)
		addRow(group);
}

// GoalsScreen_release (42AD40)
void GoalsScreen::release() {
	delete _instance;
	_instance = nullptr;
}

// GoalsScreen_onSelect (42AD60)
void GoalsScreen::onSelect(int row) {
	const int kind = child(row)->data();

	close();
	ui()->map()->_host->selectGoal(kind);
}

// GoalsScreen_addRow (42AD90): the header of the group, then a row for every goal of it
void GoalsScreen::addRow(int group) {
	DealTable &table = *ui()->map()->_table;
	OfficeButton *header = new OfficeButton(this, group);

	header->disable();

	for (int i = 0; i < DealTable::kCount; i++) {
		const DealInfo &deal = table.get(i);

		if (deal._dialog1 && group == deal._account) {
			AutoLabel *row = new AutoLabel(this, ("_" + ui()->resources().getText(Common::String("desc_") + deal._name)).c_str(), this);

			row->setAlign(Label::kLeft);
			row->setData(deal._id);
		}
	}
}

// DealsScreen_ctor (42B030)
DealsScreen::DealsScreen() : ListMenu(Area(600, 100, 600, 100)) {
	ui()->map()->_flags->addObserver(this);
	setText(ui()->resources().getText("dt_view_deals").c_str());
}

// DealsScreen_dtor (42B1B0)
DealsScreen::~DealsScreen() {
	ui()->map()->_flags->removeObserver(this);
}

void DealsScreen::show() {
	if (!_instance)
		_instance = new DealsScreen();

	_instance->populate();
}

// DealsScreen_onShow (42B290)
void DealsScreen::populate() {
	DealTable &table = *ui()->map()->_table;

	_rowHeight = 38;

	for (int i = 0; i < DealTable::kCount; i++) {
		if (table.get(i)._dialog2) {
			CheckRow *row = new CheckRow(this, ui()->resources().getText(Common::String("desc_") + table.get(i)._name).c_str());

			row->setAlign(Label::kLeft);
			row->setData(i);
		}
	}

	ui()->app().redrawMain();
}

// DealsScreen_release (42B430)
void DealsScreen::release() {
	delete _instance;
	_instance = nullptr;
}

// DealsScreen_onSelect (42B450)
void DealsScreen::onSelect(int row) {
	MapContext &map = *ui()->map();

	map._flags->toggle(map._table->get(child(row)->data())._dialog3);
}

// DealsScreen_onRefresh (42B490)
void DealsScreen::onViewFlagsChanged(const ViewFlags *flags) {
	ui()->app().redrawMain();
}

// DifficultyMenu_ctor (42C080)
DifficultyMenu::DifficultyMenu() : ListMenu(Area()) {
}

DifficultyMenu::~DifficultyMenu() {
}

// DifficultyMenu_show (42C280)
void DifficultyMenu::show(const Area &anchor) {
	if (!_instance)
		_instance = new DifficultyMenu();

	_instance->move(anchor._right + 4, anchor._top);
	_instance->populate();
}

// DifficultyMenu_onShow (42C100)
void DifficultyMenu::populate() {
	for (uint i = 0; i < ARRAYSIZE(kLevels); i++) {
		AutoLabel *row = new AutoLabel(this, ui()->resources().getText(kLevels[i]._textKey).c_str(), this);

		row->setAlign(Label::kCenter);
		row->setData(kLevels[i]._level);
	}

	setText(ui()->resources().getText("dt_sel_level").c_str());
}

// DifficultyMenu_release (42C260)
void DifficultyMenu::release() {
	delete _instance;
	_instance = nullptr;
}

// DifficultyMenu_onSelect (42C2B0)
void DifficultyMenu::onSelect(int row) {
	const int level = child(row)->data();
	MapContext &map = *ui()->map();

	close();

	// Game_startNew (4219D0): the wait cursor, the reset of the state machine and the state of play
	ui()->cursors().push(CursorStack::kWait, true);

	if (!map._game->startNew(level))
		warning("AniGames: a new game could not start");

	ui()->app().state().reset();
	ui()->app().state().set(StateMachine::kPlay, 0);
	ui()->cursors().pop();
	ui()->app().state().setFlag(true);
}

// FeedbackScreen_ctor (42C320)
FeedbackScreen::FeedbackScreen() : ListMenu(Area(220, 215, 220, 215)) {
}

FeedbackScreen::~FeedbackScreen() {
}

void FeedbackScreen::show() {
	if (!_instance)
		_instance = new FeedbackScreen();

	_instance->populate();
}

// FeedbackScreen_onShow (42C3B0)
void FeedbackScreen::populate() {
	static const char *const kRows[] = { "desc_mem_prv", "desc_mem_crp", "desc_eco" };

	for (uint i = 0; i < ARRAYSIZE(kRows); i++)
		new AutoLabel(this, ui()->resources().getText(kRows[i]).c_str(), this);
}

// FeedbackScreen_release (42C4A0)
void FeedbackScreen::release() {
	delete _instance;
	_instance = nullptr;
}

// FeedbackScreen_onSelect (42C4C0)
void FeedbackScreen::onSelect(int row) {
	static const int kKinds[] = { 32, 33, 31 };

	close();

	if (row >= 0 && row < 3)
		ui()->map()->_host->selectGoal(kKinds[row]);
}

} // End of namespace AniGames

} // End of namespace NGI
