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


#include "ngi/ngi.h"
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/barmalei/scene.h"

namespace NGI {

namespace AniGames {

namespace {

const uint32 kTypeRb = MKTAG('R', 'B', 0, 0);
const uint32 kTypeCb = MKTAG('C', 'B', 0, 0);
const uint32 kTypeCb565 = MKTAG('C', 'B', 5, 'e');

// the truncating conversion of the original: (int)((double)value * scale)
int scaled(int value, float scale) {
	return static_cast<int>(static_cast<double>(value) * scale);
}

} // End of anonymous namespace

Core::Core() {
}

// off_1009233C: globalMessageHandler (1002D530) until the client sets its own
void Core::post(Message *message, bool owned) {
	if (_hook) {
		_hook->post(message, owned);

		return;
	}

	Barmalei::Core::globalHandler(*this, message);

	if (owned)
		delete message;
}

// palette_activate (1002DE40)
void Core::activatePalette(const Palette *palette) {
	if (!palette) {
		warning("palette_activate: Can't set NULL palette");

		return;
	}

	setPalette(palette->_colors);
	ngiSetPalettePointer(palette->_table);
}

// sub_10025430 with 0: dib_decodeRle (1002E1B0) takes the white of the palette that is set
void Core::flatten(Phase *phase) {
	Bitmap *bitmap = const_cast<Bitmap *>(phase->getPixelData());
	Dib16 dib;

	if (!Barmalei::makeDib(bitmap, dib) || static_cast<uint32>(bitmap->_type) != kTypeRb)
		return;

	Common::Array<byte> raw;
	const int key = keyColor();

	Barmalei::decodeRle(dib, key, raw);

	bitmap->_dib.reset(new Common::Array<byte>(raw));
	bitmap->_type = kTypeCb;
	bitmap->_dataSize = raw.size();
	bitmap->_flags = key | 0x1000000;
}

// AniObject_setScale (10037100), sub_100371A0
void Core::setScale(AniObject *ani, float scale) {
	ani->setScaleFactor(scale);

	for (uint i = 0; i < ani->_staticsList.size(); i++)
		flatten(ani->_staticsList[i]);

	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];

		while (movement->_currMovement)
			movement = movement->_currMovement;

		for (uint j = 0; j < movement->_phases.size(); j++)
			flatten(movement->_phases[j]);
	}
}

// dib_put (1002DE90), dib_putScaled (1002DF00): the picture at x, y of the view
void Core::putScaled(const Bitmap *bitmap, int x, int y, bool mirror, float scale) {
	Dib16 dib;

	if (!Barmalei::makeDib(bitmap, dib))
		return;

	Common::Array<byte> mirrored;

	// dib_reverse (1002F6C0)
	if (mirror) {
		ngiReverseDib(dib, dib._size, mirrored);
		dib._data = mirrored.data();
		dib._size = mirrored.size();
	}

	const Common::Rect &view = g_ngi->_sceneRect;
	Common::Rect area;

	dib._x = x - view.left;
	dib._y = y - view.top;

	if (scale == 1.0f)
		area = vrtPutDib16(g_ngi->_backgroundSurface, dib, _blendMode, _blendAlpha);
	else
		area = vrtStretchDib16(g_ngi->_backgroundSurface, dib, scaled(dib._width, scale), scaled(dib._height, scale));

	addDrawn(area);
}

// dib_put (1002DE90)
void Core::putDib(Dib16 dib, int x, int y) {
	const Common::Rect &view = g_ngi->_sceneRect;

	dib._x = x - view.left;
	dib._y = y - view.top;
	addDrawn(vrtPutDib16(g_ngi->_backgroundSurface, dib, _blendMode, _blendAlpha));
}

// dib_putScaled (1002DF00)
void Core::putDibScaled(Dib16 dib, int x, int y, float scale) {
	const Common::Rect &view = g_ngi->_sceneRect;

	dib._x = x - view.left;
	dib._y = y - view.top;
	addDrawn(vrtStretchDib16(g_ngi->_backgroundSurface, dib, scaled(dib._width, scale), scaled(dib._height, scale)));
}

void Core::addDrawn(const Common::Rect &area) {
	if (area.isEmpty())
		return;

	if (_drawn.isEmpty())
		_drawn = area;
	else
		_drawn.extend(area);
}

void Core::setAlphaBlend(int mode, byte alpha) {
	_blendMode = mode;
	_blendAlpha = alpha;
}

void Core::fillRect(uint32 color, int x1, int y1, int x2, int y2) {
	addDrawn(vrtRectangle16(g_ngi->_backgroundSurface, color, x1, y1, x2, y2, _blendMode, _blendAlpha));
}

