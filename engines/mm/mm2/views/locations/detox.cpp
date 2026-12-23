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
#include "mm/mm2/game/town_services.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/locations/detox.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

struct ResistanceChoice {
	const char *label;
	Data::CharacterField field;
};

static const ResistanceChoice kResistanceChoices[] = {
	{"Magic ------- ", Data::kMagicResistance},
	{"Energy ------ ", Data::kEnergyResistance},
	{"Fire -------- ", Data::kFireResistance},
	{"Sleep ------- ", Data::kSleepResistance},
	{"Electricity - ", Data::kElectricResistance},
	{"Poison ------ ", Data::kPoisonResistance},
	{"Cold -------- ", Data::kColdResistance},
	{"Acid -------- ", Data::kAcidResistance}
};

bool Detox::startDialog() {
	ScriptServices &services = scripts();
	byte *resident = services.engine.playResidentState().data();
	const bool scale = resident[Data::kCurrentMapId] != 0;
	resident[Data::kDirtyRegions] |= scale ? Data::kRedrawStatus : Data::kRedrawParty;
	_phase = scale ? kResistance : kGreeting;
	present();
	if (scale)
		waitCursor(services.centeredWindow.column, services.centeredWindow.row);
	else
		waitIndoor();
	return tick();
}

void Detox::draw() {
	ScriptServices &services = scripts();
	const byte *resident = g_engine->playResidentState().data();
	const int last = '0' + resident[Data::kPartyCount];
	if (_phase == kResistance) {
		services.drawEscapePrompt();
		services.drawCenteredMessage(Common::String::format("A scale!  Who will step on (1-%c)?", last).c_str());
		return;
	}
	if (_phase == kGreeting) {
		services.clearTrainingRegion(0);
		for (uint i = 0; i < ARRAYSIZE(Data::kDetoxGreeting); ++i) {
			services.setTrainingCursor(1, (byte)(i + 19));
			services.writeText(Data::kDetoxGreeting[i]);
		}
	} else if (_phase == kDetox) {
		services.clearTrainingRegion(0);
		services.setTrainingCursor(6, 20);
		services.writeText(Common::String::format("Who will be cleansed (1-%c)? ", last).c_str());
	} else if (resident[Data::kCurrentMapId]) {
		services.clearTrainingRegion(0);
		for (uint i = 0; i < ARRAYSIZE(kResistanceChoices); ++i) {
			services.setTrainingCursor(i & 1 ? 22 : 2, (byte)(19 + i / 2));
			services.writeText(kResistanceChoices[i].label);
			services.writeTrainingNumber(resident[_record + kResistanceChoices[i].field]);
		}
	} else {
		services.clearTrainingCells(1, 20, 38, 20);
		services.setTrainingCursor(4, 20);
		services.writeText(_insufficientGold ? "Sorry, you must have 100 gold." : "Their secondary skills are gone.");
	}
	g_engine->updateScreen();
}

bool Detox::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *resident = services.engine.playResidentState().data();
	if (_phase == kGreeting) {
		if (resident[(uint16)(Data::kCharacterClassification + key)] & 2)
			key -= 0x20;
		if (key != 'Y' && key != 'N')
			return waitIndoor();
		if (key == 'Y') {
			_phase = kDetox;
			present();
			return waitCursor(services.trainingColumn, services.trainingRow);
		}
	} else if (_phase != kResult) {
		const bool resistance = _phase == kResistance;
		key = (byte)key;
		if (key != 0x1b && (key < '1' || key > (byte)(resident[Data::kPartyCount] + '0')))
			return resistance ? waitCursor(services.centeredWindow.column, services.centeredWindow.row) :
				waitCursor(services.trainingColumn, services.trainingRow);
		if (key != 0x1b) {
			if (resistance) {
				services.trainingColumn = services.centeredWindow.column;
				services.trainingRow = services.centeredWindow.row;
				services.writeTrainingCharacter(key);
				const uint16 member = key - '1';
				if (member >= 8)
					return false;
				const uint16 slot = Data::partyRosterSlot(resident, member);
				if (slot >= 48)
					return false;
				_record = (uint16)(Data::kRoster + slot * Data::kCharacterRecordSize);
				resident[Data::kDirtyRegions] |= Data::kRedrawParty;
			} else {
				const uint16 index = key - '1';
				if (index >= 8)
					return false;
				const int16 slot = Data::signedPartyRosterSlot(resident, index);
				if (slot < 0 || slot >= 48)
					return false;
				const Game::CleanseResult result = Game::cleanseSkills(resident, services.engine.playResidentState().size(), slot);
				if (result == Game::kInvalidSkills)
					return false;
				_insufficientGold = result == Game::kInsufficientGold;
			}
			_phase = kResult;
			present();
			return waitIndoor();
		}
	}
	if (resident[Data::kCurrentMapId])
		services.drawPlayStatusSeparator();
	services.finishTrainingRegions();
	return endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
