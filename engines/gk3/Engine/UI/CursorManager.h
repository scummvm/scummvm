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

// Loading, managing, and choosing which cursors to use.
//
#ifndef GK3_ENGINE_UI_CURSORMANAGER_H
#define GK3_ENGINE_UI_CURSORMANAGER_H

namespace GK3 {

class Cursor;

class CursorManager
{
public:
    void Init();
    void Update(float deltaTime);

    void UseDefaultCursor(int priority = 0);
    void UseRedHighlightCursor(int priority = 0);
    void UseHighlightCursor(int priority = 0);
    void UseWaitCursor();
    void UseLoadCursor();
    void UseCustomCursor(Cursor* cursor, int priority = 0);

    bool IsUsingWaitCursor() const { return mActiveCursor == mWaitCursor; }

private:
    // The cursor that is active and rendering.
    Cursor* mActiveCursor = nullptr;

    // The desired cursor, based on priority amongst potentially many competing game systems.
    // Tracking a desired cursor with priority allows many different systems to request a cursor, but for only one to win out.
    Cursor* mDesiredCursor = nullptr;
    int mDesiredCursorPriority = -1;
    bool mDesiredCursorAnimate = true;

    // Cursors assets used in various situations.
    Cursor* mDefaultCursor = nullptr;
    Cursor* mHighlightRedCursor = nullptr;
    Cursor* mHighlightBlueCursor = nullptr;
    Cursor* mWaitCursor = nullptr;

    // If true, a wait cursor is shown when an action is playing.
    // The game is also non-interactive as a result.
    bool useWaitCursorWhenActionIsPlaying = false;

    void SetDesiredCursor(Cursor* cursor,int priority, bool animate = true);
};

extern CursorManager gCursorManager;

} // namespace GK3

#endif
