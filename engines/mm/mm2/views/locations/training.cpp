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

#include "common/endian.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/views/locations/training.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Training::visit() {
	ScriptServices &services = scripts();
	byte *resident = g_engine->playResidentState().data();
	_selected = 0;
	_cost = 0;
	beginDialog();
	resident[0x50ff] = 0xfd;
	resident[0x430] |= 6;
	services.clearTrainingRegion(0);
	for (uint16 i = 0; i < 4; ++i) {
		services.setTrainingCursor(1, byte(i + 19));
		services.writeTrainingString(READ_LE_UINT16(resident + 0x2e3c + resident[0x392] * 8 + i * 2));
	}
	resident[0x42f] = 0;
	_phase = kGreeting;
	waitMonster();
	return tick();
}

bool Training::showMember() {
	ScriptServices &services = scripts();
	byte *resident = g_engine->playResidentState().data();
	const uint residentSize = g_engine->playResidentState().size();
	int16 roster;
	_phase = kMember;
	services.clearTrainingRegion(7);
	if (!Data::getPartyRecordOffset(resident, _selected, _record, roster)) return false;
	services.clearTrainingCells(2, 18, 15, 20);
	services.setTrainingCursor(2, 18);
	services.writeTrainingCharacter(byte(_selected + '1'));
	services.writeTrainingString(0x2fdc);
	services.writeTrainingString(_record);
	services.setTrainingCursor(2, 19);
	services.writeTrainingString(roster < 24 ? 0x2fdf : 0x2ff3);
	services.writeTrainingGold(READ_LE_UINT32(resident + _record + 0x66));
	if (roster < 24) { services.setTrainingCursor(2, 20); services.writeTrainingString(0x2fe5); }
	byte target = resident[_record + 0x20];
	if (target != 255) ++target;
	uint32 required;
	if (!Game::getTrainingExperience(resident, residentSize, _record, required)) return false;
	services.setTrainingCursor(17, 18); services.writeTrainingString(0x3013); services.writeTrainingNumber(target);
	const uint32 experience = READ_LE_UINT32(resident + _record + 0x62);
	_enoughExperience = experience >= required;
	services.setTrainingCursor(17, 20);
	if (!_enoughExperience) {
		services.writeTrainingString(0x3024); services.writeTrainingGold(required - experience);
		services.setTrainingCursor(21, 21); services.writeTrainingString(0x3030);
	} else {
		if (!Game::calculateTrainingCost(resident, residentSize, _record, int16(_selected), _cost)) return false;
		services.writeTrainingString(0x3041);
		if (!_cost) services.writeTrainingString(0x3051); else services.writeTrainingGold(_cost);
		services.setTrainingCursor(17, 21); services.writeTrainingString(0x3056);
	}
	return waitMonster();
}

bool Training::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *resident = g_engine->playResidentState().data();
	if (_phase == kResult)
		return showMember();
	if (resident[uint16(0x482b + key)] & 2)
		key -= 0x20;
	if (_phase == kGreeting) {
		if (key != 'Y' && key != 'N')
			return waitMonster();
		if (key == 'N') {
			services.finishTrainingRegions();
			return endDialog();
		}
		resident[0x42f] = 1;
		resident[0x430] |= 1;
		services.drawTrainingJunctions();
		services.drawTrainingEscape();
		services.clearTrainingRegion(2);
		services.setTrainingHighlight(true);
		services.setTrainingCursor(2, 17); services.writeTrainingString(0x2ff9);
		services.setTrainingHighlight(false);
		services.setTrainingCursor(2, 21); services.writeTrainingString(0x3006);
		return showMember();
	}
	if (key == 0x1b) {
		services.drawTrainingSeparator();
		services.finishTrainingRegions();
		return endDialog();
	}
	if (key == 'G' && int16(READ_LE_UINT16(resident + 0x416 + _selected * 2)) < 24) {
		if (!services.gatherTrainingGold(_selected))
			return false;
		services.setTrainingCursor(7, 19);
		services.writeTrainingGold(READ_LE_UINT32(resident + _record + 0x66));
	} else if (key == 'T' && _enoughExperience) {
		if (!Game::trainCharacter(resident, g_engine->playResidentState().size(), _record, _cost, services))
			return false;
		_phase = kResult;
	} else {
		const int16 index = int16(uint16(key - '1'));
		if (index >= 0 && index < int16(READ_LE_UINT16(resident + 0x426))) {
			_selected = index;
			return showMember();
		}
	}
	return waitMonster();
}

} // namespace Views
} // namespace MM2
} // namespace MM
