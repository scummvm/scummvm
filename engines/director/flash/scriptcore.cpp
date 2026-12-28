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
#include "common/system.h"
#include "common/ustr.h"

#include "director/director.h"
#include "director/flash/player.h"
#include "director/flash/script.h"

namespace Director {

namespace Flash {

// The classes which have nothing to do with the picture

FunctionObject *addClass(Script &script, const char *name, Native constructor, const NativeMethod *methods, const NativeMethod *statics) {
	FunctionObject *function = script.createFunction(constructor);
	Object *prototype = script.add(new Object());
	prototype->prototype = script.getPrototype("Object");
	prototype->set("constructor", Value(function));
	function->set("prototype", Value(prototype));

	for (; methods && methods->name; methods++)
		prototype->set(methods->name, Value(script.createFunction(methods->native)));
	for (; statics && statics->name; statics++)
		function->set(statics->name, Value(script.createFunction(statics->native)));
	script._global->set(name, Value(function));
	return function;
}

// Object

static Value makeObject(Script &script, const Value &self, const Values &args) {
	return args.get(0).isUndefined() ? Value(script.createObject()) : Value(script.toObject(args[0]));
}

static Value objectToString(Script &script, const Value &self, const Values &args) {
	return self.object && self.object->kind == Object::kFunction ? "[type Function]" : "[object Object]";
}

static Value objectValueOf(Script &script, const Value &self, const Values &args) {
	return self;
}

static Value objectHasOwnProperty(Script &script, const Value &self, const Values &args) {
	const Common::String name = script.toString(args.get(0));
	uint index = 0;
	const bool isItem = self.object && self.object->kind == Object::kArray && !name.empty() && Common::isDigit(name[0]) && sscanf(name.c_str(), "%u", &index) == 1;
	return self.object && (self.object->find(name, script.isExact()) || (isItem && index < static_cast<ArrayObject *>(self.object)->items.size()));
}

static Value objectIsPropertyEnumerable(Script &script, const Value &self, const Values &args) {
	const Property *property = self.object ? self.object->find(script.toString(args.get(0)), script.isExact()) : nullptr;
	return property && !(property->flags & Property::kHidden);
}

static Value objectIsPrototypeOf(Script &script, const Value &self, const Values &args) {
	for (Object *object = args.get(0).object; object; object = object->prototype)
		if (object->prototype && object->prototype == self.object)
			return true;
	return false;
}

static Value objectAddProperty(Script &script, const Value &self, const Values &args) {
	const Common::String name = script.toString(args.get(0));
	if (!self.object || name.empty() || !args.get(1).object)
		return false;
	Property &property = self.object->make(name, script.isExact());
	property.getter = args.get(1).object;
	property.setter = args.get(2).object;
	return true;
}

static Value objectRegisterClass(Script &script, const Value &self, const Values &args) {
	Common::String name = script.toString(args.get(0));
	name.toLowercase();
	if (args.get(1).object)
		script._classes[name] = args[1].object;
	else
		script._classes.erase(name);
	return true;
}

static Value objectWatch(Script &script, const Value &self, const Values &args) {
	warning("STUB: Flash::objectWatch(): %s", script.toString(args.get(0)).c_str());
	return false;
}

static Value functionCall(Script &script, const Value &self, const Values &args) {
	Values rest;
	for (uint i = 1; i < args.size(); i++)
		rest.push_back(args[i]);
	return script.call(self, args.get(0), rest);
}

static Value functionApply(Script &script, const Value &self, const Values &args) {
	Values rest;
	if (args.get(1).object) {
		const int count = CLIP<int>(script.toInt(script.get(args[1], "length")), 0, 65535);
		for (int i = 0; i < count; i++)
			rest.push_back(script.get(args[1], Common::String::format("%d", i)));
	}
	return script.call(self, args.get(0), rest);
}

// Array

static Values *getItems(const Value &self) {
	return self.object && self.object->kind == Object::kArray ? &static_cast<ArrayObject *>(self.object)->items : nullptr;
}

static int limitIndex(Script &script, const Value &value, int size, int missing) {
	if (value.type == Value::kUndefined)
		return missing;
	const int index = script.toInt(value);
	return index < 0 ? MAX(index + size, 0) : MIN(index, size);
}

static Value makeArray(Script &script, const Value &self, const Values &args) {
	ArrayObject *array = script.createArray();
	if (args.size() == 1 && args[0].type == Value::kNumber)
		array->items.resize(CLIP<int>(script.toInt(args[0]), 0, 1000000));
	else
		for (auto &arg : args)
			array->items.push_back(arg);
	return Value(array);
}

static Value arrayPush(Script &script, const Value &self, const Values &args) {
	Values *items = getItems(self);
	for (uint i = 0; items && i < args.size(); i++)
		items->push_back(args[i]);
	return items ? Value(items->size()) : Value();
}

static Value arrayPop(Script &script, const Value &self, const Values &args) {
	Values *items = getItems(self);
	if (!items || items->empty())
		return Value();
	const Value value = items->back();
	items->pop_back();
	return value;
}

static Value arrayShift(Script &script, const Value &self, const Values &args) {
	Values *items = getItems(self);
	return items && !items->empty() ? items->remove_at(0) : Value();
}

static Value arrayUnshift(Script &script, const Value &self, const Values &args) {
	Values *items = getItems(self);
	for (uint i = 0; items && i < args.size(); i++)
		items->insert_at(i, args[i]);
	return items ? Value(items->size()) : Value();
}

static Value arrayConcat(Script &script, const Value &self, const Values &args) {
	ArrayObject *array = script.createArray();
	if (const Values *items = getItems(self))
		array->items.push_back(*items);

	for (auto &arg : args) {
		if (const Values *items = getItems(arg))
			array->items.push_back(*items);
		else
			array->items.push_back(arg);
	}

	return Value(array);
}

static Value arrayJoin(Script &script, const Value &self, const Values &args) {
	const Common::String separator = args.empty() || (!args[0].type && g_director->getVersion() < 900) ? Common::String(",") : script.toString(args[0]);
	Common::String text;

	// Converting an item can change the array
	for (uint i = 0; getItems(self) && i < getItems(self)->size(); i++) {
		const Value item = (*getItems(self))[i];
		text += (i ? separator : "") + script.toString(item);
	}

	return text;
}

static Value arrayToString(Script &script, const Value &self, const Values &args) {
	return arrayJoin(script, self, Values());
}

static Value arrayReverse(Script &script, const Value &self, const Values &args) {
	Values *items = getItems(self);
	for (uint i = 0; items && i < items->size() / 2; i++)
		SWAP((*items)[i], (*items)[items->size() - 1 - i]);
	return self;
}

static Value arraySlice(Script &script, const Value &self, const Values &args) {
	ArrayObject *array = script.createArray();
	if (const Values *items = getItems(self)) {
		const int end = limitIndex(script, args.get(1), items->size(), items->size());
		for (int i = limitIndex(script, args.get(0), items->size(), 0); i < end; i++)
			array->items.push_back((*items)[i]);
	}
	return Value(array);
}

static Value arraySplice(Script &script, const Value &self, const Values &args) {
	Values *items = getItems(self);
	if (!items || args.empty())
		return Value();

	const int start = limitIndex(script, args[0], items->size(), 0);
	int count = args.size() > 1 ? script.toInt(args[1]) : items->size() - start;
	if (count < 0)
		return Value();

	count = MIN<int>(count, items->size() - start);
	ArrayObject *array = script.createArray();
	for (int i = 0; i < count; i++)
		array->items.push_back(items->remove_at(start));
	for (uint i = 2; i < args.size(); i++)
		items->insert_at(start + i - 2, args[i]);

	return Value(array);
}

struct Sorting {
	enum Flags {
		kIgnoreCase = 1,
		kDescending = 2,
		kUnique = 4,
		kIndices = 8,
		kNumeric = 16
	};

