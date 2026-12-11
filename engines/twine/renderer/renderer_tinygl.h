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

#ifndef TWINE_RENDERER_RENDERER_TINYGL_H
#define TWINE_RENDERER_RENDERER_TINYGL_H

#include "common/hashmap.h"
#include "graphics/tinygl/tinygl.h"
#include "twine/renderer/renderer_indexed.h"

namespace TwinE {

class TinyGLRenderer : public IndexedGLRenderer {
public:
	explicit TinyGLRenderer(Graphics::ManagedSurface &target);
	~TinyGLRenderer() override;

private:
	bool beginDraw(const Common::Rect &clip) override;
	void drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) override;
	void drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) override;
	void drawSpherePrimitive(const DrawParams &params) override;
	void readback(const Common::Rect &bounds) override;
	void endDraw() override;
	void setHolomapTexture(const byte *rgba) override;
	void setBodyTextureData(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) override;

	void createEffectTextures();
	void clearBodyTileCache();
	TGLuint getBodyTileTexture(uint16 texOffset, uint16 repMask, uint8 lightRow);
	void applyClipScissor(const Common::Rect &rect) const;

	Graphics::Surface _canvas;
	TinyGL::ContextHandle *_context = nullptr;
	Common::Rect _clip;
	TGLuint _holomapTexture = 0;
	TGLuint _teleTexture = 0;
	TGLuint _copperTexture = 0;
	TGLuint _bayerTexture = 0;
	byte _trameMaskEven[128]{};
	byte _trameMaskOdd[128]{};
	Common::Array<Vertex> _scratchVerts;
	const byte *_bodyAtlas = nullptr;
	uint32 _bodyAtlasGen = 0;
	const byte *_bodyClut = nullptr;
	uint32 _bodyClutGen = 0;
	Common::HashMap<uint64, TGLuint> _bodyTileCache;
};

} // namespace TwinE

#endif
