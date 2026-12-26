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

#include "common/keyboard.h"
#include "common/stream.h"
#include "common/textconsole.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Buttons of the code screen: x0, y0, x1, y1. A click is a press and a release both strictly
// inside the rect.
enum CodeButton {
	kCodeButtonKeyboard = 0,
	kCodeButtonDecode = 1,
	kCodeButtonRooms = 2,
	kCodeButtonExit = 3,
	kCodeButtonCount = 4
};

static const int16 kCodeButtonRects[kCodeButtonCount][4] = {
	{ 205, 261, 385, 351 },
	{ 385, 286, 453, 353 },
	{ 0, 363, 639, 480 },
	{ 10, 10, 639, 260 }
};

// Room icons (the travel numbers of the panel), 3 per column
static const int kCodeIconCount = 29;
static const int16 kCodeIconW = 64;
static const int16 kCodeIconH = 39;
static const int16 kCodeIconY = 363;

// Original code_enter: the code screen screens\codeNN.fi1 (NN = view), with the code file of the
// current room
void BlueIceEngine::codeEnter(int16 view) {
	_codeView = view;
	_codeScreenName = Common::String::format("screens\\code%02d.fi1", view);
	fi1LoadScreen(_codeScreenName.c_str(), 240, 0, 0, false, false);
	screenSetPalette(_fi1Palette, 240);

	codeLoad(_room);
	codeRun();
}

// codeNN.rik (NN = room) is read as it is: it is only decoded by the word typed
bool BlueIceEngine::codeLoad(int16 room) {
	memset(_codeBuf, 0, sizeof(_codeBuf));
	Common::String name = Common::String::format("code%02d.rik", room);
	Common::SeekableReadStream *file = openEither(name.c_str());
	if (!file) {
		warning("codeLoad: unable to open %s", name.c_str());
		return false;
	}
	file->read(_codeBuf, MIN<int64>(file->size(), sizeof(_codeBuf)));
	delete file;
	return true;
}

// The code data, as its view shows it, and the icons of the visited rooms
void BlueIceEngine::codeDrawData() {
	codeDumpHex(17, 15);
	if (_codeView == 0)
		codeDumpChars(338, 15);
	if (_codeView == 1)
		codeDrawLines(0);
	if (_codeView == 2)
		codeDrawPicture();

	for (int i = 0; i < kCodeIconCount; i++) {
		if (_roomVisited[i])
			imgDraw(_panel[19 + i], (i / 3) * kCodeIconW, kCodeIconY + (i % 3) * kCodeIconH, false);
	}
}

// Original code_run
void BlueIceEngine::codeRun() {
	_codeRoom = _room;
	bool done = false;

	codeDrawData();
	if (_codeText[0])
		textPrint(_codeText, 10, 307, 0, 0, 187);
	screenUpdateAll();

	do {
		// The original also reads a key here, and ignores it
		handleEvents();
		waitTimerTick();

		if (_mouseButtons & 1) {
			int16 pressX = _mouseX;
			int16 pressY = _mouseY;
			while ((_mouseButtons & 1) && !shouldQuit()) {
				handleEvents();
				waitTimerTick();
			}
			int16 releaseX = _mouseX;
			int16 releaseY = _mouseY;

			for (int i = 0; i < kCodeButtonCount; i++) {
				const int16 *r = kCodeButtonRects[i];
				if (r[0] < pressX && r[0] < releaseX && r[2] > releaseX && r[2] > pressX &&
				    r[1] < pressY && r[1] < releaseY && r[3] > releaseY && r[3] > pressY) {
					codeButton(i, releaseX, releaseY, done);
					break;
				}
			}
		}
	} while (!(_mouseButtons & 2) && !done && !shouldQuit());

	// Wait for the right button to be released
	while ((_mouseButtons & 2) && !shouldQuit())
		handleEvents();
}

