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
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/model/mapview.h"

namespace NGI {

namespace AniGames {

namespace {

int clampRange(int value, int low, int high) {
	if (value < low)
		return low;

	return value > high ? high : value;
}

}

// ViewFlags_set (421ED0)
void ViewFlags::set(uint32 mask, bool on) {
	const uint32 old = _flags;

	if (on) {
		if (mask & kAnimals)
			_flags &= 0xFFFFFFE0;

		if (mask & kDealLayers)
			_flags &= 0xFFF90EFF;

		_flags |= mask;
	} else {
		_flags &= ~mask;
	}

	if (old != _flags)
		notify();
}

// the observer leaves the list (the destructor of DealsScreen 42B1B0)
void ViewFlags::removeObserver(Observer *observer) {
	for (uint i = 0; i < _observers.size(); i++) {
		if (_observers[i] == observer) {
			_observers.remove_at(i);
			break;
		}
	}
}

// ViewFlags_toggle (421F60)
void ViewFlags::toggle(uint32 mask) {
	const uint32 old = _flags;

	if (_flags & mask) {
		_flags &= ~mask;
	} else {
		if (mask & kAnimals)
			_flags &= 0xFFFFFFE0;

		if (mask & kDealLayers)
			_flags &= 0xFFF90EFF;

		_flags |= mask;
	}

	if (old != _flags)
		notify();
}

void ViewFlags::notify() {
	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onViewFlagsChanged(this);
}

// ViewFlags_serialize (422010)
void ViewFlags::save(Common::WriteStream &stream) const {
	stream.writeUint32LE(_flags);
}

void ViewFlags::load(Common::ReadStream &stream) {
	_flags = stream.readUint32LE();
	notify();
}

MapView::MapView(const HiResTimer *timer, const ViewFlags *flags, bool smoothNav, bool smoothLay)
	: _timer(timer), _flags(flags), _smoothNav(smoothNav), _smoothLayers(smoothLay) {
}

void MapView::notify() {
	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onMapMoved(this);
}

// MapView_clampPoint (422680)
bool MapView::clampPoint(int x, int y, int &outX, int &outY) const {
	outX = clampRange(x, 0, kMaxX);
	outY = clampRange(y, 0, kMaxY);

	return outX != _x || outY != _y;
}

// MapView_scrollBy (4226F0), MapView_scrollByPoint (422800)
void MapView::scrollBy(int dx, int dy, bool smooth) {
	const int x = _x + dx;
	const int y = _y + dy;
	bool changed;

	if (smooth && _smoothNav) {
		_from = Common::Point(_x, _y);
		_to = Common::Point(clampRange(x, 0, kMaxX), clampRange(y, 0, kMaxY));
		changed = _to.x != _x || _to.y != _y;
		_scrolling = true;
		_stamp = _timer->ticks();
	} else {
		const int oldX = _x;
		const int oldY = _y;

		_x = clampRange(x, 0, kMaxX);
		_y = clampRange(y, 0, kMaxY);
		changed = _x != oldX || _y != oldY;
	}

	if (changed)
		notify();
}

// MapView_centerOn (422910)
void MapView::centerOn(int x, int y, bool smooth) {
	scrollBy(x - 375 - _x, y - 360 - _y, smooth);
}

// MapView_mapToScreen (422A20)
Common::Point MapView::mapToScreen(int x, int y) const {
	if (_flags->overview())
		return Common::Point(x / 3 + 217, y / 3 + 3);

	return Common::Point(x - _x + 217, y - _y + 3);
}

// MapView_screenToCell (422AE0)
Common::Point MapView::screenToCell(int x, int y) const {
	int px;
	int py;

	if (_flags->overview()) {
		px = 3 * (x - 217);
		py = 3 * y - 9;
	} else {
		px = _x + x - 217;
		py = _y + y - 3;
	}

	return Common::Point(clampRange(px / 36, 0, 63), clampRange(py / 36, 0, 63));
}

// MapView_cellToScreen (422BA0)
Common::Point MapView::cellToScreen(int cellX, int cellY) const {
	const int px = 36 * cellX;
	const int py = 36 * cellY;

	if (_flags->overview())
		return Common::Point(px / 3 + 217, py / 3 + 3);

	return Common::Point(px - _x + 217, py - _y + 3);
}

// MapView_update (422C30)
void MapView::tick() {
	if (!_scrolling)
		return;

	float t = static_cast<float>(static_cast<double>(static_cast<int64>(_timer->ticks() - _stamp)) / static_cast<double>(_duration) * static_cast<double>(_timer->scale()));

	if (!(t <= 1.0f))
		t = 1.0f;

	// flt_482E78: the half of pi
	const double half = static_cast<double>(static_cast<float>(3.1415927 * 0.5));
	const double s = sin(half * static_cast<double>(t));
	const float sf = static_cast<float>(s);
	const int x = roundToInt((1.0 - s) * static_cast<double>(_from.x) + static_cast<double>(_to.x) * s);
	const int y = roundToInt((1.0 - static_cast<double>(sf)) * static_cast<double>(_from.y) + static_cast<double>(_to.y) * static_cast<double>(sf));
	int outX;
	int outY;

	if (clampPoint(x, y, outX, outY)) {
		_x = outX;
		_y = outY;
		notify();
	} else {
		_x = outX;
		_y = outY;
	}

	if (t >= 1.0f) {
		_x = _to.x;
		_y = _to.y;
		_scrolling = false;
	}
}

// MapView_serialize (422D30)
void MapView::save(Common::WriteStream &stream) const {
	stream.writeSint32LE(_x);
	stream.writeSint32LE(_y);
}

void MapView::load(Common::ReadStream &stream) {
	_x = stream.readSint32LE();
	_y = stream.readSint32LE();
	_scrolling = false;
	notify();
}

// StatusText_set (422FC0)
void StatusText::set(const Common::String &text) {
	_lines.clear();
	splitText(text, "|", _lines);

	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onStatusChanged(this);
}

// StatusText_clear (423030)
void StatusText::clear() {
	_lines.clear();

	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onStatusChanged(this);
}

// CellCursor_update (416240), CellCursor_update2 (416320)
void CellCursor::update() {
	int environment = 3;

	if (!_flags->overview()) {
		const Common::Point cell = MapView::pixelToCell(_view->x() + 375, _view->y() + 360);

		environment = _grid->cell(cell.x, cell.y)->_zone;
	}

	if (environment != _environment) {
		_environment = environment;
		_host->switchEnvironment(environment);
	}
}

void CellCursor::onMapMoved(const MapView *view) {
	if (!view->scrolling())
		update();
}

void CellCursor::onViewFlagsChanged(const ViewFlags *flags) {
	if (!_view->scrolling())
		update();
}

// MapObjects_hasCell (4394C0)
bool MapQuery::hasCell(int x, int y) const {
	const Common::Point cell = _env._view->screenToCell(x, y);

	return (_env._grid->cell(cell.x, cell.y)->_flags >> 1) & 1;
}

// the code at 4393D0
bool MapQuery::takesPart(const MapObject *object) const {
	const uint32 flags = object->_flags;
	const uint32 value = _env._state->_value20;

	if (flags & 0x20000000)
		return false;

	switch (_env._state->_id) {
	case 2:
		return !(flags & 0x10000000) && (value & ~flags & 0x1F00000) != 0;

	case 8:
		return !(flags & 0x10020000) && (value & ~flags & 0xE000000) != 0;

	case 14:
		return !(flags & 0x10000000) && (flags & 0x20000) && !(flags & 0x80000);

	case 15:
	case 31:
		return ((~flags) >> 28) & 1;

	case 16:
		return (flags >> 28) & 1;

	default:
		return false;
	}
}

// MapObject_hitTest (43B370), MapObject2_hitTestText (43BBE0)
bool MapQuery::hitTest(const MapObject *object, int x, int y) const {
	if (object->_type == MapObject::kVillage) {
		const Common::Point label = _env._view->mapToScreen(object->_label[0], object->_label[1]);
		const int width = _env._textWidth(_env._labelFont, object->_name.c_str());
		const int height = _env._labelFont->_info._height;

		return x >= label.x - 2 && x < width + label.x + 2 && y >= label.y - 2 && y < height + label.y + 2;
	}

	for (uint i = 0; i < object->_cells.size(); i++) {
		const Common::Point from = _env._view->cellToScreen(object->_cells[i]._x, object->_cells[i]._y);
		const Common::Point to = _env._view->cellToScreen(object->_cells[i]._x + 1, object->_cells[i]._y + 1);

		if (x >= from.x && x < to.x && y >= from.y && y < to.y)
			return true;
	}

	return false;
}

// MapObjects_pickAt (439520)
MapObject *MapQuery::pickAt(int x, int y) const {
	MapObjects *objects = _env._objects;
	const DealInfo *info = _env._state->_running ? _env._table->find(_env._state->_id) : nullptr;

	if (!_env._state->_running || !info || info->_mode == 2) {
		if (!(_env._flags->flags() & ViewFlags::kLabels))
			return nullptr;

		for (uint i = 0; i < objects->size(); i++) {
			MapObject *object = objects->at(i);

			if (object->_type == MapObject::kVillage && !(object->_flags & 0x20000000) && hitTest(object, x, y))
				return object;
		}

		return nullptr;
	}

	for (uint i = 0; i < objects->size(); i++) {
		MapObject *object = objects->at(i);

		if (info->_mode == 0) {
			if (object->_type == MapObject::kVillage && hitTest(object, x, y) && takesPart(object))
				return object;
		} else if (info->_mode == 1 && object->_type == MapObject::kReserve) {
			if (hitTest(object, x, y) && !(object->_flags & MapObject::kRunning))
				return object;
		}
	}

	return nullptr;
}

// MapObjects_clearSelection (4392F0)
void MapQuery::clearSelection() {
	for (uint i = 0; i < _env._objects->size(); i++)
		_env._objects->at(i)->clearFlags(MapObject::kSelected);
}

// MapObjects_toggleSelection (439340)
bool MapQuery::toggleSelection(int x, int y, bool additive) {
	if (!additive || _env._state->_id == 31)
		clearSelection();

	MapObject *object = pickAt(x, y);

	if (!object)
		return false;

	object->toggleFlags(MapObject::kSelected);

	return true;
}

// MapObjects_hasAny (4396E0)
bool MapQuery::hasAny() const {
	for (uint i = 0; i < _env._objects->size(); i++) {
		const MapObject *object = _env._objects->at(i);

		if (object->_type == MapObject::kFoodEvent && (object->_flags & 0x80000000))
			return true;
	}

	return false;
}

// Selection_begin (41FAF0)
bool Selection::begin(int x, int y, bool keep) {
	_start = _env._view->screenToCell(x, y);
	_end = Common::Point(-1, -1);
	_anchor = Common::Point(x, y);

	if (!keep)
		_env._grid->clearMarks();

	if (_single) {
		_hidden = false;
		_end = _start;
	} else {
		_hidden = true;
	}

	updateStatusText();

	return true;
}

// Selection_end (41FB90)
bool Selection::end(int x, int y) {
	const int dx = _anchor.x - x;
	const int dy = _anchor.y - y;

	if (dy * dy + dx * dx >= (_single ? 0 : 9)) {
		_end = _env._view->screenToCell(x, y);

		if (_start.x > _end.x)
			SWAP(_start.x, _end.x);

		if (_start.y > _end.y)
			SWAP(_start.y, _end.y);

		if (_single)
			_start = _end;

		uint32 mask = 1;
		uint32 none = 0;

		if (_env._state->_running) {
			const DealInfo *info = _env._table->find(_env._state->_id);

			if (info) {
				mask = info->_objectFlag;
				none = info->_cellFlag;
			}
		}

		_env._grid->toggleMarks(_start.x, _start.y, _end.x, _end.y, mask, none);
	}

	_hidden = true;
	_single = false;
	updateStatusText();

	return true;
}

// Selection_move (41FC50)
bool Selection::move(int x, int y) {
	const Common::Point cell = _env._view->screenToCell(x, y);
	const bool changed = cell != _end;

	_end = cell;

	if (_single)
		_start = _end;

	_hidden = false;

	if (changed)
		updateStatusText();

	return changed;
}

// Selection_getPixelRect (41FCE0)
Common::Rect Selection::pixelRect() const {
	Common::Point first = _start;
	Common::Point last = _end;

	if (first.x > last.x)
		SWAP(first.x, last.x);

	if (first.y > last.y)
		SWAP(first.y, last.y);

	const Common::Point from = _env._view->cellToScreen(first.x, first.y);
	const Common::Point to = _env._view->cellToScreen(last.x + 1, last.y + 1);

	return Common::Rect(from.x, from.y, to.x - 1, to.y - 1);
}

// Selection_updateStatusText (41FDF0)
void Selection::updateStatusText() {
	if (!_env._state->_running || _env._state->_id != 1)
		return;

	int cells = _env._grid->countCells(2, 0, 0, 0, 63, 63);

	if (!_hidden) {
		cells += _env._grid->countCells(0x4000, 34, _start.x, _start.y, _end.x, _end.y);
		cells -= _env._grid->countCells(2, 0, _start.x, _start.y, _end.x, _end.y);
	}

	int percent = roundToInt(_env._math->curveEfficiency(cells) * 100.0 + 0.5);

	if (percent > 100)
		percent = 100;

	_env._status->set(Common::String::format("%s%d%%", _env._effectText.c_str(), percent));
}

// Selection_serialize (41FDB0)
void Selection::save(Common::WriteStream &stream) const {
	stream.writeByte(_hidden);
	stream.writeByte(_single);
	stream.writeSint32LE(_start.x);
	stream.writeSint32LE(_start.y);
	stream.writeSint32LE(_end.x);
	stream.writeSint32LE(_end.y);
}

void Selection::load(Common::ReadStream &stream) {
	_hidden = stream.readByte() != 0;
	_single = stream.readByte() != 0;
	_start.x = stream.readSint32LE();
	_start.y = stream.readSint32LE();
	_end.x = stream.readSint32LE();
	_end.y = stream.readSint32LE();
}

} // End of namespace AniGames

} // End of namespace NGI
