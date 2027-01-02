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

// Splits the text of a Sheep script into tokens for the parser (see sheep.y).
// The scanner keeps global state, so only one script can be scanned at a time.
//
#ifndef GK3_ENGINE_SHEEP_COMPILER_SHEEPSCANNER_H
#define GK3_ENGINE_SHEEP_COMPILER_SHEEPSCANNER_H

#include "common/scummsys.h"

namespace GK3 {

// Starts scanning the given text, which must stay valid until scanning is finished.
void SheepScannerBegin(const char *data, size_t length);

} // namespace GK3

#endif
