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

#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/e/euclid.h"

/**************************************************
 *
 * USED IN:
 * Nothing known, Director 4 for Windows came with it
 *
 **************************************************/

/*
-- Euclid External Factory. 13May93 SK
--Euclid
I      mNew                --Creates a new instance of the XObject
X      mDispose            --Disposes of the XObject instance
V      mDegtoRad, value    --Convert from degrees to radians
V      mRadtoDeg, value    --Convert from radians to degrees
V      mSin, value         --Computes the sine of a number
V      mCos, value         --Computes the cosine of a number
V      mTan, value         --Computes the tangent of a number
V      mCsc, value         --Computes the cosecant of a number
V      mSec, value         --Computes the secant of a number
V      mCot, value         --Computes the cotangent of a number
V      mArcTan, value      --Computes the arctangent of a number
V      mPower, base, exp   --Computes an exponential function
V      mNatExp, value      --Computes the natural exponent of a number
V      mNatLog, value      --Computes the natural logarithm of a number
 */

namespace Director {

const char *EuclidXObj::xlibName = "Euclid";
const XlibFileDesc EuclidXObj::fileNames[] = {
	{ "EUCLID", nullptr },
	{ nullptr, nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				EuclidXObj::m_new,		 0, 0,	400 },
	{ "dispose",				EuclidXObj::m_dispose,		 0, 0,	400 },
	{ "degtoRad",				EuclidXObj::m_degtoRad,		 1, 1,	400 },
	{ "radtoDeg",				EuclidXObj::m_radtoDeg,		 1, 1,	400 },
	{ "sin",				EuclidXObj::m_sin,		 1, 1,	400 },
	{ "cos",				EuclidXObj::m_cos,		 1, 1,	400 },
	{ "tan",				EuclidXObj::m_tan,		 1, 1,	400 },
	{ "csc",				EuclidXObj::m_csc,		 1, 1,	400 },
	{ "sec",				EuclidXObj::m_sec,		 1, 1,	400 },
	{ "cot",				EuclidXObj::m_cot,		 1, 1,	400 },
	{ "arcTan",				EuclidXObj::m_arcTan,		 1, 1,	400 },
	{ "power",				EuclidXObj::m_power,		 2, 2,	400 },
	{ "natExp",				EuclidXObj::m_natExp,		 1, 1,	400 },
	{ "natLog",				EuclidXObj::m_natLog,		 1, 1,	400 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

EuclidXObject::EuclidXObject(ObjectType objType) : Object<EuclidXObject>("Euclid") {
	_objType = objType;
}

void EuclidXObj::open(ObjectType type, const Common::Path &path) {
	EuclidXObject::initMethods(xlibMethods);
	EuclidXObject *xobj = new EuclidXObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void EuclidXObj::close(ObjectType type) {
	EuclidXObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void EuclidXObj::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

void EuclidXObj::m_dispose(int nargs) {
	// Nothing to free
}

static double popNumber(const char *method) {
	const Datum value = g_lingo->pop();
	if (value.type != INT && value.type != FLOAT)
		warning("EuclidXObj: The argument of %s is not a number", method);
	return value.asFloat();
}

#define EUCLID_METHOD(name, expression) \
	void EuclidXObj::m_##name(int nargs) { \
		const double value = popNumber(#name); \
		g_lingo->push(Datum((double)(expression))); \
	}

EUCLID_METHOD(degtoRad, value * M_PI / 180.0)
EUCLID_METHOD(radtoDeg, value * 180.0 / M_PI)
EUCLID_METHOD(sin, ::sin(value))
EUCLID_METHOD(cos, ::cos(value))
EUCLID_METHOD(tan, ::tan(value))
EUCLID_METHOD(csc, 1.0 / ::sin(value))
EUCLID_METHOD(sec, 1.0 / ::cos(value))
EUCLID_METHOD(cot, 1.0 / ::tan(value))
EUCLID_METHOD(arcTan, ::atan(value))
EUCLID_METHOD(natExp, ::exp(value))
EUCLID_METHOD(natLog, ::log(value))

void EuclidXObj::m_power(int nargs) {
	const double exponent = popNumber("power");
	const double base = popNumber("power");
	g_lingo->push(Datum(::pow(base, exponent)));
}

} // End of namespace Director
