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


#include "graphics/primitives.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/movieplayer.h"
#include "ngi/render.h"
#include "ngi/scene.h"

namespace NGI {

// CRender::Init (11ED88); the window size comes from the platform
void Render::init(int width, int height, int windowWidth, int windowHeight, bool fullscreen, bool trueFullscreen, int adjust) {
	_widescreen = false;
	_width = width;
	_height = height;
	_windowWidth = windowWidth;
	_windowHeight = windowHeight;
	_fullscreen = fullscreen;
	_trueFullscreen = trueFullscreen;
	_adjust = adjust;
	adjustSize();
}

// CRender::ResetSrcRect (11BB50)
void Render::resetSrcRect() {
	const int marginX = static_cast<int>(_marginX);
	const int marginY = static_cast<int>(_marginY);
	_srcRect.left = -marginX;
	_srcRect.top = -marginY;
	_srcRect.right = _width + marginX;
	_srcRect.bottom = _height + marginY;
}

// CRender::ResetDstRect (11BB82)
void Render::resetDstRect() {
	_dstRect.top = 0;
	_dstRect.left = 0;
	_dstRect.right = _windowWidth;
	_dstRect.bottom = _windowHeight;
}

// CRender::SetSrcRect (11BBA0): side is the "align" of the scene, drawOffset -1 decides by the size
void Render::setSrcRect(float width, float height, const Common::String &side, int drawOffset) {
	const int marginX = static_cast<int>(_marginX);
	const int marginY = static_cast<int>(_marginY);
	if (side == "top") {
		_srcRect.left = -marginX;
		_srcRect.top = 0;
		_srcRect.right = _width + marginX;
		_srcRect.bottom = _height + 2 * marginY;
	} else if (side == "bottom") {
		_srcRect.left = -marginX;
		_srcRect.top = -2 * marginY;
		_srcRect.right = _width + marginX;
		_srcRect.bottom = _height;
	} else if (side == "left") {
		_srcRect.left = 0;
		_srcRect.top = -marginY;
		_srcRect.right = _width + 2 * marginX;
		_srcRect.bottom = _height + marginY;
	} else if (side == "right") {
		_srcRect.left = -2 * marginX;
		_srcRect.top = -marginY;
		_srcRect.right = _width;
		_srcRect.bottom = _height + marginY;
	} else {
		resetSrcRect();
	}

	if (_offsetX > 0.0f || _offsetY > 0.0f)
		_widescreen = true;
	if (width > static_cast<float>(_width) && _offsetX > 0.0f)
		_widescreen = false;
	if (height > static_cast<float>(_height) && _offsetY > 0.0f)
		_widescreen = false;
	if (drawOffset != -1)
		_widescreen = drawOffset != 0;
}

// CRender::AdjustSize (11C58C); the window style and position are the platform's
void Render::adjustSize() {
	if (!_fullscreen) {
		_windowWidth = _width;
		_windowHeight = _height;
	}
	_viewWidth = _width;
	_viewHeight = _height;

	if (_fullscreen) {
		if (!_trueFullscreen) {
			if (_height != _windowHeight || _width != _windowWidth)
				_filter = 2;
			const float gameRatio = static_cast<float>(_width) / static_cast<float>(_height);
			const float windowRatio = static_cast<float>(_windowWidth) / static_cast<float>(_windowHeight);
			float scaleX = 1.0f;
			float scaleY = 1.0f;
			if (_adjust == 2)
				scaleX = gameRatio / windowRatio;
			else if (_adjust == 1)
				scaleY = windowRatio / gameRatio;
			const float x = ((1.0f - scaleX) * static_cast<float>(_width)) / (scaleX + scaleX);
			const float y = ((1.0f - scaleY) * static_cast<float>(_height)) / (scaleY + scaleY);
			if (x > 0.0f || y > 0.0f) {
				_offsetX = x;
				_scaleX = scaleX;
				_scaleY = scaleY;
				_offsetY = y;
				_widescreen = true;
			} else {
				_marginY = y;
				_marginX = x;
			}
			_viewWidth = _windowWidth;
			_viewHeight = _windowHeight;
		}
	} else {
		if (_windowWidth < _width) {
			_adjust = 1;
			_viewHeight = static_cast<int>(static_cast<float>(_height) * (static_cast<float>(_windowWidth) / static_cast<float>(_width)));
			_viewWidth = _windowWidth;
			_filter = 2;
		}
		if (_windowHeight < _viewHeight) {
			_adjust = 2;
			_viewWidth = static_cast<int>(static_cast<float>(_viewWidth) * (static_cast<float>(_windowHeight) / static_cast<float>(_viewHeight)));
			_viewHeight = _windowHeight;
			_filter = 2;
		}
	}

	resetSrcRect();
	resetDstRect();
	adjustCursor();
}

// CRender::AdjustCursor (11C4F4); the offsets are whole surface pixels (D1651)
void Render::adjustCursor() {
	float scale = 1.0f;
	if (!_trueFullscreen) {
		const float scaleX = _windowWidth != 0 ? static_cast<float>(_width) / static_cast<float>(_viewWidth) : 1.0f;
		const float scaleY = _windowHeight != 0 ? static_cast<float>(_height) / static_cast<float>(_viewHeight) : 1.0f;
		scale = scaleX < scaleY ? scaleY : scaleX;
	}
	if (g_ngi->_inputController)
		g_ngi->_inputController->adjustCursor(-floorf(_offsetX + 0.5f), -floorf(_offsetY + 0.5f), scale, scale);
}

// CRender::AddRenderableObject (11BD30)
void Render::addRenderableObject(RenderableObject *object) {
	if (object)
		_renderables.push_back(object);
}

// CRender::RenderScene (11EE78); device checks, render states and Present are the backend (D700)
void Render::renderScene() {
	if (_sceneState == 1)
		return;
	_sceneState = 1;
	MoviePlayer &movie = g_ngi->moviePlayer();
	if (movie.isPlaying()) {
		movie.render();
	} else if (g_ngi->_sceneSetting) {
		if (g_ngi->_inputController)
			g_ngi->_inputController->renderObject();
	} else {
		for (RenderableObject *object : _renderables)
			object->renderObject();
	}
	_sceneState = 2;
}

// CRender::EventProc (11EFE8), messages 7 and 8
void Render::setFocus(bool focus) {
	warning("STUB/untested: CRender::EventProc focus %d", focus);
	_focus = focus;
	if (_active != _focus) {
		_active = _focus;
		if (_active)
			resume();
		else
			suspend();
	}
}

// CRender::Suspend (11CAE8)
void Render::suspend() {
	g_ngi->_soundManager.pauseAll();
	MoviePlayer &movie = g_ngi->moviePlayer();
	if (movie.isPlaying()) {
		movie.pause();
	} else {
		for (int i = static_cast<int>(g_ngi->_sceneStack.size()) - 1; i >= 0; i--)
			g_ngi->_sceneStack[i]->suspend();
	}
}

// CRender::Resume (11CB58): from the top scene down while the scene draws the one below
void Render::resume() {
	adjustSize();
	if (!g_ngi->_sceneStack.empty()) {
		const Scene *scene = g_ngi->getCurrentScene();
		setSrcRect(scene->_dims.x, scene->_dims.y, scene->_align, scene->_drawOffset);
	}
	MoviePlayer &movie = g_ngi->moviePlayer();
	if (movie.isPlaying()) {
		movie.resume();
		return;
	}
	for (int i = static_cast<int>(g_ngi->_sceneStack.size()) - 1; i >= 0; i--) {
		Scene *scene = g_ngi->_sceneStack[i];
		scene->resume();
		if (!scene->_putPrev)
			break;
	}
}

namespace {

// source over destination, the destination keeps its alpha
class BlendPrimitives : public Graphics::Primitives {
public:
	BlendPrimitives(Graphics::ManagedSurface &surface, float red, float green, float blue, float alpha) : _surface(surface),
		_red(static_cast<int>(red * 255.0f)), _green(static_cast<int>(green * 255.0f)), _blue(static_cast<int>(blue * 255.0f)),
		_rest(CLIP<int>(static_cast<int>(255.0f * (1.0f - alpha)), 0, 255)) {}

