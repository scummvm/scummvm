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

#include "castlx/castlx.h"
#include "castlx/fonts.h"
#include "common/system.h"
#include "graphics/paletteman.h"

namespace Castlx {

void CastlxEngine::setPartialPalette(byte *palette) {
	waitRetrace();
	_system->getPaletteManager()->setPalette(palette + _paletteFctStart * 3, _paletteFctStart, _paletteFctCounter);
}

/**
 * @brief Fade the current palette (_currentPalette) to black, using _fadePalette (OTEPALETTE)
*/
void CastlxEngine::fadeToBlack() {
	debugC(5, kDebugGraphics, "fadeToBlack");

	int start = _paletteFctStart * 3;
	int counter = _paletteFctCounter * 3;
	for (int16 factor = 256; factor >= 0; factor -= 16) {
		for (int i = 0; i < counter; ++i) {
			_fadePalette[start + i] = (_currentPalette[start + i] * factor) >> 8;
		}
		waitRetrace();
		setPartialPalette(_fadePalette);
	}

	for (int i = 0; i < counter; ++i)
		_currentPalette[start + i] = 0;
}

/**
 * @brief Fade from black to palPtr, using _currentPalette (METPALETTE)
 * @param palPtr Base of the target palette (the range start is added here)
*/
void CastlxEngine::fadeFromBlack(byte *palPtr) {
	debugC(5, kDebugGraphics, "fadeFromBlack");
	int start = _paletteFctStart * 3;
	int counter = _paletteFctCounter * 3;
	for (int16 factor = 0; factor <= 256; factor += 8) {
		for (int i = 0; i < counter; ++i) {
			_currentPalette[start + i] = (palPtr[start + i] * factor) >> 8;
		}
		waitRetrace();
		setPartialPalette(_currentPalette);
	}
}

void CastlxEngine::loadImgToSurface(byte *imgBuffer, Graphics::Surface *surface) {
	byte *curPtr = imgBuffer;
	curPtr += 32;

	for (int i = 0; i < 768; ++i)
		_loadedPalette[i] = *curPtr++;

	for (int i = 0; i < 3; ++i)
		_loadedPalette[i] = 0;
	
	byte *dest = (byte *)surface->getBasePtr(0,0);
	for (int y = 0; y < 400; ++y) {
		for (int x = 0; x < 320; ++x) {
			int index = (y * 640) + (2 * x);
			// Images are stored in 320x400, each pixel is doubled at display
			dest[index] = dest[index + 1] = curPtr[y * 320 + x];
		}
	}
}

void CastlxEngine::createTransparencyMapping() {
	debugC(5,kDebugGraphics, "createTransparencyMapping");
	for (int i = 0; i < 3; ++i)
		_unkCol2[i] = _blendingCol1[i];

	for (int i = 0; i < 256; ++i) {
		int _newCol1 = (_currentPalette[3 * i] * _blendingCol1[0]) >> 8;
		int _newCol2 = (_currentPalette[3 * i+ 1] * _blendingCol1[1]) >> 8;
		int _newCol3 = (_currentPalette[3 * i + 2] * _blendingCol1[2]) >> 8;
		int bl = i;
		int dl = 255;
		int dh = 0;
		
		for (int j = 0; j < 256; ++j) {
			int ah = abs(_currentPalette[3 * j] - _newCol1);
			int bh = abs(_currentPalette[3 * j + 1] - _newCol2);
			int ch = abs(_currentPalette[3 * j + 2] - _newCol3);

			int al = ah;
			if (al < bh)
				al = bh;
			if (al < ch)
				al = ch;

			if (al < dl) {
				bl = j;
				dl = al;
			}
		}		

		_blending1Map[i] = bl;
	}
}

/**
 * @brief Set the whole palette to black, without changing the palette buffers
 */
void CastlxEngine::blackOutPalette() {
	static byte black[768] = { 0 };
	waitRetrace();
	_paletteFctStart = 0;
	_paletteFctCounter = 256;
	setPartialPalette(black);
}

/**
 * @brief Copy src to _currentPalette and show it
 */
void CastlxEngine::setPaletteFrom(const byte *src) {
	setScaledPalette(src + _paletteFctStart * 3, 256);
}

/**
 * @brief Load a full screen image on F. The room image buffer is kept
 */
void CastlxEngine::loadFullScreenImage(const Common::String &filename) {
	byte *roomImage = _backgroundImgPtr;
	_filename = filename;
	opLOADIMG();
	delete[] _backgroundImgPtr;
	_backgroundImgPtr = roomImage;
}

/**
 * @brief Draw a string with the message font (5 pixels per character)
 */
void CastlxEngine::drawMessageText(Graphics::Surface *surface, const Common::String &text, int16 x, int16 y, byte color) {
	for (uint i = 0; i < text.size(); ++i, x += 5) {
		byte chr = (byte)text[i];
		chr = (chr & 0x80) ? kLatin1ToFont[chr & 0x7F] : chr;
		for (int row = 0; row < 9; ++row) {
			byte bits = kMessageFont[chr][row];
			int curY = y + row;
			if (curY < 0 || curY >= 400)
				continue;
			for (int col = 0; col < 4; ++col) {
				int curX = x + col;
				if ((bits & (0x80 >> col)) && curX >= 0 && curX < 320) {
					byte *ptr = (byte *)surface->getBasePtr(curX * 2, curY);
					ptr[0] = ptr[1] = color;
				}
			}
		}
	}
}

/**
 * @brief Draw a message on F in its box, then save its area in B
 * @param width Line length in characters (first byte of the message). 0: nothing is drawn
 * @note Lines are split at spaces, '$' forces a new line. A word longer than a line cancels the message
 */
void CastlxEngine::drawMessage(byte width, const Common::String &text, int16 cx, int16 dx) {
	_messageDuration = 0;
	_messageMaxLineLength = 0;
	if (!width)
		return;

	_messageDuration = (text.size() + 1) * 16;

	Common::Array<Common::String> lines;
	uint lineStart = 0;
	int breakPos = -1;     // After the last space
	int count = 0;         // Characters in the current line
	int maxLength = 0;
	uint pos = 0;
	while (pos < text.size()) {
		char c = text[pos++];
		bool newLine = false;
		if (c == '$') {
			breakPos = pos;
			newLine = true;
		} else {
			if (c == ' ')
				breakPos = pos;
			if (++count == width) {
				if (breakPos < 0)
					return;
				newLine = true;
			}
		}

		if (newLine) {
			// The length includes the space or the '$'
			maxLength = MAX<int>(maxLength, breakPos - lineStart);
			lines.push_back(text.substr(lineStart, breakPos - 1 - lineStart));
			pos = lineStart = breakPos;
			breakPos = -1;
			count = 0;
		}
	}

	++count;
	maxLength = MAX<int>(maxLength, pos - lineStart);
	lines.push_back(text.substr(lineStart));
	if (!maxLength || maxLength < count)
		maxLength = count;
	_messageMaxLineLength = maxLength;

	int16 height = lines.size() * 10 + 5;
	int16 boxWidth = 5 * maxLength;
	if (_centerMessage) {
		dx -= height / 2;
		cx = 160 - boxWidth / 2;
	}

	drawMessageBox(dx, cx, height, boxWidth);
	for (uint i = 0; i < lines.size(); ++i) {
		int16 y = dx + 3 + 10 * i;
		drawMessageText(_surfaceF, lines[i], cx + 4, y + 1, 0);
		drawMessageText(_surfaceF, lines[i], cx + 3, y, 0xFF);
	}

	_dirtyY = dx;
	_dirtyX = cx;
	_dirtyHeight = height;
	_dirtyWidth = boxWidth;
	opCOPYFB(dx, cx, height, boxWidth);
}

/**
 * @brief Message background on F: black once if _blitOpaqueOnce, else the transparency. Framed if _displayMessageRect
 */
void CastlxEngine::drawMessageBox(int16 y, int16 x, int16 height, int16 width) {
	if (_blitOpaqueOnce) {
		fillRect(_surfaceF, y, x, height, width, 0);
		_blitOpaqueOnce = 0;
	} else {
		blendRect(_surfaceF, y, x, height, width);
	}

	if (!_displayMessageRect)
		return;

	fillRect(_surfaceF, y, x + 1, 1, width - 2, 0xFF);
	fillRect(_surfaceF, y + height - 1, x + 1, 1, width - 2, 0xFF);
	fillRect(_surfaceF, y + 1, x, height - 2, 1, 0xFF);
	fillRect(_surfaceF, y + 1, x + width - 1, height - 2, 1, 0xFF);
}

/**
 * @brief Show a message centered on (160, dx)
 */
void CastlxEngine::showCenteredMessage(byte width, const Common::String &text, int16 cx, int16 dx) {
	_centerMessage = true;
	showMessage(width, text, cx, dx);
}

/**
 * @brief Draw a message on the visible page, without flickering: it is drawn on the hidden one, which is shown meanwhile
 */
void CastlxEngine::showMessage(byte width, const Common::String &text, int16 cx, int16 dx) {
	debugC(5, kDebugScript, "showMessage");

	Graphics::Surface *back = _surfaceF;

	switchSurfaceBuffers();
	waitRetrace();
	drawMessage(width, text, cx, dx);
	_centerMessage = false;
	switchSurfaceBuffers();
	waitRetrace();

	_surfaceF = back;

	// Remember the area for eraseMessage
	if (_lastQueueSlot >= 0) {
		DisplayStringQueue &entry = _displayStringList[_lastQueueSlot];
		entry._rectY = _dirtyY;
		entry._rectX = _dirtyX;
		entry._rectHeight = _dirtyHeight;
		entry._rectWidth = _dirtyWidth;
		_lastQueueSlot = -1;
	}
}

void CastlxEngine::setCopyRect(int16 y, int16 x, int16 height, int16 width) {
	_opCopyY = y;
	_opCopyX = x;
	_opCopyHeight = height;
	_opCopyWidth = width;
}

/**
 * @brief Read the Y X HEIGHT WIDTH parameters of a COPYxx opcode
 */
void CastlxEngine::parseCopyRect(byte **buffer) {
	skipNoiseInString(buffer);
	_opCopyY = parseString(buffer);
	skipNoiseInString(buffer);
	_opCopyX = parseString(buffer);
	skipNoiseInString(buffer);
	_opCopyHeight = parseString(buffer);
	skipNoiseInString(buffer);
	_opCopyWidth = parseString(buffer);
}

void CastlxEngine::clearDirtyRect() {
	_dirtyY = _dirtyX = _dirtyHeight = _dirtyWidth = 0;
}

/**
 * @brief Copy the _opCopy rectangle (320x400 coordinates) from src to dest
 * @note Negative positions are clipped like in the original. Clipping to the surface is an addition.
 */
void CastlxEngine::opCopySurface(Graphics::Surface *src, Graphics::Surface *dest) {
	debugC(5, kDebugGraphics, "opCopySurface y %d x %d h %d w %d", _opCopyY, _opCopyX, _opCopyHeight, _opCopyWidth);

	if (_opCopyX < 0) {
		_opCopyWidth += _opCopyX;
		_opCopyX = 0;
		if (_opCopyWidth < 0)
			_opCopyWidth = 1;
	}
	if (_opCopyY < 0) {
		_opCopyHeight += _opCopyY;
		_opCopyY = 0;
		if (_opCopyHeight < 0)
			_opCopyHeight = 1;
	}

	int maxY = MIN<int>(_opCopyY + _opCopyHeight, 400);
	int maxX = MIN<int>(_opCopyX + _opCopyWidth, 320);
	if (maxX <= _opCopyX || maxY <= _opCopyY)
		return;

	int byteWidth = (maxX - _opCopyX) * 2;
	for (int y = _opCopyY; y < maxY; ++y)
		memcpy(dest->getBasePtr(_opCopyX * 2, y), src->getBasePtr(_opCopyX * 2, y), byteWidth);
}

void CastlxEngine::setSpriteBlitBoundaries(int16 type) {
	debugC(5, kDebugGraphics, "setSpriteBlitBoundaries");

	if (type == _boundaryType)
		return;

	switch (type) {
	case 0:
		_blitBoundaryMinY = 0;
		_blitBoundaryMaxY = 400;
		break;
	case 1:
		_blitBoundaryMinY = 0;
		_blitBoundaryMaxY = 152;
		break;
	case 2:
		_blitBoundaryMinY = 0;
		_blitBoundaryMaxY = 82;
		break;
	case 3:
		_blitBoundaryMinY = 100;
		_blitBoundaryMaxY = 182;
		break;
	default:
		return;
	}
	_blitBoundaryMinX = 0;
	_blitBoundaryMaxX = 320;
	_boundaryType = type;
}

/**
 * @brief Find a sprite in a bank and read its NEXT header
 * @param data Set to the first pixel byte (planar data, 4 planes of height * width / 4 bytes)
 * @return false if the sprite has no NEXT header
 */
bool CastlxEngine::getSpriteHeader(int16 bank, int16 spriteId, byte **data, int16 &posY, int16 &posX, int16 &height, int16 &width) {
	byte *bankPtr = _spritePtr[bank - 1];
	if (!bankPtr)
		error("getSpriteHeader - sprite bank %d not loaded", bank);

	byte *entry = &bankPtr[8 * (spriteId & 0x7FFF)];
	// 32-bit offset: low word, then high word
	uint32 offset = READ_LE_UINT16(entry) + (READ_LE_UINT16(entry + 2) << 16);
	height = READ_LE_INT16(entry + 4);
	width = READ_LE_INT16(entry + 6);
	posY = posX = 0;

	byte *sprite = &bankPtr[offset];
	*data = sprite;
	// The bytes are 'TXEN' in the file
	if (READ_LE_UINT32(sprite) != MKTAG('N', 'E', 'X', 'T'))
		return false;

	posY = READ_LE_INT16(sprite + 4);
	posX = READ_LE_INT16(sprite + 6);
	height = READ_LE_INT16(sprite + 8);
	width = READ_LE_INT16(sprite + 10);
	*data = sprite + 12;
	return true;
}

/**
 * @brief Blit a sprite on _surfaceF. Position = SpriteCtrl position + header offset.
 * @note Only the default (transparent color 0) mode is implemented
 */
void CastlxEngine::blitSpriteCtrlOnSurfaceF(SpriteCtrl *spriteCtrl) {
	debugC(5, kDebugGraphics, "blitSpriteCtrlOnSurfaceF");
	setSpriteBlitBoundaries(spriteCtrl->_boundaryType);

	byte *curPtr;
	int16 offY, offX, height, width;
	if (getSpriteHeader(spriteCtrl->_spriteBank, spriteCtrl->_spriteId, &curPtr, offY, offX, height, width)) {
		spriteCtrl->_param1 += offY;
		spriteCtrl->_param2 += offX;
	}

	// _blitOpaqueOnce: opaque blit, color 0 included. Reset after use, like the original
	bool opaque = _blitOpaqueOnce != 0;
	_blitOpaqueOnce = 0;

	// _blitDissolveOnce: only the pixels whose entry in a random table is 0 are drawn
	byte dissolveTable[256];
	bool dissolve = !opaque && _blitDissolveOnce;
	_blitDissolveOnce = 0;
	if (dissolve) {
		for (int i = 0; i < 256; ++i)
			dissolveTable[i] = getRandom(_dissolveLevel);
	}
	byte pixelCount = 0;

	int16 posY = spriteCtrl->_param1;
	int16 posX = spriteCtrl->_param2;
	int planeWidth = width / 4;

	for (int plane = 0; plane < 4; ++plane) {
		for (int y = 0; y < height; ++y) {
			int destY = posY + y;
			for (int x = 0; x < planeWidth; ++x) {
				uint8 c = *curPtr++;
				int destX = posX + 4 * x + plane;
				if (dissolve && c && dissolveTable[++pixelCount])
					continue;
				if ((!c && !opaque) || destY < _blitBoundaryMinY || destY >= _blitBoundaryMaxY || destX < _blitBoundaryMinX || destX >= _blitBoundaryMaxX)
					continue;
				byte *dest = (byte *)_surfaceF->getBasePtr(destX * 2, destY);
				dest[0] = dest[1] = c;
			}
		}
	}
}

// ax = sprite Idx, bx = sprite bank
void CastlxEngine::setSpriteCtrlAndBlitOnSurfaceF(int16 ax, int16 bx, int16 cx, uint16 dx) {
	debugC(5, kDebugGraphics, "setSpriteCtrlAndBlitOnSurfaceF ax %d bx %d cx %d dx %d", ax, bx, cx, dx);
	_spriteCtrl._boundaryType = _boundaryType;
	_spriteCtrl._param1 = dx;
	_spriteCtrl._param2 = cx;
	_spriteCtrl._spriteId = ax;
	_spriteCtrl._spriteBank = bx;

	blitSpriteCtrlOnSurfaceF(&_spriteCtrl);
}

// ax = sprite Idx, bx = sprite bank
void CastlxEngine::setSpriteCtrlAndBlitOnSurfaceV(int16 ax, int16 bx, int16 cx, int16 dx) {
	Graphics::Surface *tmpSurface = _surfaceF;
	_surfaceF = _surfaceV;
	setSpriteCtrlAndBlitOnSurfaceF(ax, bx, cx, dx);
	_surfaceF = tmpSurface;	
}

/**
 * @brief Initialize display
 * The original is using a parameter as this function is also used in opRESO.
 * As this opcode isn't used in the game, I only considered the value used in
 * start(), which is 1. The is used to access multiple arrays in order to
 * set a 640x400 ModeX display.
*/
void CastlxEngine::initDisplayMode() {
	_surfaceF = new Graphics::Surface();
	_surfaceF->create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
	_surfaceV = new Graphics::Surface();
	_surfaceV->create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
	_surfaceB = new Graphics::Surface();
	_surfaceB->create(640, 400, Graphics::PixelFormat::createFormatCLUT8());
}

void CastlxEngine::switchSurfaceBuffers() {
	debugC(5, kDebugGraphics, "SwitchSurfaceBuffers");
	SWAP(_surfaceF, _surfaceV);
	presentScreen(true);
}

/**
 * @brief Fill a rectangle (320x400 coordinates). Used by CLEARV/CLEARF with color 0
 */
void CastlxEngine::fillRect(Graphics::Surface *surface, int16 y, int16 x, int16 height, int16 width, byte color) {
	int minY = MAX<int>(y, 0), maxY = MIN<int>(y + height, 400);
	int minX = MAX<int>(x, 0), maxX = MIN<int>(x + width, 320);
	for (int curY = minY; curY < maxY; ++curY) {
		if (maxX > minX)
			memset(surface->getBasePtr(minX * 2, curY), color, (maxX - minX) * 2);
	}
}

/**
 * @brief Darken a rectangle with the transparency mapping (TRANSV/TRANSF)
 */
void CastlxEngine::blendRect(Graphics::Surface *surface, int16 y, int16 x, int16 height, int16 width) {
	int minY = MAX<int>(y, 0), maxY = MIN<int>(y + height, 400);
	int minX = MAX<int>(x, 0), maxX = MIN<int>(x + width, 320);
	for (int curY = minY; curY < maxY; ++curY) {
		byte *ptr = (byte *)surface->getBasePtr(minX * 2, curY);
		for (int i = 0; i < (maxX - minX) * 2; ++i)
			ptr[i] = _blending1Map[ptr[i]];
	}
}

void CastlxEngine::drawHorLine(Graphics::Surface *surface, int16 y, int16 x, int16 length, byte color) {
	fillRect(surface, y, x, 1, length, color);
}

void CastlxEngine::drawVertLine(Graphics::Surface *surface, int16 y, int16 x, int16 length, byte color) {
	fillRect(surface, y, x, length, 1, color);
}

/**
 * @brief Cleared (if _blitOpaqueOnce) or darkened panel on V, with a white frame
 */
void CastlxEngine::drawPanelV(int16 y, int16 x, int16 height, int16 width) {
	if (_blitOpaqueOnce) {
		fillRect(_surfaceV, y, x, height, width, 0);
		_blitOpaqueOnce = 0;
	} else {
		blendRect(_surfaceV, y, x, height, width);
	}

	drawHorLine(_surfaceV, y, x + 1, width - 2, 0xFF);
	drawHorLine(_surfaceV, y + height - 1, x + 1, width - 2, 0xFF);
	drawVertLine(_surfaceV, y + 1, x, height - 2, 0xFF);
	drawVertLine(_surfaceV, y + 1, x + width - 1, height - 2, 0xFF);
}

/**
 * @brief White frame on V (selected action)
 */
void CastlxEngine::drawFrameV(int16 y, int16 x, int16 height, int16 width) {
	drawHorLine(_surfaceV, y, x, width, 0xFF);
	drawHorLine(_surfaceV, y + height - 1, x, width, 0xFF);
	drawVertLine(_surfaceV, y, x, height, 0xFF);
	drawVertLine(_surfaceV, y, x + width, height, 0xFF);
}

/**
 * @brief Text centered on V, with the 8x8 label font
 */
void CastlxEngine::drawCenteredTextV(const Common::String &text, int16 y) {
	int16 x = 160 - 4 * text.size();
	for (uint i = 0; i < text.size(); ++i, x += 8) {
		byte chr = (byte)text[i] & 0x7F;
		for (int row = 0; row < 8; ++row) {
			if (y + row < 0 || y + row >= 400)
				continue;
			for (int col = 0; col < 8; ++col) {
				int curX = x + col;
				if ((kLabelFont[chr][row] & (0x80 >> col)) && curX >= 0 && curX < 320) {
					byte *ptr = (byte *)_surfaceV->getBasePtr(curX * 2, y + row);
					ptr[0] = ptr[1] = 0xFF;
				}
			}
		}
	}
}

/**
 * @brief Restore the area under the software cursor, bigger when an object is selected
 */
void CastlxEngine::eraseMouseCursor() {
	if (!_selectedObjectFlags) {
		setCopyRect(_oldMousePosY, _oldMousePosX, 11, 6);
	} else {
		// Bigger cursor when an inventory object is selected
		setCopyRect(_oldMousePosY - 1, _oldMousePosX - 1, 17, 10);
	}
	// ScummVM uses a system cursor, this is only kept for fidelity
	opCopySurface(_surfaceB, _surfaceV);
}

/**
 * @brief Show _currentPalette scaled by level/256. At 0, _currentPalette is cleared too
 */
void CastlxEngine::fadePaletteStep(int level) {
	int start = _paletteFctStart * 3;
	int size = _paletteFctCounter * 3;
	for (int i = start; i < start + size; ++i)
		_fadePalette[i] = (_currentPalette[i] * level) >> 8;

	setPartialPalette(_fadePalette);
	if (!level)
		memset(_currentPalette + start, 0, size);
}

/**
 * @brief _currentPalette = src scaled by level/256, then show it
 */
void CastlxEngine::setScaledPalette(const byte *src, int level) {
	int start = _paletteFctStart * 3;
	int size = _paletteFctCounter * 3;
	for (int i = 0; i < size; ++i)
		_currentPalette[start + i] = (src[i] * level) >> 8;

	setPartialPalette(_currentPalette);
}

/**
 * @brief Inverted grey palette for the first 219 colors, the others are kept
 */
void CastlxEngine::setNegativeGrayPalette() {
	for (int i = 0; i < 219; ++i) {
		byte value = MAX(MAX(_currentPalette[i * 3], _currentPalette[i * 3 + 1]), _currentPalette[i * 3 + 2]);
		_fadePalette[i * 3] = _fadePalette[i * 3 + 1] = _fadePalette[i * 3 + 2] = (byte)(-value);
	}
	memcpy(_fadePalette + 219 * 3, _currentPalette + 219 * 3, (256 - 219) * 3);

	waitRetrace();
	memcpy(_currentPalette, _fadePalette, 768);
	setPartialPalette(_currentPalette);
}

/**
 * @brief Progressive fade: red goes to the brightest component, green and blue to 0. Color 255 is kept
 */
void CastlxEngine::fadeToRedPalette() {
	memcpy(_loadedPalette, _currentPalette, 768);
	for (int level = 0; level <= 256 && !shouldQuit(); ++level) {
		for (int i = 0; i < 255; ++i) {
			const byte *src = _loadedPalette + i * 3;
			int maxValue = MAX(MAX(src[0], src[1]), src[2]);
			_fadePalette[i * 3] = src[0] - (((src[0] - maxValue) * level) >> 8);
			_fadePalette[i * 3 + 1] = src[1] - ((src[1] * level) >> 8);
			_fadePalette[i * 3 + 2] = src[2] - ((src[2] * level) >> 8);
		}
		memcpy(_fadePalette + 255 * 3, _loadedPalette + 255 * 3, 3);

		waitRetrace();
		memcpy(_currentPalette, _fadePalette, 768);
		setPartialPalette(_currentPalette);
	}
}

/**
 * @brief Show the sprites drawn on F, keeping the last message (dirty rectangle) visible
 */
void CastlxEngine::showFrame() {
	opCOPYFB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
	opCOPYVF(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);

	switchSurfaceBuffers();
	waitRetrace();
	opCOPYBF(0, 0, 400, 320);
	opCOPYVB(_dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth);
	clearDirtyRect();
}

void CastlxEngine::drawRoomSpriteAndShow(int idx) {
	drawRoomSprite(idx);
	showFrame();
}

/**
 * @brief Draw sprite 'param' of bank 1 at its own position on F, then save its area in B
 */
void CastlxEngine::drawRoomSprite(int param) {
	opAFFSPRITEF(param, 1, 0, 0);

	byte *data;
	int16 posY, posX, height, width;
	getSpriteHeader(1, param, &data, posY, posX, height, width);
	opCOPYFB(posY, posX & 0xFFC, height, (width + 7) & 0xFFC);
}

/**
 * @brief Draw a room sprite on V in 16 steps, more of its pixels at each step, then copy it to F and B
 */
void CastlxEngine::revealSprite(int idx) {
	for (int level = 15; level >= 0; --level) {
		_dissolveLevel = level;
		waitSlowTicks(1);
		waitRetrace();
		if (level)
			_blitDissolveOnce = 1;
		setSpriteCtrlAndBlitOnSurfaceV(idx, 1, 0, 0);
	}

	byte *data;
	int16 y, x, height, width;
	if (getSpriteHeader(1, idx, &data, y, x, height, width)) {
		x &= ~3;
		width = (width + 7) & ~3;
		opCOPYVF(y, x, height, width);
		opCOPYFB(y, x, height, width);
	}
}

} // End of namespace Castlx
