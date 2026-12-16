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

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/messages.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/framework.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

int postHit(CGameObject *target, int hp, int kind, int sourceId, int x, int y, int speedX, int speedY) {
	// guard: the original calls a hit only with a target
	if (!target)
		return 0;

	Command cmd;

	cmd._cmd = 17;
	cmd._messageNum = 103;
	cmd._x = x;
	cmd._y = y;
	cmd._sceneClickX = speedX;
	cmd._sceneClickY = speedY;
	cmd._invId = kind;
	cmd._param = sourceId;
	cmd._auxParam = hp;

	return target->handleMessage(&cmd, 0);
}

} // End of namespace Vladimir

} // End of namespace NGI
