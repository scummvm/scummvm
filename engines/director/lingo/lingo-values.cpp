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
#include "graphics/macgui/macwindowmanager.h"

#include "math/quat.h"
#include "math/utils.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/score.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo-bytearray.h"
#include "director/lingo/lingo-filter.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"

namespace Director {

static bool isNumber(const Datum &d) {
	return d.type == INT || d.type == FLOAT;
}

// VOID counts as 0 in arithmetics
static bool isOperand(const Datum &d) {
	return isNumber(d) || d.isVoid();
}

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

static byte toColorByte(double value) {
	return (byte)CLIP<double>(floor(value + 0.5), 0, 255);
}

// Colors

ColorObject::ColorObject(byte r, byte g, byte b) : ValueObject("color"), _isPaletteIndex(false) {
	_rgb[0] = r;
	_rgb[1] = g;
	_rgb[2] = b;
}

ColorObject::ColorObject(byte paletteIndex) : ValueObject("color"), _isPaletteIndex(true), _paletteIndex(paletteIndex) {
}

ColorObject::ColorObject(const ColorObject &src) : ValueObject(src), _isPaletteIndex(src._isPaletteIndex), _paletteIndex(src._paletteIndex) {
	memcpy(_rgb, src._rgb, sizeof(_rgb));
}

void ColorObject::getRGB(byte &r, byte &g, byte &b) const {
	const byte *rgb = _rgb;
	if (_isPaletteIndex && _paletteIndex < g_director->getPaletteColorCount())
		rgb = g_director->getPalette() + _paletteIndex * 3;
	r = rgb[0];
	g = rgb[1];
	b = rgb[2];
}

Common::String ColorObject::asString() {
	const Movie *movie = g_director->getCurrentMovie();
	const bool newStyle = movie && movie->_executionStyle10;
	if (_isPaletteIndex)
		return Common::String::format(newStyle ? "color( %d )" : "paletteIndex( %d )", _paletteIndex);
	return Common::String::format("%s( %d, %d, %d )", newStyle ? "color" : "rgb", _rgb[0], _rgb[1], _rgb[2]);
}

static int getColorComponent(const Common::String &propName) {
	if (propName.equalsIgnoreCase("red"))
		return 0;
	if (propName.equalsIgnoreCase("green"))
		return 1;
	if (propName.equalsIgnoreCase("blue"))
		return 2;
	return -1;
}

bool ColorObject::hasProp(const Common::String &propName) {
	return getColorComponent(propName) >= 0 || propName.equalsIgnoreCase("paletteIndex") || propName.equalsIgnoreCase("colorType");
}

Datum ColorObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("colorType"))
		return makeSymbol(_isPaletteIndex ? "paletteIndex" : "rgb");

	if (propName.equalsIgnoreCase("paletteIndex")) {
		if (_isPaletteIndex)
			return Datum(_paletteIndex);
		return Datum(g_director->findColorIndex(_rgb[0], _rgb[1], _rgb[2]));
	}

	int component = getColorComponent(propName);
	return component >= 0 ? Datum(_rgb[component]) : Datum();
}

void ColorObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("colorType")) {
		if (value.type != SYMBOL) {
			g_lingo->lingoError("color: Symbol expected");
			return;
		}

		bool toPaletteIndex = value.u.s->equalsIgnoreCase("paletteIndex");
		if (toPaletteIndex && !_isPaletteIndex)
			_paletteIndex = getProp("paletteIndex").asInt();
		else if (!toPaletteIndex)
			getRGB(_rgb[0], _rgb[1], _rgb[2]);

		_isPaletteIndex = toPaletteIndex;
	} else if (propName.equalsIgnoreCase("paletteIndex")) {
		_isPaletteIndex = true;
		_paletteIndex = toColorByte(value.asFloat());
	} else {
		int component = getColorComponent(propName);
		if (component < 0)
			return;

		_isPaletteIndex = false;
		_rgb[component] = toColorByte(value.asFloat());
	}

	changed();
}

bool ColorObject::equals(const AbstractObject *obj) const {
	const ColorObject *other = dynamic_cast<const ColorObject *>(obj);
	if (!other || other->_isPaletteIndex != _isPaletteIndex)
		return false;
	return _isPaletteIndex ? other->_paletteIndex == _paletteIndex : !memcmp(other->_rgb, _rgb, sizeof(_rgb));
}

static double calculate(char op, double a, double b) {
	switch (op) {
	case '+':
		return a + b;
	case '-':
		return a - b;
	case '*':
		return a * b;
	default:
		return b ? a / b : 0;
	}
}

bool ColorObject::binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) {
	const ColorObject *c1 = LingoValues::toColor(d1);
	const ColorObject *c2 = LingoValues::toColor(d2);
	if (!(c1 || isOperand(d1)) || !(c2 || isOperand(d2)))
		return false;

	if ((!c1 || c1->_isPaletteIndex) && (!c2 || c2->_isPaletteIndex)) {
		result = Datum(new ColorObject(toColorByte(calculate(op,
				c1 ? c1->_paletteIndex : d1.asFloat(), c2 ? c2->_paletteIndex : d2.asFloat()))));
		return true;
	}

	byte rgb1[3], rgb2[3], rgb[3];
	if (c1)
		c1->getRGB(rgb1[0], rgb1[1], rgb1[2]);
	if (c2)
		c2->getRGB(rgb2[0], rgb2[1], rgb2[2]);
	for (int i = 0; i < 3; i++)
		rgb[i] = toColorByte(calculate(op, c1 ? rgb1[i] : d1.asFloat(), c2 ? rgb2[i] : d2.asFloat()));
	result = Datum(new ColorObject(rgb[0], rgb[1], rgb[2]));

	return true;
}

// Vectors

static bool isLeapYear(int year) {
	return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int getMonthLength(int year, int month) {
	static const byte lengths[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	return lengths[month - 1] + (month == 2 && isLeapYear(year) ? 1 : 0);
}

static int getYearStart(int year) {
	const int before = year - 1;
	return year > 0 ? year * 365 + before / 4 - before / 100 + before / 400 + 1 : 0;
}

// Months and days outside of their range count on into the neighboring ones
static int makeDay(int year, int month, int day) {
	year = CLIP(year, -100000, 1000000);
	month = CLIP(month, -100000, 100000) - 1;
	year += month / 12;
	month %= 12;
	if (month < 0) {
		month += 12;
		year--;
	}

	if (year < 0)
		return 0;

	int days = getYearStart(year);
	for (int i = 1; i <= month; i++)
		days += getMonthLength(year, i);

	return days + CLIP(day, -100000000, 100000000) - 1;
}

static void splitDay(int days, int &year, int &month, int &day) {
	year = (int)(days / 365.2425);
	while (getYearStart(year) > days)
		year--;
	while (getYearStart(year + 1) <= days)
		year++;
	day = days - getYearStart(year) + 1;
	for (month = 1; day > getMonthLength(year, month); month++)
		day -= getMonthLength(year, month);
}

DateObject::DateObject(int day, int seconds) : ValueObject("date"), _day(CLIP(day, 0, 700000000)), _seconds(seconds) {
}

Common::String DateObject::asString() {
	int year, month, day;
	splitDay(_day, year, month, day);
	return Common::String::format("date( %d, %d, %d )", year, month, day);
}

bool DateObject::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("year") || propName.equalsIgnoreCase("month") || propName.equalsIgnoreCase("day") ||
			propName.equalsIgnoreCase("seconds");
}

Datum DateObject::getProp(const Common::String &propName) {
	int year, month, day;
	splitDay(_day, year, month, day);
	if (propName.equalsIgnoreCase("year"))
		return Datum(year);
	if (propName.equalsIgnoreCase("month"))
		return Datum(month);
	if (propName.equalsIgnoreCase("day"))
		return Datum(day);

	return Datum(_seconds);
}

void DateObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (!isNumber(value)) {
		g_lingo->lingoError("Integer expected");
		return;
	}

	const int number = value.asInt();
	int year, month, day;
	splitDay(_day, year, month, day);

	if (propName.equalsIgnoreCase("year"))
		_day = makeDay(number, month, day);
	else if (propName.equalsIgnoreCase("month") && number >= 1 && number <= 12)
		_day = makeDay(year, number, day);
	else if (propName.equalsIgnoreCase("day") && number >= 1 && number <= getMonthLength(year, month))
		_day = makeDay(year, month, number);
	else if (propName.equalsIgnoreCase("seconds") && number >= 0 && number < 24 * 60 * 60)
		_seconds = number;
	else
		g_lingo->lingoError("Value out of range: %d", number);
}

bool DateObject::equals(const AbstractObject *obj) const {
	const DateObject *other = dynamic_cast<const DateObject *>(obj);
	return other && other->_day == _day;
}

bool DateObject::binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) {
	const DateObject *date1 = LingoValues::toDate(d1);
	const DateObject *date2 = LingoValues::toDate(d2);
	if (date1 && date2) {
		if (op != '-')
			return false;

		result = Datum(date1->_day - date2->_day);
		return true;
	}

	// The date comes first here, also in a number minus a date
	const DateObject *date = date1 ? date1 : date2;
	const Datum &number = date1 ? d2 : d1;
	if (op != '+' && op != '-')
		return false;

	if (!isOperand(number)) {
		result = Datum(0);
		return true;
	}

	const double days = op == '+' ? date->_day + (double)number.asInt() : date->_day - (double)number.asInt();
	result = Datum(new DateObject((int)CLIP<double>(days, 0, 700000000), date->_seconds));

	return true;
}

// Only the results are floats
static double dotProduct(const Math::Vector3d &a, const Math::Vector3d &b) {
	return (double)a.x() * b.x() + (double)a.y() * b.y() + (double)a.z() * b.z();
}

static Math::Vector3d scaled(const Math::Vector3d &v, double scale) {
	return Math::Vector3d(v.x() * scale, v.y() * scale, v.z() * scale);
}

static Math::Vector3d crossProduct(const Math::Vector3d &a, const Math::Vector3d &b) {
	return Math::Vector3d((double)a.y() * b.z() - (double)a.z() * b.y(), (double)a.z() * b.x() - (double)a.x() * b.z(),
		(double)a.x() * b.y() - (double)a.y() * b.x());
}

static Math::Vector3d normalized(const Math::Vector3d &vector) {
	const double length = sqrt(dotProduct(vector, vector));
	return length != 0 ? scaled(vector, 1.0 / length) : vector;
}

VectorObject::VectorObject(const Math::Vector3d &vector) : ValueObject("vector"), _vector(vector) {
}

VectorObject::VectorObject(const VectorObject &src) : ValueObject(src), _vector(src._vector) {
}

Common::String VectorObject::asString() {
	Common::String numbers[3];
	for (int i = 0; i < 3; i++)
		numbers[i] = formatFloat(_vector.getValue(i), g_lingo->_floatPrecision, 6);
	return Common::String::format("vector( %s, %s, %s )", numbers[0].c_str(), numbers[1].c_str(), numbers[2].c_str());
}

