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
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

// the rounding that the perspective code repeats (half away from zero)
int roundPixel(float value) {
	int result = static_cast<int>(static_cast<int64>(value));

	if (fabs(value - static_cast<double>(result)) > 0.5) {
		if (value <= 0.0)
			result--;
		else
			result++;
	}

	return result;
}

int roundPixel(double value) {
	int result = static_cast<int>(static_cast<int64>(value));

	if (fabs(value - static_cast<double>(result)) > 0.5) {
		if (value <= 0.0)
			result--;
		else
			result++;
	}

	return result;
}

// the step of a cycle and the number of phases to slide extra pixels over (454920)
void splitStep(double value, int *step, int *slide) {
	const float rounded = value;
	const double tenths = value * 10.0;
	int tenth = static_cast<int>(static_cast<int64>(tenths));

	if (fabs(tenths - static_cast<double>(tenth)) > 0.5) {
		if (tenths <= 0.0)
			tenth--;
		else
			tenth++;
	}

	int result = static_cast<int>(static_cast<int64>(rounded));
	const int fraction = ABS(static_cast<int>(static_cast<int64>((static_cast<double>(tenth) * 0.1 - static_cast<double>(result)) * 10.0)));

	if (fraction) {
		if (fraction >= 6) {
			if (fraction == 6) {
				*slide = 2;
			} else {
				*slide = 0;

				if (static_cast<double>(static_cast<int>(static_cast<int64>(rounded))) != rounded) {
					if (rounded <= 0.0)
						result--;
					else
						result++;
				}
			}
		} else {
			*slide = 10 / fraction;
		}
	} else {
		*slide = 0;
	}

	*step = result;
}

} // End of anonymous namespace

// MctlPerspectiveGrid_ctor (4529A0)
MctlPerspectiveGrid::MctlPerspectiveGrid(int width, int height) : MctlGrid(width, height) {
	_inverseStartScale = 1.0f;
	_inverseEndScale = 1.0f;
	_startRowY = _cellHeight * _rows;
	_bottomY = _startRowY;
	_depth = 0.0f;
	_i140 = 0;
	_i136 = 0;
	_i132 = 0;
	_endRowY = 0;
	_f100 = 0.0f;
	_f104 = 0.0f;
	_mainOffsetY = 0;
	_i128 = 0;
	_i124 = 0;

	rebuildTable();
}

// MctlPerspectiveGrid_setRows (452A90)
int MctlPerspectiveGrid::setRows(int startRow, int endRow) {
	if (startRow >= 0 && startRow <= _rows && startRow > endRow) {
		_startRowY = _mainOffsetY + startRow * _cellHeight;

		if (endRow < 0 || endRow > _rows)
			return 0;

		_endRowY = _mainOffsetY + endRow * _cellHeight;

		return rebuildTable();
	}

	return 0;
}

// MctlPerspectiveGrid_setDepth (452AF0)
int MctlPerspectiveGrid::setDepth(float startScale, float endScale) {
	if (startScale <= 0.0 || endScale <= 0.0)
		return 0;

	_depth = (static_cast<double>(_startRowY) - static_cast<double>(_endRowY)) * endScale / (startScale - endScale);

	return rebuildTable();
}

// MctlPerspectiveGrid_setOffsets (452B40)
int MctlPerspectiveGrid::setOffsets(int offsetX, int offsetY) {
	if (offsetX < 0 || offsetY < 0)
		return 0;

	const Common::Point top = getTopPixel();
	const int shiftY = offsetY - top.y;

	_i140 += top.x - offsetX;
	_i124 += shiftY;

	float result[2];

	project(result, _table[3 * _rows + 2], _table[3 * _rows + 1], 0);
	_i132 = roundPixel(result[1]);

	project(result, _table[2], _table[1], 0);
	_i136 = roundPixel(result[1]);

	const int row = (_endRowY - _mainOffsetY) / _cellHeight;

	project(result, _table[3 * row + 2], _table[3 * row + 1], 0);
	_i128 = roundPixel(result[1]);

	return 1;
}

// MctlPerspectiveGrid_setParams (452D30)
int MctlPerspectiveGrid::setParams(const PerspectiveParams &params) {
	_mainOffsetY = params._mainOffsetY;

	int result = setRows(params._startRow, params._endRow);

	if (result) {
		result = setDepth(params._startScale, params._endScale);

		if (result)
			return setOffsets(params._offsetX, params._offsetY);
	}

	return result;
}

