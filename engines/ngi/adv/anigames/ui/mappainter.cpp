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

#include "ngi/adv/anigames/ui/mappainter.h"
#include "ngi/adv/anigames/ui/screen.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

// the table at 46DA78: the id of the layer, the images of the overview and of the detail map
const struct {
	int _id;
	int _overview;
	int _detail;
} kLayers[] = {
	{ 0, 84, 83 }, { 1, 82, 81 }, { 2, 78, 77 }, { 3, 80, 79 }, { 4, 86, 85 }, { 5, 88, 87 }, { 6, 90, 89 }, { 7, 92, 91 },
	{ 8, 94, 93 }, { 9, 96, 95 }, { 10, 74, 73 }, { 11, 76, 75 }, { 12, 72, 71 }, { 13, 100, 99 }, { 14, 102, 101 }
};

// the pictures of the objects (dword_482D40): the images 119 to 122 (12 rows), 115 to 118 (36 rows)
const struct {
	int _image;
	int _height;
} kSlotImages[] = {
	{ 119, 12 }, { 120, 12 }, { 121, 12 }, { 122, 12 }, { 115, 36 }, { 116, 36 }, { 117, 36 }, { 118, 36 }
};

// the table at 46DB38 of the species: the cell value, the excluded flags, the two end colours
const struct {
	uint32 _mask;
	float _low[3];
	float _high[3];
} kHeat[5] = {
	{ 0, { 255, 255, 255 }, { 156.667f, 118, 12.6667f } },
	{ 0x2000000, { 255, 255, 255 }, { 37, 255, 142 } },
	{ 0x4000000, { 255, 255, 255 }, { 221, 0, 255 } },
	{ 0x8000000, { 255, 255, 255 }, { 175, 255, 37 } },
	{ 0, { 255, 255, 255 }, { 255, 55, 55 } }
};

// the table at 46DBF0: the layer of the view, the flags of the cell, the shade and the icon
const struct {
	uint32 _view;
	uint32 _flags;
	uint32 _shade;
	int _icon;
} kOverlays[] = {
	{ 4096, 64, 32768, 0 }, { 8192, 128, 65536, 1 }, { 16384, 256, 131072, 2 }, { 32768, 512, 262144, 3 },
	{ 131072, 1024, 524288, 5 }, { 262144, 2048, 1048576, 6 }, { 256, 32, 16384, 12 }, { 1048576, 4096, 2097152, 13 },
	{ 4194304, 0x70000000, 0, 14 }
};

// the value of the species in a cell: the offsets 136, 48, 72, 104 and 156 of the table
float cellValue(const Cell *cell, int species) {
	switch (species) {
	case 0:
		return cell->_leo[0];

	case 1:
		return cell->_musk[0];

	case 2:
		return cell->_roe[0];

	case 3:
		return cell->_deer[0];

	default:
		return cell->_netPoach;
	}
}

uint32 mixColor(int species, double share) {
	const int r = (int)((1.0 - share) * kHeat[species]._low[0] + share * kHeat[species]._high[0]);
	const int g = (int)((1.0 - share) * kHeat[species]._low[1] + share * kHeat[species]._high[1]);
	const int b = (int)((1.0 - share) * kHeat[species]._low[2] + share * kHeat[species]._high[2]);

	return (r << 16) | (g << 8) | b;
}

}

const float *MapPainter::heatLow(int species) {
	return kHeat[species]._low;
}

const float *MapPainter::heatHigh(int species) {
	return kHeat[species]._high;
}

float MapPainter::heatPeak(const MapContext *map, int species) {
	const GridTotals &totals = map->_grid->totals();

	switch (species) {
	case 0:
		return totals._max[3];

	case 1:
		return totals._max[0];

	case 2:
		return totals._max[1];

	case 3:
		return totals._max[2];

	default:
		return map->_math->_poachTotal;
	}
}

