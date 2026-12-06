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

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// Delay between two frames of Thad's walk. The original has none: the speed depended on the computer
static const uint32 kWalkStepDelay = 60;	// CHECKME

bool GameDarkHalf::walkIsPixelWalkable(int x, int y) const {
	if (x < 0 || x > 320 || y < 30 || y > 130)
		return false;
	return testGrid(kWalkGrid, x, y);
}

// moves the destination to the center of its 10x10 cell, then to the nearest walkable cell
bool GameDarkHalf::walkAdjustDestPoint(int x, int y) {
	_walkDestX = x / 10 * 10 + 5;
	_walkDestY = y / 10 * 10 + 5;
	if (walkIsPixelWalkable(_walkDestX, _walkDestY))
		return true;

	for (int distance = 10; distance < 300; distance += 10) {
		for (int delta = 0; delta <= distance; delta += 10) {
			if (walkIsPixelWalkable(_walkDestX + delta, _walkDestY + distance)) {
				_walkDestX += delta;
				_walkDestY += distance;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - delta, _walkDestY + distance)) {
				_walkDestX -= delta;
				_walkDestY += distance;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX + delta, _walkDestY - distance)) {
				_walkDestX += delta;
				_walkDestY -= distance;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - delta, _walkDestY - distance)) {
				_walkDestX -= delta;
				_walkDestY -= distance;
				return true;
			}
		}
		for (int delta = 0; delta <= distance; delta += 10) {
			if (walkIsPixelWalkable(_walkDestX + distance, _walkDestY + delta)) {
				_walkDestX += distance;
				_walkDestY += delta;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX + distance, _walkDestY - delta)) {
				_walkDestX += distance;
				_walkDestY -= delta;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - distance, _walkDestY + delta)) {
				_walkDestX -= distance;
				_walkDestY += delta;
				return true;
			}
			if (walkIsPixelWalkable(_walkDestX - distance, _walkDestY - delta)) {
				_walkDestX -= distance;
				_walkDestY -= delta;
				return true;
			}
		}
	}

	return false;
}

// general direction (index of kWalkStepsByDirection) of a move from a point to the destination,
// from the delta between the point and the destination (point - destination)
int GameDarkHalf::walkGetDirection(int deltaX, int deltaY) const {
	if (deltaY < 0) {
		if (deltaX < 0) {
			if (deltaX * 2 > deltaY)
				return 0;
			return (deltaY * 2 > deltaX) ? 5 : 7;
		}
		if (deltaX * -2 > deltaY)
			return 0;
		return (deltaY * -2 < deltaX) ? 1 : 6;
	}
	if (deltaX < 0) {
		if (deltaX * -2 < deltaY)
			return 3;
		return (deltaY * -2 > deltaX) ? 5 : 4;
	}
	if (deltaX * 2 < deltaY)
		return 3;
	return (deltaY * 2 < deltaX) ? 1 : 2;
}

// The original uses the index (y / 10) * 32 + x / 10 - 97, i.e. (y / 10 - 3) * 32 + x / 10 - 1:
// the cells are shifted by one, and the cell at (0, 30) is the byte before the array (the high byte of _walkDestY).
// Here, the array has one more byte at the beginning instead.
byte *GameDarkHalf::walkGetVisitedCell(int x, int y) {
	const int index = (y / 10 - 3) * 32 + x / 10 - 1 + 1;
	if (index < 0 || index >= (int)sizeof(_walkVisitedCells))
		return nullptr;
	return &_walkVisitedCells[index];
}

// moves the position by one step, if the new cell isn't already in the path (points 0 to pointsCount - 1),
// isn't marked as a dead end, and is walkable. Note: the walk grid is tested without the bounds of walkIsPixelWalkable
bool GameDarkHalf::walkStep(int &x, int &y, int step, int pointsCount) {
	int newX = x, newY = y;
	switch (step) {
	case 0:
		newY += 10;
		break;
	case 1:
		newX -= 10;
		break;
	case 2:
		newX -= 10;
		newY -= 10;
		break;
	case 3:
		newY -= 10;
		break;
	case 4:
		newX += 10;
		newY -= 10;
		break;
	case 5:
		newX += 10;
		break;
	case 6:
		newX -= 10;
		newY += 10;
		break;
	case 7:
		newX += 10;
		newY += 10;
		break;
	default:
		break;
	}

	for (int i = 0; i < pointsCount; ++i) {
		if (_walkPoints[i].x == newX && _walkPoints[i].y == newY)
			return false;
	}

	const byte *visitedCell = walkGetVisitedCell(newX, newY);
	if (visitedCell && *visitedCell)
		return false;

	if (!testGrid(kWalkGrid, newX, newY))
		return false;

	x = newX;
	y = newY;
	return true;
}

