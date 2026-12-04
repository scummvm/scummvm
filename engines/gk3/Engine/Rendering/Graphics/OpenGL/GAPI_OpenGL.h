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

#ifndef GK3_ENGINE_RENDERING_GRAPHICS_OPENGL_GAPI_OPENGL_H
#define GK3_ENGINE_RENDERING_GRAPHICS_OPENGL_GAPI_OPENGL_H

#include "gk3/Engine/Rendering/Graphics/GAPI.h"

#include <SDL.h>

namespace GK3 {

class GAPI_OpenGL : public GAPI
{
public:
    bool Init() override;
    void Shutdown() override;

    void ImGuiNewFrame() override;
    void ImGuiRenderDrawData() override;

    void Clear(Color32 clearColor) override;
    void Present() override;

    void SetPolygonCullMode(CullMode cullMode) override;
    void SetPolygonWindingOrder(WindingOrder windingOrder) override;
    void SetPolygonFillMode(FillMode fillMode) override;

    void SetViewSpaceHandedness(Handedness handedness) override;

    void SetViewport(int32_t x, int32_t y, uint32_t width, uint32_t height) override;
    void SetScissorRect(bool enabled, const Rect& rect) override;

    void GetScreenPixels(uint32_t width, uint32_t height, uint8_t* pixels) override;

    void SetDepthWriteEnabled(bool enabled) override;
    void SetDepthTestEnabled(bool enabled) override;

    void SetBlendEnabled(bool enabled) override;
    void SetBlendMode(BlendMode blendMode) override;

    TextureHandle CreateTexture(uint32_t width, uint32_t height, Texture::Format format, uint8_t* pixels) override;
    void DestroyTexture(TextureHandle handle) override;
    void SetTexturePixels(TextureHandle handle, uint32_t width, uint32_t height, Texture::Format format, uint8_t* pixels) override;
    void GenerateMipmaps(TextureHandle handle) override;
    void SetTextureWrapMode(TextureHandle handle, Texture::WrapMode wrapMode) override;
    void SetTextureFilterMode(TextureHandle handle, Texture::FilterMode filterMode, bool useMipmaps) override;
    void SetTextureUnit(uint8_t textureUnit) override;
    void ActivateTexture(TextureHandle handle) override;

    TextureHandle CreateCubemap(const CubemapParams& params) override;
    void DestroyCubemap(TextureHandle handle) override;
    void ActivateCubemap(TextureHandle handle) override;

    BufferHandle CreateVertexBuffer(uint32_t vertexCount, const VertexDefinition& vertexDefinition, void* data, MeshUsage usage) override;
    void DestroyVertexBuffer(BufferHandle handle) override;
    void SetVertexBufferData(BufferHandle handle, uint32_t offset, uint32_t size, void* data) override;

    BufferHandle CreateIndexBuffer(uint32_t indexCount, uint16_t* indexData, MeshUsage usage) override;
    void DestroyIndexBuffer(BufferHandle handle) override;
    void SetIndexBufferData(BufferHandle handle, uint32_t indexCount, uint16_t* indexData) override;

    const char* GetShaderFileExtension() const override { return "glsl"; }
    ShaderHandle CreateShader(const ShaderParams& shaderParams) override;
    void DestroyShader(ShaderHandle handle) override;
    void ActivateShader(ShaderHandle handle) override;

    void SetShaderUniformInt(ShaderHandle handle, const char* name, int value) override;
    void SetShaderUniformFloat(ShaderHandle handle, const char* name, float value) override;
    void SetShaderUniformVector3(ShaderHandle handle, const char* name, const Vector3& value) override;
    void SetShaderUniformVector4(ShaderHandle handle, const char* name, const Vector4& value) override;
    void SetShaderUniformMatrix4(ShaderHandle handle, const char* name, const Matrix4& mat) override;
    void SetShaderUniformColor(ShaderHandle handle, const char* name, const Color32& color) override;

    void Draw(Primitive primitive, BufferHandle vertexBuffer) override;
    void Draw(Primitive primitive, BufferHandle vertexBuffer, uint32_t vertexOffset, uint32_t vertexCount) override;
    void Draw(Primitive primitive, BufferHandle vertexBuffer, BufferHandle indexBuffer) override;
    void Draw(Primitive primitive, BufferHandle vertexBuffer, BufferHandle indexBuffer, uint32_t indexOffset, uint32_t indexCount) override;

private:
    // Context handle for rendering in OpenGL.
    void* mContext = nullptr;
};

} // namespace GK3

#endif
