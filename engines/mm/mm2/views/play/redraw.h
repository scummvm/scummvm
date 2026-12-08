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
 */

#ifndef MM_MM2_VIEWS_PLAY_REDRAW_H
#define MM_MM2_VIEWS_PLAY_REDRAW_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Views {

class DirtyRegionServices {
public:
	virtual ~DirtyRegionServices() {}
	virtual void resetViewport() = 0;
	virtual void reloadMapResources() = 0;
	virtual void setTextColor(byte color) = 0;
	virtual void drawStatusSeparator() = 0;
	virtual void drawStatusBar() = 0;
	virtual void drawPartyList() = 0;
	virtual void drawPlayView() = 0;
	virtual void copyPlayView() = 0;
};

bool handleDirtyRegions(byte *resident, uint residentSize, DirtyRegionServices &services);

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
