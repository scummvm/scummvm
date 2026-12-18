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

// Some cross-platform helper functions for querying the system.
//
// NOTE: under ScummVM, system queries go through OSystem. Machine and user names aren't available, so fixed names are used.
//
#ifndef GK3_ENGINE_PLATFORM_SYSTEMUTIL_H
#define GK3_ENGINE_PLATFORM_SYSTEMUTIL_H

#include "common/str.h"

#include "common/system.h"

namespace GK3 {

namespace SystemUtil {
inline Common::String GetMachineName() {
	return "ScummVM";
}

inline Common::String GetCurrentUserName() {
	return "Player";
}

inline void GetTime(uint16_t &year, uint16_t &month, uint16_t &dayOfWeek, uint16_t &day,
					uint16_t &hour, uint16_t &minute, uint16_t &second, uint16_t &milliseconds) {
	TimeDate time;
	g_system->getTimeAndDate(time);
	year = 1900 + time.tm_year; // years since 1900
	month = time.tm_mon + 1;    // +1 for 1-12 range
	dayOfWeek = time.tm_wday;   // 0-6 range (0 is Sunday)
	day = time.tm_mday;         // 1-31 range
	hour = time.tm_hour;        // 0-23 range
	minute = time.tm_min;       // 0-59 range
	second = time.tm_sec;       // 0-59 range
	milliseconds = 0;           // not supported
}
} // namespace SystemUtil

} // namespace GK3

#endif
