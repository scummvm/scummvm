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


#include "ngi/adv/anigames/model/fpu.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/fundsdialog.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/statscreen.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kFrame = 16769471,
	kRule = 11173973,
	kBox = 6316128,
	kLight = 12632256,
	kDivider = 8421504,
	kSelected = 14737632,
	kGridPattern = 0x55555555,
	kMarkerPattern = 0x11111111
};

// the rows of the pages of the animals (the table at 471178) and of the accounts (471228)
struct SpeciesRow {
	int _icon;
	const char *_key;
	uint _color;
	int _field;
	bool _enabled;
};

struct AccountRow {
	int _account;
	uint _color;
	int _field;
	bool _enabled;
};

// the fields are the index of the number in YearData::Record
const SpeciesRow kSpeciesRows[4] = {
	{ 59, "desc_anm_leo", 0xEBB113, 0, true },
	{ 60, "desc_anm_mus", 0x25AFFF, 1, false },
	{ 61, "desc_anm_roe", 0xDD00FF, 2, false },
	{ 62, "desc_anm_der", 0xAFFF25, 3, false }
};

const AccountRow kAccountRows[6] = {
	{ 1, 0xFFFFFF, 4, true },
	{ 2, 0xFF0000, 5, false },
	{ 3, 0x00FF00, 6, false },
	{ 4, 0x0000FF, 7, false },
	{ 5, 0xFFFF00, 8, false },
	{ 6, 0xFF00FF, 9, true }
};

MapContext &map() {
	return *ui()->map();
}

Resources &resources() {
	return ui()->resources();
}

// the number of a Record by its index: the leopards, the prey, the accounts
float recordField(const YearData::Record &record, int field) {
	if (field == 0)
		return record._leopards;

	return field < 4 ? record._prey[field - 1] : record._accounts[field - 4];
}

}

// StatsChart_ctor (443930)
StatsChart::StatsChart(Control *parent) : Control(parent, parent->area()) {
}

// StatsChart_dtor (443970)
StatsChart::~StatsChart() {
	delete _header;
}

// StatsChart_layout (443A30)
void StatsChart::layout() {
	_header = new TextBox(this, Area(_area._left + 25, _area._top + 65, _area._right - 25, _area._top + 90), nullptr);
	_header->setFont(resources().getFont(1));
	_header->setTextColor(0);
	_header->setVCenter(true);
	_header->setBackground(true, kRule);
}

// StatsChart_refresh (443A10)
void StatsChart::refresh() {
	layout();
	_dirty = true;
}

// StatsChart_drawFrame (4439D0)
void StatsChart::drawFrame() {
	ui()->screen().rectangle(kFrame, _area._left + 25, _area._top + 91, _area._right - 25, _area._bottom - 60);
	Control::paint();
}

// StatsChartPlot_ctor (443B50)
StatsChartPlot::StatsChartPlot(Control *parent, const Area &area) : Control(parent, area) {
	_maxLabel = new TextBox(this, Area(_area._left - 90, _area._top + 6, _area._left - 4, _area._top + 16), nullptr);
	_maxLabel->setFont(resources().getFont(1));
	_maxLabel->setTextColor(0);
	_maxLabel->setAlign(1);
	_maxLabel->setBackground(true, kFrame);

	_zeroLabel = new TextBox(this, Area(_area._left - 90, _area._bottom - 12, _area._left - 4, 0), nullptr);
	_zeroLabel->setFont(resources().getFont(1));
	_zeroLabel->setTextColor(0);
	_zeroLabel->setAlign(1);
	_zeroLabel->setText("0");
}

// StatsChartPlot_dtor (443D60)
StatsChartPlot::~StatsChartPlot() {
	delete _maxLabel;
	delete _zeroLabel;
}

// StatsChartPlot_setSize (444320)
void StatsChartPlot::setSize(int series, int points) {
	_max = 0;
	_count = 0;
	_values.clear();
	_series = 0;
	_points = 0;

	if (series > 0 && points > 0) {
		_series = series;
		_points = points;
		_values.resize(series);

		for (int i = 0; i < series; i++)
			_values[i].resize(points);

		for (int i = 0; i < series; i++)
			for (int j = 0; j < points; j++)
				_values[i][j] = 0;
	}

	if (_colors.size() != (uint)series) {
		_colors.resize(series);

		for (int i = 0; i < series; i++)
			_colors[i] = 0xFFFFFF;
	}
}

