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
	// The result is 32-bit and belongs to the caller. It is nullptr if there is
	// no TinyGL in this build.
	Graphics::Surface *render(const W3DWorld &world, const Common::Array<W3DNode *> &cameras, int width, int height);

private:
	W3DRenderer(const W3DRenderer &);
	W3DRenderer &operator=(const W3DRenderer &);

	struct Part;

	struct Texture {
		uint32 source = 0;
		uint id = 0;
		bool hasAlpha = false;
	};

	void setSize(const W3DWorld &world, int width, int height);
	void drawCamera(const W3DWorld &world, const W3DNode &camera, bool isFirst);
	void setLights(const W3DWorld &world);
	void drawPart(const W3DWorld &world, const Part &part, const Math::Matrix4 &view);
	void drawParticles(const W3DWorld &world, const Part &part, const Math::Matrix4 &view);
	const Texture &getTexture(const W3DWorld &world, const Common::String &name);

	void *_context = nullptr;
	int _width = 0;
	int _height = 0;
	uint _faces = 0;
	Common::Array<Math::Matrix4> _lightTransforms;	// Without the ambient ones
	Common::HashMap<Common::String, Texture, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _textures;
};

} // End of namespace Director

#endif
