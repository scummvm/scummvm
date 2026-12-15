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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

int heroYOffset = 80;

namespace {

// 4809E0: the offsets of the 8 directions N, E, S, W, NW, NE, SE, SW (written by the constructor)
const int kDirOffsets[8][2] = {
	{ 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 }, { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 }
};

// 480A24: the search table, one record of 20 bytes per cell
struct SearchCell {
	int _value; // +0: the cell
	byte _visited; // +4
	int _parentX; // +8
	int _parentY; // +12
	int _dir; // +16

	SearchCell() : _value(0), _visited(0), _parentX(0), _parentY(0), _dir(0) {}
};

Common::Array<SearchCell> &searchTable() {
	static Common::Array<SearchCell> table;

	return table;
}

// direction of the neighbour cell the hero is moved to from a blocked cell, -1 for none
int blockedCellDir(int dx, int dy, int marginX, int marginY) {
	if (dx >= 0 && marginX < marginY)
		return 3;

	if (dx <= 0 && marginX < marginY)
		return 1;

	if (dy >= 0) {
		if (marginY <= marginX)
			return 0;

		if (dy > 0)
			return -1;
	}

	if (marginY <= marginX)
		return 2;

	return -1;
}

// the statics id of the animation, 0 without one
int staticsIdOf(AniObject *ani) {
	const Statics *statics = ani->currStatics();

	return statics ? static_cast<uint16>(statics->_id) : 0;
}

} // End of anonymous namespace

// the position of the ani in the grid
Common::Point MctlGrid::aniPos(AniObject *ani) const {
	return Common::Point(ani->pivotX(), ani->pivotY());
}

// MctlGrid_ctor (449940)
MctlGrid::MctlGrid(int width, int height, int cellWidth, int cellHeight) : _cellWidth(0), _cellHeight(0), _cols(0), _rows(0) {
	setCellSize(cellWidth, cellHeight);
	setGridSize(width, height);
	clearCells();
}

// MctlGrid_dtor (449A70)
MctlGrid::~MctlGrid() {
}

// MctlGrid_getSizePx (449B00)
Common::Point MctlGrid::getSizePx() const {
	return Common::Point(_cols * _cellWidth, _rows * _cellHeight);
}

// MctlGrid_setGridSize (449B20)
void MctlGrid::setGridSize(int width, int height) {
	const int cols = (width - 1) / _cellWidth + 1;

	if (_cols == cols && _rows == (height - 1) / _cellHeight + 1) {
		shiftCells(heroYOffset / _cellHeight);
		return;
	}

	_cols = cols;
	_rows = (height - 1) / _cellHeight + 1;

	const uint count = _cols * _rows;
	const uint old = _cells.size();

	if (old >= count) {
		if (old > count)
			_cells.resize(count);

		return;
	}

	_cells.resize(count);

	for (uint i = old; i < count; i++)
		_cells[i] = 0;
}

// MctlGrid_attachObject (449CF0)
void MctlGrid::attachObject(AniObject *ani) {
	_aniHandler.detachAllObjects();
	_aniHandler.attachObject(ani);

	const int index = getObjIndex(static_cast<uint16>(ani->_id));

	if (index < 0)
		return;

	fillData(ani, _records[index]);
}

// MctlGrid_detachObject (449D50)
int MctlGrid::detachObject(AniObject *ani) {
	const int index = getObjIndex(static_cast<uint16>(ani->_id));

	if (index < 0)
		return 0;

	_records[index]._ani = nullptr;

	return 1;
}

// MctlGrid_detachAllObjects (449D90)
void MctlGrid::detachAllObjects() {
	for (uint i = 0; i < _records.size(); i++)
		_records[i]._ani = nullptr;
}

// MctlGrid_startMove (449DC0)
MessageQueue *MctlGrid::startMove(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	const int xpos = static_cast<int>(x);
	const int ypos = static_cast<int>(y);
	const Common::Point cell = pointToCell(xpos, ypos);

	if (getCell(cell.x, cell.y) != 0)
		return nullptr;

	if (!ani->isIdle())
		return nullptr;

	if (ani->_flags & 0x100)
		return nullptr;

	MessageQueue *mq = makeQueue(ani, x, y, fuzzyMatch, staticsId);

	if (!mq)
		return nullptr;

	Movement *movement = ani->currMovement();

	if (movement) {
		if (mq->getCount() > 1 && mq->getCommandByIndex(0)->_cmd == kCmdSetStatic) {
			ani->setCurMovement(nullptr);
		} else {
			const int movementId = static_cast<uint16>(movement->_id);
			const float movementX = movement->pivotX();
			const float movementY = movement->pivotY();

			ani->stopMovement();
			ani->show1(movementX, movementY, movementId, 0);

			MessageQueue *again = makeQueue(ani, x, y, fuzzyMatch, staticsId);

			if (again) {
				delete mq;
				mq = again;
			}
		}
	}

	if (runsQueues() && !mq->run(ani)) {
		delete mq;

		return nullptr;
	}

	return mq;
}