void BlueIceEngine::codeButton(int button, int16 x, int16 y, bool &done) {
	switch (button) {
	case kCodeButtonKeyboard:
		codeKeyboard();
		flushMouseClicks();
		break;
	case kCodeButtonDecode:
		flicPlayFile("key.fli", 161, 216, false);
		codeTv();
		break;
	case kCodeButtonRooms: {
		// The code file of a visited room. Unlike the first display, the typed word is not
		// printed again.
		int16 room = (x / kCodeIconW) * 3 + (y - kCodeIconY) / kCodeIconH;
		if (room < 0 || room >= kRoomCount || !_roomVisited[room])
			break;
		_codeRoom = room;
		codeLoad(room);
		fi1LoadScreen(_codeScreenName.c_str(), 240, 0, 0, true, false);
		codeDrawData();
		screenUpdateAll();
		break;
	}
	case kCodeButtonExit:
		done = true;
		break;
	default:
		break;
	}
}

// The typed word over a blank keyboard display
void BlueIceEngine::codeKeyboardDraw() {
	imgLoadDraw("keyblnk.img", 254, 311, false);
	if (_codeText[0])
		textPrint(_codeText, 10, 307, 0, 0, 187);
	// Like the original, a rect that goes past the screen
	screenUpdateRect(255, 310, 385, 330);
}

// Original code_keyboard: a new word is typed with the keyboard (letters, space and '.'),
// Backspace erases, Return ends it. It ends too at 17 characters or once the text reaches
// x = 367. A '-' cursor blinks every 11 timer ticks, and the typed characters are only drawn
// with it.
void BlueIceEngine::codeKeyboard() {
	int len = 0;
	bool cursorOn = false;
	int ticks = 0;
	_textX = 0;
	memset(_codeText, 0, sizeof(_codeText));

	fi1LoadScreen(_codeScreenName.c_str(), 240, 0, 0, true, false);
	codeDrawData();
	screenUpdateAll();

	do {
		handleEvents();
		if (_lastChar) {
			uint16 c = _lastChar;
			_lastChar = 0;
			if (c == Common::ASCII_RETURN)
				c = 0;
			if (c == Common::ASCII_BACKSPACE) {
				if (len) {
					len--;
					_codeText[len] = 0;
				}
			} else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == ' ' || c == '.') {
				_codeText[len++] = (char)c;
			}
			if (c == 0)
				len = kCodeTextMax;
		} else {
			waitTimerTick();
			if (ticks++ >= 10) {
				ticks = 0;
				if (cursorOn) {
					_codeText[len] = '-';
					codeKeyboardDraw();
					_codeText[len] = 0;
					cursorOn = false;
				} else {
					cursorOn = true;
					codeKeyboardDraw();
				}
			}
		}
	} while (len < kCodeTextMax && _textX < 367 && !shouldQuit());

	flushMouseClicks();
	_codeText[len] = 0;
	codeKeyboardDraw();
}

// Original code_tv: the typed word becomes the name of the room of the code file, and the data is
// XORed with it, like rik_decrypt (so decoding twice with the same word restores it). In the
// picture view, the result becomes a TV picture, shown in screen 1 of the room 28 wall.
void BlueIceEngine::codeTv() {
	int len = strlen(_codeText);
	byte k = 0;
	for (int i = 0; i < len; i++)
		k += (byte)_codeText[i];

	if (_codeRoom >= 0 && _codeRoom < kRoomNameCount)
		memcpy(_roomNames[_codeRoom], _codeText, kRoomNameSize);

	// With no word, the original goes on reading the bytes after it (zeros here)
	int pos = 0;
	for (int i = 0; i < kTvPictureSize; i++) {
		_codeBuf[i] ^= k;
		pos++;
		if (pos == len)
			pos = 0;
		if (pos < kCodeTextSize)
			k += (byte)_codeText[pos];
	}

	fi1LoadScreen(_codeScreenName.c_str(), 240, 0, 0, true, false);
	codeDumpHex(17, 15);
	if (_codeView == 0)
		codeDumpChars(338, 15);
	if (_codeView == 1)
		codeDrawLines(0);
	if (_codeView == 2) {
		codeDrawPicture();
		if (_codeRoom >= 0 && _codeRoom < kRoomNameCount) {
			memcpy(_tvImages[_codeRoom], _codeBuf, kTvPictureSize);
			_tvImageMade[_codeRoom] = true;
			_tvPicture[1] = _codeRoom + 1;
			_vars[kVarTvSlot] = 1;
			_tvSlotOn[1] = 1;
		}
	}

	if (_codeText[0])
		textPrint(_codeText, 10, 307, 0, 0, 187);

	for (int i = 0; i < kCodeIconCount; i++) {
		if (_roomVisited[i])
			imgDraw(_panel[19 + i], (i / 3) * kCodeIconW, kCodeIconY + (i % 3) * kCodeIconH, false);
	}
	screenUpdateAll();
}

