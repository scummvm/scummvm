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

#include "gk3/Engine/Sheep/SheepScript.h"

#include "common/textconsole.h"
#include "common/debug.h"
#include "common/memstream.h"
#include "gk3/debug.h"

#include "common/file.h"
#include "common/list.h"
#include "common/path.h"

#include "gk3/Engine/IO/StreamUtil.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Sheep/Compiler/SheepScriptBuilder.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

TYPEINFO_INIT(SheepScript, Asset, GENERATE_TYPE_ID) {
}

/*static*/ bool SheepScript::IsSheepDataCompiled(uint8_t *data, uint32_t dataLength) {
	// If the first 8 bytes of the data is GK3Sheep, we'll assume this is valid compiled Sheepscript data.
	// Otherwise, it may be a text-based (uncompiled) Sheepscript, or some other data entirely.
	return dataLength >= 8 && memcmp(data, "GK3Sheep", 8) == 0;
}

SheepScript::SheepScript(const Common::String &name, SheepScriptBuilder &builder) : Asset(name, AssetScope::Manual) {
	Load(builder);
}

SheepScript::~SheepScript() {
	delete[] mBytecode;
}

void SheepScript::Load(AssetData &data) {
	// If the data is already compiled, we can just parse it directly.
	if (IsSheepDataCompiled(data.bytes.get(), data.length)) {
		ParseFromData(data.bytes.get(), data.length);
		return;
	}

	// If the data is in uncompiled text format, we must compile it!
	SheepCompiler compiler;
	if (compiler.Compile(GetNameNoExtension(), reinterpret_cast<const char *>(data.bytes.get()), data.length)) {
		Load(compiler.GetCompiledBuilder());
	}
}

void SheepScript::Load(const SheepScriptBuilder &builder) {
	// Just copy these directly.
	mSysImports = builder.GetSysImports();
	mStringConsts = builder.GetStringConsts();
	mVariables = builder.GetVariables();
	builder.ResolveStringVariables(mVariables, mStringConsts);
	mFunctions = builder.GetFunctions();

	// Bytecode needs to convert from Common::Array to byte array.
	mBytecodeLength = builder.GetBytecode().size();
	mBytecode = new uint8_t[mBytecodeLength];
	for (int i = 0; i < mBytecodeLength; ++i) {
		mBytecode[i] = builder.GetBytecode()[i];
	}
}

SysFuncImport *SheepScript::GetSysImport(int index) {
	if (index < 0 || index >= (int)mSysImports.size()) {
		return nullptr;
	}
	return &mSysImports[index];
}

Common::String *SheepScript::GetStringConst(int offset) {
	auto it = mStringConsts.find(offset);
	if (it != mStringConsts.end()) {
		return &it->_value;
	}
	return nullptr;
}

int SheepScript::GetFunctionOffset(const Common::String &functionName) {
	// Find it and return it, or fail with -1 offset.
	auto it = mFunctions.find(functionName);
	if (it != mFunctions.end()) {
		return it->_value;
	}
	return -1;
}

const Common::String *SheepScript::GetFunctionAtOffset(int offset) const {
	for (auto &entry : mFunctions) {
		if (entry._value == offset) {
			return &entry._key;
		}
	}
	return nullptr;
}

void SheepScript::Dump() {
	debugC(1, kDebugLog, "Dumping sheep %s\n", mName.c_str());
	debugC(1, kDebugLog, "--------------------------------------------------------------------------");
	debugC(1, kDebugLog, "Component   : GK3Sheep");
	debugC(1, kDebugLog, "--------------------------------------------------------------------------");
}

namespace {
// Counts and sizes in compiled sheep come straight from the file, so check they can't run past the data before using them.
// "entrySize" is the number of bytes each counted entry needs at minimum.
bool IsValidCount(const Common::SeekableReadStream &reader, uint32_t dataLength, int count, uint32_t entrySize) {
	if (count < 0) {
		return false;
	}
	uint32_t position = reader.pos();
	uint32_t remaining = position < dataLength ? dataLength - position : 0;
	return static_cast<uint32_t>(count) <= remaining / entrySize;
}
} // namespace

