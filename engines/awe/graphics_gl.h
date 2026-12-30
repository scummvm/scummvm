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

#ifndef AWE_GRAPHICS_GL_H
#define AWE_GRAPHICS_GL_H

#include "graphics/opengl/system_headers.h"

#if defined(USE_OPENGL_GAME) || defined(USE_OPENGL_SHADERS)

#include "common/array.h"
#include "awe/gfx.h"

namespace Awe {

// Position in normalized device coordinates, plus texture coordinates
struct GLVertex {
	float x, y;
	float u, v;
};

struct GLTexture {
	GLuint _id = 0;
	int _w = 0, _h = 0;

	void upload(const void *data, int w, int h, GLenum format, GLenum type, GLint filter = GL_LINEAR);
	void clear();
};

struct DrawListEntry {
	uint8 color = 0;
	int numVertices = 0;
	Point vertices[QuadStrip::MAX_VERTICES];
};

// The primitives drawn on a page, used for redrawing it when the palette changes
struct DrawList {
	uint8 fillColor = 0;
	Common::Array<DrawListEntry> entries;

	void clear(uint8 color);
	void append(uint8 color, int count, const Point *vertices);
};

/**
 * Renders the game on four off-screen pages, one of which is then shown on the
 * screen. The subclasses only deal with submitting vertices to OpenGL.
 */
class GraphicsGL : public Gfx {
public:
	GraphicsGL();

	bool isSupported() const override;
	void init(int targetW, int targetH) override;
	void fini() override;

	void setFont(const uint8 *src, int w, int h) override;
	void setPalette(const Color *colors, int count) override;
	void setSpriteAtlas(const uint8 *src, int w, int h, int xSize, int ySize) override;
	void drawSprite(int listNum, int num, const Point *pt, uint8 color) override;
	void drawBitmap(int listNum, const uint8 *data, int w, int h, int fmt) override;
	void drawPoint(int listNum, uint8 color, const Point *pt) override;
	void drawQuadStrip(int listNum, uint8 color, const QuadStrip *qs) override;
	void drawStringChar(int listNum, uint8 color, char c, const Point *pt) override;
	void clearBuffer(int listNum, uint8 color) override;
	void copyBuffer(int dstListNum, int srcListNum, int vscroll = 0) override;
	void drawBuffer(int listNum, SystemStub *stub) override;
	void drawRect(int listNum, uint8 color, const Point *pt, int w, int h) override;
	void drawBitmapOverlay(const Graphics::Surface &src, int fmt, SystemStub *stub) override;

protected:
	// Called with a valid OpenGL context
	virtual void initRenderer() = 0;
	virtual void finiRenderer() = 0;

	/**
	 * Draw a triangle strip.
	 * @param rgba		Color, multiplied with the texture, if there is one
	 * @param texture	Texture to use, or 0 for a solid color
	 */
	virtual void drawStrip(const GLVertex *vertices, int count, const float rgba[4], GLuint texture) = 0;

private:
	enum {
		NUM_LISTS = 4,
		DEFAULT_FB_W = 1280,
		DEFAULT_FB_H = 800
	};

	int _fbW = 0, _fbH = 0;
	Color _pal[16];
	GLTexture _backgroundTex;
	GLTexture _fontTex;
	GLTexture _spritesTex;
	GLTexture _overlayTex;
	bool _hasBitmapFont = false;
	int _spritesSizeX = 0, _spritesSizeY = 0;
	GLint _screenFbo = 0;
	GLuint _pageFbo[NUM_LISTS] = { 0 };
	GLuint _pageTex[NUM_LISTS] = { 0 };
	DrawList _drawLists[NUM_LISTS];

	void initPages();
	void bindPage(int listNum);
	void unbindPage();
	void resetState();
	void clearPage(uint8 color);
	void getColor(uint8 color, float rgba[4]) const;
	void drawScreen(GLuint texture, SystemStub *stub);

	// These draw on the bound page, using the original 320x200 coordinates
	void drawVertices(int listNum, uint8 color, int count, const Point *vertices);
	void drawQuad(float x, float y, float w, float h, const float uv[4], const float rgba[4], GLuint texture, bool blend);
	void fillRect(int x, int y, int w, int h, const float rgba[4]);
};

#ifdef USE_OPENGL_GAME
GraphicsGL *GraphicsGLClassic_create();
#endif
#ifdef USE_OPENGL_SHADERS
GraphicsGL *GraphicsGLShaders_create();
#endif

} // namespace Awe

#endif

#endif
