/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#include "common/debug.h"
#include "common/system.h"

#include "graphics/managed_surface.h"

#include "magicturn/gfx_opengl_shaders.h"

namespace MagicTurn {

Renderer *CreateGfxOpenGLShader(OSystem *system) {
	return new ShaderRenderer(system);
}

ShaderRenderer::ShaderRenderer(OSystem *system) : Renderer(system), _vertexBuffer(0), _depthTest(false), _batchState(nullptr) {
}

ShaderRenderer::~ShaderRenderer() {
	OpenGL::Shader::freeBuffer(_vertexBuffer);
}

void ShaderRenderer::init() {
	debug("Initializing OpenGL Renderer with shaders");

	computeScreenViewport();

	static const char *const attributes[] = {"position", "texcoord", "color", "specularColor", nullptr};
	_triangleShader.reset(OpenGL::Shader::fromFiles("magicturn_triangle", attributes));
	_vertexBuffer = OpenGL::Shader::createBuffer(GL_ARRAY_BUFFER, 0, nullptr, GL_STREAM_DRAW);
	_triangleShader->enableVertexAttribute("position", _vertexBuffer, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, position));
	_triangleShader->enableVertexAttribute("texcoord", _vertexBuffer, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex, texCoord));
	_triangleShader->enableVertexAttribute("color", _vertexBuffer, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), offsetof(Vertex, color));
	_triangleShader->enableVertexAttribute("specularColor", _vertexBuffer, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), offsetof(Vertex, specularColor));
	_triangleShader->setUniform("tex", 0);

	Graphics::ManagedSurface white(1, 1, Graphics::PixelFormat::createFormatRGBA32());
	white.clear(white.format.RGBToColor(255, 255, 255));
	_whiteTexture.reset(new OpenGLTexture(&white, 1, true));
}

void ShaderRenderer::clear() {
	glViewport(_screenViewport.left, _screenViewport.top, _screenViewport.width(), _screenViewport.height());
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glDepthMask(GL_TRUE);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void ShaderRenderer::clearDepthBuffer() {
	flushBatch();
	glClear(GL_DEPTH_BUFFER_BIT);
}

void ShaderRenderer::flipBuffer() {
	flushBatch();
}

Graphics::Surface *ShaderRenderer::getScreenshot() {
	Graphics::Surface *surface = new Graphics::Surface();
	surface->create(_screenViewport.width(), _screenViewport.height(), Graphics::PixelFormat::createFormatRGBA32());
	_system->presentBuffer(); // Needed to read the pixels when antialiasing is enabled
	glReadPixels(_screenViewport.left, _screenViewport.top, _screenViewport.width(), _screenViewport.height(), GL_RGBA, GL_UNSIGNED_BYTE, surface->getPixels());
	surface->flipVertical(Common::Rect(surface->w, surface->h));
	return surface;
}

Texture *ShaderRenderer::createTexture(const Graphics::ManagedSurface *mipmaps, uint levelCount, bool filtered) {
	return new OpenGLTexture(mipmaps, levelCount, filtered);
}

void ShaderRenderer::setViewProjectionMatrix(const Math::Matrix4 &matrix) {
	flushBatch();
	Math::Matrix4 viewProjectionMatrix = matrix;
	viewProjectionMatrix.transpose(); // OpenGL expects matrices transposed when compared to ResidualVM's
	_triangleShader->setUniform("viewProjectionMatrix", viewProjectionMatrix);
	_modelMatrix = Math::Matrix4();
}

void ShaderRenderer::setupCameraPerspective(const Math::Matrix4 &cameraMatrix, float fov, float nearClipPlane, float farClipPlane) {
	// The camera looks along the z axis, and the y axis points down
	const float scale = 1.0f / tanf(fov * 0.5f);
	Math::Matrix4 projectionMatrix;
	projectionMatrix(0, 0) = scale;
	projectionMatrix(1, 1) = -scale * kOriginalWidth / kOriginalHeight;
	projectionMatrix(2, 2) = (farClipPlane + nearClipPlane) / (farClipPlane - nearClipPlane);
	projectionMatrix(2, 3) = -2.0f * farClipPlane * nearClipPlane / (farClipPlane - nearClipPlane);
	projectionMatrix(3, 2) = 1.0f;
	projectionMatrix(3, 3) = 0.0f;
	Math::Matrix4 viewMatrix = cameraMatrix;
	viewMatrix.invertAffineOrthonormal();
	setViewProjectionMatrix(projectionMatrix * viewMatrix);
	_depthTest = true;
}

void ShaderRenderer::setupCameraOrtho() {
	// Direct3D had the pixel centers at integer coordinates, so everything has to be moved by half a pixel. It is
	// slightly less than that, otherwise the texture coordinates of the texts would be exactly between two texels.
	const float kPixelOffset = 0.375f;
	Math::Matrix4 projectionMatrix;
	projectionMatrix(0, 0) = 2.0f / kOriginalWidth;
	projectionMatrix(0, 3) = kPixelOffset * projectionMatrix(0, 0) - 1.0f;
	projectionMatrix(1, 1) = -2.0f / kOriginalHeight;
	projectionMatrix(1, 3) = kPixelOffset * projectionMatrix(1, 1) + 1.0f;
	setViewProjectionMatrix(projectionMatrix);
	_depthTest = false;
}

void ShaderRenderer::setModelMatrix(const Math::Matrix4 &modelMatrix) {
	_modelMatrix = modelMatrix;
}

void ShaderRenderer::drawTriangles(const RenderState &state, const VertexArrays &vertices, const uint16 *indices, uint indexCount) {
	if (state.texture != _batchState.texture || state.blendMode != _batchState.blendMode || state.doubleSided != _batchState.doubleSided)
		flushBatch();
	_batchState = state;

	const Color black = {0, 0, 0, 0};
	for (uint i = 0; i < indexCount; i++) {
		const uint16 index = indices[i];
		Vertex vertex = {vertices.positions[index], vertices.texCoords[index], vertices.colors[index], black};
		if (vertices.specularColors)
			vertex.specularColor = vertices.specularColors[index];
		_modelMatrix.transform(&vertex.position, true);
		_batch.push_back(vertex);
	}
}

void ShaderRenderer::flushBatch() {
	if (_batch.empty())
		return;

	if (_depthTest)
		glEnable(GL_DEPTH_TEST);
	else
		glDisable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	if (_batchState.doubleSided)
		glDisable(GL_CULL_FACE);
	else
		glEnable(GL_CULL_FACE);

	if (_batchState.blendMode == kBlendNone)
		glDisable(GL_BLEND);
	else
		glEnable(GL_BLEND);
	switch (_batchState.blendMode) {
	case kBlendAdditive:
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);
		break;
	case kBlendMultiply:
		glBlendFunc(GL_DST_COLOR, GL_ZERO);
		break;
	default:
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		break;
	}

	const OpenGLTexture *texture = _batchState.texture ? static_cast<const OpenGLTexture *>(_batchState.texture) : _whiteTexture.get();
	glActiveTexture(GL_TEXTURE0);
	texture->bind(_screenViewport.width() != kOriginalWidth);

	_triangleShader->use();
	glBindBuffer(GL_ARRAY_BUFFER, _vertexBuffer);
	glBufferData(GL_ARRAY_BUFFER, _batch.size() * sizeof(Vertex), _batch.data(), GL_STREAM_DRAW);
	glDrawArrays(GL_TRIANGLES, 0, _batch.size());
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	_batch.resize(0);
}

} // End of namespace MagicTurn
