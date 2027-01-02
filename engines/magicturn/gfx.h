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

#ifndef MAGICTURN_GFX_H
#define MAGICTURN_GFX_H

#include "common/rect.h"

#include "graphics/renderer.h"

#include "math/matrix4.h"
#include "math/rect2d.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

class OSystem;

namespace Graphics {
class ManagedSurface;
struct Surface;
}

namespace MagicTurn {

struct Color {
	byte r;
	byte g;
	byte b;
	byte a;

	static Color fromRGB(uint32 rgb) { return {(byte)(rgb >> 16), (byte)(rgb >> 8), (byte)rgb, 255}; }

	/** @param brightness	clipped between 0 and 255 */
	static Color fromBrightness(float brightness, byte alpha = 255) {
		const byte value = (byte)CLIP(brightness, 0.0f, 255.0f);
		return {value, value, value, alpha};
	}
};

class Texture {
public:
	virtual ~Texture() {}
};

/** Fully transparent pixels are discarded in all the modes */
enum BlendMode {
	kBlendNone,
	kBlendAlpha,
	kBlendAdditive,
	kBlendMultiply
};

struct RenderState {
	const Texture *texture; // nullptr for none
	BlendMode blendMode;
	bool doubleSided;

	explicit RenderState(const Texture *tex, BlendMode blend = kBlendNone, bool bothSides = false) :
			texture(tex), blendMode(blend), doubleSided(bothSides) {}
};

/** The attributes of the vertices */
struct VertexArrays {
	const Math::Vector3d *positions;
	const Math::Vector2d *texCoords;
	const Color *colors;         // Multiplied by the texture
	const Color *specularColors; // Added to the texture, nullptr for none. The alpha is the same as in the other color.
};

/** The front faces have their vertices in counterclockwise order */
class Renderer {
public:
	explicit Renderer(OSystem *system);
	virtual ~Renderer() {}

	virtual void init() = 0;
	virtual void clear() = 0;
	virtual void clearDepthBuffer() = 0;

	/** Finish the current frame */
	virtual void flipBuffer() = 0;

	/** Get a copy of the current frame. The caller has to free it. */
	virtual Graphics::Surface *getScreenshot() = 0;

	/**
	 * Create a texture from its mipmaps, which must be in the RGBA32 format
	 *
	 * @param filtered	false for the textures that are drawn at their original size
	 */
	virtual Texture *createTexture(const Graphics::ManagedSurface *mipmaps, uint levelCount, bool filtered) = 0;

	/** Draw in the world, from the point of view of a camera. The field of view is horizontal, in radians. */
	virtual void setupCameraPerspective(const Math::Matrix4 &cameraMatrix, float fov, float nearClipPlane, float farClipPlane) = 0;

	/** Draw on the screen, in pixels of the original resolution */
	virtual void setupCameraOrtho() = 0;

	virtual void setModelMatrix(const Math::Matrix4 &modelMatrix) = 0;
	virtual void drawTriangles(const RenderState &state, const VertexArrays &vertices, const uint16 *indices, uint indexCount) = 0;
	void drawRect2D(const RenderState &state, const Math::Rect2d &rect, const Math::Rect2d &texRect, const Color &color);

	/** Fit the frame in the window, to be called when the size of the window changes */
	void computeScreenViewport();
	const Common::Rect &viewport() const { return _screenViewport; }

	static const int kOriginalWidth = 640;
	static const int kOriginalHeight = 480;

protected:
	OSystem *_system;
	Common::Rect _screenViewport;
};

/** Get the type of the renderer selected by the user, or of the closest one that is available */
Graphics::RendererType determineRendererType();

Renderer *createRenderer(OSystem *system);
Renderer *CreateGfxOpenGLShader(OSystem *system);
Renderer *CreateGfxTinyGL(OSystem *system);

} // End of namespace MagicTurn

#endif // MAGICTURN_GFX_H
