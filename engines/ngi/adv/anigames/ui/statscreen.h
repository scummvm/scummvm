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


#ifndef NGI_ANIGAMES_UI_STATSCREEN_H
#define NGI_ANIGAMES_UI_STATSCREEN_H

#include "ngi/adv/anigames/model/yeardata.h"
#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/list.h"
#include "ngi/adv/anigames/ui/tabbar.h"

namespace NGI {

namespace AniGames {

struct FundRecord;
class MapObject;

// The frame of a page of the statistics and its heading (StatsChart_ctor 443930, vtable 470F58)
class StatsChart : public Control {
public:
	explicit StatsChart(Control *parent);
	// StatsChart_dtor (443970)
	~StatsChart() override;

	// slot 15, StatsChart_layout (443A30): the heading; the pages add their own controls
	virtual void layout();
	// StatsChart_refresh (443A10)
	void refresh();

protected:
	// StatsChart_drawFrame (4439D0)
	void drawFrame();

	TextBox *_header = nullptr;
};

// The lines over a time: values in a frame with a grid (StatsChartPlot_ctor 443B50, vtable 470F98)
class StatsChartPlot : public Control {
public:
	explicit StatsChartPlot(Control *parent, const Area &area);
	// StatsChartPlot_dtor (443D60)
	~StatsChartPlot() override;

	// StatsChartPlot_draw (443E40)
	void paint() override;

	// StatsChartPlot_setSize (444320), setValue (444470), calcMax (444490), setSeriesVisible (444590)
	void setSize(int series, int points);
	void setValue(int series, int point, float value) { _values[series][point] = value; }
	void calcMax();
	void setSeriesVisible(int series, bool visible);
	// StatsChartPlot_setGrid (4445D0), setSeriesColour (4445F0), setCount (444610), update (444620)
	void setGrid(int x, int y) {
		_gridX = x;
		_gridY = y;
	}
	void setSeriesColour(int series, uint color) { _colors[series] = color; }
	void setCount(int count) { _count = count; }
	void update();

	uint32 visibleMask() const { return _mask; }
	int points() const { return _points; }
	int count() const { return _count; }
	float maximum() const { return _max; }
	float value(int series, int point) const { return _values[series][point]; }
	uint color(int series) const { return _colors[series]; }
	const TextBox *maxLabel() const { return _maxLabel; }

private:
	// StatsChartPlot_drawSeries (443FF0), StatsChartPlot_drawGrid (444170)
	void drawSeries(int series);
	void drawGrid();

	TextBox *_maxLabel;
	TextBox *_zeroLabel;
	uint32 _mask = 0;
	Common::Array<Common::Array<float> > _values;
	int _series = 0;
	int _points = 0;
	float _max = 0;
	int _gridX = 0;
	int _gridY = 0;
	Common::Array<uint> _colors;
	int _count = 0;
	bool _drawGrid = true;
};

// The chooser of a month, a year or the whole time (TimelineSelector_ctor 447E30, vtable 471448)
class TimelineSelector : public Widget {
public:
	enum Mode {
		kMonth = 0,
		kDecade = 1,
		kAll = 2
	};

	TimelineSelector(Control *parent, const Area &area, const char *tooltipKey);

	// TimelineSelector_paint (447F40), TimelineSelector_onClick (448350)
	void paint() override;
	bool onLeftDown(const MouseEvent &event) override;

	// TimelineSelector_select (448520): the parent hears a change
	bool select(int mode, int index);
	int mode() const { return _mode; }
	int index() const { return _index; }

private:
	// TimelineSelector_drawNumber (4482B0), TimelineSelector_hitTest (4483A0)
	void drawNumber(int number, int left, int right, int top, int bottom, bool selected);
	bool selectHit(const MouseEvent &event);

	int _mode = -1;
	int _index = -1;
};

// A page of lines: a button per series, the plot and the timeline (StatsScreen_ctor 4446E0)
class StatsSeriesPage : public StatsChart {
public:
	StatsSeriesPage(Control *parent, int series);
	// StatsScreen_dtor (444730)
	~StatsSeriesPage() override;

