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

#include "gk3/Engine/Sheep/Machine/SheepVM.h"

#include "common/textconsole.h"
#include "common/memstream.h"

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Sheep/SheepScript.h"
#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

namespace {
// SysFunc return types, as encoded in sheep (and by the call instructions): 0 = void, 1 = int, 2 = float, 3 = string.
// Note that void functions return an int.
Value DefaultValue(char type) {
	switch (type) {
	case 2:
		return Value(0.0f);
	case 3:
		return Value(Common::String());
	default:
		return Value(0);
	}
}

bool HasType(const Value &value, char type) {
	switch (type) {
	case 2:
		return value.Is<float>();
	case 3:
		return value.Is<Common::String>();
	default:
		return value.Is<int>();
	}
}
} // namespace

Common::String SheepInstance::GetName() {
	if (mSheepScript != nullptr) {
		return mSheepScript->GetNameNoExtension();
	}
	return "";
}

Function<void()> NotifyLink::AddNotify() {
	// static int idCounter = 0;
	// id = idCounter++;
	// stopwatch.Reset();

	notified = false;
	return [this]() { OnNotify(); };
}

void NotifyLink::OnNotify() {
	// Here's the key/whole point to a NotifyLink: the callback is ignored if no SheepThread is set.
	// This allows systems outside Sheep to work without having to worry about whether a SheepThread is still running or not.
	if (thread != nullptr) {
		thread->RemoveWait();
		thread = nullptr;
	}
	notified = true;
}

SheepVM::~SheepVM() {
	for (auto &instance : mSheepInstances) {
		delete instance;
	}
	for (auto &thread : mSheepThreads) {
		delete thread;
	}
	for (auto &notifyLink : mNotifyLinks) {
		delete notifyLink;
	}
}

SheepThreadId SheepVM::Execute(SheepScript *script, Function<void()> finishCallback, const Common::String &tag) {
	// We need a valid script.
	if (script == nullptr) {
		if (finishCallback != nullptr) {
			finishCallback();
		}
		return 0;
	}

	// This function assumes a byte offset of 0, which is just the first function in the SheepScript.
	// Try to ascertain what the function name is...
	const Common::String *firstFuncName = script->GetFunctionAtOffset(0);

	// Execute from bytecode offset 0. There should always be a valid function name, but if not, fallback on a generic "X$".
	SheepThread *thread = StartExecution(GetInstance(script), 0, (firstFuncName != nullptr ? *firstFuncName : "X$"), finishCallback, tag);
	return thread->mId;
}

SheepThreadId SheepVM::Execute(SheepScript *script, const Common::String &functionName, Function<void()> finishCallback, const Common::String &tag) {
	// We need a valid script.
	if (script == nullptr) {
		if (finishCallback != nullptr) {
			finishCallback();
		}
		return 0;
	}

	// Get bytecode offset for this function. If less than zero,
	// it means the function doesn't exist, and we've got to fail out.
	int bytecodeOffset = script->GetFunctionOffset(functionName);
	if (bytecodeOffset < 0) {
		warning("SheepVM: couldn't find function '%s'", functionName.c_str());
		if (finishCallback != nullptr) {
			finishCallback();
		}
		return 0;
	}

	// Execute at bytecode offset.
	SheepThread *thread = StartExecution(GetInstance(script), bytecodeOffset, functionName, finishCallback, tag);
	return thread->mId;
}

