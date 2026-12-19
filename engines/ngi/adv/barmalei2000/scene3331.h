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

#ifndef NGI_BARMALEI2000_SCENE3331_H
#define NGI_BARMALEI2000_SCENE3331_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 13 (scene 3331, the ways) */
struct WaysState {
	/** ways2_inputEnabled (4F1054): the clicks are taken, the message 2100 sets it */
	int _inputEnabled = 0;
	/** ways2_heldItem (4F1034): the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** ways2_robberFirst (4F0E1C), ways2_robberSecond (4F0E20): the robbers have been shown */
	bool _robberFirst = false;
	bool _robberSecond = false;
	/** ways2_elefShown (4F0E34), ways2_monkeyShown (4F0E30): the animals joined the scene once */
	bool _elefShown = false;
	bool _monkeyShown = false;
	/** ways2_timer4260 (4F1030), ways2_timer4269 (4F1040) */
	TimedCommand *_timer4260 = nullptr;
	TimedCommand *_timer4269 = nullptr;
};

/** The state of the stage */
WaysState &waysState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