// StatsChartPlot_calcMax (444490)
void StatsChartPlot::calcMax() {
	_max = 0;

	for (int i = 0; i < _series; i++) {
		if (!(_mask & (1u << i)))
			continue;

		for (int j = 0; j < _points; j++) {
			if (_values[i][j] > _max)
				_max = _values[i][j];
		}
	}

	_maxLabel->setText(Common::String::format("%d", roundToInt((double)_max + 0.5)).c_str());
}

// StatsChartPlot_setSeriesVisible (444590)
void StatsChartPlot::setSeriesVisible(int series, bool visible) {
	const uint32 mask = visible ? _mask | (1u << series) : _mask & ~(1u << series);

	if (mask != _mask) {
		_mask = mask;
		_dirty = true;
	}
}

// StatsChartPlot_update (444620)
void StatsChartPlot::update() {
	calcMax();
	_dirty = true;
}

// StatsChartPlot_draw (443E40)
void StatsChartPlot::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;

	screen.rectangle(kBox, left + 1, top + 1, right - 1, bottom - 1);
	screen.line(kLight, left, top, left, bottom);
	screen.line(kLight, left, top, right, top);
	screen.line(0, right, top + 1, right, bottom);
	screen.line(0, left + 1, bottom, right, bottom);

	if (_drawGrid)
		drawGrid();

	if (_count > 0 && _count < _points - 1) {
		const double width = (double)(right - left - 10);
		const int x = roundToInt(width * ((double)_count / (double)(_points - 1)) + (double)(left + 5));
		const double base = (double)(bottom - 5);
		const double height = (double)(bottom - top - 10);

		screen.line(kSelected, kMarkerPattern, x, roundToInt(base - height * 0.0), x, roundToInt(base - height));
	}

	if (_series > 0 && _points > 0) {
		for (int i = 0; i < _series; i++) {
			if (_mask & (1u << i))
				drawSeries(i);
		}
	}

	Control::paint();
}

// StatsChartPlot_drawSeries (443FF0)
void StatsChartPlot::drawSeries(int series) {
	Screen &screen = ui()->screen();
	const float scale = _max == 0.0f ? 1.0f : (float)(1.0 / _max);
	const double width = (double)(_area._right - _area._left - 10);
	const double height = (double)(_area._bottom - _area._top - 10);
	const double base = (double)(_area._bottom - 5);
	int x = roundToInt(width * 0.0 + (double)(_area._left + 5));
	int y = roundToInt(base - height * _values[series][0] * scale);

	for (int i = 1; i < _points && i <= _count; i++) {
		const int nextX = roundToInt((double)i / (double)(_points - 1) * width + (double)(_area._left + 5));
		const int nextY = roundToInt(base - height * _values[series][i] * scale);

		screen.line(_colors[series], 0xFFFFFFFF, x, y, nextX, nextY);
		x = nextX;
		y = nextY;
	}
}

// StatsChartPlot_drawGrid (444170)
void StatsChartPlot::drawGrid() {
	Screen &screen = ui()->screen();
	const double width = (double)(_area._right - _area._left - 10);
	const double height = (double)(_area._bottom - _area._top - 10);
	const double base = (double)(_area._bottom - 5);

	if (_gridX > 1) {
		for (int i = 0; i <= _gridX; i++) {
			const int x = roundToInt(width * ((double)i / (double)_gridX) + (double)(_area._left + 5));

			screen.line(kDivider, kGridPattern, x, roundToInt(base - height), x, roundToInt(base - height * 0.0));
		}
	}

	if (_gridY > 1) {
		for (int i = 0; i <= _gridY; i++) {
			const int y = roundToInt(base - height * ((double)i / (double)_gridY));

			screen.line(kDivider, kGridPattern, roundToInt(width * 0.0 + (double)(_area._left + 5)), y, roundToInt(width + (double)(_area._left + 5)), y);
		}
	}
}

// TimelineSelector_ctor (447E30)
TimelineSelector::TimelineSelector(Control *parent, const Area &area, const char *tooltipKey) : Widget(parent, area, tooltipKey, nullptr, false) {
	_font = resources().getFont(1);
}

