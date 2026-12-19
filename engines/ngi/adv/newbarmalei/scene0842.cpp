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
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene0842.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/scenes.h"

namespace NGI {

namespace Newbarmalei {

namespace Sea {

const int kReturnIcons[5] = {0, 6, 5, 4, 0};
const int kCrabMode[5] = {0, 0, 2, 3, 1};
const int kCrabDelay[5] = {4, 60, 40, 30, 0};
const int kMineBudget[5] = {0, 1, 2, 3, 0};
const int kMinePush[12] = {0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0};
const int kKnockback[12] = {0, 1, 2, 3, 4, 8, 16, 18, 23, 25, 23, 18};
const int kBottleReach[4] = {13, 70, 70, 70};
const int kMinesAtLevel[12] = {0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};
const int kRespawnDistance[4] = {0, 2400, 1500, 1100};
const int kMessageDistance[4] = {0, 300, 250, 200};
const int kReturnIconsStage4[4] = {0, 6, 5, 4};
const int kMineBudgetStage4[4] = {0, 0, 0, 1};
const int kReturnIconsShip[4] = {0, 6, 5, 4};
const int kShipBoyPush[12] = {0, 1, 2, 3, 4, 5, 10, 15, 20, 25, 20, 15};
const int kShipObstaclePushX[12] = {0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0};
const int kShipObstaclePushY[12] = {0, 1, 2, 4, 5, 6, 8, 10, 8, 5, 3, 0};
const uint16 kFishIds[8] = {900, 906, 909, 916, 917, 2083, 2084, 0};
const int kFishMinLevel[8] = {1, 2, 2, 1, 2, 4, 4, 1};
const int kFishLevelLimit[8] = {1, 1, 3, 3, 4, 4, 1, 1};
const int kObstacleCount[4] = {0, 1, 1, 2};
const int kObstacleSpread[4] = {0, 100, 200, 100};

State &state() {
	static State s_state;

	return s_state;
}

// levelMapIndex (4E8A00)
int levelIndex(Game &game) {
	return game._progressState._levelDone;
}

// GetCursorPos
Common::Point cursorPosition(Game &game) {
	return Common::Point(game._mouse.x, game._mouse.y + 40);
}

// AniObject_pixelOverlap (474BE0)
bool pixelOverlap(AniObject *first, AniObject *second) {
	warning("STUB/untested: the pictures of the objects %d and %d are compared by their rectangles", first->_id, second->_id);

	return first->getBounds().intersects(second->getBounds());
}

} // End of namespace Sea

void registerScene0842(Game &game) {
}

} // End of namespace Newbarmalei

} // End of namespace NGI
