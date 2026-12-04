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

#include "gk3/GK3/Animation/Sequence.h"

#include <string>

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

TYPEINFO_INIT(Sequence, Asset, GENERATE_TYPE_ID)
{
    TYPEINFO_VAR(Sequence, VariableType::Int, mFramesPerSecond);
}

void Sequence::Load(AssetData& data)
{
    IniReader parser(data.bytes.get(), data.length);
    parser.SetMultipleKeyValuePairsPerLine(false);
    while(parser.ReadLine())
    {
        while(parser.ReadKeyValuePair())
        {
            const IniKeyValue& keyValuePair = parser.GetKeyValue();
            if(StringUtil::EqualsIgnoreCase(keyValuePair.key, "Sequence Type"))
            {
                //TODO: Set sequence type, assuming "Series" for now.
            }
            else if(StringUtil::EqualsIgnoreCase(keyValuePair.key, "Sprite List"))
            {
                std::vector<std::string> textureNames = StringUtil::Split(keyValuePair.value, ',');
                for(auto& texName : textureNames)
                {
                    mTextures.push_back(gAssetManager.LoadAsset<Texture>(texName, GetScope()));
                }
            }
        }
    }
}

} // namespace GK3