// TimelineSelector_paint (447F40)
void TimelineSelector::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;
	const int span = right - left - 2;

	screen.rectangle(kBox, left + 1, top + 1, right - 1, bottom - 1);
	screen.line(kLight, left, top, left, bottom);
	screen.line(kLight, left, top, right, top);
	screen.line(0, right, top + 1, right, bottom);
	screen.line(0, left + 1, bottom, right, bottom);

	const int rowEnd = (bottom - top - 2) / 3 + top + 1;
	const int rowEnd2 = (2 * (bottom - top) - 4) / 3 + top + 1;

	screen.line(kDivider, left + 1, rowEnd, right - 1, rowEnd);
	screen.line(kDivider, left + 1, rowEnd2, right - 1, rowEnd2);

	for (int i = 1; i < 30; i++) {
		const int x = i * span / 30 + left + 1;

		screen.line(kDivider, x, top + 1, x, i % 10 ? rowEnd : rowEnd2);
	}

	for (int i = 0; i < 30; i++) {
		const int x1 = i * span / 30 + left + 1;
		const int x2 = (i + 1) * span / 30 + left + 1;
		const bool on = _mode == 0 && i == _index;

		if (on)
			screen.rectangle(kSelected, x1 + 2, top + 2, x2 - 2, rowEnd - 2);

		drawNumber(i + 1, x1, x2, top + 2, rowEnd, on);

		if (i % 10 == 0) {
			const int x3 = (i + 10) * span / 30 + left + 1;

			if (_mode == 1 && i == _index) {
				screen.rectangle(kSelected, x1 + 2, rowEnd + 2, (i + 10) * span / 30 + left - 1, rowEnd2 - 2);
				drawNumber(10, x1, x3, rowEnd + 1, rowEnd2, true);
			} else {
				drawNumber(10, x1, x3, rowEnd + 1, rowEnd2, false);
			}
		}
	}

	if (_mode == 2)
		screen.rectangle(kSelected, left + 3, rowEnd2 + 2, right - 3, bottom - 2);

	drawNumber(30, left, right, rowEnd2 + 1, bottom, _mode == 2);
	Control::paint();
}

// TimelineSelector_drawNumber (4482B0)
void TimelineSelector::drawNumber(int number, int left, int right, int top, int bottom, bool selected) {
	const Common::String text = Common::String::format("%d", number);
	const int width = ui()->screen().textWidth(_font, text.c_str());

	_font->_info._color = selected ? 0 : 0xFFFF;
	ui()->screen().text(_font, text.c_str(), (right + left - width) / 2 + 2, (bottom + top - _font->_info._height) / 2);
}

// TimelineSelector_hitTest (4483A0): the cell under the pointer becomes the selection
bool TimelineSelector::selectHit(const MouseEvent &event) {
	const int rowEnd = (_area._bottom - _area._top - 2) / 3 + _area._top + 1;
	const int rowEnd2 = (2 * (_area._bottom - _area._top) - 4) / 3 + _area._top + 1;
	const int cell = 30 * (event._x - _area._left - 1) / (_area._right - _area._left - 2);

	if (event._y >= rowEnd) {
		if (event._y < rowEnd2)
			return select(kDecade, 10 * CLIP(cell / 10, 0, 2));

		return select(kAll, 0);
	}

	return select(kMonth, CLIP(cell, 0, 29));
}

// TimelineSelector_onClick (448350)
bool TimelineSelector::onLeftDown(const MouseEvent &event) {
	if (!_enabled || !hitTest(event._x, event._y))
		return false;

	if (selectHit(event))
		ui()->playSound(16, true);

	return true;
}

// TimelineSelector_select (448520)
bool TimelineSelector::select(int mode, int index) {
	bool changed = false;

	if (_mode != mode) {
		_mode = mode;
		changed = true;
	}

	if (_index != index) {
		_index = index;
		changed = true;
	}

	if (changed) {
		notifyParent(0);
		_dirty = true;
	}

	return changed;
}

int StatsSeriesPage::_mode = 0;
int StatsSeriesPage::_index = 0;

// StatsScreen_ctor (4446E0)
StatsSeriesPage::StatsSeriesPage(Control *parent, int series) : StatsChart(parent), _series(series) {
	for (int i = 0; i < 3; i++)
		_ranges[i] = nullptr;
}

// StatsScreen_dtor (444730)
StatsSeriesPage::~StatsSeriesPage() {
	for (uint i = 0; i < _buttons.size(); i++)
		delete _buttons[i];

	delete _plot;
	delete _timeline;

	for (int i = 0; i < 3; i++)
		delete _ranges[i];

	delete _title;
}

