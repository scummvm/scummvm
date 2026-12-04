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

#include <cassert>

#include "gk3/Engine/Sheep/Machine/SheepValue.h"

namespace GK3 {

class PersistState;

struct SheepStack
{
public:
    void PushInt(int val);
    void PushFloat(float val);
    void PushStringOffset(int val);
    void PushString(const char* str);

    SheepValue& Peek() { assert(mStackSize > 0); return mStack[mStackSize - 1]; }
    SheepValue& Peek(int index) { assert(mStackSize > 0 && index < mStackSize); return mStack[mStackSize - 1 - index]; }
    SheepValue& Pop();
    void Pop(int count);

    int Size() const { return mStackSize; }
    void Clear() { mStackSize = 0; }

    void OnPersist(PersistState& ps);

private:
    static const int kMaxStackSize = 1024;
    int mStackSize = 0;
    SheepValue mStack[kMaxStackSize];
};

} // namespace GK3

#endif
