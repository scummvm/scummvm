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
#ifndef GK3_ENGINE_PLATFORM_SYSTEMUTIL_H
#define GK3_ENGINE_PLATFORM_SYSTEMUTIL_H

#include <climits>
#include <ctime>
#include <string>

#include "gk3/Engine/Util/Log.h"
#include "gk3/Engine/Platform/Platform.h"

#if defined(PLATFORM_WINDOWS)
#include <Windows.h>
#include <lmcons.h> // for ULEN define
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"
#endif

#if defined(HAVE_UNISTD_H)
#include <unistd.h>

// Linux defines HOST_NAME_MAX, while macOS (and perhaps others) doesn't.
// _POSIX_HOST_NAME_MAX should be defined, so use that if we can, or fall back on a default.
#if !defined(HOST_NAME_MAX) && defined(_POSIX_HOST_NAME_MAX)
    #define HOST_NAME_MAX _POSIX_HOST_NAME_MAX
#elif !defined(HOST_NAME_MAX)
    #define HOST_NAME_MAX 255 // based on _POSIX_HOST_NAME_MAX on macOS
#endif

// Same idea for LOGIN_NAME_MAX.
#if !defined(LOGIN_NAME_MAX) && defined(_POSIX_LOGIN_NAME_MAX)
    #define LOGIN_NAME_MAX _POSIX_LOGIN_NAME_MAX
#elif !defined(LOGIN_NAME_MAX)
    #define LOGIN_NAME_MAX 9 // based on _POSIX_LOGIN_NAME_MAX on macOS
#endif
#endif

namespace GK3 {

namespace SystemUtil
{
    inline std::string GetMachineName()
    {
        #if defined(PLATFORM_WINDOWS)
        {
            const DWORD kBufferSize = MAX_COMPUTERNAME_LENGTH + 1;
            WCHAR computerName[kBufferSize] = { 0 };
            DWORD bufferSize = kBufferSize;
            if(!GetComputerNameW(computerName, &bufferSize))
            {
                Log("Failed to get machine name.");
                return std::string();
            }
            return TextEncode::Utf16ToUtf8(computerName);
        }
        #elif defined(HAVE_UNISTD_H)
        {
            char computerName[HOST_NAME_MAX + 1] = { 0 };
            int res = gethostname(computerName, HOST_NAME_MAX);
            if(res != 0)
            {
                Log("Failed to get machine name.");
                return std::string();
            }
            return std::string(computerName);
        }
        #else
            #error "No implementation for SystemUtil::GetMachineName!"
        #endif
    }

    inline std::string GetCurrentUserName()
    {
        #if defined(PLATFORM_WINDOWS)
        {
            const DWORD kBufferSize = UNLEN + 1;
            WCHAR userName[kBufferSize];
            DWORD bufferSize = kBufferSize;
            if(!GetUserNameW(userName, &bufferSize))
            {
                Log("Failed to get user name.");
                return std::string();
            }
            return TextEncode::Utf16ToUtf8(userName);
        }
        #elif defined(HAVE_UNISTD_H)
        {
            char userName[LOGIN_NAME_MAX + 1] = { 0 };
            int res = getlogin_r(userName, LOGIN_NAME_MAX);
            if(res != 0)
            {
                Log("Failed to get user name.");
                return std::string();
            }
            return std::string(userName);
        }
        #else
            #error "No implementation for SystemUtil::GetCurrentUserName!"
        #endif
    }

    inline void GetTime(uint16_t& year, uint16_t& month, uint16_t& dayOfWeek, uint16_t& day,
                        uint16_t& hour, uint16_t& minute, uint16_t& second, uint16_t& milliseconds)
    {
        #if defined(PLATFORM_WINDOWS)
        {
            SYSTEMTIME time;
            ::GetSystemTime(&time);
            year = time.wYear;
            month = time.wMonth;                // 1-12 range
            dayOfWeek = time.wDayOfWeek;        // 0-6 range (0 is Sunday)
            day = time.wDay;                    // 1-31 range
            hour = time.wHour;                  // 0-23 range
            minute = time.wMinute;              // 0-59 range
            second = time.wSecond;              // 0-59 range
            milliseconds = time.wMilliseconds;  // 0-999 range
        }
        #else
        {
            time_t time = std::time(nullptr);
            std::tm* localTime = std::localtime(&time);
            if(localTime != nullptr)
            {
                year = 1900 + localTime->tm_year;   // years since 1900
                month = localTime->tm_mon + 1;      // +1 for 1-12 range
                dayOfWeek = localTime->tm_wday;     // 0-6 range (0 is Sunday)
                day = localTime->tm_mday;           // 1-31 range
                hour = localTime->tm_hour;          // 0-23 range
                minute = localTime->tm_min;         // 0-59 range
                second = localTime->tm_sec;         // 0-60 range
                milliseconds = 0;                   // not supported
            }
            else
            {
                year = 0;
                month = 0;
                dayOfWeek = 0;
                day = 0;
                hour = 0;
                minute = 0;
                second = 0;
                milliseconds = 0;
            }
        }
        #endif
    }
}

} // namespace GK3

#endif
