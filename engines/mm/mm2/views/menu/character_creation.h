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

#ifndef MM_MM2_VIEWS_MENU_CHARACTER_CREATION_H
#define MM_MM2_VIEWS_MENU_CHARACTER_CREATION_H

#include "mm/mm2/data/characters.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/views/menu/roster_menu.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Rolls attributes and collects the choices for a new roster entry.
 */
class CharacterCreation : public RosterMenu {
public:
	/**
	 * Register the attribute roll and character creation screen.
	 */
	CharacterCreation() : RosterMenu("CharacterCreation") {}

	/**
	 * Reconstruct the throw, rolled attributes and prompts through the current choice.
	 */
	void draw() override;

	/**
	 * Discard queued input and begin a fresh throw.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Advance timed throw frames, route choices and exchanges, or finish name entry.
	 */
	bool tick() override;

private:
	/**
	 * Stages of rolling and adjusting attributes before naming the new character.
	 */
	enum State {
		kThrowing,  ///< Animate the attribute roll.
		kChoose,    ///< Accept or adjust the rolled attributes.
		kExchange,  ///< Choose the second attribute to swap.
		kRace,      ///< Apply the selected race.
		kAlignment, ///< Choose the new character's alignment.
		kSex,       ///< Choose the new character's sex.
		kName       ///< Edit the name before adding the character.
	};
	Gfx::ImageResource _throw; ///< Image resource for the attribute roll animation.
	State _state = kChoose;    ///< Creation step waiting for input or animation.
	uint _throwFrame = 0;      ///< Frame of the rolling animation.
	Data::CharacterRoll _roll; ///< Attributes and class choices for the prospective character.
	bool _rolled = false;      ///< An attribute roll is available to display and exchange.
	byte _classId = 0;         ///< Class selected for the new character.
	byte _race = 0;            ///< Race selected for attribute adjustments.
	byte _alignment = 0;       ///< Alignment to write to the character record.
	byte _sex = 0;             ///< Sex selected during creation.
	uint _exchangeStat = 0;    ///< First attribute selected for exchange, A through G mapped to 0 through 6.

	/**
	 * Handle a reroll, first exchange selection, eligible class choice or cancellation.
	 */
	void choose(int key);

	/**
	 * Record an alignment and request sex, or return to class selection.
	 */
	void chooseAlignment(int key);

	/**
	 * Apply the race selection before asking for alignment, or back out to the class list.
	 */
	void chooseRace(int key);

	/**
	 * Record sex and open the name editor, or return to the class list.
	 */
	void chooseSex(int key);

	/**
	 * Draw the creation choices and indicate when the roster has no free slot.
	 */
	void drawOptions();

	/**
	 * Display the rolled attributes and corresponding class choices.
	 */
	void drawRolled();

	/**
	 * Draw the indexed throw image if available.
	 */
	void drawThrow(uint imageIndex);

	/**
	 * Cancel an empty name, retry a failed creation or start another roll after saving the new character.
	 */
	void finishName(const Common::String &name);

	/**
	 * Roll attributes using the engine's resident random seed.
	 */
	void rollAttributes();

	/**
	 * Reset the throw sequence and display its first available step.
	 */
	void startThrow();

	/**
	 * Schedule the next available frame or roll the attributes when the animation ends.
	 */
	void stepThrow();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
