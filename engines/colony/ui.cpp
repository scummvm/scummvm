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
 * Based on the original sources
 *   https://github.com/Croquetx/thecolony
 * Copyright (C) 1988, David A. Smith
 *
 * Distributed under Apache Version 2.0 License
 *
 */

#include "common/debug.h"
#include "common/events.h"
#include "common/file.h"
#include "common/macresman.h"
#include "common/system.h"
#include "common/util.h"
#include "graphics/cursorman.h"
#include "graphics/fontman.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowborder.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/palette.h"
#include "graphics/primitives.h"
#include "image/pict.h"

#include "colony/colony.h"
#include "colony/renderer.h"
#include "colony/sound.h"

namespace Colony {

enum MacTextPopupStyle {
	kMacTextWindow,
	kMacInformWindow
};

Graphics::ManagedSurface *captureMessageBackground(Renderer *gfx, int width, int height) {
	if (!gfx)
		return nullptr;

	Graphics::Surface *screenshot = gfx->getScreenshot();
	if (!screenshot)
		return nullptr;

	Graphics::ManagedSurface *saved = new Graphics::ManagedSurface();
	saved->create(width, height, screenshot->format);
	saved->blitFrom(*screenshot, Common::Rect(screenshot->w, screenshot->h), Common::Rect(width, height));
	screenshot->free();
	delete screenshot;
	return saved;
}

void restoreMessageBackground(Renderer *gfx, Graphics::ManagedSurface *saved) {
	if (!saved)
		return;
	if (gfx) {
		gfx->drawSurface(&saved->rawSurface(), 0, 0);
		gfx->copyToScreen();
	}
	saved->free();
	delete saved;
}

void animateMacZoom(Renderer *gfx, OSystem *system, const Common::Rect &from, const Common::Rect &to) {
	if (!gfx || !system || from.isEmpty() || to.isEmpty())
		return;

	const bool cursorWasVisible = CursorMan.isVisible();
	CursorMan.showMouse(false);
	gfx->setXorMode(true);
	const int steps = 8;
	for (int i = 0; i <= steps; ++i) {
		Common::Rect r;
		r.left = (from.left * (steps - i) + to.left * i) / steps;
		r.top = (from.top * (steps - i) + to.top * i) / steps;
		r.right = (from.right * (steps - i) + to.right * i) / steps;
		r.bottom = (from.bottom * (steps - i) + to.bottom * i) / steps;
		gfx->drawRect(r, 0xFFFFFFFF);
		gfx->copyToScreen();
		system->delayMillis(12);
		gfx->drawRect(r, 0xFFFFFFFF);
	}
	gfx->setXorMode(false);
	gfx->copyToScreen();
	CursorMan.showMouse(cursorWasVisible);
}

bool drawMacTextPopup(Graphics::MacWindowManager *wm, Renderer *gfx,
		int screenWidth, int screenHeight, int centerX, int centerY,
		const Common::Array<Common::String> &lines, Graphics::TextAlign align, bool macColor,
		int visibleLineCount = -1, Common::Rect *popupBounds = nullptr,
		bool measureOnly = false, MacTextPopupStyle style = kMacTextWindow) {
	if (!gfx || lines.empty())
		return false;
	uint visibleLines = lines.size();
	if (visibleLineCount >= 0 && (uint)visibleLineCount < visibleLines)
		visibleLines = visibleLineCount;

	Graphics::MacFont systemFont(Graphics::kMacFontSystem, 12);
	const Graphics::Font *font = (wm && wm->_fontMan) ? wm->_fontMan->getFont(systemFont) : nullptr;
	if (!font)
		font = FontMan.getFontByUsage(Graphics::FontManager::kGUIFont);
	if (!font)
		font = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);
	if (!font)
		return false;

	int textWidth = 0;
	for (uint i = 0; i < lines.size(); ++i)
		textWidth = MAX<int>(textWidth, font->getStringWidth(lines[i]));

	const int fontHeight = MAX<int>(1, font->getFontHeight());
	const int sidePad = 8;
	const int lineStep = align == Graphics::kTextAlignCenter ? 18 : 20;
	const int contentWidth = style == kMacInformWindow ? 370 : textWidth + 16;
	const int contentHeight = style == kMacInformWindow ? 72 : 4 + ((int)lines.size() + 1) * 18;
	Common::Rect contentRect;
	if (style == kMacInformWindow)
		contentRect = Common::Rect(56, 60, 56 + contentWidth, 60 + contentHeight);
	else
		contentRect = Common::Rect(centerX - contentWidth / 2, centerY - contentHeight / 2,
			centerX - contentWidth / 2 + contentWidth, centerY - contentHeight / 2 + contentHeight);

	Common::Rect bounds(8, 24, screenWidth - 8, screenHeight - 8);
	if (wm) {
		Graphics::MacWindowBorder border;
		border.setWindowManager(wm);
		border.setBorderType(Graphics::kWindowWindow);
		if (border.hasBorder(Graphics::kWindowBorderActive) && border.hasOffsets()) {
			const Graphics::BorderOffsets &offsets = border.getOffset();
			const int popupWidth = MAX<int>(border.getMinWidth(Graphics::kWindowBorderActive),
				contentWidth + offsets.left + offsets.right);
			const int popupHeight = MAX<int>(border.getMinHeight(Graphics::kWindowBorderActive),
				contentHeight + offsets.top + offsets.bottom);
			Common::Rect r(contentRect.left - offsets.left, contentRect.top - offsets.top,
				contentRect.left - offsets.left + popupWidth, contentRect.top - offsets.top + popupHeight);
			if (r.left < bounds.left)
				r.translate(bounds.left - r.left, 0);
			if (r.right > bounds.right)
				r.translate(bounds.right - r.right, 0);
			if (r.top < bounds.top)
				r.translate(0, bounds.top - r.top);
			if (r.bottom > bounds.bottom)
				r.translate(0, bounds.bottom - r.bottom);
			if (popupBounds)
				*popupBounds = r;
			if (measureOnly)
				return true;

			Graphics::ManagedSurface popup;
			popup.create(popupWidth, popupHeight, wm->_pixelformat);
			popup.fillRect(Common::Rect(0, 0, popupWidth, popupHeight), popup.format.ARGBToColor(0, 0, 0, 0));
			Common::Rect inner(offsets.left, offsets.top, popupWidth - offsets.right, popupHeight - offsets.bottom);
			inner.clip(Common::Rect(0, 0, popupWidth, popupHeight));
			if (!inner.isEmpty())
				popup.fillRect(inner, wm->_colorWhite);
			border.blitBorderInto(popup, Graphics::kWindowBorderActive);

			const int textX = inner.left + sidePad;
			const int textY = style == kMacInformWindow ?
				inner.top + (inner.height() - fontHeight) / 2 : inner.top + MAX<int>(0, 14 - fontHeight);
			const int textW = MAX<int>(1, inner.width() - sidePad * 2);
			for (uint i = 0; i < visibleLines; ++i)
				font->drawString(&popup, lines[i], textX, textY + (int)i * lineStep, textW, wm->_colorBlack, align);

			gfx->drawSurface(&popup.rawSurface(), r.left, r.top);
			gfx->copyToScreen();
			popup.free();
			return true;
		}
	}

	Common::Rect r = contentRect;
	if (r.left < bounds.left)
		r.translate(bounds.left - r.left, 0);
	if (r.right > bounds.right)
		r.translate(bounds.right - r.right, 0);
	if (r.top < bounds.top)
		r.translate(0, bounds.top - r.top);
	if (r.bottom > bounds.bottom)
		r.translate(0, bounds.bottom - r.bottom);
	if (popupBounds)
		*popupBounds = r;
	if (measureOnly)
		return true;

	const uint32 colBlack = macColor ? packRGB(0, 0, 0) : 0;
	const uint32 colWhite = macColor ? packRGB(255, 255, 255) : 15;
	const uint32 colShadow = macColor ? packRGB(96, 96, 96) : 0;

	Common::Rect shadow = r;
	shadow.translate(2, 2);
	gfx->fillRect(shadow, colShadow);
	gfx->fillRect(r, colWhite);
	gfx->drawRect(r, colBlack);
	Common::Rect inner = r;
	inner.grow(-2);
	if (!inner.isEmpty())
		gfx->drawRect(inner, colBlack);

	const int textLeft = r.left + sidePad;
	const int textRight = r.right - sidePad;
	const int textCenter = (textLeft + textRight) / 2;
	const int startY = style == kMacInformWindow ?
		r.top + (r.height() - fontHeight) / 2 : r.top + MAX<int>(0, 14 - fontHeight);
	for (uint i = 0; i < visibleLines; ++i) {
		const int y = startY + (int)i * lineStep;
		if (align == Graphics::kTextAlignCenter)
			gfx->drawString(font, lines[i], textCenter, y, colBlack, Graphics::kTextAlignCenter);
		else
			gfx->drawString(font, lines[i], textLeft, y, colBlack, Graphics::kTextAlignLeft);
	}

	gfx->copyToScreen();
	return true;
}

// Load a dashboard PICT resource from the Mac resource fork, returning a new
// RGB surface. The companion Color Colony resource fork contains the complete
// dashboard PICT set, so prefer it when available and fall back to the base app.
// Caller owns the returned surface. Returns nullptr on failure.
Graphics::Surface *ColonyEngine::loadPictSurface(int resID) {
	Common::SeekableReadStream *pictStream = nullptr;

	if (_colorResMan && _colorResMan->hasResFork())
		pictStream = _colorResMan->getResource(MKTAG('P', 'I', 'C', 'T'), (int16)resID);

	if (!pictStream && _resMan && (_resMan->isMacFile() || _resMan->hasResFork())) {
		pictStream = _resMan->getResource(MKTAG('P', 'I', 'C', 'T'), (int16)resID);
	}

	if (!pictStream) {
		warning("loadPictSurface(%d): PICT resource not found", resID);
		return nullptr;
	}

	::Image::PICTDecoder decoder;
	Graphics::Surface *result = nullptr;
	if (decoder.loadStream(*pictStream)) {
		const Graphics::Surface *src = decoder.getSurface();
		if (src) {
			// Convert to a persistent RGB surface (decoder surface is transient)
			// Detect 1-bit B&W PICTs where ScummVM's PICTDecoder inverts
			// the Mac QuickDraw convention. In QuickDraw, 1-bit bitmaps
			// use bit 0 = BackColor (white) and bit 1 = ForeColor (black).
			// The PICTDecoder maps index 0 → black instead of white.
			// We detect this by checking for CLUT8 with a tiny palette
			// (0-2 entries, typical of 1-bit PICTs) and invert.
			bool invert1bit = false;
			if (src->format == Graphics::PixelFormat::createFormatCLUT8()) {
				const Graphics::Palette &checkPal = decoder.getPalette();
				invert1bit = ((int)checkPal.size() <= 2);
			}

			result = new Graphics::Surface();
			result->create(src->w, src->h, _gfx->getPixelFormat());
			for (int y = 0; y < src->h; y++) {
				for (int x = 0; x < src->w; x++) {
					byte r, g, b;
					if (src->format == Graphics::PixelFormat::createFormatCLUT8()) {
						byte idx = *((const byte *)src->getBasePtr(x, y));
						if (invert1bit) {
							// QuickDraw 1-bit: index 0 = white, index 1 = black
							byte lum = (idx == 0) ? 255 : 0;
							r = g = b = lum;
						} else {
							const Graphics::Palette &pal = decoder.getPalette();
							if (idx < (int)pal.size()) {
								pal.get(idx, r, g, b);
							} else {
								r = g = b = 0;
							}
						}
					} else {
						uint32 pixel = src->getPixel(x, y);
						src->format.colorToRGB(pixel, r, g, b);
					}
					result->setPixel(x, y, result->format.ARGBToColor(255, r, g, b));
				}
			}
			warning("loadPictSurface(%d): %dx%d invert1bit=%d", resID, result->w, result->h, invert1bit ? 1 : 0);
		}
	}
	delete pictStream;
	return result;
}

