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

// When parsing Sheep tokens during compilation, this builder is used to
// maintain state/scope and construct the final bytecode stream.
//
#ifndef GK3_ENGINE_SHEEP_COMPILER_SHEEPSCRIPTBUILDER_H
#define GK3_ENGINE_SHEEP_COMPILER_SHEEPSCRIPTBUILDER_H

#include "common/str.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/array.h"

#include "gk3/Engine/Sheep/SheepScript.h"
#include "gk3/Engine/Sheep/Compiler/sheep.tab.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class SheepCompiler;

// A "location" in a Sheep script (i.e. line/column numbers).

class SheepScriptBuilder {
public:
	SheepScriptBuilder();
	~SheepScriptBuilder();

	void SetCompiler(SheepCompiler *compiler) { mCompiler = compiler; }

	void BeginSymbols() { mSection = "Symbols"; }

	void AddStringConst(Common::String str);
	void AddIntVariable(Common::String name, int defaultValue);
	void AddFloatVariable(Common::String name, float defaultValue);
	void AddStringVariable(Common::String name, Common::String defaultValue);

	void BeginCode() { mSection = "Code"; }

	void StartFunction(Common::String functionName);
	void EndFunction(Common::String functionName);

	void AddGoto(Common::String labelName, const SheepLocation &loc);
	void BranchGoto(Common::String labelName);

	void SitnSpin();
	void Yield();

	void AddSysFuncArg(SheepValue arg, const SheepLocation &loc);
	SheepValueType CallSysFunc(Common::String sysFuncName, const SheepLocation &loc);

	void BeginIfElseBlock();
	void EndIfElseBlock();

	void BeginIfBlock();
	void EndIfBlock();

	void BeginElseBlock();
	void EndElseBlock();

	void BeginWait();
	void EndWait();

	void ReturnV();

	void Store(Common::String varName, const SheepLocation &loc);
	SheepValueType Load(Common::String varName, const SheepLocation &loc);

	void PushI(int arg);
	void PushF(float arg);
	void PushS(Common::String arg);

	SheepValueType Add(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType Subtract(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType Multiply(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType Divide(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	void Negate(SheepValue val, const SheepLocation &loc);

	SheepValueType IsEqual(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType IsNotEqual(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType IsGreater(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType IsLess(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType IsGreaterEqual(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	SheepValueType IsLessEqual(SheepValue val1, SheepValue val2, const SheepLocation &loc);

	void IToF(int index);
	void FToI(int index);

	void Modulo(SheepValue val1, SheepValue val2, const SheepLocation &loc);

	void And(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	void Or(SheepValue val1, SheepValue val2, const SheepLocation &loc);
	void Not();

	void Breakpoint();

	const Common::String &GetSection() const { return mSection; }

	// After "building" the script's bytecode and tables, these functions are used to access that data.
	const Common::Array<SysFuncImport> &GetSysImports() const { return mSysImports; }
	const Common::HashMap<int, Common::String> &GetStringConsts() const { return mStringConstsByOffset; }
	const Common::Array<SheepValue> &GetVariables() const { return mVariables; }

	// String variables are built with a null value. After copying the variables and string constants into a script,
	// call this with the script's own copies to point each string variable at its default value in that table
	// (valid as long as that table is not modified).
	void ResolveStringVariables(Common::Array<SheepValue> &variables, const Common::HashMap<int, Common::String> &stringConsts) const;
	const string_map_ci<int> &GetFunctions() const { return mFunctions; }
	const Common::Array<char> &GetBytecode() const { return mBytecode; }

private:
	// Reference back to the compiler.
	SheepCompiler *mCompiler = nullptr;

	// Definition for any system functions used.
	Common::Array<SysFuncImport> mSysImports;

	// When building system function calls, its useful to keep track of the args given by the user.
	// If the arg count doesn't match the expected number of arguments, we can generate a compiler error.
	// Also, if arg types don't match (and aren't compatible/convertable), that's also a compiler error or warning.
	Common::Array<SheepValue> mSysFuncArgs;

	// String constants, keyed by data offset, since that's how bytecode identifies them.
	Common::Array<Common::String> mStringConsts;
	int mStringConstsOffset = 0;
	Common::HashMap<int, Common::String> mStringConstsByOffset;

	// Represents variable ordering, types, and default values.
	// Bytecode only cares about the index of the variable. But we maintain a map by name to detect duplicates.
	Common::Array<SheepValue> mVariables;
	Common::HashMap<Common::String, int> mVariableIndexByName;

	// For string variables: variable index -> offset of its default value in the string constants.
	Common::HashMap<int, int> mStringVariableOffsets;

	// Maps a function name to it's offset in the bytecode.
	string_map_ci<int> mFunctions;

	// For gotos, a map of label to bytecode offset.
	Common::HashMap<Common::String, int> mGotoLabelsToOffsets;
	Common::HashMap<Common::String, Common::Array<int>> mGotoLabelsToBeHookedUp;

	// For if/else blocks, we need to track what block we're in and how many nested blocks exist as we parse/compile.
	struct OpenIfBlock {
		// Each if statement needs to know where to branch to if the if condition evaluates to false.
		// We store the offset where we need to fill in that address here.
		int branchIfZeroAddressOffset = -1;

		// At the end of each if block, we need to put a branch to the point past the end of the if/else block.
		// E.g. after first "if" block, we don't want to execute 2nd/3rd/etc "else if" blocks - must branch!
		// Here, we store all the offsets where we need to fill in the end of the if/else block address.
		// We can then circle back and fill in the missing values once we know where the if/else block ends.
		Common::Array<int> branchAddressOffsets;
	};
	Common::Array<OpenIfBlock> mOpenIfBlocks;

	// A vector for building the bytecode section.
	Common::Array<char> mBytecode;

	// Section currently being compiled.
	Common::String mSection = "Code";

	void AddInstruction(SheepInstruction instr);

	void AddIntArg(int arg);
	void AddFloatArg(float arg);

	int GetStringConstOffset(Common::String stringConst);

	void LogWarning(const SheepLocation &loc, const Common::String &message);
	void LogError(const SheepLocation &loc, const Common::String &message);
};

} // namespace GK3

#endif
