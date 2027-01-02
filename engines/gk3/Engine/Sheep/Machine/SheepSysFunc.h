/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// SysFuncs (or System Functions) provide a way for SheepScript to interact with the game engine.
// Any SysFunc can be called from SheepScript to achieve a variety of effects.
//
// The code here deals with the internal mechanisms of cataloguing and storing SysFuncs.
// The actual various SysFuncs themselves are implemented in the Sheep API.
//
#ifndef GK3_ENGINE_SHEEP_MACHINE_SHEEPSYSFUNC_H
#define GK3_ENGINE_SHEEP_MACHINE_SHEEPSYSFUNC_H

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"
#include "common/array.h"
#include "common/hashmap.h"
#include "common/hash-str.h"

#include "gk3/Engine/Util/Value.h"

// Bare minimum data to uniquely identify a SysFunc signature in a SheepScript.
// Called an Import b/c we are sort of "importing" the function for use in a SheepScript.
namespace GK3 {

struct SysFuncImport {
	// Name of the function.
	Common::String name;

	// Return type (0 = void, 1 = int, 2 = float, 3 = string).
	char returnType;

	// Argument count (size of vector) and types (same as return value).
	Common::Array<char> argumentTypes;
};

// "Full" info about a SysFunc.
// Contains extra metadata that doesn't need to be stored in a compiled SheepScript, but is useful at runtime.
struct SysFunc : public SysFuncImport {
	// If true, this function can be "waited" upon.
	// If false, it executes and returns immediately.
	bool waitable = false;

	// If true, this function can only work in dev builds.
	bool devOnly = false;

	// Text that's output to explain this function when using HelpCommand.
	// Common::String helpText;

	// For help text output only, the names of the argument variables.
	// The length here should match the length of the argumentTypes array
	// Common::Array<Common::String> helpArgumentNames;

	// For example, HelpCommand("AddStreamContent") outputs this:
	/*
	 ----- 'Dump' * 03/16/2019 * 11:39:21 -----
	 ** [DEBUG] AddStreamContent(string streamName, string content) **
	 Adds an additional content type to the stream. Possible values for the 'content' parameter are: 'begin' (report headers), 'content' (report content), 'end' (report footers), 'category' (the category of the report), 'date' (the date the report was made), 'time' (the time the report was made), 'debug' (file/line debug info), 'timeblock' (the current timeblock if there is one), and 'location' (the current game scene location if there is one).
	*/
};

// Holds all SysFuncs created at runtime. There's only ever a single instance of this.
struct SysFuncs {
	// Maps of SysFunc names to function pointers. One map per argument count.
	// This is how you actually call the functions.
	Common::HashMap<Common::String, Value (*)(const Value &)> map0;
	Common::HashMap<Common::String, Value (*)(const Value &)> map1;
	Common::HashMap<Common::String, Value (*)(const Value &, const Value &)> map2;
	Common::HashMap<Common::String, Value (*)(const Value &, const Value &, const Value &)> map3;
	Common::HashMap<Common::String, Value (*)(const Value &, const Value &, const Value &, const Value &)> map4;
	Common::HashMap<Common::String, Value (*)(const Value &, const Value &, const Value &, const Value &, const Value &)> map5;
	Common::HashMap<Common::String, Value (*)(const Value &, const Value &, const Value &, const Value &, const Value &, const Value &)> map6;
	Common::HashMap<Common::String, Value (*)(const Value &, const Value &, const Value &, const Value &, const Value &, const Value &, const Value &)> map7;
	Common::HashMap<Common::String, Value (*)(const Value &, const Value &, const Value &, const Value &, const Value &, const Value &, const Value &, const Value &)> map8;

	// A big array of all our defined system functions.
	// This is populated by LinkSheepAPI() and then never changed.
	Common::Array<SysFunc> sysFuncs;

	// Maps from system function name (or hash) to index in the sysFuncs vector.
	Common::HashMap<Common::String, int> nameToSysFunc;
	Common::HashMap<size_t, int> hashToSysFunc;
};
SysFuncs &GetSysFuncs();

// Add/Retrieve SysFuncs.
void AddSysFunc(const Common::String &name, char retType, std::initializer_list<char> argTypes, bool waitable, bool dev);
SysFunc *GetSysFunc(const Common::String &name);
SysFunc *GetSysFunc(const SysFuncImport *sysImport);

// Call SysFuncs with various argument counts.
Value CallSysFunc(const Common::String &name);
Value CallSysFunc(const Common::String &name, const Value &x1);
Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2);
Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3);
Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3, const Value &x4);
Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3, const Value &x4, const Value &x5);
Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3, const Value &x4, const Value &x5, const Value &x6);

// Flags execution error in a SysFunc.
void ExecError();

// Gets the tag associated with the current Sheep thread.
const Common::String &GetSheepTag();

// Adds a "wait" to the current Sheep thread.
// The current Sheep thread will suspend execution until the returned callback gets called.
Function<void()> AddWait();

