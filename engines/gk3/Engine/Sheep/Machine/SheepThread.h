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

// Sheep is (currently) single-threaded. But each "thread" represents a
// different bytecode sequence at a different state of execution.
//
#ifndef GK3_ENGINE_SHEEP_MACHINE_SHEEPTHREAD_H
#define GK3_ENGINE_SHEEP_MACHINE_SHEEPTHREAD_H

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"

#include "gk3/Engine/Sheep/Machine/SheepStack.h"

namespace GK3 {

class SheepVM;
struct SheepInstance;

// A handle/ID for a specific SheepThread execution.
// Allows external systems to store/query thread state without being able to muck around with state variables.
typedef uint64_t SheepThreadId;

struct SheepThread {
	// Reference to this thread's virtual machine.
	SheepVM *mVirtualMachine = nullptr;

	// The sheep instance attached to this thread.
	// Encapsulates SheepScript to run, as well as current variable state.
	SheepInstance *mContext = nullptr;

	// Each thread has its own stack.
	SheepStack mStack;

	// Current code offset for attached sheep (aka the instruction pointer).
	int mCodeOffset = 0;

	// Info about the function being executed (mainly for debugging).
	Common::String mFunctionName;
	int mFunctionStartOffset = 0;

	// If true, this thread is executing the attached sheep.
	// This is still "true" while "waiting" on something else.
	bool mRunning = false;

	// If true, the VM is in the middle of executing this thread's instructions (ContinueExecution is on the call stack).
	// A thread in this state can be stopped (mRunning becomes false), but it can't be recycled or released until execution returns.
	bool mExecuting = false;

	// If true, the thread is currently blocked.
	// This happens when we're in a wait block, but not all waitable things have returned yet.
	bool mBlocked = false;

	// If set, some other thread is waiting for this thread to complete before continuing.
	// Could happen if some sheep "waits" on a system function.
	Function<void()> mWaitCallback = nullptr;

	// The number of "things" this thread is waiting on.
	// When exiting a wait block, thread execution will be blocked until this counter reaches zero.
	int mWaitCounter = 0;

	// If true, the thread is executing code inside a wait block.
	// Before exiting the wait block, all waited upon functions must complete.
	bool mInWaitBlock = false;

	// Purely to support save/load code - the code offset of the last "BeginWait" instruction.
	int mWaitBlockCodeOffset = 0;

	// A tag allows executing threads to be identified/categorized/grouped. Currently used to stop a set of threads prematurely.
	// Tags are inherited - if a thread starts another thread, that "child" thread gets the same tag.
	// (this is similar to the "owning layer" in the original game, but a bit more generalized)
	Common::String mTag;

	// A "thread ID" is a unique number assigned to each executing thread.
	// Threads are reused, but each time a thread is used, it is guaranteed to have a unique ID that never repeats.
	SheepThreadId mId = 0;

	void Reset();

	Common::String GetName() const;

	Function<void()> AddWait();
	void RemoveWait();

	// TODO
	//  owning layer?
	//  debug info?
	//  is preloading only?
};

} // namespace GK3

#endif