// Draw a PICT surface at a specific destination position. The surface was
// created by loadPictSurface() in the exact ARGB layout the renderer's
// drawSurface() consumes, so this is a single textured-quad blit.
void ColonyEngine::drawPictAt(Graphics::Surface *surf, int destX, int destY) {
	if (!surf)
		return;
	_gfx->drawSurface(surf, destX, destY);
}

void ColonyEngine::updateViewportLayout() {
	auto makeSafeRect = [](int left, int top, int right, int bottom) {
		if (right < left)
			right = left;
		if (bottom < top)
			bottom = top;
		return Common::Rect(left, top, right, bottom);
	};

	const bool isMac = isMacRenderMode();

	// Original IBM_INIT.C: pix_per_Qinch = pixResX/4, pixResY/4
	// MetaWINDOW EGA 640x350: pixResX=96, pixResY=72 → pQx=24, pQy=18
	_pQx = 24;
	_pQy = 18;

	int dashWidth = 0;
	if (_showDashBoard) {
		if (isMac)
			dashWidth = MIN(96, _width / 2);
		else
			dashWidth = 4 * _pQx + 2; // DASHBOAR.C: DashBoard.right = 4*pix_per_Qinch_x+2
		if (_width - dashWidth < 160)
			dashWidth = 0;
	}

	const int menuTop = _menuBarHeight; // 0 for DOS/EGA, 20 for Mac

	// DOS IBM_INIT.C: screenR.left = sR.left + 4*pix_per_Qinch_x + 4 (2px gap)
	// Mac inits.c: screenR.left=96, screenR.bottom=rScreen.bottom-8 (8px bottom margin)
	const int viewportLeft = isMac ? dashWidth : (dashWidth > 0 ? 4 * _pQx + 4 : 0);
	const int viewportBottom = isMac ? (_height - 8) : _height;
	_screenR = makeSafeRect(viewportLeft, menuTop, _width, viewportBottom);
	_clip = _screenR;
	_centerX = (_screenR.left + _screenR.right) >> 1;
	_centerY = (_screenR.top + _screenR.bottom) >> 1;

	_dashBoardRect = makeSafeRect(0, menuTop, dashWidth, _height);
	if (dashWidth == 0) {
		_compassRect = Common::Rect(0, 0, 0, 0);
		_headsUpRect = Common::Rect(0, 0, 0, 0);
		_powerRect = Common::Rect(0, 0, 0, 0);
		return;
	}

	const int pad = 2;

	if (isMac) {
		// Original Mac layout from inits.c/compass.c/power.c:
		// screenR.left = 96  sidebar is 96px wide.
		// Two floating windows over gray desktop.
		// moveWindow: compRect = (0,0, 2*CCENTER, 3*CCENTER) = (0,0, 70, 105)
		//   floorRect (minimap) = (8,8)-(62,62)  54x54 inside moveWindow
		//   compass dish below at (19,66)-(51,98), needle center at (35,82)
		// infoWindow: original WIND 10930 rect (9,26)-(79,189).
		const int CCENTER = 35;
		auto loadWindowRect = [this, &makeSafeRect](int resID, const Common::Rect &fallback) {
			Common::SeekableReadStream *windStream = nullptr;
			if (_resMan && (_resMan->isMacFile() || _resMan->hasResFork()))
				windStream = _resMan->getResource(MKTAG('W', 'I', 'N', 'D'), (int16)resID);
			if (!windStream && _colorResMan && _colorResMan->hasResFork())
				windStream = _colorResMan->getResource(MKTAG('W', 'I', 'N', 'D'), (int16)resID);

			if (!windStream)
				return fallback;

			Common::Rect r = fallback;
			if (windStream->size() >= 8) {
				const int top = windStream->readSint16BE();
				const int left = windStream->readSint16BE();
				const int bottom = windStream->readSint16BE();
				const int right = windStream->readSint16BE();
				r = makeSafeRect(left, top, right, bottom);
			}
			delete windStream;
			return r;
		};

		const Common::Rect infoWindow = loadWindowRect(10930, Common::Rect(9, 26, 79, 189));

		// Load PICT surfaces (cached after first load)
		if (!_pictCompass)
			_pictCompass = loadPictSurface(-32757);

		// Keep the ScummVM dashboard's bottom moveWindow placement. The original
		// Mac window resource is for a compact 512x342 desktop and should not
		// move this panel upward on our larger Mac render surface.
		const int moveW = 2 * CCENTER; // 70
		const int moveH = 3 * CCENTER; // 105
		const int infoW = infoWindow.width();
		const int infoH = infoWindow.height();

		const int centerX = dashWidth / 2;

		// Position moveWindow at the bottom of the sidebar.
		const int moveLeft = MAX(0, centerX - moveW / 2);
		const int moveTop = _height - pad - moveH;

		// _headsUpRect = floorRect (8,8)-(62,62) relative to moveWindow
		// This is the minimap clipping area  must NOT overlap compass dish
		_headsUpRect = makeSafeRect(moveLeft + 8, moveTop + 8,
			moveLeft + 2 * CCENTER - 8, moveTop + 2 * CCENTER - 8);

		// _compassRect = entire moveWindow (used for compass dish drawing)
		_compassRect = makeSafeRect(moveLeft, moveTop, moveLeft + moveW, moveTop + moveH);

		int infoLeft = infoWindow.left;
		int infoTop = infoWindow.top;
		if (infoLeft + infoW > dashWidth)
			infoLeft = MAX(0, dashWidth - infoW);
		if (infoTop + infoH > _height)
			infoTop = MAX(menuTop, _height - pad - infoH);
		_powerRect = makeSafeRect(infoLeft, infoTop, infoLeft + infoW, infoTop + infoH);
	} else {
		// DASHBOAR.C RCompass(): compOval before shrink
		// compOval.bottom = r->bottom - (pQy >> 2)
		// compOval.top = r->bottom - 4*pQy
		// compOval.left = 2, compOval.right = 4*pQx
		// Then shrink by 2px each side for EraseOval
		const int compBottom = _height - (_pQy >> 2) - 2;  // after shrink
		const int compTop = _height - 4 * _pQy + 2;        // after shrink
		const int compLeft = 2 + 2;                          // after shrink
		const int compRight = 4 * _pQx - 2;                  // after shrink
		_compassRect = makeSafeRect(compLeft, compTop, compRight, compBottom);

		// DASHBOAR.C RHeadsUp(): floorRect uses compOval.top (after shrink)
		// floorRect.bottom = (compOval.top - 4) - (pQy >> 2)
		// floorRect.top = (compOval.top - 4) - 4*pQy
		// floorRect.left = 2, floorRect.right = r->right - 2
		const int floorBottom = (compTop - 4) - (_pQy >> 2);
		const int floorTop = (compTop - 4) - 4 * _pQy;
		_headsUpRect = makeSafeRect(2, MAX(0, floorTop), dashWidth - 2, MAX(0, floorBottom));

		// DASHBOAR.C RPower(): powerRect layout
		// wd = r->right - r->left = dashWidth
		// twd = wd/3; twd--; twd>>=1; twd<<=1 (round down to even)
		// powerWidth = twd; twd *= 3; l = (wd - twd) >> 1
		int twd = dashWidth / 3;
		twd--;
		twd >>= 1;
		twd <<= 1;
		_powerWidth = twd;
		const int totalBarWidth = twd * 3;
		const int powerLeft = (dashWidth - totalBarWidth) >> 1;

		// powerRect.top = r->top + 8
		// powerRect.bottom = r->bottom - 2*(4*pQy + 8)
		const int pTop = 8;
		const int pBottom = _height - 2 * (4 * _pQy + 8);
		_powerHeight = (pBottom - pTop) / 32;
		_powerHeight = MIN(_powerHeight, 5);
		const int pBottomAdj = pTop + _powerHeight * 32;
		_powerRect = makeSafeRect(powerLeft, pTop, powerLeft + totalBarWidth, pBottomAdj);
	}
}

// DASHBOAR.C qlog(): bit-length of x (equivalent to floor(log2(x))+1)
int qlog(int32 x) {
	int i = 0;
	while (x > 0) {
		x >>= 1;
		i++;
	}
	return i;
}

// DASHBOAR.C DrawBarGraph(): draw a single power bar column
void ColonyEngine::drawDOSBarGraph(int x, int y, int height) {
	int color;
	if (height <= 3)
		color = 4; // vRED
	else
		color = 1; // vBLUE

	for (int i = 0; i < height; i++) {
		for (int j = 0; j < _powerHeight - 1; j++) {
			int h = y - (2 + i * _powerHeight + j);
			if (h < _powerRect.top)
				return;
			// First line of each segment is black (separator), rest is color
			_gfx->drawLine(x + 2, h, x + _powerWidth - 2, h, (j == 0) ? 0 : color);
		}
	}
}

// DASHBOAR.C SetPower() display update: recompute epower[] from Me.power[]
void ColonyEngine::updateDOSPowerBars() {
	for (int i = 0; i < 3; i++)
		_epower[i] = qlog(_me.power[i]);
}