// MctlPerspectiveGrid_getBottomRightPixel (452D80)
Common::Point MctlPerspectiveGrid::getBottomRightPixel() const {
	const int width = _cellWidth * _cols;
	float x = static_cast<double>(width) * _inverseStartScale * 0.5 + _f100;
	float y = static_cast<float>(_bottomY);
	float result[2];

	project(result, x, y, 0);

	return Common::Point(roundPixel(result[0]), roundPixel(result[1]));
}

// MctlPerspectiveGrid_getTopPixel (452E70)
Common::Point MctlPerspectiveGrid::getTopPixel() const {
	float result[2];

	project(result, _table[2], _table[1], 0);

	return Common::Point(roundPixel(result[0]), roundPixel(result[1]));
}

// MctlPerspectiveGrid_getScales (452F40)
int MctlPerspectiveGrid::getScales(float *startScale, float *endScale) const {
	if (startScale && endScale) {
		*startScale = 1.0 / _inverseStartScale;
		*endScale = 1.0 / _inverseEndScale;

		return 1;
	}

	return 0;
}

// MctlPerspectiveGrid_getRows (452F80)
int MctlPerspectiveGrid::getRows(int *startRow, int *endRow) const {
	if (startRow && endRow) {
		*startRow = (_startRowY - _mainOffsetY) / _cellHeight;
		*endRow = (_endRowY - _mainOffsetY) / _cellHeight;

		return 1;
	}

	return 0;
}

// MctlPerspectiveGrid_getParams (452FC0)
int MctlPerspectiveGrid::getParams(PerspectiveParams *params) const {
	if (!params)
		return 0;

	params->_mainOffsetY = _mainOffsetY;
	getScales(&params->_startScale, &params->_endScale);

	const int result = getRows(&params->_startRow, &params->_endRow);
	const Common::Point top = getTopPixel();

	params->_offsetX = top.x;
	params->_offsetY = top.y;

	return result;
}

// MctlPerspectiveGrid_getScaleAt (4532B0)
double MctlPerspectiveGrid::getScaleAt(int x, int y) const {
	if (y <= _endRowY)
		return 1.0 / _inverseEndScale;

	if (y < _startRowY) {
		float result[2];
		float x1 = static_cast<float>(x);
		float y1 = static_cast<float>(y);
		float x2 = static_cast<float>(x + 50);

		project(result, x1, y1, 0);

		const float first = result[0];

		project(result, x2, y1, 0);

		return (static_cast<double>(result[0]) - first) * 0.02;
	}

	return 1.0 / _inverseStartScale;
}

// MctlPerspectiveGrid_unprojectToInt (453390)
Common::Point MctlPerspectiveGrid::unprojectToInt(int x, int y, int flag) const {
	float result[2];

	project(result, static_cast<float>(x), static_cast<float>(y), flag);

	return Common::Point(roundPixel(result[0]), roundPixel(result[1]));
}

// MctlPerspectiveGrid_getCellOfPoint (453460)
Common::Point MctlPerspectiveGrid::pointToCell(int x, int y) const {
	int cell[2];

	if (const_cast<MctlPerspectiveGrid *>(this)->pointToCellFraction(x, y, cell, nullptr))
		return Common::Point(cell[0], cell[1]);

	return Common::Point(-1, -1);
}

// MctlPerspectiveGrid_setCellSize (4534B0)
void MctlPerspectiveGrid::setCellSize(int width, int height) {
	int startRow;
	int endRow;

	if (getRows(&startRow, &endRow)) {
		MctlGrid::setCellSize(width, height);

		if (setRows(startRow, endRow))
			rebuildTable();
	}
}

// MctlPerspectiveGrid_setGridSize (453510)
void MctlPerspectiveGrid::setGridSize(int width, int height) {
	int startRow;
	int endRow;

	getRows(&startRow, &endRow);
	MctlGrid::setGridSize(width, height);
	setRows(startRow, endRow);
	rebuildTable();
}

// MctlPerspectiveGrid_loadXml (453610)
int MctlPerspectiveGrid::loadXml(GameVar *var) {
	int result = MctlGrid::loadXml(var);

	if (result) {
		PerspectiveParams params;

		params._startScale = var->getAttrAsFloat("fStartScale");
		params._endScale = var->getAttrAsFloat("fEndScale");
		params._startRow = var->getAttrAsInt("nStartRow");
		params._endRow = var->getAttrAsInt("nEndRow");
		params._offsetX = var->getAttrAsInt("nOffsetX");
		params._offsetY = var->getAttrAsInt("nOffsetY");
		params._mainOffsetY = var->getAttrAsInt("nMainOffsetY");

		return setParams(params);
	}

	return result;
}

