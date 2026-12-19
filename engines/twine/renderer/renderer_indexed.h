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

#ifndef TWINE_RENDERER_RENDERER_INDEXED_H
#define TWINE_RENDERER_RENDERER_INDEXED_H

#include "common/array.h"
#include "twine/renderer/renderer_interface.h"

namespace Graphics {
class ManagedSurface;
}

namespace TwinE {

class IndexedGLRenderer : public RendererInterface {
public:
	explicit IndexedGLRenderer(Graphics::ManagedSurface &target);

	void begin(const Common::Rect &clip) override;
	void drawPolygon(const CmdRenderPolygon &polygon, const ComputedVertex *vertices, int details) override;
	void setBodyTexture(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) override;
	void drawTexturedPolygon(const CmdRenderTexturedPolygon &polygon, const ComputedVertex *vertices) override;
	bool drawLine(int x1, int y1, int x2, int y2, byte color) override;
	void drawSphere(int x, int y, int radius, uint8 renderType, uint16 color, int details) override;
	void drawBox(const Common::Rect &rect, byte color) override;
	void shadeBox(const Common::Rect &rect, int32 colorAdj) override;
	void end() override;

	void beginHolomap(const byte *image, uint32 size) override;
	void drawHolomapTriangle(const ComputedVertex *vertices, const ComputedVertex *texCoords) override;
	void endHolomap() override;

	enum Primitive {
		kLines,
		kPoints,
		kTriangles
	};

	enum MaterialMode {
		kMatFlat,
		kMatGouraud,
		kMatDither,
		kMatTele,
		kMatCopper,
		kMatBopper,
		kMatMarble,
		kMatTrame,
		kMatTrans,
		kMatShadeBox,
		kMatHolomap,
		kMatBodyTex
	};

	struct Vertex {
		float x, y;
		float value;
		float u, v;
	};

	struct Trapezoid {
		float y0, y1;
		float xL0, xR0;
		float xL1, xR1;
		float cL0, cL1;
	};

	struct DrawParams {
		MaterialMode mode = kMatFlat;
		uint16 color = 0;
		int vtop = 0;
		bool isSphere = false;
		int sphereX = 0;
		int sphereY = 0;
		int sphereRadius = 0;
		Common::Rect bounds;
		uint8 texRenderType = 0;
		bool chromaKey = false;
		int16 flatLight = 0;
		uint16 texOffset = 0;
		uint16 repMask = 0xFFFF;
	};

protected:

	virtual bool beginDraw(const Common::Rect &clip) = 0;
	virtual void drawPrimitive(Primitive mode, const Vertex *vertices, int count, const DrawParams &params) = 0;
	virtual void drawMarbleTrapezoids(const Trapezoid *traps, int count, const DrawParams &params) = 0;
	virtual void drawSpherePrimitive(const DrawParams &params) = 0;
	virtual void readback(const Common::Rect &bounds) = 0;
	virtual void endDraw() = 0;
	virtual void setHolomapTexture(const byte *rgba) = 0;
	virtual void setBodyTextureData(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) = 0;

	void copyIndexedRow(const byte *src, int x, int y, int width);
	const Common::Rect &clipRect() const { return _clip; }

	Graphics::ManagedSurface &_target;

	Common::Rect _dirty;
	bool _scene = false;
	bool _gpuMaterials = false;
	void flush();
	void extendDirty(const Common::Rect &bounds);

private:
	bool computeClippedBounds(int left, int top, int right, int bottom, Common::Rect &bounds) const;

	Common::Rect _clip;

	Common::Array<Vertex> _scratchVerts;
	Common::Array<Trapezoid> _scratchTraps;
	bool _active = false;
};

} // namespace TwinE

#endif
