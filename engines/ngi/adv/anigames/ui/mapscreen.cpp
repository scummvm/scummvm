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

#include "ngi/adv/anigames/ui/mapscreen.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

MapContext &map() {
	return *ui()->map();
}

enum {
	// the virtual keys of the screens
	kVkTab = 9,
	kVkShift = 16,
	kVkPause = 0x13,
	kVkEscape = 0x1B,
	kVkLeft = 0x25,
	kVkUp = 0x26,
	kVkRight = 0x27,
	kVkDown = 0x28,
	kVkMultiply = 0x6A,
	kVkAdd = 0x6B,
	kVkSubtract = 0x6D,
	kVkF1 = 0x70,
	kVkF5 = 0x74,
	kVkF6 = 0x75,
	kShift = 4
};

// the window where the pointer does not scroll the map (the rectangle at 482E40)
enum {
	kEdgeLeft = 2,
	kEdgeTop = 2,
	kEdgeRight = 1022,
	kEdgeBottom = 766
};

bool inEdges(int x, int y) {
	return x >= kEdgeLeft && x < kEdgeRight && y >= kEdgeTop && y < kEdgeBottom;
}

}

// MapScreen_ctor (41B230)
MapScreen::MapScreen(Control *parent) : Widget(parent, Area(217, 3, 968, 724), nullptr, nullptr, false) {
	MapContext &m = map();

	m._flags->addObserver(this);
	m._view->addObserver(this);
	m._grid->addObserver(this);
	m._objects->addObserver(this);
	_detail = ui()->resources().getImage(0);
	_overview = ui()->resources().getImage(1);
	_frameLeft = ui()->resources().getImage(3);
	_frameRight = ui()->resources().getImage(4);
	_painter.reset(new MapPainter(&m, &ui()->screen()));
	_calendar = new CalendarPanel(this);
	_ruler = new SpeedRuler(this);
	_legend = new LegendPanel(this);
	_stats = new TtStats(this);
	_survey = new TtSurvey(this);
}

// MapScreen_draw (41B620)
void MapScreen::paint() {
	Screen &screen = ui()->screen();

	screen.pushClipRect(217, 3, 968, 724);

	if (map()._flags->overview()) {
		_overview->setOrigin(217, 3);
		screen.putPicture(_overview);
	} else {
		const Common::Point origin = map()._view->mapToScreen(0, 0);

		_detail->setOrigin(origin.x, origin.y);
		screen.putPicture(_detail);
	}

	screen.setScan(true);
	_painter->draw();
	Control::paint();
	screen.putPicture(_frameLeft);
	screen.putPicture(_frameRight);
	screen.setScan(false);
	screen.popClipRect();
}

// MapScreen_isOverBackground (41BE60)
bool MapScreen::isOverBackground(int x, int y) const {
	if (!_frameRight->isTransparent(x, y) || !_frameLeft->isTransparent(x, y))
		return false;

	if (_calendar->hitTest(x, y) || _ruler->hitTest(x, y) || _stats->hitTest(x, y))
		return false;

	if (_legend->visible() && _legend->hitTest(x, y))
		return false;

	return !(_survey->visible() && _survey->hitTest(x, y));
}

void MapScreen::endHover() {
	_mode = kIdle;
	ui()->dispatcher().setCapture(nullptr);
	ui()->cursors().pop();
}

// MapScreen_onMouseDown (41B700)
bool MapScreen::onLeftDown(const MouseEvent &event) {
	MapContext &m = map();
	const bool shift = (event._wParam & kShift) != 0;

	if (event._capture == static_cast<InputListener *>(this)) {
		if (_mode == kOverCell) {
			endHover();
			m._host->showTerra();

			return true;
		}

		if (_mode != kOverObject)
			return false;

		endHover();

		if (m._state->_running) {
			const DealInfo *info = m._table->find(m._state->_id);

			if (info && info->_mode != 2 && m._query->toggleSelection(event._x, event._y, shift)) {
				_dirty = true;

				return true;
			}
		} else {
			MapObject *object = m._query->pickAt(event._x, event._y);

			if (object && object->_type == MapObject::kVillage)
				m._host->showVillage(object);
		}

		return true;
	}

	if (event._capture || !hitTest(event._x, event._y) || !isOverBackground(event._x, event._y) || _mode != kIdle)
		return false;

	if (m._state->_running) {
		const DealInfo *info = m._table->find(m._state->_id);

		if (info && info->_mode != 2) {
			if (!shift)
				m._query->clearSelection();

			return true;
		}

		if (m._state->_id == 27)
			m._selection->setSingle(true);
	}

	_mode = kSelecting;
	ui()->dispatcher().setCapture(this);
	ui()->cursors().push(CursorStack::kArea, true);

	if (m._selection->begin(event._x, event._y, shift))
		_dirty = true;

	return true;
}