bool SheepVM::Evaluate(SheepScript *script, int n, int v) {
	// Get an execution context.
	SheepInstance *instance = GetInstance(script);
	if (instance == nullptr) {
		return false;
	}

	// For NVC evaluation logic, scripts can use built-in variables $n and $v.
	// These variables refer to whatever the current noun and current verb are, using an int identifier.
	// Pass these values in, but only if the context can support them.
	if (instance->mVariables.size() > 0 && instance->mVariables[0].type == SheepValueType::Int) {
		instance->mVariables[0].intValue = n;
	}
	if (instance->mVariables.size() > 1 && instance->mVariables[1].type == SheepValueType::Int) {
		instance->mVariables[1].intValue = v;
	}

	// Execute the script, per usual.
	SheepThread *thread = StartExecution(instance, 0, "X$", nullptr, "");

	// If stack is empty, return false.
	if (thread->mStack.Size() == 0) {
		return false;
	}

	// Check the top item on the stack and return true or false based on that.
	SheepValue &result = thread->mStack.Pop();
	if (result.type == SheepValueType::Int) {
		return result.intValue != 0;
	} else if (result.type == SheepValueType::Float) {
		return !MathUtil::AreEqual(result.floatValue, 0.0f);
	} else if (result.type == SheepValueType::String) {
		return !result.GetString().empty();
	}

	// Default to false.
	return false;
}

void SheepVM::StopExecution(const Common::String &tag) {
	// Find all running threads with this tag, and stop them!
	// Wait callbacks can start more threads, so index into the array (it may grow), and only look at threads that existed at the start.
	const size_t threadCount = mSheepThreads.size();
	for (size_t i = 0; i < threadCount; ++i) {
		SheepThread *thread = mSheepThreads[i];
		if (thread->mRunning && thread->mTag.equalsIgnoreCase(tag)) {
			gReportManager->Log("SheepMachine", "Sheep " + thread->GetName() + " is exiting");
			thread->mRunning = false;

			// A SysFunc can stop the thread that called it. In that case, the thread is still executing, and ContinueExecution
			// will notice it is no longer running as soon as the SysFunc returns, and will finish the thread itself.
			if (!thread->mExecuting) {
				FinishThread(thread);
			}
		}
	}
}

void SheepVM::FinishThread(SheepThread *thread) {
	// Thread is no longer using execution context.
	if (thread->mContext != nullptr) {
		thread->mContext->mReferenceCount--;
	}

	// If the thread was stopped prematurely, decouple any NotifyLinks still in progress.
	// The NotifyLink will still wait for its callback, but with no attached thread, it'll take no action.
	for (auto &notifyLink : mNotifyLinks) {
		if (notifyLink->thread == thread) {
			notifyLink->thread = nullptr;
		}
	}

	// Call the wait callback - someone might have been waiting for this thread to finish.
	// Sometimes, important things are waiting for a Sheep to finish (like the Action system), even if it's stopped prematurely.
	// The callback is cleared first so it can't be called twice, and it comes last since it may start other threads (even reuse this one).
	if (thread->mWaitCallback != nullptr) {
		auto callback = thread->mWaitCallback;
		thread->mWaitCallback = nullptr;
		callback();
	}
}

bool SheepVM::IsAnyThreadRunning() const {
	for (SheepThread *thread : mSheepThreads) {
		if (thread->mRunning) {
			return true;
		}
	}
	return false;
}

bool SheepVM::IsThreadRunning(SheepThreadId id) const {
	for (SheepThread *thread : mSheepThreads) {
		if (thread->mId == id) {
			return thread->mRunning;
		}
	}
	return false;
}

