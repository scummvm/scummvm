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

#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/stablemap.h"
#include "common/str.h"

#include "gk3/Engine/Rendering/Color32.h"
#include "math/matrix4.h"
#include "math/vector4d.h"

namespace GK3 {

class Shader;
class Texture;

class Material {
public:
	static Shader *sDefaultShader;

	// Restores the static render state (default shader, current matrices, alpha test) to its start-up values.
	static void ResetState();
	static void SetViewMatrix(const Math::Matrix4 &viewMatrix);
	static void SetProjMatrix(const Math::Matrix4 &projMatrix);
	static void UseAlphaTest(bool use);

	Material();
	Material(Shader *shader);

	void Activate(const Math::Matrix4 &objectToWorldMatrix);

	void SetShader(Shader *shader) { mShader = shader; }
	Shader *GetShader() const { return mShader; }

	void SetColor(const Common::String &name, const Color32 &color);
	const Color32 *GetColor(const Common::String &name) const;

	void SetTexture(const Common::String &name, Texture *texture);
	Texture *GetTexture(const Common::String &name) const;

	void SetFloat(const Common::String &name, float value);
	void SetVector4(const Common::String &name, const Math::Vector4d &vector);

	// Helpers for setting/getting frequently accessed shader uniforms.
	void SetColor(const Color32 &color) { SetColor("uColor", color); }

	void SetDiffuseTexture(Texture *texture) { SetTexture("uDiffuse", texture); }
	Texture *GetDiffuseTexture() const { return GetTexture("uDiffuse"); }

	void SetTranslucent(bool translucent) { mTranslucent = translucent; }
	bool IsTranslucent() const { return mTranslucent; }

private:
	// Function-local statics, so no global constructor is needed.
	static Math::Matrix4 &CurrentViewMatrix();
	static Math::Matrix4 &CurrentProjMatrix();
	static float sAlphaTestValue;

	// Shader to use.
	Shader *mShader = nullptr;

	// Material properties/attributes. Maps a uniform variable name to a value.
	// These will be passed to the vertex/fragment shaders during rendering.
	Common::HashMap<Common::String, Color32> mColors;
	Common::HashMap<Common::String, Math::Vector4d> mVectors;
	Common::HashMap<Common::String, float> mFloats;

	// TODO/HACK: This is a map instead of an unordered map to fix a bug with blob shadows on Mac.
	//  On Mac, the textures used for blob shadow get mixed up: uDiffuse goes to texture unit 1 and uLightmap goes to texture unit 0.
	//  The reason they get mixed up is not a bug: unordered maps don't guarantee an order.
	//  This shouldn't really be a problem - it should still work - but it doesn't! Swapping the texture units causes a bunch of graphical glitches.
	//  An easy HACK fix is to use a map instead, since uDiffuse just so happens to sort before uLightmap.
	//  BUT...it would be good to get to the root of WHY swapping texture units breaks this...because it shouldn't!
	Common::StableMap<Common::String, Texture *> mTextures;

	// If true, this material renders as translucent.
	bool mTranslucent = false;
};

} // namespace GK3

#endif
