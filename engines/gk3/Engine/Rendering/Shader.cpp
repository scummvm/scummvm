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

#include "math/matrix4.h"
#include "math/vector3d.h"
#include "gk3/Engine/Rendering/Shader.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Platform/FileSystem.h"
#include "gk3/Engine/Rendering/Graphics/GAPI.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "math/vector4d.h"

namespace GK3 {

namespace {
// GLSL 1.20 and GLSL ES 1.00 (the versions the shaders are written in) don't allow initial values for uniforms.
// Uniforms hold their value for as long as the program lives, so we give the ones that are
// not always set by game code (see Material::Activate) their default value right after the shader is created.
// Uniforms that a shader variant doesn't have are ignored.
struct DefaultVector4 {
	const char *name;
	float x, y, z, w;
};
const DefaultVector4 kDefaultVector4s[] = {
	{"uLightPos", 0.0f, 0.0f, 0.0f, 1.0f},
	{"uColor", 1.0f, 1.0f, 1.0f, 1.0f},
	{"gDiscardColor", 1.0f, 0.0f, 1.0f, 1.0f},
	{"uAmbientColor", 0.06f, 0.08f, 0.06f, 1.0f},
	{"uLightColor", 0.6f, 0.6f, 0.6f, 1.0f}};

struct DefaultFloat {
	const char *name;
	float value;
};
const DefaultFloat kDefaultFloats[] = {
	{"gPointSize", 6.0f},
	{"gDiscardColorTolerance", 0.1f},
	{"uDiffuseVisible", 1.0f},
	{"uLightmapMultiplier", 2.0f}};

// Texture unit used by each sampler, until a material says otherwise.
struct DefaultInt {
	const char *name;
	int value;
};
const DefaultInt kDefaultInts[] = {
	{"uDiffuse", 0},
	{"uLightmap", 1},
	{"uCubeMap", 0}};
} // namespace

TYPEINFO_INIT(Shader, Asset, GENERATE_TYPE_ID) {
}

Shader::Shader(const Common::String &name, const Common::String &vertexShaderFileNameNoExt, const Common::String &fragmentShaderFileNameNoExt,
			   const Common::Array<Common::String> &featureFlags) : Asset(name, AssetScope::Manual) {
	// Load text assets for vertex and fragment shader sources.
	Common::String vertexShaderFileName = Path::SetExtension(vertexShaderFileNameNoExt, GAPI::Get()->GetShaderFileExtension());
	TextAsset *vertexShaderSource = gAssetManager->LoadAsset<TextAsset>(vertexShaderFileName, AssetScope::Manual, "shader_source");

	Common::String fragmentShaderFileName = Path::SetExtension(fragmentShaderFileNameNoExt, GAPI::Get()->GetShaderFileExtension());
	TextAsset *fragmentShaderSource = gAssetManager->LoadAsset<TextAsset>(fragmentShaderFileName, AssetScope::Manual, "shader_source");

	// Create from source if both source files loaded successfully.
	if (vertexShaderSource != nullptr && fragmentShaderSource != nullptr) {
		CreateShader(vertexShaderSource, fragmentShaderSource, featureFlags);
	}

	// Delete text assets after use.
	delete vertexShaderSource;
	delete fragmentShaderSource;
}

Shader::Shader(const Common::String &name, const Common::String &shaderFileNameNoExt, const Common::Array<Common::String> &featureFlags) : Asset(name, AssetScope::Manual) {
	// Load text asset containing shader source.
	Common::String shaderFileNameWithExt = Path::SetExtension(shaderFileNameNoExt, GAPI::Get()->GetShaderFileExtension());
	TextAsset *shaderSource = gAssetManager->LoadAsset<TextAsset>(shaderFileNameWithExt, AssetScope::Manual, "shader_source");

	// Create shader from source.
	// When a single source file is provided, we assume both vertex and fragment shader are in one file,
	// wrapped in #defines for VERTEX_SHADER and FRAGMENT_SHADER.
	if (shaderSource != nullptr) {
		CreateShader(shaderSource, shaderSource, featureFlags);
	}

	// Delete text assets after use.
	delete shaderSource;
}

Shader::~Shader() {
	GAPI::Get()->DestroyShader(mShaderHandle);
}

void Shader::Activate() {
	GAPI::Get()->ActivateShader(mShaderHandle);
}

void Shader::SetUniformInt(const char *name, int value) {
	GAPI::Get()->SetShaderUniformInt(mShaderHandle, name, value);
}

void Shader::SetUniformFloat(const char *name, float value) {
	GAPI::Get()->SetShaderUniformFloat(mShaderHandle, name, value);
}

void Shader::SetUniformVector3(const char *name, const Math::Vector3d &vector) {
	GAPI::Get()->SetShaderUniformVector3(mShaderHandle, name, vector);
}

void Shader::SetUniformVector4(const char *name, const Math::Vector4d &vector) {
	GAPI::Get()->SetShaderUniformVector4(mShaderHandle, name, vector);
}

void Shader::SetUniformMatrix4(const char *name, const Math::Matrix4 &mat) {
	GAPI::Get()->SetShaderUniformMatrix4(mShaderHandle, name, mat);
}

void Shader::SetUniformColor(const char *name, const Color32 &color) {
	GAPI::Get()->SetShaderUniformColor(mShaderHandle, name, color);
}

void Shader::CreateShader(TextAsset *vertexShaderText, TextAsset *fragmentShaderText, const Common::Array<Common::String> &featureFlags) {
	GAPI::ShaderParams shaderParams;
	shaderParams.vertexShaderSource = reinterpret_cast<char *>(vertexShaderText->GetText());
	shaderParams.fragmentShaderSource = reinterpret_cast<char *>(fragmentShaderText->GetText());
	shaderParams.featureFlags = featureFlags;
	mShaderHandle = GAPI::Get()->CreateShader(shaderParams);

	// Apply default uniform values.
	if (mShaderHandle != nullptr) {
		for (const DefaultVector4 &entry : kDefaultVector4s) {
			SetUniformVector4(entry.name, Math::Vector4d(entry.x, entry.y, entry.z, entry.w));
		}
		for (const DefaultFloat &entry : kDefaultFloats) {
			SetUniformFloat(entry.name, entry.value);
		}
		for (const DefaultInt &entry : kDefaultInts) {
			SetUniformInt(entry.name, entry.value);
		}
	}
}

} // namespace GK3