void VectorObject::set(int index, float value) {
	_vector.setValue(index, value);
	changed();
}

void VectorObject::set(const Math::Vector3d &vector) {
	_vector = vector;
	changed();
}

static int getVectorComponent(const Common::String &propName) {
	if (propName.size() != 1)
		return -1;
	int component = tolower(propName[0]) - 'x';
	return component >= 0 && component < 3 ? component : -1;
}

bool VectorObject::hasProp(const Common::String &propName) {
	return getVectorComponent(propName) >= 0 || propName.equalsIgnoreCase("magnitude") || propName.equalsIgnoreCase("length");
}

Datum VectorObject::getProp(const Common::String &propName) {
	int component = getVectorComponent(propName);
	return Datum(component >= 0 ? (double)_vector.getValue(component) : sqrt(dotProduct(_vector, _vector)));
}

void VectorObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	int component = getVectorComponent(propName);
	if (component < 0)
		g_lingo->lingoError("vector: Access not supported");
	else if (!isNumber(value))
		g_lingo->lingoError("vector: Number expected");
	else
		set(component, value.asFloat());
}

bool VectorObject::equals(const AbstractObject *obj) const {
	const VectorObject *other = dynamic_cast<const VectorObject *>(obj);
	return other && other->_vector == _vector;
}

bool VectorObject::binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) {
	const VectorObject *v1 = LingoValues::toVector(d1);
	const VectorObject *v2 = LingoValues::toVector(d2);
	if (LingoValues::toTransform(d1) || LingoValues::toTransform(d2))
		return false;

	result = Datum(0);
	if (!(v1 || isOperand(d1)) || !(v2 || isOperand(d2)))
		return true;

	if (op == '*' && v1 && v2) {
		result = Datum((double)(float)dotProduct(v1->_vector, v2->_vector));
		return true;
	} else if (op == '/' && v2) {
		if (!v1)
			g_lingo->lingoError("vector: Cannot divide by zero");
		return true;
	} else if (op == '/' && d2.asFloat() == 0) {
		g_lingo->lingoError("vector: Cannot divide by zero");
		return true;
	}

	Math::Vector3d vector;
	const float number = v1 && v2 ? 0 : v1 ? d2.asFloat() : d1.asFloat();
	for (int i = 0; i < 3; i++)
		vector.setValue(i, calculate(op, v1 ? v1->_vector.getValue(i) : number, v2 ? v2->_vector.getValue(i) : number));
	result = Datum(new VectorObject(vector));
	return true;
}

// Transforms

static Math::Vector3d getColumn(const Math::Matrix4 &matrix, int col) {
	return Math::Vector3d(matrix(0, col), matrix(1, col), matrix(2, col));
}

static void setColumn(Math::Matrix4 &matrix, int col, const Math::Vector3d &vector) {
	for (int row = 0; row < 3; row++)
		matrix(row, col) = vector.getValue(row);
}

// Everything is stored as a float after each step like in Director. A matrix which is changed in
// each frame collects these last bits, and they decide about what a ray hits.
static double matrixDotProduct(const Math::Vector3d &a, const Math::Vector3d &b) {
	return (double)a.z() * b.z() + (double)a.y() * b.y() + (double)a.x() * b.x();
}

// The other axes are turned until they are at right angles to the first one. The lengths are used
// rounded, only setting the scale uses the exact ones.
static bool decomposeMatrix(const Math::Matrix4 &matrix, Math::Vector3d *axes, Math::Vector3d &scale, bool isExact = false) {
	const Math::Vector3d columns[] = { getColumn(matrix, 0), getColumn(matrix, 1), getColumn(matrix, 2) };
	if (matrixDotProduct(crossProduct(columns[0], columns[1]), columns[2]) == 0)
		return false;

	for (int i = 0; i < 3; i++) {
		Math::Vector3d axis = columns[i];
		for (int j = 0; j < i; j++)
			axis -= scaled(axes[j], (float)matrixDotProduct(columns[i], axes[j]));

		const double length = sqrt(matrixDotProduct(axis, axis));
		const float size = length;
		axes[i] = scaled(axis, 1 / (isExact ? length : size));
		scale.setValue(i, fabsf(size - 1) < 0.0001f ? 1 : size);	// Director does not see small changes
	}

	if (matrixDotProduct(crossProduct(axes[0], axes[1]), axes[2]) < 0) {
		scale.z() = -scale.z();
		axes[2] = -axes[2];
	}

	return true;
}

Math::Vector3d LingoValues::getMatrixScale(const Math::Matrix4 &matrix) {
	Math::Vector3d axes[3], scale;
	if (!decomposeMatrix(matrix, axes, scale))
		for (int i = 0; i < 3; i++)
			scale.setValue(i, getColumn(matrix, i).getMagnitude());
	return scale;
}

// The rotation without the scale and the position
static Math::Matrix4 getMatrixRotation(const Math::Matrix4 &matrix) {
	Math::Matrix4 rotation;
	Math::Vector3d axes[3], scale;
	if (decomposeMatrix(matrix, axes, scale))
		for (int i = 0; i < 3; i++)
			setColumn(rotation, i, axes[i]);
	return rotation;
}

static void setMatrixScale(Math::Matrix4 &matrix, const Math::Vector3d &newScale) {
	Math::Vector3d axes[3], scale;
	const bool isScaled = decomposeMatrix(matrix, axes, scale, true);
	for (int i = 0; i < 3; i++)
		setColumn(matrix, i, scaled(isScaled ? scaled(getColumn(matrix, i), 1.0 / scale.getValue(i)) : getColumn(matrix, i), newScale.getValue(i)));
}

static Math::Matrix4 multiplied(const Math::Matrix4 &a, const Math::Matrix4 &b) {
	Math::Matrix4 result;
	for (int i = 0; i < 4; i++) {
		Math::Vector3d column = scaled(getColumn(a, 0), b(0, i)) + scaled(getColumn(a, 1), b(1, i)) + scaled(getColumn(a, 2), b(2, i));
		setColumn(result, i, i == 3 ? column + getColumn(a, 3) : column);
	}
	return result;
}

// Not each of the products is rounded
static Math::Vector3d transformed(const Math::Matrix4 &matrix, const Math::Vector3d &v) {
	Math::Vector3d result;
	for (int row = 0; row < 3; row++) {
		const double y = (double)matrix(row, 1) * v.y(), z = (double)matrix(row, 2) * v.z();
		const float x = (double)matrix(row, 0) * v.x(), xy = x + (row ? (float)y : y), xyz = xy + z;
		result.setValue(row, xyz + matrix(row, 3));
	}
	return result;
}

static void invertMatrix(Math::Matrix4 &matrix) {
	Math::Matrix4 result;
	const Math::Vector3d columns[] = { getColumn(matrix, 0), getColumn(matrix, 1), getColumn(matrix, 2) };
	const float determinant = matrixDotProduct(crossProduct(columns[1], columns[2]), columns[0]), scale = 1.0 / determinant;
	if (fabsf(determinant) > 1e-36f) {
		for (int row = 0; row < 3; row++) {
			const Math::Vector3d minors = crossProduct(columns[(row + 1) % 3], columns[(row + 2) % 3]);
			for (int col = 0; col < 3; col++)
				result(row, col) = (double)minors.getValue(col) * scale;
		}
	}

	Math::Matrix4 back;
	setColumn(back, 3, -getColumn(matrix, 3));
	matrix = multiplied(result, back);
}

static Math::Matrix4 rotationAroundAxis(Math::Vector3d axis, float degrees) {
	const float angle = degrees * (double)(float)(M_PI / 180), cosine = cos(-(double)angle), sine = sin(-(double)angle);
	const double length = sqrt(matrixDotProduct(axis, axis)), rest = 1.0 - cosine;
	Math::Matrix4 matrix;
	if (length < 0.0001f)
		return matrix;

	axis = scaled(axis, 1 / length);
	float squares[3];
	for (int i = 0; i < 3; i++)
		squares[i] = axis.getValue(i) * axis.getValue(i);

	for (int i = 0; i < 3; i++) {
		const int j = (i + 1) % 3, k = (i + 2) % 3;
		matrix(i, i) = 1 - rest * ((double)squares[j] + squares[k]);
		const float product = axis.getValue(i) * axis.getValue(j);
		const double both = rest * product, turned = (double)sine * axis.getValue(k), part = k ? turned : (float)turned;
		matrix(j, i) = (i > j ? (float)both : both) - part;
		matrix(i, j) = (j > i ? (float)both : both) + part;
	}

	return matrix;
}

// Around one of the axes, before what the matrix already does. Only the sine is rounded.
static void turnMatrix(Math::Matrix4 &matrix, int axis, float degrees) {
	const float angle = degrees * (double)(float)(M_PI / 180), sine = sin((double)angle);
	const double cosine = cos((double)angle);
	const int cols[] = { (axis + 1) % 3, (axis + 2) % 3 };
	const Math::Vector3d a = getColumn(matrix, cols[0]), b = getColumn(matrix, cols[1]);
	Math::Vector3d first = scaled(a, cosine) + scaled(b, sine);
	first.x() = a.x() * cosine + (double)b.x() * sine;
	setColumn(matrix, cols[0], first);
	setColumn(matrix, cols[1], scaled(b, cosine) + scaled(-a, sine));
}

// The matrix keeps its scale, and also the tiny angles the rounding left between its axes.
// Without rotations it keeps its own one, and only the larger of these angles.
static void setMatrixRotation(Math::Matrix4 &matrix, const Math::Matrix4 *newRotation, const Math::Vector3d *angles = nullptr) {
	Math::Vector3d axes[3], scale;
	if (!decomposeMatrix(matrix, axes, scale))
		return;

	auto getShear = [&](const Math::Vector3d &a, const Math::Vector3d &b, float size) {
		Math::Matrix4 shear;
		bool isTiny = !newRotation && !angles;
		for (int col = 0; col < 3; col++) {
			Math::Vector3d column = scaled(scaled(a, b.getValue(col)), size);
			for (int row = 0; row < 3; row++)
				isTiny &= fabsf(column.getValue(row)) < 0.0001f;
			column.setValue(col, column.getValue(col) + 1);
			setColumn(shear, col, column);
		}

		return isTiny ? Math::Matrix4() : shear;
	};

	Math::Matrix4 result = getShear(axes[0], axes[1], matrixDotProduct(getColumn(matrix, 1), axes[0]) / scale.y());
	const Math::Vector3d last = getColumn(matrix, 2);
	const double second = matrixDotProduct(last, axes[1]);
	const float first = matrixDotProduct(last, axes[0]);
	const float size = sqrt(second * (float)second + (double)first * first) / scale.z();
	if (size != 0) {
		const float length = (double)scale.z() * size;
		result = multiplied(getShear(scaled(scaled(axes[0], first) + scaled(axes[1], (float)second), 1.0 / length), axes[2], size), result);
	}

	if (newRotation) {
		result = multiplied(result, *newRotation);
	} else if (angles) {
		for (int i = 2; i >= 0; i--)
			turnMatrix(result, i, angles->getValue(i));
	} else {
		Math::Matrix4 rotation;
		for (int i = 0; i < 3; i++)
			setColumn(rotation, i, axes[i]);
		result = multiplied(result, rotation);
	}

	for (int i = 0; i < 3; i++)
		setColumn(matrix, i, scaled(getColumn(result, i), scale.getValue(i)));
}