// MctlGrid_makeQueue (449F10)
MessageQueue *MctlGrid::makeQueue(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	const int targetX = static_cast<int>(x);
	const int targetY = static_cast<int>(y);
	const uint16 endStatics = staticsId;
	Common::Point cell = pointToCell(targetX, targetY);

	if (getCell(cell.x, cell.y) != 0)
		return nullptr;

	int posX = aniPos(ani).x;
	int posY = heroYOffset + aniPos(ani).y;
	const int gridHeight = _rows * _cellHeight;

	if (shiftsTargetToGrid() && posY > gridHeight) {
		posY = gridHeight;

		int movementX = ani->pivotX();

		if (ani->currMovement())
			movementX = ani->currMovement()->pivotX();

		ani->setPos(movementX, gridHeight - heroYOffset);
	}

	cell = pointToCell(posX, posY);

	if (cell.x == -1 && cell.y == -1)
		return nullptr;

	if (getCell(cell.x, cell.y) != 0) {
		// the hero stands on a blocked cell: the nearest free cell
		const Common::Point center = cellCenter(cell.x, cell.y);
		const int dx = center.x - posX;
		const int dy = center.y - posY;
		const int marginX = _cellWidth / 2 - ABS(dx);
		const int marginY = _cellHeight / 2 - ABS(dy);
		int foundX = -1;
		int foundY = -1;
		int dir = blockedCellDir(dx, dy, marginX, marginY);

		if (dir >= 0) {
			const int row = cell.y + kDirOffsets[dir][1];

			if (row != _rows && row >= 0) {
				const int col = cell.x + kDirOffsets[dir][0];

				if (col != _cols && col >= 0 && getCell(col, row) == 0) {
					const Common::Point found = cellCenter(col, row);

					foundX = found.x;
					foundY = found.y;
				}
			}
		}

		if (foundX == -1 && foundY == -1) {
			for (dir = 0; dir < 8; dir++) {
				const int testRow = cell.y + kDirOffsets[dir][1];

				if (testRow == _rows || testRow < 0)
					continue;

				const int testCol = cell.x + kDirOffsets[dir][0];

				if (testCol != _cols && testCol >= 0 && getCell(testCol, testRow) == 0)
					break;
			}

			if (dir == 8)
				return nullptr;

			const Common::Point found = cellCenter(cell.x + kDirOffsets[dir][0], cell.y + kDirOffsets[dir][1]);

			foundX = found.x;
			foundY = found.y;

			if (foundX == -1 && foundY == -1)
				return nullptr;
		}

		ani->setPos(-((_cellWidth / 2 - 1) * kDirOffsets[dir][0]) + foundX,
			foundY - (_cellHeight / 2 - 1) * kDirOffsets[dir][1] - heroYOffset);
	}

	const int objIndex = getObjIndex(static_cast<uint16>(ani->_id));

	if (objIndex < 0)
		return nullptr;

	PicAniInfo info;

	ani->getPicAniInfo(info);

	int dir;

	if (ani->currMovement())
		dir = getDirByMovement(objIndex, static_cast<uint16>(ani->currMovement()->_id));
	else
		dir = getDirByStatics(objIndex, staticsIdOf(ani));

	if (dir == -1) {
		dir = getNearestDirByAni(objIndex, ani);

		if (dir == -1)
			return nullptr;
	}

	const int startX = aniPos(ani).x;
	const int startY = heroYOffset + aniPos(ani).y;

	if (startX == targetX && startY == targetY) {
		// already there: the statics and the position
		MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
		Command *cmd;

		if (endStatics == 0 || staticsIdOf(ani) == endStatics)
			cmd = new Command(info.objectId, kCmdSetStatic, staticsIdOf(ani), 0, 0, 0, 1, 0, 0, 0);
		else
			cmd = new Command(info.objectId, kCmdSetStatic, endStatics, 0, 0, 0, 1, 0, 0, 0);

		cmd->_param = info.copyId;
		cmd->_excFlags |= 3;
		mq->addCommandToEnd(cmd);

		cmd = new Command(info.objectId, kCmdShow, -1, aniPos(ani).x, aniPos(ani).y, 0, 1, 0, 0, 0);
		cmd->_z = -1;
		cmd->_param = info.copyId;
		cmd->_excFlags |= 3;
		mq->addCommandToEnd(cmd);

		ani->setPicAniInfo(info);

		return mq;
	}

	buildSearchTable();

	Common::Array<GridPathPoint> points;
	const int result = findPath(startX, startY, targetX, targetY, fuzzyMatch, points);

	if (result != 0) {
		if (result == 2)
			ani->setPos(aniPos(ani).x, aniPos(ani).y);

		return nullptr;
	}

	GridPathInfo info2;

	info2._objIndex = objIndex;
	info2._startX = startX;
	info2._startY = startY - heroYOffset;
	info2._targetX = targetX;
	info2._targetY = targetY;
	info2._dir = dir;
	info2._targetDir = 0;
	info2._flag = 0;

	if (endStatics != 0)
		info2._targetDir = getDirByStatics(objIndex, endStatics);

	info2._flag = fuzzyMatch != 0;

	setPathPoints(info2, points);

	if (endStatics != 0) {
		const int endDir = getDirByStatics(objIndex, endStatics);

		if (!info2._points.empty())
			info2._points.back()._dir = endDir;
	}

	MessageQueue *mq = makePathQueue(info2);

	ani->setPicAniInfo(info);

	return mq;
}

