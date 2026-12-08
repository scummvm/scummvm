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

#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/game/party_rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Rest::run(byte *resident, uint residentSize, ScriptServices &services) {
	Focus focus(*this);
	if (!resident || residentSize < 0x10000)
		return false;
	resident[0x430] = 1;
	services.setDisplayPageZero();
	if (resident[0x59c8] & 8) {
		services.drawRestMessage(0x2a5c);
		return true;
	}
	services.drawRestMessage(0x2a6b);
	uint16 key;
	do {
		if (!services.readRestKey(resident[0x39d] == 0, key))
			return false;
	} while (key != 'Y' && key != 'N');
	if (key == 'N') {
		services.drawStatusBar();
		resident[0x430] = 0;
		return true;
	}
	return Game::completeRest(resident, residentSize, services);
}

} // namespace Views
} // namespace MM2
} // namespace MM
