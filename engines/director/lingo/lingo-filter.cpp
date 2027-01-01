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

#include "common/tokenizer.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/util.h"
#include "director/lingo/lingo-filter.h"
#include "director/lingo/lingo-matrix.h"

namespace Director {

// VOID counts as 0
static bool isNumber(const Datum &d) {
	return d.type == INT || d.type == FLOAT || d.isVoid();
}

static int roundToInt(const Datum &d) {
	return d.type == FLOAT ? (int)floor(d.asFloat() + 0.5) : d.isVoid() ? 0 : d.asInt();
}

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

static Datum makeColor(uint32 rgb) {
	return Datum(new ColorObject(rgb >> 16, rgb >> 8, rgb));
}

static bool getRGB(const Datum &d, uint32 &rgb) {
	const ColorObject *color = LingoValues::toColor(d);
	if (!color) {
		g_lingo->lingoError("Color expected");
		return false;
	}

	byte r, g, b;
	color->getRGB(r, g, b);
	rgb = r << 16 | g << 8 | b;
	return true;
}

static bool getRanged(const Datum &d, int min, int max, int &result) {
	if (!isNumber(d)) {
		g_lingo->lingoError("Integer expected");
		return false;
	}

	const int value = roundToInt(d);
	if (value < min || value > max) {
		g_lingo->lingoError("Value out of range");
		return false;
	}

	result = value;

	return true;
}

template<typename T>
static T *toObject(const Datum &d) {
	return d.type == OBJECT && d.u.obj->getObjType() == kValueObj ? dynamic_cast<T *>(d.u.obj) : nullptr;
}

template<typename T>
static T *getMe() {
	return static_cast<T *>(g_lingo->_state->me.u.obj);
}

// Colors of gradients

Common::String ColorRatioObject::asString() {
	return Common::String::format("<ColorRatio %x>", (uint)(uintptr)this);
}

bool ColorRatioObject::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("color") || propName.equalsIgnoreCase("ratio") || propName.equalsIgnoreCase("alpha");
}

Datum ColorRatioObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("color"))
		return makeColor(_rgb);
	return Datum(propName.equalsIgnoreCase("ratio") ? _ratio : _alpha);
}

void ColorRatioObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("color"))
		getRGB(value, _rgb);
	else if (propName.equalsIgnoreCase("ratio"))
		getRanged(value, 0, 255, _ratio);
	else if (propName.equalsIgnoreCase("alpha"))
		getRanged(value, 0, 255, _alpha);
	else
		g_lingo->lingoError("Property not found");
}

// Filters

enum FilterPropType {
	kFPInt,
	kFPBool,
	kFPFloat,
	kFPPercent,	// The strength, which is the property before it
	kFPColor,
	kFPSymbol,	// One of a list of names
	kFPMember,
	kFPMatrix,
	kFPColorList
};

struct FilterProp {
	const char *name;
	FilterPropType type;
	double min, max;
	double value;	// The default. For colors as RGB, for symbols the index.
	const char *const *names;
};

static const char *const componentNames[] = { "none", "red", "green", "blue", "alpha", nullptr };

