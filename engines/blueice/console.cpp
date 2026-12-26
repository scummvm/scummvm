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

#include "blueice/blueice.h"
#include "blueice/console.h"

namespace BlueIce {

Console::Console(BlueIceEngine *vm) : GUI::Debugger(), _vm(vm) {
	registerCmd("room", WRAP_METHOD(Console, Cmd_room));
	registerCmd("pointer", WRAP_METHOD(Console, Cmd_pointer));
	registerCmd("flag", WRAP_METHOD(Console, Cmd_flag));
	registerCmd("var", WRAP_METHOD(Console, Cmd_var));
	registerCmd("marker", WRAP_METHOD(Console, Cmd_marker));
	registerCmd("spark", WRAP_METHOD(Console, Cmd_spark));
}

// The room and the pointer change in the main loop, once the console is closed
bool Console::Cmd_room(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Current room: %d\n", _vm->_room);
		debugPrintf("Usage: %s <room 0..%d>\n", argv[0], kRoomCount - 1);
		return true;
	}
	int room = atoi(argv[1]);
	if (room < 0 || room >= kRoomCount) {
		debugPrintf("Invalid room\n");
		return true;
	}
	_vm->_debugRoom = room;
	return false;
}

bool Console::Cmd_pointer(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Current pointer: %d\n", _vm->_curPointer);
		debugPrintf("Usage: %s <pointer>: hold that pointer (0..%d, %d = info), added to the inventory\n",
		            argv[0], kInventoryCount - 1, kPointerInfo);
		return true;
	}
	int pointer = atoi(argv[1]);
	if ((pointer < 0 || pointer >= kInventoryCount) && pointer != kPointerInfo) {
		debugPrintf("Invalid pointer\n");
		return true;
	}
	_vm->_debugPointer = pointer;
	return false;
}

bool Console::Cmd_flag(int argc, const char **argv) {
	if (argc < 2 || argc > 3) {
		debugPrintf("Usage: %s <flag 0..%d> [<value>]\n", argv[0], kFlagCount - 1);
		return true;
	}
	int flag = atoi(argv[1]);
	if (flag < 0 || flag >= kFlagCount) {
		debugPrintf("Invalid flag\n");
		return true;
	}
	if (argc == 3)
		_vm->_flags[flag] = atoi(argv[2]);
	debugPrintf("Flag %d = %d\n", flag, _vm->_flags[flag]);
	return true;
}

bool Console::Cmd_var(int argc, const char **argv) {
	if (argc < 2 || argc > 3) {
		debugPrintf("Usage: %s <var 0..%d> [<value>]\n", argv[0], kVarCount - 1);
		return true;
	}
	int var = atoi(argv[1]);
	if (var < 0 || var >= kVarCount) {
		debugPrintf("Invalid variable\n");
		return true;
	}
	if (argc == 3)
		_vm->_vars[var] = atoi(argv[2]);
	debugPrintf("Var %d = %d\n", var, _vm->_vars[var]);
	return true;
}

// Map markers shown by the board of room 21. In the game, marker n is placed by picking up the
// scrap of paper in its room, then using it in room 18
bool Console::Cmd_marker(int argc, const char **argv) {
	if (argc == 1) {
		for (int i = 0; i < kMarkerCount; i++)
			debugPrintf("Marker %d (room %d): %s\n", i, kMarkerRoom[i], _vm->_mapMarkers[i] ? "on" : "off");
		debugPrintf("Usage: %s [<marker 0..%d> <0|1>]\n", argv[0], kMarkerCount - 1);
		return true;
	}
	if (argc != 3) {
		debugPrintf("Usage: %s [<marker 0..%d> <0|1>]\n", argv[0], kMarkerCount - 1);
		return true;
	}
	int marker = atoi(argv[1]);
	if (marker < 0 || marker >= kMarkerCount) {
		debugPrintf("Invalid marker\n");
		return true;
	}
	_vm->_mapMarkers[marker] = atoi(argv[2]) ? 1 : 0;
	debugPrintf("Marker %d (room %d): %s\n", marker, kMarkerRoom[marker], _vm->_mapMarkers[marker] ? "on" : "off");
	return true;
}

// Not in the original: shows or hides the spark of a room, as the "mark room" actions do
bool Console::Cmd_spark(int argc, const char **argv) {
	if (argc != 3) {
		debugPrintf("Usage: %s <room 0..%d> <0|1>\n", argv[0], kRoomCount - 1);
		return true;
	}
	int room = atoi(argv[1]);
	if (room < 0 || room >= kRoomCount) {
		debugPrintf("Invalid room\n");
		return true;
	}
	_vm->_roomDone8[room] = atoi(argv[2]) ? 1 : 0;
	debugPrintf("Spark of room %d: %s\n", room, _vm->_roomDone8[room] ? "on" : "off");
	return true;
}

} // End of namespace BlueIce