// MapLayers_init (417350)
MapPainter::MapPainter(const MapContext *map, Screen *screen) : _map(map), _screen(screen) {
	Resources &res = ui()->resources();

	for (int i = 0; i < kLayerCount; i++) {
		_overview[i] = nullptr;
		_detail[i] = nullptr;
	}

	for (uint i = 0; i < ARRAYSIZE(kLayers); i++) {
		_overview[kLayers[i]._id] = res.getImage(kLayers[i]._overview);
		_detail[kLayers[i]._id] = res.getImage(kLayers[i]._detail);
	}

	_font = res.getFont(2);
	_font->_shadowColor = 0;
	_reserveText = res.getText("txt_rsv");

	for (int i = 0; i < kSlotCount; i++) {
		_slots[i]._picture = res.getImage(kSlotImages[i]._image);
		_slots[i]._height = kSlotImages[i]._height;
	}

	_set = _detail;
}

MapPainter::~MapPainter() {
	Resources &res = ui()->resources();

	for (uint i = 0; i < ARRAYSIZE(kLayers); i++) {
		res.releaseImage(kLayers[i]._overview);
		res.releaseImage(kLayers[i]._detail);
	}

	for (int i = 0; i < kSlotCount; i++)
		res.releaseImage(kSlotImages[i]._image);
}

MapPainter::Range MapPainter::visibleCells() const {
	Range range;
	const MapView *view = _map->_view;

	if (_flags & ViewFlags::kOverview) {
		range._cellX0 = 0;
		range._cellY0 = 0;
		range._cellX1 = 63;
		range._cellY1 = 63;
		range._screenX = kLeft;
		range._screenY = kTop;
	} else {
		const Common::Point first = MapView::pixelToCell(view->x(), view->y());
		const Common::Point last = MapView::pixelToCell(view->x() + 750, view->y() + 720);
		const Common::Point screen = view->mapToScreen(36 * first.x, 36 * first.y);

		range._cellX0 = first.x;
		range._cellY0 = first.y;
		range._cellX1 = last.x;
		range._cellY1 = last.y;
		range._screenX = screen.x;
		range._screenY = screen.y;
	}

	return range;
}

void MapPainter::putAt(Picture *picture, int x, int y) {
	picture->setOrigin(x, y);
	_screen->putPicture(picture);
}

void MapPainter::putShadowText(const char *text, int x, int y, int color, bool shadow) {
	if (shadow) {
		_font->_info._color = _font->_shadowColor;
		_screen->text(_font, text, x + _font->_shadowOffset, y + _font->_shadowOffset);
	}

	_font->_info._color = color;
	_screen->text(_font, text, x, y);
}

// the picture of a village or of a defence (the pictures at +64 and +68 of the object)
Picture *MapPainter::objectPicture(const MapObject *object, bool overview) {
	Common::String name;

	if (object->_type == MapObject::kDefence)
		name = overview ? "smf.dib" : "bmf.dib";
	else
		name = Common::String::format("%s_%s.dib", overview ? "e1" : "e3", object->_key.substr(2).c_str());

	if (!_objectPictures.contains(name))
		_objectPictures[name] = Common::SharedPtr<Picture>(ui()->resources().loadPictureByName(name.c_str(), nullptr));

	return _objectPictures[name].get();
}

// MapView_draw (417670)
void MapPainter::draw() {
	_flags = _map->_flags->flags();

	if (_map->_state->_running) {
		const DealInfo *info = _map->_table->find(_map->_state->_id);

		if (info)
			_flags = (_flags & 0xFFC90EFF) | info->_dialog3 | ViewFlags::kScenario;
	}

	_set = (_flags & ViewFlags::kOverview) ? _overview : _detail;
	drawIcons();

	if (_map->_query->hasAny())
		_screen->applyFx(1, kLeft, kTop, kRight, kBottom);

	if (_flags & 0x1)
		drawHeatmap(0);
	else if (_flags & 0x2)
		drawHeatmap(1);
	else if (_flags & 0x4)
		drawHeatmap(2);
	else if (_flags & 0x8)
		drawHeatmap(3);
	else if (_flags & 0x10)
		drawHeatmap(4);

	if (_flags & 0x56F100)
		drawCellOverlay();

	if (_flags & ViewFlags::kFire) {
		for (uint i = 0; i < _map->_objects->size(); i++) {
			const MapObject *object = _map->_objects->at(i);

			if (object->_type == MapObject::kFire && (object->_flags & MapObject::kRunning))
				drawObjectPictures(object, 3);
		}
	}

	if (_flags & 0x800E00)
		drawStatusIcons();

	if (_flags & ViewFlags::kSelectMarker)
		drawMarker(MapObject::kFireTeam, 4);

	if (_flags & ViewFlags::kReserveLabels)
		drawReserveLabels();

	if (_flags & ViewFlags::kMarkerReserve)
		drawMarker(MapObject::kGeneral, 7);

	if (_flags & ViewFlags::kLines)
		drawLines();

	if (_flags & ViewFlags::kLabels)
		drawVillageLabels();

	drawFlagsAndSelection();
}

