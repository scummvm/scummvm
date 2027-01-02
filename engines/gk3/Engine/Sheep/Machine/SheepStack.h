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

// A stack of Sheep values.
//
#ifndef GK3_ENGINE_SHEEP_MACHINE_SHEEPSTACK_H
#define GK3_ENGINE_SHEEP_MACHINE_SHEEPSTACK_H

#include "gk3/Engine/Sheep/Machine/SheepValue.h"

namespace GK3 {

class PersistState;
class SheepVM;

// The value stack for a Sheep thread.
// Compiled bytecode isn't trusted: an overflow or underflow doesn't touch memory outside the stack,
// it just sets a fault flag (the offending operation does nothing, and values read in its place are zero).
// The VM checks the flag between instructions and stops the thread with an error.
struct SheepStack {
public:
	void PushInt(int val);
	void PushFloat(float val);
	void PushStringOffset(int val);
	void PushString(const char *str);

	// Index 0 is the top of the stack.
	SheepValue &Peek(int index = 0);
	SheepValue &Pop();
	void Pop(int count);

	int Size() const { return mStackSize; }
	void Clear() {
		mStackSize = 0;
		mFault = false;
	}

	bool HasFault() const { return mFault; }
	void SetFault() { mFault = true; }

	// String values loaded from a save are interned in the VM, so they outlive the stack.
	void OnPersist(PersistState &ps, SheepVM &vm);

private:
	static const int kMaxStackSize = 1024;
	int mStackSize = 0;
	bool mFault = false;
	SheepValue mStack[kMaxStackSize];

	// Stands in for values that don't exist (see above).
	SheepValue mMissing;

	SheepValue *Push(SheepValueType type);
	SheepValue &Missing();
};

} // namespace GK3

#endif
