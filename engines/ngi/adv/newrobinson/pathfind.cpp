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

#include "common/textconsole.h"

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

namespace {

// The cells of the search are blocks of ints as in the original: distance, 100 ways of 60 steps,
// the length of every way, the queued flag, the number of ways. A way longer than the room writes
// into the next fields as in the original; the array ends are guarded and it starts with zeros.
enum {
	kNodeInts = 6103,
	kWayMax = 100,
	kWayInts = 60,
	kLengthAt = 6001,
	kQueuedAt = 6101,
	kCountAt = 6102,
	kUnreached = 999
};

// g_walkWeightsNumpad (46D6D8), g_walkWeightsArrow (46D700): the cost of a step, directions 1 .. 9
const int kWeightsNumpad[10] = { 0, 3, 2, 3, 2, 0, 2, 3, 2, 3 };
const int kWeightsArrow[10] = { 0, 0, 2, 0, 2, 0, 2, 0, 2, 0 };

class Search {
public:
	Search(Scene &scene, int moveType) : _scene(scene), _moveType(moveType), _nodes(kNodeInts * (scene._gridRows * scene._gridColumns + 1), 0) {}

	/** The int at a place of a cell block; a place outside the array reads 0 and is not written */
	int &at(int cell, int offset) {
		const int index = cell * kNodeInts + offset;

		if (index < 0 || index >= static_cast<int>(_nodes.size())) {
			_dummy = 0;

			return _dummy;
		}

		return _nodes[index];
	}

	int cell(int x, int y) const {
		return _scene.gridIndex(x, y);
	}

	int &distance(int cell) { return at(cell, 0); }
	int &way(int cell, int way, int step) { return at(cell, 1 + kWayInts * way + step); }
	int &length(int cell, int way) { return at(cell, kLengthAt + way); }
	int &queued(int cell) { return at(cell, kQueuedAt); }
	int &count(int cell) { return at(cell, kCountAt); }

	void relax(int fromX, int fromY, int toX, int toY, int targetX, int targetY, int &settled, int dir, int weight);
	int expand(int x, int y, int targetX, int targetY, int settled);
	void nearest(int &x, int &y);

