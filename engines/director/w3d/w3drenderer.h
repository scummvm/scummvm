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

// Draws a world with TinyGL
class W3DRenderer {
public:
	W3DRenderer() {}
	~W3DRenderer();

	// The cameras are drawn over each other, the first one gets the whole size.
	// If isScaled is set, their sizes are for the current size of the first one:
	// the others and all overlays are stretched to the new size, and the cameras
	// are not changed.
	// With isAntiAliased the edges are smooth, which takes about four times as long.
	// The result is 32-bit and belongs to the caller. It is nullptr if there is
	// no TinyGL in this build.
	Graphics::Surface *render(const W3DWorld &world, const Common::Array<W3DNode *> &cameras, int width, int height, bool isScaled = false, bool isAntiAliased = false);

private:
	W3DRenderer(const W3DRenderer &);
	W3DRenderer &operator=(const W3DRenderer &);

	struct Part;

	struct Texture {
		bool isSmooth = false;
		uint32 source = 0;
		uint id = 0;
		bool hasAlpha = false;
	};

	void setSize(const W3DWorld &world, int width, int height);
	void drawCamera(const W3DWorld &world, const W3DNode &camera, bool isFirst);
	void drawOverlays(const W3DWorld &world, const W3DNode &camera, bool isBackdrop);
	void setLights(const W3DWorld &world, const W3DNode *root);
	void drawPart(const W3DWorld &world, const Part &part, const Math::Matrix4 &view);
	void drawPainted(const Part &part, const W3DPainter &painter, const W3DMaterial &material);
	void drawHatched(const Part &part, const Math::Matrix4 &view, const W3DMaterial &material);
	void drawFaces(const W3DMesh &mesh, bool blend, uint source, uint destination);
	void drawLines(const Part &part, const Math::Matrix4 &view);
	void useImage(const Common::Array<byte> &pixels, int width, int height, bool isSmooth);
	bool getLight(const Part &part, Common::Array<float> &amounts) const;
	void drawParticles(const W3DWorld &world, const Part &part, const Math::Matrix4 &view);
	const Texture &getTexture(const W3DWorld &world, const Common::String &name);

	void *_context = nullptr;
	int _width = 0;
	int _height = 0;
	uint _faces = 0;
	float _overlayScale[2] = { 1, 1 };
	int _samples = 1;		// Pixels drawn for one of the result, in each direction
	Common::Array<Math::Matrix4> _lightTransforms;	// Without the ambient ones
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