// MctlGrid_makePathQueue (44A6B0)
MessageQueue *MctlGrid::makePathQueue(const GridPathInfo &info) {
	int fromX = info._startX;
	int fromY = info._startY;
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	const int count = info._points.size();

	if (count <= 1)
		return mq;

	for (int i = 1; i < count; i++) {
		const GridPathPoint &prev = info._points[i - 1];
		const GridPathPoint &point = info._points[i];

		if (prev._dir == point._dir && i != count - 1)
			continue;

		MessageQueue *segment = makeSegmentQueue(info._objIndex, fromX, fromY, point._x, point._y, prev._dir, point._dir, &info, 0, 0);

		if (!segment) {
			delete mq;

			return nullptr;
		}

		mq->mergeQueue(segment);
		delete segment;

		fromX = point._x;
		fromY = point._y;
	}

	return mq;
}

// MctlGrid_makeSegmentQueue (44A800)
MessageQueue *MctlGrid::makeSegmentQueue(int objIndex, int fromX, int fromY, int toX, int toY, int dir, int endDir, const GridPathInfo *info, int prevIndex, int index) {
	AniRecord &record = _records[objIndex];
	Movement *movement = record._dirs[dir]._movement;
	const int dx = toX - fromX;
	const int dy = toY - fromY;
	int cycles;
	int length;

	Common::Point step = _aniHandler.getNumCycles(movement, dx, dy, &cycles, &length, 1);

	if (step.y == 0)
		length++;

	Common::Point rest(dx - step.x, dy - step.y);
	Common::Point zero(0, 0);

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	const int copyId = record._ani->_copyId;

	Command *cmd = new Command(static_cast<uint16>(record._objectId), kCmdShow, record._dirs[dir]._movementId, fromX, fromY, 0, 1, 0, 0, 0);

	cmd->_z = -1;
	cmd->_param = copyId;
	cmd->_wait = 1;
	cmd->_excFlags |= 2;
	mq->addCommandToEnd(cmd);

	for (int i = 0; i < cycles; i++) {
		cmd = _aniHandler.createCommand(movement, static_cast<uint16>(record._objectId), 0, 0, zero, rest, i == cycles - 1 ? length : -1);
		cmd->_parId = mq->_listId;
		cmd->_param = copyId;
		mq->addCommandToEnd(cmd);
	}

	cmd = new Command(static_cast<uint16>(record._objectId), kCmdSetStatic, record._dirs[endDir]._staticsB, 0, 0, 0, 1, 0, 0, 0);
	cmd->_param = copyId;
	cmd->_excFlags |= 3;
	cmd->_wait = 1;
	mq->addCommandToEnd(cmd);

	cmd = new Command(static_cast<uint16>(record._objectId), kCmdShow, -1, toX, toY, 0, 1, 0, 0, 0);
	cmd->_param = copyId;
	cmd->_wait = 0;
	cmd->_excFlags |= 2;
	cmd->_z = -1;
	mq->addCommandToEnd(cmd);

	return mq;
}

