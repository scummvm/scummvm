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

#ifndef BLUEICE_CONSOLE_H
#define BLUEICE_CONSOLE_H

#include "gui/debugger.h"

namespace BlueIce {

class BlueIceEngine;

// Not in the original: debug console (Ctrl+Alt+D)
class Console : public GUI::Debugger {
public:
	explicit Console(BlueIceEngine *vm);
	~Console() override {}

private:
	BlueIceEngine *_vm;

	bool Cmd_room(int argc, const char **argv);
	bool Cmd_pointer(int argc, const char **argv);
	bool Cmd_flag(int argc, const char **argv);
	bool Cmd_var(int argc, const char **argv);
	bool Cmd_marker(int argc, const char **argv);
	bool Cmd_spark(int argc, const char **argv);
};

} // End of namespace BlueIce

#endif // BLUEICE_CONSOLE_H
