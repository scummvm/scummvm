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

#include "common/algorithm.h"
#include "common/archive.h"

#include "magicturn/console.h"
#include "magicturn/game.h"
#include "magicturn/magicturn.h"
#include "magicturn/nresarchive.h"

namespace MagicTurn {

Console::Console(MagicTurnEngine *vm) : GUI::Debugger(), _vm(vm) {
	registerCmd("info", WRAP_METHOD(Console, Cmd_Info));
	registerCmd("teleport", WRAP_METHOD(Console, Cmd_Teleport));
	registerCmd("listRooms", WRAP_METHOD(Console, Cmd_ListRooms));
	registerCmd("listObjects", WRAP_METHOD(Console, Cmd_ListObjects));
	registerCmd("var", WRAP_METHOD(Console, Cmd_Var));
	registerCmd("listProcesses", WRAP_METHOD(Console, Cmd_ListProcesses));
	registerCmd("startProcess", WRAP_METHOD(Console, Cmd_StartProcess));
	registerCmd("stopProcess", WRAP_METHOD(Console, Cmd_StopProcess));
	registerCmd("playSound", WRAP_METHOD(Console, Cmd_PlaySound));
	registerCmd("playMusic", WRAP_METHOD(Console, Cmd_PlayMusic));
	registerCmd("dumpArchive", WRAP_METHOD(Console, Cmd_DumpArchive));
}

int Console::getPlayerRoom() const {
	const World &world = _vm->_game->_world;
	const Object &player = *world.getObject(World::kPlayer);
	return world.getHouse().findRoom(player.position, player.room);
}

bool Console::Cmd_Info(int argc, const char **argv) {
	const World &world = _vm->_game->_world;
	const Object &player = *world.getObject(World::kPlayer);
	debugPrintf("Game: %s\n", _vm->getGameId().c_str());
	debugPrintf("Room: %s\n", world.getHouse().getRoom(getPlayerRoom()).name.c_str());
	debugPrintf("Position: %.1f %.1f %.1f\n", player.position.x(), player.position.y(), player.position.z());
	debugPrintf("Heading, pitch and roll: %.2f %.2f %.2f\n", player.angles.x(), player.angles.y(), player.angles.z());
	debugPrintf("The player %s move\n", _vm->_game->_playerControl ? "can" : "can not");
	return true;
}

bool Console::Cmd_Teleport(int argc, const char **argv) {
	if (argc != 4) {
		debugPrintf("Usage: %s <x> <y> <z>\n", argv[0]);
		return true;
	}

	Object &player = *_vm->_game->_world.getObject(World::kPlayer);
	player.position.set(atof(argv[1]), atof(argv[2]), atof(argv[3]));
	player.room = -1;
	return false;
}

bool Console::Cmd_ListRooms(int argc, const char **argv) {
	const House &house = _vm->_game->_world.getHouse();
	Common::StringArray names;
	for (uint i = 0; i < house.getRoomCount(); i++)
		names.push_back(house.getRoom(i).name);
	debugPrintColumns(names);
	return true;
}

bool Console::Cmd_ListObjects(int argc, const char **argv) {
	if (argc > 2) {
		debugPrintf("Usage: %s [room]\n", argv[0]);
		return true;
	}

	const World &world = _vm->_game->_world;
	const House &house = world.getHouse();
	int room = getPlayerRoom();
	if (argc == 2) {
		for (room = house.getRoomCount() - 1; room >= 0; room--) {
			if (house.getRoom(room).name.equalsIgnoreCase(argv[1]))
				break;
		}
		if (room < 0) {
			debugPrintf("Unknown room %s\n", argv[1]);
			return true;
		}
	}

	debugPrintf("Objects in %s:\n", house.getRoom(room).name.c_str());
	for (uint i = World::kFirstObject; i < world.getObjectCount(); i++) {
		const Object *object = world.getObject(i);
		if (!object || object->room != room)
			continue;
		debugPrintf("%3d: model %s, kind %d, position %.1f %.1f %.1f%s\n", i, world.getModel(object->model)->getName().c_str(),
				world.getObjectKind(i), object->position.x(), object->position.y(), object->position.z(),
				object->visible ? "" : ", not visible");
	}
	return true;
}

bool Console::Cmd_Var(int argc, const char **argv) {
	Script &script = _vm->_game->_script;
	if (argc > 3) {
		debugPrintf("Usage:\n");
		debugPrintf("%s : list the variables\n", argv[0]);
		debugPrintf("%s <name> : show a variable\n", argv[0]);
		debugPrintf("%s <name> <value> : change a variable\n", argv[0]);
		return true;
	}
	if (argc == 1) {
		Common::StringArray names;
		for (const auto &variable : script._variables)
			names.push_back(variable._key);
		Common::sort(names.begin(), names.end());
		debugPrintColumns(names);
		return true;
	}
	if (!script._variables.contains(argv[1])) {
		debugPrintf("Unknown variable %s\n", argv[1]);
		return true;
	}

	const Script::Variable &variable = script.getVariable(argv[1]);
	Script::Value value = script.getValue(variable);
	if (argc == 3) {
		value.intValue = atoi(argv[2]);
		value.floatValue = atof(argv[2]);
		script.setValue(variable.address, value);
	}
	if (value.isFloat)
		debugPrintf("%s = %f\n", argv[1], value.floatValue);
	else
		debugPrintf("%s = %d\n", argv[1], value.intValue);
	return true;
}

bool Console::Cmd_ListProcesses(int argc, const char **argv) {
	const Common::Array<Script::Process> &processes = _vm->_game->_script._processes;
	for (uint i = 0; i < processes.size(); i++) {
		const Script::Process &process = processes[i];
		if (process.state == Script::kStateRunning)
			debugPrintf("%3d: address %x, parent %d%s\n", i, process.pc, process.parent, process.isFast ? ", fast" : "");
	}
	return true;
}

int Console::parseProcess(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: %s <process>\n", argv[0]);
		return -1;
	}
	const int process = atoi(argv[1]);
	if (process < 0 || (uint)process >= _vm->_game->_script._processes.size()) {
		debugPrintf("Invalid process %s\n", argv[1]);
		return -1;
	}
	return process;
}

