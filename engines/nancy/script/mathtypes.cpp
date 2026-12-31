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

#include "common/array.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/scummsys.h"
#include "common/util.h"

#include "engines/nancy/nancy.h"

#include "engines/nancy/script/luabind.h"
#include "engines/nancy/script/mathtypes.h"
#include "engines/nancy/script/types.h"

namespace Nancy {
namespace Script {

static const char *const kVectorType = "ND.Vector";
static const char *const kVectorHelperType = "ND.VectorHelper";
static const char *const kMatrixType = "ND.Matrix";
static const char *const kMatrixHelperType = "ND.MatrixHelper";
static const char *const kQuaternionType = "ND.Quaternion";
static const char *const kQuaternionHelperType = "ND.QuaternionHelper";

// Nancy20. A rotation, kept in single precision as the DirectX math of the
// original does
struct ScriptQuaternion {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 1.0f;
};

ScriptMatrix::ScriptMatrix() {
	for (int row = 0; row < 4; ++row) {
		for (int column = 0; column < 4; ++column) {
			m[row][column] = row == column ? 1.0 : 0.0;
		}
	}
}

// Nancy32 combines and undoes SRTs part by part
static bool combinesAsSRTs(const ScriptMatrix &a, const ScriptMatrix &b) {
	return a.isSRT && b.isSRT && g_nancy->getGameType() >= kGameTypeNancy32;
}

ScriptMatrix ScriptMatrix::makeSRT(double scaleX, double scaleY, double rotation, double x, double y) {
	ScriptMatrix matrix;
	matrix.scaleX = scaleX;
	matrix.scaleY = scaleY;
	matrix.rotation = rotation;

	const double cosine = cos(rotation);
	const double sine = sin(rotation);
	matrix.m[0][0] = scaleX * cosine;
	matrix.m[0][1] = scaleY * sine;
	matrix.m[1][0] = -scaleX * sine;
	matrix.m[1][1] = scaleY * cosine;
	matrix.m[3][0] = x;
	matrix.m[3][1] = y;
	return matrix;
}

bool ScriptMatrix::operator==(const ScriptMatrix &other) const {
	if (combinesAsSRTs(*this, other)) {
		return scaleX == other.scaleX && scaleY == other.scaleY && rotation == other.rotation &&
			m[3][0] == other.m[3][0] && m[3][1] == other.m[3][1];
	}

	for (int row = 0; row < 4; ++row) {
		for (int column = 0; column < 4; ++column) {
			if (m[row][column] != other.m[row][column]) {
				return false;
			}
		}
	}

	return true;
}

ScriptMatrix ScriptMatrix::operator*(const ScriptMatrix &other) const {
	if (combinesAsSRTs(*this, other)) {
		double x = m[3][0];
		double y = m[3][1];
		other.transformPoint(x, y);
		return makeSRT(scaleX * other.scaleX, scaleY * other.scaleY, rotation + other.rotation, x, y);
	}

	ScriptMatrix result;
	result.isSRT = false;

	for (int row = 0; row < 4; ++row) {
		for (int column = 0; column < 4; ++column) {
			double sum = 0.0;
			for (int i = 0; i < 4; ++i) {
				sum += m[row][i] * other.m[i][column];
			}

			result.m[row][column] = sum;
		}
	}

	return result;
}

// Moves a vector by a matrix; w is 1 for a place and 0 for a direction
static void transformVector(const ScriptMatrix &matrix, const double *in, double w, double *out) {
	for (int column = 0; column < 4; ++column) {
		out[column] = in[0] * matrix.m[0][column] + in[1] * matrix.m[1][column] +
					  in[2] * matrix.m[2][column] + w * matrix.m[3][column];
	}
}

void ScriptMatrix::transformPoint(double &x, double &y) const {
	const double in[3] = { x, y, 0.0 };
	double out[4];
	transformVector(*this, in, 1.0, out);

	if (out[3] != 0.0 && out[3] != 1.0) {
		out[0] /= out[3];
		out[1] /= out[3];
	}

	x = out[0];
	y = out[1];
}

bool ScriptMatrix::isTranslation() const {
	ScriptMatrix withoutOffset = *this;
	withoutOffset.m[3][0] = 0.0;
	withoutOffset.m[3][1] = 0.0;
	withoutOffset.m[3][2] = 0.0;
	return withoutOffset == ScriptMatrix();
}

ScriptRect transformRect(const ScriptRect &rect, const ScriptMatrix &matrix) {
	double left = rect.left;
	double top = rect.top;
	double right = rect.right;
	double bottom = rect.bottom;

	matrix.transformPoint(left, top);
	matrix.transformPoint(right, bottom);

	return ScriptRect((int32)left, (int32)top, (int32)right, (int32)bottom);
}

// Vector

// Up to Nancy25 a vector is a table of its components, so type() calls it a
// table and [1] to [4] read it. Nancy26 made it an object of its own.
static bool areVectorsTables() {
	return g_nancy->getGameType() < kGameTypeNancy26;
}

void pushVector(lua_State *L, const ScriptVector &vector) {
	if (!areVectorsTables()) {
		pushValue(L, kVectorType, vector);
		return;
	}

	lua_createtable(L, vector.size, 0);
	for (int i = 0; i < vector.size; ++i) {
		lua_pushnumber(L, vector.v[i]);
		lua_rawseti(L, -2, i + 1);
	}

	luaL_getmetatable(L, kVectorType);
	lua_setmetatable(L, -2);
}

static bool isVectorTable(lua_State *L, int index) {
	if (!lua_istable(L, index) || !lua_getmetatable(L, index)) {
		return false;
	}

	luaL_getmetatable(L, kVectorType);
	const bool isVector = lua_rawequal(L, -1, -2);
	lua_pop(L, 2);
	return isVector;
}

bool testVector(lua_State *L, int index, ScriptVector &vector) {
	if (!areVectorsTables()) {
		const ScriptVector *data = (const ScriptVector *)testUserData(L, index, kVectorType);
		if (data) {
			vector = *data;
		}

		return data != nullptr;
	}

	index = absoluteIndex(L, index);
	if (!isVectorTable(L, index)) {
		return false;
	}

	vector = ScriptVector();
	vector.size = 0;
	for (int i = 0; i < 4; ++i) {
		lua_rawgeti(L, index, i + 1);
		const bool isNumber = lua_isnumber(L, -1);
		if (isNumber) {
			vector.v[i] = lua_tonumber(L, -1);
			vector.size = i + 1;
		}

		lua_pop(L, 1);
		if (!isNumber) {
			break;
		}
	}

	return true;
}

static ScriptVector checkVector(lua_State *L, int index) {
	ScriptVector vector;
	if (!testVector(L, index, vector)) {
		luaL_typerror(L, index, kVectorType);
	}

	return vector;
}

// Vector:New(x, y[, z[, w]]), or Vector:New(vector or place) in Nancy20
static int vectorNew(lua_State *L) {
	ScriptVector vector;
	vector.size = lua_gettop(L) - 1;
	if (vector.size == 1) {
		// A copy of a vector, or a place made into a 2D vector
		ScriptVector other;
		if (testVector(L, 2, other)) {
			pushVector(L, other);
			return 1;
		}

		lua_getfield(L, 2, "x");
		lua_getfield(L, 2, "y");
		if (!lua_isnumber(L, -2) || !lua_isnumber(L, -1)) {
			return luaL_argerror(L, 2, "Single parameter must be a Vector, a Point or a table with x and y fields");
		}

		vector.size = 2;
		vector.v[0] = lua_tonumber(L, -2);
		vector.v[1] = lua_tonumber(L, -1);
		pushVector(L, vector);
		return 1;
	}

	if (vector.size < 2 || vector.size > 4) {
		return luaL_error(L, "Only 2D, 3D and 4D vectors are supported");
	}

	for (int i = 0; i < vector.size; ++i) {
		vector.v[i] = luaL_checknumber(L, i + 2);
	}

	pushVector(L, vector);
	return 1;
}

// The component a key stands for: a number from 1, or one of the letters of a
// place or a color. Returns -1 for anything else.
static int getVectorComponent(lua_State *L, int keyIndex) {
	if (lua_type(L, keyIndex) == LUA_TNUMBER) {
		const int component = (int)lua_tointeger(L, keyIndex) - 1;
		return component >= 0 && component < 4 ? component : -1;
	}

	if (lua_type(L, keyIndex) != LUA_TSTRING) {
		return -1;
	}

	static const char *const kNames[4][2] = { { "x", "r" }, { "y", "g" }, { "z", "b" }, { "w", "a" } };

	const char *key = lua_tostring(L, keyIndex);
	for (int i = 0; i < 4; ++i) {
		if (strcmp(key, kNames[i][0]) == 0 || strcmp(key, kNames[i][1]) == 0) {
			return i;
		}
	}

	return -1;
}

static double getVectorLength(const ScriptVector &vector) {
	double sum = 0.0;
	for (int i = 0; i < vector.size; ++i) {
		sum += vector.v[i] * vector.v[i];
	}

	return sqrt(sum);
}

static int vectorIndex(lua_State *L) {
	const ScriptVector vector = checkVector(L, 1);

	if (lua_type(L, 2) == LUA_TSTRING) {
		const char *key = lua_tostring(L, 2);
		if (strcmp(key, "len") == 0 || strcmp(key, "length") == 0) {
			lua_pushnumber(L, getVectorLength(vector));
			return 1;
		}

		if (strcmp(key, "lenSq") == 0 || strcmp(key, "lengthSq") == 0) {
			const double length = getVectorLength(vector);
			lua_pushnumber(L, length * length);
			return 1;
		}
	}

	const int component = getVectorComponent(L, 2);
	if (component >= 0) {
		if (component >= vector.size) {
			return luaL_error(L, "Vector does not have field requested");
		}

		lua_pushnumber(L, vector.v[component]);
		return 1;
	}

	return indexFunctions(L);
}

static int vectorNewIndex(lua_State *L) {
	const ScriptVector vector = checkVector(L, 1);

	const int component = getVectorComponent(L, 2);
	if (component < 0 || component >= vector.size) {
		return luaL_error(L, "Vector does not have field requested");
	}

	const double value = luaL_checknumber(L, 3);
	if (areVectorsTables()) {
		lua_pushnumber(L, value);
		lua_rawseti(L, 1, component + 1);
	} else {
		((ScriptVector *)testUserData(L, 1, kVectorType))->v[component] = value;
	}

	return 0;
}

// Nancy19 only works on two vectors of the same size. From Nancy20 on, the
// result has the size of the larger one, and what the smaller one lacks is 0.
static void checkSameSize(lua_State *L, const ScriptVector &a, const ScriptVector &b) {
	if (a.size != b.size && g_nancy->getGameType() < kGameTypeNancy20) {
		luaL_error(L, "Vector 1 has %d dimensions but vector 2 has %d dimensions", a.size, b.size);
	}
}

static double getComponent(const ScriptVector &vector, int index) {
	return index < vector.size ? vector.v[index] : 0.0;
}

static int vectorAdd(lua_State *L) {
	const ScriptVector left = checkVector(L, 1);
	const ScriptVector right = checkVector(L, 2);
	checkSameSize(L, left, right);

	ScriptVector result;
	result.size = MAX(left.size, right.size);
	for (int i = 0; i < result.size; ++i) {
		result.v[i] = getComponent(left, i) + getComponent(right, i);
	}

	pushVector(L, result);
	return 1;
}

static int vectorSubtract(lua_State *L) {
	const ScriptVector left = checkVector(L, 1);
	const ScriptVector right = checkVector(L, 2);
	checkSameSize(L, left, right);

	ScriptVector result;
	result.size = MAX(left.size, right.size);
	for (int i = 0; i < result.size; ++i) {
		result.v[i] = getComponent(left, i) - getComponent(right, i);
	}

	pushVector(L, result);
	return 1;
}

// A vector times a number, either way around, or two vectors part by part
static int vectorMultiply(lua_State *L) {
	ScriptVector left, right;
	const bool isLeftVector = testVector(L, 1, left);
	const bool isRightVector = testVector(L, 2, right);

	ScriptVector result;
	if (isLeftVector && isRightVector) {
		checkSameSize(L, left, right);
		result.size = MAX(left.size, right.size);
		for (int i = 0; i < result.size; ++i) {
			result.v[i] = getComponent(left, i) * getComponent(right, i);
		}
	} else {
		result = isLeftVector ? left : checkVector(L, 2);
		const double factor = luaL_checknumber(L, isLeftVector ? 2 : 1);
		for (int i = 0; i < result.size; ++i) {
			result.v[i] *= factor;
		}
	}

	pushVector(L, result);
	return 1;
}

static int vectorDivide(lua_State *L) {
	ScriptVector result;
	if (!testVector(L, 1, result)) {
		return luaL_error(L, "Cannot divide a scalar by a vector");
	}

	ScriptVector right;
	if (testVector(L, 2, right)) {
		checkSameSize(L, result, right);
		const ScriptVector left = result;
		result.size = MAX(left.size, right.size);
		for (int i = 0; i < result.size; ++i) {
			result.v[i] = getComponent(left, i) / getComponent(right, i);
		}
	} else {
		const double divisor = luaL_checknumber(L, 2);
		for (int i = 0; i < result.size; ++i) {
			result.v[i] /= divisor;
		}
	}

	pushVector(L, result);
	return 1;
}

static int vectorNegate(lua_State *L) {
	ScriptVector result = checkVector(L, 1);
	for (int i = 0; i < result.size; ++i) {
		result.v[i] = -result.v[i];
	}

	pushVector(L, result);
	return 1;
}

// Vectors are equal by their values: Nancy26 scene Walls_SC finds the side of
// a piece by comparing a direction with the four it knows
static int vectorEquals(lua_State *L) {
	const ScriptVector a = checkVector(L, 1);
	const ScriptVector b = checkVector(L, 2);

	bool isEqual = true;
	for (int i = 0; i < 4; ++i) {
		isEqual &= a.v[i] == b.v[i];
	}

	lua_pushboolean(L, isEqual);
	return 1;
}

static int vectorDot(lua_State *L) {
	const ScriptVector a = checkVector(L, 1);
	const ScriptVector b = checkVector(L, 2);
	checkSameSize(L, a, b);

	double sum = 0.0;
	for (int i = 0; i < MAX(a.size, b.size); ++i) {
		sum += getComponent(a, i) * getComponent(b, i);
	}

	lua_pushnumber(L, sum);
	return 1;
}

static int vectorCross(lua_State *L) {
	const ScriptVector a = checkVector(L, 1);
	const ScriptVector b = checkVector(L, 2);
	if (a.size != 3 || b.size != 3) {
		return luaL_error(L, "Both vectors must be 3D");
	}

	pushVector(L, ScriptVector(a.v[1] * b.v[2] - a.v[2] * b.v[1],
							   a.v[2] * b.v[0] - a.v[0] * b.v[2],
							   a.v[0] * b.v[1] - a.v[1] * b.v[0]));
	return 1;
}

// The vector made one unit long
static int vectorNormalize(lua_State *L) {
	ScriptVector result = checkVector(L, 1);

	const double length = getVectorLength(result);
	if (length != 0.0) {
		for (int i = 0; i < result.size; ++i) {
			result.v[i] /= length;
		}
	}

	pushVector(L, result);
	return 1;
}

// vector:Lerp(other, amount)
static int vectorLerp(lua_State *L) {
	ScriptVector result = checkVector(L, 1);
	const ScriptVector other = checkVector(L, 2);
	const double amount = luaL_checknumber(L, 3);
	checkSameSize(L, result, other);

	const ScriptVector from = result;
	result.size = MAX(from.size, other.size);
	for (int i = 0; i < result.size; ++i) {
		result.v[i] = getComponent(from, i) + (getComponent(other, i) - getComponent(from, i)) * amount;
	}

	pushVector(L, result);
	return 1;
}

// vector:Reflect(normal), the vector bounced off a surface facing that way
static int vectorReflect(lua_State *L) {
	ScriptVector result = checkVector(L, 1);
	const ScriptVector normal = checkVector(L, 2);
	checkSameSize(L, result, normal);

	double dot = 0.0;
	for (int i = 0; i < result.size; ++i) {
		dot += result.v[i] * normal.v[i];
	}

	for (int i = 0; i < result.size; ++i) {
		result.v[i] -= 2.0 * dot * normal.v[i];
	}

	pushVector(L, result);
	return 1;
}

// Moves a vector by a matrix, as a place ("coord") or as a direction ("normal")
static int pushTransformedVector(lua_State *L, const ScriptVector &vector, const ScriptMatrix &matrix, const char *kind) {
	bool isPlace;
	if (strcmp(kind, "coord") == 0) {
		isPlace = true;
	} else if (strcmp(kind, "normal") == 0) {
		isPlace = false;
	} else {
		return luaL_error(L, "Transform type must be coord or normal");
	}

	if (vector.size < 3) {
		return luaL_error(L, "Vector transform must be on a 3D or 4D vector");
	}

	ScriptVector result = vector;
	double out[4];
	transformVector(matrix, vector.v, vector.size == 4 ? vector.v[3] : (isPlace ? 1.0 : 0.0), out);

	if (vector.size == 3 && isPlace && out[3] != 0.0) {
		for (int i = 0; i < 3; ++i) {
			out[i] /= out[3];
		}
	}

	for (int i = 0; i < result.size; ++i) {
		result.v[i] = out[i];
	}

	pushVector(L, result);
	return 1;
}

// The vector at no depth, for the transforms of Nancy26
static ScriptVector getFlatVector(const ScriptVector &vector) {
	ScriptVector place = vector;
	if (place.size < 3) {
		place.v[2] = 0.0;
	}

	place.size = 3;
	return place;
}

// vector:TransformCoord(matrix) and vector:TransformNormal(matrix), Nancy26
static int vectorTransformCoord(lua_State *L) {
	return pushTransformedVector(L, getFlatVector(checkVector(L, 1)), checkMatrix(L, 2), "coord");
}

static int vectorTransformNormal(lua_State *L) {
	return pushTransformedVector(L, getFlatVector(checkVector(L, 1)), checkMatrix(L, 2), "normal");
}

// vector:Transform(kind, matrix). Nancy22 moves any vector by its x, y and z,
// with no z for a 2D one, and gives a 3D vector back.
static int vectorTransform(lua_State *L) {
	const ScriptVector vector = checkVector(L, 1);

	// Nancy26 leaves out what kind of transform it is
	if (testMatrix(L, 2)) {
		return vectorTransformCoord(L);
	}

	const char *kind = luaL_checkstring(L, 2);

	if (g_nancy->getGameType() >= kGameTypeNancy22) {
		ScriptVector place = vector;
		if (place.size < 3) {
			place.v[2] = 0.0;
		}

		place.size = 3;
		return pushTransformedVector(L, place, checkMatrix(L, 3), kind);
	}

	return pushTransformedVector(L, vector, checkMatrix(L, 3), kind);
}

static const luaL_Reg kVectorFunctions[] = {
	{ "__index", vectorIndex },
	{ "__newindex", vectorNewIndex },
	{ "__add", vectorAdd },
	{ "__sub", vectorSubtract },
	{ "__mul", vectorMultiply },
	{ "__div", vectorDivide },
	{ "__unm", vectorNegate },
	{ "__eq", vectorEquals },
	{ "Dot", vectorDot },
	{ "Cross", vectorCross },
	{ "Norm", vectorNormalize },
	{ "Normalize", vectorNormalize },
	{ "Lerp", vectorLerp },
	{ "Reflect", vectorReflect },
	{ "Transform", vectorTransform },
	{ "TransformCoord", vectorTransformCoord },
	{ "TransformNormal", vectorTransformNormal },
	{ nullptr, nullptr }
};

// Vector.origin is a new vector every time, since scripts can change vectors
static int vectorHelperIndex(lua_State *L) {
	if (lua_type(L, 2) == LUA_TSTRING && strcmp(lua_tostring(L, 2), "origin") == 0) {
		pushVector(L, ScriptVector(0.0, 0.0, 0.0));
		return 1;
	}

	return indexFunctions(L);
}

static const luaL_Reg kVectorHelperFunctions[] = {
	{ "__index", vectorHelperIndex },
	{ "New", vectorNew },
	{ nullptr, nullptr }
};

// Matrix

void pushMatrix(lua_State *L, const ScriptMatrix &matrix) {
	pushValue(L, kMatrixType, matrix);
}

ScriptMatrix *testMatrix(lua_State *L, int index) {
	return (ScriptMatrix *)testUserData(L, index, kMatrixType);
}

ScriptMatrix &checkMatrix(lua_State *L, int index) {
	return *(ScriptMatrix *)checkUserData(L, index, kMatrixType);
}

// Matrix:New(sixteen numbers, row by row). Nancy32: Matrix:New(scaleX, scaleY,
// rotation, x, y), an SRT, or Matrix:New(matrix), a copy.
static int matrixNew(lua_State *L) {
	const int numArgs = lua_gettop(L) - 1;
	if (numArgs == 5) {
		pushMatrix(L, ScriptMatrix::makeSRT(luaL_checknumber(L, 2), luaL_checknumber(L, 3),
			luaL_checknumber(L, 4), luaL_checknumber(L, 5), luaL_checknumber(L, 6)));
		return 1;
	}

	if (numArgs == 1) {
		pushMatrix(L, checkMatrix(L, 2));
		return 1;
	}

	ScriptMatrix matrix;
	matrix.isSRT = false;
	for (int i = 0; i < 16; ++i) {
		matrix.m[i / 4][i % 4] = luaL_checknumber(L, i + 2);
	}

	pushMatrix(L, matrix);
	return 1;
}

// Matrix:Translate(x, y, z). Nancy32 has no z.
static int matrixTranslate(lua_State *L) {
	ScriptMatrix matrix = ScriptMatrix::makeSRT(1.0, 1.0, 0.0, luaL_checknumber(L, 2), luaL_checknumber(L, 3));
	matrix.m[3][2] = luaL_optnumber(L, 4, 0.0);
	matrix.isSRT = matrix.m[3][2] == 0.0;
	pushMatrix(L, matrix);
	return 1;
}

// Matrix:Rotate(angle), Nancy32: a turn by the angle in radians
static int matrixRotate(lua_State *L) {
	pushMatrix(L, ScriptMatrix::makeSRT(1.0, 1.0, luaL_checknumber(L, 2), 0.0, 0.0));
	return 1;
}

// Matrix:Perspective(fovy, aspectRatio, zNear, zFar), Nancy21: the projection of a
// camera looking down the z axis, for the particles
static int matrixPerspective(lua_State *L) {
	const double fovy = luaL_checknumber(L, 2);
	const double aspectRatio = luaL_checknumber(L, 3);
	const double zNear = luaL_checknumber(L, 4);
	const double zFar = luaL_checknumber(L, 5);

	const double yScale = 1.0 / tan(fovy / 2.0);

	ScriptMatrix matrix;
	matrix.isSRT = false;
	matrix.m[0][0] = yScale / aspectRatio;
	matrix.m[1][1] = yScale;
	matrix.m[2][2] = zFar / (zFar - zNear);
	matrix.m[2][3] = 1.0;
	matrix.m[3][2] = -zNear * zFar / (zFar - zNear);
	matrix.m[3][3] = 0.0;
	pushMatrix(L, matrix);
	return 1;
}

// Matrix:Scale(x, y, z). Nancy32 has no z.
static int matrixScale(lua_State *L) {
	ScriptMatrix matrix = ScriptMatrix::makeSRT(luaL_checknumber(L, 2), luaL_checknumber(L, 3), 0.0, 0.0, 0.0);
	matrix.m[2][2] = luaL_optnumber(L, 4, 1.0);
	matrix.isSRT = matrix.m[2][2] == 1.0;
	pushMatrix(L, matrix);
	return 1;
}

// Matrix:RotateAngle(axis, angle), with the axis one of "x", "y" and "z"
// and the angle in radians
static int matrixRotateAngle(lua_State *L) {
	const char *axis = luaL_checkstring(L, 2);
	const double angle = luaL_checknumber(L, 3);
	const double sine = sin(angle);
	const double cosine = cos(angle);

	// The two axes the rotation turns into each other
	int first, second;
	if (scumm_stricmp(axis, "x") == 0) {
		first = 1;
		second = 2;
	} else if (scumm_stricmp(axis, "y") == 0) {
		first = 2;
		second = 0;
	} else if (scumm_stricmp(axis, "z") == 0) {
		first = 0;
		second = 1;
	} else {
		return luaL_error(L, "Axis must be x, y or z");
	}

	ScriptMatrix matrix;
	matrix.isSRT = false;
	matrix.m[first][first] = cosine;
	matrix.m[first][second] = sine;
	matrix.m[second][first] = -sine;
	matrix.m[second][second] = cosine;
	pushMatrix(L, matrix);
	return 1;
}

// A rotation around the vector v, which RotateAxis and RotateQuaternion both
// come down to: a multiple of v times itself, a number on the diagonal, and the
// turn, which goes in the same direction as RotateAngle
static ScriptMatrix makeRotation(const double v[3], double outer, double diagonal, double turn) {
	ScriptMatrix matrix;
	matrix.isSRT = false;
	for (int row = 0; row < 3; ++row) {
		for (int column = 0; column < 3; ++column) {
			matrix.m[row][column] = outer * v[row] * v[column];
		}

		matrix.m[row][row] += diagonal;
	}

	matrix.m[0][1] += turn * v[2];
	matrix.m[1][0] -= turn * v[2];
	matrix.m[2][0] += turn * v[1];
	matrix.m[0][2] -= turn * v[1];
	matrix.m[1][2] += turn * v[0];
	matrix.m[2][1] -= turn * v[0];
	return matrix;
}

// Matrix:RotateAxis(axis, angle), a turn by the angle in radians around a 3D vector
static int matrixRotateAxis(lua_State *L) {
	ScriptVector axis;
	if (!testVector(L, 2, axis) || axis.size != 3) {
		return luaL_argerror(L, 2, "Axis must be a 3D vector");
	}

	const double angle = luaL_checknumber(L, 3);

	const double length = getVectorLength(axis);
	double n[3];
	for (int i = 0; i < 3; ++i) {
		n[i] = length != 0.0 ? axis.v[i] / length : axis.v[i];
	}

	pushMatrix(L, makeRotation(n, 1.0 - cos(angle), cos(angle), sin(angle)));
	return 1;
}

// Matrix:RotateQuaternion(quaternion)
static int matrixRotateQuaternion(lua_State *L) {
	const ScriptQuaternion &q = *(ScriptQuaternion *)checkUserData(L, 2, kQuaternionType);

	const double v[3] = { q.x, q.y, q.z };
	const double lengthSquared = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
	pushMatrix(L, makeRotation(v, 2.0, 1.0 - 2.0 * lengthSquared, 2.0 * q.w));
	return 1;
}

// A row of the matrix, as a vector
static int matrixIndex(lua_State *L) {
	const ScriptMatrix &matrix = checkMatrix(L, 1);

	if (lua_type(L, 2) != LUA_TNUMBER) {
		return indexFunctions(L);
	}

	const int row = (int)lua_tointeger(L, 2) - 1;
	if (row < 0 || row >= 4) {
		return luaL_error(L, "Matrix does not have field %d", row + 1);
	}

	ScriptVector vector;
	vector.size = 4;
	for (int i = 0; i < 4; ++i) {
		vector.v[i] = matrix.m[row][i];
	}

	pushVector(L, vector);
	return 1;
}

static int matrixNewIndex(lua_State *L) {
	ScriptMatrix &matrix = checkMatrix(L, 1);

	const int row = luaL_checkint(L, 2) - 1;
	if (row < 0 || row >= 4) {
		return luaL_error(L, "Matrix does not have field %d", row + 1);
	}

	const ScriptVector vector = checkVector(L, 3);
	if (vector.size != 4) {
		return luaL_error(L, "Matrix rows are 4D not %dD", vector.size);
	}

	for (int i = 0; i < 4; ++i) {
		matrix.m[row][i] = vector.v[i];
	}

	matrix.isSRT = false;
	return 0;
}

static int matrixMultiply(lua_State *L) {
	pushMatrix(L, checkMatrix(L, 1) * checkMatrix(L, 2));
	return 1;
}

static int matrixEquals(lua_State *L) {
	lua_pushboolean(L, checkMatrix(L, 1) == checkMatrix(L, 2));
	return 1;
}

static int matrixTranspose(lua_State *L) {
	const ScriptMatrix &matrix = checkMatrix(L, 1);

	ScriptMatrix result;
	result.isSRT = false;
	for (int row = 0; row < 4; ++row) {
		for (int column = 0; column < 4; ++column) {
			result.m[row][column] = matrix.m[column][row];
		}
	}

	pushMatrix(L, result);
	return 1;
}

ScriptMatrix ScriptMatrix::inverse() const {
	// Nancy32 undoes the scale and the rotation, and then the translation with them
	if (combinesAsSRTs(*this, *this)) {
		ScriptMatrix result = makeSRT(1.0 / scaleX, 1.0 / scaleY, -rotation, 0.0, 0.0);
		double x = m[3][0];
		double y = m[3][1];
		result.transformPoint(x, y);
		result.m[3][0] = -x;
		result.m[3][1] = -y;
		return result;
	}

	ScriptMatrix work = *this;
	ScriptMatrix result;
	result.isSRT = false;

	for (int column = 0; column < 4; ++column) {
		// The row with the largest value in this column goes on the diagonal
		int pivot = column;
		for (int row = column + 1; row < 4; ++row) {
			if (fabs(work.m[row][column]) > fabs(work.m[pivot][column])) {
				pivot = row;
			}
		}

		if (work.m[pivot][column] == 0.0) {
			return *this;
		}

		for (int i = 0; i < 4; ++i) {
			SWAP(work.m[column][i], work.m[pivot][i]);
			SWAP(result.m[column][i], result.m[pivot][i]);
		}

		const double divisor = work.m[column][column];
		for (int i = 0; i < 4; ++i) {
			work.m[column][i] /= divisor;
			result.m[column][i] /= divisor;
		}

		for (int row = 0; row < 4; ++row) {
			if (row == column) {
				continue;
			}

			const double factor = work.m[row][column];
			for (int i = 0; i < 4; ++i) {
				work.m[row][i] -= factor * work.m[column][i];
				result.m[row][i] -= factor * result.m[column][i];
			}
		}
	}

	return result;
}

static int matrixInverse(lua_State *L) {
	pushMatrix(L, checkMatrix(L, 1).inverse());
	return 1;
}

// matrix:Transform(kind, vector)
static int matrixTransform(lua_State *L) {
	const ScriptMatrix &matrix = checkMatrix(L, 1);
	const char *kind = luaL_checkstring(L, 2);
	return pushTransformedVector(L, checkVector(L, 3), matrix, kind);
}

// What Nancy26's matrix:TransformCoord and TransformNormal take: a vector, a
// point, a table with x and y, or two numbers
static ScriptVector readTransformInput(lua_State *L, int index) {
	if (lua_isnumber(L, index)) {
		return ScriptVector(luaL_checknumber(L, index), luaL_checknumber(L, index + 1), 0.0);
	}

	ScriptVector vector;
	if (testVector(L, index, vector)) {
		return getFlatVector(vector);
	}

	double x, y;
	if (!readPointCoordinates(L, index, x, y)) {
		luaL_argerror(L, index, "Expected a Vector, a Point, a table with x and y, or two numbers");
	}

	return ScriptVector(x, y, 0.0);
}

static int matrixTransformCoord(lua_State *L) {
	return pushTransformedVector(L, readTransformInput(L, 2), checkMatrix(L, 1), "coord");
}

static int matrixTransformNormal(lua_State *L) {
	return pushTransformedVector(L, readTransformInput(L, 2), checkMatrix(L, 1), "normal");
}

static const luaL_Reg kMatrixFunctions[] = {
	{ "__index", matrixIndex },
	{ "__newindex", matrixNewIndex },
	{ "__mul", matrixMultiply },
	{ "__eq", matrixEquals },
	{ "Inverse", matrixInverse },
	{ "Transpose", matrixTranspose },
	{ "Transform", matrixTransform },
	{ "TransformCoord", matrixTransformCoord },
	{ "TransformNormal", matrixTransformNormal },
	{ nullptr, nullptr }
};

// Matrix.identity is a new matrix every time, since scripts can change matrices
static int matrixHelperIndex(lua_State *L) {
	if (lua_type(L, 2) == LUA_TSTRING && strcmp(lua_tostring(L, 2), "identity") == 0) {
		pushMatrix(L, ScriptMatrix());
		return 1;
	}

	return indexFunctions(L);
}

static const luaL_Reg kMatrixHelperFunctions[] = {
	{ "__index", matrixHelperIndex },
	{ "New", matrixNew },
	{ "Translation", matrixTranslate },
	{ "Translate", matrixTranslate },
	{ "Scaling", matrixScale },
	{ "Scale", matrixScale },
	{ "Rotate", matrixRotate },
	{ "Perspective", matrixPerspective },
	{ "RotationAngle", matrixRotateAngle },
	{ "RotateAngle", matrixRotateAngle },
	{ "RotationAxis", matrixRotateAxis },
	{ "RotateAxis", matrixRotateAxis },
	{ "RotationQuaternion", matrixRotateQuaternion },
	{ "RotateQuaternion", matrixRotateQuaternion },
	{ nullptr, nullptr }
};

// Quaternion, which the puzzles of Nancy20 blend rotations with

static void pushQuaternion(lua_State *L, const ScriptQuaternion &quaternion) {
	pushValue(L, kQuaternionType, quaternion);
}

static const ScriptQuaternion &checkQuaternion(lua_State *L, int index) {
	return *(ScriptQuaternion *)checkUserData(L, index, kQuaternionType);
}

// Quaternion:New(quaternion), a copy
static int quaternionNew(lua_State *L) {
	pushQuaternion(L, checkQuaternion(L, 2));
	return 1;
}

// Quaternion:RotateZ(angle), a turn by the angle in radians around the z axis
static int quaternionRotateZ(lua_State *L) {
	const float angle = (float)luaL_checknumber(L, 2);

	ScriptQuaternion quaternion;
	quaternion.z = sinf(angle / 2.0f);
	quaternion.w = cosf(angle / 2.0f);
	pushQuaternion(L, quaternion);
	return 1;
}

// quaternion:Slerp(other, amount), the rotation that far along the way to the
// other one, going the short way around
static int quaternionSlerp(lua_State *L) {
	const ScriptQuaternion &a = checkQuaternion(L, 1);
	const ScriptQuaternion &b = checkQuaternion(L, 2);
	float amount = (float)luaL_checknumber(L, 3);
	float rest = 1.0f - amount;

	float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
	if (dot < 0.0f) {
		amount = -amount;
		dot = -dot;
	}

	if (1.0f - dot > 0.001f) {
		const float theta = acosf(dot);
		rest = sinf(theta * rest) / sinf(theta);
		amount = sinf(theta * amount) / sinf(theta);
	}

	ScriptQuaternion result;
	result.x = rest * a.x + amount * b.x;
	result.y = rest * a.y + amount * b.y;
	result.z = rest * a.z + amount * b.z;
	result.w = rest * a.w + amount * b.w;
	pushQuaternion(L, result);
	return 1;
}

static const luaL_Reg kQuaternionFunctions[] = {
	{ "__index", indexFunctions },
	{ "Slerp", quaternionSlerp },
	{ nullptr, nullptr }
};

static const luaL_Reg kQuaternionHelperFunctions[] = {
	{ "__index", indexFunctions },
	{ "New", quaternionNew },
	{ "RotationZ", quaternionRotateZ },
	{ "RotateZ", quaternionRotateZ },
	{ nullptr, nullptr }
};

// Path, Nancy20: places to be at certain times. The scripts of Nancy22 use it
// for the car of the driving game that plays back a recorded drive, and Nancy23
// for the dot that moves along the metro map.
// Path:New{ { x, y, time }, ... } takes them in the order of their times.
// From Nancy24 on, a path holds waypoints instead: named numbers at a time,
// which Nancy25 moves the car on its map with.
// Resorting to Danger moves things along curves through the places: each
// stretch between two places is bent by two guides, which get worked out again
// whenever a place is added or taken out, and which the scripts can move.
static const char *const kPathType = "ND.Path";
static const char *const kPathHelperType = "ND.PathHelper";

typedef Common::HashMap<Common::String, double> PathFields;

struct PathPoint {
	double time = 0.0;
	PathFields fields;

