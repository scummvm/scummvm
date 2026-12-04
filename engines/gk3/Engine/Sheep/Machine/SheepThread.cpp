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

#include "gk3/Engine/Sheep/Machine/SheepThread.h"

#include "gk3/Engine/Sheep/Machine/SheepVM.h"

namespace GK3 {

void SheepThread::Reset() {
	mContext = nullptr;

	mStack.Clear();

	mCodeOffset = 0;

	mFunctionName.clear();
	mFunctionStartOffset = 0;

	mRunning = false;
	mBlocked = false;

	mWaitCallback = nullptr;
	mWaitCounter = 0;
	mInWaitBlock = false;

	mTag.clear();
}

Common::String SheepThread::GetName() const {
	if (mContext != nullptr) {
		return mContext->GetName() + ":" + mFunctionName;
	}
	return ":" + mFunctionName;
}

Function<void()> SheepThread::AddWait() {
	if (!mInWaitBlock) {
		return nullptr;
	}
	++mWaitCounter;

	NotifyLink *notifyLink = mVirtualMachine->GetNotifyLink();
	notifyLink->thread = this;
	return notifyLink->AddNotify();
}

void SheepThread::RemoveWait() {
	assert(mInWaitBlock);
	assert(mWaitCounter > 0);
	--mWaitCounter;

	if (mBlocked && mWaitCounter == 0) {
		mVirtualMachine->ContinueExecution(this);
	}
}

} // namespace GK3
