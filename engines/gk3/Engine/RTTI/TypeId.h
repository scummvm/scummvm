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

// A TypeId uniquely identifies a Type that is registered in the Type Database.
// The TypeId for a Type should stay consistent between recompiles, runs of the game, etc.
//
#ifndef GK3_ENGINE_RTTI_TYPEID_H
#define GK3_ENGINE_RTTI_TYPEID_H

#include "common/scummsys.h"

// A type ID is just an integer.
namespace GK3 {

typedef uint32_t TypeId;

// Type ID 0 is reserved for an invalid/unset type.
// It is also used to indicate that we should auto-generate the type ID.
#define INVALID_TYPE_ID 0
#define GENERATE_TYPE_ID 0

// The placeholder base class (see below) uses a special Type ID.
#define NO_BASE_CLASS_TYPE_ID UINT32_MAX

} // namespace GK3

#endif