void ColonyEngine::drawDashboardStep1() {
	if (_dashBoardRect.width() <= 0 || _dashBoardRect.height() <= 0)
		return;

	const bool isMac = isMacRenderMode();

	if (isMac) {
		drawDashboardMac();
		return;
	}

	// --- DOS/EGA path ---
	// Matches original DASHBOAR.C DrawDashBoard() → RConsole + RCompass + RHeadsUp + RPower

	// DrawDashBoard(): separator line at screenR.left-1 in vBLACK
	if (_screenR.left > 0)
		_gfx->drawLine(_screenR.left - 1, _screenR.top, _screenR.left - 1, _screenR.bottom - 1, 0);

	// RConsole(): fill dashboard with pattern, frame in vBLUE
	// FillRect(r, 3) with BackColor(vWHITE) = dither pattern using black+white
	_gfx->fillDitherRect(_dashBoardRect, 0, 7);
	_gfx->drawRect(_dashBoardRect, 1); // vBLUE frame

	// RCompass(): draw compass oval
	// _compassRect stores the post-shrink compOval (inner erasable area)
	if (_compassRect.width() > 2 && _compassRect.height() > 2) {
		// Original DOS draws a solid black outer oval, shrinks the rect by 2px on
		// each side, then erases the inner oval to white, leaving a black annulus.
		const int cx = (_compassRect.left + _compassRect.right) >> 1;
		const int cy = (_compassRect.top + _compassRect.bottom) >> 1;
		const int outerRx = (_compassRect.width() + 4) >> 1;
		const int outerRy = (_compassRect.height() + 4) >> 1;
		const int innerRx = _compassRect.width() >> 1;
		const int innerRy = _compassRect.height() >> 1;

		_gfx->fillEllipse(cx, cy, outerRx, outerRy, 0);
		_gfx->fillEllipse(cx, cy, innerRx, innerRy, 15);

		// In the current ScummVM colony controls, the rendered camera follows
		// _me.look. Using _me.ang here leaves the DOS compass static under
		// mouse/camera rotation even though the scene is turning.
		const int ex = cx + ((_cost[_me.look] * _compassRect.width()) >> 8);
		const int ey = cy - ((_sint[_me.look] * _compassRect.height()) >> 8);
		_gfx->drawLine(cx, cy, ex, ey, 0); // vBLACK needle
	}

	// RHeadsUp(): minimap
	if (_headsUpRect.width() > 2 && _headsUpRect.height() > 2) {
		_gfx->fillRect(_headsUpRect, 15); // EraseRect (vINTWHITE)
		_gfx->drawRect(_headsUpRect, 0);  // FrameRect (vBLACK)
		drawMiniMap(0);
	}

	// RPower(): power bars (only when armored or armed)
	if (_powerRect.width() > 2 && _powerRect.height() > 2 && (_armor > 0 || _weapons > 0)) {
		_gfx->fillRect(_powerRect, 15); // EraseRect (vINTWHITE)
		_gfx->drawRect(_powerRect, 0);  // FrameRect (vBLACK)

		// Vertical dividers between 3 columns
		const int pl = _powerRect.left;
		_gfx->drawLine(pl + _powerWidth, _powerRect.bottom - 1, pl + _powerWidth, _powerRect.top, 0);
		_gfx->drawLine(pl + _powerWidth * 2, _powerRect.bottom - 1, pl + _powerWidth * 2, _powerRect.top, 0);

		// Horizontal divider above symbol area
		_gfx->drawLine(pl, _powerRect.bottom - _powerWidth - 1, _powerRect.right - 1, _powerRect.bottom - _powerWidth - 1, 0);

		// Symbol 1: triangle (weapon power)
		_gfx->drawLine(pl + 2, _powerRect.bottom - 2, pl + _powerWidth - 2, _powerRect.bottom - 2, 0);
		_gfx->drawLine(pl + _powerWidth - 2, _powerRect.bottom - 2, pl + (_powerWidth >> 1), _powerRect.bottom - (_powerWidth - 2), 0);
		_gfx->drawLine(pl + (_powerWidth >> 1), _powerRect.bottom - (_powerWidth - 2), pl + 2, _powerRect.bottom - 2, 0);

		// Symbol 2: diamond (life power)
		const int d2l = pl + _powerWidth;
		_gfx->drawLine(d2l + 1, _powerRect.bottom - (_powerWidth >> 1), d2l + (_powerWidth >> 1), _powerRect.bottom - (_powerWidth - 1), 0);
		_gfx->drawLine(d2l + (_powerWidth >> 1), _powerRect.bottom - (_powerWidth - 1), d2l + _powerWidth - 1, _powerRect.bottom - (_powerWidth >> 1), 0);
		_gfx->drawLine(d2l + _powerWidth - 1, _powerRect.bottom - (_powerWidth >> 1), d2l + (_powerWidth >> 1), _powerRect.bottom - 1, 0);
		_gfx->drawLine(d2l + (_powerWidth >> 1), _powerRect.bottom - 1, d2l + 1, _powerRect.bottom - (_powerWidth >> 1), 0);

		// Symbol 3: inverted triangle (shield power)
		const int d3l = pl + 2 * _powerWidth;
		_gfx->drawLine(d3l + 2, _powerRect.bottom - (_powerWidth - 2), d3l + _powerWidth - 2, _powerRect.bottom - (_powerWidth - 2), 0);
		_gfx->drawLine(d3l + _powerWidth - 2, _powerRect.bottom - (_powerWidth - 2), d3l + (_powerWidth >> 1), _powerRect.bottom - 2, 0);
		_gfx->drawLine(d3l + (_powerWidth >> 1), _powerRect.bottom - 2, d3l + 2, _powerRect.bottom - (_powerWidth - 2), 0);

		// Draw power bar graphs
		drawDOSBarGraph(pl, _powerRect.bottom - (_powerWidth + 1), _epower[0]);
		drawDOSBarGraph(pl + _powerWidth, _powerRect.bottom - (_powerWidth + 1), _epower[1]);
		drawDOSBarGraph(pl + _powerWidth * 2, _powerRect.bottom - (_powerWidth + 1), _epower[2]);
	}
}

void ColonyEngine::drawMacNoArmorPanel() {
	const int width = _powerRect.width();
	const int height = _powerRect.height();
	const uint32 black = _wm->_colorBlack;
	const uint32 white = _wm->_colorWhite;

	if (!_pictPowerNoArmor || _pictPowerNoArmor->w != width || _pictPowerNoArmor->h != height) {
		Graphics::ManagedSurface panel(width, height, _gfx->getPixelFormat());
		const Common::Rect bounds(width, height);
		Common::Rect inner = bounds;
		inner.grow(-8);
		panel.fillRect(bounds, white);

		// Original B&W power.c DrawInfo(): gray inset with four patterned bevels.
		Graphics::Primitives &primitives = _wm->getDrawPrimitives();
		Graphics::MacPlotData plot(&panel, nullptr, &_wm->getPatterns(),
			Graphics::kPatternCheckers, 0, 0, Common::Point(1, 1), white);
		primitives.drawFilledRect(inner, black, &plot);

		const int x[4][4] = {
			{ inner.left, inner.right, bounds.right, bounds.left },
			{ inner.left, inner.left, bounds.left, bounds.left },
			{ inner.left, bounds.left, bounds.right, inner.right },
			{ inner.right, inner.right, bounds.right, bounds.right }
		};
		const int y[4][4] = {
			{ inner.top, inner.top, bounds.top, bounds.top },
			{ inner.top, inner.bottom, bounds.bottom, bounds.top },
			{ inner.bottom, bounds.bottom, bounds.bottom, inner.bottom },
			{ inner.bottom, inner.top, bounds.top, bounds.bottom }
		};
		for (int side = 0; side < 4; side++) {
			plot.fillType = side < 2 ? Graphics::kPatternLightGray : Graphics::kPatternDarkGray;
			primitives.drawPolygonScan(x[side], y[side], 4, bounds, black, &plot);
			plot.fillType = Graphics::kPatternSolid;
			for (int edge = 0; edge < 4; edge++) {
				const int next = (edge + 1) % 4;
				primitives.drawLine(x[side][edge], y[side][edge], x[side][next], y[side][next], black, &plot);
			}
		}

		if (!_pictPowerNoArmor)
			_pictPowerNoArmor = new Graphics::Surface();
		_pictPowerNoArmor->copyFrom(panel.rawSurface());
	}

	_gfx->drawSurface(_pictPowerNoArmor, _powerRect.left, _powerRect.top);
	_gfx->fillRect(Common::Rect(_powerRect.left - 1, _powerRect.top - 1, _powerRect.right + 1, _powerRect.top), black);
	_gfx->fillRect(Common::Rect(_powerRect.left - 1, _powerRect.top, _powerRect.left, _powerRect.bottom), black);
}

