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

// A compiled and linked shader program.
//
#ifndef GK3_ENGINE_RENDERING_SHADER_H
#define GK3_ENGINE_RENDERING_SHADER_H

#include "gk3/Engine/Assets/Asset.h"

#include <string>
#include <vector>

namespace GK3 {

class Color32;
class Matrix4;
class TextAsset;
class Vector3;
class Vector4;

class Shader : public Asset
{
    TYPEINFO_SUB(Shader, Asset);
public:
    Shader(const std::string& name, const std::string& vertexShaderFileNameNoExt, const std::string& fragmentShaderFileNameNoExt, const std::vector<std::string>& featureFlags);
    Shader(const std::string& name, const std::string& shaderFileNameNoExt, const std::vector<std::string>& featureFlags);
    ~Shader();

    void Activate();

    void SetUniformInt(const char* name, int value);
    void SetUniformFloat(const char* name, float value);

    void SetUniformVector3(const char* name, const Vector3& vector);
    void SetUniformVector4(const char* name, const Vector4& vector);

    void SetUniformMatrix4(const char* name, const Matrix4& mat);

    void SetUniformColor(const char* name, const Color32& color);

    bool IsValid() const { return mShaderHandle != nullptr; }

private:
    // Handle to shader in underlying graphics system.
    void* mShaderHandle = nullptr;

    void CreateShader(TextAsset* vertexShaderText, TextAsset* fragmentShaderText, const std::vector<std::string>& featureFlags);
};

} // namespace GK3

#endif
