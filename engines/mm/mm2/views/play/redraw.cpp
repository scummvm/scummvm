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

#include "mm/mm2/views/play/redraw.h"

namespace MM {
namespace MM2 {
namespace Views {

bool handleDirtyRegions(byte *resident, uint residentSize, DirtyRegionServices &services) {
	if (!resident || residentSize <= 0x9f84)
		return false;
	services.resetViewport();
	resident[0x9f84] = 0xff;
	services.reloadMapResources();
	if ((resident[0x430] & 3) == 3) {
		services.setTextColor(resident[0x33e]);
		services.drawStatusSeparator();
		services.setTextColor(resident[0x346]);
	}
	if (resident[0x430] & 1)
		services.drawStatusBar();
	if (resident[0x430] & 2)
		services.drawPartyList();
	if (resident[0x430] & 4) {
		services.drawPlayView();
		services.copyPlayView();
	}
	resident[0x430] = 0;
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
