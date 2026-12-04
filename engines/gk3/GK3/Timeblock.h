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

// In GK3, progress through the game is measured by what time block you are currently in.
// You can think of it kind of like a level. Once you finish all tasks in one time block, you move to the next.
//
// A timeblock is identified by a day and an hour. A timeblock can be represented in code using
// one of these Timeblock structs, or via a string. You can easily switch from one to the other.
//
#ifndef GK3_GK3_TIMEBLOCK_H
#define GK3_GK3_TIMEBLOCK_H

#include <string>
#include <iostream>

namespace GK3 {

class PersistState;

typedef char AMPM;

class Timeblock
{
public:
    static const AMPM AM = 0;
    static const AMPM PM = 1;

    Timeblock() = default;
    Timeblock(int day, int hour);
    Timeblock(int day, int hour, AMPM amOrPM);
    Timeblock(const std::string& str);

    std::string ToString() const;
    friend std::ostream& operator<< (std::ostream& o, const Timeblock& timeblock);

    bool operator==(const Timeblock& other) const;
    bool operator!=(const Timeblock& other) const;
    bool operator<(const Timeblock& other) const;
    bool operator>(const Timeblock& other) const;
    bool operator<=(const Timeblock& other) const;
    bool operator>=(const Timeblock& other) const;

    int GetDay() const { return mDay; }

    int GetHour24() const { return mHour; }
    int GetHour12() const;

    bool IsAM() const { return mHour < 12; }
    bool IsPM() const { return mHour >= 12; }

    AMPM GetAMPM() const { return IsAM() ? AM : PM; }
    char GetAMPMSuffix() const { return IsAM() ? 'A' : 'P'; }

    #if !defined(TESTS)
    void OnPersist(PersistState& ps);
    #endif

    static void ParseTimeblockRange(const std::string& name, Timeblock& start, Timeblock& end);

private:
    // The day; should be 1+.
    int mDay = 1;

    // The hour; should be 0-23.
    int mHour = 10;
};

} // namespace GK3

#endif
