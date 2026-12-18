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

// Game timers enable a noun/verb action to execute after some time has passed.
// These timers can persist between scenes, so they need to be somewhere centralized that persists across scene loads.
//
#ifndef GK3_GK3_GAMETIMERS_H
#define GK3_GK3_GAMETIMERS_H

#include "common/str.h"

namespace GK3 {

class PersistState;

namespace GameTimers {
void Update(float deltaTime);
void Reset();
void Set(const Common::String &noun, const Common::String &verb, float seconds);

void OnPersist(PersistState &ps);
} // namespace GameTimers

} // namespace GK3

#endif