void Core::drawLine(uint32 color, uint32 pattern, int x1, int y1, int x2, int y2) {
	addDrawn(vrtLine16(g_ngi->_backgroundSurface, color, pattern, x1, y1, x2, y2));
}

void Core::drawText(const FontInfo *font, const char *text, int x, int y) {
	addDrawn(vrtPutText16(g_ngi->_backgroundSurface, font, text, x, y));
}

void Core::drawPicture(PictureObject *picture, int x, int y) {
	Texture *texture = picture->_picture;
	const float scale = picture->_scaleX;

	if (x == -1)
		x = static_cast<int>(picture->_x);

	if (y == -1)
		y = static_cast<int>(picture->_y);

	texture->_x = x;
	texture->_y = y;

	if (picture->_flags & 1)
		drawTexture(texture, x, y, 2, 0);
	else if (scale == 1.0f)
		drawTexture(texture, x, y, 0, 0);
	else
		putScaled(texture->getPixelData(), x, y, false, scale);
}

void Core::presentDrawn() {
	if (_drawn.isEmpty())
		return;

	g_ngi->presentRect(_drawn.left, _drawn.top, _drawn.width(), _drawn.height());
	_drawn = Common::Rect();
}

// dib_putShadedOrShadow (1002E820): the 2002 Ngi32 stops in both
void Core::putBitmap(const Bitmap *bitmap, int x, int y, Barmalei::PutMode mode, bool mirror, bool flip, int angle) {
	if (mode == Barmalei::kPutShaded) {
		vrtPutShadedDib16();

		return;
	}

	if (mode == Barmalei::kPutShadow) {
		vrtPutDibWithShadow16();

		return;
	}

	// dib_putRotated (1002E8E0): vrtRotateImageOld is not in the port
	if (angle)
		warning("STUB/untested: a rotated picture is drawn straight");

	putScaled(bitmap, x, y, mirror, 1.0f);
}

// Texture_render (10025C60)
void Core::drawTexture(Texture *texture, int x, int y, int style, int angle) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const Dims size = texture->getDimensions();

	if (x == -1)
		x = texture->_x;

	if (y == -1)
		y = texture->_y;

	if (x >= view.right || y >= view.bottom || x + size.x <= view.left || y + size.y <= view.top)
		return;

	const Bitmap *bitmap = texture->getPixelData();

	if (!bitmap)
		return;

	// the pictures of the 565 type have no palette; a picture without an owner is a crash guard
	if (static_cast<uint32>(bitmap->_type) != kTypeCb565 && _owner)
		activatePalette(_palettes.find(_owner->_id));

	if (style == 1) {
		putBitmap(bitmap, x, y + _reflectionOffset + size.y, Barmalei::kPutShaded, false, true);

		return;
	}

	if (style == 2) {
		putBitmap(bitmap, x, y, Barmalei::kPutShadow, false, false);

		return;
	}

	if (angle)
		warning("STUB/untested: a rotated picture is drawn straight");

	putScaled(bitmap, x, y, false, _owner ? static_cast<float>(_owner->_scale) : 1.0f);
}

// Movement_draw (10035350)
void Core::drawMovement(Movement *movement, bool reflect, int angle) {
	Phase *phase = movement->getPhase(movement->_curFrame);

	if (!phase)
		return;

	const float scale = _owner ? static_cast<float>(_owner->_scale) : 1.0f;
	const int x = movement->pivotX() - scaled(phase->_someX, scale);
	const int y = movement->pivotY() - scaled(phase->_someY, scale);
	const Common::Rect &view = g_ngi->_sceneRect;
	const Dims size = phase->getDimensions();

	if (x >= view.right || y >= view.bottom || x + size.x <= view.left || y + size.y <= view.top)
		return;

	const Bitmap *bitmap = phase->getPixelData();
	const bool mirror = movement->_currMovement != nullptr;

	if (reflect) {
		putBitmap(bitmap, x, y + _reflectionOffset + phase->_rect.bottom, Barmalei::kPutShaded, mirror, true);

		return;
	}

	if (_owner)
		activatePalette(_palettes.find(_owner->_id));

	if (angle)
		warning("STUB/untested: a rotated picture is drawn straight");

	// sub_100253F0: only a plain CB picture is stretched, the run length ones are put as they are
	if (!_owner || scale == 1.0f || !bitmap || static_cast<uint32>(bitmap->_type) != kTypeCb)
		putScaled(bitmap, x, y, mirror, 1.0f);
	else
		putScaled(bitmap, x, y, mirror, scale);
}

Core *core() {
	return static_cast<Core *>(Barmalei::activeCore());
}

} // End of namespace AniGames

} // End of namespace NGI
