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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/system.h"

#include "graphics/managed_surface.h"

#include "magicturn/gfx_tinygl.h"
#include "magicturn/gfx_tinygl_texture.h"

namespace MagicTurn {

Renderer *CreateGfxTinyGL(OSystem *system) {
	return new TinyGLRenderer(system);
}

TinyGLRenderer::TinyGLRenderer(OSystem *system) : Renderer(system), _context(nullptr) {
}

TinyGLRenderer::~TinyGLRenderer() {
	if (_context)
		TinyGL::destroyContext(_context);
}

void TinyGLRenderer::init() {
	debug("Initializing Software 3D Renderer");

	computeScreenViewport();

	const int kMaxTextureSize = 512;
	const uint32 kDrawCallMemorySize = 32 * 1024 * 1024; // Must contain all the triangles of a frame
	const bool dirtyRects = ConfMan.getBool("dirtyrects");
	_context = TinyGL::createContext(kOriginalWidth, kOriginalHeight, _system->getScreenFormat(), kMaxTextureSize, false,
			dirtyRects, kDrawCallMemorySize);
	TinyGL::setContext(_context);

	tglViewport(_screenViewport.left, _screenViewport.top, _screenViewport.width(), _screenViewport.height());
	tglClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	tglEnable(TGL_ALPHA_TEST);
	tglAlphaFunc(TGL_GREATER, 0.0f);
	tglDepthFunc(TGL_LEQUAL);
	tglShadeModel(TGL_SMOOTH);
	tglEnableClientState(TGL_VERTEX_ARRAY);
	tglEnableClientState(TGL_COLOR_ARRAY);
	tglEnableClientState(TGL_TEXTURE_COORD_ARRAY);

	// This mode is used for the specular colors, which only need the alpha of the texture
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_COMBINE_RGB, TGL_REPLACE);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_SOURCE0_RGB, TGL_PRIMARY_COLOR);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_OPERAND0_RGB, TGL_SRC_COLOR);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_COMBINE_ALPHA, TGL_MODULATE);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_SOURCE0_ALPHA, TGL_PRIMARY_COLOR);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_OPERAND0_ALPHA, TGL_SRC_ALPHA);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_SOURCE1_ALPHA, TGL_TEXTURE);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_OPERAND1_ALPHA, TGL_SRC_ALPHA);
}

void TinyGLRenderer::clear() {
	tglClear(TGL_COLOR_BUFFER_BIT | TGL_DEPTH_BUFFER_BIT);
}

void TinyGLRenderer::clearDepthBuffer() {
	tglClear(TGL_DEPTH_BUFFER_BIT);
}

void TinyGLRenderer::flipBuffer() {
	Common::List<Common::Rect> dirtyAreas;
	TinyGL::presentBuffer(dirtyAreas);

	Graphics::Surface glBuffer;
	TinyGL::getSurfaceRef(glBuffer);

	if (!dirtyAreas.empty()) {
		for (Common::List<Common::Rect>::iterator itRect = dirtyAreas.begin(); itRect != dirtyAreas.end(); ++itRect) {
			_system->copyRectToScreen(glBuffer.getBasePtr((*itRect).left, (*itRect).top), glBuffer.pitch,
					(*itRect).left, (*itRect).top, (*itRect).width(), (*itRect).height());
		}
	}
}

Graphics::Surface *TinyGLRenderer::getScreenshot() {
	return TinyGL::copyFromFrameBuffer(Graphics::PixelFormat::createFormatRGBA32());
}

Texture *TinyGLRenderer::createTexture(const Graphics::ManagedSurface *mipmaps, uint levelCount, bool filtered) {
	return new TinyGLTexture(mipmaps[0], filtered);
}

static void multMatrix(const Math::Matrix4 &m) {
	Math::Matrix4 matrix = m;
	matrix.transpose();
	tglMultMatrixf(matrix.getData());
}