// StatsScreen_layout (444810)
void StatsSeriesPage::layout() {
	StatsChart::layout();
	_header->setPadding(114, 0, 7, 0);
	_header->setAlign(2);

	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;

	_plot = new StatsChartPlot(this, Area(left + 139, top + 107, right - 30, bottom - 157));
	_plot->setSize(_series, 1);
	_timeline = new TimelineSelector(this, Area(left + 139, bottom - 125, right - 30, bottom - 60), nullptr);

	int x = left + 40;

	for (int i = 0; i < _series; i++) {
		ToggleButton *button = new ToggleButton(this, Area(x, top + 67, x + 21, top + 88), rowKey(i), nullptr);

		button->setPicture(rowIcon(i), 21);
		button->setState(rowVisible(i));
		_buttons.push_back(button);
		_plot->setSeriesColour(i, rowColor(i));
		_plot->setSeriesVisible(i, rowVisible(i));
		x += 30;

		if (rowEnabled(i))
			x += 9;
	}

	static const char *const kRangeKeys[3] = { "txt_stat_years", "txt_stat_tens", "txt_stat_all" };
	int y = bottom - 100;

	for (int i = 0; i < 3; i++) {
		_ranges[i] = new TextBox(this, Area(left + 31, y - 18, left + 125, y), nullptr);
		_ranges[i]->setText(resources().getText(kRangeKeys[i]).c_str());
		_ranges[i]->setFont(resources().getFont(1));
		_ranges[i]->setTextColor(0);
		y += 20;
	}

	_title = new TextBox(this, Area(left + 239, bottom - 155, right - 130, bottom - 145), nullptr);
	_title->setFont(resources().getFont(1));
	_title->setTextColor(0);
	_title->setAlign(2);
	_title->setBackground(true, kFrame);
	_timeline->select(_mode, _index);
	setTitle();
}

// the text over the plot: the months of a year, the years of a decade or the decades
void StatsSeriesPage::setTitle() {
	const char *key = nullptr;

	if (_mode == TimelineSelector::kMonth)
		key = "txt_stat_month";
	else if (_mode == TimelineSelector::kDecade || _mode == TimelineSelector::kAll)
		key = "txt_stat_years";

	if (_title && key)
		_title->setText(resources().getText(key).c_str());
}

// StatsScreen_draw (444CF0)
void StatsSeriesPage::paint() {
	Screen &screen = ui()->screen();

	drawFrame();

	for (int i = 0; i < _series; i++) {
		const Area &a = _buttons[i]->area();
		const int y = a._bottom + 2;

		if (_buttons[i]->on()) {
			screen.rectangle(rowColor(i), a._left + 1, y + 1, a._right - 1, y + 3);
			screen.line(0, a._left, y, a._right, y);
			screen.line(0, a._left, y + 4, a._right, y + 4);
			screen.line(0, a._left, y, a._left, y + 4);
			screen.line(0, a._right, y, a._right, y + 4);
		} else {
			screen.rectangle(kFrame, a._left, y, a._right, y + 4);
		}
	}

	for (int i = 0; i < 80; i += 20)
		screen.rectangle(kRule, _area._left + 25, _timeline->area()._top + i + 2, _area._left + 126, _timeline->area()._top + i + 3);
}

// StatsScreen_onEvent (444E20)
void StatsSeriesPage::onCommand(Control *child, int code) {
	const int id = child->index();

	if (id == 2) {
		_mode = _timeline->mode();
		_index = _timeline->index();
		loadSeries();
		setTitle();
	} else if (id > 2 && id <= 10 && id - 3 < _series) {
		const int row = id - 3;

		setRowVisible(row, _buttons[row]->on());
		_plot->setSeriesVisible(row, _buttons[row]->on());
		loadSeries();
		_dirty = true;
	}
}

// StatsScreen_loadSeries (444F00): the numbers of the decades of the time that was chosen
void StatsSeriesPage::loadSeries() {
	int last = 0;
	int first = 0;
	int maximum = 0;
	int grid = 0;

	if (_mode == TimelineSelector::kMonth) {
		last = _index;
		grid = 12;
		maximum = 36;
		first = _index;
	} else if (_mode == TimelineSelector::kDecade) {
		last = _index + 9;
		grid = 10;
		maximum = 360;
		first = _index;
	} else if (_mode == TimelineSelector::kAll) {
		last = 29;
		grid = 30;
		maximum = 1080;
	}

	const YearData &year = *map()._year;
	int count = year.sumDecades(first, last);

	if (count > maximum)
		count = maximum;

	_plot->setSize(_series, maximum);
	_plot->setGrid(grid, 2);

	const int start = year.yearStart(first);

	if (start != -1) {
		for (int d = 0; d < count; d++) {
			const YearData::Record &record = year.getRecord(start + d);

			for (int i = 0; i < _series; i++)
				_plot->setValue(i, d, recordField(record, rowField(i)));
		}

		_plot->setCount(map()._clock->decade() - start);
	}

	_plot->update();
}

