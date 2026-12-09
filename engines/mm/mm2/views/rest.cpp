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
#include "mm/mm2/mm2.h"
#include "mm/mm2/game/party_rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Rest::run() {
	Common::Array<byte> &resident = g_engine->playResidentState();
	if (resident.size() < 0x10000)
		return false;
	beginDialog();
	_inEncounter = false;
	ScriptServices &services = scripts();
	resident[0x430] = 1;
	services.setDisplayPageZero();
	if (resident[0x59c8] & 8) {
		services.drawRestMessage(0x2a5c);
		return endDialog();
	}
	services.drawRestMessage(0x2a6b);
	waitAnswer();
	return tick();
}

bool Rest::waitAnswer() {
	return g_engine->playResidentState()[0x39d] ? waitKey() : waitIndoor();
}

bool Rest::handleInput(uint16 key) {
	if (_inEncounter)
		return endDialog();
	Common::Array<byte> &resident = g_engine->playResidentState();
	ScriptServices &services = scripts();
	if (resident[uint16(0x482b + key)] & 2) key -= 0x20;
	if (key != 'Y' && key != 'N')
		return waitAnswer();
	if (key == 'N') {
		services.drawStatusBar();
		resident[0x430] = 0;
		return endDialog();
	}
	if (!Game::completeRest(resident.data(), resident.size(), services))
		return false;
	_inEncounter = g_engine->focusedView() != this;
	return _inEncounter ? waitChild() : endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
