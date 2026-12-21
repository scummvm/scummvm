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

#ifndef NGI_ANIGAMES_UI_MAPSCREEN_H
#define NGI_ANIGAMES_UI_MAPSCREEN_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/mappainter.h"

namespace NGI {

namespace AniGames {

// What makes the map screens draw again: the layers, the view, the grid and the objects of the map
class MapObservers : public ViewFlags::Observer, public MapView::Observer, public Grid::Observer, public MapObjects::Observer {
public:
	void onViewFlagsChanged(const ViewFlags *flags) override { markDirty(); }
	void onMapMoved(const MapView *view) override { markDirty(); }
	void onGridChanged(const Grid *grid) override { markDirty(); }
	void onObjectsChanged(MapObjects *objects) override { markDirty(); }

protected:
	virtual void markDirty() = 0;
};

// A button with two lines of text on the picture (TtButtonTwoText_ctor 4167F0)
class TtButtonTwoText : public Button {
public:
	TtButtonTwoText(Control *parent, const Area &area, const char *tooltipKey);

	// TtButtonTwoText_draw (416AA0)
	void paint() override;

protected:
	// the observers: the button waits for the end of a scenario (TtButton_thunkUpdate 416B80)
	void update();
	virtual void refreshText() = 0;

	Common::String _first;
	Common::String _second;
	// the offsets of the lines: from the top and from the right edge
	int _offsetY = 0;
	int _offsetX = 0;
};

// The number of the leopards (TtDeals1_ctor 41A670)
class TtDeals1 : public TtButtonTwoText, public LeoStatus::Observer {
public:
	explicit TtDeals1(Control *parent);

	void onLeoChanged(const LeoStatus *status) override { update(); }

private:
	// TtDeals1_refreshText (41A870)
	void refreshText() override;
};

// The money (TtDeals2_ctor 416BE0)
class TtDeals2 : public TtButtonTwoText, public Funds::Observer {
public:
	explicit TtDeals2(Control *parent);

	void onFundsChanged(const Funds *funds) override { update(); }

private:
	// TtDeals2_refreshText (416E30)
	void refreshText() override;
};

// The members (TtDeals3_ctor 41C340)
class TtDeals3 : public TtButtonTwoText, public Funds::Observer {
public:
	explicit TtDeals3(Control *parent);

	void onFundsChanged(const Funds *funds) override { update(); }

private:
	// TtDeals3_refreshText (41C540)
	void refreshText() override;
};

// A button that waits for the end of a scenario (TtPlain_ctor 41CDB0)
class TtPlain : public Button, public ScenarioState::Observer {
public:
	TtPlain(Control *parent, const Area &area, const char *tooltipKey);

	// TtPlain_thunkUpdate (41CEE0)
	void onScenarioChanged(const ScenarioState *state) override;
};

// The way back to the goal of the scenario (TtMapBack_ctor 416580)
class TtMapBack : public Button, public ScenarioState::Observer {
public:
	explicit TtMapBack(Control *parent);

	// TtMapBack_thunkUpdate (4166F0)
	void onScenarioChanged(const ScenarioState *state) override;
	// ThunkTo42D080 (416740)
	void onClick() override;
};

// The buttons of the left side of the map screen (MapScreenButtons_ctor 41AB70)
class MapScreenButtons : public Widget {
public:
	explicit MapScreenButtons(Control *parent);

	// MapScreenButtons_draw (41AF10)
	void paint() override;
	// MapScreenButtons_onButton (41AF30)
	void onCommand(Control *child, int code) override;

private:
	Picture *_picture;
};

// The button of the statistics (TtStats_ctor 41E250)
class TtStats : public Button {
public:
	explicit TtStats(Control *parent);

	// TtStats_draw (41E320)
	void paint() override;
	// TtStats_onClick (41E360)
	void onClick() override;
};

// The picture of the layer of the deals (TtSurvey_ctor 416FF0)
class TtSurvey : public Control {
public:
	explicit TtSurvey(Control *parent);

	// TtSurvey_draw (417160)
	void paint() override;

private:
	// TtSurvey_pickState (417240)
	bool pickState();

	Picture *_picture;
	int _frameHeight = 75;
	int _frame = -1;
};

// The colours of the layer of the animals (LegendPanel_ctor 4193D0)
class LegendPanel : public Control, public ViewFlags::Observer, public Grid::Observer {
public:
	explicit LegendPanel(Control *parent);

	// LegendPanel_draw (4196B0)
	void paint() override;
	// LegendPanel_update (419980)
	void update();
	void onViewFlagsChanged(const ViewFlags *flags) override { update(); }
	void onGridChanged(const Grid *grid) override { update(); }

private:
	Picture *_left;
	Picture *_right;
	int _species = -1;
	uint32 _colors[10];
	Common::String _maximum;
};

// The calendar with the graph of the leopards (CalendarPanel_ctor 419F60)
class CalendarPanel : public Widget, public GameClock::Listener {
public:
	explicit CalendarPanel(Control *parent);

	// CalendarPanel_draw (41A1F0)
	void paint() override;
	// CalendarPanel_onMouse (41A5C0)
	void onClockEvent(GameClock *clock, int events) override;

private:
	Picture *_seasons;
	Picture *_months;
	Picture *_frame;
};

// The speed of the game (SpeedRuler_ctor 41E6E0)
class SpeedRuler : public Widget, public GameClock::Listener {
public:
	explicit SpeedRuler(Control *parent);

