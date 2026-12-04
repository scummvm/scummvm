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

#include "gk3/Engine/Util/Log.h"

#include "common/debug.h"
#include "common/str.h"
#include "common/textconsole.h"

#include "gk3/debug.h"

namespace GK3 {

void Log(const char *message) {
	debugC(1, kDebugLog, "%s", message);
}

void LogWarning(const char *message) {
	warning("%s", message);
}

void Logf(const char *format, ...) {
	va_list args;
	va_start(args, format);
	Common::String message = Common::String::vformat(format, args);
	va_end(args);
	Log(message.c_str());
}

} // namespace GK3
