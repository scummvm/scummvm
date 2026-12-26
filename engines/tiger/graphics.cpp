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

#include "common/system.h"

#include "graphics/paletteman.h"

#include "tiger/graphics.h"
#include "tiger/resource.h"
#include "tiger/tiger.h"

namespace Tiger {

// One "frame" of the original transitions is one VGA vertical retrace (vga_waitVsync)
static const uint32 kFrameMs = 1000 / 70;

GfxManager::GfxManager(TigerEngine *vm) : _vm(vm), _nextFrame(0) {
	_screen.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	_back.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	memset(_palette, 0, sizeof(_palette));
}

GfxManager::~GfxManager() {
	clearSavedAreas();
	_screen.free();
	_back.free();
}

void GfxManager::setPalette(const byte *palette, int count) {
	memcpy(_palette, palette, count * 3);
	g_system->getPaletteManager()->setPalette(_palette, 0, count);
}

void GfxManager::setPalette(const Clut &clut) {
	setPalette(clut._palette, clut._count);
}

void GfxManager::showCel(const Cel &cel, int transition) {
	Common::Rect r(cel._pos.x, cel._pos.y, cel._pos.x + cel._surface.w, cel._pos.y + cel._surface.h);
	r.clip(Common::Rect(kScreenWidth, kScreenHeight));

	if (r.width() == kScreenWidth && r.height() == kScreenHeight) {
		// A full-screen picture covers everything saved so far
		clearSavedAreas();
	} else if (!r.isEmpty()) {
		// A cel shown again before being hidden keeps its first save: saving
		// now would capture the cel itself
		bool saved = false;
		for (uint i = 0; i < _savedAreas.size() && !saved; ++i)
			saved = _savedAreas[i]->_cel == &cel;
		if (saved) {
			drawCel(cel, transition);
			return;
		}

		SavedArea *area = new SavedArea();
		area->_cel = &cel;
		area->_rect = r;
		area->_pixels.create(r.width(), r.height(), _screen.format);
		area->_pixels.copyRectToSurface(_screen, 0, 0, r);
		_savedAreas.push_back(area);
	}

	drawCel(cel, transition);
}

void GfxManager::hideCel(const Cel &cel) {
	for (uint i = 0; i < _savedAreas.size(); ++i) {
		SavedArea *area = _savedAreas[i];
		if (area->_cel != &cel)
			continue;

		_screen.copyRectToSurface(area->_pixels, area->_rect.left, area->_rect.top,
								  Common::Rect(area->_rect.width(), area->_rect.height()));
		g_system->copyRectToScreen(_screen.getBasePtr(area->_rect.left, area->_rect.top), _screen.pitch,
								   area->_rect.left, area->_rect.top, area->_rect.width(), area->_rect.height());
		area->_pixels.free();
		delete area;
		_savedAreas.remove_at(i);
		return;
	}
}

bool GfxManager::hasSavedArea(const Cel &cel) const {
	for (uint i = 0; i < _savedAreas.size(); ++i) {
		if (_savedAreas[i]->_cel == &cel)
			return true;
	}
	return false;
}

void GfxManager::forgetCel(const Cel &cel) {
	for (uint i = 0; i < _savedAreas.size(); ++i) {
		if (_savedAreas[i]->_cel == &cel) {
			_savedAreas[i]->_pixels.free();
			delete _savedAreas[i];
			_savedAreas.remove_at(i);
			return;
		}
	}
}

void GfxManager::clearSavedAreas() {
	for (uint i = 0; i < _savedAreas.size(); ++i) {
		_savedAreas[i]->_pixels.free();
		delete _savedAreas[i];
	}
	_savedAreas.clear();
}

void GfxManager::clearScreen(byte color) {
	clearSavedAreas();
	_screen.fillRect(Common::Rect(kScreenWidth, kScreenHeight), color);
	g_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, kScreenWidth, kScreenHeight);
	g_system->updateScreen();
}

bool GfxManager::waitFrame() {
	g_system->updateScreen();

	const uint32 now = g_system->getMillis();
	if (_nextFrame < now || _nextFrame > now + kFrameMs)
		_nextFrame = now;
	_nextFrame += kFrameMs;

	while (g_system->getMillis() < _nextFrame) {
		if (!_vm->pollEvents())
			return false;
		g_system->delayMillis(1);
	}
	return _vm->pollEvents();
}

void GfxManager::reveal(const Common::Rect &rect) {
	Common::Rect r(rect);
	r.clip(Common::Rect(kScreenWidth, kScreenHeight));
	if (r.isEmpty())
		return;

	_screen.copyRectToSurface(_back, r.left, r.top, r);
	g_system->copyRectToScreen(_screen.getBasePtr(r.left, r.top), _screen.pitch, r.left, r.top, r.width(), r.height());
}

