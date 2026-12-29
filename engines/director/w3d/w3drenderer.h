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
#ifndef DIRECTOR_W3DRENDERER_H
#define DIRECTOR_W3DRENDERER_H

#include "common/hashmap.h"
#include "common/hash-str.h"

#include "director/w3d/w3d.h"

namespace Graphics {
struct Surface;
}

namespace Director {

// How a picture is mixed with what is drawn already
enum W3DBlendMode {
	kW3DDrawOpaque,
	kW3DDrawAlpha,
	kW3DDrawMultiplied,
	kW3DDrawAdded,
	kW3DDrawAddedAlpha
};

// Draws a world. What depends on the graphics library is in the subclasses.
class W3DRenderer {
public:
	virtual ~W3DRenderer() {}

	// Returns nullptr if this build has no renderer. OpenGL is only used if the
	// graphics mode does so too.
	static W3DRenderer *create(bool useOpenGL = false);

	// The cameras are drawn over each other, the first one gets the whole size.
	// If isScaled is set, their sizes are for the current size of the first one:
	// the others and all overlays are stretched to the new size, and the cameras
	// are not changed.
	// With isAntiAliased the edges are smooth, which takes about four times as long.
	// The result is 32-bit and belongs to the caller. It is nullptr on errors.
	Graphics::Surface *render(const Common::Array<W3DView> &views, int width, int height, bool isScaled = false, bool isAntiAliased = false);
	// Draws what the camera sees into a texture made for this. False on errors.
	bool renderToTexture(const W3DView &view, W3DTexture &texture);

protected:
	struct Light {
		Math::Vector3d color;
		Math::Vector4d position;	// In the world, a direction if w is 0
		Math::Vector3d direction;
		Math::Vector3d attenuation;
		bool hasSpecular;
		float angle;	// 180 if it is not a spot
		float exponent;
	};

	// Triangles or lines, and all what is needed to draw them
	struct DrawCall {
		Math::Matrix4 projection, modelView;
		bool isLines = false;
		const Math::Vector3d *positions = nullptr;
		const Math::Vector3d *normals = nullptr;		// Only needed with light
		const Math::Vector2d *coords = nullptr;			// Only needed with a texture
		const Math::Vector4d *colors = nullptr;			// Instead of color
		const Math::Vector3d *diffuseColors = nullptr;	// Instead of diffuse
		const uint32 *indices = nullptr;
		uint count = 0;

		uint texture = 0;
		bool isRepeatedS = true, isRepeatedT = true;
		bool isReplacing = false;	// The texture is not multiplied with the color

		bool isLit = false;
		Math::Vector4d ambient, diffuse, specular, emission;
		float shininess = 0;
		Math::Vector4d color = Math::Vector4d(1, 1, 1, 1);	// Without light

		uint visibility = 3;	// 1 for the front, 2 for the back
		bool isFlat = false;
		int renderStyle = 0;	// As in W3DShader
		bool isWritingDepth = true;
		W3DBlendMode blend = kW3DDrawOpaque;
		Math::Vector3d fogColor;
	};

	W3DRenderer() {}

	// Prepares a picture of this size, false if this is not possible. Everything
	// below is only called between start() and finish().
	// Has to call forgetTextures() if they do not exist any longer.
	virtual bool start(uint faces, int width, int height) = 0;
	virtual Graphics::Surface *finish() = 0;
	virtual void fill(const Common::Rect &rect, const Math::Vector3d &color) = 0;
	virtual void drawPicture(const Graphics::Surface &picture) = 0;	// Of the whole size
	// Only the visible part of the camera may be changed
	virtual void startCamera(const W3DNode &camera, const Common::Rect &visible, const Math::Matrix4 &view) = 0;
	virtual void finishCamera() {}
	virtual void setLights(const Common::Array<Light> &lights, const Math::Vector3d &ambient) = 0;
	virtual void draw(const DrawCall &call) = 0;
	// Graphics cards add the highlights to every texture, the software renderer of Director leaves them out for #replace
	virtual bool hasHighlightsOnReplaced() const { return false; }
	virtual void drawOverlay(const W3DOverlay &overlay, const Graphics::Surface &image, bool hasAlpha, const Common::Rect &cameraRect) = 0;
	// The pixels are RGBA bytes, the first line is the bottom
	virtual uint createTexture(const byte *pixels, int width, int height, bool isSmooth) = 0;
	virtual void deleteTexture(uint id) = 0;

	static uint getFaceCount(const W3DWorld &world);
	static float getFogDensity(const W3DNode &camera);
	static void getColumns(const Math::Matrix4 &matrix, float *columns);
	void forgetTextures() { _textures.clear(); }
	void deleteTextures();

	int _width = 0;
	int _height = 0;
	float _overlayScale[2] = { 1, 1 };

private:
	W3DRenderer(const W3DRenderer &);
	W3DRenderer &operator=(const W3DRenderer &);

	struct Part;

	struct Texture {
		bool isSmooth = false;
		uint32 source = 0;
		uint id = 0;
		bool hasAlpha = false;
		Common::SharedPtr<Graphics::Surface> image;	// Only for shaders with normal maps
	};
	struct Sampler;

	void drawCamera(const W3DWorld &world, const W3DNode &camera, bool isFirst);
	void drawOverlays(const W3DWorld &world, const W3DNode &camera, bool isBackdrop);
	void findLights(const W3DWorld &world, const W3DNode *root);
	bool drawPart(const W3DWorld &world, const Part &part, const Math::Matrix4 &view);
	void drawPainted(DrawCall &call, const Part &part, const W3DPainter &painter, const W3DMaterial &material);
	void drawHatched(DrawCall &call, const Part &part, const Math::Matrix4 &view, const W3DMaterial &material);
	void drawNormalMapped(DrawCall &call, const W3DWorld &world, const Part &part, const Math::Matrix4 &view, const W3DMaterial &material);
	bool getCoords(const W3DMesh &mesh, const W3DTextureLayer &layer, const Math::Matrix4 &modelView, Common::Array<Math::Vector2d> &coords) const;
	void drawFaces(DrawCall &call, W3DBlendMode blend);
	void drawLines(const Part &part, const Math::Matrix4 &view, bool isWritingDepth);
	void useImage(DrawCall &call, const Common::Array<byte> &pixels, int width, int height);
	bool getLight(const Part &part, Common::Array<float> &amounts) const;
	void drawParticles(const W3DWorld &world, const Part &part, const Math::Matrix4 &view);
	Texture &getTexture(const W3DWorld &world, const Common::String &name);

	int _samples = 1;		// Pixels drawn for one of the result, in each direction
	Common::Array<Math::Matrix4> _lightTransforms;	// Without the ambient ones
	Common::Array<Light> _lights;					// The same ones
	uint _smallFaces = 0;	// How many the shaders with normal maps can still use
	Math::Matrix4 _projection;
	Common::Array<uint> _images;	// Textures which are only used until the end of the frame

	// For shaders which only care about one light, the first which is not ambient
	bool _hasLight = false, _isLightDirectional = false;
	Math::Matrix4 _light;
	Math::Vector3d _lightColor, _ambient, _fogColor;

	Common::HashMap<Common::String, Texture, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _textures;
};

} // End of namespace Director

#endif