bool Console::Cmd_StartProcess(int argc, const char **argv) {
	const int process = parseProcess(argc, argv);
	if (process < 0)
		return true;
	_vm->_game->_script.startProcess(process, -1);
	return false;
}

bool Console::Cmd_StopProcess(int argc, const char **argv) {
	const int process = parseProcess(argc, argv);
	if (process < 0)
		return true;
	_vm->_game->_script.stopProcess(process);
	return false;
}

bool Console::Cmd_PlaySound(int argc, const char **argv) {
	const bool isVoice = argc == 3 && !scumm_stricmp(argv[2], "voice");
	if (argc != 2 && !isVoice) {
		debugPrintf("Usage: %s <number> [voice]\n", argv[0]);
		return true;
	}

	const SoundManager::SoundType type = isVoice ? SoundManager::kSoundTypeVoice : SoundManager::kSoundTypeEffect;
	_vm->_game->_soundManager.playSound(atoi(argv[1]), World::kPlayer, type, 1000.0f, 2000.0f);
	return false;
}

bool Console::Cmd_PlayMusic(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: %s <CD track>\n", argv[0]);
		return true;
	}

	_vm->_game->_soundManager.playMusic(atoi(argv[1]));
	return false;
}

bool Console::Cmd_DumpArchive(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: %s <library>, for example textures.lib\n", argv[0]);
		return true;
	}

	const Common::Path filename(argv[1]);
	if (!SearchMan.hasFile(filename)) {
		debugPrintf("Could not find %s\n", argv[1]);
		return true;
	}

	NResArchive archive(filename);
	const Common::Path directory = Common::Path("dumps").join(filename);
	const Common::Error error = archive.dumpArchive(directory);
	if (error.getCode() == Common::kNoError)
		debugPrintf("The files are in %s\n", directory.toString(Common::Path::kNativeSeparator).c_str());
	else
		debugPrintf("Could not extract the files: %s\n", error.getDesc().c_str());
	return true;
}

} // End of namespace MagicTurn