// MapView_drawIcons13_2 (417840)
void MapPainter::drawIcons() {
	const bool overview = (_flags & ViewFlags::kOverview) != 0;

	for (uint i = 0; i < _map->_objects->size(); i++) {
		const MapObject *object = _map->_objects->at(i);

		if ((object->_type == MapObject::kDefence && (object->_flags & MapObject::kRunning)) ||
			(object->_type == MapObject::kVillage && (object->_flags & 0x20000000))) {
			const Common::Point at = _map->_view->mapToScreen(object->_extra[0], object->_extra[1]);

			putAt(objectPicture(object, overview), at.x, at.y);
		}
	}
}

// MapView_drawStatusIcons (417910)
void MapPainter::drawStatusIcons() {
	static const struct {
		uint32 _view;
		uint32 _object;
		int _layer;
	} kIcons[] = {
		{ 0x800, 0x20000, 8 }, { 0x800000, 0x800, 9 }, { 0x200, 0x1F00000, 10 }, { 0x400, 0xE000000, 11 }
	};

	for (uint i = 0; i < _map->_objects->size(); i++) {
		const MapObject *object = _map->_objects->at(i);

		if (object->_type != MapObject::kVillage || !(object->_flags & 0xFF20800))
			continue;

		const Common::Point label = _map->_view->mapToScreen(object->_label[0], object->_label[1]);

		if (!inWindow(label.x, label.y))
			continue;

		const int step = _set[8]->width();
		const int y = _font->_info._height + label.y + 1;
		int x = label.x;

		for (uint k = 0; k < ARRAYSIZE(kIcons); k++) {
			if ((_flags & kIcons[k]._view) && (object->_flags & kIcons[k]._object)) {
				putAt(_set[kIcons[k]._layer], x, y);
				x += step;
			}
		}
	}
}

// MapView_drawCellOverlay (417AD0)
void MapPainter::drawCellOverlay() {
	const Range range = visibleCells();
	const int pixels = _map->_flags->cellPixels();
	const int offsetX = (pixels - _set[0]->width()) / 2;
	const int offsetY = (pixels - _set[0]->height()) / 2;
	int y = range._screenY + offsetY;

	for (int cy = range._cellY0; cy <= range._cellY1; cy++, y += pixels) {
		int x = range._screenX + offsetX;

		for (int cx = range._cellX0; cx <= range._cellX1; cx++, x += pixels) {
			const uint32 flags = _map->_grid->cell(cx, cy)->_flags;
			int icon = -1;
			bool shaded = false;

			if (_flags & ViewFlags::kScenario) {
				if (!(flags & 0x703FDFE0))
					continue;

				for (uint k = 0; k < ARRAYSIZE(kOverlays); k++) {
					if (!(kOverlays[k]._view & _flags))
						continue;

					if (flags & kOverlays[k]._flags) {
						icon = kOverlays[k]._icon;
						break;
					}

					if (flags & kOverlays[k]._shade) {
						icon = kOverlays[k]._icon;
						shaded = true;
						break;
					}
				}
			} else {
				if (!(flags & 0x70001FE0))
					continue;

				for (uint k = 0; k < ARRAYSIZE(kOverlays); k++) {
					if ((kOverlays[k]._view & _flags) && (flags & kOverlays[k]._flags)) {
						icon = kOverlays[k]._icon;
						break;
					}
				}
			}

			if (icon < 0)
				continue;

			if (shaded)
				_screen->setAlphaBlend(1, 120);

			putAt(_set[icon], x, y);

			if (shaded)
				_screen->setAlphaBlend(0, 0);
		}
	}
}