	Scene &_scene;
	int _moveType;
	Common::Array<int> _nodes;
	int _dummy = 0;
};

// Path_relax (410D00)
void Search::relax(int fromX, int fromY, int toX, int toY, int targetX, int targetY, int &settled, int dir, int weight) {
	if (toX < 0 || toY < 0 || toX >= _scene._gridColumns || toY >= _scene._gridRows)
		return;

	const int to = cell(toX, toY);
	const int from = cell(fromX, fromY);

	// auto-accepted crash guard: the start cell at the lower edge of the grid is one past the array
	const bool fromBlocked = from < static_cast<int>(_scene._grid.size()) && _scene._grid[from]._dir[dir] == 1;

	if (_scene._grid[to]._closed == 1 || fromBlocked)
		return;

	if (distance(to) < weight + distance(from))
		return;

	const int total = weight + distance(from);

	if (total > distance(cell(targetX, targetY)))
		return;

	settled = 0;
	queued(to) = 1;

	// the bounds are read again in every pass: a way past the 100th lies in the count of the cell
	if (distance(to) == total) {
		for (int i = count(to); i < count(from) + count(to); i++) {
			for (int j = 0; j < length(from, i - count(to)); j++)
				way(to, i, j) = way(from, i - count(to), j);

			length(to, i) = length(from, i - count(to));
			way(to, i, length(to, i)) = dir;
			length(to, i)++;
		}

		count(to) += count(from);
	} else {
		count(to) = 0;

		for (int k = count(to); k < count(from) + count(to); k++) {
			for (int m = 0; m < length(from, k); m++)
				way(to, k, m) = way(from, k, m);

			length(to, k) = length(from, k);
			way(to, k, length(to, k)) = dir;
			length(to, k)++;
		}

		count(to) = count(from);
	}

	distance(to) = total;
}

// Char_expandCell (411530)
int Search::expand(int x, int y, int targetX, int targetY, int settled) {
	int w[10] = {};

	if (_moveType == 0)
		memcpy(w, kWeightsNumpad, sizeof(w));
	else if (_moveType == 1)
		memcpy(w, kWeightsArrow, sizeof(w));

	queued(cell(x, y)) = 0;

	if (w[7] > 0)
		relax(x, y, x - 1, y - 1, targetX, targetY, settled, 7, w[7]);

	if (w[8] > 0)
		relax(x, y, x, y - 1, targetX, targetY, settled, 8, w[8]);

	if (w[9] > 0)
		relax(x, y, x + 1, y - 1, targetX, targetY, settled, 9, w[9]);

	if (w[4] > 0)
		relax(x, y, x - 1, y, targetX, targetY, settled, 4, w[4]);

	if (w[6] > 0)
		relax(x, y, x + 1, y, targetX, targetY, settled, 6, w[6]);

	if (w[1] > 0)
		relax(x, y, x - 1, y + 1, targetX, targetY, settled, 1, w[1]);

	if (w[2] > 0)
		relax(x, y, x, y + 1, targetX, targetY, settled, 2, w[2]);

	if (w[3] > 0)
		relax(x, y, x + 1, y + 1, targetX, targetY, settled, 3, w[3]);

	return settled;
}

// Path_nearestReachable (410A90): the cell that is nearest to the target in the weights of a step
void Search::nearest(int &x, int &y) {
	int best = kUnreached;
	int bestX = 0;
	int bestY = 0;

	for (int i = 0; i < _scene._gridColumns; i++) {
		for (int j = 0; j < _scene._gridRows; j++) {
			const int dx = ABS(x - i);
			const int dy = ABS(y - j);
			const int low = MIN(dx, dy);
			const int high = MAX(dx, dy);
			const int cost = 3 * low + 2 * (high - low);

			if (cost >= best || distance(cell(i, j)) >= kUnreached) {
				if (cost == best) {
					if (distance(cell(i, j)) < distance(cell(bestX, bestY))) {
						best = cost;
						bestX = i;
						bestY = j;
					}
				}
			} else {
				best = cost;
				bestX = i;
				bestY = j;
			}
		}
	}

	x = bestX;
	y = bestY;
}

} // End of anonymous namespace

// Char_findPath (4105A0): the steps (numpad directions) to the target or to the nearest cell
// that can be reached; ok is 0 if the target cannot be reached; 0 steps if that cell is the start
int findPath(Scene &scene, int moveType, int targetX, int targetY, int *out, int startX, int startY, int &ok) {
	Search search(scene, moveType);
	const int cells = scene._gridRows * scene._gridColumns;
	int count = 0;
	int settled = 0;
	int bestScore = kUnreached;

	for (int i = 0; i < cells; i++) {
		search.distance(i) = kUnreached;
		search.queued(i) = 0;
		search.count(i) = 0;
	}

	const int start = search.cell(startX, startY);

	search.length(start, 0) = 0;
	search.distance(start) = 0;
	search.count(start) = 1;
	search.expand(startX, startY, targetX, targetY, 1);

	while (settled != 1) {
		settled = 1;

		for (int j = 0; j < scene._gridRows; j++) {
			for (int k = 0; k < scene._gridColumns; k++) {
				if (search.queued(search.cell(k, j)) == 1)
					settled = search.expand(k, j, targetX, targetY, settled);
			}
		}
	}

	if (search.distance(search.cell(targetX, targetY)) == kUnreached) {
		search.nearest(targetX, targetY);
		ok = 0;

		if (targetX == startX && targetY == startY)
			return 0;
	}

	const int target = search.cell(targetX, targetY);
	int bestWay = 0;

	for (int m = 0; m < search.count(target); m++) {
		int turns = 0;

		for (int n = 0; n < search.length(target, m); n++) {
			if (search.way(target, m, n + 1) != search.way(target, m, n))
				turns++;
		}

		if (bestScore > turns) {
			bestWay = m;
			bestScore = turns;
		}
	}

	for (int i = 0; i < search.length(target, bestWay); i++)
		out[count++] = search.way(target, bestWay, i);

	return count;
}

