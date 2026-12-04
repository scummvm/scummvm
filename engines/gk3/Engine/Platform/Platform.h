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

// Helper for platform-abstraction. Provides a uniform/simplified way
// to detect what platform we're running on.
//
#ifndef GK3_ENGINE_PLATFORM_PLATFORM_H
#define GK3_ENGINE_PLATFORM_PLATFORM_H

#include "BuildEnv.h" // Contains info on what headers are available on this platform

#if defined(__APPLE__)
    #include <TargetConditionals.h>
    #if defined(TARGET_OS_OSX)
        #define PLATFORM_MAC
        #define ENV64
    #else
        #error "Unknown Apple Platform"
    #endif
#elif defined(_WIN32)
    #define PLATFORM_WINDOWS
    #define ENV32
#elif defined(__linux__)
    #define PLATFORM_LINUX
    #define ENV64
#else
    #error "Unknown Platform"
#endif

#endif
