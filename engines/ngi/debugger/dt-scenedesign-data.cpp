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

#include "common/util.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/debugger/dt-scenedesign-data.h"

namespace NGI {
namespace DT {

static const SceneLayerInfo kLayerInfos[kSdLayerCount] = {
	{ "Pictures", sdColor(120, 170, 255) },
	{ "Animated objects", sdColor(255, 190, 60) },
	{ "Hit areas", sdColor(255, 90, 200) },
	{ "Interactions", sdColor(255, 240, 80) },
	{ "Walk zones", sdColor(80, 255, 140) },
	{ "Walk grid", sdColor(60, 200, 90) },
	{ "Walk links", sdColor(60, 255, 255) },
	{ "Walk nodes", sdColor(255, 255, 255) },
	{ "Ladders", sdColor(255, 150, 90) },
	{ "Connection points", sdColor(190, 120, 255) },
	{ "Exits and entrances", sdColor(255, 70, 70) },
	{ "Depth and layers", sdColor(150, 150, 255) },
	{ "Physics (ODE)", sdColor(255, 120, 120) },
	{ "Zones and triggers", sdColor(220, 220, 90) },
	{ "Scroll", sdColor(120, 255, 200) },
	{ "Hero", sdColor(255, 255, 0) },
	{ "Screen", sdColor(255, 255, 255) }
};

const SceneLayerInfo &sceneLayerInfo(int layer) {
	return kLayerInfos[CLIP<int>(layer, 0, kSdLayerCount - 1)];
}

SceneShape SceneShape::point(float x, float y) {
	SceneShape shape;

	shape._kind = kPoint;
	shape._points.push_back(SdPoint(x, y));

	return shape;
}

SceneShape SceneShape::rect(float left, float top, float right, float bottom) {
	SceneShape shape;

	shape._kind = kRect;
	shape._points.push_back(SdPoint(MIN(left, right), MIN(top, bottom)));
	shape._points.push_back(SdPoint(MAX(left, right), MAX(top, bottom)));

	return shape;
}

SceneShape SceneShape::line(float x1, float y1, float x2, float y2) {
	SceneShape shape;

	shape._kind = kPolyline;
	shape._points.push_back(SdPoint(x1, y1));
	shape._points.push_back(SdPoint(x2, y2));

	return shape;
}

SceneShape SceneShape::circle(float x, float y, float radius) {
	SceneShape shape = point(x, y);

	shape._kind = kCircle;
	shape._radius = radius;

	return shape;
}

bool SceneShape::bounds(float &left, float &top, float &right, float &bottom) const {
	if (_kind == kNone || _points.empty())
		return false;

	left = right = _points[0].x;
	top = bottom = _points[0].y;

	for (uint i = 1; i < _points.size(); i++) {
		left = MIN(left, _points[i].x);
		right = MAX(right, _points[i].x);
		top = MIN(top, _points[i].y);
		bottom = MAX(bottom, _points[i].y);
	}

	if (_kind == kCircle) {
		left -= _radius;
		right += _radius;
		top -= _radius;
		bottom += _radius;
	}

	return true;
}

static float segmentDistance(float px, float py, const SdPoint &a, const SdPoint &b) {
	const float dx = b.x - a.x;
	const float dy = b.y - a.y;
	const float lengthSquared = dx * dx + dy * dy;
	float t = 0;

	if (lengthSquared > 0)
		t = CLIP<float>(((px - a.x) * dx + (py - a.y) * dy) / lengthSquared, 0.0f, 1.0f);

	const float ex = a.x + t * dx - px;
	const float ey = a.y + t * dy - py;

	return sqrtf(ex * ex + ey * ey);
}

static bool insidePolygon(float px, float py, const Common::Array<SdPoint> &points) {
	bool inside = false;

	for (uint i = 0, j = points.size() - 1; i < points.size(); j = i++) {
		const SdPoint &a = points[i];
		const SdPoint &b = points[j];

		if ((a.y > py) != (b.y > py) && px < (b.x - a.x) * (py - a.y) / (b.y - a.y) + a.x)
			inside = !inside;
	}

	return inside;
}

float SceneShape::distance(float x, float y) const {
	const float kFar = 1.0e9f;

	if (_points.empty())
		return kFar;

	switch (_kind) {
	case kPoint:
		return sqrtf((x - _points[0].x) * (x - _points[0].x) + (y - _points[0].y) * (y - _points[0].y));

	case kRect:
		if (_points.size() < 2)
			return kFar;

		if (x >= _points[0].x && x <= _points[1].x && y >= _points[0].y && y <= _points[1].y)
			return 0;

		return MIN(MIN(segmentDistance(x, y, _points[0], SdPoint(_points[1].x, _points[0].y)), segmentDistance(x, y, SdPoint(_points[1].x, _points[0].y), _points[1])),
			MIN(segmentDistance(x, y, _points[1], SdPoint(_points[0].x, _points[1].y)), segmentDistance(x, y, SdPoint(_points[0].x, _points[1].y), _points[0])));

	case kCircle: {
		const float d = sqrtf((x - _points[0].x) * (x - _points[0].x) + (y - _points[0].y) * (y - _points[0].y));

		return d <= _radius ? 0 : d - _radius;
	}

	case kPolyline: {
		float best = kFar;

		for (uint i = 0; i + 1 < _points.size(); i++)
			best = MIN(best, segmentDistance(x, y, _points[i], _points[i + 1]));

		return _points.size() == 1 ? sqrtf((x - _points[0].x) * (x - _points[0].x) + (y - _points[0].y) * (y - _points[0].y)) : best;
	}

	case kPolygon: {
		if (_points.size() >= 3 && insidePolygon(x, y, _points))
			return 0;

		float best = kFar;

		for (uint i = 0; i < _points.size(); i++)
			best = MIN(best, segmentDistance(x, y, _points[i], _points[(i + 1) % _points.size()]));

		return best;
	}

	default:
		return kFar;
	}
}

void SceneElement::detail(const char *format, ...) {
	va_list args;

	va_start(args, format);
	_details.push_back(Common::String::vformat(format, args));
	va_end(args);
}

void SceneGrid::makeRegular(float x0, float y0, float cellWidth, float cellHeight, int cols, int rows) {
	_cols = cols;
	_rows = rows;
	_corners.clear();

	for (int row = 0; row <= rows; row++) {
		for (int col = 0; col <= cols; col++)
			_corners.push_back(SdPoint(x0 + col * cellWidth, y0 + row * cellHeight));
	}

	_colors.resize(cols * rows);
	_values.resize(cols * rows);
}

void SceneDesign::clearCounts() {
	for (int i = 0; i < kSdLayerCount; i++)
		_counts[i] = 0;
}

void SceneDesign::clear() {
	_key = 0;
	_gid = 0;
	_sceneId = 0;
	_sceneName.clear();
	_family.clear();
	_width = _height = 0;
	_screen = Common::Rect();
	_toScreen = Common::Point();
	_hasHero = false;
	_hero = SdPoint();
	_elements.clear();
	_grids.clear();
	_notes.clear();
	clearCounts();
}

SceneElement &SceneDesign::add(SceneLayer layer, const char *kind) {
	_elements.push_back(SceneElement());

	SceneElement &element = _elements.back();

	element._layer = layer;
	element._kind = kind;

	return element;
}

void SceneDesign::countLayers() {
	clearCounts();

	for (uint i = 0; i < _elements.size(); i++)
		_counts[_elements[i]._layer]++;
}

Common::String sdFlagsText(uint32 flags, const SdFlagName *names) {
	Common::String text = Common::String::format("0x%x", flags);
	Common::String list;

	for (const SdFlagName *name = names; name && name->_name; name++) {
		if (flags & name->_mask) {
			if (!list.empty())
				list += ", ";

			list += name->_name;
		}
	}

	if (!list.empty())
		text += " (" + list + ")";

	return text;
}

Common::String sdShapeText(const SceneShape &shape) {
	float left;
	float top;
	float right;
	float bottom;

	if (!shape.bounds(left, top, right, bottom))
		return "-";

	if (shape._kind == SceneShape::kPoint)
		return Common::String::format("%g, %g", left, top);

	return Common::String::format("%g, %g, %g x %g", left, top, right - left, bottom - top);
}

void sdBlitBitmap(Graphics::ManagedSurface &target, const Bitmap &bitmap, int x, int y) {
	if (!bitmap._surface || bitmap._width <= 0 || bitmap._height <= 0)
		return;

	// the same clipping as Bitmap::putDib
	if (x < -10000 || x > 10000 || y < -10000 || y > 10000)
		return;

	Common::Rect sub(0, 0, bitmap._width, bitmap._height);

	sub.translate(x, y);
	sub.clip(Common::Rect(0, 0, target.w, target.h));
	sub.translate(-x, -y);

	if (sub.isEmpty())
		return;

	const Common::Point destination(MAX(x, 0), MAX(y, 0));

	if (bitmap._mask)
		target.maskBlitFrom(*bitmap._surface, *bitmap._mask, sub, destination, bitmap._flipping, false);
	else
		target.simpleBlitFrom(*bitmap._surface, sub, destination, bitmap._flipping, bitmap._surface->format.aBits() > 0);
}

void sdBlitSurface(Graphics::ManagedSurface &target, const Graphics::ManagedSurface &surface, int x, int y) {
	if (x < -10000 || x > 10000 || y < -10000 || y > 10000)
		return;

	Common::Rect sub(0, 0, surface.w, surface.h);

	sub.translate(x, y);
	sub.clip(Common::Rect(0, 0, target.w, target.h));
	sub.translate(-x, -y);

	if (sub.isEmpty())
		return;

	target.simpleBlitFrom(surface, sub, Common::Point(MAX(x, 0), MAX(y, 0)), Graphics::FLIP_NONE, true);
}

static bool gridCellHit(const SceneGrid &grid, float x, float y) {
	for (int row = 0; row < grid._rows; row++) {
		for (int col = 0; col < grid._cols; col++) {
			const int cell = row * grid._cols + col;

			if (!(grid._colors[cell] >> 24))
				continue;

			Common::Array<SdPoint> quad;
			const int stride = grid._cols + 1;

			quad.push_back(grid._corners[row * stride + col]);
			quad.push_back(grid._corners[row * stride + col + 1]);
			quad.push_back(grid._corners[(row + 1) * stride + col + 1]);
			quad.push_back(grid._corners[(row + 1) * stride + col]);

			if (insidePolygon(x, y, quad))
				return true;
		}
	}

	return false;
}

void sceneDesignPick(const SceneDesign &design, const bool *layerOn, float x, float y, float tolerance, Common::Array<int> &hits) {
	hits.clear();

	for (int layer = kSdLayerCount - 1; layer >= 0; layer--) {
		if (layerOn && !layerOn[layer])
			continue;

		for (int i = (int)design._elements.size() - 1; i >= 0; i--) {
			const SceneElement &element = design._elements[i];

			if (element._layer != layer)
				continue;

			float left;
			float top;
			float right;
			float bottom;

			if (!element._shape.bounds(left, top, right, bottom))
				continue;

			if (element._grid >= 0 && element._grid < (int)design._grids.size()) {
				if (gridCellHit(design._grids[element._grid], x, y))
					hits.push_back(i);

				continue;
			}

			if (layer == kSdCamera) {
				const float edge = MIN(MIN(fabsf(x - left), fabsf(x - right)), MIN(fabsf(y - top), fabsf(y - bottom)));

				if (x >= left - tolerance && x <= right + tolerance && y >= top - tolerance && y <= bottom + tolerance && edge <= tolerance)
					hits.push_back(i);

				continue;
			}

			if (element._shape.distance(x, y) <= tolerance)
				hits.push_back(i);
		}
	}
}

SceneFamily sceneDesignFamily() {
	if (!g_ngi)
		return kSdFamilyNone;

	if (g_ngi->_game->hasRepositoryScenes())
		return kSdFamilyArcade;

	if (g_ngi->_game->hasScriptMembers())
		return kSdFamilyScript;

	return kSdFamilyScene;
}

uint64 sceneDesignKey() {
	switch (sceneDesignFamily()) {
	case kSdFamilyScene:
		return sceneFamilySceneKey();
	case kSdFamilyArcade:
		return sceneFamilyArcadeKey();
	case kSdFamilyScript:
		return sceneFamilyScriptKey();
	default:
		return 0;
	}
}

bool sceneDesignCollect(SceneDesign &design) {
	design.clear();

	bool ok = false;

	switch (sceneDesignFamily()) {
	case kSdFamilyScene:
		ok = sceneFamilySceneCollect(design);
		break;
	case kSdFamilyArcade:
		ok = sceneFamilyArcadeCollect(design);
		break;
	case kSdFamilyScript:
		ok = sceneFamilyScriptCollect(design);
		break;
	default:
		break;
	}

	if (ok)
		design.countLayers();

	return ok;
}

bool sceneDesignCamera(Common::Rect &screen, Common::Point &toScreen) {
	switch (sceneDesignFamily()) {
	case kSdFamilyScene:
		return sceneFamilySceneCamera(screen, toScreen);
	case kSdFamilyArcade:
		return sceneFamilyArcadeCamera(screen, toScreen);
	case kSdFamilyScript:
		return sceneFamilyScriptCamera(screen, toScreen);
	default:
		return false;
	}
}

bool sceneDesignRenderBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface) {
	switch (sceneDesignFamily()) {
	case kSdFamilyScene:
		return sceneFamilySceneBackground(design, options, surface);
	case kSdFamilyArcade:
		return sceneFamilyArcadeBackground(design, options, surface);
	case kSdFamilyScript:
		return sceneFamilyScriptBackground(design, options, surface);
	default:
		return false;
	}
}

} // namespace DT
} // namespace NGI