// MctlPerspectiveGrid_attachObject (4536B0)
void MctlPerspectiveGrid::attachObject(AniObject *ani) {
	MctlGrid::attachObject(ani);

	// guard: the original does not test the index
	const int index = getObjIndex(static_cast<uint16>(ani->_id));

	if (index < 0)
		return;

	for (int dir = 0; dir < 8; dir++) {
		Movement *movement = _records[index]._dirs[dir]._movement;

		if (!movement)
			continue;

		const int count = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

		for (int i = 0; i < count; i++) {
			Phase *phase = movement->getPhase(i);

			phase->_flags = phase->getDynFlags() | 3;
		}
	}
}

// MctlPerspectiveGrid_getCellQuad (453B90)
int MctlPerspectiveGrid::getCellQuad(float *quad, int col, int row) const {
	if (col >= _cols || row >= _rows)
		return 0;

	const float *line = &_table[3 * row];
	const float *next = &_table[3 * (row + 1)];
	const double column = col;

	quad[0] = line[1];
	quad[1] = next[1];

	const double left = static_cast<double>(_cellWidth) * column * line[0] + line[2];

	quad[2] = left;
	quad[3] = static_cast<double>(_cellWidth) * line[0] + left;

	const double bottomLeft = column * (static_cast<double>(_cellWidth) * next[0]) + next[2];

	quad[4] = bottomLeft;
	quad[5] = static_cast<double>(_cellWidth) * next[0] + bottomLeft;

	return 1;
}

// MctlPerspectiveGrid_findRowByY (453C40)
int MctlPerspectiveGrid::findRowByY(int y) const {
	if (y < _mainOffsetY)
		return -1;

	if (y > _bottomY)
		return -1;

	int row = 1;

	if (_rows < 1)
		return -1;

	const float limit = static_cast<float>(y);

	while (_table[3 * row + 1] < static_cast<double>(limit)) {
		row++;

		if (row > _rows)
			return -1;
	}

	return row;
}

// MctlPerspectiveGrid_findColByPoint (453CA0)
int MctlPerspectiveGrid::findColByPoint(int row, int x, int y) const {
	if (row > _rows)
		return -1;

	if (row < 0)
		return -1;

	const float px = static_cast<float>(x);
	const float *line = &_table[3 * (row - 1)];

	if (px <= line[2])
		return -1;

	if (static_cast<double>(_cellWidth) * line[0] * static_cast<double>(_cols) + line[2] <= px)
		return -1;

	if (_cols <= 0)
		return -1;

	for (int col = 0; col < _cols; col++) {
		float quad[6];

		getCellQuad(quad, col, row - 1);

		if ((quad[3] > static_cast<double>(px) || quad[5] > static_cast<double>(px)) && isPointInQuad(quad, x, y))
			return col;
	}

	return -1;
}

// MctlPerspectiveGrid_isPointInQuad (453D90)
bool MctlPerspectiveGrid::isPointInQuad(const float *quad, int x, int y) {
	typedef double D;
	const float px = x;

	if (px == quad[4])
		return true;

	const D dy = y;
	const float py = dy;

	if (dy == quad[1])
		return true;

	const float v16 = D(px) - quad[4];
	const float v15 = D(quad[5]) - quad[4];
	const float v21 = D(quad[4]) - quad[5];
	const D edge = sqrt(D(quad[1] - quad[1]) * (quad[1] - quad[1]) + D(v21) * v21);
	const float scale = edge + edge;
	const float v9 = D(quad[4]) - quad[2];
	const float v13 = D(quad[4]) - px;
	const float v11 = D(quad[1]) - py;
	const D v6 = D(quad[1]) - quad[0];

	if ((D(v15) * v16 + 0.0) / (sqrt(D(v11) * v11 + D(v13) * v13) * scale) <
			(D(v15) * (D(quad[2]) - quad[4]) + 0.0) / (sqrt(v6 * v6 + D(v9) * v9) * scale))
		return false;

	const float v20 = D(quad[5]) - quad[3];
	const float v12 = D(quad[5]) - px;
	const float v14 = D(quad[1]) - py;
	const float v17 = D(quad[3]) - quad[5];
	const float v18 = D(px) - quad[5];

	return (D(v15) * v18 + 0.0) / (sqrt(D(v14) * v14 + D(v12) * v12) * scale) <=
		(D(v15) * v17 + 0.0) / (sqrt((D(quad[1]) - quad[0]) * (D(quad[1]) - quad[0]) + D(v20) * v20) * scale);
}

