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

#ifndef DIRECTOR_W3D_W3DRENDERER_TINYGL_H
#define DIRECTOR_W3D_W3DRENDERER_TINYGL_H

#include "director/w3d/w3drenderer.h"

namespace Director {

class W3DRendererTinyGL : public W3DRenderer {
public:
	~W3DRendererTinyGL() override;

protected:
	bool start(uint faces, int width, int height) override;
	Graphics::Surface *finish() override;
	void fill(const Common::Rect &rect, const Math::Vector3d &color) override;
	void drawPicture(const Graphics::Surface &picture) override;
	void startCamera(const W3DNode &camera, const Common::Rect &visible, const Math::Matrix4 &view) override;
	void finishCamera() override;
	void setLights(const Common::Array<Light> &lights, const Math::Vector3d &ambient) override;
	void draw(const DrawCall &call) override;
	void drawOverlay(const W3DOverlay &overlay, const Graphics::Surface &image, bool hasAlpha, const Common::Rect &cameraRect) override;
	uint createTexture(const byte *pixels, int width, int height, bool isSmooth) override;
	void deleteTexture(uint id) override;

private:
	Graphics::Surface getScreen() const;	// The part which is used

	void *_context = nullptr;
	int _contextWidth = 0, _contextHeight = 0;
	uint _faces = 0;
};

} // End of namespace Director

#endif
