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

#include "twine/renderer/renderer_gl_scene.h"
#include "common/algorithm.h"

#if defined(USE_OPENGL_GAME) || defined(USE_OPENGL_SHADERS)

#include "graphics/managed_surface.h"
#include "graphics/opengl/context.h"

namespace TwinE {

GLSceneRenderer::GLSceneRenderer(Graphics::ManagedSurface &target, bool gpuMaterials) : IndexedGLRenderer(target) {
	_gpuMaterials = gpuMaterials;
}

GLSceneRenderer::~GLSceneRenderer() {
	if (OpenGLContext.type != OpenGL::kContextNone) {
		endDialogue();
		glDeleteTextures(1, &_workTexture);
		glDeleteTextures(1, &_spriteTexture);
		glDeleteTextures(1, &_imageTexture);
		glDeleteTextures(1, &_zoomTexture);
		glDeleteTextures(1, &_translucencyTexture);
	}
}

static GLuint createSceneTexture(int w, int h, GLenum format = GL_RGBA) {
	GLuint texture;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, nullptr);
	return texture;
}

void GLSceneRenderer::bindTranslucencyTable(const byte *table, uint32 generation) {
	const bool upload = !_translucencyTexture || _translucencyGeneration != generation;
	if (!_translucencyTexture)
		_translucencyTexture = createSceneTexture(256, 256, GL_ALPHA);
	glBindTexture(GL_TEXTURE_2D, _translucencyTexture);
	if (upload) {
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 256, GL_ALPHA, GL_UNSIGNED_BYTE, table);
		_translucencyGeneration = generation;
	}
}

void GLSceneRenderer::initSceneTextures(int w, int h) {
	_textureWidth = w;
	_textureHeight = h;
	_workTexture = createSceneTexture(w, h);
	_spriteTexture = createSceneTexture(kAtlasSize, kAtlasSize);
}

void GLSceneRenderer::beginScene(Graphics::ManagedSurface &work, bool clear) {
	if (_scene && !clear)
		return;
	_work = &work;
	_scene = true;
	beginDraw(_target.getBounds());
	if (clear) {
		// Keep the FBO bound while the grid submits bricks in painter order.
		_sprites.clear();
		_atlasX = _atlasY = _rowHeight = 0;
		glClearColor(0, 0, 0, 1);
		glClear(GL_COLOR_BUFFER_BIT);
		_dirty = _target.getBounds();
		_buildingGrid = true;
		_spans.resize(0);
		return;
	}

	uploadSurface(_workTexture, work);
	uploadSurface(_colorTexture, _target);
	endDraw();
}

void GLSceneRenderer::flushGrid() {
	if (!_spans.empty()) {
		drawTexture(_spriteTexture, _spans.data(), _spans.size(), true);
		_spans.resize(0);
	}
}

void GLSceneRenderer::endGrid() {
	if (_buildingGrid) {
		flushGrid();
		endDraw();
		_buildingGrid = false;
	}
}

void GLSceneRenderer::saveBackground(const Common::Rect &rect) {
	Common::Rect area(rect);
	area.clip(_target.getBounds());
	if (area.isEmpty())
		return;
	beginDraw(area);
	glBindTexture(GL_TEXTURE_2D, _workTexture);
	const int bottom = _target.h - area.bottom;
	glCopyTexSubImage2D(GL_TEXTURE_2D, 0, area.left, bottom, area.left, bottom, area.width(), area.height());
	endDraw();
}

static void appendQuad(Common::Array<IndexedGLRenderer::Vertex> &vertices, const Common::Rect &rect, float u0, float v0, float u1, float v1) {
	const float l = rect.left, t = rect.top, r = rect.right, b = rect.bottom;
	vertices.push_back({l, t, 0, u0, v0});
	vertices.push_back({r, t, 0, u1, v0});
	vertices.push_back({r, b, 0, u1, v1});
	vertices.push_back({l, t, 0, u0, v0});
	vertices.push_back({r, b, 0, u1, v1});
	vertices.push_back({l, b, 0, u0, v1});
}

