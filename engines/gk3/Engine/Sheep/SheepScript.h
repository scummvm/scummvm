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

// A compiled sheep script asset.
//
#ifndef GK3_ENGINE_SHEEP_SHEEPSCRIPT_H
#define GK3_ENGINE_SHEEP_SHEEPSCRIPT_H

#include "gk3/Engine/Assets/Asset.h"

#include "common/stream.h"
#include "common/str.h"
#include "common/hashmap.h"
#include "common/array.h"

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"
#include "gk3/Engine/Sheep/Machine/SheepVM.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class SheepScriptBuilder;

class SheepScript : public Asset {
	TYPEINFO_SUB(SheepScript, Asset);

public:
	static bool IsSheepDataCompiled(uint8_t *data, uint32_t dataLength);

	SheepScript(const Common::String &name, AssetScope scope) : Asset(name, scope) {}
	SheepScript(const Common::String &name, SheepScriptBuilder &builder);
	~SheepScript() override;

	void Load(AssetData &data);
	void Load(const SheepScriptBuilder &builder);

	SysFuncImport *GetSysImport(int index);

	Common::String *GetStringConst(int offset);

	Common::Array<SheepValue> GetVariables() { return mVariables; }

	int GetFunctionOffset(const Common::String &functionName);
	const Common::String *GetFunctionAtOffset(int offset) const;

	uint8_t *GetBytecode() { return mBytecode; }
	int GetBytecodeLength() const { return mBytecodeLength; }

	void Dump();
	void Decompile();
	void Decompile(const Common::String &filePath);

private:
	// List of SysFuncs this script uses.
	Common::Array<SysFuncImport> mSysImports;

	// String constants, keyed by data offset, since that's how bytecode identifies them.
	Common::HashMap<int, Common::String> mStringConsts;

	// Represents variable ordering, types, and default values.
	// Bytecode only cares about the index of the variable.
	Common::Array<SheepValue> mVariables;

	// Maps a function name to it's offset in the bytecode.
	string_map_ci<int> mFunctions;

	// The bytecode, grabbed directly from the code section.
	// Just pass this to the VM and aaaaawayyyyy we go!
	uint8_t *mBytecode = nullptr;
	int mBytecodeLength = 0;

	void ParseFromData(uint8_t *data, uint32_t dataLength);
	void ParseSysImportsSection(Common::SeekableReadStream &reader, uint32_t dataLength);
	void ParseStringConstsSection(Common::SeekableReadStream &reader, uint32_t dataLength);
	void ParseVariablesSection(Common::SeekableReadStream &reader, uint32_t dataLength, Common::HashMap<int, int> &stringVariableOffsets);
	void ParseFunctionsSection(Common::SeekableReadStream &reader, uint32_t dataLength);
	void ParseCodeSection(Common::SeekableReadStream &reader, uint32_t dataLength);
};

} // namespace GK3

#endif
