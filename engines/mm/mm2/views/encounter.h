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


#ifndef MM_MM2_VIEWS_ENCOUNTER_H
#define MM_MM2_VIEWS_ENCOUNTER_H

#include "mm/mm2/metaengine.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

class Encounter : public ServiceDialog {
	enum Phase { kOpening, kRoster, kSurprise, kOptions, kBribe, kAmount, kSuccess, kBattle };
	Phase _phase = kOpening;
	Common::String _names[11];
	KeybindingMode _previousMode = KBMODE_PLAY;
	byte _threshold = 0, _monster = 0;
	byte _displayMode = 0;
	uint16 _roll = 0, _choice = 0;

	bool startDialog() override;
	void drawRoster();
	bool prepareEncounter();
	bool afterSurprise();
	bool showOptions();
	bool chooseAction(uint16 key);
	bool startBattle();
	bool handleInput(uint16 key) override;
	bool finish();

public:
	Encounter() : ServiceDialog("Encounter") {}
	using ServiceDialog::beginDialog;
	void draw() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