	// StatsScreen_layout (444810), StatsScreen_draw (444CF0), StatsScreen_onEvent (444E20)
	void layout() override;
	void paint() override;
	void onCommand(Control *child, int code) override;

	const StatsChartPlot *plot() const { return _plot; }
	const TimelineSelector *timeline() const { return _timeline; }
	int series() const { return _series; }

protected:
	// the slots 16 to 22: the number of the record of the series, its colour, picture, text key, state
	virtual int rowField(int row) const = 0;
	virtual uint rowColor(int row) const = 0;
	virtual int rowIcon(int row) const = 0;
	virtual const char *rowKey(int row) const = 0;
	virtual bool rowEnabled(int row) const = 0;
	virtual bool rowVisible(int row) const = 0;
	virtual void setRowVisible(int row, bool visible) = 0;

private:
	// StatsScreen_loadSeries (444F00)
	void loadSeries();
	void setTitle();

	int _series;
	Common::Array<ToggleButton *> _buttons;
	StatsChartPlot *_plot = nullptr;
	TimelineSelector *_timeline = nullptr;
	TextBox *_ranges[3];
	TextBox *_title = nullptr;

	// dword_4831B0 and dword_4831B4: the time that was chosen last
	static int _mode;
	static int _index;
};

// The animals (StatSpeciesPage_ctor 446210, vtable at 47x)
class StatsSpeciesPage : public StatsSeriesPage {
public:
	explicit StatsSpeciesPage(Control *parent) : StatsSeriesPage(parent, 4) {}

	static bool visible(int row) { return _visible[row]; }

protected:
	int rowField(int row) const override;
	uint rowColor(int row) const override;
	int rowIcon(int row) const override;
	const char *rowKey(int row) const override;
	bool rowEnabled(int row) const override;
	bool rowVisible(int row) const override { return _visible[row]; }
	void setRowVisible(int row, bool visible) override { _visible[row] = visible; }

private:
	// byte_47F3B8
	static bool _visible[4];
};

// The accounts (StatAccountPage_ctor 446350, vtable 471288)
class StatsAccountPage : public StatsSeriesPage {
public:
	explicit StatsAccountPage(Control *parent) : StatsSeriesPage(parent, 6) {}

	static bool visible(int row) { return _visible[row]; }

protected:
	int rowField(int row) const override;
	uint rowColor(int row) const override;
	int rowIcon(int row) const override;
	const char *rowKey(int row) const override;
	bool rowEnabled(int row) const override;
	bool rowVisible(int row) const override { return _visible[row]; }
	void setRowVisible(int row, bool visible) override { _visible[row] = visible; }

private:
	// byte_47F3BC
	static bool _visible[6];
};

// A row of the table of accounts: balance, income and expense (StatRow_ctor 445060, vtable 471034)
class StatRow : public Label {
public:
	StatRow(Control *parent, int account);

	// StatRow_paint (4451B0)
	void paint() override;

	int account() const { return _account; }
	int income() const { return _income; }
	int expense() const { return _expense; }

private:
	// StatRow_compute (445340)
	void compute();

	int _account;
	int _income = 0;
	int _expense = 0;
};

// The numbers of the animals and of the accounts (StatTotalsPage_ctor 446470, vtable 4712E8)
class StatsTotalsPage : public StatsChart {
public:
	explicit StatsTotalsPage(Control *parent) : StatsChart(parent) {}
	// StatTotalsPage_dtor (4464B0)
	~StatsTotalsPage() override;

	// StatTotalsPage_build (4465E0)
	void layout() override;

	ItemList *list() const { return _list; }
	const TextBox *label(int index) const { return _labels[index]; }
	const TextBox *value(int index) const { return _values[index]; }

private:
	// StatTotalsPage_addLabelValue (446EC0): the rectangle is the one of the label
	void addLabelValue(int index, const Area &area, const char *key, int value);

