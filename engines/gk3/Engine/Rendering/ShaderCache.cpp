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

#include "gk3/Engine/Rendering/ShaderCache.h"

#include "gk3/Engine/Assets/AssetCache.h"
#include "gk3/Engine/Rendering/Shader.h"

namespace GK3 {

Shader* ShaderCache::GetShader(const std::string& id)
{
    // Attempt to return a cached shader.
    return AssetCache<Shader>::Get()->GetAsset(id);
}

Shader* ShaderCache::LoadShader(const std::string& idToUse, const std::string& vertexShaderFileNameNoExt,
                                 const std::string& fragmentShaderFileNameNoExt, const std::vector<std::string>& featureFlags)
{
    // If shader with this ID is already loaded, return that.
    Shader* cachedShader = GetShader(idToUse);
    if(cachedShader != nullptr)
    {
        return cachedShader;
    }

    // Otherwise, create a new shader.
    Shader* shader = new Shader(idToUse, vertexShaderFileNameNoExt, fragmentShaderFileNameNoExt, featureFlags);

    // If not valid, delete and return null. Log should display compiler error.
    if(!shader->IsValid())
    {
        delete shader;
        return nullptr;
    }

    // Cache and return.
    AssetCache<Shader>::Get()->SetAsset(idToUse, shader);
    return shader;
}

Shader* ShaderCache::LoadShader(const std::string& idToUse, const std::string& shaderFileNameNoExt, const std::vector<std::string>& featureFlags)
{
    // Very similar to above, but assumes both vertex and fragment shader are stored in a single source file.
    // Return cached shader if one exists.
    Shader* cachedShader = GetShader(idToUse);
    if(cachedShader != nullptr)
    {
        return cachedShader;
    }

    // Create new shader.
    Shader* shader = new Shader(idToUse, shaderFileNameNoExt, featureFlags);

    // If not valid, delete and return null. Log should display compiler error.
    if(!shader->IsValid())
    {
        delete shader;
        return nullptr;
    }

    // Cache and return.
    AssetCache<Shader>::Get()->SetAsset(idToUse, shader);
    return shader;
}

} // namespace GK3
