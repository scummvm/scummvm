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

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

#include "common/textconsole.h"

#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

SysFuncs &GetSysFuncs() {
	// Since Sheep APIs are now defined across compilation units, global variable init order is undefined.
	// Use static-local to get around that and control init order.
	static SysFuncs sysFuncs;
	return sysFuncs;
}

size_t CalcHashForSysFunc(const SysFuncImport &sysImport) {
	// This is a variation of Bernstein hash, also called djb2.
	// Original uses values 5381/33 instead of 17/31.
	// It's actually unknown why these values result in a good hash...hope it works out!
	size_t res = 17;
	Common::String lowerName = sysImport.name;
	lowerName.toLowercase();
	res = res * 31 + Common::Hash<Common::String>()(lowerName);
	res = res * 31 + static_cast<size_t>(sysImport.argumentTypes.size());
	for (auto &argType : sysImport.argumentTypes) {
		res = res * 31 + static_cast<size_t>(argType);
	}
	return res;
}

void AddSysFunc(const Common::String &name, char retType, std::initializer_list<char> argTypes, bool waitable, bool dev) {
	SysFunc sysFunc;
	sysFunc.name = name;
	sysFunc.returnType = retType;
	for (auto argType : argTypes) {
		sysFunc.argumentTypes.push_back(argType);
	}
	sysFunc.waitable = waitable;
	sysFunc.devOnly = dev;

	SysFuncs &sysFuncs = GetSysFuncs();
	sysFuncs.sysFuncs.push_back(sysFunc);

	// Store a mapping from name and hash to index in the vector of system functions.
	// We can't store references because Common::Array can move items around on us during population of the vector.
	Common::String lowerName = name;
	lowerName.toLowercase();
	sysFuncs.nameToSysFunc[lowerName] = (int)sysFuncs.sysFuncs.size() - 1;
	sysFuncs.hashToSysFunc[CalcHashForSysFunc(sysFunc)] = (int)sysFuncs.sysFuncs.size() - 1;
}

SysFunc *GetSysFunc(const Common::String &name) {
	auto it = GetSysFuncs().nameToSysFunc.find(name);
	if (it != GetSysFuncs().nameToSysFunc.end()) {
		return &GetSysFuncs().sysFuncs[it->_value];
	}
	return nullptr;
}

SysFunc *GetSysFunc(const SysFuncImport *sysImport) {
	size_t hash = CalcHashForSysFunc(*sysImport);
	auto it = GetSysFuncs().hashToSysFunc.find(hash);
	if (it != GetSysFuncs().hashToSysFunc.end()) {
		return &GetSysFuncs().sysFuncs[it->_value];
	}
	return nullptr;
}

Value CallSysFunc(const Common::String &name) {
	auto &map0 = GetSysFuncs().map0;
	auto it = map0.find(name);
	if (it != map0.end()) {
		return it->_value(0);
	} else {
		warning("SheepSysFunc: couldn't find SysFunc0 '%s'", name.c_str());
		return Value(0);
	}
}

Value CallSysFunc(const Common::String &name, const Value &x1) {
	auto &map1 = GetSysFuncs().map1;
	auto it = map1.find(name);
	if (it != map1.end()) {
		return it->_value(x1);
	} else {
		warning("SheepSysFunc: couldn't find SysFunc1 '%s'", name.c_str());
		return Value(0);
	}
}

Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2) {
	auto &map2 = GetSysFuncs().map2;
	auto it = map2.find(name);
	if (it != map2.end()) {
		return it->_value(x1, x2);
	} else {
		warning("SheepSysFunc: couldn't find SysFunc2 '%s'", name.c_str());
		return Value(0);
	}
}

Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3) {
	auto &map3 = GetSysFuncs().map3;
	auto it = map3.find(name);
	if (it != map3.end()) {
		return it->_value(x1, x2, x3);
	} else {
		warning("SheepSysFunc: couldn't find SysFunc3 '%s'", name.c_str());
		return Value(0);
	}
}

Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3, const Value &x4) {
	auto &map4 = GetSysFuncs().map4;
	auto it = map4.find(name);
	if (it != map4.end()) {
		return it->_value(x1, x2, x3, x4);
	} else {
		warning("SheepSysFunc: couldn't find SysFunc4 '%s'", name.c_str());
		return Value(0);
	}
}

Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3, const Value &x4, const Value &x5) {
	auto &map5 = GetSysFuncs().map5;
	auto it = map5.find(name);
	if (it != map5.end()) {
		return it->_value(x1, x2, x3, x4, x5);
	} else {
		warning("SheepSysFunc: couldn't find SysFunc5 '%s'", name.c_str());
		return Value(0);
	}
}

Value CallSysFunc(const Common::String &name, const Value &x1, const Value &x2, const Value &x3,
				  const Value &x4, const Value &x5, const Value &x6) {
	auto &map6 = GetSysFuncs().map6;
	auto it = map6.find(name);
	if (it != map6.end()) {
		return it->_value(x1, x2, x3, x4, x5, x6);
	} else {
		warning("SheepSysFunc: couldn't find SysFunc6 '%s'", name.c_str());
		return Value(0);
	}
}

void ExecError() {
	gSheepManager->FlagExecutionError();
}

const Common::String &GetSheepTag() {
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	assert(currentThread != nullptr);
	return currentThread->mTag;
}

Function<void()> AddWait() {
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (currentThread != nullptr) {
		return currentThread->AddWait();
	}
	return nullptr;
}

} // namespace GK3
