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

#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/party_rest.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Rest::run() {
	Common::Array<byte> &resident = g_engine->playResidentState();
	if (resident.size() < 0x10000)
		return false;
	return beginDialog();
}

bool Rest::startDialog() {
	auto &resident = g_engine->playResidentState();
	_inEncounter = false;
	resident[Data::kDirtyRegions] = Data::kRedrawStatus;
	scripts().setDisplayPageZero();
	_allowed = Game::canRestHere(resident.data());
	present();
	if (!_allowed)
		return endDialog();
	waitAnswer();
	return tick();
}

void Rest::draw() {
	if (!_inEncounter)
		scripts().drawCenteredMessage(_allowed ? "Rest here? (Y/N)" : "Too dangerous!");
}

bool Rest::handleInput(uint16 key) {
	if (_inEncounter)
		return endDialog();
	Common::Array<byte> &resident = g_engine->playResidentState();
	ScriptServices &services = scripts();
	if (resident[(uint16)(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	if (key != 'Y' && key != 'N')
		return waitAnswer();
	if (key == 'N') {
		services.drawStatusBar();
		resident[Data::kDirtyRegions] = 0;
		return endDialog();
	}
	if (!Game::completeRest(resident.data(), resident.size(), services))
		return false;
	_inEncounter = g_engine->focusedView() != this;
	return _inEncounter ? waitChild() : endDialog();
}

bool Rest::waitAnswer() {
	return g_engine->playResidentState()[Data::kOutdoors] ? waitKey() : waitIndoor();
}

} // namespace Views
} // namespace MM2
} // namespace MM
