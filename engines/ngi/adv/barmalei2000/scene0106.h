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


#ifndef NGI_BARMALEI2000_SCENE0106_H
#define NGI_BARMALEI2000_SCENE0106_H

#include "common/array.h"

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 22 (scene 106, the savanna); they stay between runs */
struct SavannaState {
	/** dword_4E166C (the first one): the boy may jump */
	bool _jumpEnabled = true;
	/** s22_jumpOffset (4EAA5C): what the jump lifted the boy by and is still to give back */
	int _slideOffset = 0;
	/** s22_ticks (4EAA80): the ticks of the run */
	int _ticks = 0;
	/** s22_lastObstacle (4EAAFC): the obstacle that was put out last */
	AniObject *_lastObstacle = nullptr;
	/** s22_scrollStopped (4EAB0C): the view does not scroll any more */
	bool _stopped = false;
	/** s22_lose (4E1668): how far to the right of the view the boy stands when the robber has him */
	int _lose = 200;
	/** s22_state (4EAB2C): the scene that the next tick shows, 0 for none */
	int _state = 0;
	/** dword_4EAAB0, dword_4EAAB4: the speed of the view */
	int _scrollX = 0;
	int _scrollY = 0;
	/** dword_4E1660, dword_4E1664, dword_4EAAA8 (lion.000): the move of ground, boy and near row */
	int _groundMove = -8;
	int _boyMove = -3;
	int _nearMove = -10;
	/** dword_4EAAAC: lift of the near row; dword_4EAAE8, dword_4EAAEC: move and lift of the far row */
	int _nearLift = 0;
	int _farMove = -2;
	int _farLift = 0;
	/** dword_4EAB14: the robber has the boy, the view stands */
	bool _caught = false;
	/** dword_4EAB08: the last picture is on */
	bool _finale = false;
	/** dword_4EAB10: the parrot has flown ahead */
	bool _parrotAhead = false;
	/** dword_4EAB04: the end of the parrot has been sent */
	bool _parrotEnd = false;
	/** dword_4EAB18: the parrot is held in its flight */
	bool _parrotHeld = false;
	/** byte_4EAB1C: the run is over */
	bool _over = false;
	/** byte_4EAB20: the boy runs off to the right */
	bool _runOff = false;
	/** dword_4EAB30: the movie has been shown */
	bool _movieShown = false;
	/** unk_4EAA24 (hit), unk_4EAA64 (on the way), unk_4EAA8C (waiting): the obstacles */
	Common::Array<AniObject *> _hit;
	Common::Array<AniObject *> _active;
	Common::Array<AniObject *> _pool;
	/** unk_4EAA44 (far), unk_4EAACC (near): the rows of pictures */
	Common::Array<PictureObject *> _far;
	Common::Array<PictureObject *> _near;
};

SavannaState &savannaState();

/** Scene0106_init_stage22 (42B950) */
void savannaInit(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