void SheepVM::OnPersist(PersistState &ps) {
	// This can be a bit difficult to reason about if you aren't familiar with the Sheep VM.
	// Usually, when someone saves a game, there are NO sheep threads running.
	// Sheep threads are mainly used during cutscenes, UNLESS there is some background scene logic using them.
	// In those cases, the thread will ALWAYS be blocked here!
	// Since SheepVM runs on a single thread, if THIS code is running, the threads MUST be blocked.

	// Calculate how many running & blocked threads exist - save/load that count.
	int runningThreadCount = 0;
	if (ps.isSaving()) {
		for (SheepThread *thread : mSheepThreads) {
			if (thread->mRunning && thread->mBlocked) {
				++runningThreadCount;
			}
		}
	}
	ps.Xfer(runningThreadCount);
	if (ps.isLoading() && (runningThreadCount < 0 || !ps.CheckCount(static_cast<uint64>(runningThreadCount)))) {
		ps.SetFailed();
		return;
	}

	// If saving, iterate each running & blocked thread, saving out its state.
	// If loading, load each running & blocked thread in turn and start it executing.
	if (ps.isSaving()) {
		for (SheepThread *thread : mSheepThreads) {
			if (thread->mRunning && thread->mBlocked) {
				// We need the following to successfully restart a script on load:
				// 1) The SheepScript asset that was running.
				// 2) The code offset of the start of the current wait block. We restart execution from here.
				// 3) The name of the function being executed (somewhat optional, but for completeness).
				// 4) The tag for the thread (so it stops at the appropriate time).
				// 5) The stack of values.
				SheepScript *script = thread->mContext->mSheepScript;
				ps.Xfer(script);

				int codeOffset = thread->mWaitBlockCodeOffset;
				ps.Xfer(codeOffset);

				Common::String functionName = thread->mFunctionName;
				ps.Xfer(functionName);

				Common::String tag = thread->mTag;
				ps.Xfer(tag);

				thread->mStack.OnPersist(ps, *this);
			}
		}
	} else {
		for (int i = 0; i < runningThreadCount; ++i) {
			// Load in all the data that was saved previously.
			SheepScript *script = nullptr;
			ps.Xfer(script);

			int codeOffset = 0;
			ps.Xfer(codeOffset);

			Common::String functionName;
			ps.Xfer(functionName);

			Common::String tag;
			ps.Xfer(tag);

			if (ps.HasFailed()) {
				return;
			}

			// If the script can't be found, there is nothing to restart. But the saved stack is still in the stream, so read past it.
			if (script == nullptr) {
				warning("SheepVM: saved sheep '%s' has no script", functionName.c_str());
				SheepStack discardedStack;
				discardedStack.OnPersist(ps, *this);
				continue;
			}

			// Create a thread with this script/tag/function-name at the desired code offset.
			SheepThread *thread = CreateThread(GetInstance(script), codeOffset, functionName, nullptr, tag);

			// Restore the thread's stack.
			thread->mStack.OnPersist(ps, *this);

			// We're recreating a thread that was already running, so set running to true.
			// NOTEABLY, we do not set blocked/inWaitBlock to true -
			// we've loaded AT THE START of a wait block, so the thread is about to enter a wait block and set these.
			thread->mRunning = true;

			// Continue the thread's execution.
			ContinueExecution(thread);
		}
	}
}

SheepInstance *SheepVM::GetInstance(SheepScript *script) {
	// Don't create without a valid script.
	if (script == nullptr) {
		return nullptr;
	}

	// If an instance already exists for this SheepScript, AND it is actively being used (reference count > 0), reuse that instance!
	// This is important so that function calls within the same SheepScript persist variables.
	// TODO: The condition *may* be even more strict than this (e.g. only if same SheepScript and called from SheepThread running this context).
	for (auto &instance : mSheepInstances) {
		if (instance->mSheepScript == script && instance->mReferenceCount > 0) {
			return instance;
		}
	}

	// No active instance to use, so try to reuse an instance that is no longer being used.
	SheepInstance *context = nullptr;
	for (auto &instance : mSheepInstances) {
		if (instance->mReferenceCount == 0) {
			context = instance;
			break;
		}
	}

	// Create a new instance if we have to.
	if (context == nullptr) {
		context = new SheepInstance();
		mSheepInstances.push_back(context);
	}

	// Cache SheepScript associated with this context.
	context->mSheepScript = script;

	// Create NEW variables for assignment during execution.
	// This is VERY important so the SheepScript has correct vars with correct initial values.
	context->mVariables = script->GetVariables();
	return context;
}

SheepThread *SheepVM::GetIdleThread() {
	// Recycle a previously used thread, if possible.
	SheepThread *useThread = nullptr;
	for (auto &thread : mSheepThreads) {
		if (!thread->mRunning && !thread->mExecuting) {
			useThread = thread;
			break;
		}
	}

	// If needed, create a new thread instead.
	if (useThread == nullptr) {
		useThread = new SheepThread();
		useThread->mVirtualMachine = this;
		mSheepThreads.push_back(useThread);
	}

	// Make sure thread is in a default state and return.
	useThread->Reset();
	return useThread;
}