	void drawPoint(int x, int y, uint32, void *) override {
		if (x < 0 || y < 0 || x >= _surface.w || y >= _surface.h)
			return;
		uint8 a;
		uint8 r;
		uint8 g;
		uint8 b;
		_surface.format.colorToARGB(_surface.getPixel(x, y), a, r, g, b);
		r = (r * _rest + _red * (255 - _rest)) / 255;
		g = (g * _rest + _green * (255 - _rest)) / 255;
		b = (b * _rest + _blue * (255 - _rest)) / 255;
		_surface.setPixel(x, y, _surface.format.ARGBToColor(a, r, g, b));
	}

private:
	Graphics::ManagedSurface &_surface;
	int _red;
	int _green;
	int _blue;
	int _rest;
};

} // End of anonymous namespace

// the backend of PP_Draw: GL stretches the _width x _height coordinates over the window
void Render::fillPolygon(const Common::Array<Vector2> &points, float red, float green, float blue, float alpha) {
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const float scaleX = static_cast<float>(_windowWidth) / static_cast<float>(_width);
	const float scaleY = static_cast<float>(_windowHeight) / static_cast<float>(_height);
	Common::Array<float> x, y;
	float top = surface.h;
	float bottom = 0.0f;
	for (const Vector2 &point : points) {
		x.push_back(point.x * scaleX);
		y.push_back(point.y * scaleY);
		top = MIN(top, y.back());
		bottom = MAX(bottom, y.back());
	}

	// a pixel is drawn when its centre is inside, as GL does
	BlendPrimitives primitives(surface, red, green, blue, alpha);
	const int lastRow = MIN<int>(surface.h, static_cast<int>(floorf(bottom + 0.5f)));
	for (int row = MAX<int>(0, static_cast<int>(floorf(top + 0.5f))); row < lastRow; row++) {
		const float middle = row + 0.5f;
		float left = surface.w;
		float right = 0.0f;
		for (uint i = 0; i < x.size(); i++) {
			const uint j = (i + 1) % x.size();
			if ((y[i] <= middle) == (y[j] <= middle))
				continue;
			const float cross = x[i] + (x[j] - x[i]) * (middle - y[i]) / (y[j] - y[i]);
			left = MIN(left, cross);
			right = MAX(right, cross);
		}
		const int last = MIN<int>(surface.w, static_cast<int>(floorf(right + 0.5f)));
		for (int column = MAX<int>(0, static_cast<int>(floorf(left + 0.5f))); column < last; column++)
			primitives.drawPoint(column, row, 0, nullptr);
	}
}

void Render::strokeLine(float x1, float y1, float x2, float y2, float red, float green, float blue, float alpha) {
	const float scaleX = static_cast<float>(_windowWidth) / static_cast<float>(_width);
	const float scaleY = static_cast<float>(_windowHeight) / static_cast<float>(_height);
	BlendPrimitives primitives(g_ngi->_backgroundSurface, red, green, blue, alpha);
	primitives.Graphics::Primitives::drawLine(static_cast<int>(floorf(x1 * scaleX)), static_cast<int>(floorf(y1 * scaleY)),
		static_cast<int>(floorf(x2 * scaleX)), static_cast<int>(floorf(y2 * scaleY)), 0, nullptr);
}

// CRender::DrawQuad (11D2DC): a negative size is the game size, raw skips offset and scale
void Render::drawQuad(float red, float green, float blue, float alpha, float x, float y, float width, float height, float angle, bool raw) {
	if (width < 0.0f)
		width = static_cast<float>(_width);
	if (height < 0.0f)
		height = static_cast<float>(_height);
	if (!raw) {
		x = (x + _offsetX) * _scaleX;
		y = (y + _offsetY) * _scaleY;
		width = width * _scaleX;
		height = height * _scaleY;
	}

	Common::Array<Vector2> points;
	points.push_back(Vector2{ x, y + height });
	points.push_back(Vector2{ x, y });
	points.push_back(Vector2{ x + width, y + height });
	points.push_back(Vector2{ x + width, y });
	if (angle != 0.0f) {
		Common::Array<Vector2> rotated;
		calcRotatePoints(points, rotated, x, y, width, height, angle);
		points = rotated;
	}
	// the strip order 0 1 2 3 as an outline
	SWAP(points[2], points[3]);
	fillPolygon(points, red, green, blue, alpha);
}

// CRender::DrawWidescreenOfs (11D4E4)
void Render::drawWidescreenOfs() {
	if (!_widescreen)
		return;
	if (_offsetX > 0.0f) {
		drawQuad(0.0f, 0.0f, 0.0f, 1.0f, _offsetX * -2.0f, 0.0f, _offsetX + _offsetX, static_cast<float>(_height), 0.0f, false);
		drawQuad(0.0f, 0.0f, 0.0f, 1.0f, static_cast<float>(_width), 0.0f, _offsetX + _offsetX, static_cast<float>(_height), 0.0f, false);
	} else if (_offsetY > 0.0f) {
		drawQuad(0.0f, 0.0f, 0.0f, 1.0f, 0.0f, _offsetY * -2.0f, static_cast<float>(_width), _offsetY + _offsetY, 0.0f, false);
		drawQuad(0.0f, 0.0f, 0.0f, 1.0f, 0.0f, static_cast<float>(_height), static_cast<float>(_width), _offsetY + _offsetY, 0.0f, false);
	}
}

// CRender::Init (DF0E0): the texture is made through the path manager and loaded
void Render::loadWidescreenBgr() {
	_widescreenBgr = g_ngi->_renderResources->createTexture(Common::Path("data/widescreenBgr.png"));
	_widescreenBgr->loadTexture();
}

// CRender::DrawWidescreenBgr (DB5D8): DrawTexQuad of the texture from -offset, 1.05 times the view
void Render::drawWidescreenBgr() {
	if (!_widescreenBgr)
		return;
	Graphics::ManagedSurface &target = g_ngi->_backgroundSurface;
	if (_widescreenCache.empty() || _widescreenCache.w != target.w || _widescreenCache.h != target.h) {
		const Dims size = _widescreenBgr->getDimensions();
		if (size.x <= 0 || size.y <= 0)
			return;
		const double factor = static_cast<double>(static_cast<float>(static_cast<float>(_viewWidth) / _scaleX + _offsetX)) * 1.05 / static_cast<double>(size.x);
		// DrawTexQuad: the origin and the size times the scale, then to the window
		const float pixelsX = static_cast<float>(_windowWidth) / static_cast<float>(_width);
		const float pixelsY = static_cast<float>(_windowHeight) / static_cast<float>(_height);
		const float x = (-_offsetX + _offsetX) * _scaleX * pixelsX;
		const float y = (-_offsetY + _offsetY) * _scaleY * pixelsY;
		const float width = static_cast<float>(factor * static_cast<float>(size.x)) * _scaleX * pixelsX;
		const float height = static_cast<float>(factor * static_cast<float>(size.y)) * _scaleY * pixelsY;

		_widescreenCache.create(target.w, target.h, target.format);
		_widescreenCache.clear();
		RenderParams params;
		params.scaleX = width / static_cast<float>(size.x);
		params.scaleY = height / static_cast<float>(size.y);
		_widescreenBgr->loadIfNeeded();
		_widescreenBgr->blitTo(_widescreenCache, Common::Point(static_cast<int>(floorf(x + 0.5f)), static_cast<int>(floorf(y + 0.5f))), params);
	}
	target.blitFrom(_widescreenCache);
}

// CRender::DrawLine (11E3C0): a width other than 1 is a turned quad
void Render::drawLine(float red, float green, float blue, float alpha, float x1, float y1, float x2, float y2, float lineWidth) {
	x1 = (x1 + _offsetX) * _scaleX;
	y1 = (y1 + _offsetY) * _scaleY;
	x2 = (x2 + _offsetX) * _scaleX;
	y2 = (y2 + _offsetY) * _scaleY;
	if (lineWidth == 1.0f) {
		strokeLine(x1, y1, x2, y2, red, green, blue, alpha);
		return;
	}

	const float angle = atan2f(y2 - y1, x2 - x1);
	Common::Array<Vector2> points;
	points.push_back(Vector2{ x1, y1 });
	points.push_back(Vector2{ x2, y2 });
	Common::Array<Vector2> level;
	calcRotatePoints(points, level, x1, y1, x2 - x1, y2 - y1, -angle);
	// Vector2Length (125F00) of the points before the turn
	const float dx = x2 - x1;
	const float dy = y2 - y1;
	drawQuad(red, green, blue, alpha, level[0].x, level[0].y - lineWidth * 0.5f, sqrtf(dx * dx + dy * dy), lineWidth, angle, true);
}

// CRender::DrawCircle (11E5A8): 18 segments; the filled one adds both offsets to x, none to y
void Render::drawCircle(float red, float green, float blue, float alpha, float x, float y, float radius, bool outline) {
	if (outline) {
		float lastX = radius + x;
		float lastY = y;
		for (int degrees = 20; degrees != 380; degrees += 20) {
			const double radians = degrees * 3.14159265358979 / 180.0;
			const float nextX = radius * cosf(radians) + x;
			const float nextY = radius * sinf(radians) + y;
			drawLine(red, green, blue, alpha, lastX, lastY, nextX, nextY, 1.0f);
			lastX = nextX;
			lastY = nextY;
		}
		return;
	}

	const float centerX = ((x + _offsetX) + _offsetY) * _scaleX;
	const float centerY = y * _scaleY;
	const float size = radius * (_scaleX * _scaleY);
	Common::Array<Vector2> points;
	for (int degrees = 0; degrees != 380; degrees += 20) {
		const double radians = degrees * 3.14159265358979 / 180.0;
		points.push_back(Vector2{ size * cosf(radians) + centerX, size * sinf(radians) + centerY });
	}
	fillPolygon(points, red, green, blue, alpha);
}

// CRender::DrawEmptyQuad (11E780): left, bottom, right, top
void Render::drawEmptyQuad(float red, float green, float blue, float alpha, float x, float y, float width, float height, float angle, float lineWidth) {
	const float half = lineWidth * 0.5f;
	const Vector2 sides[4][2] = {
		{ { x, y - half }, { x, (y + height) + half } },
		{ { x + half, y + height }, { (x + width) - half, y + height } },
		{ { x + width, (y + height) + half }, { x + width, y - half } },
		{ { (x + width) - half, y }, { x + half, y } }
	};
	// turned points pile up as in the original, which then draws the first side four times
	Common::Array<Vector2> line;
	for (int i = 0; i < 4; i++) {
		Common::Array<Vector2> side(sides[i], 2);
		if (angle == 0.0f)
			line = side;
		else
			calcRotatePoints(side, line, x, y, width, height, angle);
		drawLine(red, green, blue, alpha, line[0].x, line[0].y, line[1].x, line[1].y, lineWidth);
	}
}

// CRender::CalcRotatePoints (11CE28): rotates the points about the pivot (the window if empty)
void Render::calcRotatePoints(Common::Array<Vector2> &points, Common::Array<Vector2> &result, float x, float y, float width, float height, float pivotX, float pivotY, float angle, const Vector4 &window) {
	const float cosine = cosf(angle);
	const float sine = sinf(angle);
	if (points.empty()) {
		points.push_back(Vector2{ x - width * window.x, y + height * window.w });
		points.push_back(Vector2{ x - width * window.x, y - height * window.y });
		points.push_back(Vector2{ x + width * window.z, y + height * window.w });
		points.push_back(Vector2{ x + width * window.z, y - height * window.y });
	}
	for (const Vector2 &point : points) {
		const float dx = point.x - pivotX;
		const float dy = point.y - pivotY;
		result.push_back(Vector2{ (dx * cosine - dy * sine) + pivotX, (dx * sine + dy * cosine) + pivotY });
	}
}

// CRender::CalcRotatePoints (11CFD0): about the middle of the window
void Render::calcRotatePoints(const Common::Array<Vector2> &points, Common::Array<Vector2> &result, float x, float y, float width, float height, float angle, const Vector4 &window) {
	Common::Array<Vector2> copy(points);
	const float pivotX = x + (width * (window.x + window.z)) * 0.5f;
	const float pivotY = y + (height * (window.y + window.w)) * 0.5f;
	calcRotatePoints(copy, result, x, y, width, height, pivotX, pivotY, angle, window);
}

} // End of namespace NGI
