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

#ifndef TWINE_RENDERER_RENDERER_SOFTWARE_H
#define TWINE_RENDERER_RENDERER_SOFTWARE_H

#include "common/array.h"
#include "twine/renderer/renderer_interface.h"

namespace Graphics {
class ManagedSurface;
}

namespace TwinE {

class SoftwareRenderer : public RendererInterface {
public:
	explicit SoftwareRenderer(Graphics::ManagedSurface &target, int32 *depthBuffer = nullptr, bool writeDepth = true);

	void begin(const Common::Rect &clip) override;
	void drawPolygon(const CmdRenderPolygon &polygon, const ComputedVertex *vertices, int details) override;
	void setBodyTexture(const byte *atlas, uint32 atlasSize, uint32 atlasGeneration, const byte *clut, uint32 clutSize, uint32 clutGeneration) override;
	void setFogColorTable(const byte *table) { _fogColorTable = table; }
	void drawTexturedPolygon(const CmdRenderTexturedPolygon &polygon, const ComputedVertex *vertices) override;
	void setPrimitiveDepth(int32 start, int32 end) override;
	bool drawLine(int x1, int y1, int x2, int y2, byte color) override;
	void drawSphere(int x, int y, int radius, uint8 renderType, uint16 color, int details) override;
	void drawBox(const Common::Rect &rect, byte color) override;
	void shadeBox(const Common::Rect &rect, int32 colorAdj) override;
	void end() override {}

	void beginHolomap(const byte *image, uint32 size) override;
	void drawHolomapTriangle(const ComputedVertex *vertices, const ComputedVertex *texCoords) override;
	void endHolomap() override;

private:
	Graphics::ManagedSurface &_target;
	Common::Rect _clip;
	const byte *_holomapImage = nullptr;
	const byte *_bodyAtlas = nullptr;
	const byte *_bodyClut = nullptr;
	const byte *_fogColorTable = nullptr;
	int32 *_depthBuffer;
	bool _writeDepth;
	int32 _primitiveDepthStart = 0;
	int32 _primitiveDepthEnd = 0;
	Common::Array<int64> _depthLeft;
	Common::Array<int64> _depthRight;
	Common::Array<byte> _depthBackup;

	ComputedVertex _clippedPolygonVertices1[128];
	ComputedVertex _clippedPolygonVertices2[128];

	Common::Array<int16> _tabVerticG;
	Common::Array<int16> _tabVerticD;
	Common::Array<int16> _tabCoulG;
	Common::Array<int16> _tabCoulD;
	Common::Array<int16> _taby0;
	Common::Array<int16> _taby1;

	byte fogColor(byte index) const { return _fogColorTable ? _fogColorTable[index] : index; }
	void svgaPolyCopper(int16 vtop, int16 vbottom, uint16 color) const;
	void svgaPolyBopper(int16 vtop, int16 vbottom, uint16 color) const;
	void svgaPolyTriste(int16 vtop, int16 vbottom, uint16 color) const;
	void svgaPolyTele(int16 vtop, int16 vbottom, uint16 color) const;
	void svgaPolyTrans(int16 vtop, int16 vbottom, uint16 color) const;
	void svgaPolyTrame(int16 vtop, int16 vbottom, uint16 color) const;
	void svgaPolyGouraud(int16 vtop, int16 vbottom) const;
	void svgaPolyDith(int16 vtop, int16 vbottom) const;
	void svgaPolyMarbre(int16 vtop, int16 vbottom, uint16 color) const;
	void svgaPolyTriche(int16 vtop, int16 vbottom, uint16 color) const;
	bool computePoly(int16 polyRenderType, const ComputedVertex *vertices, int32 numVertices, int16 &vtop, int16 &vbottom);

	void fillVertices(int16 vtop, int16 vbottom, uint8 renderType, uint16 color, int details);
	void fillDepthVertices(int16 vtop, int16 vbottom, uint8 renderType, uint16 color, int details);
	bool computeSphere(int32 x, int32 y, int32 radius, int &vtop, int &vbottom);

	void fillTextPolyNoClip(int32 top, int32 bottom);
	void fillHolomapTriangle(int16 *pDest, int32 x1, int32 y1, int32 x2, int32 y2);
	void fillHolomapTriangles(const ComputedVertex &vertex1, const ComputedVertex &vertex2, const ComputedVertex &texCoord1, const ComputedVertex &texCoord2, int32 &top, int32 &bottom);

	// ClipGauche, ClipDroite, ClipHaut, ClipBas
	int16 leftClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices);
	int16 rightClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices);
	int16 topClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices);
	int16 bottomClip(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices);
	int32 computePolyMinMax(int16 polyRenderType, ComputedVertex **offTabPoly, int32 numVertices, int16 &vtop, int16 &vbottom);
};

} // namespace TwinE

#endif
