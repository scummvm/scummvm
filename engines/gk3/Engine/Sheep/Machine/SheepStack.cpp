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

#include "gk3/Engine/Sheep/Machine/SheepStack.h"

#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Sheep/Machine/SheepVM.h"

// #define SHEEP_DEBUG

namespace GK3 {

SheepValue *SheepStack::Push(SheepValueType type) {
	if (mStackSize >= kMaxStackSize) {
		mFault = true;
		return &mMissing;
	}
	SheepValue *value = &mStack[mStackSize++];
	value->type = type;
	return value;
}

SheepValue &SheepStack::Missing() {
	mFault = true;
	mMissing = SheepValue();
	return mMissing;
}

void SheepStack::PushInt(int val) {
	Push(SheepValueType::Int)->intValue = val;
}

void SheepStack::PushFloat(float val) {
	Push(SheepValueType::Float)->floatValue = val;
}

void SheepStack::PushStringOffset(int val) {
	Push(SheepValueType::String)->intValue = val;
}

void SheepStack::PushString(const char *str) {
	Push(SheepValueType::String)->stringValue = str;
}

SheepValue &SheepStack::Peek(int index) {
	if (index < 0 || index >= mStackSize) {
		return Missing();
	}
	return mStack[mStackSize - 1 - index];
}

SheepValue &SheepStack::Pop() {
	if (mStackSize <= 0) {
		return Missing();
	}
	return mStack[--mStackSize];
}

void SheepStack::Pop(int count) {
	if (count < 0 || count > mStackSize) {
		Missing();
		return;
	}
	mStackSize -= count;
}

void SheepStack::OnPersist(PersistState &ps, SheepVM &vm) {
	// Save/load the stack size.
	ps.Xfer(mStackSize);
	if (mStackSize < 0 || mStackSize > kMaxStackSize) {
		// Corrupt save data. The thread will be stopped when the VM sees the fault.
		mStackSize = 0;
		mFault = true;
		return;
	}

	// Save/load each stack type/value.
	for (int i = 0; i < mStackSize; ++i) {
		ps.Xfer<SheepValueType, int>(mStack[i].type);
		switch (mStack[i].type) {
		case SheepValueType::Void:
			break;
		case SheepValueType::Int:
			ps.Xfer(mStack[i].intValue);
			break;
		case SheepValueType::Float:
			ps.Xfer(mStack[i].floatValue);
			break;
		case SheepValueType::String:
			// String stack values are "const char*", so the pointed to memory must exist somewhere.
			// When saving, this saves the string out. When loading, the VM keeps the loaded string alive.
			Common::String str = mStack[i].GetString();
			ps.Xfer(str);
			if (ps.isLoading()) {
				mStack[i].stringValue = vm.InternString(str);
			}
			break;
		}
	}
}

} // namespace GK3