bool StatsSpeciesPage::_visible[4] = { true, true, true, true };

// StatSpeciesPage_getRowField3 (446260) to StatSpeciesPage_isRowEnabled (4462E0)
int StatsSpeciesPage::rowField(int row) const {
	return kSpeciesRows[row]._field;
}

uint StatsSpeciesPage::rowColor(int row) const {
	return kSpeciesRows[row]._color;
}

int StatsSpeciesPage::rowIcon(int row) const {
	return kSpeciesRows[row]._icon;
}

const char *StatsSpeciesPage::rowKey(int row) const {
	return kSpeciesRows[row]._key;
}

bool StatsSpeciesPage::rowEnabled(int row) const {
	return kSpeciesRows[row]._enabled;
}

bool StatsAccountPage::_visible[6] = { true, false, false, false, false, false };

// StatAccountPage_getRowLine (4463A0) to StatAccountPage_isRowEnabled (446400)
int StatsAccountPage::rowField(int row) const {
	return kAccountRows[row]._field;
}

uint StatsAccountPage::rowColor(int row) const {
	return kAccountRows[row]._color;
}

int StatsAccountPage::rowIcon(int row) const {
	return accountKind(kAccountRows[row]._account)->_picture;
}

const char *StatsAccountPage::rowKey(int row) const {
	return accountKind(kAccountRows[row]._account)->_textKey;
}

bool StatsAccountPage::rowEnabled(int row) const {
	return kAccountRows[row]._enabled;
}

// StatRow_ctor (445060)
StatRow::StatRow(Control *parent, int account) : Label(parent, nullptr), _account(account) {
	compute();
	setText(resources().getText(accountKind(_account)->_textKey).c_str());
	_font = resources().getFont(1);
}

// StatRow_compute (445340)
void StatRow::compute() {
	LeoGame &game = *map()._game;
	MapObjects &objects = *map()._objects;

	_income = 0;
	_expense = 0;

	if (_account == Funds::kCommon) {
		_income += game._deals->dues(Deals::kPrivate);
		_income += game._deals->dues(Deals::kCorporate);

		if (objects.find(MapObject::kVillage, MapObject::kRunning | MapObject::kEcoVillage, 0))
			_income += map()._table->ecoMinProfit();

		for (uint i = 0; i < objects.size(); i++) {
			if (objects.at(i)->_defaulted)
				_expense += objects.at(i)->_upkeep;
		}

		_expense += game._office->yearlySalary();
	} else if (_account > Funds::kCommon && _account <= Funds::kFodder) {
		_income += game._records->sumPaying(_account);

		for (uint i = 0; i < objects.size(); i++) {
			MapObject *object = objects.at(i);

			if (!object->_defaulted && object->account() == _account)
				_expense += object->_upkeep;
		}
	}
}

// StatRow_paint (4451B0)
void StatRow::paint() {
	Screen &screen = ui()->screen();
	const ScrollList *list = static_cast<const ScrollList *>(_parent);
	const int y = (_area._top + _area._bottom - _font->_info._height) / 2 + 1;
	const int x = _area._left + 10;
	const int balance = map()._funds->get(_account);
	const int difference = _income - _expense;

	_font->_info._color = 0;
	screen.text(_font, _text.c_str(), x, y);
	screen.text(_font, formatGrouped(balance).c_str(), list->divider(0) + x, y);
	screen.text(_font, formatGrouped(_income).c_str(), list->divider(1) + x, y);
	screen.text(_font, formatGrouped(_expense).c_str(), list->divider(2) + x, y);
	_font->_info._color = difference >= 0 ? 0 : 0xF800;
	screen.text(_font, formatGrouped(difference + balance).c_str(), list->divider(3) + x, y);
	Control::paint();
}

// StatTotalsPage_dtor (4464B0)
StatsTotalsPage::~StatsTotalsPage() {
	delete _quantity;
	delete _members;

	for (int i = 0; i < 6; i++) {
		delete _labels[i];
		delete _values[i];
	}

	delete _bar;
	delete _accountBox;
	delete _list;
	delete _barTop;
	delete _barBottom;
	delete _columns;
}