NotifyLink *SheepVM::GetNotifyLink() {
	// Try to reuse an existing notify link, if possible.
	NotifyLink *toUse = nullptr;
	for (auto &notifyLink : mNotifyLinks) {
		// A NotifyLink is available if it has no Thread attached, AND it is in the notified state.
		// If no thread, but not notified, it is still in use b/c we're waiting for some system to call back.
		if (notifyLink->thread == nullptr && notifyLink->notified) {
			toUse = notifyLink;
			break;
		}
	}

	// Create a new one if needed.
	if (toUse == nullptr) {
		toUse = new NotifyLink();
		mNotifyLinks.push_back(toUse);
	}
	return toUse;
}

const char *SheepVM::InternString(const Common::String &str) {
	auto it = mStrings.find(str);
	if (it == mStrings.end()) {
		mStrings.setVal(str, true);
		it = mStrings.find(str);
	}
	return it->_key.c_str();
}

Value SheepVM::CallSysFunc(SheepThread *thread, SysFuncImport *sysImport, char returnType) {
	// Number on top of stack is argument count.
	int argCount = thread->mStack.Pop().intValue;

	// Retrieve system function declaration for the system function import.
	// We need the full declaration to know whether this is a waitable function!
	SysFunc *sysFunc = GetSysFunc(sysImport);
	if (sysFunc == nullptr) {
		warning("SheepVM: sheep uses undeclared function '%s'", sysImport->name.c_str());
		thread->mStack.Pop(argCount);
		return DefaultValue(returnType);
	}

	// Make sure the argument count matches the argument count from the system function declaration.
	if (argCount != static_cast<int>(sysFunc->argumentTypes.size())) {
		warning("SheepVM: function '%s' called with %d arguments, but it takes %d", sysFunc->name.c_str(), argCount, static_cast<int>(sysFunc->argumentTypes.size()));
		thread->mStack.SetFault();
		return DefaultValue(returnType);
	}

	// Retrieve the arguments, of the expected types, from the stack.
	Common::Array<Value> args;
	for (int i = 0; i < argCount; i++) {
		SheepValue &sheepValue = thread->mStack.Peek(argCount - 1 - i);
		int argType = sysFunc->argumentTypes[i];
		switch (argType) {
		case 1:
			args.push_back(sheepValue.GetInt());
			break;
		case 2:
			args.push_back(sheepValue.GetFloat());
			break;
		case 3:
			args.push_back(sheepValue.GetString());
			break;
		default:
			warning("SheepVM: invalid arg type %d", (int)argType);
			args.push_back(0);
			break;
		}
	}
	thread->mStack.Pop(argCount);

	// Based on argument count, call the appropriate function variant.
	Value v = DefaultValue(returnType);
	switch (argCount) {
	case 0:
		v = GK3::CallSysFunc(sysFunc->name);
		break;
	case 1:
		v = GK3::CallSysFunc(sysFunc->name, args[0]);
		break;
	case 2:
		v = GK3::CallSysFunc(sysFunc->name, args[0], args[1]);
		break;
	case 3:
		v = GK3::CallSysFunc(sysFunc->name, args[0], args[1], args[2]);
		break;
	case 4:
		v = GK3::CallSysFunc(sysFunc->name, args[0], args[1], args[2], args[3]);
		break;
	case 5:
		v = GK3::CallSysFunc(sysFunc->name, args[0], args[1], args[2], args[3], args[4]);
		break;
	case 6:
		v = GK3::CallSysFunc(sysFunc->name, args[0], args[1], args[2], args[3], args[4], args[5]);
		break;
	default:
		warning("SheepVM: unimplemented arg count %d", (int)argCount);
		break;
	}

	// The result has to match the call instruction, or the caller would read it as the wrong type.
	if (!HasType(v, returnType)) {
		warning("SheepVM: function '%s' returned a value of the wrong type", sysFunc->name.c_str());
		v = DefaultValue(returnType);
	}

	// Output a general execution exception if we encountered a problem in the sys func call.
	if (mExecutionError) {
		gReportManager->Log("Error", Common::String::format("An error occurred while executing %s", thread->GetName().c_str()));
		mExecutionError = false;
	}

	// Return result of sys func call.
	return v;
}

