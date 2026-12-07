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

#include "twine/renderer/renderer_software.h"

namespace TwinE {

class IndexedGLRenderer : public RendererInterface {
public:
	explicit IndexedGLRenderer(Graphics::ManagedSurface &target);

	void begin(const Common::Rect &clip) override;
	void drawPolygon(const CmdRenderPolygon &polygon, const ComputedVertex *vertices, int details) override;
	void drawLine(int x1, int y1, int x2, int y2, byte color) override;
	void drawSphere(int x, int y, int radius, uint8 renderType, uint16 color, int details) override;
	void end() override;

	void beginHolomap(const byte *image, uint32 size) override;
	void drawHolomapTriangle(const ComputedVertex *vertices, const ComputedVertex *texCoords) override;
	void endHolomap() override;

protected:
	enum Primitive { kLines,
					 kPoints,
					 kTriangleFan,
					 kTriangles };

	struct Vertex {
		float x, y;
		float index;
		float u, v;
	};

	virtual bool beginDraw(const Common::Rect &clip) = 0;
	virtual void drawVertices(Primitive mode, const Vertex *vertices, int count) = 0;
	virtual void readback(const Common::Rect &bounds) = 0;
	virtual void endDraw() = 0;
	virtual void setHolomapTexture(const byte *rgba) = 0;

	void copyIndexedRow(const byte *src, int x, int y, int width);
	Graphics::ManagedSurface &_target;

private:
	void flush();
	bool extendBounds(int left, int top, int right, int bottom);
	bool extendBounds(const ComputedVertex *vertices, int count);

	SoftwareRenderer _software;
	Common::Rect _clip;
	Common::Rect _dirty;
	bool _active = false;
};

} // namespace TwinE

#endif