// MctlPerspectiveGrid_getCellFraction (453FC0)
void MctlPerspectiveGrid::getCellFraction(float *result, int col, int row, int x, int y) const {
	typedef double D;
	float fx = -1.0f;
	float fy = -1.0f;
	float quad[6];

	if (getCellQuad(quad, col, row)) {
		int cy = y;

		if (D(cy) > quad[1])
			cy = static_cast<int>(static_cast<int64>(quad[1]));

		if (D(cy) < quad[0])
			cy = static_cast<int>(static_cast<int64>(quad[0]));

		const float dx = D(quad[4]) - quad[2];

		if (0.0 == dx) {
			fx = (D(x) - quad[2]) / (D(quad[3]) - quad[2]);
			fy = (D(cy) - quad[0]) / (D(quad[1]) - quad[0]);
		} else {
			const D slope = (D(quad[0]) - quad[1]) / dx;
			const D negY = D(-cy);
			const D negTop = -quad[0];
			const float dyTop = D(cy) - quad[0];
			const float height = D(quad[1]) - quad[0];
			const D along = (negY - (negTop - slope * quad[2])) / slope - quad[2];

			fy = sqrt(along * along + D(dyTop) * dyTop) / sqrt(D(dx) * dx + D(height) * height);

			const float zero = 0.0f;
			const float width = D(quad[3]) - quad[2];
			const D across = (negTop - (negY - D(x) * slope)) / slope - quad[2];

			fx = sqrt(across * across + zero) / sqrt(D(width) * width + zero);
		}
	}

	result[0] = fx;
	result[1] = fy;
}

// MctlPerspectiveGrid_snapToCell (453020)
int MctlPerspectiveGrid::pointToCellFraction(int x, int y, int *cell, float *fraction) {
	const int row = findRowByY(y);

	if (row == -1)
		return 0;

	const int col = findColByPoint(row, x, y);

	if (col == -1)
		return 0;

	if (cell) {
		cell[0] = col;
		cell[1] = row - 1;
	}

	if (!fraction)
		return 1;

	float result[2];

	getCellFraction(result, col, row - 1, x, y);
	fraction[0] = result[0];
	fraction[1] = result[1];

	return -1.0 != result[0] && -1.0 != result[1];
}

// MctlPerspectiveGrid_cellFractionToPoint (453110)
int MctlPerspectiveGrid::cellFractionToPoint(int *point, int col, int row, float fractionX, float fractionY) {
	typedef double D;
	float quad[6];

	if (fractionX > 1.0 || fractionX < 0.0 || fractionY > 1.0 || fractionY < 0.0 || !getCellQuad(quad, col, row))
		return 0;

	D x;
	float y;

	if (quad[2] == quad[4]) {
		x = (D(quad[3]) - quad[2]) * fractionX + quad[2];
		y = (D(quad[1]) - quad[0]) * fractionY + quad[0];
	} else {
		y = (D(quad[1]) - quad[0]) * fractionY + quad[0];

		const D slope = (D(quad[0]) - quad[1]) / (D(quad[4]) - quad[2]);

		x = (-D(y) - (-D(quad[0]) - ((D(quad[3]) - quad[2]) * fractionX + quad[2]) * slope)) / slope;
	}

	point[0] = roundPixel(x);
	point[1] = roundPixel(y);

	return 1;
}