void SheepScript::ParseFromData(uint8_t *data, uint32_t dataLength) {
	Common::MemoryReadStream reader(data, dataLength);

	// First 8 bytes: file identifier "GK3Sheep".
	Common::String identifier = ReadFixedString(reader, 8);
	if (identifier != "GK3Sheep") {
		warning("SheepScript: not valid GK3Sheep data");
		return;
	}

	// 4 bytes: maybe a format version number?
	reader.skip(4);

	// 4 bytes: size of header
	int headerSize = reader.readSint32LE();

	// 4 bytes: size of header, duped
	// 4 bytes: size of file contents, minus 44 byte header
	reader.skip(8);

	int dataCount = reader.readSint32LE();
	if (!IsValidCount(reader, dataLength, dataCount, 4)) {
		warning("SheepScript: invalid section count %d", dataCount);
		return;
	}
	Common::Array<int> dataOffsets(dataCount);
	for (int i = 0; i < dataCount; i++) {
		dataOffsets[i] = reader.readSint32LE();
	}

	// Variable defaults can refer to string constants, which may be in a later section. So, resolve them once everything is parsed.
	Common::HashMap<int, int> stringVariableOffsets;

	for (int i = 0; i < dataCount; i++) {
		int64 offset = static_cast<int64>(dataOffsets[i]) + headerSize;
		if (offset < 0 || offset >= static_cast<int64>(dataLength)) {
			warning("SheepScript: section %d is outside the data", i);
			continue;
		}
		reader.seek(static_cast<uint32_t>(offset));

		Common::String section;
		section = ReadFixedString(reader, 12);
		if (section == "SysImports") {
			ParseSysImportsSection(reader, dataLength);
		} else if (section == "StringConsts") {
			ParseStringConstsSection(reader, dataLength);
		} else if (section == "Variables") {
			ParseVariablesSection(reader, dataLength, stringVariableOffsets);
		} else if (section == "Functions") {
			ParseFunctionsSection(reader, dataLength);
		} else if (section == "Code") {
			ParseCodeSection(reader, dataLength);
		} else {
			warning("SheepScript: unknown component '%s'", section.c_str());
		}
	}

	// Point each string variable at its default string, or at an empty string if it has none.
	for (size_t i = 0; i < mVariables.size(); ++i) {
		if (mVariables[i].type != SheepValueType::String) {
			continue;
		}
		mVariables[i].stringValue = "";
		auto offsetIt = stringVariableOffsets.find(static_cast<int>(i));
		if (offsetIt != stringVariableOffsets.end()) {
			Common::String *defaultValue = GetStringConst(offsetIt->_value);
			if (defaultValue != nullptr) {
				mVariables[i].stringValue = defaultValue->c_str();
			}
		}
	}
}

void SheepScript::ParseSysImportsSection(Common::SeekableReadStream &reader, uint32_t dataLength) {
	// Already read the identifier.
	// Don't need header size (x2).
	// Don't need byte size of all imports.
	reader.skip(12);

	// Get # of SysFuncs this script uses.
	int functionCount = reader.readSint32LE();
	if (!IsValidCount(reader, dataLength, functionCount, 4)) {
		warning("SheepScript: invalid sysfunc count %d", functionCount);
		return;
	}

	// Don't really need offset values for functions.
	reader.skip(4 * static_cast<uint32_t>(functionCount));

	// Parse each SysFunc.
	for (int i = 0; i < functionCount; i++) {
		SysFuncImport import;

		// Read in name from length.
		// Length is always one more, due to null terminator.
		import.name = ReadString16(reader);
		reader.skip(1); // skip null terminator, baked into data

		import.returnType = reader.readSByte();

		char argumentCount = reader.readSByte();
		for (int j = 0; j < argumentCount; j++) {
			import.argumentTypes.push_back(reader.readSByte());
		}

		mSysImports.push_back(import);
	}
}

