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

#include "gk3/Engine/Rendering/Material.h"

#include "Matrix4.h"
#include "gk3/Engine/Rendering/Shader.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

// This is set to a default shader during Renderer init.
Shader* Material::sDefaultShader = nullptr;

Matrix4 Material::sCurrentViewMatrix;
Matrix4 Material::sCurrentProjMatrix;

float Material::sAlphaTestValue = 0.0f;

/*static*/ void Material::SetViewMatrix(const Matrix4& viewMatrix)
{
    sCurrentViewMatrix = viewMatrix;
}

/*static*/ void Material::SetProjMatrix(const Matrix4& projMatrix)
{
    sCurrentProjMatrix = projMatrix;
}

/*static*/ void Material::UseAlphaTest(bool use)
{
    sAlphaTestValue = use ? 0.1f : 0.0f;
}

Material::Material() : mShader(sDefaultShader)
{
    SetColor(Color32::White);
}

Material::Material(Shader* shader) : mShader(shader)
{
    SetColor(Color32::White);
}

void Material::Activate(const Matrix4& objectToWorldMatrix)
{
    // Must activate shader BEFORE setting uniforms to get correct results.
    // See https://stackoverflow.com/questions/42357380/why-must-i-use-a-shader-program-before-i-can-set-its-uniforms
    mShader->Activate();

    // Set built-in transform matrices.
    mShader->SetUniformMatrix4("gObjectToWorldMatrix", objectToWorldMatrix);
    mShader->SetUniformMatrix4("gWorldToObjectMatrix", Matrix4::Inverse(objectToWorldMatrix));

    mShader->SetUniformMatrix4("gViewMatrix", sCurrentViewMatrix);
    mShader->SetUniformMatrix4("gProjMatrix", sCurrentProjMatrix);
    mShader->SetUniformMatrix4("gWorldToProjMatrix", sCurrentProjMatrix * sCurrentViewMatrix);

    // Set built-in alpha test value.
    mShader->SetUniformFloat("gAlphaTest", sAlphaTestValue);

    // Always default to magenta as discard color.
    mShader->SetUniformColor("gDiscardColor", Color32::Magenta);

    // Set user-defined color values.
    for(auto& entry : mColors)
    {
        mShader->SetUniformColor(entry.first.c_str(), entry.second);
    }

    // Set user-defined textures.
    uint8_t textureUnit = 0;
    for(auto& entry : mTextures)
    {
        if(entry.second != nullptr)
        {
            mShader->SetUniformInt(entry.first.c_str(), textureUnit);
            entry.second->Activate(textureUnit);
            ++textureUnit;
        }
    }

    // Set user-defined float values.
    for(auto& entry : mFloats)
    {
        mShader->SetUniformFloat(entry.first.c_str(), entry.second);
    }

    // Set user-defined vector values.
    for(auto& entry : mVectors)
    {
        mShader->SetUniformVector4(entry.first.c_str(), entry.second);
    }

    //TODO: May need to "deactivate" texture units if no texture is defined in material, but a texture sampler exists in the shader.
}

void Material::SetColor(const std::string& name, const Color32& color)
{
    mColors[name] = color;
}

const Color32* Material::GetColor(const std::string& name) const
{
    auto it = mColors.find(name);
    if(it != mColors.end())
    {
        return &it->second;
    }
    return nullptr;
}

void Material::SetTexture(const std::string& name, Texture* texture)
{
    mTextures[name] = texture;
}

Texture* Material::GetTexture(const std::string& name) const
{
    auto it = mTextures.find(name);
    if(it != mTextures.end())
    {
        return it->second;
    }
    return nullptr;
}

void Material::SetFloat(const std::string& name, float value)
{
    mFloats[name] = value;
}

void Material::SetVector4(const std::string& name, const Vector4& vector)
{
    mVectors[name] = vector;
}

} // namespace GK3