// MctlPerspectiveGrid_rebuildTable (453790)
int MctlPerspectiveGrid::rebuildTable() {
	typedef double D;

	_table.resize(3 * (_rows + 1));

	const int rows = _rows;
	const int cellHeight = _cellHeight;
	const D gridWidth = D(_cols) * D(_cellWidth);
	const int top = _mainOffsetY;
	const D dRows = rows;
	const D dCellHeight = cellHeight;
	const float gridHeight = dCellHeight * dRows;
	const float startY = static_cast<float>(_startRowY);
	const int endIndex = static_cast<int>(static_cast<int64>(dRows - (D(gridHeight) - startY + D(top)) / dCellHeight));
	const int endY = _endRowY;
	const int startIndex = (endY - top) / cellHeight;
	int rounded = static_cast<int>(static_cast<int64>(gridHeight));

	if (fabs(gridHeight - static_cast<double>(rounded)) > 0.5) {
		if (gridHeight <= 0.0)
			rounded--;
		else
			rounded++;
	}

	const D sum = startY + _depth;

	_bottomY = rounded + top;
	_inverseStartScale = 1.0f;

	const D scaled = (sum - D(endY)) * gridWidth / _depth;
	const float width = scaled;

	_f100 = scaled * 0.5;
	_f104 = sum;
	_table[3 * rows + 2] = (D(width) - gridWidth) * 0.5;
	_table[3 * rows + 1] = D(_mainOffsetY) + gridHeight;
	_table[3 * rows] = _inverseStartScale;

	for (int i = rows - 1; i >= endIndex; i--) {
		_table[3 * i + 1] = _table[3 * (i + 1) + 1] - D(_cellHeight);
		_table[3 * i + 2] = _table[3 * (i + 1) + 2];
		_table[3 * i] = _inverseStartScale;
	}

	for (int i = endIndex - 1; i >= startIndex; i--) {
		const D y = D(_table[3 * (i + 1) + 1]) - _cellHeight;

		_table[3 * i + 1] = y;

		const D span = (D(_f104) - y) * gridWidth / _depth;

		_table[3 * i + 2] = (D(width) - span) * 0.5;
		_table[3 * i] = span / gridWidth;
	}

	_inverseEndScale = D(width) / gridWidth;

	for (int i = startIndex - 1; i >= 0; i--) {
		_table[3 * i + 1] = D(_table[3 * (i + 1) + 1]) - _cellHeight;
		_table[3 * i + 2] = _table[3 * (i + 1) + 2];
		_table[3 * i] = _inverseEndScale;
	}

	_i140 = 0;

	float result[2];

	project(result, 0.0f, 0.0f, 0);

	const float resultX = result[0];
	const float resultY = result[1];

	_i136 = roundPixel(resultY);
	_i140 = roundPixel(resultX);

	project(result, _table[3 * _rows + 2], _table[3 * _rows + 1], 0);
	_i132 = roundPixel(result[1]);

	const float endLine = static_cast<double>(_endRowY);

	project(result, 0.0f, endLine, 0);
	_i128 = roundPixel(result[1]);

	return 1;
}

// MctlPerspectiveGrid_project (454170)
void MctlPerspectiveGrid::project(float *out, float x, float y, int flag) const {
	typedef double D;
	float resultX;
	float resultY;

	if (flag == 1) {
		if (D(_i132) < y || D(_i136) > y) {
			resultY = -1.0f;
			resultX = -1.0f;
		} else {
			const float lineY = static_cast<float>(_i128);

			if (y < D(lineY) || y > D(_i124)) {
				float inner[2];
				const int clampY = y >= D(lineY) ? _i124 : _i128;

				project(inner, x, static_cast<float>(clampY), 1);
				resultX = inner[0];
				resultY = inner[1];

				D value;

				if (y >= D(_i128))
					value = (y - D(_i124)) / (D(_i132) - D(_i124)) * (D(_bottomY) - D(_startRowY)) + resultY;
				else
					value = resultY - (D(_i128) - y) / (D(_i128) - D(_i136)) * (D(_endRowY) - D(_mainOffsetY));

				resultY = value;
			} else {
				const float shiftedX = D(_i140) + x;
				const D top = D(_i124) - y;
				float ratio = 2.0 - top / _depth;
				const D discriminantBase = D(_depth) - (top + top);
				const float b = discriminantBase;
				const long double discriminant = discriminantBase * b - -(top * _depth) * ratio * 4.0;
				float root;

				if (discriminant < 0.0 || (root = sqrt(static_cast<double>(discriminant)), -1.0 == root)) {
					resultX = -1.0f;
					resultY = -1.0f;
				} else {
					ratio = ratio + ratio;

					D value = (D(root) - b) / ratio;

					if (value < 0.0)
						value = (-D(b) - root) / ratio;

					const D start = _startRowY;
					const float startF = start;

					resultY = start - value;
					resultX = ((D(startF) - resultY) * _f100 + (D(resultY) - _f104) * shiftedX) / (D(startF) - _f104);
				}
			}
		}
	} else {
		const float lineY = static_cast<float>(_endRowY);

		if (y < D(lineY) || y > D(_startRowY)) {
			float inner[2];
			const int clampY = y >= D(lineY) ? _startRowY : _endRowY;

			project(inner, x, static_cast<float>(clampY), 0);
			resultX = inner[0];
			resultY = inner[1];

			D value;

			if (y >= D(_endRowY))
				value = (y - D(_startRowY)) * (1.0 / _inverseStartScale) + resultY;
			else
				value = resultY - 1.0 / _inverseEndScale * (D(_endRowY) - y);

			resultY = value;
		} else {
			const D distance = D(_startRowY) - y;
			const float below = distance;
			const D span = D(_f104) - y;
			const float spread = D(below) * _depth / span;
			const D height = D(below) + _depth;
			const float hypot = sqrt(D(_depth) * _depth + height * height);

			resultY = D(_i124) - spread - (D(hypot) - sqrt(D(spread) * spread + D(below) * below)) * (D(below) - spread) / hypot;
			resultX = (D(_f100) - x) * distance / span + x - D(_i140);
		}
	}

	out[0] = resultX;
	out[1] = resultY;
}