bool GLSceneRenderer::blitSurface(const Graphics::Surface &surface, const Common::Rect &src, const Common::Rect &dst) {
	if (!surface.format.isCLUT8() || !Common::Rect(surface.w, surface.h).contains(src))
		return false;
	Common::Rect area(dst);
	area.clip(_target.getBounds());
	if (area.isEmpty() || src.isEmpty())
		return true;
	int w = src.width(), h = src.height();
	if (!OpenGLContext.NPOTSupported) {
		w = Common::nextHigher2<int>(w);
		h = Common::nextHigher2<int>(h);
	}
	if (MAX(w, h) > OpenGLContext.maxTextureSize)
		return false;

	// Dynamic CLUT8 images (including movie frames) must never enter the sprite cache.
	beginDraw(area);
	if (w > _imageWidth || h > _imageHeight) {
		glDeleteTextures(1, &_imageTexture);
		_imageWidth = MAX(w, _imageWidth);
		_imageHeight = MAX(h, _imageHeight);
		_imageTexture = createSceneTexture(_imageWidth, _imageHeight, GL_LUMINANCE);
	}
	glBindTexture(GL_TEXTURE_2D, _imageTexture);
	const void *pixels = surface.getBasePtr(src.left, src.top);
	if (surface.pitch != src.width()) {
		_staging.resize(src.width() * src.height());
		for (int y = 0; y < src.height(); ++y)
			memcpy(_staging.data() + y * src.width(), surface.getBasePtr(src.left, src.top + y), src.width());
		pixels = _staging.data();
	}
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, src.width(), src.height(), GL_LUMINANCE, GL_UNSIGNED_BYTE, pixels);
	_spans.resize(0);
	appendQuad(_spans, dst, 0, 0, (float)src.width() / _imageWidth, (float)src.height() / _imageHeight);
	drawTexture(_imageTexture, _spans.data(), _spans.size(), false);
	extendDirty(area);
	endDraw();
	return true;
}

void GLSceneRenderer::drawPoints(const Common::Array<ComputedVertex> &points, const Common::Rect &bounds) {
	if (points.empty())
		return;
	_spans.resize(0);
	for (const ComputedVertex &point : points)
		_spans.push_back({point.x + 0.5f, point.y + 0.5f, (float)point.intensity, 0, 0});
	DrawParams params;
	params.mode = kMatFlat;
	params.bounds = bounds;
	beginDraw(bounds);
	drawPrimitive(kPoints, _spans.data(), _spans.size(), params);
	extendDirty(bounds);
	endDraw();
}

void GLSceneRenderer::drawSpans(const Common::Array<Common::Rect> &spans, byte color) {
	if (spans.empty())
		return;
	_spans.resize(0);
	DrawParams params;
	params.mode = kMatFlat;
	params.color = color;
	params.bounds = spans.front();
	for (const Common::Rect &rect : spans) {
		appendQuad(_spans, rect, 0, 0, 0, 0);
		params.bounds.extend(rect);
	}
	for (Vertex &v : _spans)
		v.value = color;
	beginDraw(params.bounds);
	drawPrimitive(kTriangles, _spans.data(), _spans.size(), params);
	extendDirty(params.bounds);
	endDraw();
}

bool GLSceneRenderer::beginDialogue(const Common::Rect &caption) {
	if (!_scene || _savedWork)
		return false;
	beginDraw(_target.getBounds());
	// saveFrontBuffer() will populate the dialogue page immediately afterwards.
	_savedWork = _workTexture;
	_workTexture = createSceneTexture(_textureWidth, _textureHeight);
	_caption = caption;
	_caption.clip(_target.getBounds());
	if (!_caption.isEmpty())
		_captionTexture = createSceneTexture(OpenGLContext.NPOTSupported ? _caption.width() : Common::nextHigher2<int>(_caption.width()),
		                                    OpenGLContext.NPOTSupported ? _caption.height() : Common::nextHigher2<int>(_caption.height()));
	endDraw();
	return true;
}

void GLSceneRenderer::beginSpeakerFrame() {
	beginScene(*_work, false);
	if (_captionTexture) {
		beginDraw(_caption);
		glBindTexture(GL_TEXTURE_2D, _captionTexture);
		glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, _caption.left, _target.h - _caption.bottom, _caption.width(), _caption.height());
		endDraw();
	}
	SWAP(_savedWork, _workTexture);
}

