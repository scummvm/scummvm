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

#ifndef MM_MM2_VIEWS_LOCATIONS_TRAINING_H
#define MM_MM2_VIEWS_LOCATIONS_TRAINING_H

#include "mm/mm2/game/advancement.h"
#include "mm/mm2/game/advancement.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Shows each member's eligibility, training price and gains after advancement.
 */
class Training : public ServiceDialog {
public:
	uint32 keymaps() const override {
		return _phase == kGreeting ? KBMODE_CONFIRM :
			_phase == kMember ? KBMODE_PARTY | KBMODE_GATHER | KBMODE_TRAINING : KBMODE_NONE;
	}

	/**
	 * Display the greeting, experience deficit, training offer or advancement result.
	 */
	void draw() override;

	/**
	 * Register the town training hall.
	 */
	Training() : ServiceDialog("Training") {}

	/**
	 * Allow the town service to open the training hall.
	 */
	using ServiceDialog::beginDialog;

private:
	/**
	 * Which training screen receives input before or after a level gain.
	 */
	enum Phase {
		kGreeting, ///< Open the training hall.
		kMember,   ///< Review a member's experience and fee.
		kResult    ///< Show the gains or reason for refusal.
	};
	Phase _phase = kGreeting;       ///< Stage of selecting a trainee or reporting the result.
	uint16 _selected = 0;           ///< Zero-based position of the trainee in the party.
	uint16 _record = 0;             ///< Resident offset of the trainee's roster record.
	Game::TrainingResult _result;   ///< Gains and balance to report after training.
	uint32 _cost = 0;               ///< Gold needed to advance the selected character.
	uint32 _needed = 0;             ///< Experience still needed for the next level, zero if eligible.
	bool _hireling = false;         ///< The trainee occupies a hireling slot.
	bool _enoughExperience = false; ///< The member has reached the next level's experience threshold.

	/**
	 * Handle admission, customer changes, gold collection and advancement, returning to the member
	 * after a result.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Resolve the selected member and calculate missing experience or the cost of training before
	 * presenting the offer.
	 */
	bool showMember();

	/**
	 * Validate the town and begin the greeting with the first party member selected.
	 */
	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
