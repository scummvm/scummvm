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

#ifndef TWINE_RENDERER_RENDERER_GL_SCENE_H
#define TWINE_RENDERER_RENDERER_GL_SCENE_H

#include "common/hashmap.h"
#include "graphics/opengl/system_headers.h"
#include "twine/renderer/renderer_indexed.h"

namespace TwinE {

class GLSceneRenderer : public IndexedGLRenderer {
public:
	GLSceneRenderer(Graphics::ManagedSurface &target, bool gpuMaterials);
	~GLSceneRenderer() override;

	void beginScene(Graphics::ManagedSurface &work, bool clear) override;
	void endGrid() override;
	void queueBackgroundSpan(int left, int right, int y) override;
	void endBrickMasks() override;
	bool inScene() const override { return _scene; }
	void syncBuffers(bool workOnly) override = 0;
	void saveBackground(const Common::Rect &rect) override;
	void restoreBackground(const Common::Rect &rect, const byte *mask, int x, int y) override;
	void drawPoints(const Common::Array<ComputedVertex> &points, const Common::Rect &bounds) override;
	bool blitSurface(const Graphics::Surface &surface, const Common::Rect &src, const Common::Rect &dst) override;
	void drawSpans(const Common::Array<Common::Rect> &spans, byte color) override;
	bool beginDialogue(const Common::Rect &caption) override;
	void beginSpeakerFrame() override;
	void endSpeakerFrame() override;
	void endDialogue() override;
	void zoom(const Common::Rect &src) override;
	bool drawScaledSprite(const Graphics::ManagedSurface &sprite, const Common::Rect &dst, const byte *table, uint32 generation) override;
	void drawSprite(int x, int y, const Graphics::ManagedSurface &sprite) override;
	void drawGraph(int x, int y, const byte *graph, const Common::Rect &clip) override;

protected:
	void bindTranslucencyTable(const byte *table, uint32 generation);
	void initSceneTextures(int w, int h);
	virtual void drawTranslucent(GLuint texture, const Vertex *vertices, const Common::Rect &area, const byte *table, uint32 generation) {}
	virtual void drawTexture(GLuint texture, const Vertex *vertices, int count, bool masked) = 0;
	virtual void uploadSurface(GLuint texture, const Graphics::ManagedSurface &surface) = 0;
	int _textureWidth = 0;
	int _textureHeight = 0;
	GLuint _imageTexture = 0;
	GLuint _colorTexture = 0;
	GLuint _workTexture = 0;
	Graphics::ManagedSurface *_work = nullptr;

private:
	static const int kAtlasSize = 512;
	void flushGrid();
	void blit(const Common::Rect &rect, int w, int h, const Common::Rect &clip, const byte *key, const byte *table, uint32 generation);

	// Sprite data and brick graphs are immutable for the lifetime of a grid.
	Common::HashMap<uintptr, Common::Rect> _sprites;
	int _atlasX = 0;
	int _atlasY = 0;
	int _rowHeight = 0;

	bool _buildingGrid = false;
	Common::Array<Vertex> _maskSpans;
	GLuint _translucencyTexture = 0;
	uint32 _translucencyGeneration = 0;
	GLuint _zoomTexture = 0;
	GLuint _savedWork = 0;
	GLuint _captionTexture = 0;
	Common::Rect _caption;
	GLuint _spriteTexture = 0;
	int _imageWidth = 0;
	int _imageHeight = 0;
	Common::Array<byte> _staging;
	Common::Array<Vertex> _spans;
};

} // namespace TwinE

#endif