// First around the X axis, then Y, then Z
static Math::Matrix4 rotationFromAngles(const Math::Vector3d &angles) {
	Math::Matrix4 result;
	for (int i = 2; i >= 0; i--)
		turnMatrix(result, i, angles.getValue(i));
	return result;
}

static float toDegrees(float radians) {
	return radians * (double)(float)(180 / M_PI);
}

static Math::Vector3d getRotationAngles(const Math::Matrix4 &m) {
	const double y = -asin(CLIP<double>(m(2, 0), -1, 1));
	if (fabs(cos(y)) < 0.0001f)	// X and Z turn around the same axis
		return Math::Vector3d(toDegrees(atan2((double)m(0, 1), (double)m(1, 1))), toDegrees(y), 0);
	return Math::Vector3d(toDegrees(atan2((double)m(2, 1), (double)m(2, 2))), toDegrees(y), toDegrees(atan2((double)m(1, 0), (double)m(0, 0))));
}

// Director returns both the axis and the angle negated
float LingoValues::getAxisAngle(const Math::Matrix4 &matrix, Math::Vector3d &axis) {
	const Math::Matrix4 m = getMatrixRotation(matrix);
	const float cosine = ((double)m(2, 2) + m(1, 1) + m(0, 0) - 1) * 0.5, angle = acos(CLIP<double>(cosine, -1, 1));
	axis = Math::Vector3d(m(1, 2) - m(2, 1), m(2, 0) - m(0, 2), m(0, 1) - m(1, 0));

	if (matrixDotProduct(axis, axis) >= 0.0001f) {
		axis = scaled(axis, 1.0 / (float)sqrt(matrixDotProduct(axis, axis)));
	} else if (angle > 1) {
		// Half a turn, the signs are tried
		for (int i = 0; i < 3; i++)
			axis.setValue(i, sqrt(MAX((m(i, i) + 1.0) * 0.5, 0.0)));

		for (int i = 0; i < 3; i++) {
			const Math::Vector3d diff = transformed(m, axis) - axis;
			if (matrixDotProduct(diff, diff) < 0.0001f)
				break;

			axis.setValue(1 + i % 2, -axis.getValue(1 + i % 2));
		}
	} else {
		axis = Math::Vector3d(1, 0, 0);
	}

	return toDegrees(-angle);
}

TransformObject::TransformObject(const Math::Matrix4 &matrix) : ValueObject("transform"), _value(matrix), _matrix(&_value) {
}

TransformObject::TransformObject(Math::Matrix4 *matrix, const Datum &owner) : ValueObject("transform"), _matrix(matrix) {
	_owner = owner;
}

TransformObject::TransformObject(const TransformObject &src) : ValueObject(src), _value(src.matrix()), _matrix(&_value) {
}

Common::String TransformObject::asString() {
	Common::String result("transform(");
	for (int col = 0; col < 4; col++) {
		if (col)
			result += ", ";
		result += Common::String::format("%.5f,%.5f,%.5f,%.5f",
			matrix()(0, col), matrix()(1, col), matrix()(2, col), matrix()(3, col));
	}

	return result + ")";
}

static const char *const transformProps[] = {
	"position", "rotation", "scale", "axisAngle", "xAxis", "yAxis", "zAxis", nullptr
};

bool TransformObject::hasProp(const Common::String &propName) {
	for (const char *const *prop = transformProps; *prop; prop++)
		if (propName.equalsIgnoreCase(*prop))
			return true;
	return false;
}

Datum TransformObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("position"))
		return Datum(new VectorObject(getColumn(matrix(), 3)));
	if (propName.equalsIgnoreCase("scale"))
		return Datum(new VectorObject(LingoValues::getMatrixScale(matrix())));

	if (propName.equalsIgnoreCase("axisAngle")) {
		Math::Vector3d axis;
		const float angle = LingoValues::getAxisAngle(matrix(), axis);
		Datum result;
		result.type = ARRAY;
		result.u.farr = new FArray;
		result.u.farr->arr.push_back(Datum(new VectorObject(axis)));
		result.u.farr->arr.push_back(Datum((double)angle));
		return result;
	}

	Math::Matrix4 rotation = getMatrixRotation(matrix());
	if (propName.equalsIgnoreCase("rotation"))
		return Datum(new VectorObject(getRotationAngles(rotation)));

	return Datum(new VectorObject(normalized(getColumn(matrix(), tolower(propName[0]) - 'x'))));
}

Datum TransformObject::getPropRef(const Common::String &propName) {
	Datum d = getProp(propName);
	if (d.type == OBJECT)
		static_cast<VectorObject *>(d.u.obj)->setOwner(Datum(this), propName);
	return d;
}

void TransformObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("axisAngle")) {
		const VectorObject *axis = nullptr;
		if (value.type == ARRAY && value.u.farr->arr.size() == 2 && isNumber(value.u.farr->arr[1]))
			axis = LingoValues::toVector(value.u.farr->arr[0]);
		if (axis)
			LingoValues::setRotation(matrix(), axis->_vector, value.u.farr->arr[1].asFloat());
		else
			g_lingo->lingoError("transform: List of a vector and an angle expected");

		return;
	}

	if (propName.hasSuffixIgnoreCase("Axis")) {
		g_lingo->lingoError("transform: Access not supported");
		return;
	}

	const VectorObject *vector = LingoValues::toVector(value);
	if (!vector)
		g_lingo->lingoError("transform: Vector expected");
	else if (propName.equalsIgnoreCase("position"))
		setColumn(matrix(), 3, vector->_vector);
	else if (propName.equalsIgnoreCase("rotation"))
		setMatrixRotation(matrix(), nullptr, &vector->_vector);
	else if (propName.equalsIgnoreCase("scale"))
		setMatrixScale(matrix(), vector->_vector);
}

bool TransformObject::equals(const AbstractObject *obj) const {
	const TransformObject *other = dynamic_cast<const TransformObject *>(obj);
	return other && other->matrix() == matrix();
}

bool TransformObject::binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) {
	result = Datum(0);
	if (op != '*')
		return true;

	const TransformObject *t1 = LingoValues::toTransform(d1);
	const TransformObject *t2 = LingoValues::toTransform(d2);
	const VectorObject *v2 = LingoValues::toVector(d2);
	if (t1 && t2) {
		result = Datum(new TransformObject(multiplied(t1->matrix(), t2->matrix())));
	} else if (t1 && v2) {
		result = Datum(new VectorObject(transformed(t1->matrix(), v2->_vector)));
	} else {
		g_lingo->lingoError("transform: Vector expected");
	}

	return true;
}

// Images

static BitmapCastMember *getBitmap(const CastMemberID &id) {
	Movie *movie = g_director->getCurrentMovie();
	CastMember *member = movie ? movie->getCastMember(id) : nullptr;
	return member && !member->_erase && member->_type == kCastBitmap ? static_cast<BitmapCastMember *>(member) : nullptr;
}

ImageObject::ImageObject(int width, int height, int depth, bool hasAlpha, const CastMemberID &clut) :
		ValueObject("image"), _surface(new Graphics::Surface(), Graphics::SurfaceDeleter()), _depth(depth), _hasAlpha(hasAlpha) {
	setClut(clut);
	_surface->create(width, height, isIndexed() ? Graphics::PixelFormat::createFormatCLUT8() : Graphics::PixelFormat::createFormatRGBA32());
	fill(0, 0, width, height, isIndexed() ? 0 : 0xffffffff);
}

ImageObject::ImageObject(const Graphics::Surface &surface) :
		ValueObject("image"), _surface(new Graphics::Surface(), Graphics::SurfaceDeleter()), _depth(32), _hasAlpha(true) {
	setClut(g_director->getCurrentMovie()->_defaultPalette);
	_surface->copyFrom(surface);
}

ImageObject::ImageObject(const CastMemberID &memberID) :
		ValueObject("image"), _memberID(memberID), _surface(new Graphics::Surface(), Graphics::SurfaceDeleter()), _depth(0) {
	update();
}

ImageObject::ImageObject(Window *window) :
		ValueObject("image"), _window(window), _surface(new Graphics::Surface(), Graphics::SurfaceDeleter()), _depth(0) {
	update();
}

ImageObject::ImageObject(const ImageObject &src) : ImageObject(src, Common::Rect(src._surface->w, src._surface->h)) {
}

ImageObject::ImageObject(const ImageObject &src, const Common::Rect &rect) :
		ValueObject(src), _clut(src._clut), _surface(new Graphics::Surface(), Graphics::SurfaceDeleter()), _palette(src._palette), _depth(src._depth), _hasAlpha(src._hasAlpha) {
	_surface->copyFrom(src._surface->getSubArea(rect));
}

bool ImageObject::update() {
	if (_window.type == OBJECT) {
		Window *window = static_cast<Window *>(_window.u.obj);
		Graphics::Surface *surface = window->getSurface()->surfacePtr();
		if (surface != _surface.get())
			_surface = SurfacePtr(surface, [](Graphics::Surface *) {});	// It belongs to the window

		const int depth = surface->format.bytesPerPixel == 1 ? 8 : 32;
		const CastMemberID clut = g_director->getCurrentMovie()->getScore()->getCurrentPalette();
		if (depth != _depth || clut != _clut) {
			_depth = depth;
			setClut(clut);
			_hasAlpha = depth == 32;
		}
		return true;
	}
	if (_memberID.isNull())
		return true;

	BitmapCastMember *bitmap = getBitmap(_memberID);
	Graphics::Surface *surface = bitmap ? bitmap->getImageSurface() : nullptr;
	if (!surface) {
		_surface = SurfacePtr(new Graphics::Surface(), Graphics::SurfaceDeleter());
		return false;
	}

	if (surface != _surface.get())
		_surface = SurfacePtr(surface, [](Graphics::Surface *) {});	// It belongs to the member
	const int depth = !surface->getPixels() ? bitmap->_bitsPerPixel : surface->format.bytesPerPixel == 1 ? MIN<int>(bitmap->_bitsPerPixel, 8) : MAX<int>(bitmap->_bitsPerPixel, 16);
	if (depth != _depth || bitmap->_clut != _clut) {
		_depth = depth;
		setClut(bitmap->_clut);
	}
	_hasAlpha = depth == 32 && (bitmap->_updateFlags & BitmapCastMember::kFlagFollowAlpha);
	return true;
}

