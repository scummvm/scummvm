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

/**
 * Presents the party's choices before combat and hands a fight to the combat view.
 */
class Encounter : public ServiceDialog {
public:
	uint32 keymaps() const override {
		if (_phase == kAmount)
			return KBMODE_TEXT;
		return _phase == kOptions ? KBMODE_ENCOUNTER | KBMODE_BATTLE : KBMODE_NONE;
	}

	/**
	 * Register the encounter dialog that precedes combat.
	 */
	Encounter() : ServiceDialog("Encounter") {}

	/**
	 * Allow play services to begin an encounter.
	 */
	using ServiceDialog::beginDialog;

	/**
	 * Draw the monster roster, surprise notice, response options or bribe prompt for the active phase.
	 */
	void draw() override;

private:
	/**
	 * Stages of meeting a monster group before combat, including surprise and bribery.
	 */
	enum Phase {
		kOpening,  ///< Begin the encounter presentation.
		kRoster,   ///< Show the monster group.
		kSurprise, ///< Resolve which side has the advantage.
		kOptions,  ///< Wait for the party's action.
		kBribe,    ///< Choose what to offer the monsters.
		kAmount,   ///< Enter the amount offered.
		kSuccess,  ///< Acknowledge a successful negotiation.
		kBattle    ///< Wait for the combat view to return.
	};
	Phase _phase = kOpening;                    ///< Stage of negotiation or entry into combat.
	Common::String _names[11];                  ///< Cached encounter names, including the extra row at index 10.
	byte _threshold = 0;                        ///< Reaction threshold of the leading monster.
	byte _monster = 0;                          ///< First monster ID used to select the encounter picture and record.
	byte _displayMode = 0;                      ///< Panel mode saved for the return from the encounter.
	uint16 _roll = 0;                           ///< Reaction roll retained while the player considers the options.
	uint16 _choice = 0;                         ///< Action key retained across a bribe prompt.

	/**
	 * Decode the lead monster and enter battle on monster surprise, otherwise retain its reaction
	 * threshold for negotiation.
	 */
	bool afterSurprise();

	/**
	 * Resolve a command against the reaction roll and continue with battle, another choice or the
	 * success notice.
	 */
	bool chooseAction(uint16 key);

	/**
	 * Frame the visible monster names and indicate additional members of a large group.
	 */
	void drawRoster();

	/**
	 * Release encounter records, restore the party and panel mode and reload map resources before closing.
	 */
	bool finish();

	/**
	 * Process surprise acknowledgement, reaction choices and bribe amounts, resuming after the
	 * combat child closes.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Save the party, load the monster group and prepare its reaction and surprise state before
	 * offering actions.
	 */
	bool prepareEncounter();

	/**
	 * Present the encounter commands and wait with the monster animation running.
	 */
	bool showOptions();

	/**
	 * Suspend the encounter dialog while the combat view runs.
	 */
	bool startBattle();

	/**
	 * Play the opening effect before preparing the monster group.
	 */
	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