	int compare(Script &script, const Value &a, const Value &b, int options) const {
		int result;
		if (function.object) {
			Values args;
			args.push_back(a);
			args.push_back(b);
			const double order = script.toNumber(script.call(function, Value(), args));
			result = order > 0 ? 1 : order < 0 ? -1 : 0;
		} else if ((options & kNumeric) && a.type == Value::kNumber && b.type == Value::kNumber) {
			result = a.number < b.number ? -1 : a.number > b.number ? 1 : 0;
		} else {
			const Common::String first = script.toString(a), second = script.toString(b);
			result = options & kIgnoreCase ? first.compareToIgnoreCase(second) : first.compareTo(second);
		}

		return options & kDescending ? -result : result;
	}

	int compareItems(Script &script, const Value &a, const Value &b) const {
		if (fields.empty())
			return compare(script, a, b, flags);
		for (uint i = 0; i < fields.size(); i++)
			if (const int result = compare(script, script.get(a, fields[i]), script.get(b, fields[i]), i < fieldFlags.size() ? fieldFlags[i] : flags))
				return result;
		return 0;
	}

	// Merges sorted halves, so it always ends, whatever the function of the movie says
	void sort(Script &script, const Values &items, Common::Array<uint> &order) const {
		if (order.size() < 2)
			return;

		Common::Array<uint> halves[2];
		for (uint i = 0; i < order.size(); i++)
			halves[i >= order.size() / 2].push_back(order[i]);

		sort(script, items, halves[0]);
		sort(script, items, halves[1]);
		uint a = 0, b = 0;
		for (uint &place : order) {
			const bool isFirst = b >= halves[1].size() || (a < halves[0].size() && compareItems(script, items[halves[0][a]], items[halves[1][b]]) <= 0);
			place = isFirst ? halves[0][a++] : halves[1][b++];
		}
	}

	Value run(Script &script, const Value &self) const {
		Values *list = getItems(self);
		if (!list)
			return Value();

		const Values items = *list;
		Common::Array<uint> order;
		for (uint i = 0; i < items.size(); i++)
			order.push_back(i);
		sort(script, items, order);
		for (uint i = 1; (flags & kUnique) && i < order.size(); i++)
			if (!compareItems(script, items[order[i - 1]], items[order[i]]))
				return Value(0);

		ArrayObject *result = flags & kIndices ? script.createArray() : static_cast<ArrayObject *>(self.object);
		result->items.clear();
		for (uint i : order)
			result->items.push_back(flags & kIndices ? Value(i) : items[i]);

		return Value(result);
	}