// MapScreen_onMouseUp (41B940)
bool MapScreen::onLeftUp(const MouseEvent &event) {
	if (event._capture != static_cast<InputListener *>(this) || _mode != kSelecting)
		return false;

	endHover();

	if (map()._selection->end(event._x, event._y))
		_dirty = true;

	return true;
}

// MapScreen_onClick (41B9B0)
bool MapScreen::onRightDown(const MouseEvent &event) {
	if (event._capture != static_cast<InputListener *>(this))
		return false;

	if (_mode == kOverCell) {
		endHover();
		map()._host->showTerra();

		return true;
	}

	if (_mode != kOverObject)
		return false;

	endHover();

	MapObject *object = map()._query->pickAt(event._x, event._y);

	if (object && object->_type == MapObject::kVillage)
		map()._host->showVillage(object);

	return true;
}

// MapScreen_onMouseMove (41BA60)
bool MapScreen::onMouseMove(const MouseEvent &event) {
	MapContext &m = map();

	if (event._capture != static_cast<InputListener *>(this)) {
		if (hitTest(event._x, event._y) && isOverBackground(event._x, event._y) && _mode == kIdle) {
			if (m._query->hasCell(event._x, event._y) || m._query->pickAt(event._x, event._y)) {
				_mode = m._query->hasCell(event._x, event._y) ? kOverCell : kOverObject;
				ui()->dispatcher().setCapture(this);
				ui()->cursors().push(CursorStack::kFinger, true);

				return true;
			}
		}

		return Widget::onMouseMove(event);
	}

	if (_mode != kSelecting) {
		if (_mode == kOverCell) {
			if (!m._query->hasCell(event._x, event._y)) {
				endHover();

				return true;
			}
		} else if (_mode == kOverObject && !m._query->pickAt(event._x, event._y)) {
			endHover();

			return true;
		}

		return Widget::onMouseMove(event);
	}

	if (m._selection->move(event._x, event._y))
		_dirty = true;

	return true;
}

// MapScreen_onWheel (41BBD0)
bool MapScreen::onMouseWheel(const MouseEvent &event) {
	if (event._capture == static_cast<InputListener *>(this) && (_mode == kOverCell || _mode == kOverObject))
		endHover();

	if (_mode == kIdle) {
		const int16 delta = (int16)(event._wParam >> 16);
		const bool overview = map()._flags->overview();

		if (delta > 0) {
			if (!overview)
				return false;
		} else if (delta < 0) {
			if (overview)
				return false;
		} else {
			return false;
		}

		map()._flags->toggle(ViewFlags::kOverview);
	}

	return false;
}

// MapScreen_onKey (41BC90)
bool MapScreen::onKeyDown(const KeyEvent &event) {
	MapContext &m = map();

	if ((_mode == kOverCell || _mode == kOverObject) && ui()->dispatcher().capture() == static_cast<InputListener *>(this) && event._wParam != kVkShift)
		endHover();

	const int step = 16 * ((m._flags->overview() ? 1 : 0) | 2);

	switch (event._wParam) {
	case kVkTab:
		if (_mode == kIdle)
			m._flags->toggle(ViewFlags::kOverview);

		return true;

	case kVkLeft:
		if (_mode == kIdle)
			m._view->scrollBy(-step, 0, false);

		return true;

	case kVkUp:
		if (_mode == kIdle)
			m._view->scrollBy(0, -step, false);

		return true;

	case kVkRight:
		if (_mode == kIdle)
			m._view->scrollBy(step, 0, false);

		return true;

	case kVkDown:
		if (_mode == kIdle)
			m._view->scrollBy(0, step, false);

		return true;

	default:
		return false;
	}
}

void MapScreen::tick() {
	Control::tick();
	updateAutoScroll();
}

