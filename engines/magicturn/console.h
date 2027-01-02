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

#ifndef MAGICTURN_CONSOLE_H
#define MAGICTURN_CONSOLE_H

#include "gui/debugger.h"

namespace MagicTurn {

class MagicTurnEngine;

class Console : public GUI::Debugger {
public:
	explicit Console(MagicTurnEngine *vm);

private:
	bool Cmd_Info(int argc, const char **argv);
	bool Cmd_Teleport(int argc, const char **argv);
	bool Cmd_ListRooms(int argc, const char **argv);
	bool Cmd_ListObjects(int argc, const char **argv);
	bool Cmd_Var(int argc, const char **argv);
	bool Cmd_ListProcesses(int argc, const char **argv);
	bool Cmd_StartProcess(int argc, const char **argv);
	bool Cmd_StopProcess(int argc, const char **argv);
	bool Cmd_PlaySound(int argc, const char **argv);
	bool Cmd_PlayMusic(int argc, const char **argv);
	bool Cmd_DumpArchive(int argc, const char **argv);

	int getPlayerRoom() const;

	/** Get the number of a process from the first argument, or -1 if it is not valid */
	int parseProcess(int argc, const char **argv);

	MagicTurnEngine *_vm;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_CONSOLE_H
