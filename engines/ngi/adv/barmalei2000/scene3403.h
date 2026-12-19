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

#ifndef NGI_BARMALEI2000_SCENE3403_H
#define NGI_BARMALEI2000_SCENE3403_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 11 (scene 3403, the well from the inside) */
struct WellState {
	/** wellin_inputEnabled: the scene takes clicks; the message 2100 sets it */
	int _inputEnabled = 1;
	/** wellin_onRope: the boy hangs on the rope */
	bool _onRope = true;
	/** wellin_stunned: a drop has hit the boy */
	bool _stunned = false;
	/** wellin_dropsEnabled: the drops fall (the timer 196 only runs when it is set) */
	bool _dropsEnabled = false;
	/** wellin_autoUp: the boy goes up by himself, after the rope has been let down */
	bool _autoUp = true;
	/** wellin_fallingAni: the drop that falls, wellin_fallStep: the steps of the fall left */
	AniObject *_fallingAni = nullptr;
	int _fallStep = 0;
	/** wellin_lastPick: the sound that the timer 593 started last */
	int _lastPick = -1;
	/** wellin_heldItem: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** wellin_timer196, wellin_timer3405, wellin_timer593 */
	TimedCommand *_timer196 = nullptr;
	TimedCommand *_timer3405 = nullptr;
	TimedCommand *_timer593 = nullptr;
};

/** The state of the stage */
WellState &wellState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
