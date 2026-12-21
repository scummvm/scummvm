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


#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/adv/anigames/palettes.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/screen.h"

namespace NGI {

namespace AniGames {

void Screen::add(const Common::Rect &area) {
	if (area.isEmpty())
		return;

	if (_drawn.isEmpty())
		_drawn = area;
	else
		_drawn.extend(area);
}

void Screen::log(const Common::String &text) {
	if (_trace)
		_trace->line(text);
}

// vrtRectangle (NGI32_18)
void Screen::rectangle(uint32 color, int left, int top, int right, int bottom) {
	log(Common::String::format("rect %06x %d %d %d %d", color, left, top, right, bottom));
	add(vrtRectangle16(*_surface, color, left, top, right, bottom, 0, 0xFF));
}

// vrtLine (NGI32_17)
void Screen::line(uint32 color, int x1, int y1, int x2, int y2) {
	log(Common::String::format("line %06x %d %d %d %d", color, x1, y1, x2, y2));
	add(vrtLine16(*_surface, color, 0xFFFFFFFF, x1, y1, x2, y2));
}

// vrtPutText (NGI32_316)
void Screen::text(const FontData *font, const char *text, int x, int y) {
	log(Common::String::format("text %d %04x %d %d %s", font->_id, font->_info._color & 0xFFFF, x, y, text));
	add(vrtPutText16(*_surface, &font->_info, text, x, y));
}

// ngiGetTextWidth (NGI32_317)
int Screen::textWidth(const FontData *font, const char *text) const {
	const int width = ngiGetTextWidth(&font->_info, text);

	if (_trace)
		_trace->line(Common::String::format("width %d %d %s", font->_id, width, text));

	return width;
}

// vrtPushClipY (NGI32_321)
void Screen::pushClipY(int top, int bottom) {
	log(Common::String::format("clip %d %d", top, bottom));
	vrtPushClipY(top, bottom);
}

// vrtPopClipY (NGI32_322)
void Screen::popClipY() {
	log("unclip");
	vrtPopClipY();
}

// vrtApplyFX (NGI32_328)
void Screen::applyFx(int fx, int left, int top, int right, int bottom) {
	log(Common::String::format("fx %d %d %d %d %d", fx, left, top, right, bottom));
	add(vrtApplyFX16(*_surface, fx, left, top, right, bottom));
}

void Screen::setScan(bool on) {
	log(Common::String::format("scan %d", on ? 1 : 0));
}

// NgbImage_draw (405930), DibImage_draw (405780)
void Screen::putPicture(Picture *picture) {
	if (picture->_palette && picture->_palette->size() == 1024) {
		uint32 table[256];

		// rsLoadPalette (10004080): the blue, green, red, unused entries become 565 words
		for (int i = 0; i < 256; i++)
			table[i] = Palette::convertEntry(picture->_palette->data() + 4 * i);

		ngiSetPalettePointer(table);
	}

	if (picture->_isDib) {
		log(Common::String::format("dib %d %d %d", picture->_id, picture->_dib._x, picture->_dib._y));
		add(vrtPutDib16(*_surface, picture->_dib, 0, 0xFF));
	} else {
		log(Common::String::format("ngb %d %d %d", picture->_id, picture->_ngb._x0, picture->_ngb._y0));
		add(vrtPutNgb16(*_surface, picture->_ngb, 0, 0xFF));
	}
}

// FrameList_present (410600): vrtFlush
void Screen::present() {
	if (_drawn.isEmpty())
		return;

	_drawn.clip(Common::Rect(0, 0, _surface->w, _surface->h));

	if (!_drawn.isEmpty() && _surface == &g_ngi->_backgroundSurface)
		g_ngi->presentRect(_drawn.left, _drawn.top, _drawn.width(), _drawn.height());

	_drawn = Common::Rect();
}

} // End of namespace AniGames

} // End of namespace NGI
