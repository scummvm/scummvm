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
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/locations/training.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

static void drawTrainingResult(ScriptServices &services, const Game::TrainingResult &result) {
	services.clearTrainingRegion(7);
	switch (result.outcome) {
	case Game::TrainingResult::kNeedGold:
		services.setTrainingCursor(18, 19);
		services.writeText("Sorry - you need");
		services.setTrainingCursor(18, 20);
		services.writeText("   more gold.");
		break;
	case Game::TrainingResult::kUnwell:
		services.setTrainingCursor(18, 19);
		services.writeText("You have to be well");
		services.setTrainingCursor(18, 20);
		services.writeText("   to train here.");
		break;
	case Game::TrainingResult::kAdvanced:
		services.setTrainingCursor(20, 19);
		services.writeText("You gained ");
		services.writeTrainingNumber(result.hitPoints);
		services.setTrainingCursor(20, 20);
		services.writeText(" hit points");
		if (result.spellLevels) {
			services.setTrainingCursor(20, 21);
			services.writeText("and new spells");
		}
		services.clearTrainingCells(7, 19, 15, 19);
		services.setTrainingCursor(7, 19);
		services.writeTrainingGold(result.gold);
		break;
	}
}

bool Training::showMember() {
	const byte *resident = g_engine->playResidentState().data();
	const uint size = g_engine->playResidentState().size();
	int16 roster;
	if (!Data::getPartyRecordOffset(resident, _selected, _record, roster))
		return false;
	_hireling = roster >= (int)Roster::kSlotCount;
	uint32 required;
	if (!Game::getTrainingExperience(resident, size, _record, required))
		return false;
	const uint32 experience = READ_LE_UINT32(resident + _record + Data::kExperience);
	_enoughExperience = experience >= required;
	_needed = _enoughExperience ? 0 : required - experience;
	if (_enoughExperience && !Game::calculateTrainingCost(resident, size, _record, (int16)_selected, _cost))
		return false;
	_phase = kMember;
	present();
	return waitMonster();
}

bool Training::startDialog() {
	byte *resident = g_engine->playResidentState().data();
	const byte town = resident[Data::kCurrentMapId];
	if (town >= ARRAYSIZE(Data::kTrainingGreetings))
		return false;
	_selected = 0;
	_cost = 0;
	resident[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	resident[Data::kDirtyRegions] |= (Data::kRedrawParty | Data::kRedrawMap);
	resident[Data::kActionResult] = 0;
	_phase = kGreeting;
	present();
	waitMonster();
	return tick();
}

void Training::draw() {
	ScriptServices &services = scripts();
	const byte *resident = g_engine->playResidentState().data();
	if (_phase == kGreeting) {
		const byte town = resident[Data::kCurrentMapId];
		services.clearTrainingRegion(0);
		for (uint i = 0; i < ARRAYSIZE(Data::kTrainingGreetings[town]); ++i) {
			services.setTrainingCursor(1, (byte)(i + 19));
			services.writeText(Data::kTrainingGreetings[town][i]);
		}
		return;
	}
	if (_phase == kResult) {
		drawTrainingResult(services, _result);
		return;
	}
	services.clearTrainingRegion(7);
	services.clearTrainingCells(2, 18, 15, 20);
	services.setTrainingCursor(2, 18);
	services.writeTrainingCharacter((byte)(_selected + '1'));
	services.writeText(") ");
	services.writeResidentText(_record);
	services.setTrainingCursor(2, 19);
	services.writeText(!_hireling ? "Gold=" : "Cost=");
	services.writeTrainingGold(READ_LE_UINT32(resident + _record + Data::kGold));
	if (!_hireling) {
		services.setTrainingCursor(2, 20);
		services.writeText("G-Gather Gold");
	}
	byte target = resident[_record + Data::kBaseLevel];
	if (target != 255)
		++target;
	services.setTrainingCursor(17, 18);
	services.writeText("Train for level ");
	services.writeTrainingNumber(target);
	services.setTrainingCursor(17, 20);
	if (!_enoughExperience) {
		services.writeText("  You need ");
		services.writeTrainingGold(_needed);
		services.setTrainingCursor(21, 21);
		services.writeText("more experience.");
	} else {
		services.writeText("Cost in gold = ");
		if (!_cost)
			services.writeText("free");
		else
			services.writeTrainingGold(_cost);
		services.setTrainingCursor(17, 21);
		services.writeText("Press 'T' to train");
	}
}

bool Training::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *resident = g_engine->playResidentState().data();
	if (_phase == kResult)
		return showMember();
	if (resident[(uint16)(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	if (_phase == kGreeting) {
		if (key != 'Y' && key != 'N')
			return waitMonster();
		if (key == 'N') {
			services.finishTrainingRegions();
			return endDialog();
		}
		resident[Data::kActionResult] = 1;
		resident[Data::kDirtyRegions] |= Data::kRedrawStatus;
		services.drawTrainingJunctions();
		services.drawEscapePrompt();
		services.clearTrainingRegion(2);
		services.setTrainingHighlight(true);
		services.setTrainingCursor(2, 17);
		services.writeText("  Training  ");
		services.setTrainingHighlight(false);
		services.setTrainingCursor(2, 21);
		services.writeText("#-Other Char");
		return showMember();
	}
	if (key == 0x1b) {
		services.drawTrainingSeparator();
		services.finishTrainingRegions();
		return endDialog();
	}
	if (key == 'G' && Data::signedPartyRosterSlot(resident, _selected) < (int)Roster::kSlotCount) {
		if (!services.gatherTrainingGold(_selected))
			return false;
		services.setTrainingCursor(7, 19);
		services.writeTrainingGold(READ_LE_UINT32(resident + _record + Data::kGold));
	} else if (key == 'T' && _enoughExperience) {
		if (!Game::trainCharacter(resident, g_engine->playResidentState().size(), _record, _cost, _result))
			return false;
		_phase = kResult;
		present();
	} else {
		const int16 index = (int16)(key - '1');
		if (index >= 0 && index < Data::partyMemberCount(resident)) {
			_selected = index;
			return showMember();
		}
	}
	return waitMonster();
}

} // namespace Views
} // namespace MM2
} // namespace MM
