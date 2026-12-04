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

#include "gk3/Engine/UI/CursorManager.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/UI/Cursor.h"

namespace GK3 {

CursorManager gCursorManager;

void CursorManager::Init()
{
    // Can't do this in constructor b/c Assets might not yet be available.
    mDefaultCursor = gAssetManager.LoadAsset<Cursor>("C_POINT.CUR");
    mHighlightRedCursor = gAssetManager.LoadAsset<Cursor>("C_ZOOM.CUR");
    mHighlightBlueCursor = gAssetManager.LoadAsset<Cursor>("C_ZOOM_2.CUR");
    mWaitCursor = gAssetManager.LoadAsset<Cursor>("C_WAIT.CUR");
}

void CursorManager::Update(float deltaTime)
{
    // If there's a desired cursor, use it.
    if(mDesiredCursor != nullptr)
    {
        // If the desired cursor differs from the active cursor (or animation mode is different), change active cursor.
        if(mActiveCursor == nullptr || mDesiredCursor != mActiveCursor || mDesiredCursorAnimate != mActiveCursor->IsAnimating())
        {
            mActiveCursor = mDesiredCursor;
            mActiveCursor->Activate(mDesiredCursorAnimate);
        }

        // Reset desired cursor tracking vars.
        mDesiredCursor = nullptr;
        mDesiredCursorPriority = -1;
        mDesiredCursorAnimate = true;
    }

    // Update active cursor.
    if(mActiveCursor != nullptr)
    {
        mActiveCursor->Update(deltaTime);
    }
}

void CursorManager::UseDefaultCursor(int priority)
{
    SetDesiredCursor(mDefaultCursor, priority);
}

void CursorManager::UseRedHighlightCursor(int priority)
{
    SetDesiredCursor(mHighlightRedCursor, priority);
}

void CursorManager::UseHighlightCursor(int priority)
{
    // To help visualize interactable objects that are very close to one another,
    // the highlight cursor toggles from red to blue if activated when highlight is already active.
    Cursor* useCursor = mHighlightRedCursor;
    if(mHighlightRedCursor == nullptr || mActiveCursor == mHighlightRedCursor)
    {
        useCursor = mHighlightBlueCursor;
    }
    SetDesiredCursor(useCursor, priority);
}

void CursorManager::UseWaitCursor()
{
    // "Wait" cursor is just the "loading" cursor, but it doesn't animate.
    // It always has a very high priority.
    SetDesiredCursor(mWaitCursor, 100, false);
}

void CursorManager::UseLoadCursor()
{
    // Like the wait cursor, always has a high priority.
    SetDesiredCursor(mWaitCursor, 100);
}

void CursorManager::UseCustomCursor(Cursor* cursor, int priority)
{
    SetDesiredCursor(cursor, priority);
}

void CursorManager::SetDesiredCursor(Cursor* cursor, int priority, bool animate)
{
    // Switch to the passed in cursor if the associated priority is greater or equal to anything we've yet been asked to use.
    if(priority >= mDesiredCursorPriority)
    {
        mDesiredCursor = cursor;
        mDesiredCursorPriority = priority;
        mDesiredCursorAnimate = animate;
    }
}

} // namespace GK3
