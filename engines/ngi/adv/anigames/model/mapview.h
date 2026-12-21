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

#ifndef NGI_ANIGAMES_MODEL_MAPVIEW_H
#define NGI_ANIGAMES_MODEL_MAPVIEW_H

#include "common/array.h"
#include "common/rect.h"
#include "common/stream.h"
#include "common/str.h"

#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/timer.h"
#include "ngi/adv/anigames/model/dealtable.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/status.h"

namespace NGI {

namespace AniGames {

// The layers of the map (ViewFlags 482CD0, ctor 421D90): the low five bits are one animal layer
class ViewFlags {
public:
	enum Flag {
		kLeopard = 0x1,
		kMuskDeer = 0x2,
		kRoeDeer = 0x4,
		kDeer = 0x8,
		kPoachers = 0x10,
		kAnimals = 0x1F,
		kFire = 0x20,
		kTerrain = 0xC0,
		kLines = 0x40,
		kLabels = 0x80,
		kStatusEco = 0x200,
		kStatusSchool = 0x400,
		kStatusPark = 0x800,
		kSelectMarker = 0x10000,
		kMarkerReserve = 0x80000,
		kReserveLabels = 0x200000,
		kStatusGrant = 0x800000,
		kScenario = 0x1000000,
		kOverview = 0x2000000,
		// the layers of the deals (0x6F100): one of them at a time
		kDealLayers = 0x6F100,
		kDefault = 47779553
	};

	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onViewFlagsChanged(const ViewFlags *flags) = 0;
	};

	void addObserver(Observer *observer) { _observers.push_back(observer); }
	void removeObserver(Observer *observer);

	uint32 flags() const { return _flags; }
	bool overview() const { return (_flags & kOverview) != 0; }
	// ViewFlags_getCellPixels (421FF0)
	int cellPixels() const { return overview() ? 12 : 36; }
	// ViewFlags_set (421ED0)
	void set(uint32 mask, bool on);
	// ViewFlags_toggle (421F60)
	void toggle(uint32 mask);
	// ViewFlags_serialize (422010)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	void notify();

	uint32 _flags = kDefault;
	Common::Array<Observer *> _observers;
};

// The part of the map the screen shows (MapView 482CCC, ctor 422460)
class MapView : public Ticker {
public:
	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onMapMoved(const MapView *view) = 0;
	};

	enum {
		kMapSize = 2304,
		kMaxX = 1553,
		kMaxY = 1583
	};

	// the smooth scroll of the keys of Leo.ini is read by the application
	MapView(const HiResTimer *timer, const ViewFlags *flags, bool smoothNav, bool smoothLay);

	void addObserver(Observer *observer) { _observers.push_back(observer); }

	int x() const { return _x; }
	int y() const { return _y; }
	bool scrolling() const { return _scrolling; }
	bool smoothLayers() const { return _smoothLayers; }
	bool smoothNav() const { return _smoothNav; }
	void setSmoothNav(bool on) { _smoothNav = on; }
	void setSmoothLayers(bool on) { _smoothLayers = on; }
	const Common::Point &target() const { return _to; }

	// MapView_scrollBy (4226F0), MapView_scrollByPoint (422800)
	void scrollBy(int dx, int dy, bool smooth);
	// MapView_centerOn (422910): the map point is the centre of the 751 x 721 window
	void centerOn(int x, int y, bool smooth);
	// MapView_clampPoint (422680): the point inside the scroll range, true when it is not the origin
	bool clampPoint(int x, int y, int &outX, int &outY) const;
	// MapView_mapToScreen (422A20), MapView_screenToCell (422AE0), MapView_cellToScreen (422BA0)
	Common::Point mapToScreen(int x, int y) const;
	Common::Point screenToCell(int x, int y) const;
	Common::Point cellToScreen(int cellX, int cellY) const;
	// pixelToCell (422AA0)
	static Common::Point pixelToCell(int x, int y) { return Common::Point(x / 36, y / 36); }

	// MapView_update (422C30), the slot 0 of the frame list
	void tick() override;
	// MapView_serialize (422D30)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	void notify();

	const HiResTimer *_timer;
	const ViewFlags *_flags;
	Common::Array<Observer *> _observers;
	int _x = 837;
	int _y = 713;
	bool _scrolling = false;
	bool _smoothNav;
	bool _smoothLayers;
	// +32: the tick the scroll started, +48 the point it started at, +56 the point it goes to
	uint64 _stamp = 0;
	Common::Point _from;
	Common::Point _to;
	// +40: the seconds of the scroll
	float _duration = 0.6f;
};