// MapScreen_updateAutoScroll (41BF00)
void MapScreen::updateAutoScroll() {
	MapContext &m = map();
	const HiResTimer &timer = ui()->app().timer();
	const Dispatcher &dispatcher = ui()->dispatcher();
	const bool away = inEdges(dispatcher.mouseX(), dispatcher.mouseY()) || dispatcher.capture() || m._flags->overview();

	switch (_mode) {
	case kIdle:
		if (!away) {
			_mode = kEdgeWait;
			_stamp = timer.ticks();
			_period = 0.4f;
		}

		break;

	case kEdgeWait:
		if (away) {
			_mode = kIdle;
		} else if ((double)(int64)(timer.ticks() - _stamp) * timer.scale() >= _period) {
			_mode = kEdgeScroll;
			_stamp = timer.ticks();
			_period = 0.1f;
			ui()->cursors().push(9, true);
		}

		break;

	case kEdgeScroll: {
		if (away) {
			_mode = kIdle;
			ui()->cursors().pop();

			return;
		}

		int step = (int)((double)(int64)(timer.ticks() - _stamp) / _period * timer.scale() * 64.0);
		int dx = 0;
		int dy = 0;

		if (dispatcher.mouseX() >= kEdgeLeft) {
			if (dispatcher.mouseX() > kEdgeRight) {
				dx = step;
				ui()->cursors().push(CursorStack::kScrollRight, false);
			}
		} else {
			dx = -step;
			ui()->cursors().push(CursorStack::kScrollLeft, false);
		}

		if (dispatcher.mouseY() >= kEdgeTop) {
			if (dispatcher.mouseY() > kEdgeBottom) {
				dy = step;
				ui()->cursors().push(CursorStack::kScrollDown, false);
			}
		} else {
			dy = -step;
			ui()->cursors().push(CursorStack::kScrollUp, false);
		}

		m._view->scrollBy(dx, dy, false);
		_stamp = timer.ticks();
		break;
	}

	default:
		break;
	}
}

// MiniMap_ctor (41C6F0)
MiniMap::MiniMap(Control *parent) : Widget(parent, Area(18, 16, 202, 199), nullptr, nullptr, false) {
	MapContext &m = map();

	m._flags->addObserver(this);
	m._view->addObserver(this);
	m._grid->addObserver(this);
	m._objects->addObserver(this);
	_map = ui()->resources().getImage(2);
	_frame = ui()->resources().getImage(3);
	_map->setOrigin(18, 16);
	_zoom = new ZoomToggle(this);
}

// MiniMap_draw (41C9F0)
void MiniMap::paint() {
	Screen &screen = ui()->screen();
	const MapView &view = *map()._view;

	screen.pushClipRect(18, 16, 202, 199);
	screen.putPicture(_map);
	screen.setScan(true);

	const int left = 184 * view.x() / 2304 + 18;
	const int top = 183 * view.y() / 2304 + 16;
	const int right = 184 * (view.x() + 751) / 2304 + 18;
	const int bottom = 183 * (view.y() + 721) / 2304 + 16;
	const uint32 pattern = _idle ? 0xFFFFFFFF : 0x55555555;

	screen.line(0xFFFFFF, pattern, left, top, right, top);
	screen.line(0xFFFFFF, pattern, left, bottom, right, bottom);
	screen.line(0xFFFFFF, pattern, left, top, left, bottom);
	screen.line(0xFFFFFF, pattern, right, top, right, bottom);
	Control::paint();
	screen.putPicture(_frame);
	screen.setScan(false);
	screen.popClipRect();
	_window = Area(left, top, right, bottom);
}

// MiniMap_onMouseDown (41CB80)
bool MiniMap::onLeftDown(const MouseEvent &event) {
	if (_zoom->hitTest(event._x, event._y))
		return false;

	if (_window.contains(event._x, event._y)) {
		_idle = false;
		ui()->dispatcher().setCapture(this);
		ui()->cursors().push(CursorStack::kDirections, true);
		_lastX = event._x;
		_lastY = event._y;

		return true;
	}

	if (!hitTest(event._x, event._y))
		return false;

	map()._view->centerOn(2304 * (event._x - 18) / 184, 2304 * (event._y - 18) / 184, true);

	return true;
}

// MiniMap_onMouseUp (41CC80)
bool MiniMap::onLeftUp(const MouseEvent &event) {
	if (event._capture != static_cast<InputListener *>(this) || _idle)
		return false;

	_idle = true;
	ui()->cursors().pop();
	ui()->dispatcher().setCapture(nullptr);
	_dirty = true;

	return true;
}

// MiniMap_onMouseMove (41CCD0)
bool MiniMap::onMouseMove(const MouseEvent &event) {
	if (event._capture != static_cast<InputListener *>(this) || _idle)
		return Widget::onMouseMove(event);

	map()._view->scrollBy(2304 * (event._x - _lastX) / 184, 2304 * (event._y - _lastY) / 184, false);
	_lastX = event._x;
	_lastY = event._y;

	return true;
}

