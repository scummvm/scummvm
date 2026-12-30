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

#include "awe/graphics_gl.h"
#include "awe/gfx.h"

#if defined(USE_OPENGL_GAME) || defined(USE_OPENGL_SHADERS)

#include "common/config-manager.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/renderer.h"
#include "graphics/opengl/context.h"
#include "awe/system_stub.h"

namespace Awe {

static const float WHITE[4] = { 1.f, 1.f, 1.f, 1.f };
static const float FULL_TEXTURE[4] = { 0.f, 0.f, 1.f, 1.f };

// The first and last characters of the original 8x8 font
static const int FONT_FIRST_CHAR = 0x20;
static const int FONT_NUM_CHARS = 96;

void GLTexture::upload(const void *data, int w, int h, GLenum format, GLenum type, GLint filter) {
	if (!_id) {
		glGenTextures(1, &_id);
	}
	_w = w;
	_h = h;

	glBindTexture(GL_TEXTURE_2D, _id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, type, data);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void GLTexture::clear() {
	if (_id) {
		glDeleteTextures(1, &_id);
		_id = 0;
	}
}

void DrawList::clear(uint8 color) {
	fillColor = color;
	entries.clear();
}

void DrawList::append(uint8 color, int count, const Point *vertices) {
	assert(count <= QuadStrip::MAX_VERTICES);

	entries.push_back(DrawListEntry());
	DrawListEntry &e = entries.back();
	e.color = color;
	e.numVertices = count;
	for (int i = 0; i < count; ++i) {
		e.vertices[i].x = vertices[i].x;
		e.vertices[i].y = vertices[i].y;
	}
}

static uint16 rgb555_to_565(const uint16 color) {
	const int r = (color >> 10) & 31;
	const int g = (color >> 5) & 31;
	const int b = color & 31;
	return (r << 11) | (g << 6) | b;
}

static void setVertex(GLVertex &vertex, float x, float y, float u, float v) {
	vertex.x = x * 2.f / GFX_W - 1.f;
	vertex.y = y * 2.f / GFX_H - 1.f;
	vertex.u = u;
	vertex.v = v;
}

GraphicsGL::GraphicsGL() {
	_fixUpPalette = FIXUP_PALETTE_NONE;
}

bool GraphicsGL::isSupported() const {
	return OpenGLContext.framebufferObjectSupported;
}

void GraphicsGL::init(int targetW, int targetH) {
	Gfx::init(targetW, targetH);
	_fbW = (targetW <= 0) ? (int)DEFAULT_FB_W : targetW;
	_fbH = (targetH <= 0) ? (int)DEFAULT_FB_H : targetH;

	initRenderer();
	initPages();
}

void GraphicsGL::fini() {
	_backgroundTex.clear();
	_fontTex.clear();
	_spritesTex.clear();
	_overlayTex.clear();
	glDeleteFramebuffers(NUM_LISTS, _pageFbo);
	glDeleteTextures(NUM_LISTS, _pageTex);
	finiRenderer();
}

void GraphicsGL::initPages() {
	glGenFramebuffers(NUM_LISTS, _pageFbo);
	glGenTextures(NUM_LISTS, _pageTex);

	for (int i = 0; i < NUM_LISTS; ++i) {
		glBindTexture(GL_TEXTURE_2D, _pageTex[i]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, _fbW, _fbH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
		glBindTexture(GL_TEXTURE_2D, 0);

		bindPage(i);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _pageTex[i], 0);
		const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		if (status != GL_FRAMEBUFFER_COMPLETE) {
			error("GraphicsGL::initPages() glCheckFramebufferStatus failed, ret %d", (int)status);
		}
		clearPage(0);
		unbindPage();
	}
}

void GraphicsGL::bindPage(int listNum) {
	assert(listNum >= 0 && listNum < NUM_LISTS);

	// The backend may use its own framebuffer for the screen, and may replace it
	// when the window changes, so it has to be restored after drawing on a page
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &_screenFbo);
	glBindFramebuffer(GL_FRAMEBUFFER, _pageFbo[listNum]);
	glViewport(0, 0, _fbW, _fbH);
	resetState();
}

void GraphicsGL::unbindPage() {
	glBindFramebuffer(GL_FRAMEBUFFER, _screenFbo);
}

void GraphicsGL::resetState() {
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_BLEND);
	// Keep the destination opaque, as pages are used as textures later on
	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

void GraphicsGL::clearPage(uint8 color) {
	float rgba[4];
	getColor(color, rgba);
	glClearColor(rgba[0], rgba[1], rgba[2], 1.f);
	glClear(GL_COLOR_BUFFER_BIT);
}

void GraphicsGL::getColor(uint8 color, float rgba[4]) const {
	const bool transparent = (color == COL_ALPHA);
	if (transparent) {
		color = ALPHA_COLOR_INDEX;
	}
	assert(color < 16);
	rgba[0] = _pal[color].r / 255.f;
	rgba[1] = _pal[color].g / 255.f;
	rgba[2] = _pal[color].b / 255.f;
	rgba[3] = transparent ? 192 / 255.f : 1.f;
}

void GraphicsGL::setFont(const uint8 *src, int w, int h) {
	_hasBitmapFont = (src != nullptr);
	if (_hasBitmapFont) {
		_fontTex.upload(src, w, h, GL_RGBA, GL_UNSIGNED_BYTE);
		return;
	}

	// Leave an empty cell between characters, so that filtering doesn't mix them
	const int fontW = FONT_NUM_CHARS * 16;
	const int fontH = 8;
	Common::Array<uint8> out(fontW * fontH * 4, 0);
	const uint8 *ft = FONT;
	for (int i = 0; i < FONT_NUM_CHARS; ++i) {
		for (int y = 0; y < 8; ++y) {
			const uint8 mask = *ft++;
			for (int x = 0; x < 8; ++x) {
				if (mask & (1 << (7 - x))) {
					memset(&out[(y * fontW + i * 16 + x) * 4], 255, 4);
				}
			}
		}
	}
	_fontTex.upload(out.data(), fontW, fontH, GL_RGBA, GL_UNSIGNED_BYTE);
}

void GraphicsGL::setPalette(const Color *colors, int count) {
	assert(count <= 16);
	for (int i = 0; i < count; ++i) {
		_pal[i].r = colors[i].r;
		_pal[i].g = colors[i].g;
		_pal[i].b = colors[i].b;
	}

	if (_fixUpPalette != FIXUP_PALETTE_REDRAW) {
		return;
	}

	for (int i = 0; i < NUM_LISTS; ++i) {
		const DrawList &list = _drawLists[i];
		bindPage(i);
		if (list.fillColor != COL_BMP) {
			clearPage(list.fillColor);
		}
		for (uint j = 0; j < list.entries.size(); ++j) {
			const DrawListEntry &e = list.entries[j];
			if (e.color != COL_PAGE) {
				drawVertices(i, e.color, e.numVertices, e.vertices);
			}
		}
		unbindPage();
	}
}

void GraphicsGL::setSpriteAtlas(const uint8 *src, int w, int h, int xSize, int ySize) {
	_spritesTex.upload(src, w, h, GL_RGBA, GL_UNSIGNED_BYTE);
	_spritesSizeX = xSize;
	_spritesSizeY = ySize;
}

void GraphicsGL::drawSprite(int listNum, int num, const Point *pt, uint8 color) {
	if (!_spritesTex._id) {
		return;
	}

	const int u = num % _spritesSizeX;
	const int v = num / _spritesSizeX;
	const float uv[4] = {
		(float)u / _spritesSizeX, (float)v / _spritesSizeY,
		(float)(u + 1) / _spritesSizeX, (float)(v + 1) / _spritesSizeY
	};
	bindPage(listNum);
	drawQuad(pt->x, pt->y, 18, 18, uv, WHITE, _spritesTex._id, true);
	unbindPage();
}

void GraphicsGL::drawBitmap(int listNum, const uint8 *data, int w, int h, int fmt) {
	switch (fmt) {
	case FMT_CLUT: {
		Common::Array<uint8> rgb(w * h * 3);
		for (int i = 0; i < w * h; ++i) {
			const Color &c = _pal[data[i] & 15];
			rgb[i * 3] = c.r;
			rgb[i * 3 + 1] = c.g;
			rgb[i * 3 + 2] = c.b;
		}
		_backgroundTex.upload(rgb.data(), w, h, GL_RGB, GL_UNSIGNED_BYTE);
		break;
	}
	case FMT_RGB:
		_backgroundTex.upload(data, w, h, GL_RGB, GL_UNSIGNED_BYTE);
		break;
	case FMT_RGB555: {
		Common::Array<uint16> rgb565(w * h);
		for (int i = 0; i < w * h; ++i) {
			rgb565[i] = rgb555_to_565(((const uint16 *)data)[i]);
		}
		_backgroundTex.upload(rgb565.data(), w, h, GL_RGB, GL_UNSIGNED_SHORT_5_6_5);
		break;
	}
	default:
		warning("GraphicsGL::drawBitmap() unhandled fmt %d w %d h %d", fmt, w, h);
		return;
	}

	bindPage(listNum);
	drawQuad(0, 0, GFX_W, GFX_H, FULL_TEXTURE, WHITE, _backgroundTex._id, false);
	unbindPage();

	_drawLists[listNum].clear(COL_BMP);
}

void GraphicsGL::drawPoint(int listNum, uint8 color, const Point *pt) {
	bindPage(listNum);
	drawVertices(listNum, color, 1, pt);
	unbindPage();

	if (_fixUpPalette != FIXUP_PALETTE_NONE) {
		_drawLists[listNum].append(color, 1, pt);
	}
}

void GraphicsGL::drawQuadStrip(int listNum, uint8 color, const QuadStrip *qs) {
	bindPage(listNum);
	drawVertices(listNum, color, qs->numVertices, qs->vertices);
	unbindPage();

	if (_fixUpPalette != FIXUP_PALETTE_NONE) {
		_drawLists[listNum].append(color, qs->numVertices, qs->vertices);
	}
}

void GraphicsGL::drawStringChar(int listNum, uint8 color, char c, const Point *pt) {
	const uint8 chr = (uint8)c;
	float uv[4];
	int x = pt->x;

	if (_hasBitmapFont) {
		// 16x16 characters
		uv[0] = (chr % 16) / 16.f;
		uv[1] = (chr / 16) / 16.f;
		uv[2] = uv[0] + 1 / 16.f;
		uv[3] = uv[1] + 1 / 16.f;
		x -= 8;
	} else {
		if (chr < FONT_FIRST_CHAR || chr >= FONT_FIRST_CHAR + FONT_NUM_CHARS) {
			return;
		}
		uv[0] = (float)(chr - FONT_FIRST_CHAR) / FONT_NUM_CHARS;
		uv[1] = 0.f;
		uv[2] = uv[0] + .5f / FONT_NUM_CHARS;
		uv[3] = 1.f;
	}

	float rgba[4];
	getColor(color, rgba);
	bindPage(listNum);
	drawQuad(x, pt->y, 8, 8, uv, rgba, _fontTex._id, true);
	unbindPage();
}

void GraphicsGL::drawVertices(int listNum, uint8 color, int count, const Point *vertices) {
	if (count <= 0) {
		return;
	}
	assert(count <= QuadStrip::MAX_VERTICES);

	float rgba[4] = { 1.f, 1.f, 1.f, 1.f };
	GLuint texture = 0;
	if (color == COL_PAGE) {
		if (listNum == 0) {
			// Page 0 can't be copied over itself
			return;
		}
		if (count < 4) {
			warning("GraphicsGL::drawVertices() invalid vertices count %d for drawing mode 0x11", count);
			return;
		}
		texture = _pageTex[0];
	} else {
		getColor(color, rgba);
	}

	GLVertex strip[QuadStrip::MAX_VERTICES];
	int stripSize = 0;

	// OpenGL ES 2 has no quad strips, and may not support wide points and lines,
	// so everything is drawn with triangle strips
	if (count == 1) {
		const float x = vertices[0].x;
		const float y = vertices[0].y;
		setVertex(strip[0], x - .5f, y - .5f, 0.f, 0.f);
		setVertex(strip[1], x + .5f, y - .5f, 0.f, 0.f);
		setVertex(strip[2], x - .5f, y + .5f, 0.f, 0.f);
		setVertex(strip[3], x + .5f, y + .5f, 0.f, 0.f);
		stripSize = 4;
	} else if (count == 2) {
		const int left = (vertices[1].x > vertices[0].x) ? 0 : 1;
		const float x1 = vertices[left].x;
		const float y1 = vertices[left].y;
		const float x2 = vertices[1 - left].x + 1;
		const float y2 = vertices[1 - left].y;
		// Lines are widened along the axis they advance the least on
		const bool horizontal = (x2 - x1) >= ABS(y2 - y1);
		const float dx = horizontal ? 0.f : .5f;
		const float dy = horizontal ? .5f : 0.f;
		setVertex(strip[0], x1 - dx, y1 - dy, 0.f, 0.f);
		setVertex(strip[1], x1 + dx, y1 + dy, 0.f, 0.f);
		setVertex(strip[2], x2 - dx, y2 - dy, 0.f, 0.f);
		setVertex(strip[3], x2 + dx, y2 + dy, 0.f, 0.f);
		stripSize = 4;
	} else {
		// The first half of the vertices is one side of the shape, going down,
		// and the second half is the other side, going up
		for (int i = 0; i < count / 2; ++i) {
			const Point *l = &vertices[i];
			const Point *r = &vertices[count - 1 - i];
			if (r->x <= l->x) {
				SWAP(l, r);
			}
			const float rx = r->x + 1;
			setVertex(strip[stripSize++], l->x, l->y, (float)l->x / GFX_W, (float)l->y / GFX_H);
			setVertex(strip[stripSize++], rx, r->y, rx / GFX_W, (float)r->y / GFX_H);
		}
	}

	if (color == COL_ALPHA) {
		glEnable(GL_BLEND);
	} else {
		glDisable(GL_BLEND);
	}
	drawStrip(strip, stripSize, rgba, texture);
}

void GraphicsGL::drawQuad(float x, float y, float w, float h, const float uv[4], const float rgba[4], GLuint texture, bool blend) {
	GLVertex strip[4];
	setVertex(strip[0], x, y, uv[0], uv[1]);
	setVertex(strip[1], x + w, y, uv[2], uv[1]);
	setVertex(strip[2], x, y + h, uv[0], uv[3]);
	setVertex(strip[3], x + w, y + h, uv[2], uv[3]);

	if (blend) {
		glEnable(GL_BLEND);
	} else {
		glDisable(GL_BLEND);
	}
	drawStrip(strip, 4, rgba, texture);
}

void GraphicsGL::fillRect(int x, int y, int w, int h, const float rgba[4]) {
	drawQuad(x, y, w, h, FULL_TEXTURE, rgba, 0, false);
}

void GraphicsGL::clearBuffer(int listNum, uint8 color) {
	bindPage(listNum);
	clearPage(color);
	unbindPage();

	_drawLists[listNum].clear(color);
}

void GraphicsGL::copyBuffer(int dstListNum, int srcListNum, int vscroll) {
	assert(srcListNum >= 0 && srcListNum < NUM_LISTS);
	if (dstListNum == srcListNum) {
		return;
	}

	const float yOffset = (float)vscroll * GFX_H / (GFX_H - 1);
	bindPage(dstListNum);
	drawQuad(0, yOffset, GFX_W, GFX_H, FULL_TEXTURE, WHITE, _pageTex[srcListNum], false);
	unbindPage();

	_drawLists[dstListNum] = _drawLists[srcListNum];
}

void GraphicsGL::drawBuffer(int listNum, SystemStub *stub) {
	assert(listNum >= 0 && listNum < NUM_LISTS);
	drawScreen(_pageTex[listNum], stub);
}

void GraphicsGL::drawScreen(GLuint texture, SystemStub *stub) {
	int w, h;
	float ar[4];
	stub->prepareScreen(w, h, ar);

	resetState();
	glViewport(0, 0, w, h);
	glClearColor(0.f, 0.f, 0.f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT);
	glViewport((int)(ar[0] * w), (int)(ar[1] * h), (int)(ar[2] * w), (int)(ar[3] * h));

	// Textures have their first line at the bottom, while the screen has it at the top
	static const float FLIPPED_TEXTURE[4] = { 0.f, 1.f, 1.f, 0.f };
	drawQuad(0, 0, GFX_W, GFX_H, FLIPPED_TEXTURE, WHITE, texture, false);

	stub->updateScreen();
}

void GraphicsGL::drawRect(int listNum, uint8 color, const Point *pt, int w, int h) {
	float rgba[4];
	getColor(color, rgba);

	bindPage(listNum);
	// horizontal
	fillRect(pt->x, pt->y, w, 1, rgba);
	fillRect(pt->x, pt->y + h - 1, w, 1, rgba);
	// vertical
	fillRect(pt->x, pt->y, 1, h, rgba);
	fillRect(pt->x + w - 1, pt->y, 1, h, rgba);
	unbindPage();
}

void GraphicsGL::drawBitmapOverlay(const Graphics::Surface &src, int fmt, SystemStub *stub) {
	if (fmt != FMT_RGBA) {
		// Only used by the 3DO version
		warning("STUB: GraphicsGL::drawBitmapOverlay() fmt %d", fmt);
		return;
	}

	assert(src.pitch == src.w * 4);
	// Keep the pixels of the original graphics sharp
	const GLint filter = (src.w == GFX_W) ? GL_NEAREST : GL_LINEAR;
	_overlayTex.upload(src.getPixels(), src.w, src.h, GL_RGBA, GL_UNSIGNED_BYTE, filter);
	drawScreen(_overlayTex._id, stub);
}

Gfx *GraphicsGL_create() {
	const uint32 available = Graphics::Renderer::getAvailableTypes() & (
#ifdef USE_OPENGL_GAME
		Graphics::kRendererTypeOpenGL |
#endif
#ifdef USE_OPENGL_SHADERS
		Graphics::kRendererTypeOpenGLShaders |
#endif
		0);
	if (!available) {
		return nullptr;
	}

	const Graphics::RendererType desired = Graphics::Renderer::parseTypeCode(ConfMan.get("renderer"));
	const Graphics::RendererType type = Graphics::Renderer::getBestMatchingType(desired, available);

#ifdef USE_OPENGL_SHADERS
	if (type == Graphics::kRendererTypeOpenGLShaders) {
		return GraphicsGLShaders_create();
	}
#endif
#ifdef USE_OPENGL_GAME
	if (type == Graphics::kRendererTypeOpenGL) {
		return GraphicsGLClassic_create();
	}
#endif
	return nullptr;
}

} // namespace Awe

#else

namespace Awe {

Gfx *GraphicsGL_create() {
	return nullptr;
}

} // namespace Awe

#endif
