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

#include "common/file.h"
#include "common/serializer.h"
#include "common/textconsole.h"

#include "magicturn/game.h"
#include "magicturn/script.h"

namespace MagicTurn {

Script::Script(Game &game) : _game(game), _turn(0), _lastKey(0) {
	loadCode();
	loadProcesses();
	loadVariables();
	loadSavedBlocks();
}

void Script::loadCode() {
	Common::File file;
	if (!file.open("bee_c.mbc"))
		error("Could not open bee_c.mbc");
	_code.resize(file.size());
	file.read(_code.data(), _code.size());
}

void Script::loadProcesses() {
	Common::File file;
	if (!file.open("bee_p.mbc"))
		error("Could not open bee_p.mbc");
	for (int32 startPc = file.readSint32LE(); startPc >= 0; startPc = file.readSint32LE()) {
		Process process;
		process.startPc = startPc;
		process.pc = file.readUint32LE();
		process.cleanupPc = file.readUint32LE();
		process.state = (ProcessState)file.readSByte();
		file.skip(3);
		process.parent = file.readSint32LE();
		process.isFast = file.readUint32LE() != 0;
		process.stackFrames.push_back(0);
		if (file.eos() || process.parent != -1)
			error("Invalid process %d in bee_p.mbc", _processes.size());
		_processes.push_back(process);
	}
}

// bee_v.mbc has two tables with a fixed size: the named variables, and the variables to be saved.
// The last field of each table contains the number of used entries.
static const uint kVariableTableSize = 1024;
static const uint kVariableEntrySize = 52;
static const uint kSavedBlockTableSize = 8192;
static const uint kSavedBlockEntrySize = 8;

void Script::loadVariables() {
	const uint kNameOffset = 26;
	Common::File file;
	if (!file.open("bee_v.mbc"))
		error("Could not open bee_v.mbc");
	file.seek(kVariableTableSize * kVariableEntrySize - 4);
	const uint32 count = file.readUint32LE();
	if (count >= kVariableTableSize)
		error("Too many variables in bee_v.mbc: %d", count);
	for (uint i = 0; i < count; i++) {
		file.seek(i * kVariableEntrySize);
		Variable variable;
		variable.address = file.readUint32LE();
		variable.isFloat = file.readByte() == 'F';
		const Common::String process = file.readString();
		file.seek(i * kVariableEntrySize + kNameOffset);
		_variables[process + "." + file.readString()] = variable;
	}
}

void Script::loadSavedBlocks() {
	const uint kTableOffset = kVariableTableSize * kVariableEntrySize;
	Common::File file;
	if (!file.open("bee_v.mbc"))
		error("Could not open bee_v.mbc");
	file.seek(kTableOffset + kSavedBlockTableSize * kSavedBlockEntrySize - 4);
	const uint32 count = file.readUint32LE();
	if (count >= kSavedBlockTableSize)
		error("Too many saved blocks in bee_v.mbc: %d", count);
	file.seek(kTableOffset);
	_savedBlocks.resize(count);
	for (SavedBlock &block : _savedBlocks) {
		block.address = file.readUint32LE();
		block.size = file.readUint32LE();
	}
}

void Script::syncGame(Common::Serializer &s) {
	syncState(s);
	s.syncAsUint32LE(_turn);
	s.syncAsSint32LE(_lastKey);
}

Object *Script::getObject(int number) const {
	return _game._world.getObject(number);
}

void Script::runProcesses() {
	_turn++;
	if (_game._input.pressedKey)
		_lastKey = _game._input.pressedKey;
	for (uint i = 0; i < _processes.size(); i++) {
		if (_turn % kSlowProcessInterval == 0 || _processes[i].isFast)
			runProcess(i);
	}
}

void Script::startProcess(int number, int parent) {
	const int kProcessSpider = 113;
	const int kProcessSpiderExit = 118;

	// WORKAROUND: The player can fly to the door of the spider before the cockroach takes them there. The spider should
	// send them away, but its process only starts with the cockroach, and the original waits for it forever.
	if (number == kProcessSpiderExit)
		startProcess(kProcessSpider, -1);
	if (number == kProcessSpider && getProcess(number).state == kStateRunning)
		return;

	Interpreter::startProcess(number, parent);
}

void Script::executeOpcode(byte opcode) {
	const int kProcessInventory = 166;

	// WORKAROUND: When the player uses an item somewhere, the original forgets to store where. Mr. Twaddler then
	// answers with the text of another place, or with one that does not exist.
	if (opcode == kOpStartIndirect && _currentProcess == kProcessInventory)
		setValue(getVariable("main.chpoint").address, getValue(getVariable("inventory.pt")));

	Interpreter::executeOpcode(opcode);
}

} // End of namespace MagicTurn