void SheepScript::ParseStringConstsSection(Common::SeekableReadStream &reader, uint32_t dataLength) {
	// Already read the identifier.
	// Don't need header size (x2).
	reader.skip(8);

	int contentSize = reader.readSint32LE();
	int stringCount = reader.readSint32LE();
	if (contentSize < 0 || !IsValidCount(reader, dataLength, stringCount, 4)) {
		warning("SheepScript: invalid string consts (size %d, count %d)", contentSize, stringCount);
		return;
	}
	Common::Array<int> stringOffsets(stringCount);
	for (int i = 0; i < stringCount; i++) {
		stringOffsets[i] = reader.readSint32LE();
	}

	int dataBaseOffset = reader.pos();
	for (int i = 0; i < stringCount; i++) {
		int startOffset = dataBaseOffset + stringOffsets[i];
		int endOffset;
		if (i < stringCount - 1) {
			endOffset = dataBaseOffset + stringOffsets[i + 1];
		} else {
			endOffset = dataBaseOffset + contentSize;
		}
		if (endOffset < startOffset) {
			warning("SheepScript: invalid string const offsets");
			return;
		}
		Common::String str = ReadFixedString(reader, endOffset - startOffset);
		mStringConsts[startOffset - dataBaseOffset] = str;
	}
}

void SheepScript::ParseVariablesSection(Common::SeekableReadStream &reader, uint32_t dataLength, Common::HashMap<int, int> &stringVariableOffsets) {
	// Already read the identifier.
	// Don't need header size (x2).
	// Don't need byte size of all variables.
	reader.skip(12);

	// Don't really need offset values for variables.
	int variableCount = reader.readSint32LE();
	if (!IsValidCount(reader, dataLength, variableCount, 4)) {
		warning("SheepScript: invalid variable count %d", variableCount);
		return;
	}
	reader.skip(4 * static_cast<uint32_t>(variableCount));

	// Read in each variable.
	for (int i = 0; i < variableCount; i++) {
		SheepValue value;

		// Read in name from length.
		// Length is always one more, due to null terminator.
		Common::String name;
		name = ReadString16(reader);
		reader.skip(1); // skip null terminator, baked into data

		// Type is either int, float, or string.
		int type = reader.readSint32LE();
		if (type == 1) {
			value.type = SheepValueType::Int;
			value.intValue = reader.readSint32LE();
		} else if (type == 2) {
			value.type = SheepValueType::Float;
			value.floatValue = reader.readFloatLE();
		} else if (type == 3) {
			// The default value is the offset of a string constant.
			value.type = SheepValueType::String;
			stringVariableOffsets[static_cast<int>(mVariables.size())] = reader.readSint32LE();
			value.stringValue = "";
		} else {
			warning("SheepScript: unknown type %d", (int)type);
		}
		mVariables.push_back(value);
	}
}

void SheepScript::ParseFunctionsSection(Common::SeekableReadStream &reader, uint32_t dataLength) {
	// Already read the identifier.
	// Don't need header size (x2).
	// Don't need byte size of all functions.
	reader.skip(12);

	// Don't really need offset values for functions.
	int functionCount = reader.readSint32LE();
	if (!IsValidCount(reader, dataLength, functionCount, 4)) {
		warning("SheepScript: invalid function count %d", functionCount);
		return;
	}
	reader.skip(4 * static_cast<uint32_t>(functionCount));

	// Do need to read in each function though!
	for (int i = 0; i < functionCount; ++i) {
		// Read in name from length.
		// Length is always one more, due to null terminator.
		Common::String name;
		name = ReadString16(reader);
		reader.skip(1); // skip null terminator, baked into data

		// 2 bytes: unknown
		reader.skip(2);

		// 4 bytes: code offset for this function.
		int codeOffset = reader.readSint32LE();

		// Save mapping of function name to code offset.
		mFunctions[name] = codeOffset;
	}
}

void SheepScript::ParseCodeSection(Common::SeekableReadStream &reader, uint32_t dataLength) {
	// Already read the identifier.
	// Don't need header sizes.
	reader.skip(8);

	// Get size in bytes of code section after header.
	int bytecodeLength = reader.readSint32LE();

	// Next is number of code sections - should always be one.
	int codeContentCount = reader.readSint32LE();
	if (codeContentCount != 1) {
		warning("SheepScript: expected exactly one code content");
		return;
	}

	// Next is the offset to each code content. But since
	// there's only one, this will always be zero.
	reader.readSint32LE();

	// The rest is just bytecode!
	if (mBytecode != nullptr) {
		warning("SheepScript: more than one code section");
		return;
	}
	if (!IsValidCount(reader, dataLength, bytecodeLength, 1)) {
		warning("SheepScript: invalid code size %d", bytecodeLength);
		return;
	}
	mBytecode = new uint8_t[bytecodeLength];
	mBytecodeLength = bytecodeLength;
	reader.read(mBytecode, bytecodeLength);
}

