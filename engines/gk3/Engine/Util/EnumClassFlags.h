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

// Enum classes are nice, but they don't support use as flags without writing
// a bunch of boilerplate. This macro takes care of that boilerplate!
//
#ifndef GK3_ENGINE_UTIL_ENUMCLASSFLAGS_H
#define GK3_ENGINE_UTIL_ENUMCLASSFLAGS_H


#define ENUM_CLASS_FLAGS(x)                                                 \
inline x operator|(x lhs, x rhs)                                            \
{                                                                           \
    using T = std::underlying_type<x>::type;                                \
    return static_cast<x>(static_cast<T>(lhs) | static_cast<T>(rhs));       \
}                                                                           \
                                                                            \
inline x& operator|=(x& lhs, x rhs)                                         \
{                                                                           \
    lhs = lhs | rhs;                                                        \
    return lhs;                                                             \
}                                                                           \
                                                                            \
inline x operator&(x lhs, x rhs)                                            \
{                                                                           \
    using T = std::underlying_type<x>::type;                                \
    return static_cast<x>(static_cast<T>(lhs) & static_cast<T>(rhs));       \
}                                                                           \
                                                                            \
inline x& operator&=(x& lhs, x rhs)                                         \
{                                                                           \
    lhs = lhs & rhs;                                                        \
    return lhs;                                                             \
}                                                                           \
                                                                            \
inline x operator~(x rhs)                                                   \
{                                                                           \
    using T = std::underlying_type<x>::type;                                \
    return static_cast<x>(~static_cast<T>(rhs));                            \
}

#endif
