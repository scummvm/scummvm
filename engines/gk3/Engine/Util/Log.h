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

// "Log" and "Logf" are engine replacements for printf.
// In addition to printing to standard output, they also print to a shared log file.
//
// Logging is thread-safe. Logs from different threads at the same time should display correctly.
//
#ifndef GK3_ENGINE_UTIL_LOG_H
#define GK3_ENGINE_UTIL_LOG_H

namespace GK3 {

void Log(const char *message);
void Logf(const char *format, ...);

} // namespace GK3

#endif