void ColonyEngine::drawDashboardMac() {
	const bool macColor = isMacColorMode();
	const uint32 colBlack = packRGB(0, 0, 0);
	const uint32 colWhite = packRGB(255, 255, 255);
	const uint32 colWinBg = macColor ? packMacColor(_macColors[7].bg) : colWhite;
	// power.c: ForeColor(blueColor)  on 1-bit display, blue maps to black
	const uint32 colBlue = macColor ? packRGB(0, 0, 255) : colBlack;

	// Dashboard background  Mac desktop dither pattern (classic 50% gray checkerboard).
	// Original Mac desktop: alternating black/white pixels between floating windows.
	_gfx->fillDitherRect(_dashBoardRect, colBlack, colWhite);

	// Viewport separator
	if (_screenR.left > 0)
		_gfx->drawLine(_screenR.left - 1, _screenR.top, _screenR.left - 1, _screenR.bottom - 1, colBlack);

	// ===== Power panel (infoWindow) =====
	// power.c DrawInfo(): FillRect(&clr,white) → DrawPicture(PICT) → ForeColor(blue) → bars
	// armor && !trouble → PICT -32755; armor && trouble → PICT -32760;
	// Without armor, B&W draws patterns; color uses PICT -32761.
	if (_powerRect.width() > 4 && _powerRect.height() > 4) {
		// power.c: FillRect(&clr, white)  white background under PICT
		_gfx->fillRect(_powerRect, colWhite);

		// power.c DrawInfo(): epower[i] = qlog(Me.power[i]) — player suit power, NOT corepower.
		const int ePower[3] = { qlog(_me.power[0]), qlog(_me.power[1]), qlog(_me.power[2]) };
		const bool trouble = (ePower[1] < 6);
		int wantPictID;
		if (_armor > 0)
			wantPictID = trouble ? -32760 : -32755;
		else
			wantPictID = macColor ? -32761 : 0;

		// Reload PICT if state changed (fall back to -32755 only when armored)
		if (_pictPowerID != wantPictID) {
			if (_pictPower) {
				_pictPower->free();
				delete _pictPower;
				_pictPower = nullptr;
			}
			_pictPower = wantPictID ? loadPictSurface(wantPictID) : nullptr;
			if (!_pictPower && _armor > 0 && wantPictID != -32755)
				_pictPower = loadPictSurface(-32755);
			_pictPowerID = wantPictID;
		}

		// power.c: SetRect(&info, -2, -2, xSize-2, ySize-2); DrawPicture(inf, &info)
		// — art pixel (2,2) sits at the window origin, so color blits at -2.
		// The B&W path keeps its screenshot-calibrated +1 offset.
		if (!macColor && !_armor) {
			drawMacNoArmorPanel();
		} else if (_pictPower) {
			if (macColor)
				drawPictAt(_pictPower, _powerRect.left - 2, _powerRect.top - 2);
			else
				drawPictAt(_pictPower, _powerRect.left + 1, _powerRect.top + 1);
		}

		if (!macColor) {
			// Match the B&W Window Manager shadow as pixels. The shadow is
			// staggered over the checkerboard desktop; a solid rect is too wide.
			_gfx->fillRect(Common::Rect(_powerRect.right, _powerRect.top - 1,
				_powerRect.right + 1, _powerRect.bottom + 3), colBlack);
			_gfx->fillRect(Common::Rect(_powerRect.right + 1, _powerRect.top,
				_powerRect.right + 2, _powerRect.bottom + 4), colBlack);
			_gfx->fillRect(Common::Rect(_powerRect.right + 2, _powerRect.top - 1,
				_powerRect.right + 3, _powerRect.top), colBlack);
			_gfx->fillRect(Common::Rect(_powerRect.right + 2, _powerRect.top + 1,
				_powerRect.right + 3, _powerRect.bottom + 3), colBlack);
			_gfx->fillRect(Common::Rect(_powerRect.left - 2, _powerRect.bottom,
				_powerRect.right + 3, _powerRect.bottom + 1), colBlack);
			_gfx->fillRect(Common::Rect(_powerRect.left + 1, _powerRect.bottom + 1,
				_powerRect.right + 4, _powerRect.bottom + 2), colBlack);
			_gfx->fillRect(Common::Rect(_powerRect.left, _powerRect.bottom + 2,
				_powerRect.right + 3, _powerRect.bottom + 3), colBlack);
		}

		// Blue bars only when armored (power.c: if(armor) { ... ForeColor(blueColor) ... })
		if (_armor > 0 && _pictPower) {
			// power.c draws the bars with QuickDraw MoveTo/LineTo after shifting
			// the PICT rect. GL line rasterization does not cover the same pixels,
			// so draw the observed bar strips explicitly.
			if (macColor) {
				// Color power.c DrawInfo(): lft = 3 + info.left + i*23 with the
				// shifted info rect's local origin at engine x = _powerRect.left
				// (PICT blitted at -2); strips MoveTo(lft+1)..LineTo(lft+16) = 16px.
				const int infoLeft = _powerRect.left;
				const int bot = _powerRect.bottom - 30; // power.c: bot = info.bottom - 27

				for (int i = 0; i < 3; i++) {
					const int lft = 3 + infoLeft + i * 23;
					for (int j = 0; j < ePower[i] && j < 20; j++) {
						const int ln = bot - 3 * j;
						if (ln <= _powerRect.top)
							break;
						_gfx->fillRect(Common::Rect(lft + 1, ln - 1, lft + 17, ln + 1), colBlue);
					}
				}
			} else {
				// The B&W art uses other sizes than the color source. Reference B&W
				// frame: columns start at x 10, 33, 56; bars are inset by 2 pixels
				// on each side: x 12..29, 35..52, 58..75 (18px wide).
				const int infoLeft = _powerRect.left - 1;
				const int bot = _powerRect.bottom - 27; // power.c: bot = info.bottom - 27

				for (int i = 0; i < 3; i++) {
					const int lft = 3 + infoLeft + i * 23;
					for (int j = 0; j < ePower[i] && j < 20; j++) {
						const int ln = bot - 3 * j;
						if (ln <= _powerRect.top)
							break;
						_gfx->fillRect(Common::Rect(lft + 1, ln - 1, lft + 19, ln + 1), colBlue);
					}
				}
			}
		}
	}

	// ===== Compass + Floor map (moveWindow) =====
	// compass.c DrawCompass(): All coordinates relative to moveWindow origin.
	// compRect = (0,0, 2*CCENTER, 3*CCENTER) = (0,0, 70, 105)
	// CCENTER = 35
	if (_compassRect.width() > 4 && _compassRect.height() > 4) {
		const int ox = _compassRect.left; // moveWindow origin X
		const int oy = _compassRect.top;  // moveWindow origin Y

		// compass.c: SetRect(&compRect, -2, -2, xSize-2, ySize-2); DrawPicture(comp, &compRect)
		if (_pictCompass)
			drawPictAt(_pictCompass, ox - 2, oy - 2);
		else
			_gfx->fillRect(_compassRect, colWinBg);

		// Floor map (compass.c lines 72-213):
		// floorRect = (8,8)-(62,62)  clipped to _headsUpRect
		// Eye icon at center (CCENTER,CCENTER) = (35,35)
		drawMiniMap(colBlack);

		// Eye icon (compass.c lines 84-88)
		// FrameOval (CCENTER-10, CCENTER-5)-(CCENTER+10, CCENTER+5) = (25,30)-(45,40)
		// FillOval (CCENTER-5, CCENTER-5)-(CCENTER+5, CCENTER+5) = (30,30)-(40,40)
		_gfx->drawEllipse(ox + 35, oy + 35, 10, 5, colBlack);
		_gfx->fillEllipse(ox + 35, oy + 35, 5, 5, colBlack);

		// Compass dish (compass.c lines 59-70):
		// FillOval (CCENTER-16, 2*CCENTER-4)-(CCENTER+16, 2*CCENTER+28) = (19,66)-(51,98)
		// Needle center at (CCENTER, 2*CCENTER+12) = (35, 82)
		const int dishCX = ox + 35;
		const int dishCY = oy + 82;
		_gfx->fillEllipse(dishCX, dishCY, 16, 16, colBlack);

		// Needle: LineTo(CCENTER+(cost[ang]>>3), (2*CCENTER+12)-(sint[ang]>>3))
		const int ex = dishCX + (_cost[_me.look] >> 3);
		const int ey = dishCY - (_sint[_me.look] >> 3);
		_gfx->drawLine(dishCX, dishCY, ex, ey, colWhite);
	}
}

void ColonyEngine::drawMiniMapMarker(int x, int y, int halfSize, uint32 color, bool isMac, const Common::Rect *clip) {
	const Common::Rect &cr = clip ? *clip : _headsUpRect;
	if (x < cr.left + 1 || x >= cr.right - 1 ||
		y < cr.top + 1 || y >= cr.bottom - 1)
		return;
	if (isMac) {
		_gfx->drawEllipse(x, y, halfSize, halfSize, color);
	} else {
		const int l = MAX<int>(cr.left + 1, x - halfSize);
		const int t = MAX<int>(cr.top + 1, y - halfSize);
		const int r = MIN<int>(cr.right - 1, x + halfSize + 1);
		const int b = MIN<int>(cr.bottom - 1, y + halfSize + 1);
		if (l >= r || t >= b)
			return;
		_gfx->drawRect(Common::Rect(l, t, r, b), color);
	}
}

bool ColonyEngine::hasRobotAt(int x, int y) const {
	if (x < 0 || x >= 32 || y < 0 || y >= 32)
		return false;
	return _robotArray[x][y] != 0;
}

bool ColonyEngine::hasFoodAt(int x, int y) const {
	const int kFWALLType = 48;
	if (x < 0 || x >= 32 || y < 0 || y >= 32)
		return false;
	const uint8 num = _foodArray[x][y];
	if (num == 0)
		return false;
	if (num <= _objects.size())
		return _objects[num - 1].type < kFWALLType;
	return true;
}

// Draws the mini floor map into _headsUpRect (shared by Mac and DOS paths)
void ColonyEngine::drawMiniMap(uint32 lineColor) {
	if (_gameMode != kModeColony)
		return;
	if (_me.xindex < 0 || _me.xindex >= 32 || _me.yindex < 0 || _me.yindex >= 32)
		return;

	const Common::Rect miniMapClip(_headsUpRect.left + 1, _headsUpRect.top + 1, _headsUpRect.right - 1, _headsUpRect.bottom - 1);
	auto drawMiniMapLine = [&](int x1, int y1, int x2, int y2, uint32 color) {
		if (clipLineToRect(x1, y1, x2, y2, miniMapClip))
			_gfx->drawLine(x1, y1, x2, y2, color);
	};

	const bool isMac = isMacRenderMode();

	int lExt, sExt, xloc, yloc, ccenterx, ccentery;
	if (isMac) {
		// compass.c: CSIZE=64, CCENTER=35
		// xloc = ((Me.xindex << 8) - Me.xloc) >> 2
		// Center at (CCENTER, CCENTER) relative to moveWindow
		lExt = 64; // CSIZE
		sExt = 32; // CSIZE/2
		xloc = ((_me.xindex << 8) - _me.xloc) >> 2;
		yloc = ((_me.yindex << 8) - _me.yloc) >> 2;
		ccenterx = _compassRect.left + 35; // CCENTER in screen coords
		ccentery = _compassRect.top + 35;
	} else {
		const int lExtBase = _dashBoardRect.width() >> 1;
		lExt = lExtBase + (lExtBase >> 1);
		if (lExt & 1)
			lExt--;
		sExt = lExt >> 1;
		xloc = (lExt * ((_me.xindex << 8) - _me.xloc)) >> 8;
		yloc = (lExt * ((_me.yindex << 8) - _me.yloc)) >> 8;
		ccenterx = (_headsUpRect.left + _headsUpRect.right) >> 1;
		ccentery = (_headsUpRect.top + _headsUpRect.bottom) >> 1;
	}
	const uint8 mapAngle = _me.look;
	const int tsin = _sint[mapAngle];
	const int tcos = _cost[mapAngle];

	int xcorner[6];
	int ycorner[6];
	xcorner[0] = ccenterx + (((int32)xloc * tsin - (int32)yloc * tcos) >> 8);
	ycorner[0] = ccentery - (((int32)yloc * tsin + (int32)xloc * tcos) >> 8);
	xcorner[1] = ccenterx + (((int32)(xloc + lExt) * tsin - (int32)yloc * tcos) >> 8);
	ycorner[1] = ccentery - (((int32)yloc * tsin + (int32)(xloc + lExt) * tcos) >> 8);
	xcorner[2] = ccenterx + (((int32)(xloc + lExt) * tsin - (int32)(yloc + lExt) * tcos) >> 8);
	ycorner[2] = ccentery - (((int32)(yloc + lExt) * tsin + (int32)(xloc + lExt) * tcos) >> 8);
	xcorner[3] = ccenterx + (((int32)xloc * tsin - (int32)(yloc + lExt) * tcos) >> 8);
	ycorner[3] = ccentery - (((int32)(yloc + lExt) * tsin + (int32)xloc * tcos) >> 8);
	xcorner[4] = ccenterx + (((int32)(xloc + sExt) * tsin - (int32)(yloc + sExt) * tcos) >> 8);
	ycorner[4] = ccentery - (((int32)(yloc + sExt) * tsin + (int32)(xloc + sExt) * tcos) >> 8);
	xcorner[5] = ccenterx + (((int32)(xloc + sExt) * tsin - (int32)yloc * tcos) >> 8);
	ycorner[5] = ccentery - (((int32)yloc * tsin + (int32)(xloc + sExt) * tcos) >> 8);

	const int dx = xcorner[1] - xcorner[0];
	const int dy = ycorner[0] - ycorner[1];
	drawMiniMapLine(xcorner[0] - dx, ycorner[0] + dy, xcorner[1] + dx, ycorner[1] - dy, lineColor);
	drawMiniMapLine(xcorner[1] + dy, ycorner[1] + dx, xcorner[2] - dy, ycorner[2] - dx, lineColor);
	drawMiniMapLine(xcorner[2] + dx, ycorner[2] - dy, xcorner[3] - dx, ycorner[3] + dy, lineColor);
	drawMiniMapLine(xcorner[3] - dy, ycorner[3] - dx, xcorner[0] + dy, ycorner[0] + dx, lineColor);

	// compass.c: food markers use FrameOval ±3px, robot markers ±5px.
	const int foodR = isMac ? 3 : 1;
	const int robotR = isMac ? 5 : 2;

	if (hasFoodAt(_me.xindex, _me.yindex))
		drawMiniMapMarker(xcorner[4], ycorner[4], foodR, lineColor, isMac);

	if (_me.yindex > 0 && !(_wall[_me.xindex][_me.yindex] & 0x01)) {
		if (hasFoodAt(_me.xindex, _me.yindex - 1))
			drawMiniMapMarker(xcorner[4] + dy, ycorner[4] + dx, foodR, lineColor, isMac);
		if (hasRobotAt(_me.xindex, _me.yindex - 1))
			drawMiniMapMarker(xcorner[4] + dy, ycorner[4] + dx, robotR, lineColor, isMac);
	}
	if (_me.xindex > 0 && !(_wall[_me.xindex][_me.yindex] & 0x02)) {
		if (hasFoodAt(_me.xindex - 1, _me.yindex))
			drawMiniMapMarker(xcorner[4] - dx, ycorner[4] + dy, foodR, lineColor, isMac);
		if (hasRobotAt(_me.xindex - 1, _me.yindex))
			drawMiniMapMarker(xcorner[4] - dx, ycorner[4] + dy, robotR, lineColor, isMac);
	}
	if (_me.yindex < 30 && !(_wall[_me.xindex][_me.yindex + 1] & 0x01)) {
		if (hasFoodAt(_me.xindex, _me.yindex + 1))
			drawMiniMapMarker(xcorner[4] - dy, ycorner[4] - dx, foodR, lineColor, isMac);
		if (hasRobotAt(_me.xindex, _me.yindex + 1))
			drawMiniMapMarker(xcorner[4] - dy, ycorner[4] - dx, robotR, lineColor, isMac);
	}
	if (_me.xindex < 30 && !(_wall[_me.xindex + 1][_me.yindex] & 0x02)) {
		if (hasFoodAt(_me.xindex + 1, _me.yindex))
			drawMiniMapMarker(xcorner[4] + dx, ycorner[4] - dy, foodR, lineColor, isMac);
		if (hasRobotAt(_me.xindex + 1, _me.yindex))
			drawMiniMapMarker(xcorner[4] + dx, ycorner[4] - dy, robotR, lineColor, isMac);
	}

	// DASHBOAR.C DrawHeadsUp(): player eye icon at minimap center
	// Outer oval: FrameOval ±(pQx/2, pQy/4) = ±(12, 4) for EGA
	// Inner oval (pupil): FillOval ±(pQx/4, pQy/4) = ±(6, 4) for EGA
	if (!isMac) {
		const int px = _pQx >> 1;  // 12
		const int py = _pQy >> 2;  // 4
		_gfx->drawEllipse(ccenterx, ccentery, px, py, lineColor);
		const int px2 = _pQx >> 2; // 6
		_gfx->fillEllipse(ccenterx, ccentery, px2, py, lineColor);
	}
}