// StatTotalsPage_addLabelValue (446EC0)
void StatsTotalsPage::addLabelValue(int index, const Area &area, const char *key, int value) {
	_labels[index] = new TextBox(this, area, key);
	_labels[index]->setTextColor(0);
	_labels[index]->setFont(resources().getFont(1));

	_values[index] = new TextBox(this, Area(area._left + 250, area._top, area._right + 250, area._bottom), nullptr);
	_values[index]->setTextColor(0);
	_values[index]->setFont(resources().getFont(1));
	_values[index]->setText(Common::String::format("%d", value).c_str());
}

// StatTotalsPage_build (4465E0)
void StatsTotalsPage::layout() {
	StatsChart::layout();

	const int left = _area._left;
	const int top = _area._top;

	_header->setPadding(12, 0, 0, 0);
	_header->setAlign(0);
	_header->setText(map()._clock->dateText().c_str());

	_accountBox = new TextBox(this, Area(left + 25, top + 220, _area._right - 25, top + 245), "txt_stat_accounts");
	_accountBox->setFont(resources().getFont(1));
	_accountBox->setPadding(12, 0, 0, 0);
	_accountBox->setTextColor(0);
	_accountBox->setVCenter(true);
	_accountBox->setBackground(true, kRule);

	_bar = new TextBox(this, Area(left + 405, top + 90, left + 407, top + 220), nullptr);
	_bar->setBackground(true, kRule);

	_quantity = new TextBox(this, Area(left + 423, top + 103, 0, 0), "txt_ter_qty");
	_quantity->setTextColor(0);
	_quantity->setFont(resources().getFont(1));

	// the rows of the animals: the point at the right and bottom of the rectangle grows with the rows
	const GridTotals &totals = map()._grid->totals();
	Area row(left + 438, top + 133, 15, 30);

	addLabelValue(0, row, "desc_anm_leo", roundToInt(map()._leo->total() + 0.5));
	row._top += 20;
	row._bottom += 20;
	addLabelValue(1, row, "desc_anm_mus", roundToInt((double)totals._sum[0] + 0.5));
	row._top += 20;
	row._bottom += 20;
	addLabelValue(2, row, "desc_anm_roe", roundToInt((double)totals._sum[1] + 0.5));
	row._top += 20;
	row._bottom += 20;
	addLabelValue(3, row, "desc_anm_der", roundToInt((double)totals._sum[2] + 0.5));

	_members = new TextBox(this, Area(left + 30, top + 103, 0, 0), "txt_stat_mem");
	_members->setTextColor(0);
	_members->setFont(resources().getFont(1));

	row = Area(left + 45, top + 133, 15, 30);
	addLabelValue(4, row, "txt_stat_prv", map()._funds->get(Funds::kMembers));
	row._top += 20;
	row._bottom += 20;
	addLabelValue(5, row, "txt_stat_crp", map()._funds->get(Funds::kCorporate));

	_list = new ItemList(this, Area(left + 23, top + 280, left + 809, top + 427), nullptr);
	_list->setStriped(true);
	_list->setRowSize(24);
	_list->addDivider(256);
	_list->addDivider(128);
	_list->addDivider(128);
	_list->addDivider(128);

	_barTop = new TextBox(this, Area(left + 26, top + 280, left + 807, top + 281), nullptr);
	_barTop->setBackground(true, kRule);
	_barBottom = new TextBox(this, Area(left + 26, top + 426, left + 807, top + 427), nullptr);
	_barBottom->setBackground(true, kRule);

	_columns = new ListBox(this, _list);

	for (int i = 1; i <= 5; i++)
		_columns->addTitle(resources().getText(Common::String::format("txt_stat3_t%d", i)).c_str());

	for (int account = 1; account <= 6; account++)
		new StatRow(_list, account);
}

// StatListPage_dtor (4479F0)
StatsListPage::~StatsListPage() {
	delete _heading;
	delete _slider;
	delete _list;
	delete _barTop;
	delete _barBottom;
	delete _columns;
}

// StatListPage_build (447AA0)
void StatsListPage::layout() {
	StatsChart::layout();

	const int left = _area._left;
	const int top = _area._top;

	_header->setPadding(12, 0, 0, 0);
	_header->setAlign(0);
	_header->setText(map()._clock->dateText().c_str());

	_heading = new TextBox(this, Area(left + 27, top + 106, 0, 0), titleKey());
	_heading->setFont(resources().getFont(1));
	_heading->setTextColor(0);

	_list = new StripedList(this, Area(left + 25, top + 165, left + 787, top + 405), nullptr);
	_slider = new VSlider(this, Area(left + 786, top + 166, 0, top + 406), nullptr);
	_list->setKeys(true);
	_list->setWheel(true);

	_barTop = new TextBox(this, Area(left + 26, top + 163, left + 805, top + 164), nullptr);
	_barTop->setBackground(true, kRule);
	_barBottom = new TextBox(this, Area(left + 26, top + 406, left + 805, top + 407), nullptr);
	_barBottom->setBackground(true, kRule);

	_columns = new ListBox(this, _list);
	fillRows();

	if (selected() >= _list->childCount())
		setSelected(0);

	_list->select(selected());
}

