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

#ifndef NGI_BARMALEI2000_SCENE1673_H
#define NGI_BARMALEI2000_SCENE1673_H

#include "common/array.h"

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 0 (scene 1673, the jungle) */
struct JungleState {
	/** dword_4EA880: the id of the picture of the item that the hero holds, 0 without one */
	uint16 _heldId = 0;
	/** dword_4EA878, dword_4EA87C: the place the parrot waits at, 85 and 65 off the first one */
	int _meetX = 0;
	int _meetY = 0;
	/** dword_4EA884: the parrot is with the hero */
	bool _parrotFollows = false;
	/** dword_4EA8AC: the scene takes clicks; the message 2100 sets it */
	int _inputEnabled = 0;
	/** dword_4EA8B4: set by the init, the messages of the boy 1164 test it */
	int _standing = 0;
	/** dword_4EA8B8: 1 once the boy 1164 chases the hero */
	int _chaseState = 0;
	/** byte_4EA8A8: the music fades out, then the second one takes over */
	bool _fadeMusic = false;
	/** dword_4EA888: the pictures that move with the view */
	Common::Array<VisibleObject *> _scrolled;
};

/** The state of the stage */
JungleState &jungleState();

/** Scene1673_buildRunQueue (41B4A0): run queue to (x, y); the parrot crosses past the right end */
MessageQueue *buildJungleRunQueue(Game &game, bool fit, int startStatics, int x, int y, int startX, int startY);

/** Scene1673_parrotTimer (419A90): no code of the exe calls it */
void jungleParrotTimer(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