void ImageObject::setModified() {
	if (_window.type == OBJECT)
		static_cast<Window *>(_window.u.obj)->addDirtyRect(Common::Rect(_surface->w, _surface->h));
	else if (!_memberID.isNull())
		getBitmap(_memberID)->setImageModified();
}

void ImageObject::setUseAlpha(bool useAlpha) {
	_hasAlpha = useAlpha;
	if (!_memberID.isNull())
		getBitmap(_memberID)->setProp("useAlpha", Datum((int)useAlpha));
}

// All the 256 entries are there. The ones after the end repeat the others, as
// some of the images with less colors have pixels like 255 for the last one.
void ImageObject::setClut(const CastMemberID &clut) {
	static const byte blackAndWhite[] = { 255, 255, 255, 0, 0, 0 };
	_clut = clut;
	const PaletteV4 *entry = clut.isNull() ? nullptr : g_director->getPalette(clut);
	PaletteV4 smallPalette;
	if (_depth == 2 || _depth == 4) {
		// The same ones as for drawing bitmaps
		smallPalette = g_director->getSmallPalette(_depth, clut);
		entry = &smallPalette;
	}

	const byte *palette = entry ? entry->palette : g_director->getPalette();
	uint size = entry ? entry->length : g_director->getPaletteColorCount();
	if (_depth == 1 || !palette || !size) {
		palette = blackAndWhite;
		size = 2;
	}

	if (isIndexed())
		size = MIN<uint>(size, 1 << _depth);
	_palette.resize(256 * 3);
	for (uint i = 0; i < _palette.size(); i++)
		_palette[i] = palette[i % (size * 3)];
}

Graphics::Surface *ImageObject::getRGBImage() const {
	Graphics::Surface *image = _surface->convertTo(Graphics::PixelFormat::createFormatRGBA32(), _palette.data(), 256);
	if (!isIndexed() && !_hasAlpha) {
		const uint32 opaque = image->format.ARGBToColor(255, 0, 0, 0);
		for (int y = 0; y < image->h; y++)
			for (int x = 0; x < image->w; x++)
				image->setPixel(x, y, image->getPixel(x, y) | opaque);
	}

	return image;
}

static uint32 getARGB(const Graphics::PixelFormat &format, uint32 pixel) {
	byte a, r, g, b;
	format.colorToARGB(pixel, a, r, g, b);
	return a << 24 | r << 16 | g << 8 | b;
}

bool ImageObject::getPixel(int x, int y, uint32 &pixel) const {
	if (x < 0 || y < 0 || x >= _surface->w || y >= _surface->h)
		return false;

	pixel = _surface->getPixel(x, y);

	if (isIndexed()) {
		pixel &= (1 << _depth) - 1;
	} else {
		pixel = getARGB(_surface->format, pixel);
		if (_depth == 16)
			pixel &= 0xfff8f8f8;
	}

	return true;
}

bool ImageObject::setPixel(int x, int y, uint32 pixel) {
	return fill(x, y, x + 1, y + 1, pixel);
}

void ImageObject::setPixels(const byte *data, uint size, const ImageByteOrder &order) {
	const uint count = MIN<uint>(size / order.size, _surface->w * _surface->h);
	for (uint i = 0; i < count; i++, data += order.size) {
		const uint32 alpha = order.alpha < 0 ? 0xff : data[order.alpha];
		storePixel(i % _surface->w, i / _surface->w, alpha << 24 | data[order.red] << 16 | data[order.green] << 8 | data[order.blue]);
	}
	setModified();
}

bool ImageObject::fill(int left, int top, int right, int bottom, uint32 pixel) {
	left = MAX(left, 0);
	top = MAX(top, 0);
	right = MIN<int>(right, _surface->w);
	bottom = MIN<int>(bottom, _surface->h);
	if (left >= right || top >= bottom)
		return false;

	_surface->fillRect(Common::Rect(left, top, right, bottom), getSurfacePixel(pixel));
	setModified();
	return true;
}

uint32 ImageObject::getSurfacePixel(uint32 pixel) const {
	if (isIndexed()) {
		pixel &= (1 << _depth) - 1;
		return _depth == 1 && pixel ? 0xff : pixel;	// As in the members
	}
	if (_depth == 16)
		pixel = 0xff000000 | (pixel & 0xf8f8f8) | (pixel >> 5 & 0x070707);
	return _surface->format.ARGBToColor(pixel >> 24, pixel >> 16, pixel >> 8, pixel);
}

uint32 ImageObject::getColorAt(int x, int y) const {
	const uint32 pixel = _surface->getPixel(x, y);
	return isIndexed() ? getPaletteColor(pixel & ((1 << _depth) - 1)) : getARGB(_surface->format, pixel);
}

bool ImageObject::setAlpha(byte alpha) {
	// Director is content with other depths too
	for (int y = 0; _depth == 32 && y < _surface->h; y++) {
		for (int x = 0; x < _surface->w; x++) {
			const uint32 pixel = getARGB(_surface->format, _surface->getPixel(x, y));
			_surface->setPixel(x, y, _surface->format.ARGBToColor(alpha, pixel >> 16, pixel >> 8, pixel));
		}
	}

	setModified();

	return true;
}

bool ImageObject::setAlpha(const ImageObject &alpha) {
	if (_depth != 32 || alpha._depth != 8 || alpha._surface->w != _surface->w || alpha._surface->h != _surface->h)
		return false;

	for (int y = 0; y < _surface->h; y++) {
		for (int x = 0; x < _surface->w; x++) {
			const uint32 pixel = getARGB(_surface->format, _surface->getPixel(x, y));
			_surface->setPixel(x, y, _surface->format.ARGBToColor(alpha._surface->getPixel(x, y), pixel >> 16, pixel >> 8, pixel));
		}
	}

	setModified();

	return true;
}

Datum ImageObject::extractAlpha() const {
	if (_depth != 32)
		return Datum(0);

	ImageObject *result = new ImageObject(_surface->w, _surface->h, 8, false, CastMemberID(kClutGrayscale, -1));
	for (int y = 0; y < _surface->h; y++)
		for (int x = 0; x < _surface->w; x++)
			result->_surface->setPixel(x, y, getARGB(_surface->format, _surface->getPixel(x, y)) >> 24);
	return Datum(result);
}

Datum ImageObject::createMask() const {
	return _depth == 16 ? Datum(0) : Datum(new MaskObject(*this));
}

Datum ImageObject::createMatte(byte alphaThreshold) const {
	const int width = _surface->w, height = _surface->h;
	ImageObject matte(width, height, 1, false, _clut);
	if (!width || !height)
		return Datum(new MaskObject(matte));

	uint32 white = 0xffffff;
	if (isIndexed())
		getPixel(Datum(new ColorObject(0xff, 0xff, 0xff)), white);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			const uint32 color = getColorAt(x, y);
			const bool isWhite = isIndexed() ? (_surface->getPixel(x, y) & ((1 << _depth) - 1)) == white : (color & 0xffffff) == white;
			matte.storePixel(x, y, !isWhite && (!_hasAlpha || color >> 24 >= alphaThreshold));
		}
	}

	Graphics::FloodFill outside(matte._surface.get(), 0, 0, true);
	for (int y = 0; y < height; y++) {
		outside.addSeed(0, y);
		outside.addSeed(width - 1, y);
	}

	for (int x = 0; x < width; x++) {
		outside.addSeed(x, 0);
		outside.addSeed(x, height - 1);
	}

	outside.fillMask();
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
			matte.storePixel(x, y, !outside.getMask()->getPixel(x, y));

	return Datum(new MaskObject(matte));
}

Datum ImageObject::trimWhiteSpace() const {
	return Datum(new ImageObject(*this, BitmapCastMember::getNonWhiteRect(*_surface)));
}

Datum ImageObject::getColor(uint32 pixel) const {
	return Datum(isIndexed() ? new ColorObject(pixel) : new ColorObject(pixel >> 16, pixel >> 8, pixel));
}

bool ImageObject::getPixel(const Datum &color, uint32 &pixel) const {
	const ColorObject *object = LingoValues::toColor(color);
	if (!object)
		return false;

	int index = object->getPaletteIndex();
	byte r, g, b;
	object->getRGB(r, g, b);

	if (isIndexed()) {
		pixel = index;

		// The last one of the nearest colors
		for (int i = 0, best = INT_MAX; index < 0 && i < 1 << _depth; i++) {
			const byte *entry = &_palette[i * 3];
			const int distance = (entry[0] - r) * (entry[0] - r) + (entry[1] - g) * (entry[1] - g) + (entry[2] - b) * (entry[2] - b);
			if (distance <= best) {
				best = distance;
				pixel = i;
			}
		}
	} else {
		if (index >= 0) {
			r = _palette[index * 3];
			g = _palette[index * 3 + 1];
			b = _palette[index * 3 + 2];
		}

		pixel = 0xff000000 | r << 16 | g << 8 | b;
	}

	return true;
}

Common::String ImageObject::asString() {
	return Common::String::format("<image:%x>", (uint)(uintptr)this);
}

bool ImageObject::hasProp(const Common::String &propName) {
	return update() && (propName.equalsIgnoreCase("width") || propName.equalsIgnoreCase("height") || propName.equalsIgnoreCase("depth") ||
		propName.equalsIgnoreCase("rect") || propName.equalsIgnoreCase("useAlpha") || propName.equalsIgnoreCase("paletteRef"));
}

Datum ImageObject::getProp(const Common::String &propName) {
	if (!update())
		return Datum();
	if (propName.equalsIgnoreCase("width"))
		return Datum(_surface->w);
	if (propName.equalsIgnoreCase("height"))
		return Datum(_surface->h);
	if (propName.equalsIgnoreCase("depth"))
		return Datum(_depth);
	if (propName.equalsIgnoreCase("rect"))
		return Datum(Common::Rect(_surface->w, _surface->h));
	if (propName.equalsIgnoreCase("useAlpha"))
		return Datum((int)_hasAlpha);
	if (propName.equalsIgnoreCase("paletteRef"))
		return getPaletteRef(_clut);

	return Datum();
}

void ImageObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (!update())
		g_lingo->lingoError("Property not found");
	else if (_depth == 32 && propName.equalsIgnoreCase("useAlpha"))
		setUseAlpha(value.asInt() != 0);
	else if (propName.equalsIgnoreCase("paletteRef"))
		setPaletteRef(value);
	else
		g_lingo->lingoError("image: Cannot set '%s'", propName.c_str());
}

void ImageObject::setPaletteRef(const Datum &value) {
	CastMemberID clut = _clut;
	if (value.isCastRef())
		clut = *value.u.cast;
	else if (value.type == SYMBOL)
		getPaletteBySymbol(*value.u.s, clut);
	if (!_memberID.isNull())
		getBitmap(_memberID)->_clut = clut;
	setClut(clut);
	setModified();
}