// MctlGrid_getObjIndex (44AB10)
int MctlGrid::getObjIndex(int objectId) const {
	for (uint i = 0; i < _records.size(); i++) {
		if (_records[i]._objectId == objectId)
			return i;
	}

	return -1;
}

// MctlGrid_fillData (44AB40)
int MctlGrid::fillData(AniObject *ani, AniRecord &record) {
	record._ani = ani;

	for (int i = 0; i < 8; i++) {
		Direction &dir = record._dirs[i];

		dir._movement = ani->getMovement(static_cast<int16>(dir._movementId));

		if (!dir._movement)
			continue;

		const Common::Point size = dir._movement->getMovementSize(0, -1);

		dir._stepX = size.x;
		dir._stepY = size.y;

		// guard: the movement has its first statics
		if (dir._movement->_prevStatic)
			dir._staticsA = static_cast<uint16>(dir._movement->_prevStatic->_id);
	}

	return 1;
}

// MctlGrid_clearCells (44ABB0)
void MctlGrid::clearCells() {
	_cells.clear();
	_cells.resize(_rows * _cols);

	for (uint i = 0; i < _cells.size(); i++)
		_cells[i] = 0;
}

// MctlGrid_setCellSize (44AD10)
void MctlGrid::setCellSize(int width, int height) {
	_cellWidth = CLIP(width, 1, 100);
	_cellHeight = CLIP(height, 1, 100);
}

// MctlGrid_setCell (44AD50)
int MctlGrid::setCell(int x, int y, int value) {
	// guard: the original tests the upper bounds only
	if (x >= _cols || y >= _rows || x < 0 || y < 0)
		return 0;

	_cells[x + y * _cols] = value;

	return 1;
}

// MctlGrid_fillCells (44AD90)
int MctlGrid::fillCells(int x0, int y0, int x1, int y1, int value) {
	if (x0 >= _cols || y0 >= _rows || x1 >= _cols || y1 >= _rows || x0 < 0 || y0 < 0 || x1 < 0 || y1 < 0)
		return 0;

	const int width = ABS(x1 - x0);
	const int height = ABS(y1 - y0);

	for (int row = 0; row <= height; row++) {
		for (int col = 0; col <= width; col++) {
			const uint index = x0 + col + _cols * (y0 + row);

			// guard: a reversed rectangle runs past the grid
			if (index < _cells.size())
				_cells[index] = value;
		}
	}

	return 1;
}

// MctlGrid_getCell (44AE50)
int MctlGrid::getCell(int x, int y) const {
	if (x >= _cols || y >= _rows || x < 0 || y < 0)
		return -1;

	return _cells[x + y * _cols];
}