// perspectiveGrid_findById (42A760)
MctlPerspectiveGrid *perspectiveGrid_findById(int aniId) {
	MctlCompound *compound = Popovich::getSc2MctlCompoundForCurrentScene();

	// guard: the original does not test the compound
	if (!compound)
		return nullptr;

	for (uint i = 0; i < compound->getNumChildren(); i++) {
		MctlPerspectiveGrid *grid = dynamic_cast<MctlPerspectiveGrid *>(Popovich::MctlCompound_getMotionController(compound, i));

		if (!grid)
			continue;

		for (uint j = 0; j < grid->_records.size(); j++) {
			if (grid->_records[j]._objectId == static_cast<uint16>(aniId))
				return grid;
		}
	}

	return nullptr;
}

// perspectiveGrid_getScale (42A7D0)
double perspectiveGrid_getScale(int aniId, int x, int y) {
	MctlPerspectiveGrid *grid = perspectiveGrid_findById(aniId);

	if (grid)
		return grid->getScaleAt(x, y);

	return -1.0;
}

// perspectiveGrid_unprojectToInt (42A810): (-1, 0) without a grid
Common::Point perspectiveGrid_unprojectToInt(int aniId, int x, int y) {
	MctlPerspectiveGrid *grid = perspectiveGrid_findById(aniId);

	if (grid)
		return grid->unprojectToInt(x, y, 0);

	return Common::Point(-1, 0);
}

// perspectiveGrid_unprojectToIntBack (42A850)
Common::Point perspectiveGrid_unprojectToIntBack(int aniId, int x, int y) {
	MctlPerspectiveGrid *grid = perspectiveGrid_findById(aniId);

	if (grid)
		return grid->unprojectToInt(x, y, 1);

	return Common::Point(-1, 0);
}