// Images with the same pixels and palette are equal
bool ImageObject::equals(const AbstractObject *obj) const {
	ImageObject *other = const_cast<ImageObject *>(dynamic_cast<const ImageObject *>(obj));
	if (!other || !const_cast<ImageObject *>(this)->update() || !other->update() || other->_clut != _clut || other->_depth != _depth ||
			other->_surface->w != _surface->w || other->_surface->h != _surface->h)
		return false;

	for (int y = 0; y < _surface->h; y++) {
		for (int x = 0; x < _surface->w; x++) {
			uint32 pixel = 0, otherPixel = 0;
			getPixel(x, y, pixel);
			other->getPixel(x, y, otherPixel);
			if (pixel != otherPixel)
				return false;
		}
	}

	return true;
}

Common::String MaskObject::asString() {
	return Common::String::format("<mask:%x>", (uint)(uintptr)this);
}

// In Director all masks are equal
bool MaskObject::equals(const AbstractObject *obj) const {
	return dynamic_cast<const MaskObject *>(obj) != nullptr;
}

namespace LingoValues {

template<typename T>
static T *toValue(const Datum &d) {
	return d.type == OBJECT && d.u.obj->getObjType() == kValueObj ? dynamic_cast<T *>(d.u.obj) : nullptr;
}

ColorObject *toColor(const Datum &d) { return toValue<ColorObject>(d); }
VectorObject *toVector(const Datum &d) { return toValue<VectorObject>(d); }
TransformObject *toTransform(const Datum &d) { return toValue<TransformObject>(d); }
DateObject *toDate(const Datum &d) { return toValue<DateObject>(d); }

ImageObject *toImage(const Datum &d) {
	ImageObject *image = toValue<ImageObject>(d);
	return image && image->update() ? image : nullptr;
}

Common::Array<Datum> popArgs(int nargs) {
	Common::Array<Datum> args(nargs);
	while (nargs--)
		args[nargs] = g_lingo->pop();
	return args;
}

void m_setProp(int nargs) {
	const Datum value = g_lingo->pop(), prop = g_lingo->pop();
	AbstractObject *object = g_lingo->_state->me.u.obj;
	if (prop.type != SYMBOL)
		g_lingo->lingoError("Symbol expected");
	else if (!object->hasProp(*prop.u.s))
		g_lingo->lingoError("Handler not found in object");
	else
		object->setProp(*prop.u.s, value);

	g_lingo->pushVoid();
}

static bool getVector(const Common::Array<Datum> &args, Math::Vector3d &vector) {
	if (args.size() == 1 && toVector(args[0])) {
		vector = toVector(args[0])->_vector;
		return true;
	}

	if (args.size() == 3 && isNumber(args[0]) && isNumber(args[1]) && isNumber(args[2])) {
		vector = Math::Vector3d(args[0].asFloat(), args[1].asFloat(), args[2].asFloat());
		return true;
	}

	g_lingo->lingoError("Vector expected");
	return false;
}

void setRotation(Math::Matrix4 &matrix, const Math::Vector3d &axis, float degrees) {
	const Math::Matrix4 rotation = rotationAroundAxis(axis, degrees);
	setMatrixRotation(matrix, &rotation);
}

void removeShear(Math::Matrix4 &matrix) {
	setMatrixRotation(matrix, nullptr);
}

bool getTranslation(const Common::Array<Datum> &args, Math::Matrix4 &matrix) {
	Math::Vector3d vector;
	if (!getVector(args, vector))
		return false;

	matrix = Math::Matrix4();
	setColumn(matrix, 3, vector);
	return true;
}

bool getRotation(const Common::Array<Datum> &args, Math::Matrix4 &matrix) {
	if (args.size() == 3 && toVector(args[0]) && toVector(args[1]) && isNumber(args[2])) {
		// Around an axis through a point, which stays where it is
		Math::Vector3d point = toVector(args[0])->_vector;
		matrix = rotationAroundAxis(toVector(args[1])->_vector, args[2].asFloat());

		for (int row = 0; row < 3; row++) {
			const double x = (double)matrix(row, 0) * point.x(), y = (double)matrix(row, 1) * point.y(), z = (double)matrix(row, 2) * point.z();
			const double moved = row == 0 ? y + z + x : row == 1 ? x + z + y : x + y + z;
			matrix(row, 3) = point.getValue(row) - moved;
		}

		return true;
	}

	Math::Vector3d vector;
	if (!getVector(args, vector))
		return false;

	matrix = rotationFromAngles(vector);
	return true;
}

bool getScale(const Common::Array<Datum> &args, Math::Matrix4 &matrix) {
	Math::Vector3d vector;
	if (!getVector(args, vector))
		return false;

	matrix = Math::Matrix4();
	for (int i = 0; i < 3; i++)
		matrix(i, i) = vector.getValue(i);
	return true;
}

// Methods. Those which return nothing push VOID.

template<typename T>
static T *getMe() {
	return static_cast<T *>(g_lingo->_state->me.u.obj);
}

static ImageObject *getImage() {
	ImageObject *image = getMe<ImageObject>();
	image->update();
	return image;
}

template<typename T>
static void m_duplicate(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(new T(*getMe<T>())));
}

static bool getIndex(const Datum &d, int count, int &index) {
	index = d.asInt() - 1;
	if (index >= 0 && index < count)
		return true;
	g_lingo->lingoError("Index out of range");
	return false;
}

static void m_colorHexString(int nargs) {
	byte r, g, b;
	getMe<ColorObject>()->getRGB(r, g, b);
	g_lingo->push(Datum(Common::String::format("#%02X%02X%02X", r, g, b)));
}

static void m_vectorGetAt(int nargs) {
	int index;
	Datum d = g_lingo->pop();
	g_lingo->push(getIndex(d, 3, index) ? Datum((double)getMe<VectorObject>()->_vector.getValue(index)) : Datum());
}

static void m_vectorSetAt(int nargs) {
	Datum value = g_lingo->pop();
	Datum d = g_lingo->pop();
	int index;
	if (getIndex(d, 3, index))
		getMe<VectorObject>()->set(index, value.asFloat());

	g_lingo->push(Datum(0));
}

static void m_vectorNormalize(int nargs) {
	VectorObject *me = getMe<VectorObject>();
	me->set(normalized(me->_vector));
	g_lingo->push(Datum(0));
}

static void m_vectorLength(int nargs) {
	g_lingo->push(getMe<VectorObject>()->getProp("length"));
}

static void m_vectorGetNormalized(int nargs) {
	g_lingo->push(Datum(new VectorObject(normalized(getMe<VectorObject>()->_vector))));
}

static bool popVector(Math::Vector3d &vector) {
	Common::Array<Datum> args = popArgs(1);
	if (getVector(args, vector))
		return true;
	g_lingo->pushVoid();
	return false;
}

static void m_vectorDot(int nargs) {
	Math::Vector3d v;
	if (popVector(v))
		g_lingo->push(Datum((double)(float)dotProduct(getMe<VectorObject>()->_vector, v)));
}

static void m_vectorCross(int nargs) {
	Math::Vector3d v;
	if (popVector(v))
		g_lingo->push(Datum(new VectorObject(crossProduct(getMe<VectorObject>()->_vector, v))));
}

static void m_vectorDistanceTo(int nargs) {
	Math::Vector3d v;
	if (popVector(v))
		g_lingo->push(Datum((double)(getMe<VectorObject>()->_vector - v).getMagnitude()));
}

static void m_vectorAngleBetween(int nargs) {
	Math::Vector3d v;
	if (!popVector(v))
		return;

	const Math::Vector3d &me = getMe<VectorObject>()->_vector;
	const float sine = crossProduct(me, v).getMagnitude(), cosine = dotProduct(me, v);
	g_lingo->push(Datum(sine == 0 && cosine == 0 ? 90.0 : (double)Math::rad2deg(atan2f(sine, cosine))));	// One of them has no length
}

static void m_transformGetAt(int nargs) {
	int index;
	Datum d = g_lingo->pop();
	g_lingo->push(getIndex(d, 16, index) ? Datum((double)getMe<TransformObject>()->matrix()(index % 4, index / 4)) : Datum());
}

static void m_transformSetAt(int nargs) {
	Datum value = g_lingo->pop();
	Datum d = g_lingo->pop();
	int index;
	if (getIndex(d, 16, index))
		getMe<TransformObject>()->matrix()(index % 4, index / 4) = value.asFloat();

	g_lingo->push(Datum(0));
}

static void m_transformIdentity(int nargs) {
	getMe<TransformObject>()->matrix() = Math::Matrix4();
	g_lingo->push(Datum(1));
}

static void m_transformInvert(int nargs) {
	invertMatrix(getMe<TransformObject>()->matrix());
	g_lingo->push(Datum(0));
}

static void m_transformInverse(int nargs) {
	Math::Matrix4 matrix = getMe<TransformObject>()->matrix();
	const Math::Vector3d back = -getColumn(matrix, 3);
	invertMatrix(matrix);
	// Unlike in invert(), the sum for x is only rounded at the end
	const float x = matrix(0, 0) * back.x(), y = matrix(0, 1) * back.y(), z = matrix(0, 2) * back.z();
	matrix(0, 3) = (double)x + y + z;
	g_lingo->push(Datum(new TransformObject(matrix)));
}

typedef bool (*GetMatrixFunc)(const Common::Array<Datum> &args, Math::Matrix4 &matrix);

static bool getOtherTransform(const Common::Array<Datum> &args, Math::Matrix4 &matrix) {
	TransformObject *other = args.empty() ? nullptr : toTransform(args[0]);
	if (!other) {
		g_lingo->lingoError("Transform expected");
		return false;
	}
	matrix = other->matrix();
	return true;
}

// In the space of the parent, which moves the position, too
template<GetMatrixFunc func>
static void m_transformApply(int nargs) {
	Math::Matrix4 &me = getMe<TransformObject>()->matrix(), matrix;
	if (func(popArgs(nargs), matrix))
		me = multiplied(matrix, me);
	g_lingo->push(func == getScale ? Datum() : Datum(1));
}

// In the space of the object itself
template<GetMatrixFunc func>
static void m_transformPreApply(int nargs) {
	Math::Matrix4 &me = getMe<TransformObject>()->matrix(), matrix;
	if (func(popArgs(nargs), matrix))
		me = multiplied(me, matrix);
	g_lingo->push(func == getScale ? Datum() : Datum(1));
}

static void m_transformPreTranslate(int nargs) {
	Math::Matrix4 &me = getMe<TransformObject>()->matrix(), matrix;
	if (getTranslation(popArgs(nargs), matrix)) {
		// The sum for x is only rounded at the end
		const double x = (double)me(0, 0) * matrix(0, 3), y = (double)me(0, 1) * matrix(1, 3);
		const float z = me(0, 2) * matrix(2, 3), sum = x + y + z + me(0, 3);
		me = multiplied(me, matrix);
		me(0, 3) = sum;
	}

	g_lingo->push(Datum(1));
}