static const FilterProp blurProps[] = {
	{ "blurX",				kFPInt,			0, 255,			5,			nullptr },
	{ "blurY",				kFPInt,			0, 255,			5,			nullptr },
	{ "quality",			kFPInt,			0, 15,			1,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

// The alpha has no effect, only the strength has
static const FilterProp dropShadowProps[] = {
	{ "angle",				kFPInt,			0, 360,			45,			nullptr },
	{ "alpha",				kFPInt,			0, 255,			255,		nullptr },
	{ "blurX",				kFPInt,			0, 255,			4,			nullptr },
	{ "blurY",				kFPInt,			0, 255,			4,			nullptr },
	{ "color",				kFPColor,		0, 0,			0x000000,	nullptr },
	{ "distance",			kFPInt,			-255, 255,		4,			nullptr },
	{ "quality",			kFPInt,			0, 15,			1,			nullptr },
	{ "strength",			kFPFloat,		0, 10,			1,			nullptr },
	{ "strengthPercent",	kFPPercent,		0, 1000,		0,			nullptr },
	{ "hideObject",			kFPBool,		0, 0,			0,			nullptr },
	{ "inner",				kFPBool,		0, 0,			0,			nullptr },
	{ "knockout",			kFPBool,		0, 0,			0,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

static const FilterProp glowProps[] = {
	{ "alpha",				kFPInt,			0, 255,			255,		nullptr },
	{ "blurX",				kFPInt,			0, 255,			6,			nullptr },
	{ "blurY",				kFPInt,			0, 255,			6,			nullptr },
	{ "color",				kFPColor,		0, 0,			0xff0000,	nullptr },
	{ "quality",			kFPInt,			0, 15,			1,			nullptr },
	{ "strength",			kFPFloat,		0, 10,			2,			nullptr },
	{ "strengthPercent",	kFPPercent,		0, 1000,		0,			nullptr },
	{ "inner",				kFPBool,		0, 0,			0,			nullptr },
	{ "knockout",			kFPBool,		0, 0,			0,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

// inner is 0 for outside, 1 for inside and 2 for both
static const FilterProp bevelProps[] = {
	{ "angle",				kFPInt,			0, 360,			45,			nullptr },
	{ "blurX",				kFPInt,			0, 255,			4,			nullptr },
	{ "blurY",				kFPInt,			0, 255,			4,			nullptr },
	{ "distance",			kFPInt,			-32, 32,		4,			nullptr },
	{ "highlightAlpha",		kFPInt,			0, 255,			255,		nullptr },
	{ "highlightColor",		kFPColor,		0, 0,			0xffffff,	nullptr },
	{ "quality",			kFPInt,			0, 15,			1,			nullptr },
	{ "shadowAlpha",		kFPInt,			0, 255,			255,		nullptr },
	{ "shadowColor",		kFPColor,		0, 0,			0x000000,	nullptr },
	{ "strength",			kFPFloat,		0, 10,			1,			nullptr },
	{ "strengthPercent",	kFPPercent,		0, 1000,		0,			nullptr },
	{ "inner",				kFPInt,			0, 2,			1,			nullptr },
	{ "knockout",			kFPBool,		0, 0,			0,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

static const FilterProp gradientGlowProps[] = {
	{ "angle",				kFPInt,			0, 360,			45,			nullptr },
	{ "blurX",				kFPInt,			0, 255,			4,			nullptr },
	{ "blurY",				kFPInt,			0, 255,			4,			nullptr },
	{ "distance",			kFPInt,			-32, 32,		4,			nullptr },
	{ "colorList",			kFPColorList,	0, 0,			0,			nullptr },
	{ "quality",			kFPInt,			0, 15,			1,			nullptr },
	{ "strength",			kFPFloat,		0, 10,			1,			nullptr },
	{ "strengthPercent",	kFPPercent,		0, 1000,		0,			nullptr },
	{ "inner",				kFPInt,			0, 2,			0,			nullptr },
	{ "knockout",			kFPBool,		0, 0,			0,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

static const FilterProp gradientBevelProps[] = {
	{ "angle",				kFPInt,			0, 360,			45,			nullptr },
	{ "blurX",				kFPInt,			0, 255,			4,			nullptr },
	{ "blurY",				kFPInt,			0, 255,			4,			nullptr },
	{ "distance",			kFPInt,			-32, 32,		4,			nullptr },
	{ "colorList",			kFPColorList,	0, 0,			0,			nullptr },
	{ "quality",			kFPInt,			0, 15,			1,			nullptr },
	{ "strength",			kFPFloat,		0, 10,			1,			nullptr },
	{ "strengthPercent",	kFPPercent,		0, 1000,		0,			nullptr },
	{ "inner",				kFPInt,			0, 2,			1,			nullptr },
	{ "knockout",			kFPBool,		0, 0,			0,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

static const FilterProp adjustColorProps[] = {
	{ "brightness",			kFPInt,			-100, 100,		0,			nullptr },
	{ "contrast",			kFPInt,			-100, 100,		0,			nullptr },
	{ "saturation",			kFPInt,			-100, 100,		0,			nullptr },
	{ "hue",				kFPInt,			-180, 180,		0,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

static const FilterProp convolutionProps[] = {
	{ "matrix",				kFPMatrix,		0, 0,			0,			nullptr },
	{ "divisor",			kFPFloat,		1, 255,			1,			nullptr },
	{ "bias",				kFPFloat,		-127, 127,		0,			nullptr },
	{ "color",				kFPColor,		0, 0,			0x000000,	nullptr },
	{ "alpha",				kFPInt,			0, 255,			0,			nullptr },
	{ "clamp",				kFPBool,		0, 0,			1,			nullptr },
	{ "preserveAlpha",		kFPBool,		0, 0,			1,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

// mode is 0 for wrap, 1 for clamp, 2 for ignore and 3 for color
static const FilterProp displacementProps[] = {
	{ "map",				kFPMember,		0, 0,			0,			nullptr },
	{ "mapX",				kFPInt,			INT_MIN, INT_MAX,	0,		nullptr },
	{ "mapY",				kFPInt,			INT_MIN, INT_MAX,	0,		nullptr },
	{ "componentX",			kFPSymbol,		0, 0,			0,			componentNames },
	{ "componentY",			kFPSymbol,		0, 0,			0,			componentNames },
	{ "scaleX",				kFPFloat,		-1e30, 1e30,	0,			nullptr },
	{ "scaleY",				kFPFloat,		-1e30, 1e30,	0,			nullptr },
	{ "mode",				kFPInt,			0, 3,			0,			nullptr },
	{ "color",				kFPColor,		0, 0,			0x000000,	nullptr },
	{ "alpha",				kFPInt,			0, 255,			0,			nullptr },
	{ nullptr, kFPInt, 0, 0, 0, nullptr }
};

// The names for dbgPropList() are not all properties
static const struct {
	const char *name;
	const FilterProp *props;
	const char *debugProps;
} filterTypes[] = {
	{ "BlurFilter",					blurProps,			"blurX blurY quality" },
	{ "DropShadowFilter",			dropShadowProps,	"angle alpha blurX blurY color distance quality strengthPercent strength hideObject inner knockout" },
	{ "GlowFilter",					glowProps,			"alpha blurX blurY color quality strengthPercent strength inner knockout" },
	{ "BevelFilter",				bevelProps,			"angle blurX blurY distance highlightAlpha highlightColor shadowAlpha shadowColor strengthPercent inner knockout" },
	{ "GradientGlowFilter",			gradientGlowProps,	"blurX blurY distance colorList quality strengthPercent strength inner knockout" },
	{ "GradientBevelFilter",		gradientBevelProps,	"blurX blurY distance colorList quality strengthPercent strength inner knockout" },
	{ "AdjustColorFilter",			adjustColorProps,	"brightness contrast saturation hue Matrix" },
	{ "ConvolutionMatrixFilter",	convolutionProps,	"" },	// It returns the matrix
	{ "DisplacementMapFilter",		displacementProps,	"map mapX mapY componentX componentY scaleX scaleY mode color alpha" }
};

static Datum makeArray() {
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	return list;
}

static int findFilterProp(const FilterProp *props, const Common::String &propName) {
	for (int i = 0; props[i].name; i++)
		if (propName.equalsIgnoreCase(props[i].name))
			return i;
	return -1;
}

static Datum getDefault(const FilterProp &prop) {
	switch (prop.type) {
	case kFPInt:
	case kFPBool:
		return Datum((int)prop.value);
	case kFPFloat:
		return Datum(prop.value);
	case kFPColor:
		return makeColor((uint32)prop.value);
	case kFPSymbol:
		return makeSymbol(prop.names[(int)prop.value]);
	case kFPMember:
		return Datum(CastMemberID(0, 0));
	case kFPMatrix: {
		MatrixObject *matrix = new MatrixObject(5, 5);
		matrix->at(2, 2) = 1.0;
		return Datum(matrix);
	}
	case kFPColorList:
		return makeArray();
	default:
		return Datum();
	}
}

// Returns false after an error
static bool convertValue(const FilterProp &prop, const Datum &value, Datum &result) {
	int number = 0;
	uint32 rgb = 0;
	switch (prop.type) {
	case kFPInt:
	case kFPPercent:
		if (!getRanged(value, (int)prop.min, (int)prop.max, number))
			return false;

		result = Datum(number);
		return true;

	case kFPBool:
		if (!getRanged(value, INT_MIN, INT_MAX, number))
			return false;

		result = Datum((int)(number != 0));
		return true;

	case kFPFloat:
		if (!isNumber(value)) {
			g_lingo->lingoError("Floating point number expected");
			return false;
		}

		if (value.asFloat() < prop.min || value.asFloat() > prop.max) {
			g_lingo->lingoError("Value out of range");
			return false;
		}

		result = Datum(value.asFloat());
		return true;

	case kFPColor:
		if (!getRGB(value, rgb))
			return false;

		result = makeColor(rgb);
		return true;

	case kFPSymbol:
		if (value.type != SYMBOL) {
			g_lingo->lingoError("Symbol expected");
			return false;
		}

		for (int i = 0; prop.names[i]; i++) {
			if (value.u.s->equalsIgnoreCase(prop.names[i])) {
				result = makeSymbol(prop.names[i]);
				return true;
			}
		}

		g_lingo->lingoError("Value out of range");
		return false;

	case kFPMember:
		if (!value.isCastRef()) {
			g_lingo->lingoError("Cast member expected");
			return false;
		}

		result = value;
		return true;

	case kFPMatrix:
		if (!LingoMatrix::toMatrix(value)) {
			g_lingo->lingoError("Wrong type");
			return false;
		}

		result = value;
		return true;

	default:
		return false;
	}
}

// Sets the properties of the optional list. Returns false after an error.
template<typename T>
static bool setProps(T *obj, const Datum &props) {
	for (auto &it : props.u.parr->arr) {
		if (it.p.type != SYMBOL) {
			g_lingo->lingoError("Property not found");
			return false;
		}

		if (!obj->setValue(*it.p.u.s, it.v))
			return false;
	}

	return true;
}

FilterObject::FilterObject(FilterType type) : ValueObject("filter"), _type(type) {
	for (const FilterProp *prop = filterTypes[type].props; prop->name; prop++)
		_values.push_back(getDefault(*prop));

	int list;
	if (findProp("colorList", &list)) {
		DatumArray &colors = _values[list].u.farr->arr;
		if (type == kFilterGradientGlow) {
			colors.push_back(Datum(new ColorRatioObject(0xffffff, 0, 0)));
		} else {
			colors.push_back(Datum(new ColorRatioObject(0xffffff, 0, 255)));
			colors.push_back(Datum(new ColorRatioObject(0xff00ff, 128, 0)));
		}

		colors.push_back(Datum(new ColorRatioObject(0x000000, 255, 255)));
	}

	updateColorMatrix();
}

FilterObject::FilterObject(const FilterObject &src) : ValueObject(src), _type(src._type), _values(src._values) {
	memcpy(_colorMatrix, src._colorMatrix, sizeof(_colorMatrix));

	for (auto &it : _values) {
		if (it.type == ARRAY) {
			const Datum old = it;
			it = makeArray();
			for (auto &color : old.u.farr->arr) {
				const ColorRatioObject *ratio = toObject<ColorRatioObject>(color);
				it.u.farr->arr.push_back(ratio ? Datum(new ColorRatioObject(*ratio)) : color);
			}
		} else if (const MatrixObject *matrix = LingoMatrix::toMatrix(it)) {
			it = Datum(new MatrixObject(*matrix));
		}
	}
}

Common::String FilterObject::asString() {
	return Common::String::format("<filtertype:%s>", filterTypes[_type].name);
}

const FilterProp *FilterObject::findProp(const Common::String &propName, int *index) const {
	const FilterProp *props = filterTypes[_type].props;
	const int i = findFilterProp(props, propName);
	if (index)
		*index = i;
	return i >= 0 ? props + i : nullptr;
}

const Datum &FilterObject::get(const char *propName) const {
	int index;
	if (!findProp(propName, &index))
		error("FilterObject::get(): %s has no %s", filterTypes[_type].name, propName);
	return _values[index];
}

uint32 FilterObject::getColor(const char *propName) const {
	uint32 rgb = 0;
	getRGB(get(propName), rgb);
	return 0xff000000 | rgb;
}

bool FilterObject::hasProp(const Common::String &propName) {
	return findProp(propName) || propName.equalsIgnoreCase("filterType");
}

Datum FilterObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("filterType"))
		return makeSymbol(filterTypes[_type].name);

	int index;
	const FilterProp *prop = findProp(propName, &index);
	if (!prop)
		return Datum();
	if (prop->type == kFPPercent)
		return Datum((int)(_values[index - 1].asFloat() * 100));

	return _values[index];
}

bool FilterObject::setValue(const Common::String &propName, const Datum &value) {
	int index;
	const FilterProp *prop = findProp(propName, &index);
	if (!prop) {
		g_lingo->lingoError("Property not found");
		return false;
	}

	if (prop->type == kFPColorList) {
		// Anything else is ignored
		if (value.type != ARRAY)
			return true;
		for (auto &it : value.u.farr->arr)
			if (!toObject<ColorRatioObject>(it))
				return true;

		_values[index] = value;
		return true;
	}

	Datum converted;
	if (!convertValue(*prop, value, converted))
		return false;

	if (prop->type == kFPPercent)
		_values[index - 1] = Datum(converted.asInt() * 0.01);
	else
		_values[index] = converted;

	updateColorMatrix();

	return true;
}

Common::String FilterObject::getState() const {
	Common::String state = filterTypes[_type].name;
	for (auto &it : _values) {
		if (it.type == ARRAY) {
			for (auto &color : it.u.farr->arr)
				if (const ColorRatioObject *ratio = toObject<ColorRatioObject>(color))
					state += Common::String::format(" %x:%d:%d", ratio->_rgb, ratio->_ratio, ratio->_alpha);
		} else if (const MatrixObject *matrix = LingoMatrix::toMatrix(it)) {
			for (int row = 0; row < matrix->_rows; row++)
				for (int column = 0; column < matrix->_columns; column++)
					state += Common::String::format(" %g", matrix->at(row, column));
		} else {
			// shortcut: a change of the picture in the map does not count, change it if a movie animates one
			state += " " + it.asString(true);
		}
	}

	if (_type == kFilterAdjustColor)
		for (auto &it : _colorMatrix)
			state += Common::String::format(" %g", it);

	return state;
}

namespace LingoFilter {

FilterObject *toFilter(const Datum &d) {
	return toObject<FilterObject>(d);
}

bool prepareEntry(const Datum &list, Datum &value) {
	if (list.type != ARRAY || !list.u.farr->_isFilterList)
		return true;

	const FilterObject *filter = toFilter(value);
	if (!filter) {
		g_lingo->lingoError("Wrong type");
		return false;
	}

	value = Datum(new FilterObject(*filter));
	return true;
}

static bool checkArgs(int nargs, int min, int max) {
	if (nargs >= min && nargs <= max)
		return true;
	g_lingo->lingoError("Wrong number of parameters");
	return false;
}

static void m_filterDbgPropList(int nargs) {
	g_lingo->dropStack(nargs);
	FilterObject *me = getMe<FilterObject>();
	if (me->_type == kFilterConvolution) {
		g_lingo->push(me->getProp("matrix"));
		return;
	}

	Datum list = makeArray();
	const Common::StringArray names = Common::StringTokenizer(filterTypes[me->_type].debugProps, " ").split();
	for (auto &it : names)
		list.u.farr->arr.push_back(makeSymbol(it.c_str()));
	g_lingo->push(list);
}

// The errors of these are returned, they are HRESULTs with the number of the argument
static const int kArgumentError = (int)0x80000000;

// getMatrixVal(index) of adjustColorFilter, the first one is 0
static void m_filterGetMatrixVal(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const FilterObject *me = getMe<FilterObject>();
	if (args.empty())
		g_lingo->push(Datum(kArgumentError + 1));
	else if (me->_type != kFilterAdjustColor || !isNumber(args[0]) || args[0].asInt() < 0 || args[0].asInt() >= ARRAYSIZE(me->_colorMatrix))
		g_lingo->push(Datum(kArgumentError + 2));
	else
		g_lingo->push(Datum(me->_colorMatrix[args[0].asInt()]));
}

static void m_filterSetMatrixVal(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	FilterObject *me = getMe<FilterObject>();
	if (args.size() < 2) {
		g_lingo->push(Datum(kArgumentError + (int)args.size() + 1));
	} else if (me->_type != kFilterAdjustColor || !isNumber(args[0]) || !isNumber(args[1]) || args[0].asInt() < 0 || args[0].asInt() >= ARRAYSIZE(me->_colorMatrix)) {
		g_lingo->push(Datum(kArgumentError + 3));
	} else {
		me->_colorMatrix[args[0].asInt()] = args[1].asFloat();
		g_lingo->push(Datum(0));
	}
}

// changeColorList(what, ratio [, value]): 0 adds a transparent color and ignores the value,
// 1 moves the colors after one forward but keeps the last two and the size, 2 always fails and 3 sets the ratio
static void m_filterChangeColorList(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const Datum list = getMe<FilterObject>()->getProp("colorList");
	if (args.size() < 2 || list.type != ARRAY || !isNumber(args[0]) || !isNumber(args[1])) {
		g_lingo->push(Datum(kArgumentError + (int)MIN<uint>(args.size(), 2) + 1));
		return;
	}

	DatumArray &colors = list.u.farr->arr;
	const int ratio = args[1].asInt();
	int found = -1;
	for (uint i = 0; i < colors.size() && found < 0; i++) {
		const ColorRatioObject *entry = toObject<ColorRatioObject>(colors[i]);
		if (entry && entry->_ratio == ratio)
			found = i;
	}

	int result = 0;

	switch (args[0].asInt()) {
	case 0: {
		uint pos = 0;
		while (pos < colors.size() && toObject<ColorRatioObject>(colors[pos]) && toObject<ColorRatioObject>(colors[pos])->_ratio < ratio)
			pos++;
		colors.insert_at(pos, Datum(new ColorRatioObject(0, CLIP(ratio, 0, 255), 0)));
		break;
	}

	case 1:
		if (found >= 0)
			for (uint i = found; i + 2 < colors.size(); i++)
				colors[i] = colors[i + 1];
		else
			result = kArgumentError + 3;
		break;

	case 3:
		if (found >= 0 && args.size() > 2 && isNumber(args[2]))
			toObject<ColorRatioObject>(colors[found])->_ratio = CLIP(args[2].asInt(), 0, 255);
		else
			result = kArgumentError + 4;
		break;

	default:
		result = kArgumentError + 4;
		break;
	}

	g_lingo->push(Datum(result));
}

// applyFilter(filter or list of filters [, rect])
void m_imageApplyFilter(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	ImageObject *me = LingoValues::toImage(g_lingo->_state->me);
	if (!checkArgs(nargs, 1, 2)) {
		g_lingo->pushVoid();
		return;
	}

	const Common::Array<Datum> filters = args[0].type == ARRAY ? args[0].u.farr->arr : Common::Array<Datum>(1, args[0]);
	bool isValid = nargs == 1 || args[1].type == RECT;
	for (auto &it : filters)
		isValid &= toFilter(it) != nullptr;

	if (!isValid) {
		g_lingo->lingoError("Wrong type");
		g_lingo->pushVoid();
		return;
	}

	if (me) {
		Common::Rect rect(me->getSurface().w, me->getSurface().h);
		if (nargs == 2) {
			const DatumArray &coords = args[1].u.farr->arr;
			int values[4];
			for (int i = 0; i < 4; i++)
				values[i] = CLIP<int>(roundToInt(coords[i]), INT16_MIN, INT16_MAX);
			if (values[0] <= values[2] && values[1] <= values[3])
				rect.clip(Common::Rect(values[0], values[1], values[2], values[3]));
			else
				rect = Common::Rect();
		}

		for (auto &it : filters)
			me->applyFilter(*toFilter(it), rect);
	}

	g_lingo->push(Datum(0));
}

static const MethodProto filterMethods[] = {
	{ "changeColorList",	m_filterChangeColorList,	0, -1, 1100 },
	{ "dbgPropList",		m_filterDbgPropList,		0, -1, 1100 },
	{ "getMatrixVal",		m_filterGetMatrixVal,		0, -1, 1100 },
	{ "setMatrixVal",		m_filterSetMatrixVal,		0, -1, 1100 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const MethodProto noMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

void initMethods() {
	FilterObject::initMethods(filterMethods);
	ColorRatioObject::initMethods(noMethods);
}

void cleanupMethods() {
	FilterObject::cleanupMethods();
	ColorRatioObject::cleanupMethods();
}

// Builtins

// filter(type [, property list])
void b_filter(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Datum result;
	if (!checkArgs(nargs, 1, 2)) {
		g_lingo->pushVoid();
		return;
	}

	if (args[0].type != SYMBOL && args[0].type != STRING) {
		g_lingo->lingoError("Symbol expected");
	} else if (nargs == 2 && args[1].type != PARRAY) {
		g_lingo->lingoError("Wrong type");
	} else {
		int type = 0;
		while (type < ARRAYSIZE(filterTypes) && !args[0].u.s->equalsIgnoreCase(filterTypes[type].name))
			type++;

		if (type < ARRAYSIZE(filterTypes)) {
			FilterObject *filter = new FilterObject((FilterType)type);
			result = Datum(filter);
			if (nargs == 2 && !setProps(filter, args[1]))
				result = Datum();
		} else {
			g_lingo->lingoError("Unknown symbol");
		}
	}

	g_lingo->push(result);
}

// newColorRatio(color, ratio [, alpha])
void b_newColorRatio(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	uint32 rgb;
	int ratio, alpha = 255;
	Datum result;
	if (nargs > 1 && args[1].isVoid())
		g_lingo->lingoError("Integer expected");
	else if (checkArgs(nargs, 2, 3) && getRGB(args[0], rgb) && getRanged(args[1], 0, 255, ratio) && (nargs == 2 || getRanged(args[2], 0, 255, alpha)))
		result = Datum(new ColorRatioObject(rgb, ratio, alpha));

	g_lingo->push(result);
}

} // End of namespace LingoFilter

} // End of namespace Director