SheepThread *SheepVM::CreateThread(SheepInstance *instance, int bytecodeOffset, const Common::String &functionName, Function<void()> finishCallback, const Common::String &tag) {
	// Create a sheep thread to perform the execution.
	SheepThread *thread = GetIdleThread();
	thread->mContext = instance;
	thread->mWaitCallback = finishCallback;
	thread->mCodeOffset = bytecodeOffset;

	// Assign a unique execution ID.
	thread->mId = mNextExecutionId;
	++mNextExecutionId;

	// Save the tag so we can identify later.
	thread->mTag = tag;

	// Save name and start offset (for debugging/info).
	thread->mFunctionName = functionName;
	thread->mFunctionStartOffset = bytecodeOffset;

	// The thread is using this execution context.
	instance->mReferenceCount++;
	return thread;
}

SheepThread *SheepVM::StartExecution(SheepInstance *instance, int bytecodeOffset, const Common::String &functionName, Function<void()> finishCallback, const Common::String &tag) {
	// A valid execution context is required.
	if (instance == nullptr) {
		if (finishCallback != nullptr) {
			finishCallback();
		}
		return nullptr;
	}

	// Create a sheep thread to perform the execution.
	SheepThread *thread = CreateThread(instance, bytecodeOffset, functionName, finishCallback, tag);

	// Start the thread of execution.
	ContinueExecution(thread);
	return thread;
}