// MctlPerspectiveGrid_buildPathPoints (454520)
void MctlPerspectiveGrid::buildPathPoints(int startX, int startY, int targetX, int targetY, int flag,
		Common::Array<Popovich::GridPathPoint> &points, const Common::Array<Popovich::GridPathPoint> &cellPath) {
	typedef double D;
	const int count = cellPath.size();
	const Popovich::GridPathPoint &last = cellPath[count - 1];
	Popovich::GridPathPoint point;
	int startCell[2] = { 0, 0 };
	float startFraction[2] = { 0.0f, 0.0f };
	float targetFraction[2] = { 0.0f, 0.0f };
	int out[2] = { startX, startY };

	point._x = startX;
	point._y = startY;
	point._dir = last._dir;

	pointToCellFraction(startX, startY, startCell, startFraction);

	if (flag) {
		out[0] = targetX;
		out[1] = targetY;

		pointToCellFraction(targetX, targetY, nullptr, targetFraction);

		const float deltaX = D(targetFraction[0]) - startFraction[0];
		const D deltaY = D(targetFraction[1]) - startFraction[1];

		if (deltaY > 0.0)
			point._dir = 2;
		else if (deltaY < 0.0)
			point._dir = 0;

		if (0.0 != deltaY) {
			points.push_back(point);

			startFraction[1] = targetFraction[1];
			cellFractionToPoint(out, startCell[0], startCell[1], startFraction[0], targetFraction[1]);
			point._y = out[1];
		}

		if (deltaX > 0.0)
			point._dir = 1;
		else if (deltaX < 0.0)
			point._dir = 3;

		if (0.0 != deltaX) {
			points.push_back(point);

			startFraction[0] = targetFraction[0];
			cellFractionToPoint(out, startCell[0], startCell[1], targetFraction[0], startFraction[1]);
			point._x = out[0];
		}

		point._dir = last._dir;
		points.push_back(point);
	} else {
		points.push_back(point);
	}

	for (int i = count - 2; i >= 0; i--) {
		const Popovich::GridPathPoint &cell = cellPath[i];
		const int dir = cell._dir;

		out[0] = cell._x;
		out[1] = cell._y;

		cellFractionToPoint(out, cell._x, cell._y, startFraction[0], startFraction[1]);

		point._x = out[0];
		point._y = out[1];

		const Popovich::GridPathPoint previous = points.back();

		if ((!dir || dir == 2) && (!previous._dir || previous._dir == 2)) {
			Popovich::GridPathPoint inserted;

			inserted._dir = dir;

			if (out[1] < _endRowY && previous._y > _endRowY) {
				inserted._x = out[0];
				inserted._y = _endRowY;
				points.push_back(inserted);
			} else if (out[1] > _endRowY && previous._y < _endRowY) {
				inserted._x = previous._x;
				inserted._y = _endRowY;
				points.push_back(inserted);
			} else if (out[1] > _startRowY && previous._y < _startRowY) {
				inserted._x = out[0];
				inserted._y = _startRowY;
				points.push_back(inserted);
			} else if (out[1] < _startRowY && previous._y > _startRowY) {
				inserted._x = previous._x;
				inserted._y = _startRowY;
				points.push_back(inserted);
			}
		}

		point._dir = dir;
		points.push_back(point);
	}

	for (uint i = 0; i < points.size(); i++)
		points[i]._y -= _clickOffsetY;
}

// MctlPerspectiveGrid_makePathQueue (455280)
MessageQueue *MctlPerspectiveGrid::makePathQueue(const Popovich::GridPathInfo &info) {
	int fromX = info._startX;
	int fromY = info._startY;
	int previousIndex = 0;
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	const int count = info._points.size();

	if (count <= 1)
		return mq;

	for (int i = 1; i < count; i++) {
		const Popovich::GridPathPoint &prev = info._points[i - 1];
		const Popovich::GridPathPoint &point = info._points[i];

		if (prev._dir == point._dir && i != count - 1) {
			const int y = _clickOffsetY + point._y;

			if (_startRowY != y && _endRowY != y)
				continue;
		}

		MessageQueue *segment = makeSegmentQueue(info._objIndex, fromX, fromY, point._x, point._y, prev._dir, point._dir,
			&info, previousIndex, i);

		if (!segment) {
			delete mq;

			return nullptr;
		}

		mq->mergeQueue(segment);
		delete segment;

		fromX = point._x;
		fromY = point._y;
		previousIndex = i;
	}

	return mq;
}