void GLSceneRenderer::endSpeakerFrame() {
	beginScene(*_work, false);
	SWAP(_savedWork, _workTexture);
	if (_captionTexture) {
		beginDraw(_caption);
		_spans.resize(0);
		const int w = OpenGLContext.NPOTSupported ? _caption.width() : Common::nextHigher2<int>(_caption.width());
		const int h = OpenGLContext.NPOTSupported ? _caption.height() : Common::nextHigher2<int>(_caption.height());
		appendQuad(_spans, _caption, 0, (float)_caption.height() / h, (float)_caption.width() / w, 0);
		drawTexture(_captionTexture, _spans.data(), _spans.size(), false);
		extendDirty(_caption);
		endDraw();
	}
}

void GLSceneRenderer::endDialogue() {
	glDeleteTextures(1, &_savedWork);
	glDeleteTextures(1, &_captionTexture);
	_savedWork = _captionTexture = 0;
}

void GLSceneRenderer::restoreBackground(const Common::Rect &rect, const byte *mask, int x, int y) {
	Common::Rect area(rect);
	area.clip(_target.getBounds());
	if (area.isEmpty())
		return;
	const float u = 1.0f / _textureWidth;
	const float v = 1.0f / _textureHeight;
	auto span = [&](const Common::Rect &r) {
		appendQuad(_maskSpans, r, r.left * u, (_target.h - r.top) * v, r.right * u, (_target.h - r.bottom) * v);
	};
	if (mask) {
		const int end = MIN<int>(area.bottom, y + mask[1]);
		mask += 4;
		for (; y < end; ++y) {
			const int runs = *mask++;
			int left = x;
			for (int i = 0; i < runs; ++i) {
				const int right = left + *mask++;
				if ((i & 1) && right > left && y >= area.top && left < area.right && right > area.left)
					span(Common::Rect(MAX<int>(left, area.left), y, MIN<int>(right, area.right), y + 1));
				left = right;
			}
		}
	} else {
		span(area);
	}
	extendDirty(area);
	if (!mask || _maskSpans.size() >= 4096)
		endBrickMasks();
}

void GLSceneRenderer::queueBackgroundSpan(int left, int right, int y) {
	const Common::Rect area(left, y, right, y + 1);
	const float u = 1.0f / _textureWidth;
	const float v = 1.0f / _textureHeight;
	appendQuad(_maskSpans, area, left * u, (_target.h - y) * v, right * u, (_target.h - y - 1) * v);
	extendDirty(area);
	if (_maskSpans.size() >= 4096)
		endBrickMasks();
}

void GLSceneRenderer::endBrickMasks() {
	if (!_maskSpans.empty()) {
		beginDraw(_target.getBounds());
		drawTexture(_workTexture, _maskSpans.data(), _maskSpans.size(), false);
		endDraw();
		_maskSpans.resize(0);
	}
}

void GLSceneRenderer::zoom(const Common::Rect &src) {
	const Common::Rect dst = _target.getBounds();
	beginDraw(dst);
	if (!_zoomTexture)
		_zoomTexture = createSceneTexture(_textureWidth / 2, _textureHeight / 2);
	glBindTexture(GL_TEXTURE_2D, _zoomTexture);
	glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, src.left, _target.h - src.bottom, src.width(), src.height());
	_spans.resize(0);
	appendQuad(_spans, dst, 0, (float)src.height() / (_textureHeight / 2), (float)src.width() / (_textureWidth / 2), 0);
	drawTexture(_zoomTexture, _spans.data(), _spans.size(), false);
	extendDirty(dst);
	endDraw();
}

void GLSceneRenderer::drawSprite(int x, int y, const Graphics::ManagedSurface &sprite) {
	if (!drawScaledSprite(sprite, Common::Rect(x, y, x + sprite.w, y + sprite.h), nullptr, 0)) {
		syncBuffers(false);
		_target.transBlitFrom(sprite, Common::Point(x, y));
	}
}