// The three angles are applied one after the other, each time everything is rounded
template<bool isOwnSpace>
static void m_transformRotate(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Math::Matrix4 &me = getMe<TransformObject>()->matrix(), matrix;
	g_lingo->push(Datum(0));
	if (args.size() == 3 && toVector(args[0])) {
		if (getRotation(args, matrix))
			me = isOwnSpace ? multiplied(me, matrix) : multiplied(matrix, me);
		return;
	}

	Math::Vector3d angles;
	if (!getVector(args, angles))
		return;

	for (int i = 0; i < 3; i++) {
		const int axis = isOwnSpace ? 2 - i : i, a = (axis + 1) % 3, b = (axis + 2) % 3;
		const float angle = angles.getValue(axis) * (double)(float)(M_PI / 180);
		matrix = Math::Matrix4();
		matrix(a, a) = matrix(b, b) = cos((double)angle);
		matrix(b, a) = sin((double)angle);
		matrix(a, b) = -matrix(b, a);

		if (isOwnSpace) {
			me = multiplied(me, matrix);
			continue;
		}

		const Math::Matrix4 old = me;
		for (int col = 0; col < 4; col++) {
			Math::Vector3d column = transformed(matrix, getColumn(old, col));
			if (i == 0 && col == 0)
				column = getColumn(multiplied(matrix, old), 0);
			setColumn(me, col, column);
		}
	}
}

// The result has no scale
static bool interpolate(const Common::Array<Datum> &args, Math::Matrix4 &result) {
	const Math::Matrix4 &me = getMe<TransformObject>()->matrix();
	Math::Matrix4 other;
	if (!getOtherTransform(args, other))
		return false;

	double percent = args.size() > 1 ? args[1].asFloat() : 0;
	if (percent < 0 || percent > 100) {
		g_lingo->lingoError("Value out of range");
		return false;
	}

	float t = percent / 100;
	Math::Quaternion from(getMatrixRotation(me)), to(getMatrixRotation(other));
	Math::Vector3d position = getColumn(me, 3) * (1 - t) + getColumn(other, 3) * t;
	result = from.slerpQuat(to, t).toMatrix();
	setColumn(result, 3, position);
	return true;
}

static void m_transformInterpolate(int nargs) {
	Math::Matrix4 result;
	g_lingo->push(interpolate(popArgs(nargs), result) ? Datum(new TransformObject(result)) : Datum());
}

static void m_transformInterpolateTo(int nargs) {
	Math::Matrix4 result;
	if (interpolate(popArgs(nargs), result))
		getMe<TransformObject>()->matrix() = result;
	g_lingo->push(Datum(1));
}

// The coordinates of a point or a rect, or as many numbers. They are removed from the arguments.
static bool takeCoords(Common::Array<Datum> &args, DatumType type, uint count, int *coords) {
	const bool isList = !args.empty() && args[0].type == type;
	const Common::Array<Datum> &values = isList ? args[0].u.farr->arr : args;
	if (values.size() < count)
		return false;

	for (uint i = 0; i < count; i++) {
		if (!isNumber(values[i]))
			return false;

		coords[i] = values[i].asInt();
	}

	args.erase(args.begin(), args.begin() + (isList ? 1 : count));

	return true;
}

// getPixel(x, y [, #integer])
static void m_imageGetPixel(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	const ImageObject *me = getImage();
	int coords[2];
	uint32 pixel;
	if (!takeCoords(args, POINT, 2, coords) || !me->getPixel(coords[0], coords[1], pixel))
		g_lingo->push(Datum(0));
	else if (!args.empty() && args[0].type == SYMBOL && args[0].u.s->equalsIgnoreCase("integer"))
		g_lingo->push(Datum((int)(me->getDepth() == 16 ? Graphics::PixelFormat(2, 5, 5, 5, 0, 10, 5, 0, 0).RGBToColor(pixel >> 16, pixel >> 8, pixel) : pixel)));
	else
		g_lingo->push(me->getColor(pixel));
}

// setPixel(x, y, color or number)
static void m_imageSetPixel(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	ImageObject *me = getImage();
	int coords[2];
	uint32 pixel;
	bool isSet = false;
	if (takeCoords(args, POINT, 2, coords) && !args.empty()) {
		uint32 old;
		if (me->getPixel(args[0], pixel) && me->getPixel(coords[0], coords[1], old))
			isSet = me->setPixel(coords[0], coords[1], me->isIndexed() ? pixel : (pixel & 0xffffff) | (old & 0xff000000));	// Colors keep the alpha
		else if (isNumber(args[0]))
			isSet = me->setPixel(coords[0], coords[1], me->getDepth() == 16 ?
				getARGB(Graphics::PixelFormat(2, 5, 5, 5, 0, 10, 5, 0, 0), args[0].asInt()) : (uint32)args[0].asInt());
	}

	g_lingo->push(Datum((int)isSet));
}

static const ImageByteOrder *getByteOrder(const Datum &d) {
	static const ImageByteOrder orders[] = {
		{ "rgb888", 3, 0, 1, 2, -1 },
		{ "bgr888", 3, 2, 1, 0, -1 },
		{ "argb8888", 4, 1, 2, 3, 0 },
		{ "bgra8888", 4, 2, 1, 0, 3 }
	};

	if (d.type == SYMBOL) {
		for (auto &order : orders)
			if (d.u.s->equalsIgnoreCase(order.name))
				return &order;
	}

	g_lingo->lingoError(d.type == SYMBOL ? "Invalid parameter" : "Symbol expected");

	return nullptr;
}

// getPixels(order), a byte array
static void m_imageGetPixels(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs != 1) {
		g_lingo->lingoError("One parameter expected");
		return;
	}

	const ImageByteOrder *order = getByteOrder(args[0]);
	if (!order)
		return;

	const ImageObject *me = getImage();
	if (me->getDepth() != 32) {
		g_lingo->push(Datum(0));
		return;
	}

	const Graphics::Surface &surface = me->getSurface();
	ByteArrayObject *pixels = new ByteArrayObject(surface.w * surface.h * order->size);
	byte *dst = pixels->_data.data();
	for (int y = 0; y < surface.h; y++) {
		for (int x = 0; x < surface.w; x++, dst += order->size) {
			const uint32 color = me->getColorAt(x, y);
			dst[order->red] = color >> 16;
			dst[order->green] = color >> 8;
			dst[order->blue] = color;
			if (order->alpha >= 0)
				dst[order->alpha] = color >> 24;
		}
	}

	g_lingo->push(Datum(pixels));
}

// setPixels(byte array, order)
static void m_imageSetPixels(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	if (nargs != 2) {
		g_lingo->lingoError("Two parameters expected");
		return;
	}

	if (const ByteArrayObject *pixels = LingoByteArray::toByteArray(args[0])) {
		const ImageByteOrder *order = getByteOrder(args[1]);
		if (!order)
			return;
		if (getImage()->getDepth() == 32)
			getImage()->setPixels(pixels->_data.data(), pixels->_data.size(), *order);
	}

	g_lingo->push(Datum(0));
}

static int roundToInt(const Datum &d) {
	return d.type == FLOAT ? (int)floor(d.asFloat() + 0.5) : d.asInt();
}

// The coordinates of a rect, two points or four numbers. They are removed from the arguments.
static bool takeRect(Common::Array<Datum> &args, int *coords) {
	const char *error = nullptr;
	Common::Array<Datum> values = args;
	if (args.empty()) {
		error = "Two parameters expected";
	} else if (args[0].type == RECT) {
		values = args[0].u.farr->arr;
		args.remove_at(0);
	} else if (args[0].type == POINT) {
		if (args.size() > 1 && args[1].type == POINT) {
			values = args[0].u.farr->arr;
			values.push_back(args[1].u.farr->arr);
			args.erase(args.begin(), args.begin() + 2);
		} else {
			error = "Point expected";
		}
	} else if (args.size() < 4) {
		error = args.size() == 3 ? "Wrong number of parameters" : "Three parameters expected";
	} else {
		args.erase(args.begin(), args.begin() + 4);
	}

	for (int i = 0; i < 4 && !error; i++) {
		if (isNumber(values[i]))
			coords[i] = CLIP<int>(roundToInt(values[i]), INT16_MIN, INT16_MAX);
		else
			error = "Integer expected";
	}

	if (error)
		g_lingo->lingoError("image: %s", error);

	return !error;
}

struct ImageShapeOptions {
	ImageShapeType type;
	int lineSize;
	uint32 color;
	uint32 borderColor;
};

// Anything but a color is ignored
static void getShapeOptions(const ImageObject *image, const Common::Array<Datum> &args, ImageShapeOptions &options) {
	image->getPixel(Datum(new ColorObject(255, 255, 255)), options.color);
	options.borderColor = options.color;
	if (args.empty())
		return;

	image->getPixel(args[0], options.color);
	const Datum &props = args[args.size() > 1 ? 1 : 0];
	if (props.type != PARRAY)
		return;

	for (const PCell &it : props.u.parr->arr) {
		if (it.p.type != SYMBOL)
			continue;

		const Common::String &name = *it.p.u.s;
		if (name.equalsIgnoreCase("color")) {
			image->getPixel(it.v, options.color);
		} else if (name.equalsIgnoreCase("bgColor")) {
			image->getPixel(it.v, options.borderColor);
		} else if (name.equalsIgnoreCase("lineSize")) {
			options.lineSize = it.v.asInt();
		} else if (name.equalsIgnoreCase("shapeType") && it.v.type == SYMBOL) {
			static const char *const types[] = { "rect", "roundRect", "oval", "line" };
			for (int i = 0; i < ARRAYSIZE(types); i++)
				if (it.v.u.s->equalsIgnoreCase(types[i]))
					options.type = (ImageShapeType)i;
		}
	}
}

// crop(rect)
static void m_imageCrop(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	const ImageObject *me = getImage();
	int coords[4];
	if (!takeRect(args, coords)) {
		g_lingo->pushVoid();
		return;
	}

	const int left = MAX(coords[0], 0), top = MAX(coords[1], 0);
	const int right = MIN<int>(coords[2], me->getSurface().w), bottom = MIN<int>(coords[3], me->getSurface().h);
	g_lingo->push(Datum(new ImageObject(*me, left < right && top < bottom ? Common::Rect(left, top, right, bottom) : Common::Rect())));
}