// FilterPanel_ctor (41D6F0)
FilterPanel::FilterPanel(Control *parent) : Widget(parent, Area(889, 0, 1023, 767), nullptr, nullptr, false) {
	static const char *const kToggles[7] = { "desc_anm_leo", "desc_anm_mus", "desc_anm_roe", "desc_anm_der", "tt_flt_poach", "tt_flt_fire", "tt_flt_geo" };
	// the pictures of the toggles: the fire and the terrain are the other way round
	static const int kPictures[7] = { 19, 20, 21, 22, 23, 25, 24 };
	static const char *const kButtons[4] = { "tt_flt_deals", "tt_book", "tt_options", "tt_sys" };
	static const int kButtonPictures[4] = { 26, 27, 28, 29 };
	static const int kButtonTops[4] = { 322, 382, 425, 468 };

	map()._flags->addObserver(this);

	int top = 4;

	for (int i = 0; i < 7; i++, top += 43) {
		_toggles[i] = new ToggleButton(this, Area(977, top, 1019, top + 52), kToggles[i], nullptr);
		_toggles[i]->setPicture(kPictures[i], 42);
	}

	Button *buttons[4];

	for (int i = 0; i < 4; i++) {
		buttons[i] = new Button(this, Area(977, kButtonTops[i], 1019, kButtonTops[i] + 52), kButtons[i], nullptr);
		buttons[i]->setPicture(kButtonPictures[i], 42);
	}

	_deals = buttons[0];
	_picture = ui()->resources().getImage(4);
	_picture->setOriginX(889);
	syncChecks();
}

// FilterPanel_draw (41DDC0)
void FilterPanel::paint() {
	Screen &screen = ui()->screen();

	screen.pushClipRect(889, 0, 1023, 767);
	screen.putPicture(_picture);
	Control::paint();
	screen.popClipRect();
}

// FilterPanel_syncChecks (41E010)
void FilterPanel::syncChecks() {
	const uint32 flags = map()._flags->flags();

	_toggles[0]->setState(flags & 1);
	_toggles[1]->setState((flags & 2) != 0);
	_toggles[2]->setState((flags & 4) != 0);
	_toggles[3]->setState((flags & 8) != 0);
	_toggles[4]->setState((flags & 0x10) != 0);
	_toggles[5]->setState((flags & 0x20) != 0);
	_toggles[6]->setState((flags & 0xC0) != 0);

	if (map()._state->_running)
		_deals->disable();
	else
		_deals->enable();
}

// FilterPanel_onCommand (41DE00)
void FilterPanel::onCommand(Control *child, int code) {
	static const uint32 kLayers[7] = { 1, 2, 4, 8, 16, 32, 192 };
	MapContext &m = map();
	const int id = child->index();

	if (id >= 0 && id < 7) {
		m._flags->set(kLayers[id], static_cast<ToggleButton *>(child)->on());
		syncChecks();

		return;
	}

	switch (id) {
	case 7:
		m._host->showScreen(MapHost::kDeals);
		break;

	case 8:
		m._host->showHelp(nullptr);
		break;

	case 9:
		m._host->showScreen(MapHost::kOptions);
		break;

	case 10:
		m._host->showSystemMenu();
		break;

	default:
		break;
	}
}

// StrategyScreen_ctor (41CF30)
StrategyScreen::StrategyScreen() : Widget(nullptr, Area(0, 0, 1023, 767), nullptr, nullptr, false) {
	_map = new MapScreen(this);
	_mini = new MiniMap(this);
	_buttons = new MapScreenButtons(this);
	_filters = new FilterPanel(this);
	_status = new StatusBar(this);
}

// StrategyScreen_draw (41D160)
void StrategyScreen::paint() {
	Control::paint();
	ui()->screen().rectangle(0, 381, 0, 889, 2);
}

// StrategyScreen_onKey (41D190)
bool StrategyScreen::onKeyDown(const KeyEvent &event) {
	MapContext &m = map();
	GameClock &clock = *m._clock;

	switch (event._wParam) {
	case kVkPause:
		m._host->showScreen(MapHost::kPause);
		return true;

	case kVkEscape:
		if (m._state->_running)
			m._host->selectGoal(m._state->_id);
		else
			m._host->showSystemMenu();

		return true;

	case kVkMultiply:
		clock.setSpeed(clock.speed() ? 0 : 4);
		return true;

	case kVkAdd:
		if (clock.speed() < 4)
			clock.setSpeed(clock.speed() + 1);

		return true;

	case kVkSubtract:
		if (clock.speed() > 0)
			clock.setSpeed(clock.speed() - 1);

		return true;

	case kVkF1:
		m._host->showHelp(nullptr);
		return true;

	case kVkF5:
		m._host->showScreen(MapHost::kSave);
		return true;

	case kVkF6:
		m._host->showScreen(MapHost::kLoad);
		return true;

	default:
		return false;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