	TextBox *_quantity = nullptr;
	TextBox *_members = nullptr;
	TextBox *_labels[6];
	TextBox *_values[6];
	TextBox *_bar = nullptr;
	TextBox *_accountBox = nullptr;
	ItemList *_list = nullptr;
	TextBox *_barTop = nullptr;
	TextBox *_barBottom = nullptr;
	ListBox *_columns = nullptr;
};

// A page with a list under a heading (StatListPage_ctor 4479B0, vtable 4713C8)
class StatsListPage : public StatsChart {
public:
	explicit StatsListPage(Control *parent) : StatsChart(parent) {}
	// StatListPage_dtor (4479F0)
	~StatsListPage() override;

	// StatListPage_build (447AA0), StatListPage_onCommand (447D90)
	void layout() override;
	void onCommand(Control *child, int code) override;

	ScrollList *list() const { return _list; }
	VSlider *slider() const { return _slider; }

protected:
	// the slots 16 to 19: the rows, the selected row, the key of the heading
	virtual void fillRows() = 0;
	virtual void setSelected(int row) = 0;
	virtual int selected() const = 0;
	virtual const char *titleKey() const = 0;

	TextBox *_heading = nullptr;
	VSlider *_slider = nullptr;
	StripedList *_list = nullptr;
	TextBox *_barTop = nullptr;
	TextBox *_barBottom = nullptr;
	ListBox *_columns = nullptr;
};

// A row of a map object: what it is, the account and the cost (StatObjectRow_ctor 4454A0)
class StatObjectRow : public Label {
public:
	StatObjectRow(Control *parent, const Common::String &account, const Common::String &cost);

	// StatObjectRow_paint (4456C0)
	void paint() override;

	const Common::String &account() const { return _account; }
	const Common::String &cost() const { return _cost; }

private:
	Common::String _account;
	Common::String _cost;
};

// The objects that are running (StatObjectsPage_ctor 4470B0, vtable 471328)
class StatsObjectsPage : public StatsListPage {
public:
	explicit StatsObjectsPage(Control *parent) : StatsListPage(parent) {}

	// StatObjectsPage_build (447100)
	void layout() override;

protected:
	void fillRows() override;
	void setSelected(int row) override { _selected = row; }
	int selected() const override { return _selected; }
	const char *titleKey() const override { return "txt_stat_nat"; }

private:
	// StatObjectsPage_addRow (447320)
	void addRow(MapObject *object, int deal, int amount);

	// dword_4831C0
	static int _selected;
};

// A row of a fund: the amount, the account, the state and the chance (StatFundRow_ctor 445790)
class StatFundRow : public Label {
public:
	StatFundRow(Control *parent, int index);

	// StatFundRow_paint (445890)
	void paint() override;

private:
	int _index;
	const FundRecord *_record;
};

// The funds (StatFundsPage_ctor 4477A0, vtable 471378)
class StatsFundsPage : public StatsListPage {
public:
	explicit StatsFundsPage(Control *parent) : StatsListPage(parent) {}

	// StatFundsPage_build (4477F0)
	void layout() override;

protected:
	void fillRows() override;
	void setSelected(int row) override { _selected = row; }
	int selected() const override { return _selected; }
	const char *titleKey() const override { return "txt_stat_fan"; }

private:
	// dword_4831C4
	static int _selected;
};

// The window of the statistics with a tab for each page (StatScreen_ctor 445CE0, object 482E70)
class StatScreen : public Dialog {
public:
	StatScreen();
	// StatScreen_dtor (445D60)
	~StatScreen() override;

	// the getter of 41E3B0 and Screen_show
	static void show();
	static StatScreen *instance() { return _instance; }

	// StatScreen_createButtons (445DF0), StatScreen_close (445F10), StatScreen_onCommand (445F50)
	void createButtons() override;
	void onClose() override;
	void onCommand(Control *child, int code) override;

	StatsChart *page() const { return _page; }
	TabBar *tabs() const { return _tabs; }

private:
	// StatScreen_selectTab (445F80)
	void selectTab(int tab);

	TabBar *_tabs = nullptr;
	StatsChart *_page = nullptr;

	// dword_4831BC
	static int _tab;
	static StatScreen *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
