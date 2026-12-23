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

#include "common/endian.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/town_services.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/locations/arena.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Arena::finishBattle() {
	ScriptServices &services = scripts();
	byte *resident = g_engine->playResidentState().data();
	bool won;
	if (!Game::settleArenaBattle(resident, services.engine.playResidentState().size(), _ticket, won, _reward))
		return false;
	_notice = won ? kWinner : kNone;
	present();
	return showResult();
}

bool Arena::startDialog() {
	ScriptServices &services = scripts();
	byte *resident = services.engine.playResidentState().data();
	resident[Data::kDirtyRegions] |= Data::kRedrawParty;
	bool found;
	byte ticket;
	if (!Game::takeArenaTicket(resident, found, ticket))
		return false;
	_notice = found ? kAccepted : kNoTicket;
	present();
	if (found) {
		if (!Game::rollArenaEncounter(resident))
			return false;
		_ticket = ticket;
		_phase = kBattle;
		_notice = kNone;
		waitChild();
		if (!services.startPlayEncounter())
			return false;
		return tick();
	}
	return showResult();
}

void Arena::draw() {
	ScriptServices &services = scripts();
	if (_notice == kNone)
		return;
	services.clearTrainingRegion(0);
	if (_notice == kWinner) {
		services.setTrainingCursor(5, 20);
		services.writeText("Winner, you receive ");
		services.writeTrainingGold(_reward);
		services.writeText(" gold");
	} else {
		services.setTrainingCursor(_notice == kNoTicket ? 2 : 1, 20);
		services.writeText(_notice == kNoTicket ? "Sorry, but you must have a ticket to" : "The games master accepts your ticket.");
		services.setTrainingCursor(9, 21);
		services.writeText(_notice == kNoTicket ? "compete in these games." : " Let the battle begin!");
	}
}

bool Arena::handleInput(uint16) {
	if (_phase == kBattle)
		return finishBattle();
	Common::Array<byte> &resident = g_engine->playResidentState();
	return scripts().redrawRegions(resident.data(), resident.size()) && leave();
}

bool Arena::leave() {
	byte *resident = g_engine->playResidentState().data();
	Game::leaveArenaCell(resident);
	return endDialog();
}

bool Arena::showResult() {
	if (g_engine->playResidentState()[Data::kPlayExitState])
		return leave();
	g_engine->updateScreen();
	_phase = kMessage;
	return waitKey();
}

} // namespace Views
} // namespace MM2
} // namespace MM