void ColonyEngine::markVisited() {
	if (_level < 1 || _level > 8)
		return;
	const int lv = _level - 1;
	const int cx = _me.xindex;
	const int cy = _me.yindex;
	if (cx < 0 || cx >= 32 || cy < 0 || cy >= 32)
		return;

	// Always mark the player's own cell
	_visited[lv][cx][cy] = true;

	// Check cardinal neighbors: blocked by wall bit OR door/airlock feature
	bool canN = false, canS = false, canE = false, canW = false;

	// North: wall at south edge of cell (cx, cy+1)
	if (cy + 1 < 32) {
		canN = !(_wall[cx][cy + 1] & 0x01);
		if (canN && cx < 31 && cy < 31 &&
			(_mapData[cx][cy][kDirNorth][0] == kWallFeatureDoor || _mapData[cx][cy][kDirNorth][0] == kWallFeatureAirlock))
			canN = false;
	}
	// South: wall at south edge of cell (cx, cy)
	if (cy - 1 >= 0) {
		canS = !(_wall[cx][cy] & 0x01);
		if (canS && cx < 31 && cy < 31 &&
			(_mapData[cx][cy][kDirSouth][0] == kWallFeatureDoor || _mapData[cx][cy][kDirSouth][0] == kWallFeatureAirlock))
			canS = false;
	}
	// East: wall at west edge of cell (cx+1, cy)
	if (cx + 1 < 32) {
		canE = !(_wall[cx + 1][cy] & 0x02);
		if (canE && cx < 31 && cy < 31 &&
			(_mapData[cx][cy][kDirEast][0] == kWallFeatureDoor || _mapData[cx][cy][kDirEast][0] == kWallFeatureAirlock))
			canE = false;
	}
	// West: wall at west edge of cell (cx, cy)
	if (cx - 1 >= 0) {
		canW = !(_wall[cx][cy] & 0x02);
		if (canW && cx < 31 && cy < 31 &&
			(_mapData[cx][cy][kDirWest][0] == kWallFeatureDoor || _mapData[cx][cy][kDirWest][0] == kWallFeatureAirlock))
			canW = false;
	}

	if (canN) _visited[lv][cx][cy + 1] = true;
	if (canS) _visited[lv][cx][cy - 1] = true;
	if (canE) _visited[lv][cx + 1][cy] = true;
	if (canW) _visited[lv][cx - 1][cy] = true;

	// Diagonal neighbors: visible only if both adjacent cardinal directions are open
	if (canN && canE && cx + 1 < 32 && cy + 1 < 32) _visited[lv][cx + 1][cy + 1] = true;
	if (canN && canW && cx - 1 >= 0 && cy + 1 < 32) _visited[lv][cx - 1][cy + 1] = true;
	if (canS && canE && cx + 1 < 32 && cy - 1 >= 0) _visited[lv][cx + 1][cy - 1] = true;
	if (canS && canW && cx - 1 >= 0 && cy - 1 >= 0) _visited[lv][cx - 1][cy - 1] = true;
}

bool isPassableFeature(int feat) {
	return feat == kWallFeatureDoor || feat == kWallFeatureAirlock ||
		feat == kWallFeatureUpStairs || feat == kWallFeatureDnStairs ||
		feat == kWallFeatureTunnel || feat == kWallFeatureElevator;
}

void ColonyEngine::automapCellCorner(int dx, int dy, int xloc, int yloc, int lExt, int tsin, int tcos, int ccx, int ccy, int &sx, int &sy) {
	const int32 ox = xloc + (int32)dx * lExt;
	const int32 oy = yloc + (int32)dy * lExt;
	sx = ccx + (int)((ox * tsin - oy * tcos) >> 8);
	sy = ccy - (int)((oy * tsin + ox * tcos) >> 8);
}

void ColonyEngine::automapDrawWall(const Common::Rect &vp, int x1, int y1, int x2, int y2, uint32 color) {
	if (clipLineToRect(x1, y1, x2, y2, vp)) {
		_gfx->drawLine(x1, y1, x2, y2, color);
		// Thicker wall: offset by 1 pixel perpendicular
		int ox = y2 - y1, oy = x1 - x2;
		int len = (int)sqrtf((float)(ox * ox + oy * oy));
		if (len > 0) {
			ox = ox / len;
			oy = oy / len;
			int ax1 = x1 + ox, ay1 = y1 + oy, ax2 = x2 + ox, ay2 = y2 + oy;
			if (clipLineToRect(ax1, ay1, ax2, ay2, vp))
				_gfx->drawLine(ax1, ay1, ax2, ay2, color);
		}
	}
}

// Own side only: a feature opens from the cell that records it, so the far side
// is a plain wall with nothing to use.
int ColonyEngine::automapWallFeature(int fx, int fy, int dir) {
	if (fx < 0 || fx >= 31 || fy < 0 || fy >= 31)
		return 0;

	const int feat = _mapData[fx][fy][dir][0];
	return isPassableFeature(feat) ? feat : 0;
}

void ColonyEngine::automapDrawWallWithFeature(const Common::Rect &vp, int wx1, int wy1, int wx2, int wy2, int feat, int lExt, uint32 color) {
	automapDrawWall(vp, wx1, wy1, wx2, wy2, color);

	if (isPassableFeature(feat)) {
		const int ppx = (wy2 - wy1);
		const int ppy = (wx1 - wx2);
		const int tickLen = MAX(2, lExt / 8);
		const int plen = (int)sqrtf((float)(ppx * ppx + ppy * ppy));
		if (plen > 0) {
			const int tx = (ppx * tickLen) / plen;
			const int ty = (ppy * tickLen) / plen;
			if (feat == kWallFeatureUpStairs || feat == kWallFeatureDnStairs) {
				// A flight of steps, as on a floor plan.
				const int mx = (wx1 + wx2) / 2;
				const int my = (wy1 + wy2) / 2;
				const int hx = (wx2 - wx1) / 4;
				const int hy = (wy2 - wy1) / 4;
				for (int i = -2; i <= 2; i++) {
					if (i == 0)
						continue;
					const int ox = mx + tx * i;
					const int oy = my + ty * i;
					automapDrawWall(vp, ox - hx, oy - hy, ox + hx, oy + hy, color);
				}
				return;
			}
			const int ax = wx1 + (wx2 - wx1) / 4;
			const int ay = wy1 + (wy2 - wy1) / 4;
			const int bx = wx1 + 3 * (wx2 - wx1) / 4;
			const int by = wy1 + 3 * (wy2 - wy1) / 4;
			automapDrawWall(vp, ax - tx, ay - ty, ax + tx, ay + ty, color);
			automapDrawWall(vp, bx - tx, by - ty, bx + tx, by + ty, color);
		}
	}
}

void ColonyEngine::changeAutomapZoom(bool zoomIn) {
	_automapZoom = CLIP<float>(zoomIn ? _automapZoom * 1.25f : _automapZoom / 1.25f, 0.25f, 4.0f);
}

void ColonyEngine::drawAutomapCryoMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 2);
	const int dx[4] = { x, x + r, x, x - r };
	const int dy[4] = { y - r, y, y + r, y };
	for (int i = 0; i < 4; i++) {
		int x1 = dx[i], y1 = dy[i];
		int x2 = dx[(i + 1) & 3], y2 = dy[(i + 1) & 3];
		if (clipLineToRect(x1, y1, x2, y2, clip))
			_gfx->drawLine(x1, y1, x2, y2, color);
	}

	const int cr = MAX(r / 3, 1);
	if (x - cr >= clip.left && x + cr < clip.right && y - cr >= clip.top && y + cr < clip.bottom)
		_gfx->fillEllipse(x, y, cr, cr, color);
}