// Char_walkTo (40F110)
bool Character::walkTo(Game &game, int x, int y) {
	int ok = 1;

	if (_visible != 1 || !_started)
		return false;

	Scene &place = game.scene();

	if (place._scrollableX)
		place._targetX = place._scrollX + x - 320;

	if (place._scrollableY)
		place._targetY = place._scrollY + y - 240;

	// auto-accepted crash guard: the size of a cell is not tested in the original
	if (place._gridSizeX <= 0 || place._gridSizeY <= 0)
		return false;

	int cx = (x - (place._leftTopGridX - place._scrollX)) / place._gridSizeX;
	int cy = (y - (place._leftTopGridY - place._scrollY)) / place._gridSizeY;

	if (cx >= place._gridColumns) {
		cx = place._gridColumns - 1;
		ok = 0;
	}

	if (cy >= place._gridRows) {
		cy = place._gridRows - 1;
		ok = 0;
	}

	if (cx < 0) {
		cx = 0;
		ok = 0;
	}

	if (cy < 0) {
		cy = 0;
		ok = 0;
	}

	if (_hasTarget && _targetX == cx && _targetY == cy)
		return true;

	if (cx != _x || cy != _y) {
		if (cx == _lastX && cy == _lastY && _walking)
			return ok != 0;

		const Common::Array<Cell> saved = place._grid;
		const int me = game.characterFind(_name);

		for (uint i = 0; i < game._characters.size(); i++) {
			const Character &other = game._characters[i];

			if (static_cast<int>(i) == me || other._hidden == 1 || other._visible != 1)
				continue;

			for (uint j = 0; j < other._gridToClose.size(); j++) {
				const int gx = other._gridToClose[j]._x + other._x;
				const int gy = other._gridToClose[j]._y + other._y;
				const int dir = other._gridToClose[j]._dir;

				// auto-accepted crash guard: the direction is not tested in the original
				if (gx <= place._gridColumns && gy <= place._gridRows && gx >= 0 && gy >= 0 && dir >= 0 && dir < 10 &&
						place.gridIndex(gx, gy) < static_cast<int>(place._grid.size()))
					place._grid[place.gridIndex(gx, gy)]._dir[dir] = 1;
			}
		}

		int startX = _x;
		int startY = _y;

		if (_pathPos <= _pathLen && _walking == 1) {
			switch (pathAt(_pathPos - 1)) {
			case 1:
				startX--;
				startY++;
				break;

			case 2:
				startY++;
				break;

			case 3:
				startX++;
				startY++;
				break;

			case 4:
				startX--;
				break;

			case 6:
				startX++;
				break;

			case 7:
				startX--;
				startY--;
				break;

			case 8:
				startY--;
				break;

			case 9:
				startX++;
				startY--;
				break;

			default:
				break;
			}
		}

		int steps[260] = {};
		const int count = findPath(place, _moveType, cx, cy, steps, startX, startY, ok);

		place._grid = saved;

		if (!count)
			return false;

		if (_walking == 1) {
			if (_pathPos > _pathLen) {
				for (int i = 0; i < count; i++)
					_path[i] = steps[i];

				_pathLen = count;
				_pathPos = 0;
				_chain = 1;

				return ok != 0;
			}

			if (_pathPos)
				_path[0] = pathAt(_pathPos - 1);

			for (int i = 1; i < count + 1; i++)
				_path[i] = steps[i - 1];

			_pathPos = 1;
			_pathLen = count + 1;
		} else {
			for (int i = 0; i < count; i++)
				_path[i] = steps[i];

			_pathLen = count;
			_pathPos = 0;

			for (int i = 0; i < _fonCount; i++) {
				_fonScripts[i]._timed = false;
				_fonScripts[i]._currentFrame = 0;
			}
		}

		_walking = 1;
		_lastX = cx;
		_lastY = cy;

		return ok != 0;
	}

	if (_walking) {
		if (_pathLen > _pathPos)
			_pathLen = _pathPos;

		endScript();
		game._clickWorldX = place._scrollX + game._cursorPos.x;
		game._clickWorldY = place._scrollY + game._cursorPos.y;
		game._clickPending = 1;

		return false;
	}

	if (game._activeItem && ok == 1) {
		playScript(game, itemScriptName(game), 0);
		_queuedAction = 1;

		return ok != 0;
	}

	_pathLen = 0;
	_pathPos = 0;

	return ok != 0;
}

} // End of namespace Newrobinson

} // End of namespace NGI