// MapView_drawMarker4 (417DA0), MapView_drawMarker7 (417E90)
void MapPainter::drawMarker(int type, int layerId) {
	for (uint i = 0; i < _map->_objects->size(); i++) {
		const MapObject *object = _map->_objects->at(i);

		if (object->_type != type || !(object->_flags & MapObject::kRunning))
			continue;

		const Common::Point at = _map->_view->mapToScreen(object->_pos[0], object->_pos[1]);

		if (inWindow(at.x, at.y)) {
			Picture *picture = _set[layerId];

			putAt(picture, at.x - picture->width() / 2, at.y - picture->height() / 2);
		}

		return;
	}
}

// MapView_drawLabels3 (417F80)
void MapPainter::drawReserveLabels() {
	for (uint i = 0; i < _map->_objects->size(); i++) {
		const MapObject *object = _map->_objects->at(i);

		if (object->_type != MapObject::kReserve || !((_flags & ViewFlags::kScenario) || (object->_flags & MapObject::kRunning)))
			continue;

		if (_flags & ViewFlags::kReserveLabels) {
			const int kind = (object->_flags & MapObject::kSelected) ? 1 : ((~object->_flags >> 15) & 2);

			drawObjectPictures(object, kind);
		}

		const Common::Point label = _map->_view->mapToScreen(object->_label[0], object->_label[1]);
		const int nameWidth = _screen->textWidth(_font, object->_name.c_str());
		const int titleWidth = _screen->textWidth(_font, _reserveText.c_str());
		const int width = MAX(nameWidth, titleWidth);
		const int left = label.x - width / 2;
		const int top = label.y - _font->_info._height - 1;
		const int right = left + width;
		const int bottom = label.y + _font->_info._height;

		if (inWindow(left, top) && inWindow(right, bottom) && (_flags & ViewFlags::kReserveLabels)) {
			_font->_info._color = 2625;
			_screen->text(_font, _reserveText.c_str(), label.x - titleWidth / 2, top);
			_screen->text(_font, object->_name.c_str(), label.x - nameWidth / 2, label.y);
		}
	}
}

// MapView_drawLines0 (418160)
void MapPainter::drawLines() {
	const bool overview = (_flags & ViewFlags::kOverview) != 0;

	for (uint i = 0; i < _map->_objects->size(); i++) {
		const MapObject *object = _map->_objects->at(i);

		if (object->_type != MapObject::kDecor)
			continue;

		if (!((object->_flags & 0x4000) || overview) || !((object->_flags & 0x2000) || !overview))
			continue;

		const Common::Point label = _map->_view->mapToScreen(object->_label[0], object->_label[1]);
		const int right = label.x + _screen->textWidth(_font, object->_name.c_str());
		const int bottom = label.y + _font->_info._height;

		if (inWindow(label.x, label.y) && inWindow(right, bottom))
			putShadowText(object->_name.c_str(), label.x, label.y, (object->_flags & 0x8000) ? 33823 : 59166, true);
	}
}

// MapView_drawLabels2 (418310)
void MapPainter::drawVillageLabels() {
	for (uint i = 0; i < _map->_objects->size(); i++) {
		const MapObject *object = _map->_objects->at(i);

		if (object->_type != MapObject::kVillage || (object->_flags & 0x20000000))
			continue;

		const Common::Point label = _map->_view->mapToScreen(object->_label[0], object->_label[1]);
		const int right = label.x + _screen->textWidth(_font, object->_name.c_str());
		const int bottom = label.y + _font->_info._height;

		if (!inWindow(label.x, label.y) || right < kLeft || right >= kRight || bottom < kTop || bottom >= kBottom)
			continue;

		int color;

		if (object->_flags & MapObject::kSelected)
			color = 65470;
		else
			color = (object->_flags & MapObject::kVillageEvent) ? 27469 : 64723;

		putShadowText(object->_name.c_str(), label.x, label.y, color, true);
	}
}