// MctlGrid_findPath (44AE90)
int MctlGrid::findPath(int startX, int startY, int targetX, int targetY, int flag, Common::Array<GridPathPoint> &points) {
	const Common::Point startCell = pointToCell(startX, startY);
	const Common::Point targetCell = pointToCell(targetX, targetY);

	if (startCell.x == -1 || startCell.y == -1 || targetCell.x == -1 || targetCell.y == -1)
		return 0;

	points.clear();

	SearchCell &first = searchTable()[startCell.y * _cols + startCell.x];

	first._visited = 1;

	if (_cells[startCell.x + startCell.y * _cols] != 0 || _cells[targetCell.x + targetCell.y * _cols] != 0)
		return 2;

	// the queue of cells to visit (list of 20 byte nodes in the original)
	struct Node {
		int _x;
		int _y;
		int _dir;
	};

	Common::Array<Node> queue;
	uint head = 0;
	Node node;

	node._x = startCell.x;
	node._y = startCell.y;
	node._dir = 0;
	queue.push_back(node);

	if (isSameOrNeighbourCell(startX, startY, targetX, targetY)) {
		const Common::Point corner = lineStepCell(startX, startY, targetX, targetY);
		int cornerX = corner.x;
		int cornerY = corner.y;
		int pointX = targetX;
		int pointY = targetY;
		int firstDir = 0;
		bool direct = false;
		bool snap = false;

		if ((cornerX == targetX && cornerY == targetY) || (cornerX == startX && cornerY == startY)) {
			snap = flag == 0;
		} else if (flag != 0) {
			firstDir = getDirection(startX, startY, cornerX, cornerY);
			direct = true;
		} else {
			snap = true;
		}

		if (snap) {
			const Common::Point cell = pointToCell(targetX, targetY);
			const Common::Point snapped = snapToCell(startX, startY, cell.x, cell.y);

			cornerX = snapped.x;
			pointX = snapped.x;
			cornerY = snapped.y;
			pointY = snapped.y;
		}

		if (!direct) {
			if (pointX == startX && pointY == startY)
				return 2;

			firstDir = getDirection(startX, startY, pointX, pointY);
		}

		GridPathPoint point;

		point._x = startX;
		point._y = startY;
		point._dir = firstDir;
		points.push_back(point);

		int lastDir;

		if ((cornerX == pointX && cornerY == pointY) || (cornerX == startX && cornerY == startY)) {
			lastDir = getDirection(startX, startY, pointX, pointY);
		} else {
			lastDir = getDirection(cornerX, cornerY, pointX, pointY);
			point._x = cornerX;
			point._y = cornerY;
			point._dir = lastDir;
			points.push_back(point);
		}

		point._x = pointX;
		point._y = pointY;
		point._dir = lastDir;
		points.push_back(point);

		for (uint i = 0; i < points.size(); i++)
			points[i]._y -= heroYOffset;

		return 0;
	}

	while (head < queue.size()) {
		const Node current = queue[head++];

		if (current._x == targetCell.x && current._y == targetCell.y) {
			// the cells from the target back to the start
			Common::Array<GridPathPoint> cellPath;
			GridPathPoint item;

			item._x = current._x;
			item._y = current._y;
			item._dir = current._dir;
			cellPath.push_back(item);

			int cellX = current._x;
			int cellY = current._y;

			while (cellX != startCell.x || cellY != startCell.y) {
				const SearchCell &record = searchTable()[cellY * _cols + cellX];

				item._x = record._parentX;
				item._y = record._parentY;
				item._dir = record._dir;
				cellPath.push_back(item);

				cellX = item._x;
				cellY = item._y;
			}

			buildPathPoints(startX, startY, targetX, targetY, flag, points, cellPath);

			return 0;
		}

		for (int dir = 0; dir < 8; dir++) {
			int rowStep = kDirOffsets[dir][1];
			int colStep = kDirOffsets[dir][0];

			if (rowStep + current._y == _rows || rowStep + current._y < 0)
				rowStep = 0;

			if (colStep + current._x == _cols || colStep + current._x < 0)
				colStep = 0;

			const int newY = rowStep + current._y;
			const int newX = colStep + current._x;
			SearchCell &record = searchTable()[newX + newY * _cols];

			if (record._visited == 0 && record._value == 0) {
				record._parentY = current._y;
				record._dir = dir;
				record._visited = 1;
				record._parentX = current._x;

				node._x = newX;
				node._y = newY;
				node._dir = dir;
				queue.push_back(node);
			}
		}
	}

	return 1;
}

// MctlGrid_lineStepCell (44B820)
Common::Point MctlGrid::lineStepCell(int x1, int y1, int x2, int y2) const {
	int x = x1;
	int y = y1;
	const int dir = getDirection(x1, y1, x2, y2);

	if (dir != 0 && dir != 2 && dir != 3 && dir != 1) {
		int stepX;
		int stepY;

		if (ABS(x1 - x2) <= ABS(y1 - y2)) {
			stepX = 0;
			stepY = y1 <= y2 ? 1 : -1;
		} else {
			stepY = 0;
			stepX = x1 <= x2 ? 1 : -1;
		}

		if (x1 != x2) {
			do {
				if (y == y2)
					break;

				x += stepX;
				y += stepY;
			} while (x != x2);
		}
	}

	return Common::Point(x, y);
}

// MctlGrid_buildSearchTable (44B8C0)
void MctlGrid::buildSearchTable() {
	searchTable().clear();
	searchTable().resize(_cells.size());

	for (uint i = 0; i < _cells.size(); i++) {
		SearchCell &record = searchTable()[i];

		record._value = _cells[i];
		record._visited = 0;
		record._parentX = i % _cols;
		record._parentY = i / _cols;
		record._dir = 0;
	}
}