void GfxManager::drawCel(const Cel &cel, int transition) {
	Common::Rect r(cel._pos.x, cel._pos.y, cel._pos.x + cel._surface.w, cel._pos.y + cel._surface.h);
	r.clip(Common::Rect(kScreenWidth, kScreenHeight));
	if (r.isEmpty())
		return;

	// trans_prepareBackPage: compose the cel into the back page first
	_back.copyFrom(_screen);
	const Common::Rect src(r.left - cel._pos.x, r.top - cel._pos.y, r.right - cel._pos.x, r.bottom - cel._pos.y);
	if (cel.isTransparent())
		_back.copyRectToSurfaceWithKey(cel._surface, r.left, r.top, src, cel._keyColor);
	else
		_back.copyRectToSurface(cel._surface, r.left, r.top, src);

	const int w = r.width();
	const int h = r.height();
	_nextFrame = g_system->getMillis();

	switch (transition) {
	case kTransitionDissolve:
		dissolve(r);
		break;

	case kTransitionWipeRight:		// trans04: columns left -> right, vsync every 6
	case kTransitionWipeLeft:		// trans05: right -> left
		for (int i = 0; i < w; ++i) {
			const int x = (transition == kTransitionWipeRight) ? r.left + i : r.right - 1 - i;
			reveal(Common::Rect(x, r.top, x + 1, r.bottom));
			if ((i % 6) == 5 && !waitFrame())
				break;
		}
		break;

	case kTransitionWipeDown:		// trans06: rows top -> bottom, vsync every 6
	case kTransitionWipeUp:			// trans07: bottom -> top
		for (int i = 0; i < h; ++i) {
			const int y = (transition == kTransitionWipeDown) ? r.top + i : r.bottom - 1 - i;
			reveal(Common::Rect(r.left, y, r.right, y + 1));
			if ((i % 6) == 5 && !waitFrame())
				break;
		}
		break;

	case kTransitionBoxIn:			// trans08: 4px frames from the edges to the centre
	case kTransitionBoxOut: {		// trans09: from the centre to the edges
		const int steps = (MIN(w, h) + 7) / 8;
		for (int s = 0; s < steps; ++s) {
			const int i = (transition == kTransitionBoxIn) ? s : steps - 1 - s;
			// Check sizes before building the rects: Common::Rect asserts on negative sizes
			if (r.width() - 8 * i <= 0 || r.height() - 8 * i <= 0)
				continue;
			Common::Rect outer(r.left + 4 * i, r.top + 4 * i, r.right - 4 * i, r.bottom - 4 * i);
			if (outer.width() <= 8 || outer.height() <= 8) {
				reveal(outer);
			} else {
				Common::Rect inner(outer.left + 4, outer.top + 4, outer.right - 4, outer.bottom - 4);
				reveal(Common::Rect(outer.left, outer.top, outer.right, inner.top));
				reveal(Common::Rect(outer.left, inner.bottom, outer.right, outer.bottom));
				reveal(Common::Rect(outer.left, inner.top, inner.left, inner.bottom));
				reveal(Common::Rect(inner.right, inner.top, outer.right, inner.bottom));
			}
			if (!waitFrame())
				break;
		}
		break;
	}

	case kTransitionBlinds: {		// trans13: 8 bands, one line per band per vsync
		const int band = (h + 7) / 8;
		for (int line = 0; line < band; ++line) {
			for (int b = 0; b < 8; ++b) {
				const int y = r.top + b * band + line;
				if (y < r.bottom)
					reveal(Common::Rect(r.left, y, r.right, y + 1));
			}
			if (!waitFrame())
				break;
		}
		break;
	}

	case kTransitionFadeIn:
		fadeIn(r);
		break;

	default:
		// 0, 2, 3, 10, 11, 12: plain draw. 14 (fill rect) never comes from a cel.
		break;
	}

	// Whatever happened (finished, skipped), the cel ends up fully displayed
	reveal(r);
	g_system->updateScreen();
}

void GfxManager::dissolve(const Common::Rect &r) {
	// trans01: 32x32 grid of blocks, revealed in the order of a 10-bit LFSR, vsync every 24 blocks
	const int bw = (r.width() + 31) / 32;
	const int bh = (r.height() + 31) / 32;
	uint16 v = 5;

	for (int step = 0; step < 1023; ++step) {
		const int bx = r.left + (v % 32) * bw;
		const int by = r.top + (v / 32) * bh;
		// With small cels, some grid blocks fall outside the cel
		if (bx < r.right && by < r.bottom)
			reveal(Common::Rect(bx, by, MIN<int>(bx + bw, r.right), MIN<int>(by + bh, r.bottom)));

		if (v & 0x200)
			v = (v << 1) & 0x3FF;
		else
			v = (v << 1) ^ 9;

		if ((step % 24) == 23 && !waitFrame())
			return;
	}
}

void GfxManager::fadeIn(const Common::Rect &r) {
	// trans15: draw under a black palette, then palette * k / 60 for k = 1..60
	byte target[256 * 3];
	memcpy(target, _palette, sizeof(target));

	byte black[256 * 3];
	memset(black, 0, sizeof(black));
	g_system->getPaletteManager()->setPalette(black, 0, 256);
	reveal(r);

	byte pal[256 * 3];
	for (int k = 1; k <= 60; ++k) {
		for (int i = 0; i < 256 * 3; ++i)
			pal[i] = target[i] * k / 60;
		g_system->getPaletteManager()->setPalette(pal, 0, 256);
		if (!waitFrame())
			break;
	}

	g_system->getPaletteManager()->setPalette(target, 0, 256);
}

} // End of namespace Tiger
