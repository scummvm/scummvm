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

#ifndef NGI_ANIGAMES_UI_MAPPAINTER_H
#define NGI_ANIGAMES_UI_MAPPAINTER_H

#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/mapcontext.h"

namespace NGI {

namespace AniGames {

class Screen;

// The picture of the map and its layers (MapView_draw 417670, MapLayers_init 417350)
class MapPainter {
public:
	enum {
		kLayerCount = 15,
		kSlotCount = 8,
		kLeft = 217,
		kTop = 3,
		kRight = 968,
		kBottom = 724
	};

	// the pictures of a row of the table 46DA78 and of the slots of the object pictures
	MapPainter(const MapContext *map, Screen *screen);
	~MapPainter();

	// MapView_draw (417670)
	void draw();

	// the table at 46DB38: the colours of the lowest and of the highest value of the species
	static const float *heatLow(int species);
	static const float *heatHigh(int species);
	// the highest value of the species on the map
	static float heatPeak(const MapContext *map, int species);

	// MapView_drawHeatmap (4184B0): the species 0 leopard, 1 musk deer, 2 roe deer, 3 deer, 4 poachers
	void drawHeatmap(int species);
	// MapView_drawObjectPictures (419150)
	void drawObjectPictures(const MapObject *object, int kind);
	// the flags of the frame (dword_482E30)
	uint32 frameFlags() const { return _flags; }
	// Rect_containsPoint (419260): the point is in the window of the map
	static bool inWindow(int x, int y) { return x >= kLeft && x < kRight && y >= kTop && y < kBottom; }

private:
	struct Slot {
		Picture *_picture = nullptr;
		int _height = 0;
		int _y = 0;
	};

	struct Range {
		int _cellX0;
		int _cellY0;
		int _cellX1;
		int _cellY1;
		int _screenX;
		int _screenY;
	};

	// the cells of the window and the place of the first one
	Range visibleCells() const;
	Picture *layer(int id) const { return _set[id]; }
	Picture *objectPicture(const MapObject *object, bool overview);
	void putAt(Picture *picture, int x, int y);
	// vrtPutText with the shadow of the font
	void putShadowText(const char *text, int x, int y, int color, bool shadow);
	void drawIcons();
	void drawStatusIcons();
	void drawCellOverlay();
	void drawMarker(int type, int layerId);
	void drawReserveLabels();
	void drawLines();
	void drawVillageLabels();
	void drawFlagsAndSelection();

	const MapContext *_map;
	Screen *_screen;
	Picture *_overview[kLayerCount];
	Picture *_detail[kLayerCount];
	Picture **_set = nullptr;
	FontData *_font = nullptr;
	Common::String _reserveText;
	Slot _slots[kSlotCount];
	Common::HashMap<Common::String, Common::SharedPtr<Picture> > _objectPictures;
	uint32 _flags = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