void SheepVM::ContinueExecution(SheepThread *thread) {
	// Store previous thread and set passed in thread as the currently executing thread.
	SheepThread *prevThread = mCurrentThread;
	mCurrentThread = thread;
	thread->mExecuting = true;

	// Sheep is either being created/started, or was released from a wait block.
	if (!thread->mRunning) {
		thread->mRunning = true;
		gReportManager->Log("SheepMachine", "Sheep " + thread->GetName() + " created and starting");
	} else if (thread->mInWaitBlock) {
		thread->mBlocked = false;
		thread->mInWaitBlock = false;
		gReportManager->Log("SheepMachine", "Sheep " + thread->GetName() + " released at line -1");
	}

	// Get instance/script we'll be using.
	SheepInstance *instance = thread->mContext;
	SheepScript *script = instance->mSheepScript;

	// Get bytecode and generate a binary reader for easier parsing.
	uint8_t *bytecode = script->GetBytecode();
	int bytecodeLength = script->GetBytecodeLength();

	// Create reader for the bytecode.
	Common::MemoryReadStream reader(bytecode, bytecodeLength);

	// Skip ahead to desired offset.
	reader.skip(thread->mCodeOffset);

	// Read each byte in turn, interpret and execute the instruction.
	bool stopReading = false;
	while (!stopReading) {
		// Bad bytecode (or save data) can break the stack or the call being made. If so, we have to give up on this thread.
		if (thread->mStack.HasFault()) {
			warning("SheepVM: stopping sheep %s due to an execution error", thread->GetName().c_str());
			gReportManager->Log("Error", Common::String::format("An error occurred while executing %s", thread->GetName().c_str()));
			thread->mRunning = false;
			break;
		}

		// Read instruction.
		char instruction = reader.readByte();

		// Break when read instruction fails (perhaps due to reading past end of file/mem stream).
		if (reader.eos()) {
			break;
		}

		// Perform the action associated with each instruction.
		switch ((SheepInstruction)instruction) {
		case SheepInstruction::SitnSpin: {
			// No-op; do nothing.
			break;
		}
		case SheepInstruction::Yield: {
			// Not totally sure what this instruction does.
			// Maybe it yields sheep execution until next frame?
			stopReading = true;
			break;
		}
		case SheepInstruction::CallSysFunctionV: {
			int functionIndex = reader.readSint32LE();
			SysFuncImport *sysFunc = script->GetSysImport(functionIndex);
			if (sysFunc == nullptr) {
				warning("SheepVM: invalid function index %d", (int)functionIndex);
				thread->mStack.SetFault();
				break;
			}

			// Execute the system function.
			Value value = CallSysFunc(thread, sysFunc, 0);

			// Though this is void return, we still push type of "shpvoid" onto stack.
			// The compiler generates an extra "Pop" instruction after a CallSysFunctionV.
			// This matches how the original game's compiler generated instructions!
			thread->mStack.PushInt(value.To<shpvoid>());
			break;
		}
		case SheepInstruction::CallSysFunctionI: {
			int functionIndex = reader.readSint32LE();
			SysFuncImport *sysFunc = script->GetSysImport(functionIndex);
			if (sysFunc == nullptr) {
				warning("SheepVM: invalid function index %d", (int)functionIndex);
				thread->mStack.SetFault();
				break;
			}

			// Execute the system function.
			Value value = CallSysFunc(thread, sysFunc, 1);

			// Push the int result onto the stack.
			thread->mStack.PushInt(value.To<int>());
			break;
		}
		case SheepInstruction::CallSysFunctionF: {
			int functionIndex = reader.readSint32LE();
			SysFuncImport *sysFunc = script->GetSysImport(functionIndex);
			if (sysFunc == nullptr) {
				warning("SheepVM: invalid function index %d", (int)functionIndex);
				thread->mStack.SetFault();
				break;
			}

			// Execute the system function.
			Value value = CallSysFunc(thread, sysFunc, 2);

			// Push the float result onto the stack.
			thread->mStack.PushFloat(value.To<float>());
			break;
		}
		case SheepInstruction::CallSysFunctionS: {
			int functionIndex = reader.readSint32LE();
			SysFuncImport *sysFunc = script->GetSysImport(functionIndex);
			if (sysFunc == nullptr) {
				warning("SheepVM: invalid function index %d", (int)functionIndex);
				thread->mStack.SetFault();
				break;
			}

			// Execute the system function.
			Value value = CallSysFunc(thread, sysFunc, 3);

			// Push the string result onto the stack. Stack strings are pointers, so the string has to be stored somewhere that outlives this value.
			thread->mStack.PushString(InternString(value.To<Common::String>()));
			break;
		}
		case SheepInstruction::Branch: {
			int branchAddress = reader.readSint32LE();
			reader.seek(branchAddress);
			break;
		}
		case SheepInstruction::BranchGoto: {
			int branchAddress = reader.readSint32LE();
			reader.seek(branchAddress);
			break;
		}
		case SheepInstruction::BranchIfZero: {
			// Regardless of whether we do branch, we need to pull
			// the branch address from the reader.
			int branchAddress = reader.readSint32LE();

			// If top item on stack is zero, we will branch.
			// This operation also pops off the stack.
			SheepValue &result = thread->mStack.Pop();
			if (result.intValue == 0) {
				reader.seek(branchAddress);
			}
			break;
		}
		case SheepInstruction::BeginWait: {
			thread->mInWaitBlock = true;
			thread->mWaitBlockCodeOffset = reader.pos() - 1;
			break;
		}
		case SheepInstruction::EndWait: {
			// If waiting on one or more WAIT-able functions, we need to STOP thread execution for now!
			// We will resume this thread's execution once we get enough wait callbacks.
			if (thread->mWaitCounter > 0) {
				thread->mBlocked = true;
				stopReading = true;
			} else {
				thread->mInWaitBlock = false;
			}
			break;
		}
		case SheepInstruction::ReturnV: {
			// This means we've reached the end of the executing function.
			// So, we just return to the caller, for realz.
			thread->mRunning = false;
			stopReading = true;
			break;
		}
		case SheepInstruction::StoreI: {
			int varIndex = reader.readSint32LE();
			if (varIndex >= 0 && varIndex < (int)instance->mVariables.size() && instance->mVariables[varIndex].type == SheepValueType::Int) {
				SheepValue &value = thread->mStack.Pop();
				instance->mVariables[varIndex].intValue = value.intValue;
			} else {
				thread->mStack.SetFault();
			}
			break;
		}
		case SheepInstruction::StoreF: {
			int varIndex = reader.readSint32LE();
			if (varIndex >= 0 && varIndex < (int)instance->mVariables.size() && instance->mVariables[varIndex].type == SheepValueType::Float) {
				SheepValue &value = thread->mStack.Pop();
				instance->mVariables[varIndex].floatValue = value.floatValue;
			} else {
				thread->mStack.SetFault();
			}
			break;
		}
		case SheepInstruction::StoreS: {
			int varIndex = reader.readSint32LE();
			if (varIndex >= 0 && varIndex < (int)instance->mVariables.size() && instance->mVariables[varIndex].type == SheepValueType::String) {
				SheepValue &value = thread->mStack.Pop();
				instance->mVariables[varIndex].stringValue = value.stringValue;
			} else {
				thread->mStack.SetFault();
			}
			break;
		}
		case SheepInstruction::LoadI: {
			int varIndex = reader.readSint32LE();
			if (varIndex >= 0 && varIndex < (int)instance->mVariables.size() && instance->mVariables[varIndex].type == SheepValueType::Int) {
				thread->mStack.PushInt(instance->mVariables[varIndex].intValue);
			} else {
				thread->mStack.SetFault();
			}
			break;
		}
		case SheepInstruction::LoadF: {
			int varIndex = reader.readSint32LE();
			if (varIndex >= 0 && varIndex < (int)instance->mVariables.size() && instance->mVariables[varIndex].type == SheepValueType::Float) {
				thread->mStack.PushFloat(instance->mVariables[varIndex].floatValue);
			} else {
				thread->mStack.SetFault();
			}
			break;
		}
		case SheepInstruction::LoadS: {
			int varIndex = reader.readSint32LE();
			if (varIndex >= 0 && varIndex < (int)instance->mVariables.size() && instance->mVariables[varIndex].type == SheepValueType::String) {
				thread->mStack.PushString(instance->mVariables[varIndex].stringValue);
			} else {
				thread->mStack.SetFault();
			}
			break;
		}
		case SheepInstruction::PushI: {
			int int1 = reader.readSint32LE();
			thread->mStack.PushInt(int1);
			break;
		}
		case SheepInstruction::PushF: {
			float float1 = reader.readFloatLE();
			thread->mStack.PushFloat(float1);
			break;
		}
		case SheepInstruction::PushS: {
			int stringConstOffset = reader.readSint32LE();
			thread->mStack.PushStringOffset(stringConstOffset);
			break;
		}
		case SheepInstruction::GetString: {
			SheepValue &offsetValue = thread->mStack.Pop();
			Common::String *stringPtr = script->GetStringConst(offsetValue.intValue);
			if (stringPtr != nullptr) {
				thread->mStack.PushString(stringPtr->c_str());
			} else {
				thread->mStack.PushString("");
			}
			break;
		}
		case SheepInstruction::Pop: {
			thread->mStack.Pop(1);
			break;
		}
		case SheepInstruction::AddI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 + int2);
			break;
		}
		case SheepInstruction::AddF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushFloat(float1 + float2);
			break;
		}
		case SheepInstruction::SubtractI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 - int2);
			break;
		}
		case SheepInstruction::SubtractF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushFloat(float1 - float2);
			break;
		}
		case SheepInstruction::MultiplyI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 * int2);
			break;
		}
		case SheepInstruction::MultiplyF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushFloat(float1 * float2);
			break;
		}
		case SheepInstruction::DivideI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			// If dividing by zero, we'll spit out an error and just put a zero on the stack.
			if (int2 == -1) {
				// Dividing by -1 is a negation. Doing it with the division operator is undefined for the smallest int.
				thread->mStack.PushInt(static_cast<int>(0u - static_cast<uint32>(int1)));
			} else if (int2 != 0) {
				thread->mStack.PushInt(int1 / int2);
			} else {
				warning("SheepVM: divide by zero");
				thread->mStack.PushInt(0);
			}
			break;
		}
		case SheepInstruction::DivideF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			// If dividing by zero, we'll spit out an error and just put a zero on the stack.
			if (!MathUtil::AreEqual(float2, 0.0f)) {
				thread->mStack.PushFloat(float1 / float2);
			} else {
				warning("SheepVM: divide by zero");
				thread->mStack.PushFloat(0.0f);
			}
			break;
		}
		case SheepInstruction::NegateI: {
			thread->mStack.Peek(0).intValue *= -1;
			break;
		}
		case SheepInstruction::NegateF: {
			thread->mStack.Peek(0).floatValue *= -1.0f;
			break;
		}
		case SheepInstruction::IsEqualI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 == int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsEqualF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(MathUtil::AreEqual(float1, float2) ? 1 : 0);
			break;
		}
		case SheepInstruction::IsNotEqualI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 != int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsNotEqualF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(!MathUtil::AreEqual(float1, float2) ? 1 : 0);
			break;
		}
		case SheepInstruction::IsGreaterI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 > int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsGreaterF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(float1 > float2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsLessI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 < int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsLessF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(float1 < float2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsGreaterEqualI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 >= int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsGreaterEqualF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(float1 >= float2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsLessEqualI: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 <= int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IsLessEqualF: {
			float float1 = thread->mStack.Peek(1).floatValue;
			float float2 = thread->mStack.Peek(0).floatValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(float1 <= float2 ? 1 : 0);
			break;
		}
		case SheepInstruction::IToF: {
			int index = reader.readSint32LE();
			SheepValue &value = thread->mStack.Peek(index);

			value.floatValue = value.intValue;
			value.type = SheepValueType::Float;
			break;
		}
		case SheepInstruction::FToI: {
			int index = reader.readSint32LE();
			SheepValue &value = thread->mStack.Peek(index);

			value.intValue = value.floatValue;
			value.type = SheepValueType::Int;
			break;
		}
		case SheepInstruction::Modulo: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			// Like division, modulo by zero is an error (and gives zero). Modulo by -1 is always zero, but is undefined for the smallest int.
			if (int2 == 0) {
				warning("SheepVM: modulo by zero");
			}
			thread->mStack.PushInt(int2 == 0 || int2 == -1 ? 0 : int1 % int2);
			break;
		}
		case SheepInstruction::And: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 && int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::Or: {
			int int1 = thread->mStack.Peek(1).intValue;
			int int2 = thread->mStack.Peek(0).intValue;
			thread->mStack.Pop(2);

			thread->mStack.PushInt(int1 || int2 ? 1 : 0);
			break;
		}
		case SheepInstruction::Not: {
			int int1 = thread->mStack.Peek(0).intValue;

			thread->mStack.Peek(0).intValue = (int1 == 0 ? 1 : 0);
			break;
		}
		case SheepInstruction::DebugBreakpoint: {
			// TODO: Break in Xcode/VS.
			break;
		}
		default: {
			warning("SheepVM: unaccounted for sheep instruction %d", (int)instruction);
			break;
		}
		}

		// If thread is no longer running, we should stop executing instructions.
		if (!thread->mRunning) {
			break;
		}
	}

	// Update thread's code offset value.
	thread->mCodeOffset = reader.pos();

	// If reached end of file, assume the thread is no longer running.
	if (reader.eos()) {
		thread->mRunning = false;
	}

	// If thread is no longer running, notify anyone who was waiting for the thread to finish.
	// If we get here and the thread IS running, it means the thread was blocked due to a wait!
	if (!thread->mRunning) {
		gReportManager->Log("SheepMachine", "Sheep " + thread->GetName() + " is exiting");

		// Release the thread's context and notify anyone who was waiting for it to finish.
		FinishThread(thread);
	} else if (thread->mInWaitBlock) {
		gReportManager->Log("SheepMachine", "Sheep " + thread->GetName() + " is blocked at line -1");
	} else {
		gReportManager->Log("SheepMachine", "Sheep " + thread->GetName() + " is in some weird unexpected state!");
	}

	// Restore previously executing thread.
	thread->mExecuting = false;
	mCurrentThread = prevThread;
}

} // namespace GK3
