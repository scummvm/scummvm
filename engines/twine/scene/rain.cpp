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

#include "twine/scene/rain.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/redraw.h"
#include "twine/scene/grid.h"
#include "twine/twine.h"

namespace TwinE {

#define RAIN_VX 200
#define RAIN_VY 2500
#define RAIN_WEIGHT 30
#define RAIN_STOP 0
#define RAIN_DELTA_X 128
#define RAIN_DELTA_Y 256
#define RAIN_DELTA_Z 128

void Rain::InitOneRain(T_RAIN *pt) {
	IVec3 cameraPos = _engine->_renderer->getCameraPosition();

	int32 rndy = _engine->getRandomNumber(cameraPos.y + 10000);

	pt->YRain = cameraPos.y + rndy;

	rndy = rndy / 2 + 15000;

	pt->XRain = cameraPos.x - rndy + _engine->getRandomNumber(30000);
	pt->ZRain = cameraPos.z - rndy + _engine->getRandomNumber(30000);
	pt->Timer = 0;
}

void Rain::InitRain() {
	for (int32 i = 0; i < MAX_RAIN; i++) {
		InitOneRain(&TabRain[i]);
	}

	LastTimer = 0;
}

void Rain::GereRain() {
	int32 temp = _engine->timerRef;
	DeltaRain = LastTimer ? (temp - LastTimer) * 10 : 0;
	LastTimer = temp;

	for (int32 i = 0; i < MAX_RAIN; i++) {
		if (!TabRain[i].Timer) {
			TabRain[i].XRain += DeltaRain / 2;
			TabRain[i].ZRain += DeltaRain / 2;
			TabRain[i].YRain -= DeltaRain;
		}
	}
}

void Rain::ClearImpactRain() {
	for (int32 i = 0; i < MAX_RAIN; i++) {
		if (TabRain[i].Timer) {
			InitOneRain(&TabRain[i]);
		}
	}
}

static int drawRainLine(Graphics::ManagedSurface &target, const Exterior &exterior, IVec3 a, IVec3 b, byte color, Common::Rect &dirty, Common::Array<ComputedVertex> *points) {
	const auto clip = [](IVec3 &from, const IVec3 &to, int32 IVec3::*axis, int max) {
		const int32 bound = CLIP<int32>(from.*axis, 0, max);
		const int64 dist = int64(bound) - from.*axis;
		if (!dist) {
			return true;
		}
		if (dist > 0 ? to.*axis >= bound : to.*axis <= bound) {
			const int64 length = int64(to.*axis) - from.*axis;
			const IVec3 delta = to - from;
			from.x += int64(delta.x) * dist / length;
			from.y += int64(delta.y) * dist / length;
			from.z += int64(delta.z) * dist / length;
			from.*axis = bound;
			return true;
		}
		return false;
	};
	if (!clip(a, b, &IVec3::x, target.w - 1) || !clip(b, a, &IVec3::x, target.w - 1) ||
	    !clip(a, b, &IVec3::y, target.h - 1) || !clip(b, a, &IVec3::y, target.h - 1)) {
		return 0;
	}

	const int sx = a.x < b.x ? 1 : -1;
	const int sy = a.y < b.y ? 1 : -1;
	const int dx = ABS(b.x - a.x);
	const int dy = ABS(b.y - a.y);
	const int steps = MAX(dx, dy);
	const int64 factor = (1ULL << 32) / exterior.farClip();
	int error = dx - dy;
	int flags = 0;
	const Common::Rect bounds(MIN(a.x, b.x), MIN(a.y, b.y), MAX(a.x, b.x) + 1, MAX(a.y, b.y) + 1);
	for (int i = 0; i <= steps; ++i) {
		const int32 z = a.z + (steps ? int64(b.z - a.z) * i / steps : 0);
		const int64 diff = ((exterior.depthAt(a.x, a.y, target.w) * factor) >> 16) - ((z * factor) >> 16) + 100;
		if (diff >= 0) {
			if (points) {
				ComputedVertex point;
				point.x = a.x;
				point.y = a.y;
				point.intensity = color;
				points->push_back(point);
			} else {
				*(byte *)target.getBasePtr(a.x, a.y) = color;
			}
			flags |= 1;
			if (diff < 200) {
				flags |= 2;
			}
		}
		const int doubleError = error * 2;
		if (doubleError > -dy) {
			error -= dy;
			a.x += sx;
		}
		if (doubleError < dx) {
			error += dx;
			a.y += sy;
		}
	}
	if (flags & 1) {
		if (dirty.isEmpty()) {
			dirty = bounds;
		} else {
			dirty.extend(bounds);
		}
	}
	return flags;
}

void Rain::AffRain() {
	int32 lFactorX = _engine->_renderer->getLFactorX();
	int32 lFactorY = _engine->_renderer->getLFactorY();
	IVec3 cameraRot = _engine->_renderer->getCameraRotation();
	int32 cameraZr = cameraRot.z;

	const Exterior &exterior = _engine->_grid->exterior();
	const int32 near = Exterior::nearClip(_engine->height());
	const int32 clipZFar = exterior.farClip();
	const int32 startZFog = exterior.fogStart();
	Graphics::ManagedSurface &target = _engine->_frontVideoBuffer;
	RendererInterface *renderer = _engine->_renderer->rasterizer();
	Common::Array<ComputedVertex> points;
	Common::Array<ComputedVertex> *batch = renderer->inScene() ? &points : nullptr;
	Common::Rect dirty;

	for (int32 i = 0; i < MAX_RAIN; i++) {
		if (TabRain[i].Timer) {
			int32 dt = LastTimer - TabRain[i].Timer;

			int32 c = TabRain[i].XRain >> 16;
			int32 x = (int16)(TabRain[i].XRain & 0xFFFF);
			int32 y = TabRain[i].YRain;
			int32 z = TabRain[i].ZRain;

			int32 xp, yp;
			yp = (RAIN_VY - RAIN_WEIGHT * dt) * dt / 256;
			if (yp < 0) {
				yp = 0;
				xp = RAIN_VX * RAIN_VY / RAIN_WEIGHT / 256;
			} else {
				xp = RAIN_VX * dt / 256;
				yp = (yp * lFactorY) / z;
			}

			xp = (xp * lFactorX) / z;

			int32 x0 = x - xp;
			int32 x1 = x + xp;

			// Draw splashes against the same depth plate as the drops.
			drawRainLine(target, exterior, IVec3(x, y, z), IVec3(x0, y - yp, z), c, dirty, batch);
			drawRainLine(target, exterior, IVec3(x, y, z), IVec3(x1, y - yp, z), c, dirty, batch);

			if (dt && !yp) {
				InitOneRain(&TabRain[i]);
			}
		} else {
			if (TabRain[i].YRain <= RAIN_STOP) {
				InitOneRain(&TabRain[i]);
				continue;
			}

			IVec3 p1 = _engine->_renderer->longWorldRot(TabRain[i].XRain - RAIN_DELTA_X, TabRain[i].YRain + RAIN_DELTA_Y, TabRain[i].ZRain - RAIN_DELTA_Z);
			IVec3 p2 = _engine->_renderer->longWorldRot(TabRain[i].XRain, TabRain[i].YRain, TabRain[i].ZRain);
			const int32 depth = cameraZr - p2.z;
			if (cameraZr - p1.z < near || depth < near) {
				continue;
			}
			IVec3 proj1 = _engine->_renderer->projectPoint(p1);

			int32 xp = proj1.x;
			int32 yp = proj1.y;

			IVec3 proj2 = _engine->_renderer->projectPoint(p2);

			int32 c = boundRuleThree(16 * 3 + 10, 16 * 3 + 3, clipZFar - startZFog, depth);

			const int flags = drawRainLine(target, exterior, proj1, proj2, c, dirty, batch);
			if ((flags & 3) == 3) {
				// Splash
				TabRain[i].XRain = ((xp & 0xFFFF) | (c << 16));
				TabRain[i].YRain = yp;
				TabRain[i].ZRain = depth;
				TabRain[i].Timer = LastTimer;
			}
		}
	}
	if (batch)
		renderer->drawPoints(points, dirty);
	if (!dirty.isEmpty()) {
		_engine->_redraw->addRedrawArea(dirty.left, dirty.top, dirty.right - 1, dirty.bottom - 1);
	}
}

Rain::Rain(TwinEEngine *engine) : _engine(engine) {
}

} // namespace TwinE