// Octagon with a waistband, echoing the booth shape drawn in the 3D view.
void ColonyEngine::drawAutomapTeleportMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 3);
	const int k = MAX(r * 2 / 5, 1);
	const int dx[8] = { -k,  k,  r,  r,  k, -k, -r, -r };
	const int dy[8] = { -r, -r, -k,  k,  r,  r,  k, -k };
	for (int i = 0; i < 8; i++) {
		int x1 = x + dx[i], y1 = y + dy[i];
		int x2 = x + dx[(i + 1) & 7], y2 = y + dy[(i + 1) & 7];
		if (clipLineToRect(x1, y1, x2, y2, clip))
			_gfx->drawLine(x1, y1, x2, y2, color);
	}

	int bx1 = x - r, by1 = y, bx2 = x + r, by2 = y;
	if (clipLineToRect(bx1, by1, bx2, by2, clip))
		_gfx->drawLine(bx1, by1, bx2, by2, color);
}

// Open-topped carriage: the only marker with a gap, so it reads at any zoom.
void ColonyEngine::drawAutomapForkliftMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 3);
	const int seg[4][4] = {
		{ -r, -r, -r,  r },
		{  r, -r,  r,  r },
		{ -r,  r,  r,  r },
		{ -r,  0,  r,  0 }
	};
	for (int i = 0; i < 4; i++) {
		int x1 = x + seg[i][0], y1 = y + seg[i][1];
		int x2 = x + seg[i][2], y2 = y + seg[i][3];
		if (clipLineToRect(x1, y1, x2, y2, clip))
			_gfx->drawLine(x1, y1, x2, y2, color);
	}
}

// display.c: the queen's glyph is a box with one side left open.
void ColonyEngine::drawAutomapQueenMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 2);
	const int seg[3][4] = {
		{ -r, -r,  r, -r },
		{ -r,  r,  r,  r },
		{ -r, -r, -r,  r }
	};
	for (int i = 0; i < 3; i++) {
		int x1 = x + seg[i][0], y1 = y + seg[i][1];
		int x2 = x + seg[i][2], y2 = y + seg[i][3];
		if (clipLineToRect(x1, y1, x2, y2, clip))
			_gfx->drawLine(x1, y1, x2, y2, color);
	}
}

// display.c: the snoop is the one robot plotted at its exact position and with
// a whisker showing where it is headed.
void ColonyEngine::drawAutomapSnoopMarker(int x, int y, int halfSize, int dirX, int dirY, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 2);
	const int dx[4] = { 0,  r, 0, -r };
	const int dy[4] = { -r, 0, r,  0 };
	for (int i = 0; i < 4; i++) {
		int x1 = x + dx[i], y1 = y + dy[i];
		int x2 = x + dx[(i + 1) & 3], y2 = y + dy[(i + 1) & 3];
		if (clipLineToRect(x1, y1, x2, y2, clip))
			_gfx->drawLine(x1, y1, x2, y2, color);
	}

	int hx1 = x, hy1 = y, hx2 = x + dirX, hy2 = y + dirY;
	if (clipLineToRect(hx1, hy1, hx2, hy2, clip))
		_gfx->drawLine(hx1, hy1, hx2, hy2, color);
}

// display.c drawmap(): drones and soldiers are an X, every other robot a cross.
void ColonyEngine::drawAutomapDroneMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 2);
	int x1 = x - r, y1 = y - r, x2 = x + r, y2 = y + r;
	if (clipLineToRect(x1, y1, x2, y2, clip))
		_gfx->drawLine(x1, y1, x2, y2, color);
	x1 = x - r; y1 = y + r; x2 = x + r; y2 = y - r;
	if (clipLineToRect(x1, y1, x2, y2, clip))
		_gfx->drawLine(x1, y1, x2, y2, color);
}

void ColonyEngine::drawAutomapRobotMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 2);
	int x1 = x - r, y1 = y, x2 = x + r, y2 = y;
	if (clipLineToRect(x1, y1, x2, y2, clip))
		_gfx->drawLine(x1, y1, x2, y2, color);
	x1 = x; y1 = y - r; x2 = x; y2 = y + r;
	if (clipLineToRect(x1, y1, x2, y2, clip))
		_gfx->drawLine(x1, y1, x2, y2, color);
}

// Furniture is the most numerous mark, so it stays a quiet solid pip rather than
// another outline competing with the robot and vehicle glyphs.
void ColonyEngine::drawAutomapObjectMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip) {
	if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom)
		return;

	const int r = MAX(halfSize, 1);
	const int l = MAX<int>(clip.left, x - r);
	const int t = MAX<int>(clip.top, y - r);
	const int rt = MIN<int>(clip.right, x + r + 1);
	const int b = MIN<int>(clip.bottom, y + r + 1);
	if (l < rt && t < b)
		_gfx->fillRect(Common::Rect(l, t, rt, b), color);
}

void ColonyEngine::drawAutomap() {
	if (_level < 1 || _level > 8)
		return;

	const int lv = _level - 1;
	const bool isMac = isMacRenderMode();
	const bool macColor = isMacColorMode();

	const Common::Rect vp(0, _menuBarHeight, _width, _height);
	const int vpW = vp.width();
	const int vpH = vp.height();
	if (vpW <= 0 || vpH <= 0)
		return;

	// Match the minimap: B&W Mac is white background + black lines, like the
	// compass area; color Mac keeps its tinted background.
	_gfx->fillRect(vp, macColor ? 0xFFA0D0FF : (isMac ? packRGB(255, 255, 255) : 15));
	_gfx->drawRect(vp, 0);

	const int baseExt = MIN(vpW, vpH) / 12;
	if (baseExt < 8)
		return;

	// Cells are projected relative to the player, so scaling lExt zooms about him.
	const int lExt = CLIP<int>((int)(baseExt * _automapZoom + 0.5f), 4, MIN(vpW, vpH));

	const int xloc = (lExt * ((_me.xindex << 8) - _me.xloc)) >> 8;
	const int yloc = (lExt * ((_me.yindex << 8) - _me.yloc)) >> 8;
	const int ccx = (vp.left + vp.right) >> 1;
	const int ccy = (vp.top + vp.bottom) >> 1;
	const uint8 mapAngle = _me.look;
	const int tsin = _sint[mapAngle];
	const int tcos = _cost[mapAngle];
	const uint32 lineColor = 0;

	const int radius = MIN(31, (int)(sqrtf((float)(vpW * vpW + vpH * vpH)) / (2.0f * lExt)) + 2);
	const int px = _me.xindex;
	const int py = _me.yindex;
	auto scaleR = [&](int r, int minR) { return CLIP<int>(r * lExt / baseExt, minR, r * 2); };
	const int markerR = scaleR(isMac ? 5 : 3, 2);
	const int foodR = scaleR(isMac ? 3 : 2, 1);
	const int cryoR = scaleR(isMac ? 7 : 5, 3);
	const int teleR = scaleR(isMac ? 6 : 4, 3);
	const int forkR = scaleR(isMac ? 6 : 4, 3);
	const int queenR = scaleR(isMac ? 5 : 3, 2);
	const int snoopR = scaleR(isMac ? 4 : 3, 2);
	const int objR = scaleR(/*isMac ? 2 :*/ 2, 1);

	for (int dy = -radius; dy <= radius; dy++) {
		for (int dx = -radius; dx <= radius; dx++) {
			const int cx = px + dx;
			const int cy = py + dy;
			if (cx < 0 || cx >= 32 || cy < 0 || cy >= 32)
				continue;
			if (!_visited[lv][cx][cy])
				continue;

			int x0, y0, x1, y1, x2, y2, x3, y3;
			automapCellCorner(dx, dy, xloc, yloc, lExt, tsin, tcos, ccx, ccy, x0, y0);
			automapCellCorner(dx + 1, dy, xloc, yloc, lExt, tsin, tcos, ccx, ccy, x1, y1);
			automapCellCorner(dx + 1, dy + 1, xloc, yloc, lExt, tsin, tcos, ccx, ccy, x2, y2);
			automapCellCorner(dx, dy + 1, xloc, yloc, lExt, tsin, tcos, ccx, ccy, x3, y3);

			if (_wall[cx][cy] & 0x01)
				automapDrawWallWithFeature(vp, x0, y0, x1, y1, automapWallFeature(cx, cy, kDirSouth), lExt, lineColor);
			if (_wall[cx][cy] & 0x02)
				automapDrawWallWithFeature(vp, x0, y0, x3, y3, automapWallFeature(cx, cy, kDirWest), lExt, lineColor);
			if (cy + 1 < 32 && (_wall[cx][cy + 1] & 0x01))
				automapDrawWallWithFeature(vp, x3, y3, x2, y2, automapWallFeature(cx, cy, kDirNorth), lExt, lineColor);
			if (cx + 1 < 32 && (_wall[cx + 1][cy] & 0x02))
				automapDrawWallWithFeature(vp, x1, y1, x2, y2, automapWallFeature(cx, cy, kDirEast), lExt, lineColor);

			const int mx = (x0 + x2) >> 1;
			const int my = (y0 + y2) >> 1;
			const bool inRadar = (ABS(dx) <= 6 && ABS(dy) <= 6);
			const uint8 rnum = _robotArray[cx][cy];
			if (rnum > 0 && rnum != kMeNum && rnum <= _objects.size() && _objects[rnum - 1].alive) {
				const Thing &mapObj = _objects[rnum - 1];
				// Robots and eggs are radar contacts; furniture never moves, so it
				// keeps its mark in every cell already visited.
				const bool isRobot = mapObj.type >= kRobEye && mapObj.type <= kRobSnoop;
				if (!isRobot || inRadar) {
					if (mapObj.type == kObjCryo)
						drawAutomapCryoMarker(mx, my, cryoR, lineColor, vp);
					else if (mapObj.type == kObjTeleport)
						drawAutomapTeleportMarker(mx, my, teleR, lineColor, vp);
					else if (mapObj.type == kObjForkLift)
						drawAutomapForkliftMarker(mx, my, forkR, lineColor, vp);
					else if (mapObj.type == kRobQueen)
						drawAutomapQueenMarker(mx, my, queenR, lineColor, vp);
					else if (mapObj.type == kRobSnoop) {
						const int32 sox = xloc + ((((int32)dx << 8) + (mapObj.where.xloc - (cx << 8))) * lExt >> 8);
						const int32 soy = yloc + ((((int32)dy << 8) + (mapObj.where.yloc - (cy << 8))) * lExt >> 8);
						const int sx = ccx + (int)((sox * tsin - soy * tcos) >> 8);
						const int sy = ccy - (int)((soy * tsin + sox * tcos) >> 8);
						const uint8 sa = (uint8)(mapObj.where.ang + 32);
						const int ux = (_cost[sa] * tsin - _sint[sa] * tcos) >> 8;
						const int uy = -((_sint[sa] * tsin + _cost[sa] * tcos) >> 8);
						const int len = MAX(snoopR * 4 / 3, 2);
						drawAutomapSnoopMarker(sx, sy, snoopR, ux * len / 64, uy * len / 64, lineColor, vp);
					} else if (mapObj.type == kRobDrone || mapObj.type == kRobSoldier)
						drawAutomapDroneMarker(mx, my, markerR, lineColor, vp);
					else if (isRobot)
						drawAutomapRobotMarker(mx, my, markerR, lineColor, vp);
					else
						drawAutomapObjectMarker(mx, my, objR, lineColor, vp);
				}
			}
			if (inRadar && _foodArray[cx][cy] > 0)
				drawMiniMapMarker(mx, my, foodR, lineColor, isMac, &vp);
		}
	}

	// Player eye icon at center
	const int eyeRx = lExt >> 2;
	const int eyeRy = lExt >> 3;
	_gfx->drawEllipse(ccx, ccy, eyeRx, eyeRy, lineColor);
	_gfx->fillEllipse(ccx, ccy, eyeRx >> 1, eyeRy, lineColor);
}
// inits.c: fl_icon[i] = GetIcon(i+1) — 32x32 1-bit ICON resources 1-5.
// display.c PlotIcon: 1-bits are drawn black, 0-bits take the RGBBackColor —
// white for the empty fork, the carried object's body color otherwise.
void ColonyEngine::loadForkliftIcons() {
	_flIconsLoaded = true;

	// c_box1, c_cryo, c_teleport, c_ccore
	const int kBgColorIdx[5] = { -1, 84, 90, 93, 111 };
	const uint32 white = packRGB(255, 255, 255);
	const uint32 black = packRGB(0, 0, 0);

	for (int i = 0; i < 5; i++) {
		Common::SeekableReadStream *s = nullptr;
		if (_colorResMan && _colorResMan->hasResFork())
			s = _colorResMan->getResource(MKTAG('I', 'C', 'O', 'N'), i + 1);
		if (!s && _resMan)
			s = _resMan->getResource(MKTAG('I', 'C', 'O', 'N'), i + 1);
		if (!s || s->size() < 128) {
			delete s;
			continue;
		}

		byte bits[128];
		s->read(bits, 128);
		delete s;

		uint32 bg = white;
		if (kBgColorIdx[i] >= 0 && isMacColorMode())
			bg = packMacColor(_macColors[kBgColorIdx[i]].bg);

		Graphics::Surface *surf = new Graphics::Surface();
		surf->create(32, 32, renderColorFormat());
		for (int y = 0; y < 32; y++) {
			for (int x = 0; x < 32; x++) {
				const bool on = (bits[y * 4 + (x >> 3)] >> (7 - (x & 7))) & 1;
				surf->setPixel(x, y, on ? black : bg);
			}
		}
		_flIconSurf[i] = surf;
	}
}