// The lines of the status bar (StatusText 482CAC, ctor 422E20): the text is split at the bars
class StatusText {
public:
	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onStatusChanged(const StatusText *status) = 0;
	};

	void addObserver(Observer *observer) { _observers.push_back(observer); }

	// StatusText_set (422FC0)
	void set(const Common::String &text);
	// StatusText_clear (423030)
	void clear();

	const Common::Array<Common::String> &lines() const { return _lines; }

private:
	Common::Array<Common::String> _lines;
	Common::Array<Observer *> _observers;
};

// The cell under the centre of the view tells the ambient music (CellCursor 482C9C, ctor 416180)
class CellCursor : public MapView::Observer, public ViewFlags::Observer {
public:
	class Host {
	public:
		virtual ~Host() {}

		// AmbientMusic_switch (413DF0): the environment, 3 on the overview
		virtual void switchEnvironment(int environment) {}
	};

	CellCursor(const MapView *view, const ViewFlags *flags, const Grid *grid, Host *host) : _view(view), _flags(flags), _grid(grid), _host(host) {}

	// CellCursor_update (416240): the view that scrolls waits for its end
	void onMapMoved(const MapView *view) override;
	void onViewFlagsChanged(const ViewFlags *flags) override;
	// CellCursor_update2 (416320)
	void update();

	int environment() const { return _environment; }

private:
	const MapView *_view;
	const ViewFlags *_flags;
	const Grid *_grid;
	Host *_host;
	int _environment = 5;
};

// The objects of the map under the pointer and the selection of them (MapObjects 439340 to 4396E0)
class MapQuery {
public:
	struct Env {
		MapView *_view = nullptr;
		ViewFlags *_flags = nullptr;
		MapObjects *_objects = nullptr;
		Grid *_grid = nullptr;
		ScenarioState *_state = nullptr;
		DealTable *_table = nullptr;
		// the font of the labels (id 2) and ngiGetTextWidth
		const FontData *_labelFont = nullptr;
		int (*_textWidth)(const FontData *font, const char *text) = nullptr;
	};

	explicit MapQuery(const Env &env) : _env(env) {}

	// MapObjects_hasCell (4394C0): the cell under the point carries the mark
	bool hasCell(int x, int y) const;
	// MapObjects_pickAt (439520)
	MapObject *pickAt(int x, int y) const;
	// MapObjects_toggleSelection (439340)
	bool toggleSelection(int x, int y, bool additive);
	// MapObjects_clearSelection (4392F0)
	void clearSelection();
	// MapObjects_hasAny (4396E0)
	bool hasAny() const;
	// the code at 4393D0: the object takes part in the deal of the scenario
	bool takesPart(const MapObject *object) const;
	// MapObject_hitTest (43B370, 43BBE0): the label of a village, the cells of a reserve
	bool hitTest(const MapObject *object, int x, int y) const;

private:
	Env _env;
};

// The rectangle that the player drags over the map (Selection 482CC4, ctor 41F8E0)
class Selection {
public:
	struct Env {
		MapView *_view = nullptr;
		Grid *_grid = nullptr;
		ScenarioState *_state = nullptr;
		DealTable *_table = nullptr;
		const MathConstants *_math = nullptr;
		StatusText *_status = nullptr;
		// the text of txt_poa_eff
		Common::String _effectText;
	};

	explicit Selection(const Env &env) : _env(env) {}

	// Selection_clear (41FCD0)
	void clear() {
		_hidden = true;
		_single = false;
	}
	// Selection_begin (41FAF0): the point is on the screen, shift keeps the marks
	bool begin(int x, int y, bool keep);
	// Selection_end (41FB90)
	bool end(int x, int y);
	// Selection_move (41FC50)
	bool move(int x, int y);
	// Selection_getPixelRect (41FCE0)
	Common::Rect pixelRect() const;
	// Selection_updateStatusText (41FDF0)
	void updateStatusText();
	// Selection_serialize (41FDB0)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	bool hidden() const { return _hidden; }
	// the byte +5: a click selects one cell (scenario 27)
	void setSingle(bool single) { _single = single; }
	bool single() const { return _single; }
	const Common::Point &start() const { return _start; }
	const Common::Point &finish() const { return _end; }

private:
	Env _env;
	bool _hidden = false;
	bool _single = false;
	Common::Point _start;
	Common::Point _end;
	Common::Point _anchor;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