	double get(const char *name) const {
		return fields.getValOrDefault(name, 0.0);
	}
};

// The two guides of the stretch from a place to the next one
struct PathGuides {
	ScriptVector first;
	ScriptVector second;
};

struct PathPoints : public Common::Array<PathPoint> {
	Common::Array<PathGuides> guides;
	bool areGuidesOutdated = true;
};

// A path object holds the places, which go away with it
static PathPoints *&getPathPoints(lua_State *L, int index) {
	return *(PathPoints **)checkUserData(L, index, kPathType);
}

static PathPoints &checkPath(lua_State *L, int index) {
	return *getPathPoints(L, index);
}

static int pathNew(lua_State *L) {
	luaL_checktype(L, 2, LUA_TTABLE);
	const uint32 numPoints = (uint32)lua_objlen(L, 2);

	PathPoints &points = **pushValue(L, kPathType, new PathPoints());
	points.resize(numPoints);
	for (uint32 i = 0; i < numPoints; ++i) {
		lua_rawgeti(L, 2, i + 1);
		lua_getfield(L, -1, "x");
		lua_getfield(L, -2, "y");
		lua_getfield(L, -3, "time");
		points[i].fields["x"] = luaL_checknumber(L, -3);
		points[i].fields["y"] = luaL_checknumber(L, -2);
		points[i].time = luaL_checknumber(L, -1);
		lua_pop(L, 4);
	}

	return 1;
}

static int pathCollect(lua_State *L) {
	PathPoints *&points = getPathPoints(L, 1);
	delete points;
	points = nullptr;
	return 0;
}

// path.count, Nancy24: how many waypoints there are; path.time: the time of the
// last one, or 0 when there is none
static int pathIndex(lua_State *L) {
	const PathPoints &points = checkPath(L, 1);
	const Common::String key = luaL_checkstring(L, 2);

	if (key == "count") {
		lua_pushinteger(L, points.size());
		return 1;
	}

	if (key == "time") {
		lua_pushnumber(L, points.empty() ? 0.0 : points.back().time);
		return 1;
	}

	return indexFunctions(L);
}

// path:AddPoint({ x, y, time }) or path:AddPoint(x, y, time), Nancy20, which
// puts the place after the ones up to its time
static int pathAddPoint(lua_State *L) {
	PathPoints &points = checkPath(L, 1);

	PathPoint point;
	double x = 0.0;
	double y = 0.0;
	if (lua_istable(L, 2)) {
		readField(L, 2, "x", x);
		readField(L, 2, "y", y);
		readField(L, 2, "time", point.time);
	} else {
		x = luaL_checknumber(L, 2);
		y = luaL_checknumber(L, 3);
		point.time = luaL_checknumber(L, 4);
	}

	point.fields["x"] = x;
	point.fields["y"] = y;

	uint index = 0;
	while (index < points.size() && points[index].time <= point.time) {
		++index;
	}

	points.insert_at(index, point);
	points.areGuidesOutdated = true;
	return 0;
}

// path:RemovePoint(index), Resorting to Danger: takes out a place, counted from 1
static int pathRemovePoint(lua_State *L) {
	PathPoints &points = checkPath(L, 1);
	const lua_Integer index = luaL_checkinteger(L, 2) - 1;
	if (index >= 0 && index < (lua_Integer)points.size()) {
		points.remove_at((uint)index);
		points.areGuidesOutdated = true;
	}

	return 0;
}

// path:AddWaypoint({ time = t, name = number, ... }), Nancy24: inserts the
// waypoint in time order, ahead of any waypoints with the same time. Like the
// original, it removes "time" from the table.
static int pathAddWaypoint(lua_State *L) {
	PathPoints &points = checkPath(L, 1);
	if (!lua_istable(L, 2)) {
		return luaL_error(L, "AddWaypoint must be fed a table as its sole parameter");
	}

	PathPoint point;
	if (!readField(L, 2, "time", point.time)) {
		return luaL_error(L, "AddWaypoint must be fed a table with a 'time' field");
	}

	lua_pushnil(L);
	lua_setfield(L, 2, "time");

	lua_pushnil(L);
	while (lua_next(L, 2)) {
		if (lua_type(L, -2) != LUA_TSTRING) {
			return luaL_error(L, "AddWaypoint only takes named numbers");
		}

		point.fields[lua_tostring(L, -2)] = luaL_checknumber(L, -1);
		lua_pop(L, 1);
	}

	uint index = 0;
	while (index < points.size() && points[index].time < point.time) {
		++index;
	}

	points.insert_at(index, point);
	return 0;
}

// path:GetInterpolants(time[, loops]), Nancy24: returns a table of the named
// numbers at the given time, linearly interpolated between the waypoints on
// either side of it. A number that only one of the two waypoints has is taken
// from that waypoint. Before the first waypoint and after the last one, their
// numbers are returned as is, unless the path loops, in which case it starts
// over after its last waypoint.
static int pathGetInterpolants(lua_State *L) {
	const PathPoints &points = checkPath(L, 1);
	double time = luaL_checknumber(L, 2);
	const bool loops = lua_toboolean(L, 3) != 0;

	PathFields result;
	if (points.size() == 1) {
		result = points[0].fields;
	} else if (points.size() > 1) {
		const double lastTime = points.back().time;
		if (loops && lastTime > 0.0 && (time >= lastTime || time < 0.0)) {
			time -= floor(time / lastTime) * lastTime;
		}

		// The first waypoint after the time
		uint next = 0;
		while (next < points.size() && points[next].time <= time) {
			++next;
		}

		if (next == 0 || next == points.size()) {
			result = points[next == 0 ? 0 : next - 1].fields;
		} else {
			const PathPoint &from = points[next - 1];
			const PathPoint &to = points[next];
			const double progress = (time - from.time) / (to.time - from.time);

			for (const auto &field : from.fields) {
				PathFields::const_iterator other = to.fields.find(field._key);
				if (other == to.fields.end()) {
					result[field._key] = field._value;
				} else {
					result[field._key] = field._value + (other->_value - field._value) * progress;
				}
			}

			for (const auto &field : to.fields) {
				if (!result.contains(field._key)) {
					result[field._key] = field._value;
				}
			}
		}
	}

	lua_createtable(L, 0, result.size());
	for (const auto &field : result) {
		lua_pushnumber(L, field._value);
		lua_setfield(L, -2, field._key.c_str());
	}

	return 1;
}

// A point between two others, the part of the way along it that is given
static ScriptVector lerpPathPosition(const ScriptVector &from, const ScriptVector &to, double progress) {
	progress = CLIP(progress, 0.0, 1.0);

	ScriptVector result;
	result.size = 2;
	result.v[0] = from.v[0] + (to.v[0] - from.v[0]) * progress;
	result.v[1] = from.v[1] + (to.v[1] - from.v[1]) * progress;
	return result;
}

static ScriptVector getPathPointPosition(const PathPoint &point) {
	ScriptVector position;
	position.size = 2;
	position.v[0] = point.get("x");
	position.v[1] = point.get("y");
	return position;
}

// The guides of each stretch come from the places around it, as if the path
// went on from its last place to its second. Paths of fewer than three places
// keep the guides they had.
static void updatePathGuides(PathPoints &points) {
	if (!points.areGuidesOutdated) {
		return;
	}

	points.areGuidesOutdated = false;
	if (points.size() < 3) {
		return;
	}

	const uint32 numSegments = points.size() - 1;
	points.guides.resize(numSegments);
	for (uint32 from = 0; from < numSegments; ++from) {
		const ScriptVector start = getPathPointPosition(points[from]);
		const ScriptVector previous = getPathPointPosition(points[(from + numSegments - 1) % numSegments]);
		const ScriptVector next = getPathPointPosition(points[(from + 1) % numSegments]);
		const ScriptVector afterNext = getPathPointPosition(points[(from + 2) % numSegments]);

		PathGuides &guides = points.guides[from];
		guides.first.size = guides.second.size = 2;
		for (uint i = 0; i < 2; ++i) {
			guides.first.v[i] = start.v[i] + (next.v[i] - previous.v[i]) / 2.0;
			guides.second.v[i] = next.v[i] - (afterNext.v[i] - start.v[i]) / 2.0;
		}
	}
}

// A curve from a place to the next one, bent by the guides in between
static ScriptVector getPathCurvePosition(PathPoints &points, uint32 from, double progress) {
	updatePathGuides(points);

	const ScriptVector start = getPathPointPosition(points[from]);
	const ScriptVector end = getPathPointPosition(points[from + 1]);
	const PathGuides &guides = points.guides[from];

	const ScriptVector a = lerpPathPosition(start, guides.first, progress);
	const ScriptVector b = lerpPathPosition(guides.first, guides.second, progress);
	const ScriptVector c = lerpPathPosition(guides.second, end, progress);
	return lerpPathPosition(lerpPathPosition(a, b, progress), lerpPathPosition(b, c, progress), progress);
}

// path:GetGuides(index), Resorting to Danger: the two guides of a stretch,
// counted from 1
static int pathGetGuides(lua_State *L) {
	PathPoints &points = checkPath(L, 1);
	updatePathGuides(points);

	const lua_Integer index = luaL_checkinteger(L, 2) - 1;
	if (index < 0 || index >= (lua_Integer)points.guides.size()) {
		return luaL_error(L, "Invalid index passed to Path:GetGuides()");
	}

	pushVector(L, points.guides[(uint)index].first);
	pushVector(L, points.guides[(uint)index].second);
	return 2;
}

// path:SetGuides(index, first, second), Resorting to Danger: moves the guides
// of a stretch; a guide that is nil stays where it is
static int pathSetGuides(lua_State *L) {
	PathPoints &points = checkPath(L, 1);
	updatePathGuides(points);

	const lua_Integer index = luaL_checkinteger(L, 2) - 1;
	if (index < 0 || index >= (lua_Integer)points.guides.size()) {
		return luaL_error(L, "Invalid index passed to Path:SetGuides()");
	}

	PathGuides &guides = points.guides[(uint)index];
	if (!lua_isnoneornil(L, 3)) {
		guides.first = checkVector(L, 3);
	}

	if (!lua_isnoneornil(L, 4)) {
		guides.second = checkVector(L, 4);
	}

	return 0;
}

// path:GetPosition(time[, straight[, loops]]): where the path is at a time, in a
// straight line between the places around it, or along a curve through them
// when it isn't straight and has three places or more. A path that loops starts
// over after its last place; one that doesn't stays at its ends.
static int pathGetPosition(lua_State *L) {
	PathPoints &points = checkPath(L, 1);
	const uint32 numPoints = points.size();
	double time = luaL_checknumber(L, 2);
	const bool isStraight = !lua_isboolean(L, 3) || lua_toboolean(L, 3);
	const bool loops = lua_isboolean(L, 4) && lua_toboolean(L, 4);

	if (numPoints == 0) {
		return luaL_error(L, "Path is empty");
	}

	ScriptVector position;
	position.size = 2;

	const double lastTime = points[numPoints - 1].time;
	const PathPoint *at = nullptr;
	if (numPoints == 1) {
		at = &points[0];
	} else if ((time > lastTime || time < 0.0) && (!loops || lastTime == 0.0)) {
		at = time > lastTime ? &points[numPoints - 1] : &points[0];
	} else if (time > lastTime || time < 0.0) {
		time -= floor(time / lastTime) * lastTime;
	}

	if (at) {
		position.v[0] = at->get("x");
		position.v[1] = at->get("y");
		pushVector(L, position);
		return 1;
	}

	uint32 next = 1;
	while (next + 1 < numPoints && time > points[next].time) {
		++next;
	}

	const PathPoint &from = points[next - 1];
	const PathPoint &to = points[next];
	const double span = to.time - from.time;
	const double progress = span != 0.0 ? (time - from.time) / span : 0.0;

	if (!isStraight && numPoints >= 3) {
		pushVector(L, getPathCurvePosition(points, next - 1, progress));
		return 1;
	}

	position.v[0] = from.get("x") + (to.get("x") - from.get("x")) * progress;
	position.v[1] = from.get("y") + (to.get("y") - from.get("y")) * progress;
	pushVector(L, position);
	return 1;
}

static const luaL_Reg kPathFunctions[] = {
	{ "__index", pathIndex },
	{ "__gc", pathCollect },
	{ "GetPosition", pathGetPosition },
	{ "AddPoint", pathAddPoint },
	{ "RemovePoint", pathRemovePoint },
	{ "GetGuides", pathGetGuides },
	{ "SetGuides", pathSetGuides },
	{ "AddWaypoint", pathAddWaypoint },
	{ "GetInterpolants", pathGetInterpolants },
	{ nullptr, nullptr }
};

static const luaL_Reg kPathHelperFunctions[] = {
	{ "__index", indexFunctions },
	{ "New", pathNew },
	{ nullptr, nullptr }
};

// A number rounded half away from zero, as Nancy32 rounds the corners of a rect
static double roundAwayFromZero(double value) {
	return value < 0.0 ? ceil(value - 0.5) : floor(value + 0.5);
}

// rect:Transform(matrix) moves all four corners. Up to Nancy21 it gives a
// rectangle around them, Nancy22 the smallest and the largest of them as two
// vectors. Nancy32 rounds them, and gives them as two points.
static int rectTransform(lua_State *L) {
	const ScriptRect &rect = checkRect(L, 1);
	const ScriptMatrix &matrix = checkMatrix(L, 2);

	const double corners[4][2] = {
		{ (double)rect.left, (double)rect.top }, { (double)rect.right, (double)rect.top },
		{ (double)rect.left, (double)rect.bottom }, { (double)rect.right, (double)rect.bottom }
	};

	// Up to Nancy21, the fractions of the rectangle are cut off
	if (g_nancy->getGameType() < kGameTypeNancy22) {
		double minimum[2] = { 1e300, 1e300 };
		double maximum[2] = { -1e300, -1e300 };
		for (const double *corner : corners) {
			double point[2] = { corner[0], corner[1] };
			matrix.transformPoint(point[0], point[1]);
			for (int i = 0; i < 2; ++i) {
				minimum[i] = MIN(minimum[i], point[i]);
				maximum[i] = MAX(maximum[i], point[i]);
			}
		}

		pushRect(L, ScriptRect((int32)minimum[0], (int32)minimum[1], (int32)maximum[0], (int32)maximum[1]));
		return 1;
	}

	if (g_nancy->getGameType() >= kGameTypeNancy32) {
		double minimum[2] = { 1e300, 1e300 };
		double maximum[2] = { -1e300, -1e300 };
		for (const double *corner : corners) {
			double point[2] = { corner[0], corner[1] };
			matrix.transformPoint(point[0], point[1]);
			for (int i = 0; i < 2; ++i) {
				minimum[i] = MIN(minimum[i], point[i]);
				maximum[i] = MAX(maximum[i], point[i]);
			}
		}

		pushPointCoordinates(L, roundAwayFromZero(minimum[0]), roundAwayFromZero(minimum[1]));
		pushPointCoordinates(L, roundAwayFromZero(maximum[0]), roundAwayFromZero(maximum[1]));
		return 2;
	}

	ScriptVector minimum(1e300, 1e300, 1e300);
	ScriptVector maximum(-1e300, -1e300, -1e300);
	for (const double *corner : corners) {
		// D3DXVec3TransformCoord, of a point at no depth
		double point[4];
		for (int i = 0; i < 4; ++i) {
			point[i] = corner[0] * matrix.m[0][i] + corner[1] * matrix.m[1][i] + matrix.m[3][i];
		}

		for (int i = 0; i < 3; ++i) {
			const double value = point[3] != 0.0 ? point[i] / point[3] : point[i];
			minimum.v[i] = MIN(minimum.v[i], value);
			maximum.v[i] = MAX(maximum.v[i], value);
		}
	}

	pushVector(L, minimum);
	pushVector(L, maximum);
	return 2;
}

// point:TransformCoord(matrix) and point:TransformNormal(matrix), Nancy32: the
// point moved by the matrix, without the offset for TransformNormal
static int pointTransformCoord(lua_State *L) {
	double x, y;
	if (!readPointCoordinates(L, 1, x, y)) {
		return luaL_typerror(L, 1, "ND.Point");
	}

	checkMatrix(L, 2).transformPoint(x, y);
	pushPointCoordinates(L, x, y);
	return 1;
}

static int pointTransformNormal(lua_State *L) {
	double x, y;
	if (!readPointCoordinates(L, 1, x, y)) {
		return luaL_typerror(L, 1, "ND.Point");
	}

	const ScriptMatrix &matrix = checkMatrix(L, 2);
	pushPointCoordinates(L, x * matrix.m[0][0] + y * matrix.m[1][0], x * matrix.m[0][1] + y * matrix.m[1][1]);
	return 1;
}

void registerMathTypes(lua_State *L) {
	registerType(L, kVectorType, kVectorFunctions);
	registerGlobal(L, "Vector", kVectorHelperType, kVectorHelperFunctions);

	registerType(L, kMatrixType, kMatrixFunctions);
	registerGlobal(L, "Matrix", kMatrixHelperType, kMatrixHelperFunctions);

	registerType(L, kQuaternionType, kQuaternionFunctions);
	registerGlobal(L, "Quaternion", kQuaternionHelperType, kQuaternionHelperFunctions);

	registerType(L, kPathType, kPathFunctions);
	registerGlobal(L, "Path", kPathHelperType, kPathHelperFunctions);

	// Rectangles and points can be moved by a matrix as well
	luaL_getmetatable(L, "ND.Rect");
	lua_pushcfunction(L, rectTransform);
	lua_setfield(L, -2, "Transform");
	lua_pop(L, 1);

	luaL_getmetatable(L, "ND.Point");
	lua_pushcfunction(L, pointTransformCoord);
	lua_setfield(L, -2, "TransformCoord");
	lua_pushcfunction(L, pointTransformNormal);
	lua_setfield(L, -2, "TransformNormal");
	lua_pop(L, 1);
}

} // End of namespace Script
} // End of namespace Nancy
