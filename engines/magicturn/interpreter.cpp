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

#include "common/debug.h"
#include "common/endian.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "magicturn/detection.h"
#include "magicturn/interpreter.h"
#include "magicturn/object.h"
#include "magicturn/serializer.h"

namespace MagicTurn {

Interpreter::Interpreter() : _pc(0), _currentProcess(0) {
}

void Interpreter::syncValue(Common::Serializer &s, Value &value) {
	s.syncAsByte(value.isFloat);
	s.syncAsSint32LE(value.intValue);
	s.syncAsFloatLE(value.floatValue);
	s.syncAsSint32LE(value.address);
}

byte *Interpreter::getData(uint32 address, uint32 size) {
	if (address > _code.size() || size > _code.size() - address)
		error("Invalid address %x in process %d", address, _currentProcess);
	return &_code[address];
}

byte Interpreter::readByte() {
	return *getData(_pc++, 1);
}

int16 Interpreter::readInt16() {
	_pc += 2;
	return READ_LE_INT16(getData(_pc - 2, 2));
}

uint32 Interpreter::readUint32() {
	_pc += 4;
	return READ_LE_UINT32(getData(_pc - 4, 4));
}

bool Interpreter::readIsFloat() {
	const byte type = readByte();
	if (type != 'I' && type != 'F')
		error("Invalid type %d at %x in process %d", type, _pc - 1, _currentProcess);
	return type == 'F';
}

Interpreter::Value Interpreter::getValue(uint32 address, bool isFloat) {
	const byte *data = getData(address, 4);
	Value value;
	value.isFloat = isFloat;
	value.address = address;
	if (isFloat)
		value.floatValue = READ_LE_FLOAT32(data);
	else
		value.intValue = READ_LE_INT32(data);
	return value;
}

void Interpreter::setValue(uint32 address, const Value &value) {
	byte *data = getData(address, 4);
	if (value.isFloat)
		WRITE_LE_FLOAT32(data, value.floatValue);
	else
		WRITE_LE_INT32(data, value.intValue);
}

const Interpreter::Variable &Interpreter::getVariable(const Common::String &name) const {
	if (!_variables.contains(name))
		error("Unknown variable %s", name.c_str());
	return _variables[name];
}

// The texts can contain the values of variables, for example "%Imain.money". "_name" is the same as "main.name".
Common::String Interpreter::expandVariables(const Common::String &text) {
	Common::String result;
	for (uint i = 0; i < text.size(); i++) {
		if (!text.substr(i).hasPrefix("%I") && !text.substr(i).hasPrefix("%F")) {
			result += text[i];
			continue;
		}
		const bool isFloat = text[i + 1] == 'F';
		Common::String name;
		while (i + 2 < text.size() && (Common::isAlnum(text[i + 2]) || text[i + 2] == '_' || text[i + 2] == '.'))
			name += text[i++ + 2];
		i++;
		if (name.hasPrefix("_"))
			name = "main." + name.substr(1);
		const Value value = getValue(getVariable(name));
		result += isFloat ? Common::String::format("%f", value.toFloat()) : Common::String::format("%d", value.toInt());
	}
	return result;
}

void Interpreter::push(const Value &value) {
	_processes[_currentProcess].stack.push_back(value);
}

void Interpreter::pushInt(int32 number) {
	Value value;
	value.intValue = number;
	push(value);
}

void Interpreter::pushFloat(float number) {
	Value value;
	value.isFloat = true;
	value.floatValue = number;
	push(value);
}

void Interpreter::pushVector(const Math::Vector3d &vector) {
	for (int i = 0; i < 3; i++)
		pushFloat(vector.getValue(i));
}

Interpreter::Value Interpreter::pop() {
	Common::Array<Value> &stack = _processes[_currentProcess].stack;
	if (stack.empty())
		error("Stack underflow at %x in process %d", _pc, _currentProcess);
	const Value value = stack.back();
	stack.pop_back();
	return value;
}

Math::Vector3d Interpreter::popVector() {
	Math::Vector3d vector;
	for (int i = 2; i >= 0; i--)
		vector.setValue(i, popFloat());
	return vector;
}

// Pop the number of something that is going to be deleted, and reset its variable to -1
int32 Interpreter::popHandle() {
	Value value = pop();
	const int32 handle = value.toInt();
	if (value.address >= 0) {
		value.intValue = -1;
		value.floatValue = -1.0f;
		setValue(value.address, value);
	}
	return handle;
}

Interpreter::Process &Interpreter::getProcess(int number) {
	if (number < 0 || (uint)number >= _processes.size())
		error("Invalid process %d", number);
	return _processes[number];
}

void Interpreter::runProcess(int number) {
	Process &process = _processes[number];
	if (process.state != kStateRunning)
		return;
	_currentProcess = number;
	_pc = process.pc;
	for (int parent = process.parent; parent >= 0; parent = _processes[parent].parent) {
		if (_processes[parent].state == kStatePaused)
			return;
		if (_processes[parent].state == kStateEnded) {
			_pc = process.cleanupPc;
			break;
		}
	}

	// The longest turns only have a few thousand instructions
	const uint kMaxInstructionCount = 1000000;
	for (uint i = 0; i < kMaxInstructionCount; i++) {
		const byte opcode = readByte();
		if (opcode == kOpYield) {
			process.pc = _pc;
			return;
		}
		if (opcode == kOpEnd) {
			debugC(1, kDebugScript, "Process %d ends", number);
			process.state = kStateEnded;
			process.callStack.clear();
			return;
		}
		executeOpcode(opcode);
	}
	error("Infinite loop in process %d", number);
}

void Interpreter::startProcess(int number, int parent) {
	debugC(1, kDebugScript, "Process %d starts process %d", _currentProcess, number);
	Process &process = getProcess(number);
	process.state = kStateRunning;
	process.pc = process.startPc;
	process.parent = parent;
	process.stack.clear();
	process.stackFrames.resize(1);
	process.callStack.clear();
}

void Interpreter::stopProcess(int number) {
	debugC(1, kDebugScript, "Process %d stops process %d", _currentProcess, number);
	Process &process = getProcess(number);
	process.pc = process.cleanupPc;
}

void Interpreter::executeOpcode(byte opcode) {
	Process &process = _processes[_currentProcess];
	switch (opcode) {
	case kOpClearStack:
		process.stack.resize(process.stackFrames.back());
		break;
	case kOpComma:
		break;

	case kOpVariable: {
		const bool isFloat = readIsFloat();
		push(getValue(readUint32(), isFloat));
		break;
	}
	case kOpArrayElement: {
		const bool isFloat = readIsFloat();
		const uint32 address = readUint32();
		push(getValue(address + popInt() * 4, isFloat));
		break;
	}
	case kOpConstant: {
		const bool isFloat = readIsFloat();
		push(getValue(_pc, isFloat));
		_pc += 4;
		break;
	}
	case kOpKernelCall:
		kernelCall(readByte());
		break;

	case kOpJump:
		_pc = readUint32();
		break;
	case kOpJumpIfFalse: {
		const uint32 address = readUint32();
		if (!popInt())
			_pc = address;
		break;
	}
	case kOpCall: {
		const uint32 address = readUint32();
		process.callStack.push_back(_pc);
		_pc = address;
		break;
	}
	case kOpCallIndirect:
		process.callStack.push_back(_pc);
		_pc = popInt();
		break;
	case kOpReturn:
		if (process.callStack.empty()) {
			_pc = process.startPc;
		} else {
			_pc = process.callStack.back();
			process.callStack.pop_back();
		}
		break;
	case kOpEnterFunction:
		process.stackFrames.push_back(process.stack.size());
		break;
	case kOpLeaveFunction:
		if (process.stackFrames.size() == 1)
			error("Unexpected end of function at %x in process %d", _pc, _currentProcess);
		process.stackFrames.pop_back();
		break;
	case kOpParameter:
		opParameter();
		break;

	case kOpSetFast:
		process.isFast = true;
		break;
	case kOpSetSlow:
		process.isFast = false;
		break;
	case kOpStart:
		startProcess(readInt16(), -1);
		break;
	case kOpStartIndirect:
		startProcess(popInt(), -1);
		break;
	case kOpStartChild:
		startProcess(readInt16(), _currentProcess);
		break;
	case kOpStartChildIndirect:
		startProcess(popInt(), _currentProcess);
		break;
	case kOpStop:
		stopProcess(readInt16());
		break;
	case kOpStopIndirect:
		stopProcess(popInt());
		break;
	case kOpPause:
		getProcess(readInt16()).state = kStatePaused;
		break;
	case kOpPauseIndirect:
		getProcess(popInt()).state = kStatePaused;
		break;
	case kOpResume:
		getProcess(readInt16()).state = kStateRunning;
		break;
	case kOpResumeIndirect:
		getProcess(popInt()).state = kStateRunning;
		break;

	case kOpAssign:
		opAssign();
		break;
	case kOpIncrement:
		opIncrement(1);
		break;
	case kOpDecrement:
		opIncrement(-1);
		break;
	case kOpNegate:
		opNegate();
		break;
	case kOpNot:
		pushInt(!popInt());
		break;

	default:
		opBinary(opcode);
		break;
	}
}

void Interpreter::opAssign() {
	const Value source = pop();
	Value variable = pop();
	variable.intValue = source.toInt();
	variable.floatValue = source.toFloat();
	setValue(variable.address, variable);
	push(variable);
}

void Interpreter::opParameter() {
	Value variable = pop();
	variable.intValue = 0;
	variable.floatValue = 0.0f;
	const Process &process = _processes[_currentProcess];
	if (process.stack.size() > process.stackFrames.back()) {
		const Value argument = pop();
		variable.intValue = argument.toInt();
		variable.floatValue = argument.toFloat();
	}
	setValue(variable.address, variable);
}

void Interpreter::opIncrement(int amount) {
	Value variable = pop();
	variable.intValue += amount;
	variable.floatValue += amount;
	setValue(variable.address, variable);
	push(variable);
}

void Interpreter::opNegate() {
	const Value value = pop();
	if (value.isFloat)
		pushFloat(-value.floatValue);
	else
		pushInt(-value.intValue);
}

void Interpreter::opBinary(byte opcode) {
	const Value right = pop();
	const Value left = pop();
	const bool isFloat = left.isFloat || right.isFloat;
	switch (opcode) {
	case kOpAdd:
	case kOpSubtract:
	case kOpMultiply:
	case kOpDivide:
		if (isFloat)
			pushFloat(calculate(opcode, left.toFloat(), right.toFloat()));
		else
			pushInt(calculate(opcode, left.intValue, right.intValue));
		break;
	case kOpModulo:
		pushInt(calculate(opcode, left.toInt(), right.toInt()));
		break;
	case kOpEqual:
	case kOpNotEqual:
	case kOpLess:
	case kOpGreater:
	case kOpLessEqual:
	case kOpGreaterEqual:
		pushInt(isFloat ? compare(opcode, left.toFloat(), right.toFloat()) : compare(opcode, left.intValue, right.intValue));
		break;
	case kOpAnd:
		pushInt(left.toInt() && right.toInt());
		break;
	case kOpOr:
		pushInt(left.toInt() || right.toInt());
		break;
	default:
		error("Unknown opcode %d at %x in process %d", opcode, _pc - 1, _currentProcess);
	}
}

int32 Interpreter::calculate(byte opcode, int32 left, int32 right) const {
	switch (opcode) {
	case kOpAdd:
		return left + right;
	case kOpSubtract:
		return left - right;
	case kOpMultiply:
		return left * right;
	default:
		if (!right)
			error("Division by zero at %x in process %d", _pc, _currentProcess);
		return opcode == kOpModulo ? left % right : left / right;
	}
}

float Interpreter::calculate(byte opcode, float left, float right) const {
	switch (opcode) {
	case kOpAdd:
		return left + right;
	case kOpSubtract:
		return left - right;
	case kOpMultiply:
		return left * right;
	default:
		if (right == 0.0f)
			error("Division by zero at %x in process %d", _pc, _currentProcess);
		return left / right;
	}
}

template<typename T>
bool Interpreter::compare(byte opcode, T left, T right) const {
	switch (opcode) {
	case kOpEqual:
		return left == right;
	case kOpNotEqual:
		return left != right;
	case kOpLess:
		return left < right;
	case kOpGreater:
		return left > right;
	case kOpLessEqual:
		return left <= right;
	default:
		return left >= right;
	}
}

int Interpreter::popObjectNumber() {
	const int number = popInt();
	if (!getObject(number))
		error("Invalid object %d at %x in process %d", number, _pc, _currentProcess);
	return number;
}

Object &Interpreter::popObject() {
	return *getObject(popObjectNumber());
}

void Interpreter::kernelSin() {
	pushFloat(sin((double)popFloat()));
}

void Interpreter::kernelCos() {
	pushFloat(cos((double)popFloat()));
}

void Interpreter::kernelAbs() {
	const Value value = pop();
	if (value.isFloat)
		pushFloat(ABS(value.floatValue));
	else
		pushInt(ABS(value.intValue));
}

void Interpreter::kernelToInt() {
	pushInt(popInt());
}

void Interpreter::kernelToFloat() {
	pushFloat(popFloat());
}

void Interpreter::kernelMoveObject() {
	const Math::Vector3d movement = popVector();
	Object &object = popObject();
	object.position += object.toWorldSpace(movement);
}

void Interpreter::kernelMoveForward() {
	const float distance = popFloat();
	Object &object = popObject();
	object.position += object.forward * distance;
}

void Interpreter::kernelSetAngles() {
	const Math::Vector3d angles = popVector();
	popObject().setAngles(angles);
}

void Interpreter::kernelRotateObject() {
	const Math::Vector3d rotation = popVector();
	popObject().rotate(rotation);
}

void Interpreter::kernelGetX() {
	pushFloat(popObject().position.x());
}

void Interpreter::kernelGetY() {
	pushFloat(popObject().position.y());
}

void Interpreter::kernelGetZ() {
	pushFloat(popObject().position.z());
}

void Interpreter::kernelGetPosition() {
	pushVector(popObject().position);
}

void Interpreter::kernelGetHeading() {
	pushFloat(popObject().angles.x());
}

void Interpreter::kernelGetPitch() {
	pushFloat(popObject().angles.y());
}

void Interpreter::kernelGetRoll() {
	pushFloat(popObject().angles.z());
}

void Interpreter::kernelGetAngles() {
	pushVector(popObject().angles);
}

bool Interpreter::syncCodeSize(Common::Serializer &s, uint32 minVersion) {
	uint32 size = _code.size();
	s.syncAsUint32LE(size, minVersion);
	return size == _code.size();
}

void Interpreter::syncState(Common::Serializer &s) {
	for (const SavedBlock &block : _savedBlocks)
		s.syncBytes(getData(block.address, block.size), block.size);
	for (Process &process : _processes) {
		s.syncAsUint32LE(process.pc);
		s.syncAsSByte(process.state);
		s.syncAsSint32LE(process.parent);
		s.syncAsByte(process.isFast);
		syncArray(s, process.stack, syncValue);
		syncArray(s, process.stackFrames, Common::Serializer::Uint32LE);
		syncArray(s, process.callStack, Common::Serializer::Uint32LE);
	}
}

} // End of namespace MagicTurn
