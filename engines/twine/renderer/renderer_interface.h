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

#ifndef TWINE_RENDERER_RENDERER_INTERFACE_H
#define TWINE_RENDERER_RENDERER_INTERFACE_H

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"

#define POLYGONTYPE_FLAT 0
#define POLYGONTYPE_TELE 1
// horizontal color adjustment with changing pattern over the polygon
#define POLYGONTYPE_COPPER 2
#define POLYGONTYPE_BOPPER 3
#define POLYGONTYPE_MARBLE 4
#define POLYGONTYPE_TRANS 5
#define POLYGONTYPE_TRAME 6
#define POLYGONTYPE_GOURAUD 7
#define POLYGONTYPE_DITHER 8
#define POLYGONTYPE_OUTLINE 9

namespace Graphics {
class ManagedSurface;
struct Surface;
}

namespace TwinE {

struct ComputedVertex {
	int16 intensity = 0;
	int16 x = 0;
	int16 y = 0;
	uint16 u = 0;
	uint16 v = 0;
	uint16 depth = 0;
};

struct CmdRenderPolygon {
	uint8 renderType = 0;
	uint8 numVertices = 0;
	int16 colorIndex = 0; // intensity
						  // followed by Vertex array
};

enum TexturedRenderType : uint8 {
	kTexturedSolid = 0,
	kTexturedFlat = 1,
	kTexturedGouraud = 2
};

struct CmdRenderTexturedPolygon {
	uint8 renderType = 0;    // TexturedRenderType
	uint8 chromaKey = 0;     // 1 for INCRUST types (texel 0 = transparent)
	uint8 numVertices = 0;
	int16 flatIntensity = 0; // 0..15 for flat
	uint16 texOffset = 0;    // byte offset in 256x256 atlas
	uint16 repMask = 0xFFFF; // maskX | (maskY << 8)
};

constexpr int kHolomapTextureSize = 256;

class RendererInterface {
public:
	virtual ~RendererInterface() = default;

	virtual void beginScene(Graphics::ManagedSurface &work, bool clear) {}
	virtual void endGrid() {}
	virtual void queueBackgroundSpan(int left, int right, int y) {}
	virtual void endBrickMasks() {}
	virtual bool inScene() const { return false; }
	virtual void syncBuffers(bool workOnly = false) {}
	virtual bool presentScene() { return false; }
	virtual void saveBackground(const Common::Rect &rect) {}
	virtual void restoreBackground(const Common::Rect &rect, const byte *mask = nullptr, int x = 0, int y = 0) {}
	virtual void drawPoints(const Common::Array<ComputedVertex> &points, const Common::Rect &bounds) {}
	virtual bool blitSurface(const Graphics::Surface &surface, const Common::Rect &src, const Common::Rect &dst) { return false; }
	virtual void drawSpans(const Common::Array<Common::Rect> &spans, byte color) {}
	virtual bool beginDialogue(const Common::Rect &caption) { return false; }
	virtual void beginSpeakerFrame() {}
	virtual void endSpeakerFrame() {}
	virtual void endDialogue() {}
	virtual void zoom(const Common::Rect &src) {}
	virtual bool drawScaledSprite(const Graphics::ManagedSurface &sprite, const Common::Rect &dst, const byte *table, uint32 generation) { return false; }
	virtual void drawSprite(int x, int y, const Graphics::ManagedSurface &sprite) {}
	virtual void drawGraph(int x, int y, const byte *graph, const Common::Rect &clip) {}

	// TwinE's clip rectangle includes its bottom and right edges.
	virtual void begin(const Common::Rect &clip) = 0;
	virtual void drawPolygon(const CmdRenderPolygon &polygon, const ComputedVertex *vertices, int details) = 0;
	virtual void setBodyTexture(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) = 0;
	virtual void drawTexturedPolygon(const CmdRenderTexturedPolygon &polygon, const ComputedVertex *vertices) = 0;
	virtual void setPrimitiveDepth(int32 start, int32 end) {}
	virtual bool drawLine(int x1, int y1, int x2, int y2, byte color) = 0;
	virtual void drawSphere(int x, int y, int radius, uint8 renderType, uint16 color, int details) = 0;
	virtual void drawBox(const Common::Rect &rect, byte color) = 0;
	virtual void shadeBox(const Common::Rect &rect, int32 colorAdj) = 0;
	virtual void end() = 0;

	virtual void beginHolomap(const byte *image, uint32 size) = 0;
	virtual void drawHolomapTriangle(const ComputedVertex *vertices, const ComputedVertex *texCoords) = 0;
	virtual void endHolomap() = 0;
};

} // namespace TwinE

#endif
