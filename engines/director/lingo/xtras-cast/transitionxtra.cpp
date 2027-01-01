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

#include "common/hash-str.h"
#include "common/system.h"

#include "graphics/managed_surface.h"
#include "graphics/macgui/macwindow.h"

#include "director/director.h"
#include "director/window.h"
#include "director/lingo/xtras-cast/transitionxtra.h"

namespace Director {

static const TransitionXtraProto transitionXtras[] = {
	{ "DMFade",				kDMFade },
	{ "DMColor",			kDMColor },
	{ "DMWipeUp",			kDMWipeUp },
	{ "DMWipeDown",			kDMWipeDown },
	{ "DMWipeLeft",			kDMWipeLeft },
	{ "DMWipeRight",		kDMWipeRight },

	{ "DMRippleFade",		kDMRippleFade },
	{ "DMRippleFadeLight",	kDMRippleFadeLight },
	{ "DMWormHoleOut",		kDMWormHoleOut },
	{ "DMWormHoleIn",		kDMWormHoleIn },
	{ "DMRollDown",			kDMRollDown },
	{ "DMUnRollUp",			kDMUnRollUp },
	{ "DMRollUp",			kDMRollUp },
	{ "DMUnRollDwon",		kDMUnRollDown },		// [sic]
	{ "DMLaserWipe",		kDMLaserWipe },
	{ "DMPixelate",			kDMPixelate },
	{ "DMLaserWipe2",		kDMLaserWipe2 },
	{ "DMThreshold",		kDMThreshold },
	{ "DMGlass",			kDMGlass },
	{ "DMWipeDownUp",		kDMWipeDownUp },
	{ "DMWipeLeftRight",	kDMWipeLeftRight },

	{ "DMCover",			kDMCover },
	{ "DMZoomIn",			kDMZoomIn },
	{ "DMTwirl",			kDMTwirl },
	{ "DMSwap",				kDMSwap },
	{ "DMPagePeelUL",		kDMPagePeelUL },
	{ "DMPagePeelDL",		kDMPagePeelDL },
	{ "DMPagePeelUR",		kDMPagePeelUR },
	{ "DMPagePeelDR",		kDMPagePeelDR },
	{ "DMPageTurnUR",		kDMPageTurnUR },
	{ "DMPageTurnLU",		kDMPageTurnLU },
	{ "DMPageTurnLD",		kDMPageTurnLD },
	{ "DMPageTurnDR",		kDMPageTurnDR },
	{ "DMCloseUp",			kDMCloseUp },
	{ "DMCloseDown",		kDMCloseDown }
};

const TransitionXtraProto *findTransitionXtra(const Common::String &symbol) {
	for (const TransitionXtraProto &it : transitionXtras)
		if (symbol.equalsIgnoreCase(it.symbol))
			return &it;
	return nullptr;
}

// From a to b in 256 steps
static inline uint32 mix(uint32 a, uint32 b, int f) {
	const int aRB = a & 0xff00ff, aG = a & 0xff00;
	const int bG = b & 0xff00;
	const uint32 rb = (uint32)aRB * (256 - f) + (b & 0xff00ff) * f;
	const uint32 g = (uint32)aG * (256 - f) + (uint32)bG * f;
	return ((rb >> 8) & 0xff00ff) | ((g >> 8) & 0xff00);
}

static inline uint32 addLight(uint32 c, int light) {
	return (CLIP<int>(((c >> 16) & 0xff) + light, 0, 255) << 16) | (CLIP<int>(((c >> 8) & 0xff) + light, 0, 255) << 8) | CLIP<int>((c & 0xff) + light, 0, 255);
}

static inline int gray(uint32 c) {
	return (((c >> 16) & 0xff) + ((c >> 8) & 0xff) + (c & 0xff)) / 3;
}

TransitionXtraEffect::TransitionXtraEffect(TransitionXtraType type, int w, int h, int duration, int chunkSize, int color, bool isIndexed)
		: _type(type), _isIndexed(isIndexed), _w(w), _h(h), _duration(MAX(duration, type <= kDMWipeRight ? 2 : 1)), _chunkSize(chunkSize), _color(color), _area(w, h),
		_frames(0), _period(0), _nextFrame(0), _steps(0), _step(0), _twirlSpeed(0) {
	_from.resize(w * h);
	_to.resize(w * h);
	_out.resize(w * h);
	_tmp.resize(w * h);

	if (type == kDMRippleFade || type == kDMRippleFadeLight) {
		_waves.resize(4096);
		for (int i = 0; i < 4096; i++)
			_waves[i] = (int)(sin(i * 0.001533935546875) * 131072.0);
	}

	if (needsStage(type)) {
		_spanMin.resize(h);
		_spanMax.resize(h);
	}
}

// A division whose rest is spread over the steps
struct EvenSteps {
	EvenSteps(int size, int steps) : _steps(MAX(steps, 1)), _whole(size / _steps), _part(size % _steps), _rest(0), pos(0) {}
	void next() {
		pos += _whole;
		_rest += _part;
		if (_rest > _steps) {
			pos += _rest / _steps;
			_rest %= _steps;
		}
	}
private:
	int _steps, _whole, _part, _rest;
public:
	int pos;
};

static int zoomSize(int size, int steps, int frame) {
	EvenSteps now(size, steps);
	now.pos = size / steps;
	for (int i = 0; i < frame; i++)
		now.next();
	return now.pos;
}

void TransitionXtraEffect::start() {
	_out = _from;
	const int w = _area.width(), h = _area.height();

	switch (_type) {
	case kDMCover:
		_steps = _frames = (byte)(6 * (_duration / 300 + 1));
		break;

	case kDMZoomIn:
		_steps = (byte)(5 * (_duration / 750) + 1);
		while (_steps && zoomSize(_w, _steps, _frames) < _w)
			_frames++;
		break;

	case kDMSwap:
		_steps = (byte)(3 * (_duration / 500 + 1));
		_frames = 2 * _steps + 1;
		_period = _duration / (2 * MAX(_steps, 1));
		return;

	case kDMPagePeelUL:
	case kDMPagePeelDL:
	case kDMPagePeelUR:
	case kDMPagePeelDR:
	case kDMPageTurnUR:
	case kDMPageTurnLU:
	case kDMPageTurnLD:
	case kDMPageTurnDR:
		_steps = (byte)(6 * (_duration / 300 + 1));
		_step = MAX((w + h) / MAX(_steps, 1), 1);
		_frames = (w + h + _step - 1) / _step;
		break;

	case kDMCloseUp:
	case kDMCloseDown:
		_steps = (byte)(6 * (_duration / 500 + 1));
		_frames = _steps - 1;
		break;

	case kDMTwirl: {
		// The old picture leaves in a spiral
		const double turn = _duration > 8000 ? 15.0 : _duration > 2000 ? 30.0 : 60.0;
		const int right = _area.right, bottom = _h - _area.top;
		const int way = MIN(MIN(right, bottom), MIN<int>(_w - _area.left, _area.bottom));
		_twirlSpeed = M_PI / MAX(_chunkSize >> 2, 1);
		_period = (int)(_duration / (2 * M_PI * (way / (turn * 3.0)) / _twirlSpeed));
		_frames = 1;

		for (double angle = _twirlSpeed; ; angle += _twirlSpeed, _frames++) {
			const double radius = 2 * angle / M_PI * turn;
			const int x = (int)(cos(angle) * radius), y = (int)(sin(angle) * radius);
			if (x + _area.left > _w || y + _h - _area.bottom > _h || x + right <= 0 || y + bottom <= 0)
				break;
		}

		return;
	}

	default:
		return;		// These only depend on the time
	}

	_period = _duration / MAX(_steps, 1);
}

void TransitionXtraEffect::draw(int t) {
	if (canBeIndexed(_type)) {
		for (; _nextFrame < _frames && (int64)_nextFrame * _period <= t; _nextFrame++)
			drawFrame(_nextFrame);
		return;
	}
	t = CLIP(t, 0, _duration);

	switch (_type) {
	case kDMFade:
		blend(_out, _from, _to, (int64)t * 256 / _duration);
		break;

	case kDMColor:
		drawColor(t);
		break;

	case kDMWipeUp:
		drawWipe(t, false, true);
		break;

	case kDMWipeDown:
		drawWipe(t, true, true);
		break;

	case kDMWipeRight:
		drawWipe(t, false, false);
		break;

	case kDMWipeLeft:
		drawWipe(t, true, false);
		break;

	case kDMRippleFade:
	case kDMRippleFadeLight:
		drawRipple(t, _type == kDMRippleFadeLight);
		break;

	case kDMWormHoleOut:
		drawWormHole(t, _from, _to);
		break;

	case kDMWormHoleIn:
		drawWormHole(_duration - t, _to, _from);
		break;

	case kDMRollDown:
		drawRoll(t, true, _from, _to);
		break;

	case kDMUnRollUp:
		drawRoll(_duration - t, true, _to, _from);
		break;

	case kDMRollUp:
		drawRoll(t, false, _from, _to);
		break;

	case kDMUnRollDown:
		drawRoll(_duration - t, false, _to, _from);
		break;

	case kDMLaserWipe:
		drawLaser(t, 3, false);
		break;

	case kDMLaserWipe2:
		drawLaser(t, 1, true);
		break;

	case kDMPixelate:
		drawPixelate(t);
		break;

	case kDMThreshold:
		drawThreshold(t);
		break;

	case kDMGlass:
		drawGlass(t);
		break;

	case kDMWipeDownUp:
		drawDoubleWipe(t, _from, _to, _out, _w, _h);
		break;

	default: {	// kDMWipeLeftRight
		// The same with rows and columns swapped
		Picture from(_from.size()), to(_to.size());
		transpose(from, _from, _w, _h);
		transpose(to, _to, _w, _h);

		drawDoubleWipe(t, from, to, _tmp, _h, _w);
		transpose(_out, _tmp, _h, _w);
		break;
	}
	}
}

void TransitionXtraEffect::copyRow(Picture &dst, const Picture &src, int y, int srcY) {
	Common::copy(src.begin() + srcY * _w, src.begin() + (srcY + 1) * _w, dst.begin() + y * _w);
}

void TransitionXtraEffect::blend(Picture &dst, const Picture &from, const Picture &to, int f) {
	for (uint i = 0; i < dst.size(); i++)
		dst[i] = mix(from[i], to[i], f);
}

void TransitionXtraEffect::transpose(Picture &dst, const Picture &src, int w, int h) {
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
			dst[x * h + y] = src[y * w + x];
}

// Over a gray picture which has only some of the colors
void TransitionXtraEffect::drawColor(int t) {
	static const uint32 masks[] = { 0xff0000, 0x00ff00, 0x0000ff, 0x00ffff, 0xff00ff, 0xffff00, 0xffffff };
	const uint32 mask = masks[_color >= 0 && _color < ARRAYSIZE(masks) ? _color : 6];
	const int half = _duration >> 1;
	const bool isFirst = t <= half;
	const int f = MIN((int64)(isFirst ? t : t - half) * 256 / half, (int64)256);

	for (uint i = 0; i < _out.size(); i++) {
		const uint32 tint = (gray(_to[i]) * 0x010101) & mask;
		_out[i] = isFirst ? mix(_from[i], tint, f) : mix(tint, _to[i], f);
	}
}

void TransitionXtraEffect::drawWipe(int t, bool fromEnd, bool isVertical) {
	const int size = isVertical ? _h : _w;
	const int shift = _chunkSize <= 32 ? 0 : _chunkSize <= 64 ? 1 : _chunkSize < 128 ? 2 : 3;
	const int band = 32 << shift;
	const int pos = (int64)(fromEnd ? _duration - t : t) * (band + size) / _duration - band;
	const Picture &before = fromEnd ? _from : _to;
	const Picture &after = fromEnd ? _to : _from;

	for (int y = 0; y < _h; y++) {
		for (int x = 0; x < _w; x++) {
			const int i = y * _w + x;
			const int inBand = (isVertical ? y : x) - pos;
			_out[i] = inBand < 0 ? before[i] : inBand >= band ? after[i] : mix(before[i], after[i], (inBand >> shift) * 8);
		}
	}
}

// Waves run from the middle over a fade
void TransitionXtraEffect::drawRipple(int t, bool isLight) {
	blend(_tmp, _from, _to, (int64)t * 256 / _duration);

	const int halfW = (_w + 1) >> 1, halfH = (_h + 1) >> 1;
	const int size = MAX(MIN(halfW, halfH), 1);
	const int phase = ((int64)t << 13) / _duration - 1024;
	const int height = 5 * (25 * MIN(_w, _h) / 18);
	const int strength = t > _duration / 5 ? (int64)height * (_duration - t) / (4 * (int64)_duration) : (int64)height * t / _duration;

	// The heights in the row before this one and in this one
	Common::Array<int> last(halfW + 1), now(halfW + 1);
	for (int y = -1; y < halfH; y++) {
		SWAP(last, now);

		const int64 dy = halfH - 1 - y;
		for (int x = 0; x <= halfW; x++) {
			const int64 dx = halfW - x;
			now[x] = strength * _waves[((((dx * dx + dy * dy) << 12) / (size * size)) - phase) & 0xfff];
		}

		if (y < 0)
			continue;

		for (int x = 0; x < halfW; x++) {
			const int moveX = CLIP((last[x + 1] - last[x]) >> 17, -x, _w - 1 - x);
			const int moveY = CLIP((now[x] - last[x]) >> 17, -y, _h - 1 - y);
			const int light = isLight ? moveX + moveY : 0;
			const int x2 = _w - 1 - x, y2 = _h - 1 - y;

			row(_out, y)[x] = addLight(row(_tmp, y + moveY)[x + moveX], light);
			row(_out, y)[x2] = addLight(row(_tmp, y + moveY)[x2 - moveX], light);
			row(_out, y2)[x] = addLight(row(_tmp, y2 - moveY)[x + moveX], light);
			row(_out, y2)[x2] = addLight(row(_tmp, y2 - moveY)[x2 - moveX], light);
		}
	}
}

// A growing hole in the middle, which pushes the picture around it aside
void TransitionXtraEffect::drawWormHole(int t, const Picture &from, const Picture &to) {
	const int halfW = (_w + 1) >> 1, halfH = (_h + 1) >> 1;
	const int radius = (int64)t * (int)sqrt((double)(halfW * halfW + halfH * halfH)) / _duration;
	const int64 radius2 = radius * radius;

	for (int y = 0; y < halfH; y++) {
		const int dy = halfH - y;
		const int y2 = _h - 1 - y;
		for (int x = 0; x < halfW; x++) {
			const int dx = halfW - x;
			const int x2 = _w - 1 - x;
			const int distance2 = dx * dx + dy * dy;
			if (distance2 < radius2) {
				// All columns up to the same one on the other side
				const int end = MIN(x + 2 * dx, _w);
				for (int i = x; i < end; i++) {
					row(_out, y)[i] = to[y * _w + i];
					row(_out, y2)[i] = to[y2 * _w + i];
				}
				break;
			}

			const int64 push = radius2 * radius / distance2;
			const int distance = (int)sqrt((double)distance2);
			const int moveX = CLIP<int>(push * dx / distance, -x, _w - 1 - x);
			const int moveY = CLIP<int>(push * dy / distance, -y, _h - 1 - y);
			row(_out, y)[x] = from[(y + moveY) * _w + x + moveX];
			row(_out, y)[x2] = from[(y + moveY) * _w + x2 - moveX];
			row(_out, y2)[x] = from[(y2 - moveY) * _w + x + moveX];
			row(_out, y2)[x2] = from[(y2 - moveY) * _w + x2 - moveX];
		}
	}
}

// The old picture is rolled up. The roll shows its back, which has the picture too, darker to its edges
void TransitionXtraEffect::drawRoll(int t, bool isDown, const Picture &from, const Picture &to) {
	const int divisor = ((128 - _chunkSize) >> 3) + 6;
	const int size = _h / divisor;
	const int half = size / 2;
	const int turn = (int)((double)_h / ((double)(10 * divisor) * 0.1605136436597111));
	const int start = (int64)(isDown ? _duration - t : t) * (_h + size - 1) / _duration - size;
	const Picture &before = isDown ? from : to;
	const Picture &after = isDown ? to : from;

	for (int y = 0; y < _h; y++) {
		if (y < start) {
			copyRow(_out, before, y, y);
		} else if (y >= start + size) {
			copyRow(_out, after, y, y);
		} else {
			const int inRoll = y - start;
			const int srcY = CLIP((isDown ? start + size + turn : start - turn) - inRoll, 0, _h - 1);
			const int fromMiddle = inRoll - half;
			const int dark = half ? 200 - (int)(sqrt((double)MAX(half * half - fromMiddle * fromMiddle, 0)) * 200.0 / half) : 200;
			for (int x = 0; x < _w; x++)
				row(_out, y)[x] = addLight(from[srcY * _w + x], -dark);
		}
	}
}

// The line between two points widens the span of each row
static void addLine(Common::Array<int> &spanMin, Common::Array<int> &spanMax, Common::Point from, const Common::Point &to) {
	const int dx = ABS(to.x - from.x), dy = ABS(to.y - from.y);
	const int stepX = to.x < from.x ? -1 : 1, stepY = to.y < from.y ? -1 : 1;
	const int steps = MAX(dx, dy);
	int rest = 0;

	for (int i = 0; i <= steps; i++) {
		if (from.y >= 0 && from.y < (int)spanMin.size()) {
			spanMin[from.y] = MIN<int>(spanMin[from.y], from.x);
			spanMax[from.y] = MAX<int>(spanMax[from.y], from.x);
		}

		rest += 2 * MIN(dx, dy);
		const bool isBoth = rest > steps;
		if (isBoth)
			rest -= 2 * steps;
		if (dx > dy || isBoth)
			from.x += stepX;
		if (dx <= dy || isBoth)
			from.y += stepY;
	}
}

// Half transparent, with the color of the new picture at the first point
void TransitionXtraEffect::drawLaserBeam(const Common::Point *points, int count) {
	Common::fill(_spanMin.begin(), _spanMin.end(), _w);
	Common::fill(_spanMax.begin(), _spanMax.end(), 0);

	int top = points[0].y, bottom = points[0].y;
	for (int i = 0; i < count; i++) {
		top = MIN<int>(top, points[i].y);
		bottom = MAX<int>(bottom, points[i].y);
		addLine(_spanMin, _spanMax, points[i], points[(i + 1) % count]);
	}

	const uint32 color = row(_to, points[0].y)[points[0].x];
	for (int y = MAX(top, 0); y <= MIN(bottom, _h - 1); y++)
		for (int x = MAX(_spanMin[y], 0); x <= MIN(_spanMax[y], _w - 1); x++)
			row(_out, y)[x] = mix(row(_out, y)[x], color, 128);
}

// Where a point is in relation to the picture
static int outside(const Common::Point &p, int w, int h) {
	return (p.y > h - 1 ? 1 : 0) | (p.y < 0 ? 2 : 0) | (p.x > w - 1 ? 4 : 0) | (p.x < 0 ? 8 : 0);
}

// Cut the parts of a line off which are not in the picture, returns false when nothing is left
static bool clipLine(Common::Point &a, Common::Point &b, int w, int h) {
	int sideA = outside(a, w, h), sideB = outside(b, w, h);
	while (sideA | sideB) {
		if (sideA & sideB)
			return false;

		Common::Point &p = sideA ? a : b;
		const int side = sideA ? sideA : sideB;
		const int dx = b.x - a.x, dy = b.y - a.y;
		if (side & 8) {
			p.y -= dy * p.x / dx;
			p.x = 0;
		} else if (side & 4) {
			p.y += dy * (w - 1 - p.x) / dx;
			p.x = w - 1;
		} else if (side & 2) {
			p.x -= dx * p.y / dy;
			p.y = 0;
		} else {
			p.x += dx * (h - 1 - p.y) / dy;
			p.y = h - 1;
		}

		(sideA ? sideA : sideB) = outside(p, w, h);
	}

	return true;
}

// The area between a beam and the one before it, which can go around a corner of the picture
void TransitionXtraEffect::drawLaserSide(Common::Point &start, Common::Point &end, const Common::Point &lastStart, const Common::Point &lastEnd, bool onlyChanged) {
	if (!clipLine(start, end, _w, _h) || (onlyChanged && row(_from, start.y)[start.x] == row(_to, start.y)[start.x]))
		return;

	Common::Point points[5] = { start, lastStart, lastEnd, end, end };
	const bool hasCorner = lastEnd.x != end.x && lastEnd.y != end.y;
	if (hasCorner) {
		if (end.x == _w - 1 || !end.x)
			points[3].y = lastEnd.y;
		else
			points[3].x = lastEnd.x;
	}

	drawLaserBeam(points, hasCorner ? 5 : 4);
}

// Beams from the middle burn the new picture in along two slanted lines, which are mirrored at the middle
void TransitionXtraEffect::drawLaser(int t, int step, bool onlyChanged) {
	_out = _from;

	const int left = _area.left, bottom = _area.top;
	const int w = _area.width(), h = _area.height();
	const int halfW = w / 2, halfH = h / 2;
	const int length = (int)sqrt((double)(_w * _w + _h * _h));
	const int slant = MIN((h - 1) * (500 * _chunkSize / 128) / 479, w);
	int edge = (int64)t * (slant / 2 + halfW - 2) / _duration - slant / 2 + halfW + 1;
	const int width = 2 * (edge + slant / 2 - halfW);

	Common::Point lastA(left + edge, bottom), lastEndA = lastA;
	Common::Point lastB(left + 2 * halfW - edge, bottom + 2 * halfH), lastEndB = lastB;
	const int full = 2 * (h - 1);
	int rest = 0;

	for (int y = 0; y < h; y += step) {
		const int from = left + MAX(edge - width, 0), to = left + MIN(edge, w - 1);
		for (int i = y; i < MIN(y + step, h); i++)
			for (int x = from; x <= to; x++)
				row(_out, bottom + i)[x] = row(_to, bottom + i)[x];

		const int dx = edge - halfW, dy = y - halfH;
		const int distance = MAX((int)sqrt((double)(dx * dx + dy * dy)), 1);
		const int endX = halfW + length * dx / distance;
		const int endY = halfH + length * dy / distance;
		Common::Point a(left + edge, bottom + y), endA(left + endX, bottom + endY);
		Common::Point b(left + 2 * halfW - edge, bottom + 2 * halfH - y), endB(left + 2 * halfW - endX, bottom + 2 * halfH - endY);

		if (edge < w) {
			drawLaserSide(a, endA, lastA, lastEndA, onlyChanged);
			drawLaserSide(b, endB, lastB, lastEndB, onlyChanged);
		}

		lastA = Common::Point(a.x, a.y + 1);
		lastEndA = Common::Point(endA.x, endA.y + 1);
		lastB = Common::Point(b.x, b.y - 1);
		lastEndB = Common::Point(endB.x, endB.y - 1);

		rest += 2 * step * slant;
		while (rest > full && full > 0) {
			rest -= full;
			edge++;
		}
	}
}

// The first of the blocks which are aligned to the middle
static int firstBlock(int size, int block) {
	const int first = (size - block) / 2 % block;
	return first ? CLIP(first, 0, size) : block;
}

void TransitionXtraEffect::drawPixelate(int t) {
	const int size = 100 * MAX(_w, _h) / 640;
	const int block = MAX<int>((int64)2 * (t > _duration / 2 ? _duration - t : t) * size / _duration, 1);
	const int percent = (int64)100 * t / _duration;
	const int f = percent < 25 ? 0 : percent > 75 ? 256 : (int64)256 * (t - _duration / 4) / _duration;
	blend(_tmp, _from, _to, f);

	int blockH = MIN(firstBlock(_h, block), _h - 1);
	for (int y = 0; y < _h; y += blockH, blockH = MIN(block, _h - y)) {
		const uint32 *src = row(_tmp, CLIP(y + block / 2, 0, _h - 1));
		int blockW = firstBlock(_w, block);
		for (int x = 0; x < _w; x += blockW, blockW = MIN(block, _w - x)) {
			const uint32 c = src[CLIP(x + block / 2, 0, _w - 1)];
			for (int i = y; i < y + blockH; i++)
				Common::fill(row(_out, i) + x, row(_out, i) + MIN(x + blockW, _w), c);
		}
	}
}

// From the dark parts of the old picture to the bright ones
void TransitionXtraEffect::drawThreshold(int t) {
	const int limit = (int64)255 * t / _duration;
	for (uint i = 0; i < _out.size(); i++)
		_out[i] = gray(_from[i]) <= limit ? _to[i] : _from[i];
}

// The old picture breaks into tiles, each shows its part of the picture smaller and smaller
void TransitionXtraEffect::drawGlass(int t) {
	_out = _to;

	const int tile = (int)(sqrt((double)(_w * _w + _h * _h)) * 0.06060606060606061);
	if (tile <= 0)
		return;
	const int smallW = MAX<int>((int64)_w * (_duration - t) / _duration, 1);
	const int smallH = MAX<int>((int64)_h * (_duration - t) / _duration, 1);

	for (int y = 0; y < smallH; y++) {
		const uint32 *src = &_from[(int64)y * _h / smallH * _w];
		int rest = 0;
		for (int x = 0, srcX = 0; x < smallW; x++) {
			row(_tmp, y)[x] = src[srcX];
			srcX += _w / smallW;
			rest += _w % smallW;

			if (rest > smallW) {
				srcX += rest / smallW;
				rest %= smallW;
			}
		}
	}

	const int half = tile >> 1;
	for (int y = (_h - tile) / 2 % tile - tile; y < _h; y += tile) {
		for (int x = (_w - tile) / 2 % tile - tile; x < _w; x += tile) {
			// The middle of the tile stays in place
			const int moveX = x + half - smallW * (x + half) / _w;
			const int moveY = y + half - smallH * (y + half) / _h;
			if (x - moveX >= smallW || y - moveY >= smallH || x - moveX + tile <= 0 || y - moveY + tile <= 0)
				continue;

			const Common::Rect src(MAX(x - moveX, 0), MAX(y - moveY, 0), MIN(x - moveX + tile + 1, smallW), MIN(y - moveY + tile + 1, smallH));
			Common::Rect dst(src);
			dst.translate(moveX, moveY);
			const Common::Rect tileRect(MAX(x, 0), MAX(y, 0), MIN(x + tile + 1, _w), MIN(y + tile + 1, _h));

			// Without a corner of the picture in it nothing is left of the tile
			if (!tileRect.contains(dst.left, dst.top) && !tileRect.contains(dst.right - 1, dst.bottom - 1))
				continue;

			dst.clip(tileRect);
			for (int i = dst.top; i < dst.bottom; i++)
				for (int j = dst.left; j < dst.right; j++)
					row(_out, i)[j] = row(_tmp, i - moveY)[j - moveX];
		}
	}
}

// From both ends, each brings half of the new picture
void TransitionXtraEffect::drawDoubleWipe(int t, const Picture &from, const Picture &to, Picture &dst, int w, int h) {
	const int band = MAX(_chunkSize, 1) * h / 256;
	const int pos = (int64)t * (h + band) / _duration - band;
	for (int y = 0; y < h; y++) {
		int f = 0;
		if (y < pos)
			f = 128;
		else if (y <= pos + band)
			f = band ? 128 * (pos - y) / band + 128 : 128;
		if (y > h - pos)
			f += 128;
		else if (y >= h - pos - band)
			f += band ? 128 * (y - (h - pos) + band) / band : 0;
		for (int x = 0; x < w; x++)
			dst[y * w + x] = mix(from[y * w + x], to[y * w + x], f);
	}
}

void TransitionXtraEffect::drawFrame(int frame) {
	switch (_type) {
	case kDMCover:
		drawCover(frame);
		break;
	case kDMZoomIn:
		drawZoom(frame);
		break;
	case kDMTwirl:
		drawTwirl(frame);
		break;
	case kDMSwap:
		drawSwap(frame);
		break;
	case kDMPagePeelUL:
	case kDMPagePeelDL:
		drawPagePeelLeft(frame * _step, _type == kDMPagePeelUL);
		break;
	case kDMPagePeelUR:
	case kDMPagePeelDR:
		drawPagePeelRight(frame * _step, _type == kDMPagePeelUR);
		break;
	case kDMPageTurnUR:
	case kDMPageTurnDR:
		drawPageTurn(frame * _step, false, _type == kDMPageTurnUR);
		break;
	case kDMPageTurnLU:
	case kDMPageTurnLD:
		drawPageTurn(frame * _step, true, _type == kDMPageTurnLU);
		break;
	case kDMCloseUp:
	case kDMCloseDown:
		drawClose(frame + 1, _type == kDMCloseUp);
		break;
	default:
		break;
	}
}

// The page is folded along a diagonal, its back shows the picture mirrored
void TransitionXtraEffect::drawPageTurn(int pos, bool isLeft, bool isUp) {
	const int start = MAX(_w - pos, 0);
	int folded = 0;
	for (int y = 0; y < MIN(_h, isLeft ? pos + 1 : pos); y++) {
		uint32 *dst = row(_out, isUp ? _h - 1 - y : y);
		const uint32 *to = row(_to, isUp ? _h - 1 - y : y);
		if (isLeft) {
			const int x = pos - y;
			if (x >= _w)
				continue;
			for (int i = 0; i < folded; i++)
				dst[x + i] = row(_from, isUp ? _h - 1 - y + i : y - i)[x];
			for (int i = MAX(x - _step - 1, 0); i <= x; i++)
				dst[i] = to[i];
		} else {
			if (!start && _w - pos + folded + y <= 0)
				continue;

			const int x = start + folded;
			if (x < _w)
				for (int i = 1; i <= folded; i++)
					dst[x - i] = row(_from, isUp ? _h - 1 - y + i : y - i)[x];
			for (int i = x; i < MIN(x + _step + 1, _w); i++)
				dst[i] = to[i];
		}

		folded++;
	}

	// What the last frame has left at the edge
	for (int y = MAX(pos - _step - _w, 0); y <= MIN(pos - _w, _h - 1); y++) {
		const int line = isUp ? _h - 1 - y : y;
		for (int x = isLeft ? MAX(_w - _step, 0) : 0; x < (isLeft ? _w : MIN(_step, _w)); x++)
			row(_out, line)[x] = row(_to, line)[x];
	}
}

// The back of the page. The blue of the picture shines through in the shadow, the original does not write it
void TransitionXtraEffect::drawPaper(int y, int x, int value) {
	if (x >= 0 && x < _w)
		row(_out, y)[x] = _isIndexed ? 0xff : (row(_out, y)[x] & 0xff) | (value << 16) | (value << 8);
}

void TransitionXtraEffect::drawPagePeelRight(int pos, bool isUp) {
	// Rows whose page has left the picture
	if (_step > 1 && pos > _w) {
		const int end = MIN(pos - _w, _h);
		for (int y = MAX(end - _step, 0); y < end; y++)
			copyRow(_out, _to, isUp ? _h - 1 - y : y, isUp ? _h - 1 - y : y);
	}

	const uint32 white = _isIndexed ? 0xff : 0xffffff;
	const int left = MAX(_w - pos, 0);
	const int first = MAX(pos - _w, 0);
	int newX = _w - MIN(pos, _w);
	for (int i = first; i < MIN(pos, _h); i++, newX++) {
		const int y = isUp ? _h - 1 - i : i;
		const int width = i - first;		// Of the page's back
		for (int x = left; x < MIN(left + width - 50, _w); x++)
			row(_out, y)[x] = white;

		const int count = MIN(width, 50);
		for (int j = 0; j < count; j++)
			drawPaper(y, left + width - count + j, (width <= 50 ? 3 * (width + 34) : 250) - 3 * j);
		const int newWidth = pos ? MIN(_step, _w - newX) : _w - newX;
		for (int x = newX; x < newX + newWidth; x++)
			row(_out, y)[x] = row(_to, y)[x];
	}
}

void TransitionXtraEffect::drawPagePeelLeft(int pos, bool isUp) {
	for (int i = 0; i < _h && i <= pos; i++) {
		const int y = isUp ? _h - 1 - i : i;
		const int start = pos - i;
		for (int x = MAX(start - _step, 0); x < MIN(start, _w); x++)
			row(_out, y)[x] = row(_to, y)[x];
		if (start >= _w)
			continue;

		const int end = MIN(pos, _w);
		const int paper = MIN(start + 50, end);
		for (int x = start; x < paper; x++)
			drawPaper(y, x, 103 + 3 * (x - start));
		if (end <= paper)
			continue;

		if (_isIndexed) {
			for (int x = paper; x < end; x++)
				row(_out, y)[x] = 0xff;
		} else {
			// One byte too far to the right
			row(_out, y)[paper] |= 0xffff00;
			for (int x = paper + 1; x < end; x++)
				row(_out, y)[x] = 0xffffff;
			if (end < _w)
				row(_out, y)[end] |= 0xff;
		}
	}
}

// The old picture moves to the left over the new one, then back below it
void TransitionXtraEffect::drawSwap(int frame) {
	const bool isBack = frame > _steps;
	const int pos = ((isBack ? 2 * _steps + 1 - frame : frame) * _w / MAX(_steps, 1)) >> 1;
	for (int y = 0; y < _h; y++) {
		uint32 *dst = row(_out, y);
		const uint32 *from = row(_from, y), *to = row(_to, y);
		if (isBack) {
			for (int x = 0; x < pos; x++)
				dst[x] = from[x + pos];
			for (int x = pos; x < _w; x++)
				dst[x] = to[x - pos];
		} else {
			for (int x = 0; x < _w - pos; x++)
				dst[x] = from[x + pos];
			for (int x = _w - pos; x < _w; x++)
				dst[x] = to[x - pos];
		}
	}
}

void TransitionXtraEffect::drawTwirl(int frame) {
	if (frame)
		_out = _to;
	const double turn = _duration > 8000 ? 15.0 : _duration > 2000 ? 30.0 : 60.0;
	double angle = _twirlSpeed;
	for (int i = 0; i < frame; i++)
		angle += _twirlSpeed;

	const double radius = 2 * angle / M_PI * turn;
	const int moveX = (int)(cos(angle) * radius), moveY = (int)(sin(angle) * radius);
	for (int y = MAX<int>(_area.top + moveY, 0); y < MIN<int>(_area.bottom + moveY, _h); y++)
		for (int x = MAX<int>(_area.left + moveX, 0); x < MIN<int>(_area.right + moveX, _w - (_area.right + moveX >= _w ? 1 : 0)); x++)
			row(_out, y)[x] = row(_from, y - moveY)[x - moveX];
}

void TransitionXtraEffect::drawZoom(int frame) {
	const int w = zoomSize(_w, _steps, frame), h = MIN(zoomSize(_h, _steps, frame), _h);
	const int left = (_w - w) / 2, bottom = (_h - h) / 2;
	EvenSteps srcY(_h, h);
	for (int y = 0; y < h; y++, srcY.next()) {
		EvenSteps srcX(_w, w);
		for (int x = 0; x < w; x++, srcX.next())
			row(_out, bottom + y)[left + x] = row(_to, srcY.pos)[srcX.pos];
	}
}

// Like a lid which comes from the front
void TransitionXtraEffect::drawClose(int frame, bool isUp) {
	const double angle = frame * 1.57075 / _steps;
	const int h = MAX((int)(sin(angle) * _h), 1);
	const int half = _w >> 1;
	EvenSteps narrower(2 * (half - 1000 * half / ((int)(cos(angle) * _h) + 1000)), h);
	EvenSteps srcY(_h, h);
	for (int y = 0; srcY.pos < _h && y < _h; y++, srcY.next(), narrower.next()) {
		const int w = _w - narrower.pos;
		uint32 *dst = row(_out, isUp ? _h - 1 - y : y);
		const uint32 *src = row(_to, isUp ? _h - 1 - srcY.pos : srcY.pos);
		EvenSteps srcX(_w, w);
		for (int x = narrower.pos >> 1; srcX.pos < _w && x < _w; x++, srcX.next())
			dst[x] = src[srcX.pos];
	}
}

// Two halves with a slanted edge meet, one comes from the left, the other one from the right
void TransitionXtraEffect::drawCover(int frame) {
	const int hidden = _w - frame * _w / _steps;
	for (int y = 0; y < _h; y++) {
		const int slant = y * (_w / _h) + y * (_w % _h) / _h;
		const int count = slant - hidden;
		for (int x = 0; x < count; x++) {
			row(_out, y)[x] = row(_to, y)[x + hidden];
			row(_out, _h - 1 - y)[_w - count + x] = row(_to, _h - 1 - y)[_w - slant + x];
		}
	}
}

void Window::transXtra(TransParams &t, const Common::Rect &clipRect, const Graphics::ManagedSurface &currentFrame, Graphics::ManagedSurface *nextFrame) {
	const TransitionXtraProto *proto = findTransitionXtra(t.xtra.symbol);
	const Graphics::PixelFormat &format = currentFrame.format;
	const bool isIndexed = format.bytesPerPixel == 1;

	// Most need more than 256 colors, otherwise the new picture just appears
	const bool canPlay = proto && (!isIndexed || TransitionXtraEffect::canBeIndexed(proto->type)) && t.duration > 0 && !clipRect.isEmpty();
	if (!proto)
		warning("STUB: Window::transXtra(): Transition Xtra '%s' is not supported", t.xtra.symbol.c_str());

	t.steps = 1;
	if (!canPlay) {
		exitTransition(t, nextFrame, clipRect);
		return;
	}

	// The left edge is at an even pixel
	const Common::Rect stage(currentFrame.w, currentFrame.h);
	Common::Rect area = clipRect;
	area.left &= ~1;
	area.right = MIN<int>(area.left + ((area.width() + 1) & ~1), stage.right);
	const Common::Rect rect = TransitionXtraEffect::needsStage(proto->type) ? stage : area;

	// The color of DMColor is after the 200 bytes which all of them have
	const int color = t.xtra.data.size() >= 204 ? (int)READ_BE_UINT32(&t.xtra.data[200]) : 6;
	TransitionXtraEffect effect(proto->type, rect.width(), rect.height(), t.duration, t.chunkSize, color, isIndexed);
	effect._area = Common::Rect(area.left - rect.left, rect.bottom - area.bottom, area.right - rect.left, rect.bottom - area.top);

	for (int y = 0; y < rect.height(); y++) {
		for (int x = 0; x < rect.width(); x++) {
			const int i = (rect.height() - 1 - y) * rect.width() + x;
			if (isIndexed) {
				effect._from[i] = currentFrame.getPixel(rect.left + x, rect.top + y);
				effect._to[i] = nextFrame->getPixel(rect.left + x, rect.top + y);
				continue;
			}

			byte r, g, b;
			format.colorToRGB(currentFrame.getPixel(rect.left + x, rect.top + y), r, g, b);
			effect._from[i] = (r << 16) | (g << 8) | b;
			format.colorToRGB(nextFrame->getPixel(rect.left + x, rect.top + y), r, g, b);
			effect._to[i] = (r << 16) | (g << 8) | b;
		}
	}

	effect.start();

	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	const uint32 startTime = g_system->getMillis();
	const int palSteps = 256;
	t.steps = palSteps;

	for (int step = 1; ; step++) {
		const uint32 frameTime = g_system->getMillis();
		const uint32 elapsed = frameTime - startTime;
		if ((int)elapsed >= effect.length() || _vm->processSysEvents(true))
			break;

		effect.draw(elapsed);

		for (int y = 0; y < rect.height(); y++) {
			const uint32 *src = &effect._out[(rect.height() - 1 - y) * rect.width()];
			for (int x = 0; x < rect.width(); x++)
				composeSurface->setPixel(rect.left + x, rect.top + y, isIndexed ? src[x] : format.RGBToColor(src[x] >> 16, (src[x] >> 8) & 0xff, src[x] & 0xff));
		}

		stepTransition(t, MIN<int>(elapsed * palSteps / t.duration, palSteps));
		g_lingo->executePerFrameHook(t.frame, step, false);
		g_director->delayMillis(MAX<int>(1000 / 60 - (int)(g_system->getMillis() - frameTime), 0));
	}

	exitTransition(t, nextFrame, rect);
	debugC(2, kDebugImages, "Window::transXtra(): %s finished in %d ms", proto->symbol, g_system->getMillis() - startTime);
}

} // End of namespace Director
