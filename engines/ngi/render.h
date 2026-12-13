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


#ifndef NGI_RENDER_H
#define NGI_RENDER_H

#include "common/array.h"
#include "common/list.h"
#include "common/rect.h"
#include "common/str.h"
#include "graphics/managed_surface.h"

#include "ngi/vector2.h"

namespace NGI {

class Texture;

// an object of CRender's list: CGame, CCursorController, CDebugger
class RenderableObject {
public:
	virtual ~RenderableObject() {}
	virtual void renderObject() = 0;
};

// CRender of the Android build (offsets in the comments), drawing on the software surface
class Render {
public:
	void init(int width, int height, int windowWidth, int windowHeight, bool fullscreen, bool trueFullscreen, int adjust);

	void resetSrcRect();
	void resetDstRect();
	void setSrcRect(float width, float height, const Common::String &side, int drawOffset);
	void adjustSize();
	void adjustCursor();

	void addRenderableObject(RenderableObject *object);
	void renderScene();
	/** WM_ACTIVATE of CRender::EventProc: only a real application suspend, never a ScummVM pause */
	void setFocus(bool focus);
	void suspend();
	void resume();

	void drawQuad(float red, float green, float blue, float alpha, float x, float y, float width, float height, float angle, bool raw);
	void drawWidescreenOfs();
	/** CRender::Init (DF0E0, 202104): widescreenBgr.png, loaded for good */
	void loadWidescreenBgr();
	/** CRender::DrawWidescreenBgr (DB5D8, 202104): behind the scenes, CGame::Render calls it first */
	void drawWidescreenBgr();
	void drawLine(float red, float green, float blue, float alpha, float x1, float y1, float x2, float y2, float lineWidth);
	void drawCircle(float red, float green, float blue, float alpha, float x, float y, float radius, bool outline);
	void drawEmptyQuad(float red, float green, float blue, float alpha, float x, float y, float width, float height, float angle, float lineWidth);
	void calcRotatePoints(Common::Array<Vector2> &points, Common::Array<Vector2> &result, float x, float y, float width, float height, float pivotX, float pivotY, float angle, const Vector4 &window = Vector4{ 0.0f, 0.0f, 1.0f, 1.0f });
	void calcRotatePoints(const Common::Array<Vector2> &points, Common::Array<Vector2> &result, float x, float y, float width, float height, float angle, const Vector4 &window = Vector4{ 0.0f, 0.0f, 1.0f, 1.0f });

	float _marginX = 0.0f;       // +8
	float _marginY = 0.0f;       // +12
	float _scaleX = 1.0f;        // +16
	float _scaleY = 1.0f;        // +20
	float _offsetX = 0.0f;       // +24
	float _offsetY = 0.0f;       // +28
	bool _widescreen = false;    // +32, black bars over the offsets
	int _width = 0;              // +36
	int _height = 0;             // +40
	int _viewWidth = 0;          // +44
	int _viewHeight = 0;         // +48
	int _windowWidth = 0;        // +52
	int _windowHeight = 0;       // +56
	bool _fullscreen = false;    // +60
	bool _trueFullscreen = false; // +61
	int _adjust = 2;             // +64, 1 width, 2 height
	int _filter = 1;             // +80
	Common::Rect _srcRect;       // +124
	Common::Rect _dstRect;       // +140
	int _sceneState = 0;         // +88, 1 in the scene, 2 ended
	Common::List<RenderableObject *> _renderables; // +96
	bool _focus = true;          // +93
	Texture *_widescreenBgr = nullptr; // +156 (202104), owned by the render resources
	bool _active = true;         // +95

private:
	Graphics::ManagedSurface _widescreenCache; // the texture drawn at its size, made at the first use
	void fillPolygon(const Common::Array<Vector2> &points, float red, float green, float blue, float alpha);
	void strokeLine(float x1, float y1, float x2, float y2, float red, float green, float blue, float alpha);
};

} // End of namespace NGI

#endif /* NGI_RENDER_H */