void TinyGLRenderer::setupCameraPerspective(const Math::Matrix4 &cameraMatrix, float fov, float nearClipPlane, float farClipPlane) {
	const float right = nearClipPlane * tanf(fov * 0.5f);
	const float top = right * kOriginalHeight / kOriginalWidth;
	tglMatrixMode(TGL_PROJECTION);
	tglLoadIdentity();
	tglFrustum(-right, right, -top, top, nearClipPlane, farClipPlane);
	tglScalef(1.0f, -1.0f, -1.0f); // The camera looks along the z axis, and the y axis points down
	Math::Matrix4 viewMatrix = cameraMatrix;
	viewMatrix.invertAffineOrthonormal();
	multMatrix(viewMatrix);
	tglMatrixMode(TGL_MODELVIEW);
	tglLoadIdentity();
	tglEnable(TGL_DEPTH_TEST);
}

void TinyGLRenderer::setupCameraOrtho() {
	tglMatrixMode(TGL_PROJECTION);
	tglLoadIdentity();
	tglOrtho(0.0f, kOriginalWidth, kOriginalHeight, 0.0f, -1.0f, 1.0f);
	tglMatrixMode(TGL_MODELVIEW);
	tglLoadIdentity();
	tglDisable(TGL_DEPTH_TEST);
}

void TinyGLRenderer::setModelMatrix(const Math::Matrix4 &modelMatrix) {
	tglLoadIdentity();
	multMatrix(modelMatrix);
}

void TinyGLRenderer::drawTriangles(const RenderState &state, const VertexArrays &vertices, const uint16 *indices, uint indexCount) {
	if (state.doubleSided)
		tglDisable(TGL_CULL_FACE);
	else
		tglEnable(TGL_CULL_FACE);

	if (state.blendMode == kBlendNone)
		tglDisable(TGL_BLEND);
	else
		tglEnable(TGL_BLEND);
	switch (state.blendMode) {
	case kBlendAdditive:
		tglBlendFunc(TGL_SRC_ALPHA, TGL_ONE);
		break;
	case kBlendMultiply:
		tglBlendFunc(TGL_DST_COLOR, TGL_ZERO);
		break;
	default:
		tglBlendFunc(TGL_SRC_ALPHA, TGL_ONE_MINUS_SRC_ALPHA);
		break;
	}

	if (state.texture) {
		tglEnable(TGL_TEXTURE_2D);
		static_cast<const TinyGLTexture *>(state.texture)->bind();
	} else {
		tglDisable(TGL_TEXTURE_2D);
	}

	tglVertexPointer(3, TGL_FLOAT, sizeof(Math::Vector3d), vertices.positions);
	tglTexCoordPointer(2, TGL_FLOAT, sizeof(Math::Vector2d), vertices.texCoords);
	tglColorPointer(4, TGL_UNSIGNED_BYTE, sizeof(Color), vertices.colors);
	tglDrawElements(TGL_TRIANGLES, indexCount, TGL_UNSIGNED_SHORT, indices);
	if (vertices.specularColors)
		drawSpecularColors(state, vertices, indices, indexCount);
}

// The vertices can only have one color, so this needs a second pass
void TinyGLRenderer::drawSpecularColors(const RenderState &state, const VertexArrays &vertices, const uint16 *indices, uint indexCount) {
	tglEnable(TGL_BLEND);
	if (state.blendMode == kBlendNone) {
		tglBlendFunc(TGL_ONE, TGL_ONE);
		tglDisable(TGL_TEXTURE_2D);
	} else {
		tglBlendFunc(TGL_SRC_ALPHA, TGL_ONE);
		tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_COMBINE);
	}
	tglColorPointer(4, TGL_UNSIGNED_BYTE, sizeof(Color), vertices.specularColors);
	tglDrawElements(TGL_TRIANGLES, indexCount, TGL_UNSIGNED_SHORT, indices);
	tglTexEnvi(TGL_TEXTURE_ENV, TGL_TEXTURE_ENV_MODE, TGL_MODULATE);
}

} // End of namespace MagicTurn