void ColonyEngine::drawForkliftOverlay() {
	if (_fl <= 0 || _screenR.width() <= 0 || _screenR.height() <= 0)
		return;

	// Original display.c: two diagonal fork arm lines when fl > 0.
	// Left arm:  (centerX/4, 0) to (centerX/2, Height)
	// Right arm: (Width - centerX/4, 0) to (Width - centerX/2, Height)
	// Drawn with PenSize(2,2) in black (white pen pattern in battle mode).
	const int left = _screenR.left;
	const int top = _screenR.top;
	const int w = _screenR.width();
	const int h = _screenR.height();
	const int cx = w / 2;
	const bool isMac = isMacRenderMode();
	const bool battle = (_gameMode == kModeBattle);
	const uint32 color = isMac ? (battle ? packRGB(255, 255, 255) : packRGB(0, 0, 0))
		: (battle ? 15 : 0);

	const int tx2 = cx >> 2;  // centerX/4
	const int tx1 = cx >> 1;  // centerX/2

	// Left fork arm
	_gfx->drawLine(left + tx2, top, left + tx1, top + h - 1, color);
	_gfx->drawLine(left + tx2 + 1, top, left + tx1 + 1, top + h - 1, color);
	// Right fork arm
	_gfx->drawLine(left + w - tx2, top, left + w - tx1, top + h - 1, color);
	_gfx->drawLine(left + w - tx2 - 1, top, left + w - tx1 - 1, top + h - 1, color);

	// Fork status: fl==1 → empty fork, fl==2 → carried object type.
	int fnum = 0;
	if (_fl != 1) {
		switch (_carryType) {
		case kObjBox1:
		case kObjBox2:     fnum = 1; break;
		case kObjCryo:     fnum = 2; break;
		case kObjTeleport: fnum = 3; break;
		case kObjReactor:  fnum = 4; break;
		default: break;
		}
	}

	if (isMac) {
		// display.c: PlotIcon(&fl_rect, fl_icon[fnum]);
		// inits.c: fl_rect = (32, Height-64)-(64, Height-32), window-local.
		if (!_flIconsLoaded)
			loadForkliftIcons();
		if (_flIconSurf[fnum])
			_gfx->drawSurface(_flIconSurf[fnum], left + 32, _screenR.bottom - 64);
	} else {
		// IBM_DISP.C: framed white box at the bottom center naming the
		// fork state, black text on vINTWHITE.
		const char *const fltext[5] = { "EMPTY", "BOX", "CRYO", "TELEPORT", "REACTOR" };
		Graphics::DosFont font;
		const int half = 4 + font.getStringWidth(fltext[fnum]) / 2;
		const Common::Rect r(_centerX - half, _screenR.bottom - 15, _centerX + half, _screenR.bottom - 1);
		_gfx->fillRect(r, 15);
		_gfx->drawRect(r, 0);
		_gfx->drawString(&font, fltext[fnum], _centerX,
			_screenR.bottom - 8 - font.getFontHeight() / 2, 0, Graphics::kTextAlignCenter);
	}
}

void ColonyEngine::drawCrosshair() {
	// display.c / IBM_DISP.C: "if(fl){...} else if(crosshair)" — no aim
	// crosshair while driving the forklift (you cannot shoot from it).
	if (!_crosshair || _fl > 0 || _screenR.width() <= 0 || _screenR.height() <= 0)
		return;

	const bool isMac = isMacRenderMode();
	if (isMac && _cursorShoot && !_mouseLocked && _weapons > 0)
		return;

	uint32 color;
	if (isMac) {
		// Mac: black when powered, gray when no weapons, white when armed but no power
		// B&W: no gray, so powered=black, else white
		if (isMacColorMode())
			color = (_corePower[_coreIndex] > 0) ? packRGB(0, 0, 0)
				: (_weapons > 0) ? packRGB(255, 255, 255) : packRGB(128, 128, 128);
		else
			color = (_corePower[_coreIndex] > 0) ? packRGB(0, 0, 0) : packRGB(255, 255, 255);
	} else {
		// IBM_DISP.C: powered → color_cursor=realcolor[vBLACK]=0
		//             unpowered → color_cursor=realcolor[vWHITE]=15
		color = (_corePower[_coreIndex] > 0) ? 0 : 15;
	}

	const int cx = _centerX;
	const int cy = _centerY;

	// Mac display.c: fixed ±20/±30 pixel crosshair.
	// DOS IBM_DISP.C: uses pix_per_Qinch (24/18) and pix_per_Finch (36/27).
	const int qx = isMac ? 20 : _pQx;
	const int qy = isMac ? 20 : _pQy;
	const int fx = isMac ? 30 : ((_pQx * 3) >> 1);
	const int fy = isMac ? 30 : ((_pQy * 3) >> 1);
	auto drawCrossLine = [&](int x1, int y1, int x2, int y2) {
		if (clipLineToRect(x1, y1, x2, y2, _screenR))
			_gfx->drawLine(x1, y1, x2, y2, color);
	};

	if (_weapons > 0) {
		// Original IBM_DISP.C: two bracket shapes (left + right)
		// insight: inner edge at pQx, outer edge at pFinch_x, height pQy..pFinch_y
		// normal: inner edge at pQx, outer edge at pFinch_x, height pFinch_y
		const int yTop = _insight ? (cy - qy) : (cy - fy);
		const int yBottom = _insight ? (cy + qy) : (cy + fy);

		// Left bracket: top-left corner down to bottom-left
		drawCrossLine(cx - qx, yTop, cx - fx, yTop);
		drawCrossLine(cx - fx, yTop, cx - fx, yBottom);
		drawCrossLine(cx - fx, yBottom, cx - qx, yBottom);
		// Right bracket: top-right corner down to bottom-right
		drawCrossLine(cx + qx, yTop, cx + fx, yTop);
		drawCrossLine(cx + fx, yTop, cx + fx, yBottom);
		drawCrossLine(cx + fx, yBottom, cx + qx, yBottom);
		_insight = false;
	} else {
		// Original IBM_DISP.C: simple cross ±pix_per_Qinch from center
		drawCrossLine(cx - qx, cy, cx + qx, cy);
		drawCrossLine(cx, cy - qy, cx, cy + qy);
	}
}

void ColonyEngine::inform(const char *text, bool hold) {
	if (isMacRenderMode()) {
		Common::Array<Common::String> lines;
		lines.push_back(text);
		Graphics::ManagedSurface *background = hold ? captureMessageBackground(_gfx, _width, _height) : nullptr;
		if (drawMacTextPopup(_wm, _gfx, _width, _height, _centerX, _centerY, lines,
				Graphics::kTextAlignCenter, isMacColorMode(), -1, nullptr, false, kMacInformWindow)) {
			if (hold) {
				waitForMessageInput();
				restoreMessageBackground(_gfx, background);
			}
			return;
		}
		restoreMessageBackground(_gfx, background);
		background = nullptr;
	}

	const char *msg[3];
	msg[0] = text;
	msg[1] = hold ? "-Press Any Key to Continue-" : nullptr;
	msg[2] = nullptr;
	printMessage(msg, hold);
}

void ColonyEngine::printMessage(const char *text[], bool hold) {
	int numLines = 0;
	int width = 0;
	Graphics::DosFont font;
	Common::Array<Common::String> lines;

	while (text[numLines] != nullptr) {
		lines.push_back(text[numLines]);
		int w = font.getStringWidth(text[numLines]);
		if (w > width)
			width = w;
		numLines++;
	}

	Graphics::ManagedSurface *background = hold ? captureMessageBackground(_gfx, _width, _height) : nullptr;
	if (isMacRenderMode() && drawMacTextPopup(_wm, _gfx,
			_width, _height, _centerX, _centerY, lines, Graphics::kTextAlignCenter, isMacColorMode())) {
		if (hold) {
			waitForMessageInput();
			restoreMessageBackground(_gfx, background);
		}
		return;
	}

	Common::Rect rr;
	rr.top = _centerY - (numLines + 1) * _pQy;
	rr.bottom = _centerY + (numLines + 1) * _pQy;
	rr.left = _centerX - width / 2 - 2 * _pQx;
	rr.right = _centerX + width / 2 + 2 * _pQx;

	_gfx->fillDitherRect(_screenR, 0, 15);
	makeMessageRect(rr);

	int start;
	int step;
	if (numLines > 1) {
		start = rr.top + _pQy * 2;
		step = (rr.height() - _pQy * 4) / (numLines - 1);
	} else {
		start = (rr.top + rr.bottom) / 2;
		step = 0;
	}

	for (int i = 0; i < numLines; i++) {
		_gfx->drawString(&font, text[i], (rr.left + rr.right) / 2, start + i * step, 0, Graphics::kTextAlignCenter);
	}

	_gfx->copyToScreen();

	if (hold) {
		waitForMessageInput();
		restoreMessageBackground(_gfx, background);
	}
}