// draw(rect [, color] [, property list])
static void m_imageDraw(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	ImageObject *me = getImage();
	int coords[4];
	if (!takeRect(args, coords)) {
		g_lingo->pushVoid();
		return;
	}

	ImageShapeOptions options = { kImageShapeLine, 1, 0, 0 };
	getShapeOptions(me, args, options);
	if (coords[1] > coords[3]) {
		SWAP(coords[0], coords[2]);
		SWAP(coords[1], coords[3]);
	}

	if (options.type == kImageShapeLine) {
		if (coords[1] == coords[3] && coords[0] != coords[2])
			coords[3] += options.lineSize;
		else if (coords[0] == coords[2] && coords[1] != coords[3])
			coords[2] += options.lineSize;

		me->drawLine(coords, options.lineSize, options.color);
	} else if (options.lineSize > 0) {
		me->drawShape(options.type, coords, options.lineSize, options.color, nullptr);
	}

	g_lingo->push(Datum(1));
}

// floodFill(point, color)
static void m_imageFloodFill(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	ImageObject *me = getImage();
	int coords[2];
	const uint count = !args.empty() && args[0].type == POINT ? 2 : 3;
	if (args.size() < count || !takeCoords(args, POINT, 2, coords)) {
		g_lingo->lingoError(args.empty() ? "image: Two parameters expected" : "image: Three parameters expected");
		g_lingo->pushVoid();
		return;
	}

	uint32 pixel;
	if (!me->getPixel(args[0], pixel))	// Numbers are indexes here
		me->getPixel(Datum(new ColorObject((byte)args[0].asInt())), pixel);
	if (me->getDepth() == 16)	// Director uses the low bits of the color as they are
		pixel = getARGB(Graphics::PixelFormat(2, 5, 5, 5, 0, 10, 5, 0, 0), pixel & 0x7fff);
	me->floodFill(coords[0], coords[1], pixel);
	g_lingo->push(Datum(1));
}

// fill(rect [, color] [, property list]), D8.5+: fill(point, color)
static void m_imageFill(int nargs) {
	if (g_director->getVersion() >= 850 && nargs > 0 && g_lingo->peek(nargs - 1).type == POINT && (nargs == 1 || g_lingo->peek(nargs - 2).type != POINT)) {
		m_imageFloodFill(nargs);
		return;
	}

	Common::Array<Datum> args = popArgs(nargs);
	ImageObject *me = getImage();
	int coords[4];
	if (!takeRect(args, coords)) {
		g_lingo->pushVoid();
		return;
	}

	ImageShapeOptions options = { kImageShapeRect, 0, 0, 0 };
	getShapeOptions(me, args, options);
	bool isFilled = true;
	if (options.type == kImageShapeRect || options.type == kImageShapeLine) {
		// The border is inside of the image
		options.type = kImageShapeRect;

		coords[0] = MAX(coords[0], 0);
		coords[1] = MAX(coords[1], 0);
		coords[2] = MIN<int>(coords[2], me->getSurface().w);
		coords[3] = MIN<int>(coords[3], me->getSurface().h);
		isFilled = me->fill(coords[0], coords[1], coords[2], coords[3], options.color);
	}

	if (isFilled)
		me->drawShape(options.type, coords, options.lineSize, options.borderColor, &options.color);
	g_lingo->push(Datum((int)isFilled));
}

static int getInk(const Datum &d) {
	static const struct {
		const char *name;
		InkType ink;
	} inks[] = {
		{ "copy",					kInkTypeCopy },
		{ "transparent",			kInkTypeTransparent },
		{ "reverse",				kInkTypeReverse },
		{ "ghost",					kInkTypeGhost },
		{ "notCopy",				kInkTypeNotCopy },
		{ "notTransparent",			kInkTypeNotTrans },
		{ "notReverse",				kInkTypeNotReverse },
		{ "notGhost",				kInkTypeNotGhost },
		{ "matte",					kInkTypeMatte },
		{ "mask",					kInkTypeMask },
		{ "blend",					kInkTypeBlend },
		{ "addPin",					kInkTypeAddPin },
		{ "add",					kInkTypeAdd },
		{ "subtractPin",			kInkTypeSubPin },
		{ "backgroundTransparent",	kInkTypeBackgndTrans },
		{ "lightest",				kInkTypeLight },
		{ "subtract",				kInkTypeSub },
		{ "darkest",				kInkTypeDark },
		{ "lighten",				kInkTypeLighten },
		{ "darken",					kInkTypeDarken }
	};

	if (d.type != SYMBOL)
		return d.asInt();
	for (auto &it : inks)
		if (d.u.s->equalsIgnoreCase(it.name))
			return it.ink;

	return kInkTypeCopy;
}

// Numbers are indexes of the palette
static void getCopyColor(const ImageObject *image, const Datum &d, uint32 &color, int &index) {
	if (const ColorObject *object = toColor(d)) {
		index = object->getPaletteIndex();
		byte r, g, b;
		object->getRGB(r, g, b);
		color = 0xff000000 | r << 16 | g << 8 | b;
	} else if (isNumber(d)) {
		index = d.asInt() & 0xff;
	}

	if (index >= 0)
		color = image->getPaletteColor(index);
}

static ImageCopyOptions getCopyOptions(const ImageObject *image, const PropertyArray &props) {
	ImageCopyOptions options;
	for (const PCell &it : props) {
		if (it.p.type != SYMBOL)
			continue;

		const Common::String &name = *it.p.u.s;
		const Datum &value = it.v;
		if (name.equalsIgnoreCase("color")) {
			getCopyColor(image, value, options.foreColor, options.foreIndex);
		} else if (name.equalsIgnoreCase("bgColor")) {
			getCopyColor(image, value, options.backColor, options.backIndex);
		} else if (name.equalsIgnoreCase("ink")) {
			options.ink = getInk(value);
		} else if (name.equalsIgnoreCase("blend") || name.equalsIgnoreCase("blendLevel")) {
			const int full = name.equalsIgnoreCase("blend") ? 100 : 255;
			const int blend = roundToInt(value);
			options.blend = blend < 0 || blend > full ? 256 : (256 * blend + (full + 1) / 2) / full;
		} else if (name.equalsIgnoreCase("useFastQuads")) {
			options.useFastQuads = value.asInt() != 0;
		} else if (name.equalsIgnoreCase("dither")) {
			options.isDithered = value.asInt() != 0;
		} else if (name.equalsIgnoreCase("maskImage")) {
			const MaskObject *mask = toValue<MaskObject>(value);
			options.mask = mask ? &mask->_image : toImage(value);
		} else if (name.equalsIgnoreCase("maskOffset") && value.type == POINT) {
			options.maskOffsetX = value.u.farr->arr[0].asInt();
			options.maskOffsetY = value.u.farr->arr[1].asInt();
		}
	}

	return options;
}

// copyPixels(image, rect or list of four points, rect [, property list])
static void m_imageCopyPixels(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	if (nargs < 3) {
		g_lingo->lingoError("copyPixels: Three parameters expected");
		g_lingo->pushVoid();
		return;
	}

	ImageObject *me = getImage();
	const ImageObject *source = toImage(args[0]);
	if (!me->hasProp("rect") || !source || args[2].type != RECT) {
		g_lingo->push(Datum(0));
		return;
	}

	int srcRect[4], dstRect[4];
	for (int i = 0; i < 4; i++)
		srcRect[i] = roundToInt(args[2].u.farr->arr[i]);

	const ImageCopyOptions options = args.size() > 3 && args[3].type == PARRAY ? getCopyOptions(me, args[3].u.parr->arr) : ImageCopyOptions();
	const Datum &target = args[1];
	if (target.type == RECT) {
		for (int i = 0; i < 4; i++)
			dstRect[i] = roundToInt(target.u.farr->arr[i]);
		me->copyPixels(*source, dstRect, srcRect, options);
		g_lingo->push(Datum(1));
		return;
	}

	double quad[8];
	const bool isQuad = target.asQuad(quad);
	if (isQuad)
		me->copyPixels(*source, quad, srcRect, options);
	g_lingo->push(Datum((int)isQuad));
}

// setAlpha(number or 8-bit image)
static void m_imageSetAlpha(int nargs) {
	const Datum alpha = g_lingo->pop();
	bool isSet = false;
	if (const ImageObject *image = toImage(alpha))
		isSet = getImage()->setAlpha(*image);
	else if (isNumber(alpha))
		isSet = getImage()->setAlpha((byte)(int)floor(alpha.asFloat() + 0.5));
	g_lingo->push(Datum((int)isSet));
}

static void m_imageExtractAlpha(int nargs) {
	g_lingo->push(getImage()->extractAlpha());
}

static void m_imageDuplicate(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(new ImageObject(*getImage())));
}

static void m_imageCreateMask(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getImage()->createMask());
}

// createMatte([alpha threshold])
static void m_imageCreateMatte(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	g_lingo->push(getImage()->createMatte(nargs && isNumber(args[0]) ? (byte)roundToInt(args[0]) : 1));
}

static void m_imageTrimWhiteSpace(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getImage()->trimWhiteSpace());
}