// MctlPerspectiveGrid_makeSegmentQueue (454920)
MessageQueue *MctlPerspectiveGrid::makeSegmentQueue(int objIndex, int fromX, int fromY, int toX, int toY, int dir, int endDir, const Popovich::GridPathInfo *info, int prevIndex, int index) {
	typedef double D;
	AniRecord &record = _records[objIndex];
	Movement *movement = record._dirs[dir]._movement;
	const int dx = toX - fromX;
	const int dy = toY - fromY;
	int curX = fromX;
	int curY = fromY;
	const int phaseCount = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();
	int cycles;
	int length;

	const Common::Point cycle = _aniHandler.getNumCycles(movement, dx, dy, &cycles, &length, 1);
	const Common::Point size = movement->getMovementSize(0, -1);
	int rest[2] = { dx - cycle.x, dy - cycle.y };
	int step[2] = { 0, 0 };

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	const int copyId = record._ani->_copyId;
	Command *cmd = new Command(static_cast<uint16>(record._objectId), kCmdShow, record._dirs[dir]._movementId, fromX, fromY, 0, 1, 0, 0, 0);

	cmd->_z = -1;
	cmd->_param = copyId;
	cmd->_wait = 1;
	cmd->_excFlags |= 2;
	mq->addCommandToEnd(cmd);

	// the line through the two points of the path: y = slope * x + intercept
	float slope = 0.0f;
	float intercept = 0.0f;
	int x0 = 0;
	int y0 = 0;
	int x1 = 0;
	int y1 = 0;

	// guard: the original reads the points of the path without a test
	if (info && prevIndex < static_cast<int>(info->_points.size()) && index < static_cast<int>(info->_points.size())) {
		x0 = info->_points[prevIndex]._x;
		y0 = info->_points[prevIndex]._y;
		x1 = info->_points[index]._x;
		y1 = info->_points[index]._y;
	}

	if (x0 != x1) {
		if (y0 < y1) {
			SWAP(x0, x1);
			SWAP(y0, y1);
		}

		const D top = y1;
		const D left = x1;

		slope = (top - y0) / (D(x0) - left);
		intercept = -top - left * slope;
	}

	for (int cycleIndex = 0; cycleIndex < cycles; cycleIndex++) {
		const int lastCycle = cycles - 1;
		int stepX;
		int stepY;

		if (cycleIndex == lastCycle) {
			stepX = cycle.x - size.x * lastCycle;
			stepY = cycle.y - size.y * lastCycle;
		} else {
			stepX = size.x;
			stepY = size.y;
		}

		int moved = 0;
		int movedY = 0;
		int slide = 0;
		int phases = (cycleIndex != lastCycle || length == -1) ? phaseCount : length + 1;
		int nextY;

		if (rest[0] && (dir == 0 || dir == 2)) {
			if (x0 == x1) {
				step[0] = 0;
				slide = 0;
				curX += stepX;
				nextY = stepY + curY;
			} else {
				const D value = (-D(curY) - D(stepY) - intercept) / slope - D(curX) - D(stepX);
				const D each = value / D(phases);

				splitStep(each, &step[0], &slide);

				moved = static_cast<int>(static_cast<int64>(value));

				if (fabs(value - static_cast<double>(moved)) > 0.5) {
					if (value <= 0.0)
						moved--;
					else
						moved++;
				}

				nextY = stepY + curY;
				curX += size.x + moved;
			}
		} else if (dir == 5 || dir == 4 || dir == 6 || dir == 7) {
			const D value = -(D(curX + stepX) * slope + intercept) - D(curY) - D(stepY);
			const D each = value / D(phases);

			splitStep(each, &step[1], &slide);

			movedY = static_cast<int>(static_cast<int64>(value));

			if (fabs(value - static_cast<double>(movedY)) > 0.5) {
				if (value <= 0.0)
					movedY--;
				else
					movedY++;
			}

			curX += stepX;
			nextY = stepY + movedY + curY;
		} else {
			step[0] = 0;
			step[1] = 0;
			slide = 0;
			curX += stepX;
			nextY = stepY + curY;
		}

		const int restX = rest[0];
		const int restY = rest[1];

		curY = nextY;

		Common::Point stepPoint(step[0], step[1]);
		Common::Point restPoint(rest[0], rest[1]);
		ExCommand2 *command = _aniHandler.createCommand(movement, static_cast<uint16>(record._objectId), 0, 0, stepPoint, restPoint,
			cycleIndex == lastCycle ? length : -1, slide);

		step[0] = stepPoint.x;
		step[1] = stepPoint.y;
		rest[0] = restPoint.x;
		rest[1] = restPoint.y;

		const int usedX = restX - rest[0];
		const int usedY = restY - rest[1];

		if (usedX != moved && moved) {
			const int diff = moved - usedX;

			rest[0] -= diff;

			const int sign = diff <= 0 ? -1 : 1;
			const int pointCount = command->_points.size();
			int added = 0;
			int at = 0;

			if (diff) {
				do {
					if (at < pointCount)
						command->_points[at].x += sign;

					added += sign;

					if (at >= pointCount - 2)
						at = 0;
					else
						at += 2;
				} while (added != diff);
			}
		}

		if (usedY != movedY && movedY) {
			const int diff = movedY - usedY;

			rest[1] -= diff;

			const int sign = diff <= 0 ? -1 : 1;
			const int pointCount = command->_points.size();
			int added = 0;
			int at = 0;

			do {
				if (at < pointCount)
					command->_points[at].y += sign;

				added += sign;

				if (at >= pointCount - 2)
					at = 0;
				else
					at += 2;
			} while (added != diff);
		}

		command->_parId = mq->_listId;
		command->_param = copyId;
		mq->addCommandToEnd(command);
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

} // End of namespace Dobrynya

} // End of namespace NGI