// MapView_drawHeatmap (4184B0)
void MapPainter::drawHeatmap(int species) {
	const Range range = visibleCells();
	const int pixels = _map->_flags->cellPixels();
	const float peak = heatPeak(_map, species);

	const float scale = peak == 0.0f ? 1.0f : peak;
	const uint32 excluded = kHeat[species]._mask;
	const bool smooth = _map->_view->smoothLayers();
	const int third = pixels / 3;

	_screen->setAlphaBlend(1, 196);

	for (int cy = range._cellY0, y = range._screenY; cy <= range._cellY1; cy++, y += pixels) {
		for (int cx = range._cellX0, x = range._screenX; cx <= range._cellX1; cx++, x += pixels) {
			const Cell *cell = _map->_grid->cell(cx, cy);

			if (cell->_flags & excluded) {
				_screen->rectangle(0, x, y, x + pixels - 1, y + pixels - 1);
				continue;
			}

			const float value = cellValue(cell, species);

			if (value < 0.0099999998f)
				continue;

			if (!smooth) {
				const double share = value / scale;

				if (share != 0.0)
					_screen->rectangle(mixColor(species, share), x, y, x + pixels - 1, y + pixels - 1);

				continue;
			}

			// the neighbours N, NE, E, SE, S, SW, W, NW and the weights of the nine parts of the cell
			const double inverse = 1.0 / scale;
			double n[8];

			for (int k = 0; k < 8; k++)
				n[k] = cell->_neighbour[k] ? inverse * cellValue(cell->_neighbour[k], species) : 0.0;

			const double centre = value * inverse;
			const double side = centre * 0.66666669;
			const double corner = side * 0.66666669;
			const double weights[9] = {
				(n[6] + n[0]) * 0.22222224 + n[7] * 0.11111112 + corner,
				n[0] * 0.33333334 + side,
				(n[2] + n[0]) * 0.22222224 + side * 0.66666669 + n[1] * 0.11111112,
				n[6] * 0.33333334 + side,
				centre,
				n[2] * 0.33333334 + side,
				(n[6] + n[4]) * 0.22222224 + n[5] * 0.11111112 + corner,
				n[4] * 0.33333334 + side,
				(n[4] + n[2]) * 0.22222224 + side * 0.66666669 + n[3] * 0.11111112
			};

			for (int part = 0; part < 9; part++) {
				if (weights[part] == 0.0)
					continue;

				const int px = x + (part % 3) * third;
				const int py = y + (part / 3) * third;

				_screen->rectangle(mixColor(species, weights[part]), px, py, px + third - 1, py + third - 1);
			}
		}
	}

	_screen->setAlphaBlend(0, 0);
}

// MapView_drawFlagsAndSelection (418F00)
void MapPainter::drawFlagsAndSelection() {
	const Range range = visibleCells();
	const int pixels = _map->_flags->cellPixels();

	_screen->setAlphaBlend(1, 96);

	for (int cy = range._cellY0, y = range._screenY; cy <= range._cellY1; cy++, y += pixels) {
		for (int cx = range._cellX0, x = range._screenX; cx <= range._cellX1; cx++, x += pixels) {
			if (_map->_grid->cell(cx, cy)->_flags & 2)
				_screen->rectangle(14155735, x, y, x + pixels - 1, y + pixels - 1);
		}
	}

	_screen->setAlphaBlend(0, 0);

	if (!_map->_selection->hidden()) {
		const Common::Rect rect = _map->_selection->pixelRect();

		_screen->line(0xFFFFFF, 0xFFFFFFFF, rect.left, rect.top, rect.right, rect.top);
		_screen->line(0xFFFFFF, 0xFFFFFFFF, rect.left, rect.bottom, rect.right, rect.bottom);
		_screen->line(0xFFFFFF, 0xFFFFFFFF, rect.left, rect.top, rect.left, rect.bottom);
		_screen->line(0xFFFFFF, 0xFFFFFFFF, rect.right, rect.top, rect.right, rect.bottom);
	}
}

// MapView_drawObjectPictures (419150)
void MapPainter::drawObjectPictures(const MapObject *object, int kind) {
	if (!(_flags & ViewFlags::kOverview))
		kind += 4;

	Slot &slot = _slots[kind];

	_screen->setAlphaBlend(1, 190);

	for (uint i = 0; i < object->_cells.size(); i++) {
		const Common::Point at = _map->_view->cellToScreen(object->_cells[i]._x, object->_cells[i]._y);
		const int frame = i < object->_frames.size() ? object->_frames[i] : 0;

		slot._y = at.y;
		slot._picture->setOriginX(at.x);
		_screen->pushClipY(at.y, slot._height + at.y - 1);
		slot._picture->setOriginY(at.y - frame * slot._height);
		_screen->putPicture(slot._picture);
		_screen->popClipY();
	}

	_screen->setAlphaBlend(0, 0);
}

} // End of namespace AniGames

} // End of namespace NGI
