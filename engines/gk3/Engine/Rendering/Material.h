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

// The material describes the visual output for rendering.
// It indicates the shader to use and any input parameters for the shader (texture, color, etc).
//
#ifndef GK3_ENGINE_RENDERING_MATERIAL_H
#define GK3_ENGINE_RENDERING_MATERIAL_H

#include <map>
#include <unordered_map>

#include "gk3/Engine/Rendering/Color32.h"
#include "Matrix4.h"

namespace GK3 {

class Shader;
class Texture;

class Material
{
public:
    static Shader* sDefaultShader;
    static void SetViewMatrix(const Matrix4& viewMatrix);
    static void SetProjMatrix(const Matrix4& projMatrix);
    static void UseAlphaTest(bool use);

    Material();
    Material(Shader* shader);

    void Activate(const Matrix4& objectToWorldMatrix);

    void SetShader(Shader* shader) { mShader = shader; }
    Shader* GetShader() const { return mShader; }

    void SetColor(const std::string& name, const Color32& color);
    const Color32* GetColor(const std::string& name) const;

    void SetTexture(const std::string& name, Texture* texture);
    Texture* GetTexture(const std::string& name) const;

    void SetFloat(const std::string& name, float value);
    void SetVector4(const std::string& name, const Vector4& vector);

    // Helpers for setting/getting frequently accessed shader uniforms.
    void SetColor(const Color32& color) { SetColor("uColor", color); }

    void SetDiffuseTexture(Texture* texture) { SetTexture("uDiffuse", texture); }
    Texture* GetDiffuseTexture() const { return GetTexture("uDiffuse"); }

    void SetTranslucent(bool translucent) { mTranslucent = translucent; }
    bool IsTranslucent() const { return mTranslucent; }

private:
    static Matrix4 sCurrentViewMatrix;
    static Matrix4 sCurrentProjMatrix;
    static float sAlphaTestValue;

    // Shader to use.
    Shader* mShader = nullptr;

    // Material properties/attributes. Maps a uniform variable name to a value.
    // These will be passed to the vertex/fragment shaders during rendering.
    std::unordered_map<std::string, Color32> mColors;
    std::unordered_map<std::string, Vector4> mVectors;
    std::unordered_map<std::string, float> mFloats;

    //TODO/HACK: This is a map instead of an unordered map to fix a bug with blob shadows on Mac.
    // On Mac, the textures used for blob shadow get mixed up: uDiffuse goes to texture unit 1 and uLightmap goes to texture unit 0.
    // The reason they get mixed up is not a bug: unordered maps don't guarantee an order.
    // This shouldn't really be a problem - it should still work - but it doesn't! Swapping the texture units causes a bunch of graphical glitches.
    // An easy HACK fix is to use a map instead, since uDiffuse just so happens to sort before uLightmap.
    // BUT...it would be good to get to the root of WHY swapping texture units breaks this...because it shouldn't!
    std::map<std::string, Texture*> mTextures;

    // If true, this material renders as translucent.
    bool mTranslucent = false;
};

} // namespace GK3

#endif