// These are used in the below macros to convert keywords into integers using ## macro operator.
#define void_TYPE 0
#define int_TYPE 1
#define float_TYPE 2
#define string_TYPE 3

// C++ argument types matching the Sheep type keywords above.
#define int_CTYPE int
#define float_CTYPE float
#define string_CTYPE Common::String

// When registering functions, use these for Waitable and Dev/Release options to improve readability.
#define WAITABLE true
#define IMMEDIATE false

#define DEV_FUNC true
#define REL_FUNC false

// All Sheep functions must return a value (this is just b/c of C++ Value class usage).
// So, just do a special/dummy define for any "void" Sheep function to return.
#define shpvoid int

// Macros that register functions of various argument lengths with the system.
// Creates a function with same name as the actual function, but which uses generic "Value" args and return type.
// The generic function just calls the real function with correct argument types.

// Also defines name##_Register(), which adds an entry to the function map with a pointer to the "generic function".
// Each SheepAPI file calls the Register functions of all its SysFuncs from its LinkSheepAPI_* function.
// Flow is: Look Up in Map -> Calls Generic Function -> Calls Actual Function
#define RegFunc0(name, ret, waitable, dev)                \
	Value name(const Value &x1) {                         \
		return name();                                    \
	}                                                     \
	static void name##_Register() {                       \
		GetSysFuncs().map0[#name] = &name;                \
		AddSysFunc(#name, ret##_TYPE, {}, waitable, dev); \
	}                                                     \
	typedef int name##_RegisterDummy

#define RegFunc1(name, ret, t1, waitable, dev)                     \
	Value name(const Value &x1) {                                  \
		return name(x1.To<t1##_CTYPE>());                          \
	}                                                              \
	static void name##_Register() {                                \
		GetSysFuncs().map1[#name] = &name;                         \
		AddSysFunc(#name, ret##_TYPE, {t1##_TYPE}, waitable, dev); \
	}                                                              \
	typedef int name##_RegisterDummy

#define RegFunc2(name, ret, t1, t2, waitable, dev)                            \
	Value name(const Value &x1, const Value &x2) {                            \
		return name(x1.To<t1##_CTYPE>(), x2.To<t2##_CTYPE>());                \
	}                                                                         \
	static void name##_Register() {                                           \
		GetSysFuncs().map2[#name] = &name;                                    \
		AddSysFunc(#name, ret##_TYPE, {t1##_TYPE, t2##_TYPE}, waitable, dev); \
	}                                                                         \
	typedef int name##_RegisterDummy

#define RegFunc3(name, ret, t1, t2, t3, waitable, dev)                                   \
	Value name(const Value &x1, const Value &x2, const Value &x3) {                      \
		return name(x1.To<t1##_CTYPE>(), x2.To<t2##_CTYPE>(), x3.To<t3##_CTYPE>());      \
	}                                                                                    \
	static void name##_Register() {                                                      \
		GetSysFuncs().map3[#name] = &name;                                               \
		AddSysFunc(#name, ret##_TYPE, {t1##_TYPE, t2##_TYPE, t3##_TYPE}, waitable, dev); \
	}                                                                                    \
	typedef int name##_RegisterDummy

#define RegFunc4(name, ret, t1, t2, t3, t4, waitable, dev)                                               \
	Value name(const Value &x1, const Value &x2, const Value &x3, const Value &x4) {                     \
		return name(x1.To<t1##_CTYPE>(), x2.To<t2##_CTYPE>(), x3.To<t3##_CTYPE>(), x4.To<t4##_CTYPE>()); \
	}                                                                                                    \
	static void name##_Register() {                                                                      \
		GetSysFuncs().map4[#name] = &name;                                                               \
		AddSysFunc(#name, ret##_TYPE, {t1##_TYPE, t2##_TYPE, t3##_TYPE, t4##_TYPE}, waitable, dev);      \
	}                                                                                                    \
	typedef int name##_RegisterDummy

#define RegFunc5(name, ret, t1, t2, t3, t4, t5, waitable, dev)                                                                \
	Value name(const Value &x1, const Value &x2, const Value &x3, const Value &x4, const Value &x5) {                         \
		return name(x1.To<t1##_CTYPE>(), x2.To<t2##_CTYPE>(), x3.To<t3##_CTYPE>(), x4.To<t4##_CTYPE>(), x5.To<t5##_CTYPE>()); \
	}                                                                                                                         \
	static void name##_Register() {                                                                                           \
		GetSysFuncs().map5[#name] = &name;                                                                                    \
		AddSysFunc(#name, ret##_TYPE, {t1##_TYPE, t2##_TYPE, t3##_TYPE, t4##_TYPE, t5##_TYPE}, waitable, dev);                \
	}                                                                                                                         \
	typedef int name##_RegisterDummy

} // namespace GK3

#endif
