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

// Manager for compiling and executing sheep scripts.
// Handles complexities of async callbacks, waiting, multithreading, etc.
//
#ifndef GK3_ENGINE_SHEEP_SHEEPMANAGER_H
#define GK3_ENGINE_SHEEP_SHEEPMANAGER_H

#include "gk3/Engine/Sheep/Compiler/SheepCompiler.h"
#include "gk3/Engine/Sheep/Machine/SheepVM.h"

namespace GK3 {

class PersistState;

class SheepManager
{
public:
    void Init();

    // Compilation - convert text-based SheepScript to a compiled SheepScript.
    SheepScript* Compile(const char* filePath);
    SheepScript* Compile(const std::string& name, const std::string& sheep);
    SheepScript* Compile(const std::string& name, std::istream& stream);

    // Execution - execute a compiled SheepScript.
    SheepThreadId Execute(SheepScript* script, std::function<void()> finishCallback, const std::string& tag = "");
    SheepThreadId Execute(SheepScript* script, const std::string& functionName, std::function<void()> finishCallback, const std::string& tag = "");

    // Evaluation - special form of SheepScript; only boolean logic is allowed, must evaluate to true or false. Waiting/callbacks are not allowed.
    SheepScript* CompileEval(const std::string& sheep);
    bool Evaluate(SheepScript* script);
    bool Evaluate(SheepScript* script, int n, int v);

    // VM Manipulation
    void StopExecution(const std::string& tag) { mVirtualMachine.StopExecution(tag); }
    void FlagExecutionError() { mVirtualMachine.FlagExecutionError(); }

    // VM State Queries
    SheepThread* GetCurrentThread() const { return mVirtualMachine.GetCurrentThread(); }
    bool IsAnyThreadRunning() const { return mVirtualMachine.IsAnyThreadRunning(); }
    bool IsThreadRunning(SheepThreadId threadId) const { return mVirtualMachine.IsThreadRunning(threadId); }

    void OnPersist(PersistState& ps);

private:
    // Executes binary bytecode sheep scripts.
    SheepVM mVirtualMachine;
};

extern SheepManager gSheepManager;

} // namespace GK3

#endif