void ColonyEngine::makeMessageRect(Common::Rect &rr) {
	_gfx->fillRect(rr, 15);
	_gfx->drawRect(rr, 0);
	Common::Rect inner = rr;
	inner.grow(-2);
	_gfx->drawRect(inner, 0);
}

void ColonyEngine::doText(int entry, int center) {
	Common::Rect messageSource = _messageSourceRect;
	_messageSourceRect = Common::Rect();
	if (messageSource.isEmpty())
		messageSource = _screenR;

	Common::SeekableReadStream *file = Common::MacResManager::openFileOrDataFork(Common::Path("T.DAT"));
	if (!file)
		file = Common::MacResManager::openFileOrDataFork(Common::Path("Tdata"));
	if (!file) {
		warning("doText: Could not open text file");
		return;
	}

	uint32 entries = file->readUint32BE();
	if (entry < 0 || (uint32)entry >= entries) {
		warning("doText: Entry %d out of range (max %d)", entry, entries);
		delete file;
		return;
	}

	file->seek(4 + entry * 8);
	uint32 offset = file->readUint32BE();
	uint16 ch = file->readUint16BE();
	uint16 textLineCount = file->readUint16BE();

	if (ch == 0) {
		delete file;
		return;
	}

	byte *page = new byte[ch + 1];
	file->seek(offset);
	file->read(page, ch);
	delete file;
	page[ch] = 0;

	// Decode: Chain XOR starting from end with '\'
	page[ch - 1] ^= '\\';
	for (int n = ch - 2; n >= 0; n--)
		page[n] ^= page[n + 1];

	Common::Array<Common::String> lineArray;
	char *p = (char *)page;
	int start = 0;
	for (int i = 0; i < ch; i++) {
		if (p[i] == '\r' || p[i] == '\n') {
			lineArray.push_back(Common::String(&p[start], i - start));
			if (p[i] == '\r' && i + 1 < ch && p[i + 1] == '\n')
				i++;
			start = i + 1;
		}
	}
	if (start < ch)
		lineArray.push_back(Common::String(&p[start], ch - start));

	// Preserve indexed blank lines without adding a trailing empty field.
	if (textLineCount > 0) {
		lineArray.resize(textLineCount);
	}

	Graphics::ManagedSurface *background = captureMessageBackground(_gfx, _width, _height);
	auto restoreBackground = [&]() {
		if (background) {
			restoreMessageBackground(_gfx, background);
			background = nullptr;
		} else {
			_gfx->fillRect(_screenR, 0);
			_gfx->copyToScreen();
		}
	};

	auto waitForLineSound = [&]() {
		while (_sound->isPlaying() && !shouldQuit()) {
			Common::Event event;
			while (_system->getEventManager()->pollEvent(event)) {
				switch (event.type) {
				case Common::EVENT_QUIT:
				case Common::EVENT_RETURN_TO_LAUNCHER:
					quitGame();
					return false;
				case Common::EVENT_SCREEN_CHANGED:
					_gfx->computeScreenViewport();
					break;
				default:
					break;
				}
			}
			_system->updateScreen();
			_system->delayMillis(10);
		}
		return !shouldQuit();
	};

	if (isMacRenderMode()) {
		const Graphics::TextAlign align = center == 1 ?
			Graphics::kTextAlignCenter : Graphics::kTextAlignLeft;
		Common::Rect popupBounds;

		if (drawMacTextPopup(_wm, _gfx, _width, _height, _centerX, _centerY,
				lineArray, align, isMacColorMode(), 0, &popupBounds, true)) {
			animateMacZoom(_gfx, _system, messageSource, popupBounds);

			if (center == 2) {
				// PlayDiDit waits for the previous cue before each line.
				drawMacTextPopup(_wm, _gfx, _width, _height, _centerX, _centerY,
					lineArray, align, isMacColorMode(), 0);
				for (uint i = 0; i < lineArray.size(); ++i) {
					if (!waitForLineSound()) {
						restoreBackground();
						delete[] page;
						return;
					}
					_sound->play(Sound::kDiDit);
					drawMacTextPopup(_wm, _gfx, _width, _height, _centerX, _centerY,
						lineArray, align, isMacColorMode(), i + 1);
				}
			} else {
				drawMacTextPopup(_wm, _gfx, _width, _height, _centerX, _centerY,
					lineArray, align, isMacColorMode());
			}

			waitForMessageInput();
			restoreBackground();
			if (!shouldQuit())
				animateMacZoom(_gfx, _system, popupBounds, messageSource);
			delete[] page;
			return;
		}
	}

	const bool cursorWasVisible = CursorMan.isVisible();
	CursorMan.showMouse(false);
	auto finishDosMessage = [&]() {
		restoreBackground();
		CursorMan.showMouse(cursorWasVisible);
	};

	Graphics::DosFont font;
	int width = 0;
	for (uint i = 0; i < lineArray.size(); i++) {
		int w = font.getStringWidth(lineArray[i]);
		if (w > width)
			width = w;
	}
	const char *kpress = "-Press Any Key to Continue-";
	int kw = font.getStringWidth(kpress);
	if (kw > width)
		width = kw;
	width += 12;

	int lineheight = 14;
	int maxlines = MAX(1, (_screenR.height() / lineheight) - 1);
	if (maxlines > (int)lineArray.size())
		maxlines = lineArray.size();

	// DOS DOTEXT.C: r positioned at (cX ± wdth, cY ± ((maxlines+1)*7 + 4))
	// then offset by (+3,+3) for shadow. 3 nested FrameRects shrinking by 1.
	const int halfH = ((maxlines + 1) * (lineheight / 2)) + 4;
	Common::Rect r;
	r.left = _centerX - (width / 2) + 3;
	r.right = _centerX + (width / 2) + 3;
	r.top = _centerY - halfH + 3;
	r.bottom = _centerY + halfH + 3;

	// DoGray(): dither the viewport background
	_gfx->fillDitherRect(_screenR, 0, 15);

	// 3 nested FrameRects (shadow), then erase interior + final frame
	for (int i = 0; i < 3; i++) {
		_gfx->drawRect(r, 0);
		r.translate(-1, -1);
	}
	_gfx->fillRect(r, 15);
	_gfx->drawRect(r, 0);
	if (center == 2)
		_gfx->copyToScreen();

	// Draw first page of text
	for (int i = 0; i < maxlines; i++) {
		_gfx->drawString(&font, lineArray[i], r.left + 3, r.top + 4 + i * lineheight, 0);
		if (center == 2) {
			_gfx->copyToScreen();
			_sound->play(Sound::kDit);
			if (!waitForLineSound()) {
				finishDosMessage();
				delete[] page;
				return;
			}
		}
	}

	// Show "More" or "Press Any Key" prompt
	const bool hasMore = ((int)lineArray.size() > maxlines);
	_gfx->drawString(&font, hasMore ? "-Press Any Key For More...-" : kpress,
		(r.left + r.right) / 2, r.top + 6 + maxlines * lineheight, 0, Graphics::kTextAlignCenter);
	_gfx->copyToScreen();
	if (!waitForMessageInput()) {
		finishDosMessage();
		delete[] page;
		return;
	}

	// Second page: if text was truncated, show remainder
	// DOS DOTEXT.C: starts from maxlines-1 (repeats last line of page 1 for context)
	if (hasMore) {
		_gfx->fillRect(r, 15);
		_gfx->drawRect(r, 0);
		if (center == 2)
			_gfx->copyToScreen();
		int pageStart = maxlines - 1;
		for (int i = pageStart; i < (int)lineArray.size() && (i - pageStart) < maxlines; i++) {
			_gfx->drawString(&font, lineArray[i], r.left + 3,
				r.top + 6 + (1 + i - pageStart) * lineheight, 0);
			if (center == 2) {
				_gfx->copyToScreen();
				_sound->play(Sound::kDit);
				if (!waitForLineSound()) {
					finishDosMessage();
					delete[] page;
					return;
				}
			}
		}
		_gfx->drawString(&font, kpress,
			(r.left + r.right) / 2, r.top + 6 + maxlines * lineheight, 0, Graphics::kTextAlignCenter);
		_gfx->copyToScreen();
		if (!waitForMessageInput()) {
			finishDosMessage();
			delete[] page;
			return;
		}
	}

	finishDosMessage();
	delete[] page;
}

bool ColonyEngine::clipLineToRect(int &x1, int &y1, int &x2, int &y2, const Common::Rect &clip) const {
	if (clip.left >= clip.right || clip.top >= clip.bottom)
		return false;
	const int l = clip.left;
	const int r = clip.right - 1;
	const int t = clip.top;
	const int b = clip.bottom - 1;
	auto outCode = [&](int x, int y) {
		int code = 0;
		if (x < l)
			code |= (1 << 0);
		else if (x > r)
			code |= (1 << 1);
		if (y < t)
			code |= (1 << 2);
		else if (y > b)
			code |= (1 << 3);
		return code;
	};

	int c1 = outCode(x1, y1);
	int c2 = outCode(x2, y2);
	while (true) {
		if ((c1 | c2) == 0)
			return true;
		if (c1 & c2)
			return false;

		const int cOut = c1 ? c1 : c2;
		int x = 0;
		int y = 0;
		if (cOut & 8) {
			if (y2 == y1)
				return false;
			x = x1 + (x2 - x1) * (b - y1) / (y2 - y1);
			y = b;
		} else if (cOut & 4) {
			if (y2 == y1)
				return false;
			x = x1 + (x2 - x1) * (t - y1) / (y2 - y1);
			y = t;
		} else if (cOut & 2) {
			if (x2 == x1)
				return false;
			y = y1 + (y2 - y1) * (r - x1) / (x2 - x1);
			x = r;
		} else {
			if (x2 == x1)
				return false;
			y = y1 + (y2 - y1) * (l - x1) / (x2 - x1);
			x = l;
		}

		if (cOut == c1) {
			x1 = x;
			y1 = y;
			c1 = outCode(x1, y1);
		} else {
			x2 = x;
			y2 = y;
			c2 = outCode(x2, y2);
		}
	}
}

} // End of namespace Colony