/**
 * BELOW HERE: MESSY/EXPERIMENTAL DECOMPILER CODE!
 * Converts a compiled sheepscript back to human readable form (more or less).
 */

void WriteOut(Common::String &out, const Common::String &str, int indentLevel) {
	for (int i = 0; i < indentLevel; i++) {
		out += "    ";
	}
	out += str;
	out += "\n";
}

namespace {
// Decompiling doesn't trust the bytecode's variable indexes.
const char *VariableName(const Common::Array<Common::String> &variableNames, int index) {
	if (index < 0 || index >= static_cast<int>(variableNames.size())) {
		return "UnknownVariable$";
	}
	return variableNames[index].c_str();
}
} // namespace

void SheepScript::Decompile() {
	// Just use the asset's name in this case - writes to exe folder.
	Decompile(GetName());
}

void SheepScript::Decompile(const Common::String &filePath) {
	// Rather tedious, but first thing we need to do is iterate bytecode once to find all goto addresses.
	// We'll generate unique labels for each one.
	Common::HashMap<int, Common::String> gotoLabels;
	{
		Common::MemoryReadStream goToReader(mBytecode, mBytecodeLength);
		if (goToReader.eos()) {
			return;
		}

		while (true) {
			uint8_t byte = goToReader.readByte();
			if (goToReader.eos()) {
				break;
			}

			SheepInstruction instruction = static_cast<SheepInstruction>(byte);
			switch (instruction) {
			case SheepInstruction::CallSysFunctionV:
			case SheepInstruction::CallSysFunctionI:
			case SheepInstruction::CallSysFunctionS:
			case SheepInstruction::CallSysFunctionF:
			case SheepInstruction::Branch:
			case SheepInstruction::BranchIfZero:
			case SheepInstruction::StoreI:
			case SheepInstruction::StoreF:
			case SheepInstruction::StoreS:
			case SheepInstruction::LoadI:
			case SheepInstruction::LoadF:
			case SheepInstruction::LoadS:
			case SheepInstruction::PushI:
			case SheepInstruction::PushF:
			case SheepInstruction::PushS:
			case SheepInstruction::IToF:
			case SheepInstruction::FToI: {
				goToReader.readSint32LE();
				break;
			}
			case SheepInstruction::BranchGoto: {
				int branchAddress = goToReader.readSint32LE();

				auto it = gotoLabels.find(branchAddress);
				if (it == gotoLabels.end()) {
					int labelNumber = gotoLabels.size();
					gotoLabels[branchAddress] = Common::String::format("Label%d$", labelNumber);
				}
				break;
			}
			default:
				break;
			}
		}
	}

	// Create reader for the bytecode.
	Common::MemoryReadStream reader(mBytecode, mBytecodeLength);
	if (reader.eos()) {
		return;
	}

	// Decompiled text is built in memory and written to the output file at the end.
	Common::String out;

	// Convert stored (functionName => offset) map to a (offset => functionName) map.
	// Allow us to determine when a new function has started while reading the bytes.
	Common::HashMap<int, Common::String> offsetsToFunctionNames;
	for (auto &pair : mFunctions) {
		offsetsToFunctionNames[pair._value] = pair._key;
	}

	// Write heading.
	int indentLevel = 0;
	WriteOut(out, "// Decompiled Sheepscript " + GetName(), indentLevel);

	// Write symbols section.
	WriteOut(out, "symbols", indentLevel);
	WriteOut(out, "{", indentLevel);
	++indentLevel;

	// Write out all variable types, generated names, and default values.
	Common::Array<Common::String> variableNames;
	for (size_t i = 0; i < mVariables.size(); ++i) {
		Common::String varName = mVariables[i].GetTypeString() + Common::String::format("Var%u$", static_cast<unsigned>(i));
		variableNames.push_back(varName);

		Common::String varDecl = mVariables[i].GetTypeString() + " " + varName + " = ";
		if (mVariables[i].type == SheepValueType::Int) {
			varDecl += Common::String::format("%d", mVariables[i].GetInt());
		} else if (mVariables[i].type == SheepValueType::Float) {
			varDecl += Common::String::format("%f", mVariables[i].GetFloat());
		} else {
			varDecl += "\"" + mVariables[i].GetString() + "\"";
		}
		varDecl += ";";

		WriteOut(out, varDecl, indentLevel);
	}

	// Write an empty space if no variables.
	if (mVariables.empty()) {
		WriteOut(out, "", indentLevel);
	}

	// Close "symbols" section.
	--indentLevel;
	WriteOut(out, "}", indentLevel);

	// Extra empty line between symbols and code sections.
	WriteOut(out, "", indentLevel);

	// Write code section.
	WriteOut(out, "code", indentLevel);
	WriteOut(out, "{", indentLevel);
	++indentLevel;

	// While fake-executing bytecode, we'll misuse the stack to hold combined tokens to regenerate the code text.
	// This works out well with SheepValues, since they can just hold or convert anything to strings.
	// But they only hold char*, so we need someplace concrete to store strings as we use them.
	// A list, because the pointers into the strings must stay valid as more strings are added.
	Common::List<Common::String> savedStrings;

	// The logic for detecting and formatting if/elseif/else blocks is a bit shakey and bespoke and heuristic.
	// These variables are used to remember where if blocks should end, whether we're in a block, etc.
	// Could probably be improved.
	Common::Array<int> endBlockAddresses;
	int lastBranchAddress = 0;
	bool inIfElseBlock = false;

	// Run through the bytecode, reading data as needed, but not actually executing various functions.
	// We do maintain a stack to help simulate expected values, but no actually system calls occur.
	// The idea is to try to write out, in human readable form, the logic as much as possible.
	SheepStack stack;
	while (true) {
		// Write out function ends and starts.
		auto offsetsIt = offsetsToFunctionNames.find(reader.pos());
		if (offsetsIt != offsetsToFunctionNames.end()) {
			if (indentLevel > 1) {
				--indentLevel;
				WriteOut(out, "}\n", indentLevel);
			}

			WriteOut(out, offsetsIt->_value + "()", indentLevel);
			WriteOut(out, "{", indentLevel);
			++indentLevel;

			inIfElseBlock = false;
		}

		// Write a go-to label if we are at the correct address.
		{
			auto gotoLabelIt = gotoLabels.find(reader.pos());
			if (gotoLabelIt != gotoLabels.end()) {
				WriteOut(out, gotoLabelIt->_value + ":", 0);
			}
		}

		// If we hit the address at the back of the "end block addresses" stack, it indicates we've hit the end of an if block.
		// So, we need to close the current block!
		while (!endBlockAddresses.empty() && endBlockAddresses.back() == (int)reader.pos()) {
			endBlockAddresses.pop_back();

			--indentLevel;
			WriteOut(out, "}", indentLevel);
		}

		// Read instruction.
		char byte = reader.readByte();
		SheepInstruction instruction = (SheepInstruction)byte;

		// Break when read instruction fails (perhaps due to reading past end of file/mem stream).
		if (reader.eos()) {
			break;
		}

		// Interpret instruction.
		switch (instruction) {
		case SheepInstruction::ReturnV: {
			break;
		}
		case SheepInstruction::CallSysFunctionV:
		case SheepInstruction::CallSysFunctionI:
		case SheepInstruction::CallSysFunctionS:
		case SheepInstruction::CallSysFunctionF: {
			int functionIndex = reader.readSint32LE();
			SysFuncImport *sysFunc = GetSysImport(functionIndex);

			// Build function call command from stack.
			Common::String funcCall = (sysFunc != nullptr ? sysFunc->name : Common::String::format("UnknownFunction%d", functionIndex)) + "(";
			int argCount = stack.Pop().intValue;
			for (int i = 0; i < argCount; ++i) {
				SheepValue &sheepValue = stack.Peek(argCount - 1 - i);
				funcCall += sheepValue.GetString();
				if (i < argCount - 1) {
					funcCall += ", ";
				}
			}
			stack.Pop(argCount);
			funcCall += ")";

			// If this is a void func, then it must be single line. Can't be part of an if statement or variable equality.
			if (instruction == SheepInstruction::CallSysFunctionV) {
				funcCall += ";";
				WriteOut(out, funcCall, indentLevel);
				stack.PushInt(0);
			} else {
				// This function _might be_ (probably should be) part of a bigger statement, so let's keep it in our back pocket.
				savedStrings.push_back(funcCall);
				stack.PushString(savedStrings.back().c_str());
			}
			break;
		}
		case SheepInstruction::Branch: {
			int branchAddress = reader.readSint32LE();
			lastBranchAddress = branchAddress;

			// See if there are any more "Branch" instructions with this particular branch address from here to the address.
			// If not, this is the start of an "else" block.
			bool isElse = true;
			Common::MemoryReadStream tempReader(mBytecode, mBytecodeLength);
			tempReader.seek(reader.pos());
			while ((int)tempReader.pos() < branchAddress && !tempReader.eos()) {
				SheepInstruction nextInstruction = (SheepInstruction)tempReader.readSByte();
				if (nextInstruction == SheepInstruction::Branch) {
					int nextBranchAddress = tempReader.readSint32LE();
					if (branchAddress == nextBranchAddress) {
						isElse = false;
					}
				}
			}

			// Generate "else" statement if this is an else beginning.
			if (isElse) {
				--indentLevel;
				WriteOut(out, "}", indentLevel);
				if (!endBlockAddresses.empty()) {
					endBlockAddresses.pop_back();
				}

				WriteOut(out, "else", indentLevel);
				WriteOut(out, "{", indentLevel);
				indentLevel++;

				// To properly close an else statement, we need to push the branch address here.
				endBlockAddresses.push_back(branchAddress);

				// There's a problem/bug where nested if blocks will appears as "else ifs" with current logic.
				// This is kind of a HACK, but just reset flag indicating that we're in an if block so the next if will be an "if" rather than "else if".
				inIfElseBlock = false;
			}
			break;
		}
		case SheepInstruction::BranchGoto: {
			int branchAddress = reader.readSint32LE();

			// Write a go-to for the label corresponding to this address.
			auto gotoLabelIt = gotoLabels.find(branchAddress);
			if (gotoLabelIt != gotoLabels.end()) {
				WriteOut(out, "goto " + gotoLabelIt->_value + ";", indentLevel);
			}
			break;
		}
		case SheepInstruction::BranchIfZero: {
			// The branch address indicates where this if block ends, so save that.
			int branchAddress = reader.readSint32LE();
			endBlockAddresses.push_back(branchAddress);

			// A bit of (somewhat brittle) logic to determine if this is an "if" or "else if".
			Common::String statement = stack.Pop().GetString();
			if ((int)reader.pos() >= lastBranchAddress || !inIfElseBlock) {
				WriteOut(out, "if(" + statement + ")", indentLevel);
				inIfElseBlock = true;
			} else {
				WriteOut(out, "else if(" + statement + ")", indentLevel);
			}
			WriteOut(out, "{", indentLevel);
			++indentLevel;
			break;
		}
		case SheepInstruction::BeginWait: {
			WriteOut(out, "wait", indentLevel);
			WriteOut(out, "{", indentLevel);
			++indentLevel;
			break;
		}
		case SheepInstruction::EndWait: {
			if (indentLevel > 1) {
				--indentLevel;
				WriteOut(out, "}", indentLevel);
			}
			break;
		}
		case SheepInstruction::StoreI:
		case SheepInstruction::StoreF:
		case SheepInstruction::StoreS: {
			int varIndex = reader.readSint32LE();
			Common::String statement = Common::String(VariableName(variableNames, varIndex)) + " = " + stack.Pop().GetString() + ";";
			WriteOut(out, statement, indentLevel);
			break;
		}
		case SheepInstruction::LoadI:
		case SheepInstruction::LoadF:
		case SheepInstruction::LoadS: {
			int varIndex = reader.readSint32LE();
			stack.PushString(VariableName(variableNames, varIndex));
			break;
		}
		case SheepInstruction::PushI: {
			stack.PushInt(reader.readSint32LE());
			break;
		}
		case SheepInstruction::PushF: {
			stack.PushFloat(reader.readFloatLE());
			break;
		}
		case SheepInstruction::PushS: {
			stack.PushStringOffset(reader.readSint32LE());
			break;
		}
		case SheepInstruction::GetString: {
			SheepValue &offsetValue = stack.Pop();
			Common::String *stringPtr = GetStringConst(offsetValue.intValue);
			if (stringPtr != nullptr) {
				Common::String fullString = "\"" + *stringPtr;
				if (fullString.lastChar() == '\0') {
					fullString.deleteLastChar();
				}
				fullString.push_back('"');
				savedStrings.push_back(fullString);
				stack.PushString(savedStrings.back().c_str());
			}
			break;
		}
		case SheepInstruction::Pop: {
			stack.Pop(1);
			break;
		}
		case SheepInstruction::AddI:
		case SheepInstruction::AddF: {
			Common::String statement = stack.Peek(1).GetString() + " + " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::SubtractI:
		case SheepInstruction::SubtractF: {
			Common::String statement = stack.Peek(1).GetString() + " - " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::MultiplyI:
		case SheepInstruction::MultiplyF: {
			Common::String statement = stack.Peek(1).GetString() + " * " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::DivideI:
		case SheepInstruction::DivideF: {
			Common::String statement = stack.Peek(1).GetString() + " / " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::NegateI: {
			stack.Peek(0).intValue *= -1;
			break;
		}
		case SheepInstruction::NegateF: {
			stack.Peek(0).floatValue *= -1.0f;
			break;
		}
		case SheepInstruction::IsEqualI:
		case SheepInstruction::IsEqualF: {
			Common::String statement = stack.Peek(1).GetString() + " == " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::IsNotEqualI:
		case SheepInstruction::IsNotEqualF: {
			Common::String statement = stack.Peek(1).GetString() + " != " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::IsGreaterI:
		case SheepInstruction::IsGreaterF: {
			Common::String statement = stack.Peek(1).GetString() + " > " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::IsLessI:
		case SheepInstruction::IsLessF: {
			Common::String statement = stack.Peek(1).GetString() + " < " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::IsGreaterEqualI:
		case SheepInstruction::IsGreaterEqualF: {
			Common::String statement = stack.Peek(1).GetString() + " >= " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::IsLessEqualI:
		case SheepInstruction::IsLessEqualF: {
			Common::String statement = stack.Peek(1).GetString() + " <= " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::IToF:
		case SheepInstruction::FToI: {
			// Need to read the int here, but don't actually have to do anything.
			reader.readSint32LE();
			break;
		}
		case SheepInstruction::Modulo: {
			Common::String statement = stack.Peek(1).GetString() + " % " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::And: {
			Common::String statement = stack.Peek(1).GetString() + " && " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::Or: {
			Common::String statement = stack.Peek(1).GetString() + " || " + stack.Peek(0).GetString();
			stack.Pop(2);
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::Not: {
			Common::String statement = "!(" + stack.Peek(0).GetString() + ")";
			stack.Pop();
			savedStrings.push_back(statement);
			stack.PushString(savedStrings.back().c_str());
			break;
		}
		case SheepInstruction::DebugBreakpoint: {
			WriteOut(out, "DebugBreakpoint;", indentLevel);
		}
		default:
			break;
		}
	}

	// Close any open braces.
	while (indentLevel > 0) {
		--indentLevel;
		WriteOut(out, "}", indentLevel);
	}

	// Write the output file.
	Common::DumpFile dumpFile;
	if (!dumpFile.open(Common::Path(filePath.c_str(), '/'), true)) {
		LOG_ERROR("Can't write to file %s!", filePath.c_str());
		return;
	}
	dumpFile.write(out.c_str(), static_cast<uint32>(out.size()));
}

} // namespace GK3
