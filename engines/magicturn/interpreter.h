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

#ifndef MAGICTURN_INTERPRETER_H
#define MAGICTURN_INTERPRETER_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/str.h"

#include "math/vector3d.h"

namespace Common {
class Serializer;
}

namespace MagicTurn {

struct Object;

/**
 * The interpreter of the scripts, which are compiled from a language called MBL
 *
 * It is a stack machine that runs many cooperative processes. The addresses are offsets in the code (bee_c.mbc),
 * which also contains the variables. Each game of the series has its own file formats and its own list of kernel functions.
 */
class Interpreter {
public:
	virtual ~Interpreter() {}

	/**
	 * Synchronize the size of the code. Returns false if the savegame comes from another release of the game, where
	 * the addresses are different.
	 */
	bool syncCodeSize(Common::Serializer &s, uint32 minVersion = 0);

protected:
	Interpreter();

	enum Opcode {
		kOpClearStack = '0', // Start of a statement
		kOpComma = ',',      // Separator of the arguments, does nothing

		kOpVariable = 'i',
		kOpArrayElement = 'm',
		kOpConstant = '9',
		kOpKernelCall = 'f',

		kOpJump = 'G',
		kOpJumpIfFalse = 'I',
		kOpCall = 'c',
		kOpCallIndirect = '7',
		kOpReturn = 'r',
		kOpEnterFunction = '1',
		kOpLeaveFunction = '2',
		kOpParameter = 0xEE, // Copies an argument to a variable, or 0 if it is missing

		kOpYield = '|',
		kOpEnd = '#',
		kOpSetFast = 'K',
		kOpSetSlow = 'L',

		// The indirect ones take the number of the process from the stack
		kOpStart = 'R',
		kOpStartIndirect = '3',
		kOpStartChild = 'U',
		kOpStartChildIndirect = '4',
		kOpStop = 'S',
		kOpStopIndirect = '5',
		kOpPause = 'P',
		kOpPauseIndirect = 'p',
		kOpResume = 'C',
		kOpResumeIndirect = '6',

		kOpAssign = '=',
		kOpIncrement = 0xEF,
		kOpDecrement = 0xF3,
		kOpNegate = 0xF1,
		kOpNot = '!',

		kOpAdd = '+',
		kOpSubtract = '-',
		kOpMultiply = '*',
		kOpDivide = '/',
		kOpModulo = '%',
		kOpEqual = 0xF0,
		kOpNotEqual = 0xED,
		kOpLess = '<',
		kOpGreater = '>',
		kOpLessEqual = 0xEC,
		kOpGreaterEqual = 0xE1,
		kOpAnd = 0xE8, // Both operands are always evaluated
		kOpOr = 0xEB
	};

	enum ProcessState {
		kStateEnded = -1,
		kStatePaused = 0,
		kStateRunning = 1
	};

	struct Value {
		bool isFloat;
		int32 intValue;
		float floatValue;
		int32 address; // Of the variable, or -1 if the value does not come from a variable

		Value() : isFloat(false), intValue(0), floatValue(0.0f), address(-1) {}
		int32 toInt() const { return isFloat ? (int32)floatValue : intValue; }
		float toFloat() const { return isFloat ? floatValue : (float)intValue; }
	};

	struct Process {
		uint32 startPc;
		uint32 cleanupPc; // Code to run when the process is stopped
		uint32 pc;
		ProcessState state;
		int parent; // -1 for none. A child is paused and stopped with its parent.
		bool isFast;
		Common::Array<Value> stack;
		Common::Array<uint> stackFrames; // Stack size at the start of each function
		Common::Array<uint32> callStack;
	};

	struct Variable {
		uint32 address;
		bool isFloat;
	};

	/** A range of variables to be saved */
	struct SavedBlock {
		uint32 address;
		uint32 size;
	};

	// Code and variables
	byte *getData(uint32 address, uint32 size);
	byte readByte();
	int16 readInt16();
	uint32 readUint32();
	bool readIsFloat();
	Value getValue(uint32 address, bool isFloat);
	Value getValue(const Variable &variable) { return getValue(variable.address, variable.isFloat); }
	void setValue(uint32 address, const Value &value);
	const Variable &getVariable(const Common::String &name) const;
	Common::String expandVariables(const Common::String &text);

	// Stack of the current process
	void push(const Value &value);
	void pushInt(int32 value);
	void pushFloat(float value);
	void pushVector(const Math::Vector3d &vector);
	Value pop();
	int32 popInt() { return pop().toInt(); }
	float popFloat() { return pop().toFloat(); }
	Math::Vector3d popVector();
	int32 popHandle();

	// Processes
	Process &getProcess(int number);
	void runProcess(int number);
	virtual void startProcess(int number, int parent);
	virtual void stopProcess(int number);
	virtual void executeOpcode(byte opcode);
	void opAssign();
	void opParameter();
	void opIncrement(int amount);
	void opNegate();
	void opBinary(byte opcode);
	template<typename T>
	bool compare(byte opcode, T left, T right) const;
	int32 calculate(byte opcode, int32 left, int32 right) const;
	float calculate(byte opcode, float left, float right) const;

	virtual void kernelCall(uint number) = 0;

	/** Returns nullptr if the object does not exist */
	virtual Object *getObject(int number) const = 0;
	int popObjectNumber();
	Object &popObject();

	// The kernel functions that the games have in common
	void kernelSin();
	void kernelCos();
	void kernelAbs();
	void kernelToInt();
	void kernelToFloat();
	void kernelMoveObject();
	void kernelMoveForward();
	void kernelSetAngles();
	void kernelRotateObject();
	void kernelGetX();
	void kernelGetY();
	void kernelGetZ();
	void kernelGetPosition();
	void kernelGetHeading();
	void kernelGetPitch();
	void kernelGetRoll();
	void kernelGetAngles();

	/** Synchronize the variables and the processes */
	void syncState(Common::Serializer &s);
	static void syncValue(Common::Serializer &s, Value &value);

	Common::Array<byte> _code;
	Common::Array<Process> _processes;
	Common::HashMap<Common::String, Variable> _variables; // The keys are "process.variable"
	Common::Array<SavedBlock> _savedBlocks;
	uint32 _pc;
	int _currentProcess;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_INTERPRETER_H
