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

#ifndef MM_MM2_VIEWS_LOCATIONS_DETOX_H
#define MM_MM2_VIEWS_LOCATIONS_DETOX_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Presents the detox service to the party.
 */
class Detox : public ServiceDialog {
public:
	uint32 keymaps() const override {
		return _phase == kGreeting ? KBMODE_CONFIRM : _phase == kDetox ? KBMODE_PARTY : KBMODE_NONE;
	}

	/**
	 * Display the detox greeting, customer selection, resistance prompt or service outcome.
	 */
	void draw() override;

	/**
	 * Register the shared detox and resistance service.
	 */
	Detox() : ServiceDialog("Detox") {}

	/**
	 * Let the map service start the appropriate treatment dialog.
	 */
	using ServiceDialog::beginDialog;

private:
	/**
	 * Which choice or treatment result is awaiting a reply.
	 */
	enum Phase {
		kGreeting,   ///< Welcome the customer.
		kDetox,      ///< Present the detox choice.
		kResistance, ///< Show the available resistance choices.
		kResult      ///< Acknowledge treatment or refusal.
	};
	uint16 _record = 0;             ///< Resident offset of the selected character.
	bool _insufficientGold = false; ///< Show the refusal when the character cannot pay.
	Phase _phase = kGreeting;       ///< Selection or result awaiting acknowledgement.

	/**
	 * Handle confirmation and member selection, applying the requested service before displaying
	 * its result.
	 */
	bool handleInput(uint16 key) override;

	/**
	 * Start the detox greeting on map zero or the resistance prompt on other maps.
	 */
	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
