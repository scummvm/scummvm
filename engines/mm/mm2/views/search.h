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


#ifndef MM_MM2_VIEWS_SEARCH_H
#define MM_MM2_VIEWS_SEARCH_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
class ScriptServices;

namespace Views {

class Search : public PlayInput {
	bool animateTrap(byte *resident, uint residentSize, uint16 triggeringMember, ScriptServices &services);
	bool openPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion, ScriptServices &services);
	bool disarmPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion, ScriptServices &services);
	bool inspectPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion, ScriptServices &services);

public:
	Search() : PlayInput("Search") {}
	bool run();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
