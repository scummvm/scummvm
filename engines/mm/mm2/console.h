/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#ifndef MM_MM2_CONSOLE_H
#define MM_MM2_CONSOLE_H

#include "gui/debugger.h"

namespace MM {
namespace MM2 {

/**
 * Debugger commands for the running MM2 engine.
 */
class Console : public GUI::Debugger {
public:
	/**
	 * Register the MM2 info command with the ScummVM debugger.
	 */
	Console();

	/**
	 * Leave command cleanup to the debugger base class.
	 */
	~Console() override {}

private:
	/**
	 * Print the engine identification and return true to keep the console open.
	 */
	bool cmdInfo(int argc, const char **argv);
};

} // namespace MM2
} // namespace MM

#endif