void GameDarkHalf::walkSetPoint(int x, int y, int step, int pointIndex) {
	WalkPoint &walkPoint = _walkPoints[pointIndex];
	// The diagonal steps down (6 and 7) use the sprites facing the player
	walkPoint.direction = (step > 5) ? 0 : step;
	walkPoint.x = x;
	walkPoint.y = y;
	walkPoint.isBehindStaticObjects = isStaticObjectGridSet(x, y);
}

// depth-first search of a path from (x, y) to (_walkDestX, _walkDestY), one 10-pixel step at a time.
// Returns the index of the last point of the path, or 0 when no path is found (as when the first step is the last one)
int GameDarkHalf::walkCalcPath(int x, int y, int previousStep, int depth) {
	if (depth > 35)
		return 0;

	const int direction = walkGetDirection(x - _walkDestX, y - _walkDestY);
	for (int i = 0; i < 5; ++i) {
		const int step = kWalkStepsByDirection[direction][i];
		// Never go back
		if (step == kOppositeWalkSteps[previousStep])
			continue;
		if (!walkStep(x, y, step, depth))
			continue;

		walkSetPoint(x, y, step, depth);
		if (x == _walkDestX && y == _walkDestY)
			return depth;

		const int lastPoint = walkCalcPath(x, y, step, depth + 1);
		if (lastPoint != 0)
			return lastPoint;

		// Dead end: go back to the previous cell. With pointsCount -1, the path isn't checked
		walkStep(x, y, kOppositeWalkSteps[step], -1);
	}

	byte *visitedCell = walkGetVisitedCell(x, y);
	if (visitedCell)
		*visitedCell = 1;
	return 0;
}

// guess_walkTo
bool GameDarkHalf::walkTo(int destX, int destY) {
	// TODO: return false when bit 0x4000 of word_41808 is set

	// In the bedroom, coming from the top left part, Thad first goes around the bed
	if (_roomNumber == 1 && _thadY < 90 && _thadX < 180 && destX > 150)
		walkTo(95, 95);

	memset(_walkVisitedCells, 0, sizeof(_walkVisitedCells));

	// TODO: walkAdjustDestPerRoom changes the destination in rooms 23 and 20, depending on the game state

	if (!walkAdjustDestPoint(destX, destY))
		return false;
	if (_walkDestX == _thadX && _walkDestY == _thadY)
		return false;

	// TODO: room 23: bit 0x80 of word_41800 is cleared
	_isInventoryOpen = false;
	// TODO: depending on the game state, sub_19C61, sub_22011 or sub_21C80 are called, and bit 0x100 of word_41802 is cleared
	// TODO: room 4: when bit 0x80 of word_41804 is set, _walkDestX is limited to 255

	const int lastPoint = walkCalcPath(_thadX, _thadY, 8, 0);
	_thadX = _walkPoints[lastPoint].x;
	_thadY = _walkPoints[lastPoint].y;
	// TODO: guess_isWalking = 1 during the walk

	for (int i = 0; i <= lastPoint; ++i) {
		const WalkPoint &walkPoint = _walkPoints[i];
		WWSurface *roomSurface = new WWSurface(320, 132);
		roomSurface->drawSurface(_backgroundSurface, 0, 0);
		drawThadSprite(roomSurface, _walkingSprites[walkPoint.direction][i % 4], walkPoint.x, walkPoint.y);
		if (walkPoint.isBehindStaticObjects)
			drawStaticRoomObjects(roomSurface);
		_vm->_screen->drawSurface(roomSurface, 0, 0);
		delete roomSurface;
		_vm->waitMillis(kWalkStepDelay);
	}

	_thadDirection = _walkPoints[lastPoint].direction;
	if (_hotspotTextId == -1) {
		// TODO: guess_walkEnd, which also handles the exits of the rooms
		displayCharacterSpriteAction(_thadDirection, 0);
	} else {
		displayCharacterSpriteAction(_thadDirection, 0);
	}

	// TODO: guess_isWalking = 0, events of room 20 (sub_23959...) and word_45C7E (sub_196F9)
	return true;
}

} // End of namespace DarkHalf
} // End of namespace WW