bool GLSceneRenderer::drawScaledSprite(const Graphics::ManagedSurface &sprite, const Common::Rect &destination, const byte *table, uint32 generation) {
	if (sprite.w > kAtlasSize || sprite.h > kAtlasSize || (table && !_gpuMaterials))
		return false;
	const byte *key = (const byte *)sprite.getPixels();
	if (!_sprites.contains((uintptr)key)) {
		_staging.resize(sprite.w * sprite.h * 4);
		memset(_staging.data(), 0, _staging.size());
		for (int row = 0; row < sprite.h; ++row) {
			const byte *src = (const byte *)sprite.getBasePtr(0, row);
			byte *dst = _staging.data() + row * sprite.w * 4;
			for (int col = 0; col < sprite.w; ++col, dst += 4) {
				dst[0] = src[col];
				dst[3] = src[col] ? 255 : 0;
			}
		}
	}
	blit(destination, sprite.w, sprite.h, _target.getBounds(), key, table, generation);
	return true;
}

void GLSceneRenderer::drawGraph(int x, int y, const byte *graph, const Common::Rect &clip) {
	const int w = graph[0], h = graph[1];
	if (!w || !h || x >= clip.right || y >= clip.bottom || x + w <= clip.left || y + h <= clip.top)
		return;
	if (!_sprites.contains((uintptr)graph)) {
		_staging.resize(w * h * 4);
		memset(_staging.data(), 0, _staging.size());
		const byte *src = graph + 4;
		for (int row = 0; row < h; ++row) {
			int col = 0;
			const int runs = *src++;
			for (int run = 0; run < runs; ++run) {
				const byte code = *src++;
				const int length = (code & 63) + 1;
				const int op = code >> 6;
				if (op) {
					for (int i = 0; i < length && col + i < w; ++i) {
						byte *pixel = _staging.data() + (row * w + col + i) * 4;
						pixel[0] = src[op == 1 ? i : 0];
						pixel[3] = 255;
					}
					src += op == 1 ? length : 1;
				}
				col += length;
			}
		}
	}
	blit(Common::Rect(x, y, x + w, y + h), w, h, clip, graph, nullptr, 0);
}

void GLSceneRenderer::blit(const Common::Rect &rect, int w, int h, const Common::Rect &clip, const byte *key, const byte *table, uint32 generation) {
	Common::Rect visible(rect);
	visible.clip(clip);
	visible.clip(_target.getBounds());
	if (visible.isEmpty())
		return;
	if (!_buildingGrid)
		beginDraw(visible);
	if (!_sprites.contains((uintptr)key)) {
		if (_atlasX + w > kAtlasSize) {
			_atlasX = 0;
			_atlasY += _rowHeight;
			_rowHeight = 0;
		}
		if (_atlasY + h > kAtlasSize) {
			if (_buildingGrid)
				flushGrid();
			_sprites.clear();
			_atlasX = _atlasY = _rowHeight = 0;
		}
		glBindTexture(GL_TEXTURE_2D, _spriteTexture);
		glTexSubImage2D(GL_TEXTURE_2D, 0, _atlasX, _atlasY, w, h, GL_RGBA, GL_UNSIGNED_BYTE, _staging.data());
		_sprites[(uintptr)key] = Common::Rect(_atlasX, _atlasY, _atlasX + w, _atlasY + h);
		_atlasX += w;
		_rowHeight = MAX(_rowHeight, h);
	}
	const Common::Rect &src = _sprites[(uintptr)key];
	const float unit = 1.0f / kAtlasSize;
	if (!_buildingGrid)
		_spans.resize(0);
	// Bias scaled samples toward the original top-left sampling convention.
	if (w == rect.width() && h == rect.height()) {
		appendQuad(_spans, visible, (src.left + visible.left - rect.left) * unit, (src.top + visible.top - rect.top) * unit,
		           (src.left + visible.right - rect.left) * unit, (src.top + visible.bottom - rect.top) * unit);
	} else {
		const float du = -0.5f * w / rect.width() + 0.25f;
		const float dv = -0.5f * h / rect.height() + 0.25f;
		appendQuad(_spans, rect, (src.left + du) * unit, (src.top + dv) * unit, (src.right + du) * unit, (src.bottom + dv) * unit);
	}
	if (table) {
		drawTranslucent(_spriteTexture, _spans.data(), visible, table, generation);
		_spans.resize(0);
	} else if (!_buildingGrid || _spans.size() >= 4096) {
		flushGrid();
	}
	if (!_buildingGrid) {
		extendDirty(visible);
		endDraw();
	}
}

} // namespace TwinE

#endif