// MctlGrid_pointToCell (44BB10)
Common::Point MctlGrid::pointToCell(int x, int y) const {
	const int total = _cols * _rows;
	int col = 0;
	int row = 0;

	for (int i = 0; i < total; i++) {
		if (_cols == col) {
			col = 0;
			row++;
		}

		const bool inColumn = (col + 1) * _cellWidth >= x && col * _cellWidth < x;
		const bool inRow = _cellHeight * (row + 1) >= y && row * _cellHeight < y;

		if (inColumn) {
			if (inRow || y == 0)
				return Common::Point(col, row);
		} else if (x == 0 && inRow) {
			return Common::Point(col, row);
		}

		col++;
	}

	return Common::Point(-1, -1);
}

// MctlGrid_getDirByStatics (44BC00)
int MctlGrid::getDirByStatics(int index, int staticsId) const {
	for (int i = 0; i < 8; i++) {
		const Direction &dir = _records[index]._dirs[i];

		if (dir._staticsB == staticsId || dir._staticsA == staticsId)
			return i;
	}

	return -1;
}

// MctlGrid_getDirByMovement (44BC30)
int MctlGrid::getDirByMovement(int index, int movementId) const {
	for (int i = 0; i < 8; i++) {
		if (_records[index]._dirs[i]._movementId == movementId)
			return i;
	}

	return -1;
}

// MctlGrid_getNearestDirByAni (44BC60)
int MctlGrid::getNearestDirByAni(int index, AniObject *ani) {
	int best = -1;
	int bestCount = 0;

	for (int i = 0; i < 8; i++) {
		const int count = _aniHandler.getNumMovements(static_cast<uint16>(ani->_id), staticsIdOf(ani),
			static_cast<uint16>(_records[index]._dirs[i]._staticsB));

		if (count >= 0 && (best == -1 || count < bestCount)) {
			best = i;
			bestCount = count;
		}
	}

	return best;
}

// MctlGrid_setPathPoints (44BCE0)
void MctlGrid::setPathPoints(GridPathInfo &info, const Common::Array<GridPathPoint> &points) {
	info._points = points;
}

// MctlGrid_cellCenter (44BDF0)
Common::Point MctlGrid::cellCenter(int col, int row) const {
	return Common::Point(_cellWidth / 2 + col * _cellWidth, _cellHeight / 2 + row * _cellHeight);
}

// MctlGrid_getDirection (44BE20)
int MctlGrid::getDirection(int x1, int y1, int x2, int y2) {
	int result;

	if (y1 > y2 && x1 == x2)
		result = 0;
	else
		result = y1;

	if (x1 < x2 && y1 == y2)
		result = 1;

	if (y1 < y2 && x1 == x2)
		result = 2;

	if (x1 > x2 && y1 == y2)
		result = 3;

	if (y1 > y2) {
		if (x1 < x2)
			result = 5;

		if (x1 > x2)
			result = 4;
	}

	if (y1 < y2) {
		if (x1 < x2)
			result = 6;

		if (x1 > x2)
			return 7;
	}

	return result;
}

// MctlGrid_isSameOrNeighbourCell (44BEA0)
int MctlGrid::isSameOrNeighbourCell(int x1, int y1, int x2, int y2) const {
	const Common::Point cell1 = pointToCell(x1, y1);
	const Common::Point cell2 = pointToCell(x2, y2);

	if (cell1 == cell2)
		return 1;

	for (int i = 0; i < 8; i++) {
		if (cell1.x + kDirOffsets[i][0] == cell2.x && cell1.y + kDirOffsets[i][1] == cell2.y)
			return 1;
	}

	return 0;
}

