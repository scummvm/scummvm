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

#include <string>
#include <unordered_map>
#include <vector>

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"
#include "gk3/Engine/Sheep/Machine/SheepVM.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class BinaryReader;
class SheepScriptBuilder;

class SheepScript : public Asset
{
    TYPEINFO_SUB(SheepScript, Asset);
public:
    static bool IsSheepDataCompiled(uint8_t* data, uint32_t dataLength);

    SheepScript(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    SheepScript(const std::string& name, SheepScriptBuilder& builder);
    ~SheepScript() override;

    void Load(AssetData& data);
    void Load(const SheepScriptBuilder& builder);

    SysFuncImport* GetSysImport(int index);

    std::string* GetStringConst(int offset);

    std::vector<SheepValue> GetVariables() { return mVariables; }

    int GetFunctionOffset(const std::string& functionName);
    const std::string* GetFunctionAtOffset(int offset) const;

    char* GetBytecode() { return mBytecode; }
    int GetBytecodeLength() const { return mBytecodeLength; }

    void Dump();
    void Decompile();
    void Decompile(const std::string& filePath);

private:
    // List of SysFuncs this script uses.
    std::vector<SysFuncImport> mSysImports;

    // String constants, keyed by data offset, since that's how bytecode identifies them.
    std::unordered_map<int, std::string> mStringConsts;

    // Represents variable ordering, types, and default values.
    // Bytecode only cares about the index of the variable.
    std::vector<SheepValue> mVariables;

    // Maps a function name to it's offset in the bytecode.
    std::string_map_ci<int> mFunctions;

    // The bytecode, grabbed directly from the code section.
    // Just pass this to the VM and aaaaawayyyyy we go!
    char* mBytecode = nullptr;
    int mBytecodeLength = 0;

    void ParseFromData(uint8_t* data, uint32_t dataLength);
    void ParseSysImportsSection(BinaryReader& reader);
    void ParseStringConstsSection(BinaryReader& reader);
    void ParseVariablesSection(BinaryReader& reader);
    void ParseFunctionsSection(BinaryReader& reader);
    void ParseCodeSection(BinaryReader& reader);
};

} // namespace GK3

#endif
