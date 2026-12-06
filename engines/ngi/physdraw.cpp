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

// The debug drawing of the Android physics: line, quad and circle on the background surface

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/debugger.h"
#include "ngi/font.h"
#include "ngi/physics.h"

namespace NGI {

static uint32 colorOf(float red, float green, float blue) {
	const Graphics::PixelFormat &format = g_ngi->_backgroundSurface.format;
	return format.RGBToColor(static_cast<uint8>(red * 255.0f), static_cast<uint8>(green * 255.0f), static_cast<uint8>(blue * 255.0f));
}

// the alpha is not blended: the software renderer draws the outlines opaque
void physDrawLine(float red, float green, float blue, float alpha, float x0, float y0, float x1, float y1) {
	g_ngi->_backgroundSurface.drawLine(static_cast<int>(x0), static_cast<int>(y0), static_cast<int>(x1), static_cast<int>(y1), colorOf(red, green, blue));
}

void physDrawEmptyQuad(float red, float green, float blue, float alpha, float x, float y, float width, float height) {
	const Common::Rect rect(static_cast<int>(x), static_cast<int>(y), static_cast<int>(x + width), static_cast<int>(y + height));
	g_ngi->_backgroundSurface.frameRect(rect, colorOf(red, green, blue));
}

void physDrawCircle(float red, float green, float blue, float alpha, float x, float y, float radius) {
	g_ngi->_backgroundSurface.drawEllipse(static_cast<int>(x - radius), static_cast<int>(y - radius), static_cast<int>(x + radius),
		static_cast<int>(y + radius), colorOf(red, green, blue), false);
}

// CPhysDebugDraw: every point goes through x * scale - scroll

PhysDebugDraw::PhysDebugDraw() {
}

void PhysDebugDraw::setScale(float x, float y) {
	_scaleX = x;
	_scaleY = y;
}

void PhysDebugDraw::setScroll(float x, float y) {
	_scrollX = x;
	_scrollY = y;
}

// CPhysDebugDraw::DrawString (11820C): white text in the font of CDebugger
void PhysDebugDraw::drawString(int x, int y, const char *format, ...) {
	va_list args;
	va_start(args, format);
	const Common::String text = Common::String::vformat(format, args);
	va_end(args);
	const BitmapFont *font = g_ngi->debugger().getFont();
	if (font)
		font->printAligned(g_ngi->_backgroundSurface, text, x * _scaleX - _scrollX, y * _scaleY - _scrollY, BitmapFont::kAlignLeft, 0, XmlColor(), 0);
}

void PhysDebugDraw::DrawPolygon(const b2Vec2 *vertices, int32 vertexCount, const b2Color &color) {
	const float firstX = _scaleX * vertices[0].x - _scrollX;
	const float firstY = _scaleY * vertices[0].y - _scrollY;
	for (int i = 1; i < vertexCount; i++) {
		const float x0 = _scaleX * vertices[i - 1].x - _scrollX;
		const float y0 = _scaleY * vertices[i - 1].y - _scrollY;
		const float x1 = _scaleX * vertices[i].x - _scrollX;
		const float y1 = _scaleY * vertices[i].y - _scrollY;
		physDrawLine(color.r, color.g, color.b, 1.0f, x0, y0, x1, y1);
		if (i == vertexCount - 1)
			physDrawLine(color.r, color.g, color.b, 1.0f, x1, y1, firstX, firstY);
	}
}

// the original draws the outline only
void PhysDebugDraw::DrawSolidPolygon(const b2Vec2 *vertices, int32 vertexCount, const b2Color &color) {
	DrawPolygon(vertices, vertexCount, color);
}

void PhysDebugDraw::DrawCircle(const b2Vec2 &center, float32 radius, const b2Color &color) {
	physDrawCircle(color.r, color.g, color.b, 1.0f, _scaleX * center.x - _scrollX, _scaleY * center.y - _scrollY,
		sqrtf(_scaleX * _scaleY) * radius);
}

void PhysDebugDraw::DrawSolidCircle(const b2Vec2 &center, float32 radius, const b2Vec2 &axis, const b2Color &color) {
	DrawCircle(center, radius, color);
}

void PhysDebugDraw::DrawSegment(const b2Vec2 &p1, const b2Vec2 &p2, const b2Color &color) {
	physDrawLine(color.r, color.g, color.b, 1.0f, _scaleX * p1.x - _scrollX, _scaleY * p1.y - _scrollY,
		_scaleX * p2.x - _scrollX, _scaleY * p2.y - _scrollY);
}

// the second axis scales its start with the x factor for both coordinates, as the original
void PhysDebugDraw::DrawTransform(const b2Transform &xf) {
	const float x = xf.p.x;
	const float y = xf.p.y;
	const float axisX = x + xf.q.c * 0.4f;
	const float axisY = y + xf.q.s * 0.4f;
	physDrawLine(1.0f, 0.0f, 0.0f, 1.0f, _scaleX * x - _scrollX, _scaleY * y - _scrollY, _scaleX * axisX - _scrollX,
		_scaleY * axisY - _scrollY);
	const float upX = x + (-xf.q.s) * 0.4f;
	const float upY = y + xf.q.c * 0.4f;
	physDrawLine(0.0f, 1.0f, 0.0f, 1.0f, _scaleX * x - _scrollX, _scaleX * y - _scrollY, _scaleX * upX - _scrollX,
		_scaleY * upY - _scrollY);
}

// the size is not used, the quad is one pixel
void PhysDebugDraw::drawPoint(const b2Vec2 &point, float size, const b2Color &color) {
	physDrawEmptyQuad(color.r, color.g, color.b, 1.0f, _scaleX * point.x - _scrollX, _scaleY * point.y - _scrollY, 1.0f, 1.0f);
}

// the quad starts at the upper bound, as the original
void PhysDebugDraw::drawAABB(const b2AABB &aabb, const b2Color &color) {
	physDrawEmptyQuad(color.r, color.g, color.b, 1.0f, _scaleX * aabb.upperBound.x, _scaleY * aabb.upperBound.y,
		_scaleX * (aabb.upperBound.x - aabb.lowerBound.x), _scaleY * (aabb.upperBound.y - aabb.lowerBound.y));
}

} // End of namespace NGI