// MctlGrid_buildPathPoints (44BF20)
void MctlGrid::buildPathPoints(int startX, int startY, int targetX, int targetY, int flag, Common::Array<GridPathPoint> &points,
		const Common::Array<GridPathPoint> &cellPath) {
	const int count = cellPath.size();
	GridPathPoint point;

	// the offset of the start inside its cell
	Common::Point cell = pointToCell(startX, startY);
	Common::Point center = cellCenter(cell.x, cell.y);
	const int startOffsetX = startX - (_cellWidth / -2 + center.x);
	const int startOffsetY = startY - (_cellHeight / -2 + center.y);
	int targetOffsetX = 0;
	int targetOffsetY = 0;

	if (flag != 0) {
		cell = pointToCell(targetX, targetY);
		center = cellCenter(cell.x, cell.y);
		targetOffsetX = targetX - (_cellWidth / -2 + center.x);
		targetOffsetY = targetY - (_cellHeight / -2 + center.y);

		const int dy = targetOffsetY - startOffsetY;
		const int dx = targetOffsetX - startOffsetX;

		if (dy > 0) {
			point._x = startX;
			point._y = startY;
			point._dir = 2;
			points.push_back(point);
		} else if (dy < 0) {
			point._x = startX;
			point._y = startY;
			point._dir = 0;
			points.push_back(point);
		}

		const int midY = startY + dy;

		if (dx > 0) {
			point._x = startX;
			point._y = midY;
			point._dir = 1;
			points.push_back(point);
		} else if (dx < 0) {
			point._x = startX;
			point._y = midY;
			point._dir = 3;
			points.push_back(point);
		}

		point._x = dx + startX;
		point._y = midY;
		point._dir = cellPath[count - 1]._dir;
		points.push_back(point);
	} else {
		point._x = startX;
		point._y = startY;
		point._dir = cellPath[count - 1]._dir;
		points.push_back(point);
	}

	for (int i = count - 2; i >= 0; i--) {
		const Common::Point stepCenter = cellCenter(cellPath[i]._x, cellPath[i]._y);

		if (flag != 0) {
			point._x = targetOffsetX - _cellWidth / 2 + stepCenter.x;
			point._y = targetOffsetY - _cellHeight / 2 + stepCenter.y;
		} else {
			point._x = startOffsetX - _cellWidth / 2 + stepCenter.x;
			point._y = startOffsetY - _cellHeight / 2 + stepCenter.y;
		}

		point._dir = cellPath[i]._dir;
		points.push_back(point);
	}

	for (uint i = 0; i < points.size(); i++)
		points[i]._y -= heroYOffset;
}

// MctlGrid_snapToCell (44C2B0)
Common::Point MctlGrid::snapToCell(int x, int y, int col, int row) const {
	const Common::Point own = pointToCell(x, y);
	const Common::Point ownCenter = cellCenter(own.x, own.y);
	const int offsetX = x - (_cellWidth / -2 + ownCenter.x);
	const int offsetY = y - (_cellHeight / -2 + ownCenter.y);
	const Common::Point center = cellCenter(col, row);

	return Common::Point(offsetX + _cellWidth / -2 + center.x, offsetY + _cellHeight / -2 + center.y);
}

// MctlGrid_shiftCells (44C670)
void MctlGrid::shiftCells(int rows) {
	const Common::Array<int> copy = _cells;
	const int shift = _cols * rows;

	for (int i = 0; i < static_cast<int>(_cells.size()) - shift; i++)
		_cells[i + shift] = copy[i];
}

// MctlGrid_loadXml (44C750)
int MctlGrid::loadXml(GameVar *var) {
	setCellSize(var->getAttrAsInt("cellX"), var->getAttrAsInt("cellY"));
	setGridSize(var->getAttrAsInt("gridX"), var->getAttrAsInt("gridY"));
	clearCells();

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), "CELLS")) {
			const int from = child->getAttrAsInt("iFrom");
			const int number = child->getAttrAsInt("iNumber");
			const int value = child->getAttrAsInt("iValue");

			for (int i = from; i < number + from; i++) {
				// guard: the original does not test the range
				if (i >= 0 && i < static_cast<int>(_cells.size()))
					_cells[i] = value;
			}
		}

		if (!scumm_stricmp(child->_varName.c_str(), "ANIDESC"))
			loadAniDesc(child);
	}

	return 1;
}

// MctlGrid_loadAniDesc (44C850)
int MctlGrid::loadAniDesc(GameVar *var) {
	static const char *const names[8] = { "N", "E", "S", "W", "NW", "NE", "SE", "SW" };
	AniRecord record;

	record._objectId = var->getAttrAsInt("nIdObject");

	for (int i = 0; i < 8; i++) {
		// the node name is not tested by the original
		GameVar *dir = var->getChildByAttrString("dir", names[i]);

		if (!dir)
			return 0;

		record._dirs[i]._movementId = dir->getAttrAsInt("nIdMovement");
		record._dirs[i]._staticsB = dir->getAttrAsInt("nIdStatics");
	}

	_records.push_back(record);

	return 1;
}

} // End of namespace Popovich

} // End of namespace NGI
