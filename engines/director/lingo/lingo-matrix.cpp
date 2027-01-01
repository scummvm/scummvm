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

#include "director/director.h"
#include "director/lingo/lingo-matrix.h"

namespace Director {

static bool isNumber(const Datum &d) {
	return d.type == INT || d.type == FLOAT;
}

static MatrixObject *getMe() {
	return static_cast<MatrixObject *>(g_lingo->_state->me.u.obj);
}

Common::String MatrixObject::asString() {
	return Common::String::format("<MatrixObject numRows=%d, numColumns=%d>", _rows, _columns);
}

bool MatrixObject::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("numRows") || propName.equalsIgnoreCase("numColumns");
}

Datum MatrixObject::getProp(const Common::String &propName) {
	return Datum(propName.equalsIgnoreCase("numRows") ? _rows : _columns);
}

void MatrixObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	g_lingo->lingoError("Cannot set this property");
}

namespace LingoMatrix {

MatrixObject *toMatrix(const Datum &d) {
	return d.type == OBJECT && d.u.obj->getObjType() == kValueObj ? dynamic_cast<MatrixObject *>(d.u.obj) : nullptr;
}

// Rows and columns count from 1
static bool getIndex(const Datum &d, int max, int &index) {
	if (!isNumber(d) && !d.isVoid()) {
		g_lingo->lingoError("Integer expected");
		return false;
	}

	index = d.type == FLOAT ? (int)floor(d.asFloat() + 0.5) : d.asInt();
	if (index < 1 || index > max) {
		g_lingo->lingoError("Value out of range");
		return false;
	}

	index--;

	return true;
}

static bool getCell(const Common::Array<Datum> &args, int &row, int &column) {
	const MatrixObject *me = getMe();
	return getIndex(args[0], me->_rows, row) && getIndex(args[1], me->_columns, column);
}

static void m_matrixGetVal(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	int row, column;
	g_lingo->push(getCell(args, row, column) ? Datum(getMe()->at(row, column)) : Datum());
}

static void m_matrixSetVal(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	int row, column;
	if (!isNumber(args[2]) && !args[2].isVoid())
		g_lingo->lingoError("Floating point number expected");
	else if (getCell(args, row, column))
		getMe()->at(row, column) = args[2].asFloat();
	g_lingo->pushVoid();
}

static const MethodProto matrixMethods[] = {
	{ "getVal",				m_matrixGetVal,				2, 2, 1100 },
	{ "setVal",				m_matrixSetVal,				3, 3, 1100 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void initMethods() {
	MatrixObject::initMethods(matrixMethods);
}

void cleanupMethods() {
	MatrixObject::cleanupMethods();
}

// Builtins

static MatrixObject *getMatrix(const Datum &d) {
	MatrixObject *matrix = toMatrix(d);
	if (!matrix)
		g_lingo->lingoError("Wrong type");
	return matrix;
}

// newMatrix(rows, columns [, list])
void b_newMatrix(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Datum result;
	if (nargs < 2 || nargs > 3) {
		g_lingo->lingoError("Wrong number of parameters");
		g_lingo->pushVoid();
		return;
	}

	const int rows = args[0].asInt(), columns = args[1].asInt();
	if (args[0].type != INT || args[1].type != INT) {
		g_lingo->lingoError("Integer expected");
	} else if (rows < 0 || columns < 0 || (columns && rows > 0x1000000 / columns)) {
		g_lingo->lingoError("Value out of range");
	} else if (nargs == 3 && args[2].type != ARRAY) {
		g_lingo->lingoError("Wrong type");
	} else if (nargs == 3 && args[2].u.farr->arr.size() != (uint)(rows * columns)) {
		g_lingo->lingoError("Value out of range");
	} else {
		MatrixObject *matrix = new MatrixObject(rows, columns);
		result = Datum(matrix);

		for (int i = 0; nargs == 3 && i < rows * columns; i++) {
			const Datum &value = args[2].u.farr->arr[i];
			if (!isNumber(value)) {
				g_lingo->lingoError("Wrong type");
				result = Datum();
				break;
			}

			matrix->at(i / columns, i % columns) = value.asFloat();
		}
	}

	g_lingo->push(result);
}

void b_matrixAddition(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const MatrixObject *a = getMatrix(args[0]), *b = getMatrix(args[1]);
	Datum result;
	if (a && b && (a->_rows != b->_rows || a->_columns != b->_columns)) {
		g_lingo->lingoError("Matrices of the same size expected");
	} else if (a && b) {
		MatrixObject *sum = new MatrixObject(*a);
		result = Datum(sum);
		for (int row = 0; row < a->_rows; row++)
			for (int column = 0; column < a->_columns; column++)
				sum->at(row, column) += b->at(row, column);
	}

	g_lingo->push(result);
}

void b_matrixMultiply(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const MatrixObject *a = getMatrix(args[0]), *b = getMatrix(args[1]);
	Datum result;
	if (a && b && a->_columns != b->_rows) {
		g_lingo->lingoError("Matrices with matching sizes expected");
	} else if (a && b) {
		MatrixObject *product = new MatrixObject(a->_rows, b->_columns);
		result = Datum(product);
		for (int row = 0; row < a->_rows; row++)
			for (int column = 0; column < b->_columns; column++)
				for (int i = 0; i < a->_columns; i++)
					product->at(row, column) += a->at(row, i) * b->at(i, column);
	}

	g_lingo->push(result);
}

// The matrix and the number come in any order
void b_matrixMultiplyScalar(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const bool isFirst = !toMatrix(args[0]);
	const MatrixObject *matrix = getMatrix(args[isFirst]);
	Datum result;
	if (matrix && !isNumber(args[!isFirst]) && !args[!isFirst].isVoid()) {
		g_lingo->lingoError("Floating point number expected");
	} else if (matrix) {
		MatrixObject *product = new MatrixObject(*matrix);
		result = Datum(product);
		for (int row = 0; row < matrix->_rows; row++)
			for (int column = 0; column < matrix->_columns; column++)
				product->at(row, column) *= args[!isFirst].asFloat();
	}

	g_lingo->push(result);
}

void b_matrixTranspose(int nargs) {
	const MatrixObject *matrix = getMatrix(g_lingo->peek(0));
	Datum result;
	if (matrix) {
		MatrixObject *transposed = new MatrixObject(matrix->_columns, matrix->_rows);
		result = Datum(transposed);
		for (int row = 0; row < matrix->_rows; row++)
			for (int column = 0; column < matrix->_columns; column++)
				transposed->at(column, row) = matrix->at(row, column);
	}

	g_lingo->pop();
	g_lingo->push(result);
}

} // End of namespace LingoMatrix

} // End of namespace Director