	// SpeedRuler_draw (41E900)
	void paint() override;
	// SpeedRuler_onMouseDown (41E9A0), SpeedRuler_onMouseUp (41EA50), SpeedRuler_onMouseMove (41EAE0)
	bool onLeftDown(const MouseEvent &event) override;
	bool onLeftUp(const MouseEvent &event) override;
	bool onMouseMove(const MouseEvent &event) override;
	// SpeedRuler_onClockEvent (41EB70)
	void onClockEvent(GameClock *clock, int events) override;

private:
	// the speed of the row of the pointer
	static int speedAt(int y);

	Picture *_background;
	Picture *_knob;
	int _speed;
};

// The status line at the bottom (StatusBar_ctor 41E420)
class StatusBar : public Control, public StatusText::Observer {
public:
	explicit StatusBar(Control *parent);

	// StatusBar_draw (41E5C0)
	void paint() override;
	// Widget_setDirty19 (41E640)
	void onStatusChanged(const StatusText *status) override { _dirty = true; }
};

// The switch between the detail map and the overview (ZoomToggle_ctor 41EBE0)
class ZoomToggle : public Button {
public:
	explicit ZoomToggle(Control *parent);

	// ZoomToggle_hitTest (41ECD0)
	bool hitTest(int x, int y) const override;
	// ZoomToggle_getPictureIndex (41ED00)
	int state() const override;
	// ZoomToggle_onClick (41ED40)
	void onClick() override;

private:
	Area _hit;
};

// The small map with the window of the view (MiniMap_ctor 41C6F0)
class MiniMap : public Widget, public MapObservers {
public:
	explicit MiniMap(Control *parent);

	// MiniMap_draw (41C9F0)
	void paint() override;
	// MiniMap_onMouseDown (41CB80), MiniMap_onMouseUp (41CC80), MiniMap_onMouseMove (41CCD0)
	bool onLeftDown(const MouseEvent &event) override;
	bool onLeftUp(const MouseEvent &event) override;
	bool onMouseMove(const MouseEvent &event) override;

protected:
	void markDirty() override { _dirty = true; }

private:
	Picture *_map;
	Picture *_frame;
	int _lastX = 0;
	int _lastY = 0;
	Area _window;
	// false while the window is dragged
	bool _idle = true;
	ZoomToggle *_zoom;
};

// The map of the game (MapScreen_ctor 41B230)
class MapScreen : public Widget, public MapObservers {
public:
	enum Mode {
		kIdle = 0,
		kSelecting = 1,
		kEdgeWait = 2,
		kEdgeScroll = 3,
		kOverCell = 4,
		kOverObject = 5
	};

	explicit MapScreen(Control *parent);

	// slot 0: the control and MapScreen_updateAutoScroll (41BF00)
	void tick() override;
	// MapScreen_draw (41B620)
	void paint() override;
	// MapScreen_onMouseDown (41B700), MapScreen_onMouseUp (41B940), MapScreen_onClick (41B9B0)
	bool onLeftDown(const MouseEvent &event) override;
	bool onLeftUp(const MouseEvent &event) override;
	bool onRightDown(const MouseEvent &event) override;
	// MapScreen_onMouseMove (41BA60), MapScreen_onWheel (41BBD0), MapScreen_onKey (41BC90)
	bool onMouseMove(const MouseEvent &event) override;
	bool onMouseWheel(const MouseEvent &event) override;
	bool onKeyDown(const KeyEvent &event) override;

	int mode() const { return _mode; }

protected:
	void markDirty() override { _dirty = true; }

private:
	// MapScreen_isOverBackground (41BE60)
	bool isOverBackground(int x, int y) const;
	void endHover();
	// MapScreen_updateAutoScroll (41BF00)
	void updateAutoScroll();

	Common::ScopedPtr<MapPainter> _painter;
	Picture *_detail;
	Picture *_overview;
	Picture *_frameRight;
	Picture *_frameLeft;
	int _mode = kIdle;
	uint64 _stamp = 0;
	float _period = 0.3f;
	CalendarPanel *_calendar;
	SpeedRuler *_ruler;
	TtStats *_stats;
	LegendPanel *_legend;
	TtSurvey *_survey;
};

// The buttons of the right side (FilterPanel_ctor 41D6F0)
class FilterPanel : public Widget, public ViewFlags::Observer {
public:
	explicit FilterPanel(Control *parent);

	// FilterPanel_draw (41DDC0)
	void paint() override;
	// FilterPanel_onCommand (41DE00)
	void onCommand(Control *child, int code) override;
	// FilterPanel_onFlagsChanged (41E130)
	void onViewFlagsChanged(const ViewFlags *flags) override { syncChecks(); }

private:
	// FilterPanel_syncChecks (41E010)
	void syncChecks();

	Picture *_picture;
	ToggleButton *_toggles[7];
	Button *_deals;
};

// The screen of the game (StrategyScreen_ctor 41CF30)
class StrategyScreen : public Widget {
public:
	StrategyScreen();

	// StrategyScreen_draw (41D160)
	void paint() override;
	// StrategyScreen_onKey (41D190)
	bool onKeyDown(const KeyEvent &event) override;

	MapScreen *mapScreen() const { return _map; }

private:
	MapScreen *_map;
	MiniMap *_mini;
	MapScreenButtons *_buttons;
	FilterPanel *_filters;
	StatusBar *_status;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
