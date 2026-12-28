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

#ifndef DIRECTOR_LINGO_LINGO_MATRIX_H
#define DIRECTOR_LINGO_LINGO_MATRIX_H

#include "director/lingo/lingo-values.h"

namespace Director {

// newMatrix(), D11+. The values are doubles, row by row.
class MatrixObject : public ValueObject<MatrixObject> {
public:
	MatrixObject(int rows, int columns) : ValueObject("Matrix"), _rows(rows), _columns(columns), _values(rows * columns, 0.0) {}

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	double &at(int row, int column) { return _values[row * _columns + column]; }
	double at(int row, int column) const { return _values[row * _columns + column]; }

	const int _rows, _columns;

private:
	Common::Array<double> _values;
};

namespace LingoMatrix {

void initMethods();
void cleanupMethods();

// Returns nullptr for values of any other type
MatrixObject *toMatrix(const Datum &d);

void b_matrixAddition(int nargs);
void b_matrixMultiply(int nargs);
void b_matrixMultiplyScalar(int nargs);
void b_matrixTranspose(int nargs);
void b_newMatrix(int nargs);

} // End of namespace LingoMatrix

} // End of namespace Director

#endif
