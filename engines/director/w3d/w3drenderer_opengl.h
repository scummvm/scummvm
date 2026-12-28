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

#ifndef DIRECTOR_W3D_W3DRENDERER_OPENGL_H
#define DIRECTOR_W3D_W3DRENDERER_OPENGL_H

#include "director/w3d/w3drenderer.h"

namespace Director {

// Draws into its own buffer, and the result is read back. That needs no 3D
// graphics mode, all what is 2D stays as it is.
// shortcut: only for OpenGL with its fixed functions. OpenGL ES needs shaders.
class W3DRendererOpenGL : public W3DRenderer {
public:
	~W3DRendererOpenGL() override;

	// Whether the graphics mode uses OpenGL, and one that is good enough
	static bool isAvailable();

protected:
	bool start(uint faces, int width, int height) override;
	Graphics::Surface *finish() override;
	void fill(const Common::Rect &rect, const Math::Vector3d &color) override;
	void drawPicture(const Graphics::Surface &picture) override;
	void startCamera(const W3DNode &camera, const Common::Rect &visible, const Math::Matrix4 &view) override;
	void setLights(const Common::Array<Light> &lights, const Math::Vector3d &ambient) override;
	void draw(const DrawCall &call) override;
	bool hasHighlightsOnReplaced() const override { return true; }
	void drawOverlay(const W3DOverlay &overlay, const Graphics::Surface &image, bool hasAlpha, const Common::Rect &cameraRect) override;
	uint createTexture(const byte *pixels, int width, int height, bool isSmooth) override;
	void deleteTexture(uint id) override;

private:
	void restoreState();

	uint _generation = 0;	// Of the context which has the textures
	uint _oldFrameBuffer = 0, _oldProgram = 0;
};

} // End of namespace Director

#endif
