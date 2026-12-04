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

// A set of flags.
//
#ifndef GK3_ENGINE_UTIL_FLAGSET_H
#define GK3_ENGINE_UTIL_FLAGSET_H

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class FlagSet
{
public:
    bool Get(const std::string& flag) const;
    void Set(const std::string& flag);
    void Clear(const std::string& flag);
    void Toggle(const std::string& flag);

    void Dump(const std::string& label = "") const;

    std::string_set_ci& GetFlags() { return mFlags; }

private:
    // The flags.
    std::string_set_ci mFlags;
};

} // namespace GK3

#endif
