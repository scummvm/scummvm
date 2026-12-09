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

#include "mm/mm2/views/play/script_services.h"
#include "common/endian.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/locations/arena.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Arena::visit(ScriptServices &services) {
	beginDialog();
	byte *resident = services.engine.playResidentState().data();
	resident[0x430] |= 2;
	bool found = false; uint16 record = 0, slot = 0; byte ticket = 0;
	for (uint16 member = 0; int16(member) < int16(READ_LE_UINT16(resident + 0x426)); ++member) {
		if (member >= 8) return false;
		const uint16 roster = READ_LE_UINT16(resident + 0x416 + member * 2);
		if (roster >= 48) return false;
		record = uint16(0x7e20 + roster * 0x82); slot = 0;
		do { ticket = resident[record + 0x3a + slot]; if (ticket > 0xcf && ticket < 0xd4) found = true; }
		while (!found && ++slot < 6);
		if (found) break;
	}
	if (!found) {
		services.clearTrainingRegion(0);
		services.setTrainingCursor(2, 20); services.writeTrainingString(0x4060);
		services.setTrainingCursor(9, 21); services.writeTrainingString(0x4085);
	} else {
		resident[0x42f] = byte(ticket + 0x30);
		if (!Data::removeBackpackSlot(resident + record, 0x82, slot)) return false;
		services.clearTrainingRegion(0);
		services.setTrainingCursor(1, 20); services.writeTrainingString(0x409d);
		services.setTrainingCursor(9, 21); services.writeTrainingString(0x40c3);
		const byte tier = resident[0x42f];
		const byte townTier = resident[0x4102 + resident[0x392]];
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 roll;
		if (!rng.range(1, 16, roll)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		for (uint16 i = 0; i < 11; ++i) resident[0x9680 + i] = 0;
		const int16 count = int16(READ_LE_UINT16(resident + 0x426));
		if (count > 8) return false;
		for (int16 i = 0; i < count; ++i) resident[0x9680 + i] = byte((tier * 3 + townTier) * 16 + byte(roll));
		resident[0x415] = 0x80;
		_ticket = ticket;
		_phase = kBattle;
		waitChild();
		if (!services.startPlayEncounter()) return false;
		return tick();
	}
	return showResult();
}

bool Arena::finishBattle() {
	ScriptServices &services = scripts();
	byte *resident = g_engine->playResidentState().data();
	if (!resident[0x509]) resident[0x395] = 1;
	else {
		resident[0x509] = 0;
		if (!Game::clearPendingTreasure(resident, services.engine.playResidentState().size())) return false;
		const byte tier = byte(_ticket + 0x30); byte town = resident[0x392]; if (town > 2) town = 2;
		const uint16 rewardOffset = uint16(0x4108 + tier * 12 + town * 4);
		uint32 reward = READ_LE_UINT32(resident + rewardOffset);
		const uint16 tableIndex = tier * 3 + town;
		for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
			if (i >= 8) return false;
			const int16 roster = int16(READ_LE_UINT16(resident + 0x416 + i * 2));
			if (roster < 0 || roster >= 48) return false;
			const uint16 member = uint16(0x7e20 + roster * 0x82);
			if (roster < 24) {
				WRITE_LE_UINT32(resident + member + 0x66, READ_LE_UINT32(resident + member + 0x66) + reward);
				reward = 0;
			}
			resident[uint16(member + 0x79 + resident[0x4138 + tableIndex])] |= resident[0x4144 + tableIndex];
		}
		services.clearTrainingRegion(0); services.setTrainingCursor(5, 20); services.writeTrainingString(0x40da);
		services.writeTrainingGold(READ_LE_UINT32(resident + rewardOffset)); services.writeTrainingString(0x40ef);
	}
	return showResult();
}

bool Arena::showResult() {
	if (g_engine->playResidentState()[0x395])
		return leave();
	g_engine->updateScreen();
	_phase = kMessage;
	return waitKey();
}

bool Arena::handleInput(uint16) {
	if (_phase == kBattle)
		return finishBattle();
	Common::Array<byte> &resident = g_engine->playResidentState();
	return Views::handleDirtyRegions(resident.data(), resident.size(), scripts()) && leave();
}

bool Arena::leave() {
	byte *resident = g_engine->playResidentState().data();
	resident[0x59c8] |= 0x80;
	resident[uint16(0x5ad6 + resident[0x393] + resident[0x394] * 16)] |= 0x80;
	return endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