// Original font_drawHexByte: two hex digits, 8 pixels apart
void BlueIceEngine::fontDrawHexByte(byte b, int16 x, int16 y) {
	static const char kHex[] = "0123456789ABCDEF";
	fontDrawChar(kHex[b >> 4], x, y);
	fontDrawChar(kHex[b & 0x0F], x + 8, y);
}

// Original code_dumpHex: the first 256 bytes as a 16 x 16 grid of hex bytes
void BlueIceEngine::codeDumpHex(int16 x, int16 y) {
	for (int row = 0; row < 16; row++) {
		for (int col = 0; col < 16; col++)
			fontDrawHexByte(_codeBuf[row * 16 + col], x + col * 18, y + row * 16);
	}
}

// Original code_dumpChars: the first 256 bytes as a 16 x 16 grid of characters (7 bits)
void BlueIceEngine::codeDumpChars(int16 x, int16 y) {
	for (int row = 0; row < 16; row++) {
		for (int col = 0; col < 16; col++)
			fontDrawChar(_codeBuf[row * 16 + col] & 0x7F, x + col * 18, y + row * 16);
	}
}

// Original code_drawLines: the bytes are the x, y points of a polyline, offset by (351, 15),
// in colour 0xFE. count bytes are used, 0 meaning 254.
void BlueIceEngine::codeDrawLines(int16 count) {
	if (count == 0)
		count = 0xFE;
	for (int i = 0; i < count; i += 2) {
		gfxDrawLine(_codeBuf[i] + 351, _codeBuf[i + 1] + 15, _codeBuf[i + 2] + 351, _codeBuf[i + 3] + 15, 0xFE);
	}
}

// Original code_drawPicture: the data as an 80x40 picture at (446, 112)
void BlueIceEngine::codeDrawPicture() {
	spriteDrawSaveBg(_codeBuf, 446, 112, 80, 40, nullptr);
}

// Original gfx_drawLine: Bresenham line. The last point is not drawn (unless the line is a
// single point).
void BlueIceEngine::gfxDrawLine(int16 x0, int16 y0, int16 x1, int16 y1, byte color) {
	int16 dx = x1 - x0;
	int16 dy = y1 - y0;
	bool steep = ABS(dy) >= ABS(dx);
	int16 x, y, endX, endY, step, err, inc, max;

	if (!steep) {
		if (dx < 0) {
			x = x1; y = y1; endX = x0; endY = y0;
			step = (dy > 0) ? -1 : 1;
		} else {
			x = x0; y = y0; endX = x1; endY = y1;
			step = (dy > 0) ? 1 : -1;
		}
		err = ABS(dx / 2);
		inc = ABS(dy);
		max = ABS(dx);
	} else {
		if (dy < 0) {
			x = x1; y = y1; endX = x0; endY = y0;
			step = (dx > 0) ? -1 : 1;
		} else {
			x = x0; y = y0; endX = x1; endY = y1;
			step = (dx > 0) ? 1 : -1;
		}
		err = ABS(dy / 2);
		inc = ABS(dx);
		max = ABS(dy);
	}

	if (endX == x && y == endY) {
		gfxPlot(x, y, color);
		return;
	}

	do {
		gfxPlot(x, y, color);
		if (!steep) {
			x++;
			err += inc;
			if (max <= err) {
				err -= max;
				y += step;
			}
		} else {
			y++;
			err += inc;
			if (max <= err) {
				err -= max;
				x += step;
			}
		}
	} while (endX > x || y < endY);
}

// Original gfx_plot. Not in the original: clipped to the screen.
void BlueIceEngine::gfxPlot(int16 x, int16 y, byte color) {
	if (x < 0 || y < 0 || x >= _screen.w || y >= _screen.h)
		return;
	*(byte *)_screen.getBasePtr(x, y) = color;
}

} // End of namespace BlueIce