	Value function;
	int flags = 0;
	Common::StringArray fields;
	Common::Array<int> fieldFlags;
};

static Value arraySort(Script &script, const Value &self, const Values &args) {
	Sorting sorting;
	const bool hasFunction = args.get(0).type == Value::kObject;
	if (hasFunction)
		sorting.function = args[0];
	sorting.flags = args.get(hasFunction).type ? script.toInt(args.get(hasFunction)) : 0;
	return sorting.run(script, self);
}

static Value arraySortOn(Script &script, const Value &self, const Values &args) {
	Sorting sorting;
	if (const Values *fields = getItems(args.get(0)))
		for (auto &field : *fields)
			sorting.fields.push_back(script.toString(field));
	else
		sorting.fields.push_back(script.toString(args.get(0)));

	if (const Values *flags = getItems(args.get(1))) {
		for (auto &flag : *flags)
			sorting.fieldFlags.push_back(script.toInt(flag));
		sorting.flags = sorting.fieldFlags.empty() ? 0 : sorting.fieldFlags[0];
	} else {
		sorting.flags = args.get(1).type ? script.toInt(args[1]) : 0;
	}

	return sorting.run(script, self);
}

// Numbers, booleans and texts

static Value unbox(const Value &self) {
	return self.object && self.object->kind == Object::kBox ? static_cast<BoxObject *>(self.object)->value : self;
}

// Called with "new" it makes an object, else it converts
static Value makeBox(Script &script, const Value &self, const Value &value) {
	if (!self.object || self.object->kind != Object::kPlain || !self.object->find("__constructor__", false))
		return value;
	return Value(script.toObject(value));
}

static Value makeNumber(Script &script, const Value &self, const Values &args) {
	return makeBox(script, self, args.empty() ? 0 : script.toNumber(args[0]));
}

static Value makeBooleanObject(Script &script, const Value &self, const Values &args) {
	return args.empty() && (!self.object || !self.object->find("__constructor__", false)) ? Value() : makeBox(script, self, script.toBoolean(args.get(0)));
}

static Value makeString(Script &script, const Value &self, const Values &args) {
	return makeBox(script, self, args.empty() ? Common::String() : script.toString(args[0]));
}

static Value boxValueOf(Script &script, const Value &self, const Values &args) {
	return unbox(self);
}

static Value boxToString(Script &script, const Value &self, const Values &args) {
	const Value value = unbox(self);
	if (value.type == Value::kNumber && args.get(0).type)
		return formatNumber(value.number, script.toInt(args[0]));
	return value.type == Value::kObject ? Value("[object Object]") : Value(script.toString(value));
}

Common::U32String decodeText(int version, const Common::String &text) {
	return text.decode(version >= 6 ? Common::kUtf8 : Common::kWindows1252);
}

Common::String encodeText(int version, const Common::U32String &text) {
	return text.encode(version >= 6 ? Common::kUtf8 : Common::kWindows1252);
}

static Common::U32String getText(Script &script, const Value &self) {
	return decodeText(script._version, script.toString(unbox(self)));
}

static Value makeText(Script &script, const Common::U32String &text) {
	return encodeText(script._version, text);
}

static Value stringLength(Script &script, const Value &self, const Values &args) {
	return getText(script, self).size();
}

static Value stringCharAt(Script &script, const Value &self, const Values &args) {
	const Common::U32String text = getText(script, self);
	const int index = script.toInt(args.get(0));
	return index >= 0 && index < (int)text.size() ? makeText(script, Common::U32String(text[index])) : Value("");
}

static Value stringCharCodeAt(Script &script, const Value &self, const Values &args) {
	const Common::U32String text = getText(script, self);
	const int index = script.toInt(args.get(0));
	return index >= 0 && index < (int)text.size() ? Value((uint)text[index]) : index >= 0 && script._version < 6 ? Value(0) : Value(NAN);
}

static Value stringFromCharCode(Script &script, const Value &self, const Values &args) {
	Common::U32String text;
	for (auto &arg : args)
		if (const uint16 code = script.toInt(arg)) {
			if (script._version < 6 && code > 0xff)	// Two bytes of an Asian character
				text += (Common::u32char_type_t)(code >> 8);
			text += (Common::u32char_type_t)(script._version < 6 ? code & 0xff : code);
		}

	return makeText(script, text);
}

static Value stringConcat(Script &script, const Value &self, const Values &args) {
	Common::String text = script.toString(unbox(self));
	for (auto &arg : args)
		text += script.toString(arg);
	return text;
}

static Value stringIndexOf(Script &script, const Value &self, const Values &args) {
	const Common::U32String text = getText(script, self), part = getText(script, args.get(0));
	for (int i = MAX(script.toInt(args.get(1)), 0); i + (int)part.size() <= (int)text.size(); i++)
		if (text.substr(i, part.size()) == part)
			return i;
	return -1;
}

static Value stringLastIndexOf(Script &script, const Value &self, const Values &args) {
	const Common::U32String text = getText(script, self), part = getText(script, args.get(0));
	int i = (int)text.size() - part.size();
	if (args.get(1).type)
		i = MIN(i, script.toInt(args[1]));
	for (; i >= 0; i--)
		if (text.substr(i, part.size()) == part)
			return i;

	return -1;
}

static Value stringSlice(Script &script, const Value &self, const Values &args) {
	if (args.empty() && g_director->getVersion() >= 900)
		return Value();
	const Common::U32String text = getText(script, self);
	const int start = limitIndex(script, args.get(0), text.size(), 0), end = limitIndex(script, args.get(1), text.size(), text.size());
	return start < end ? makeText(script, text.substr(start, end - start)) : Value("");
}

static Value stringSubstring(Script &script, const Value &self, const Values &args) {
	const Common::U32String text = getText(script, self);
	const int size = text.size();
	const bool isOld = g_director->getVersion() < 900;	// Then the numbers may be missing or be swapped
	if (args.empty() && !isOld)
		return Value();
	if (script.toInt(args.get(0)) >= size && !isOld)
		return Value("");

	int start = CLIP(script.toInt(args.get(0)), 0, size), end = args.get(1).type ? CLIP(script.toInt(args[1]), 0, size) : size;
	if (start > end)
		SWAP(start, end);

	return start < end ? makeText(script, text.substr(start, end - start)) : Value("");
}

static Value stringSubstr(Script &script, const Value &self, const Values &args) {
	const Common::U32String text = getText(script, self);
	const int size = text.size(), start = limitIndex(script, args.get(0), size, 0);
	const int count = args.get(1).type ? script.toInt(args[1]) : size;
	return count > 0 && start < size ? makeText(script, text.substr(start, MIN(count, size - start))) : Value("");
}

static Value stringSplit(Script &script, const Value &self, const Values &args) {
	ArrayObject *array = script.createArray();
	const Common::U32String text = getText(script, self);
	const uint limit = args.get(1).type ? MAX(script.toInt(args[1]), 0) : 0x7fffffff;
	if (!args.get(0).type) {
		array->items.push_back(makeText(script, text));
		return Value(array);
	}

	const Common::U32String separator = getText(script, args[0]);
	if (separator.size() != 1 && script._version < 6) {
		array->items.push_back(makeText(script, text));
		return Value(array);
	}

	uint start = 0;
	for (uint i = 0; i <= text.size() && array->items.size() < limit; i++) {
		const bool isLast = i == text.size();
		if (separator.empty()) {
			if (!isLast)
				array->items.push_back(makeText(script, Common::U32String(text[i])));
		} else if (isLast || text.substr(i, separator.size()) == separator) {
			array->items.push_back(start < i ? makeText(script, text.substr(start, i - start)) : Value(""));
			start = i + separator.size();
			i = isLast ? i : start - 1;
		}
	}

	return Value(array);
}

// shortcut: letters outside of Latin 1 keep their case
static void changeCase(Common::U32String &text, bool isUpper) {
	const bool hasAccents = g_director->getVersion() >= 900;
	for (uint i = 0; i < text.size(); i++) {
		const uint32 c = text[i], lower = c | 0x20;
		if ((lower >= 'a' && lower <= 'z') || (hasAccents && c < 0x100 && lower >= 0xe0 && lower <= 0xfe && lower != 0xf7))
			text.setChar(isUpper ? c & ~0x20 : lower, i);
	}
}

static Value stringToLowerCase(Script &script, const Value &self, const Values &args) {
	Common::U32String text = getText(script, self);
	changeCase(text, false);
	return makeText(script, text);
}

static Value stringToUpperCase(Script &script, const Value &self, const Values &args) {
	Common::U32String text = getText(script, self);
	changeCase(text, true);
	return makeText(script, text);
}

// Math

template<double (*F)(double)>
static Value mathFunction(Script &script, const Value &self, const Values &args) {
	return args.empty() ? NAN : F(script.toNumber(args[0]));
}

static double roundUp(double value) {
	return floor(value + 0.5);
}

static Value mathMax(Script &script, const Value &self, const Values &args) {
	if (args.empty())
		return -INFINITY;
	const double a = script.toNumber(args[0]), b = args.size() < 2 ? NAN : script.toNumber(args[1]);
	return a != a || b != b ? NAN : MAX(a, b);
}

static Value mathMin(Script &script, const Value &self, const Values &args) {
	if (args.empty())
		return INFINITY;
	const double a = script.toNumber(args[0]), b = args.size() < 2 ? NAN : script.toNumber(args[1]);
	return a != a || b != b ? NAN : MIN(a, b);
}

static Value mathPow(Script &script, const Value &self, const Values &args) {
	return pow(script.toNumber(args.get(0)), script.toNumber(args.get(1)));
}

static Value mathAtan2(Script &script, const Value &self, const Values &args) {
	return atan2(script.toNumber(args.get(0)), script.toNumber(args.get(1)));
}

static Value mathRandom(Script &script, const Value &self, const Values &args) {
	return script._random.getRandomNumber(0x7ffffffe) / 2147483647.0;
}

// Date. The local time is the one of UTC

static const int64 kMillisPerDay = 86400000;

static int64 getDays(int64 year, int64 month) {
	year += month >= 0 ? month / 12 : (month - 11) / 12;
	month = ((month % 12) + 12) % 12;
	static const int days[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
	const auto divide = [](int64 a, int64 b) { return a >= 0 ? a / b : -((b - 1 - a) / b); };
	const int64 last = year - 1;
	const bool isLeap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
	return 365 * (year - 1970) + divide(last, 4) - divide(last, 100) + divide(last, 400) - 477 + days[month] + (isLeap && month > 1);
}

enum DateField { kYear, kMonth, kDay, kHours, kMinutes, kSeconds, kMillis, kWeekday, kFieldCount };

static void splitDate(double time, int64 (&fields)[kFieldCount]) {
	int64 days = (int64)floor(time / kMillisPerDay), rest = (int64)(time - (double)days * kMillisPerDay);
	fields[kWeekday] = ((days + 4) % 7 + 7) % 7;
	int64 year = 1970 + (int64)floor(days / 365.2425);
	while (getDays(year, 0) > days)
		year--;
	while (getDays(year + 1, 0) <= days)
		year++;

	int64 month = 11;
	while (getDays(year, month) > days)
		month--;

	fields[kYear] = year;
	fields[kMonth] = month;
	fields[kDay] = days - getDays(year, month) + 1;
	fields[kMillis] = rest % 1000;
	fields[kSeconds] = rest / 1000 % 60;
	fields[kMinutes] = rest / 60000 % 60;
	fields[kHours] = rest / 3600000;
}

static double joinDate(const int64 (&fields)[kFieldCount]) {
	return (double)(getDays(fields[kYear], fields[kMonth]) + fields[kDay] - 1) * kMillisPerDay + fields[kHours] * 3600000.0 + fields[kMinutes] * 60000.0 + fields[kSeconds] * 1000.0 + fields[kMillis];
}

static double joinDate(Script &script, const Values &args) {
	int64 fields[kFieldCount] = { 1970, 0, 1, 0, 0, 0, 0, 0 };
	for (uint i = 0; i < args.size() && i < kWeekday; i++)
		fields[i] = script.toInt(args[i]);
	if (fields[kYear] >= 0 && fields[kYear] < 100)
		fields[kYear] += 1900;
	return joinDate(fields);
}

static Value makeDate(Script &script, const Value &self, const Values &args) {
	DateObject *date = script.add(new DateObject());
	date->prototype = script.getPrototype("Date");
	int64 fields[kFieldCount] = { 1970, 0, 1, 0, 0, 0, 0, 0 };
	if (args.empty()) {
		TimeDate now;
		g_system->getTimeAndDate(now);

		fields[kYear] = now.tm_year + 1900;
		fields[kMonth] = now.tm_mon;
		fields[kDay] = now.tm_mday;
		fields[kHours] = now.tm_hour;
		fields[kMinutes] = now.tm_min;
		fields[kSeconds] = now.tm_sec;
		fields[kMillis] = g_system->getMillis() % 1000;

		date->time = joinDate(fields);
	} else if (args.size() == 1) {
		date->time = script.toNumber(args[0]);
	} else {
		date->time = joinDate(script, args);
	}

	return Value(date);
}

static Value dateUTC(Script &script, const Value &self, const Values &args) {
	return joinDate(script, args);
}

static double *getTime(const Value &self) {
	return self.object && self.object->kind == Object::kDate ? &static_cast<DateObject *>(self.object)->time : nullptr;
}

template<int FIELD>
static Value dateGet(Script &script, const Value &self, const Values &args) {
	const double *time = getTime(self);
	if (!time || *time != *time)
		return Value(NAN);
	int64 fields[kFieldCount];
	splitDate(*time, fields);
	return (double)fields[FIELD];
}

static Value dateGetYear(Script &script, const Value &self, const Values &args) {
	return dateGet<kYear>(script, self, args).number - 1900;
}

template<int FIELD>
static Value dateSet(Script &script, const Value &self, const Values &args) {
	double *time = getTime(self);
	if (!time)
		return Value(NAN);

	int64 fields[kFieldCount];
	splitDate(*time == *time ? *time : 0, fields);
	for (uint i = 0; i < args.size() && FIELD + i < kWeekday; i++)
		fields[FIELD + i] = script.toInt(args[i]);
	return *time = joinDate(fields);
}

static Value dateGetTime(Script &script, const Value &self, const Values &args) {
	return getTime(self) ? *getTime(self) : NAN;
}

static Value dateSetTime(Script &script, const Value &self, const Values &args) {
	return getTime(self) ? *getTime(self) = script.toNumber(args.get(0)) : NAN;
}

static Value dateGetTimezoneOffset(Script &script, const Value &self, const Values &args) {
	return 0;
}

static Value dateToString(Script &script, const Value &self, const Values &args) {
	const double *time = getTime(self);
	if (!time || *time != *time)
		return "Invalid Date";

	static const char *const days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
	static const char *const months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	int64 fields[kFieldCount];
	splitDate(*time, fields);
	return Common::String::format("%s %s %d %02d:%02d:%02d GMT+0000 %d", days[fields[kWeekday]], months[fields[kMonth]], (int)fields[kDay], (int)fields[kHours], (int)fields[kMinutes], (int)fields[kSeconds], (int)fields[kYear]);
}

// Functions without a class

static Value parseInteger(Script &script, const Value &self, const Values &args) {
	const Common::String text = script.toString(args.get(0));
	int radix = args.get(1).type ? script.toInt(args[1]) : 0;
	uint i = 0;
	while (i < text.size() && Common::isSpace(text[i]))
		i++;

	const bool isNegative = i < text.size() && text[i] == '-';
	if (i < text.size() && (text[i] == '-' || text[i] == '+'))
		i++;
	if (radix > 36)
		return NAN;

	if ((!radix || radix == 16) && i + 1 < text.size() && text[i] == '0' && (text[i + 1] | 0x20) == 'x') {
		if (isNegative)
			return NAN;

		radix = 16;
		i += 2;
	}

	if (!radix)
		radix = i + 1 < text.size() && text[i] == '0' && text.findFirstNotOf("01234567", i) == Common::String::npos ? 8 : 10;
	double value = 0;
	bool hasDigit = false;

	for (; i < text.size(); i++) {
		const char c = text[i];
		const int digit = Common::isDigit(c) ? c - '0' : Common::isAlpha(c) ? (c | 0x20) - 'a' + 10 : 99;
		if (digit >= radix)
			break;

		value = value * radix + digit;
		hasDigit = true;
	}

	return hasDigit ? (isNegative ? -value : value) : NAN;
}

static Value parseFloatNumber(Script &script, const Value &self, const Values &args) {
	Common::String text = script.toString(args.get(0));

	// What follows the number does not matter
	while (!text.empty()) {
		const double value = parseNumber(text, 5);
		if (value == value)
			return value;

		text.deleteLastChar();
	}

	return NAN;
}

static Value isNotANumber(Script &script, const Value &self, const Values &args) {
	const double value = script.toNumber(args.get(0));
	return value != value;
}

static Value isFiniteNumber(Script &script, const Value &self, const Values &args) {
	const double value = script.toNumber(args.get(0));
	return value == value && fabs(value) != INFINITY;
}

static Value escapeText(Script &script, const Value &self, const Values &args) {
	Common::String result;
	const Common::String text = script.toString(args.get(0));
	for (byte c : text)
		result += Common::isAlnum(c) ? Common::String((char)c) : Common::String::format("%%%02X", c);
	return result;
}

static Value unescapeText(Script &script, const Value &self, const Values &args) {
	Common::String result;
	const Common::String text = script.toString(args.get(0));
	for (uint i = 0; i < text.size(); i++) {
		if (text[i] == '%') {
			// What is no number is skipped up to the wrong character
			if (i + 1 >= text.size() || !Common::isXDigit(text[i + 1])) {
				i++;
				continue;
			}

			if (i + 2 < text.size() && Common::isXDigit(text[i + 2]))
				result += (char)strtol(text.substr(i + 1, 2).c_str(), nullptr, 16);
			i += 2;
		} else {
			result += text[i] == '+' ? ' ' : text[i];
		}
	}

	return result;
}

static Value traceText(Script &script, const Value &self, const Values &args) {
	debug("Flash: %s", script.toString(args.get(0)).c_str());
	return Value();
}

static Value addTimer(Script &script, const Values &args, bool isOnce) {
	Script::Timer timer;
	timer.function = args.get(0);
	const bool hasMethod = !timer.function.object || timer.function.object->kind != Object::kFunction;
	if (hasMethod)
		timer.method = script.toString(args.get(1));
	for (uint i = hasMethod ? 3 : 2; i < args.size(); i++)
		timer.args.push_back(args[i]);

	timer.id = ++script._timerCount;
	timer.interval = MAX(script.toInt(args.get(hasMethod ? 2 : 1)), 1);
	timer.next = g_system->getMillis() + timer.interval;
	timer.isOnce = isOnce;
	script._timers.push_back(timer);

	return timer.id;
}

static Value setIntervalTimer(Script &script, const Value &self, const Values &args) {
	return addTimer(script, args, false);
}

static Value setTimeoutTimer(Script &script, const Value &self, const Values &args) {
	return addTimer(script, args, true);
}

static Value clearTimer(Script &script, const Value &self, const Values &args) {
	const uint id = script.toInt(args.get(0));
	for (uint i = 0; i < script._timers.size(); i++)
		if (script._timers[i].id == id)
			script._timers.remove_at(i--);
	return Value();
}

static Value setPropertyFlags(Script &script, const Value &self, const Values &args) {
	Object *object = args.get(0).object;
	const int setFlags = script.toInt(args.get(2)), clearFlags = script.toInt(args.get(3));
	Common::StringArray names;
	if (const Values *items = getItems(args.get(1)))
		for (auto &item : *items)
			names.push_back(script.toString(item));
	else if (!args.get(1).isUndefined()) {
		Common::StringTokenizer list(script.toString(args[1]), ",");
		while (!list.empty())
			names.push_back(list.nextToken());
	}

	for (uint i = 0; object && i < object->properties.size(); i++) {
		Property &property = object->properties[i];
		bool isMeant = args.get(1).isUndefined();
		for (auto &name : names)
			isMeant |= Script::compareNames(property.name, name, script.isExact());
		if (isMeant)
			property.flags = ((property.flags & ~clearFlags) | setFlags) & 7;
	}

	return Value();
}

// Listeners

static Value addListener(Script &script, const Value &self, const Values &args) {
	Value listeners = script.get(self, "_listeners");
	if (!getItems(listeners)) {
		if (!self.object)
			return false;

		listeners = Value(script.createArray());
		self.object->set("_listeners", listeners);
	}

	Values &items = *getItems(listeners);
	for (uint i = 0; i < items.size(); i++)
		if (items[i].object == args.get(0).object)
			items.remove_at(i--);

	items.push_back(args.get(0));

	return true;
}

static Value removeListener(Script &script, const Value &self, const Values &args) {
	Values *items = getItems(script.get(self, "_listeners"));
	for (uint i = 0; items && i < items->size(); i++) {
		if ((*items)[i].object == args.get(0).object) {
			items->remove_at(i);
			return true;
		}
	}

	return false;
}

static Value broadcastMessage(Script &script, const Value &self, const Values &args) {
	const Values *items = getItems(script.get(self, "_listeners"));
	if (!items || items->empty())
		return Value();

	const Values listeners = *items;
	Values rest;
	for (uint i = 1; i < args.size(); i++)
		rest.push_back(args[i]);
	for (auto &listener : listeners)
		script.callMethod(listener, script.toString(args.get(0)), rest);

	return true;
}

static const NativeMethod broadcasterMethods[] = {
	{ "addListener", addListener },
	{ "removeListener", removeListener },
	{ "broadcastMessage", broadcastMessage },
	{ nullptr, nullptr }
};

void addBroadcaster(Script &script, Object *object) {
	for (const NativeMethod *method = broadcasterMethods; method->name; method++)
		object->set(method->name, Value(script.createFunction(method->native)));
	object->set("_listeners", Value(script.createArray()));
}

static Value initializeBroadcaster(Script &script, const Value &self, const Values &args) {
	if (args.get(0).object)
		addBroadcaster(script, args[0].object);
	return Value();
}

static Value makeNothing(Script &script, const Value &self, const Values &args) {
	return Value();
}

void addCoreClasses(Script &script) {
	static const NativeMethod objectMethods[] = {
		{ "toString", objectToString },
		{ "valueOf", objectValueOf },
		{ nullptr, nullptr }
	};
	static const NativeMethod laterObjectMethods[] = {	// Since version 6
		{ "toLocaleString", objectToString },
		{ "hasOwnProperty", objectHasOwnProperty },
		{ "isPropertyEnumerable", objectIsPropertyEnumerable },
		{ "isPrototypeOf", objectIsPrototypeOf },
		{ "addProperty", objectAddProperty },
		{ "watch", objectWatch },
		{ "unwatch", objectWatch },
		{ nullptr, nullptr }
	};

	static const NativeMethod objectStatics[] = { { "registerClass", objectRegisterClass }, { nullptr, nullptr } };

	// These two are there before all the others
	Object *objectPrototype = script.getPrototype("Object");
	FunctionObject *object = addClass(script, "Object", makeObject, nullptr, objectStatics);
	object->set("prototype", Value(objectPrototype));
	objectPrototype->set("constructor", Value(object));

	for (const NativeMethod *method = objectMethods; method->name; method++)
		objectPrototype->set(method->name, Value(script.createFunction(method->native)));
	for (const NativeMethod *method = laterObjectMethods; method->name && script._version >= 6; method++)
		objectPrototype->set(method->name, Value(script.createFunction(method->native)));

	Object *functionPrototype = object->prototype;
	FunctionObject *function = addClass(script, "Function", makeNothing, nullptr);
	function->set("prototype", Value(functionPrototype));
	functionPrototype->set("constructor", Value(function));
	if (script._version >= 6) {
		functionPrototype->set("call", Value(script.createFunction(functionCall)));
		functionPrototype->set("apply", Value(script.createFunction(functionApply)));
	}

	static const NativeMethod arrayMethods[] = {
		{ "push", arrayPush },
		{ "pop", arrayPop },
		{ "shift", arrayShift },
		{ "unshift", arrayUnshift },
		{ "concat", arrayConcat },
		{ "join", arrayJoin },
		{ "toString", arrayToString },
		{ "reverse", arrayReverse },
		{ "slice", arraySlice },
		{ "splice", arraySplice },
		{ "sort", arraySort },
		{ "sortOn", arraySortOn },
		{ nullptr, nullptr }
	};

	FunctionObject *array = addClass(script, "Array", makeArray, arrayMethods);
	array->set("CASEINSENSITIVE", 1);
	array->set("DESCENDING", 2);
	array->set("UNIQUESORT", 4);
	array->set("RETURNINDEXEDARRAY", 8);
	array->set("NUMERIC", 16);

	static const NativeMethod boxMethods[] = {
		{ "valueOf", boxValueOf },
		{ "toString", boxToString },
		{ nullptr, nullptr }
	};

	FunctionObject *number = addClass(script, "Number", makeNumber, boxMethods);
	number->set("NaN", NAN);
	number->set("POSITIVE_INFINITY", INFINITY);
	number->set("NEGATIVE_INFINITY", -INFINITY);
	number->set("MAX_VALUE", 1.79769313486231e308);
	number->set("MIN_VALUE", g_director->getVersion() < 1100 ? 0 : 4.94065645841247e-324);
	addClass(script, "Boolean", makeBooleanObject, boxMethods);

	static const NativeMethod stringMethods[] = {
		{ "valueOf", boxValueOf },
		{ "toString", boxToString },
		{ "$length", stringLength },	// For Script::get()
		{ "charAt", stringCharAt },
		{ "charCodeAt", stringCharCodeAt },
		{ "concat", stringConcat },
		{ "indexOf", stringIndexOf },
		{ "lastIndexOf", stringLastIndexOf },
		{ "slice", stringSlice },
		{ "split", stringSplit },
		{ "substr", stringSubstr },
		{ "substring", stringSubstring },
		{ "toLowerCase", stringToLowerCase },
		{ "toUpperCase", stringToUpperCase },
		{ nullptr, nullptr }
	};

	static const NativeMethod stringStatics[] = { { "fromCharCode", stringFromCharCode }, { nullptr, nullptr } };
	addClass(script, "String", makeString, stringMethods, stringStatics);

	static const NativeMethod mathFunctions[] = {
		{ "abs", mathFunction<fabs> },
		{ "acos", mathFunction<acos> },
		{ "asin", mathFunction<asin> },
		{ "atan", mathFunction<atan> },
		{ "atan2", mathAtan2 },
		{ "ceil", mathFunction<ceil> },
		{ "cos", mathFunction<cos> },
		{ "exp", mathFunction<exp> },
		{ "floor", mathFunction<floor> },
		{ "log", mathFunction<log> },
		{ "max", mathMax },
		{ "min", mathMin },
		{ "pow", mathPow },
		{ "random", mathRandom },
		{ "round", mathFunction<roundUp> },
		{ "sin", mathFunction<sin> },
		{ "sqrt", mathFunction<sqrt> },
		{ "tan", mathFunction<tan> },
		{ nullptr, nullptr }
	};

	Object *math = script.createObject();
	for (const NativeMethod *it = mathFunctions; it->name; it++)
		math->set(it->name, Value(script.createFunction(it->native)));

	math->set("E", 2.718281828459045);
	math->set("LN10", 2.302585092994046);
	math->set("LN2", 0.6931471805599453);
	math->set("LOG10E", 0.4342944819032518);
	math->set("LOG2E", 1.4426950408889634);
	math->set("PI", M_PI);
	math->set("SQRT1_2", 0.7071067811865476);
	math->set("SQRT2", 1.4142135623730951);
	script._global->set("Math", Value(math));

	static const NativeMethod dateMethods[] = {
		{ "toString", dateToString },
		{ "valueOf", dateGetTime },
		{ "getTime", dateGetTime },
		{ "setTime", dateSetTime },
		{ "getYear", dateGetYear },
		{ "getUTCYear", dateGetYear },
		{ "getTimezoneOffset", dateGetTimezoneOffset },
#define DATE_FIELD(NAME, FIELD) { "get" NAME, dateGet<FIELD> }, { "getUTC" NAME, dateGet<FIELD> }, { "set" NAME, dateSet<FIELD> }, { "setUTC" NAME, dateSet<FIELD> },
		DATE_FIELD("FullYear", kYear)
		DATE_FIELD("Month", kMonth)
		DATE_FIELD("Date", kDay)
		DATE_FIELD("Hours", kHours)
		DATE_FIELD("Minutes", kMinutes)
		DATE_FIELD("Seconds", kSeconds)
		DATE_FIELD("Milliseconds", kMillis)
#undef DATE_FIELD
		{ "getDay", dateGet<kWeekday> },
		{ "getUTCDay", dateGet<kWeekday> },
		{ nullptr, nullptr }
	};

	static const NativeMethod dateStatics[] = { { "UTC", dateUTC }, { nullptr, nullptr } };
	addClass(script, "Date", makeDate, dateMethods, dateStatics);

	static const NativeMethod functions[] = {
		{ "parseInt", parseInteger },
		{ "parseFloat", parseFloatNumber },
		{ "isNaN", isNotANumber },
		{ "isFinite", isFiniteNumber },
		{ "escape", escapeText },
		{ "unescape", unescapeText },
		{ "trace", traceText },
		{ "setInterval", setIntervalTimer },
		{ "setTimeout", setTimeoutTimer },
		{ "clearInterval", clearTimer },
		{ "clearTimeout", clearTimer },
		{ "ASSetPropFlags", setPropertyFlags },
		{ nullptr, nullptr }
	};

	for (const NativeMethod *it = functions; it->name; it++)
		script._global->set(it->name, Value(script.createFunction(it->native)));
	script._global->set("NaN", NAN);
	script._global->set("Infinity", INFINITY);

	static const NativeMethod broadcasterStatics[] = { { "initialize", initializeBroadcaster }, { nullptr, nullptr } };
	addClass(script, "AsBroadcaster", makeNothing, nullptr, broadcasterStatics);
}

} // End of namespace Flash

} // End of namespace Director
