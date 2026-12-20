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

#ifndef NGI_BARMALEI_STATUSBAR_H
#define NGI_BARMALEI_STATUSBAR_H

#include "common/rect.h"

#include "ngi/adv/barmalei/core.h"

namespace NGI {

namespace Barmalei {

/** The status bar (0x58 bytes, ctor 45E9E0): two rows of icons, cells or markers of scene 965 */
class StatusBar {
public:
	enum {
		kRows = 2,
		kDefaultMovementPlace = 866
	};

	/** What the bar shows besides the icons: pictures with a marker, a row of cells, nothing (+84) */
	enum Mode {
		kModeNone = -1,
		kModeMarker = 0,
		kModeCells = 1
	};

	explicit StatusBar(Core &game);
	virtual ~StatusBar() {}

	/** A picture of the bar that the setup leaves where it is (the picture of the game that
	    needs it); the others wait above the bar */
	virtual bool keepsPicture(const PictureObject *picture) const { return false; }

	/** StatusBar_clear (45EA50): the copies of the icons and of the cells leave the scene */
	void clear();
	/** StatusBar_setup (45EB90): animations icon0, icon1 with count0, count1 copies; ticks per icon;
	    goal the picture with a marker, else the animation of the cells, left a picture, marker its picture,
	    extra the second marker or, without marker, the number of cells */
	void setup(int icon0, int count0, int ticks, int goal, int left, int marker, int extra, int icon1, int count1);
	/** StatusBar_setMarker (45F150): the marker picture of the row is at x; true at the goal */
	bool setMarker(int x, int row);
	/** StatusBar_stepIcon (45F210): the icon of the row runs and goes; true when no icon is left */
	bool stepIcon(int count, int row);
	/** StatusBar_placeIcon (45F430): the icon of the row is where its copy number puts it */
	void placeIcon(int row);
	/** StatusBar_tick (45F5C0): one step of the time of the row */
	bool tick(int row);
	/** StatusBar_addCells (45F600), StatusBar_removeCells (45F6A0): true when all cells are in/out */
	bool addCells(int count);
	bool removeCells(int count);
	/** StatusBar_refresh (45F760): marker to the middle when set, the icons are placed count times */
	void refresh(int count, bool marker);
	/** StatusBar_setMarkerPicture (45F830) */
	void setMarkerPicture(int id);

	/** +0: the icon that runs next of every row; +8: the animation id; +12: the number of copies */
	AniObject *_icons[kRows] = {nullptr, nullptr};
	uint16 _iconIds[kRows] = {0, 0};
	int _counts[kRows] = {0, 0};
	/** +20: the time of an icon in ticks; +56: what is left of it */
	int _ticks = 0;
	int _timers[kRows] = {0, 0};
	/** +24: the picture of the goal or the animation of the cells; +26: the pictures of the markers */
	uint16 _goalId = 0;
	uint16 _markerIds[kRows] = {0, 0};
	/** +32: the distance of the copies of a row; +40: the place of the first copy */
	int _spacing[kRows] = {0, 0};
	Common::Point _places[kRows];
	/** +64: the cells that are in; +68: all of them; +72: distance of two; +76, +80: first place */
	int _cells = 0;
	int _cellCount = 0;
	int _cellSpacing = 0;
	Common::Point _cellPlace;
	/** +84 */
	int _mode = kModeNone;
	/** The movement of an icon and of a cell that places it (866 here, 262 in Halge) */
	int _movementPlace = kDefaultMovementPlace;

protected:
	Core &_game;
};

}

}

#endif