// Masks have the methods of images, but they do nothing
static void m_maskMethod(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

static const MethodProto colorMethods[] = {
	{ "duplicate",			m_duplicate<ColorObject>,				0, 0, 700 },
	{ "hexString",			m_colorHexString,						0, 0, 700 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const MethodProto dateMethods[] = {
	{ "duplicate",			m_duplicate<DateObject>,				0, 0, 700 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const MethodProto vectorMethods[] = {
	{ "angleBetween",		m_vectorAngleBetween,					1, 1, 850 },
	{ "cross",				m_vectorCross,							1, 1, 850 },
	{ "crossProduct",		m_vectorCross,							1, 1, 850 },
	{ "distanceTo",			m_vectorDistanceTo,						1, 1, 850 },
	{ "dot",				m_vectorDot,							1, 1, 850 },
	{ "dotProduct",			m_vectorDot,							1, 1, 850 },
	{ "duplicate",			m_duplicate<VectorObject>,				0, 0, 850 },
	{ "getAt",				m_vectorGetAt,							1, 1, 850 },
	{ "getNormalized",		m_vectorGetNormalized,					0, 0, 850 },
	{ "length",				m_vectorLength,							0, 0, 850 },
	{ "normalize",			m_vectorNormalize,						0, 0, 850 },
	{ "perpendicularTo",	m_vectorCross,							1, 1, 850 },
	{ "setAt",				m_vectorSetAt,							2, 2, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const MethodProto transformMethods[] = {
	{ "clone",				m_duplicate<TransformObject>,			0, 1, 850 },
	{ "duplicate",			m_duplicate<TransformObject>,			0, 0, 850 },
	{ "getAt",				m_transformGetAt,						1, 1, 850 },
	{ "identity",			m_transformIdentity,					0, 0, 850 },
	{ "interpolate",		m_transformInterpolate,					2, 2, 850 },
	{ "interpolateTo",		m_transformInterpolateTo,				2, 2, 850 },
	{ "inverse",			m_transformInverse,						0, 0, 850 },
	{ "invert",				m_transformInvert,						0, 0, 850 },
	{ "multiply",			m_transformApply<getOtherTransform>,	1, 1, 850 },
	{ "preMultiply",		m_transformPreApply<getOtherTransform>,	1, 1, 850 },
	{ "preRotate",			m_transformRotate<true>,				1, 3, 850 },
	{ "preScale",			m_transformPreApply<getScale>,			1, 3, 850 },
	{ "preTranslate",		m_transformPreTranslate,				1, 3, 850 },
	{ "rotate",				m_transformRotate<false>,				1, 3, 850 },
	{ "scale",				m_transformApply<getScale>,				1, 3, 850 },
	{ "setAt",				m_transformSetAt,						2, 2, 850 },
	{ "setaProp",			m_setProp,								2, 2, 850 },
	{ "setProp",			m_setProp,								2, 2, 850 },
	{ "translate",			m_transformApply<getTranslation>,		1, 3, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const MethodProto imageMethods[] = {
	{ "applyFilter",		LingoFilter::m_imageApplyFilter,		0, -1, 1100 },
	{ "copyPixels",			m_imageCopyPixels,						0, -1, 800 },
	{ "createMask",			m_imageCreateMask,						0, -1, 800 },
	{ "createMatte",		m_imageCreateMatte,						0, -1, 800 },
	{ "crop",				m_imageCrop,							0, -1, 800 },
	{ "draw",				m_imageDraw,							0, -1, 800 },
	{ "duplicate",			m_imageDuplicate,						0, 0, 800 },
	{ "extractAlpha",		m_imageExtractAlpha,					0, 0, 800 },
	{ "fill",				m_imageFill,							0, -1, 800 },
	{ "floodFill",			m_imageFloodFill,						0, -1, 850 },
	{ "getPixel",			m_imageGetPixel,						1, 3, 800 },
	{ "getPixels",			m_imageGetPixels,						0, -1, 1150 },
	{ "setAlpha",			m_imageSetAlpha,						1, 1, 800 },
	{ "setPixel",			m_imageSetPixel,						2, 3, 800 },
	{ "setPixels",			m_imageSetPixels,						0, -1, 1150 },
	{ "trimWhiteSpace",		m_imageTrimWhiteSpace,					0, -1, 800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void initMethods() {
	ImageObject::initMethods(imageMethods);
	MethodProto maskMethods[ARRAYSIZE(imageMethods)];
	for (int i = 0; i < ARRAYSIZE(imageMethods); i++) {
		maskMethods[i] = imageMethods[i];

		if (imageMethods[i].name) {
			maskMethods[i].func = m_maskMethod;
			maskMethods[i].minArgs = 0;
			maskMethods[i].maxArgs = -1;
		}
	}

	MaskObject::initMethods(maskMethods);
	ColorObject::initMethods(colorMethods);
	DateObject::initMethods(dateMethods);
	VectorObject::initMethods(vectorMethods);
	TransformObject::initMethods(transformMethods);
}

void cleanupMethods() {
	ImageObject::cleanupMethods();
	MaskObject::cleanupMethods();
	ColorObject::cleanupMethods();
	DateObject::cleanupMethods();
	VectorObject::cleanupMethods();
	TransformObject::cleanupMethods();
}

// Builtins

static Datum makeRGB(const Common::Array<Datum> &args) {
	if (args.size() == 1 && args[0].type == STRING) {
		const char *hex = args[0].u.s->c_str();
		uint32 color = strtoul(*hex == '#' ? hex + 1 : hex, nullptr, 16);
		return Datum(new ColorObject(color >> 16, color >> 8, color));
	}

	if (args.size() != 3) {
		g_lingo->lingoError("rgb: Three parameters expected");
		return Datum();
	}
	return Datum(new ColorObject(toColorByte(args[0].asFloat()), toColorByte(args[1].asFloat()), toColorByte(args[2].asFloat())));
}

void b_rgb(int nargs) {
	g_lingo->push(makeRGB(popArgs(nargs)));
}

void b_paletteIndex(int nargs) {
	g_lingo->push(Datum(new ColorObject(toColorByte(g_lingo->pop().asFloat()))));
}

// color(#rgb, r, g, b) or color(#paletteIndex, index)
void b_color(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);

	// Since D10 the type is not needed
	if ((args[0].isNumeric() || args[0].isVoid()) && g_director->getVersion() >= 1000) {
		if (args.size() == 3) {
			g_lingo->push(makeRGB(args));
			return;
		} else if (args.size() == 1) {
			g_lingo->push(Datum(new ColorObject(toColorByte(args[0].asFloat()))));
			return;
		}
	}

	Common::String type = args[0].type == SYMBOL ? *args[0].u.s : Common::String();
	args.remove_at(0);

	if (type.equalsIgnoreCase("rgb")) {
		g_lingo->push(makeRGB(args));
	} else if (type.equalsIgnoreCase("paletteIndex") && args.size() == 1) {
		g_lingo->push(Datum(new ColorObject(toColorByte(args[0].asFloat()))));
	} else {
		g_lingo->lingoError("color: Wrong parameters");
		g_lingo->pushVoid();
	}
}

// date(year, month, day), date("20200517") or date(20200517)
void b_date(int nargs) {
	if (!nargs) {
		g_lingo->push(g_lingo->getTheDate(kTheShort));
		return;
	}

	Common::Array<Datum> args = popArgs(nargs);
	int day = 0;
	if (args.size() == 1 && (args[0].type == STRING || args[0].type == INT)) {
		// Four digits for the year and two for the others, missing ones are 1
		const Common::String text = args[0].asString();
		const int year = atoi(Common::String(text.c_str(), MIN<uint>(text.size(), 4)).c_str());
		const int month = text.size() >= 6 ? atoi(text.substr(4, 2).c_str()) : 1;
		day = makeDay(year, month, text.size() >= 8 ? atoi(text.substr(6, 2).c_str()) : 1);
	} else if (args.size() == 3) {
		for (auto &it : args) {
			if (!isNumber(it)) {
				g_lingo->lingoError("Integer expected");
				g_lingo->pushVoid();
				return;
			}
		}

		day = makeDay(args[0].asInt(), args[1].asInt(), args[2].asInt());
	} else {
		g_lingo->lingoError(args.size() == 1 ? "String expected" : "Wrong number of parameters");
		g_lingo->pushVoid();
		return;
	}

	g_lingo->push(Datum(new DateObject(day)));
}

uint32 getSystemTime() {
	TimeDate now;
	g_system->getTimeAndDate(now);
	const uint32 day = makeDay(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday) - makeDay(1970, 1, 1);
	return day * 86400 + now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec;
}

Datum getDate(uint32 time) {
	return Datum(new DateObject(makeDay(1970, 1, 1) + time / 86400, time % 86400));
}

// getPixel(member, x, y), which is always a number, also with #integer
void b_getPixel(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	CastMember *member = args[0].type == CASTREF ? g_director->getCurrentMovie()->getCastMember(*args[0].u.cast) : nullptr;
	if (!member || member->_type != kCastBitmap) {
		g_lingo->lingoError("getPixel: Handler not found in object");
		g_lingo->pushVoid();
		return;
	}

	args.remove_at(0);
	int coords[2];
	if (args[0].type == POINT || !takeCoords(args, POINT, 2, coords)) {
		g_lingo->lingoError("Integer expected");
		g_lingo->pushVoid();
		return;
	}

	member->load();
	const BitmapCastMember *bitmap = static_cast<const BitmapCastMember *>(member);
	const Graphics::Surface *surface = bitmap->_picture ? &bitmap->_picture->_surface : nullptr;

	// Director returns random values outside
	if (!surface || !surface->getPixels() || coords[0] < 0 || coords[1] < 0 || coords[0] >= surface->w || coords[1] >= surface->h) {
		g_lingo->push(Datum(0));
		return;
	}

	uint32 pixel = surface->getPixel(coords[0], coords[1]);
	if (surface->format.bytesPerPixel == 1)
		pixel &= (1 << MIN<int>(bitmap->_bitsPerPixel, 8)) - 1;
	else
		pixel = getARGB(surface->format, pixel);
	g_lingo->push(Datum((int)pixel));
}

// image(width, height, depth [, alpha depth] [, palette])
void b_image(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	const int width = args[0].asInt(), height = args[1].asInt();
	int depth = args[2].asInt();
	if (depth == 24)
		depth = 32;
	if (width < 0 || height < 0 || width > INT16_MAX || height > INT16_MAX || (depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16 && depth != 32)) {
		g_lingo->pushVoid();
		return;
	}

	bool hasAlpha = false;
	CastMemberID clut = g_director->getCurrentMovie()->_defaultPalette;
	for (uint i = 3; i < args.size(); i++) {
		if (args[i].type == INT)
			hasAlpha = args[i].u.i != 0;
		else if (args[i].isCastRef())
			clut = *args[i].u.cast;
		else if (args[i].type == SYMBOL)
			getPaletteBySymbol(*args[i].u.s, clut);
	}

	g_lingo->push(Datum(new ImageObject(width, height, depth, hasAlpha, clut)));
}

void b_vector(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	Math::Vector3d vector;
	if (nargs != 0 && nargs != 3) {
		g_lingo->lingoError("vector: Three parameters expected");
		g_lingo->pushVoid();
	} else if (nargs == 0 || getVector(args, vector)) {
		g_lingo->push(Datum(new VectorObject(vector)));
	} else {
		g_lingo->pushVoid();
	}
}

// A direction. With four numbers it is the one for these three (from 0 to 1),
// multiplied with the last one.
void b_randomVector(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	float numbers[4] = { 0, 0, 0, 1 };
	if (nargs == 0) {
		for (int i = 0; i < 3; i++)
			numbers[i] = g_director->_rnd.getRandom(65535) / 65535.0f;
	} else if (nargs != 4) {
		g_lingo->lingoError("randomVector: Four parameters expected");
		g_lingo->pushVoid();
		return;
	}

	for (int i = 0; i < nargs; i++) {
		if (args[i].type != INT && args[i].type != FLOAT) {
			g_lingo->lingoError("randomVector: Number expected");
			g_lingo->pushVoid();
			return;
		}

		numbers[i] = args[i].asFloat();
	}

	const float theta = numbers[0] * 2 * M_PI, phi = numbers[1] * 2 * M_PI, z = numbers[2] * 2, r = sqrtf(z);
	const float x = sinf(phi) * r, y = cosf(phi) * r, scale = sqrtf(2 - z) * numbers[3];
	g_lingo->push(Datum(new VectorObject(Math::Vector3d((x * cosf(theta) - y * sinf(theta)) * scale,
		(x * sinf(theta) + y * cosf(theta)) * scale, (1 - z) * numbers[3]))));
}

void b_transform(int nargs) {
	g_lingo->push(Datum(new TransformObject(Math::Matrix4())));
}

} // End of namespace LingoValues

} // End of namespace Director