// StatListPage_onCommand (447D90)
void StatsListPage::onCommand(Control *child, int code) {
	if (child->index() == 2) {
		setSelected(code);
		_slider->setRange(0, MAX(_list->childCount() - _list->visibleCount(), 0));
		_slider->setValue(_list->top());
	} else if (child->index() == 3) {
		_list->setTop(code);
	}
}

// StatObjectRow_ctor (4454A0)
StatObjectRow::StatObjectRow(Control *parent, const Common::String &account, const Common::String &cost) : Label(parent, nullptr), _account(account), _cost(cost) {
	_font = resources().getFont(1);
}

// StatObjectRow_paint (4456C0)
void StatObjectRow::paint() {
	Screen &screen = ui()->screen();
	const ScrollList *list = static_cast<const ScrollList *>(_parent);
	const int y = (_area._top + _area._bottom - _font->_info._height) / 2 + 1;
	const int x = _area._left + 10;

	_font->_info._color = 0;
	screen.text(_font, _text.c_str(), x, y);
	screen.text(_font, _account.c_str(), list->divider(0) + x, y);
	screen.text(_font, _cost.c_str(), list->divider(1) + x, y);
	Control::paint();
}

int StatsObjectsPage::_selected = 0;

// StatObjectsPage_build (447100)
void StatsObjectsPage::layout() {
	StatsListPage::layout();
	_list->addDivider(400);
	_list->addDivider(240);

	for (int i = 1; i <= 3; i++)
		_columns->addTitle(resources().getText(Common::String::format("txt_stat4_t%d", i)).c_str());
}

// StatObjectsPage_fillRows (4471C0)
void StatsObjectsPage::fillRows() {
	MapObjects &objects = *map()._objects;
	bool restored = false;

	for (uint i = 0; i < objects.size(); i++) {
		MapObject *object = objects.at(i);

		switch (object->_type) {
		case MapObject::kPatrol:
		case MapObject::kFireTeam:
		case MapObject::kFirePrepare:
		case MapObject::kFireBreak:
		case MapObject::kNursery:
		case MapObject::kFeedSoy:
		case MapObject::kFeedSalt:
		case MapObject::kFeedMusk:
		case MapObject::kFeedRoe:
			if (object->_flags & MapObject::kRunning)
				addRow(object, object->dealId(), object->_upkeep);

			break;

		case MapObject::kVillage:
			if ((object->_flags & MapObject::kRestored) && !restored) {
				addRow(nullptr, 13, 0);
				restored = true;
			}

			if (object->_flags & MapObject::kParkGrant)
				addRow(object, 14, object->parkUpkeep());

			if (object->_flags & MapObject::kVillageEvent)
				addRow(object, 15, 0);

			if (object->_flags & 0x1F00000)
				addRow(object, 2, object->dealUpkeep());

			if (object->_flags & 0xE000000)
				addRow(object, 8, 0);

			if (object->_flags & MapObject::kEcoVillage)
				addRow(object, 31, 0);

			break;

		case MapObject::kReserve:
		case MapObject::kGeneral:
			if (object->_flags & MapObject::kRunning)
				addRow(object, object->dealId(), 0);

			break;

		default:
			break;
		}
	}
}

// StatObjectsPage_addRow (447320)
void StatsObjectsPage::addRow(MapObject *object, int deal, int amount) {
	Common::String text = resources().getText(Common::String("desc_") + map()._table->find(deal)->_name);
	Common::String account = "-";
	Common::String cost = "0";

	if (object) {
		const int type = object->_type;

		if (type == MapObject::kVillage || type == MapObject::kNursery || type == MapObject::kReserve || type == MapObject::kPatrol)
			text += " (" + object->_name + ")";

		if (amount) {
			const int kind = object->_defaulted ? Funds::kCommon : object->account();

			account = resources().getText(accountKind(kind)->_textKey);
			cost = formatGrouped(amount);
		}
	}

	StatObjectRow *row = new StatObjectRow(_list, account, cost);

	row->setText(text.c_str());
}

// StatFundRow_ctor (445790)
StatFundRow::StatFundRow(Control *parent, int index) : Label(parent, nullptr), _index(index), _record(&map()._game->_records->record(index)) {
	Common::String name, title, description;

	fundTexts(index, name, title, description);
	setText(name.c_str());
	_font = resources().getFont(1);
}

// StatFundRow_paint (445890)
void StatFundRow::paint() {
	Screen &screen = ui()->screen();
	const ScrollList *list = static_cast<const ScrollList *>(_parent);
	const int y = (_area._top + _area._bottom - _font->_info._height) / 2 + 1;
	const int x = _area._left + 10;
	Common::String state;
	Common::String chance;

	switch (_record->_state) {
	case FundRecord::kWaiting:
		state = resources().getText("txt_fund_wait");
		chance = Common::String::format("%d%%", roundToInt(map()._game->_records->acceptProbability(_index, _record->_amount) * 100.0 + 0.5));
		break;

	case FundRecord::kPaying:
		state = resources().getText("txt_fund_pay");
		chance = "100%";
		break;

	case FundRecord::kBroken:
		state = resources().getText("txt_fund_brk");
		break;

	default:
		break;
	}

	_font->_info._color = 0;
	screen.text(_font, _text.c_str(), x, y);
	screen.text(_font, formatGrouped(_record->_amount).c_str(), list->divider(0) + x, y);
	screen.text(_font, resources().getText(accountKind(_record->_kind)->_textKey).c_str(), list->divider(1) + x, y);
	screen.text(_font, state.c_str(), list->divider(2) + x, y);
	screen.text(_font, chance.c_str(), list->divider(3) + x, y);
	Control::paint();
}

int StatsFundsPage::_selected = 0;

// StatFundsPage_build (4477F0)
void StatsFundsPage::layout() {
	StatsListPage::layout();
	_list->addDivider(200);
	_list->addDivider(90);
	_list->addDivider(240);
	_list->addDivider(140);

	for (int i = 1; i <= 5; i++)
		_columns->addTitle(resources().getText(Common::String::format("txt_stat5_t%d", i)).c_str());
}

// StatFundsPage_fillRows (4478E0)
void StatsFundsPage::fillRows() {
	for (int i = 0; i < FundRecords::kCount; i++) {
		if (map()._game->_records->record(i)._state)
			new StatFundRow(_list, i);
	}
}

int StatScreen::_tab = 0;
StatScreen *StatScreen::_instance = nullptr;

// StatScreen_ctor (445CE0)
StatScreen::StatScreen() : Dialog(Area(0, 0, 832, 504), "dt_stat", kHelp | kCenterFull | kFullScreen | kCancel) {
}

// StatScreen_dtor (445D60)
StatScreen::~StatScreen() {
	delete _tabs;
	delete _page;
}

// the getter of 41E3B0 and Screen_show
void StatScreen::show() {
	if (!_instance)
		_instance = new StatScreen();

	_instance->createButtons();
}

// StatScreen_createButtons (445DF0)
void StatScreen::createButtons() {
	Dialog::createButtons();

	_tabs = new TabBar(this);

	for (int image = 123; image <= 127; image++)
		_tabs->addImageTab(image, 35);

	_tabs->setCurrent(_tab);
	ui()->app().host()->hideAmbient(false);
}

// StatScreen_close (445F10)
void StatScreen::onClose() {
	ui()->app().host()->refreshAmbient();
	_instance = nullptr;
	delete this;
}

// StatScreen_onCommand (445F50)
void StatScreen::onCommand(Control *child, int code) {
	if (child->index() == 2)
		selectTab(code);
	else
		Dialog::onCommand(child, code);
}

// StatScreen_selectTab (445F80)
void StatScreen::selectTab(int tab) {
	_tab = tab;
	delete _page;
	_page = nullptr;

	switch (tab) {
	case 0:
		_page = new StatsSpeciesPage(this);
		break;

	case 1:
		_page = new StatsAccountPage(this);
		break;

	case 2:
		_page = new StatsTotalsPage(this);
		break;

	case 3:
		_page = new StatsObjectsPage(this);
		break;

	case 4:
		_page = new StatsFundsPage(this);
		break;

	default:
		return;
	}

	_helpText = Common::String::format("hlp_stat_%d", tab + 1);
	_page->refresh();
}

} // End of namespace AniGames

} // End of namespace NGI
