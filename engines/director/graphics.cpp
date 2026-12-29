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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/system.h"
#include "common/memstream.h"
#include "graphics/macgamma.h"
#include "graphics/paletteman.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/images.h"
#include "director/picture.h"
#include "director/shape-mask.h"
#include "director/castmember/bitmap.h"

namespace Director {

#include "director/graphics-data.h"

/**
 * Used to upgrade to 32-bit color if required.
 **/
uint32 DirectorEngine::transformColor(uint32 color) {
	if (_pixelformat.bytesPerPixel == 1)
		return color;

	// A palette index can never exceed 0xff (max 256 colors); a larger value
	// must be a packed RGB int from a Lingo color assignment (e.g. rgb()).
	if (color > 0xff)
		return _wm->findBestColor((color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff);

	return _wm->findBestColor(_currentPalette[color * 3], _currentPalette[color * 3 + 1], _currentPalette[color * 3 + 2]);
}

int DirectorEngine::getColorIndex(uint32 color) {
	if (_pixelformat.bytesPerPixel == 1)
		return color;

	byte r, g, b;
	_pixelformat.colorToRGB(color, r, g, b);
	color = _pixelformat.RGBToColor(r, g, b);

	// shortcut: of equal colors in the palette it is always the same one, as in
	// Director for RGB colors: 0, which is white, or else the last. Sprites would
	// have to keep the index they were given.
	if (transformColor(0) == color)
		return 0;
	for (int i = 255; i > 0; i--)
		if (transformColor(i) == color)
			return i;

	// The palette has changed since
	return findColorIndex(r, g, b);
}

int DirectorEngine::findColorIndex(byte r, byte g, byte b) const {
	int result = 0;
	int best = std::numeric_limits<int>::max();

	// Of equal ones it is 0, which is white, or else the last
	for (int i = 0; i < 256 && (best || result); i++) {
		const int dr = _currentPalette[i * 3] - r, dg = _currentPalette[i * 3 + 1] - g, db = _currentPalette[i * 3 + 2] - b;
		const int distance = dr * dr + dg * dg + db * db;
		if (distance <= best) {
			best = distance;
			result = i;
		}
	}

	return result;
}

void DirectorEngine::loadPatterns() {
	for (int i = 0; i < ARRAYSIZE(director3Patterns); i++)
		_director3Patterns.push_back(director3Patterns[i]);

	for (int i = 0; i < ARRAYSIZE(director3QuickDrawPatterns); i++)
		_director3QuickDrawPatterns.push_back(director3QuickDrawPatterns[i]);

	// We must set it here for correct work of BITDDecoder.
	// It is set later in Director properly
	_pixelformat = Graphics::PixelFormat::createFormatCLUT8();

	for (int i = 0; i < ARRAYSIZE(builtinTiles); i++) {
		Common::MemoryReadStream stream(builtinTiles[i].ptr, builtinTiles[i].size);

		auto decoder = new BITDDecoder(builtinTiles[i].w, builtinTiles[i].h, 8, builtinTiles[i].w, macPalette, kFileVer300);
		decoder->loadStream(stream);
		_builtinTiles[i].img = new Picture(*decoder);
		delete decoder;

		_builtinTiles[i].rect = Common::Rect(0, 0, builtinTiles[i].w, builtinTiles[i].h);
	}
}

Graphics::MacPatterns &DirectorEngine::getPatterns() {
	// TOOD: implement switch and other version patterns. (use getVersion());
	return _director3QuickDrawPatterns;
}

Picture *DirectorEngine::getTile(int num) {
	TilePatternEntry *tile = &getCurrentMovie()->getCast()->_tiles[num];

	if (tile->bitmapId.isNull())
		return _builtinTiles[num].img;

	CastMember *member = getCurrentMovie()->getCastMember(tile->bitmapId);

	if (!member) {
		warning("BUILDBOT: DirectorEngine::getTile(%d) VWTL refers to non-existing cast %s", num,
				tile->bitmapId.asString().c_str());

		return _builtinTiles[num].img;
	}

	if (member->_type != kCastBitmap) {
		warning("BUILDBOT: DirectorEngine::getTile(%d) VWTL refers to incorrect cast %s type %s", num,
				tile->bitmapId.asString().c_str(), castType2str(member->_type));

		return _builtinTiles[num].img;
	}

	return ((BitmapCastMember *)member)->_picture;
}

const Common::Rect &DirectorEngine::getTileRect(int num) {
	TilePatternEntry *tile = &getCurrentMovie()->getCast()->_tiles[num];

	if (tile->bitmapId.isNull())
		return _builtinTiles[num].rect;

	return tile->rect;
}

void DirectorEngine::loadDefaultPalettes() {
	_loadedPalettes[CastMemberID(kClutSystemMac, -1)] = PaletteV4(CastMemberID(kClutSystemMac, -1), macPalette, 256);
	_loadedPalettes[CastMemberID(kClutRainbow, -1)] = PaletteV4(CastMemberID(kClutRainbow, -1), rainbowPalette, 256);
	_loadedPalettes[CastMemberID(kClutGrayscale, -1)] = PaletteV4(CastMemberID(kClutGrayscale, -1), grayscalePalette, 256);
	_loadedPalettes[CastMemberID(kClutPastels, -1)] = PaletteV4(CastMemberID(kClutPastels, -1), pastelsPalette, 256);
	_loadedPalettes[CastMemberID(kClutVivid, -1)] = PaletteV4(CastMemberID(kClutVivid, -1), vividPalette, 256);
	_loadedPalettes[CastMemberID(kClutNTSC, -1)] = PaletteV4(CastMemberID(kClutNTSC, -1), ntscPalette, 256);
	_loadedPalettes[CastMemberID(kClutMetallic, -1)] = PaletteV4(CastMemberID(kClutMetallic, -1), metallicPalette, 256);
	_loadedPalettes[CastMemberID(kClutWeb216, -1)] = PaletteV4(CastMemberID(kClutWeb216, -1), web216Palette, 256);
	_loadedPalettes[CastMemberID(kClutVGA, -1)] = PaletteV4(CastMemberID(kClutVGA, -1), vgaPalette, 256);
	_loadedPalettes[CastMemberID(kClutSystemWin, -1)] = PaletteV4(CastMemberID(kClutSystemWin, -1), winPalette, 256);
	_loadedPalettes[CastMemberID(kClutSystemWinD5, -1)] = PaletteV4(CastMemberID(kClutSystemWinD5, -1), winD5Palette, 256);
}

PaletteV4 *DirectorEngine::getPalette(CastMemberID id) {
	if (id.isNull())
		return nullptr;

	// Reference to internal palettes
	if (id.member < 0)
		id.castLib = -1; // Ensure we use the default palette set

	if (!_loadedPalettes.contains(id)) {
		warning("DirectorEngine::getPalette(): Palette %s not found, hash %x", id.asString().c_str(), id.hash());
		return nullptr;
	}

	return &_loadedPalettes[id];
}

bool DirectorEngine::hasPalette(CastMemberID id) {
	// Reference to internal palettes
	if (id.member < 0)
		id.castLib = -1; // Ensure we use the default palette set

	return _loadedPalettes.contains(id);
}

void DirectorEngine::addPalette(CastMemberID &id, const byte *palette, int length) {
	if (id.castLib < 0) {
		warning("DirectorEngine::addPalette(): Negative cast library ids reserved for default palettes");
		return;
	} else if (_loadedPalettes.contains(id)) {
		delete[] _loadedPalettes[id].palette;
	}

	debugC(3, kDebugLoading, "DirectorEngine::addPalette(): Registered palette %s of size %d, hash: %x", id.asString().c_str(), length, id.hash());
	byte *palCopy = new byte[length * 3]; // freed by clearPalettes()
	memcpy(palCopy, palette, length * 3);

	_loadedPalettes[id] = PaletteV4(id, palCopy, length);
}

// Other colors for the 4-bit bitmaps of the Mac, nullptr: the default ones
void DirectorEngine::setMac16Palette(const byte *palette) {
	_hasCustomMac16Palette = palette != nullptr;
	if (palette)
		memcpy(_customMac16Palette, palette, sizeof(_customMac16Palette));
}

// The colors of bitmaps with 2 or 4 bits, only the built-in palettes have some of their own
PaletteV4 DirectorEngine::getSmallPalette(uint bitsPerPixel, const CastMemberID &id) const {
	const bool isOld = getVersion() < 700;
	if (bitsPerPixel == 2)
		return PaletteV4(CastMemberID(kClutGrayscale, -1), isOld ? grayscale4PaletteD6 : grayscale4Palette, 4);

	const byte *palette = mac16Palette;
	if (_hasCustomMac16Palette)
		palette = _customMac16Palette;
	else if (getPlatform() == Common::kPlatformWindows && getVersion() < 500)
		palette = mac16PaletteWinD4;

	switch (id.castLib == -1 ? id.member : (int)kClutSystemMac) {
	case kClutRainbow:
		palette = isOld ? rainbow16PaletteD6 : rainbow16Palette;
		break;
	case kClutGrayscale:
		palette = isOld ? grayscale16PaletteD6 : grayscale16Palette;
		break;
	case kClutPastels:
		palette = isOld ? pastels16PaletteD6 : pastels16Palette;
		break;
	case kClutVivid:
		palette = isOld ? vivid16PaletteD6 : vivid16Palette;
		break;
	case kClutNTSC:
		palette = isOld ? ntsc16PaletteD6 : ntsc16Palette;
		break;
	case kClutMetallic:
		if (!isOld)
			palette = pastels16Palette;
		break;
	case kClutSystemWin:
	case kClutSystemWinD5:
		palette = isOld ? win16PaletteD6 : win16Palette;
		break;
	case kClutVGA:
		palette = vga16Palette;
		break;
	default:
		break;
	}

	return PaletteV4(id, palette, 16);
}

bool DirectorEngine::setPalette(const CastMemberID &id) {
	if (id.isNull()) {
		// Palette id of 0 is unused
		return false;
	}

	PaletteV4 *pal = getPalette(id);
	if (!pal)
		return false;
	debugC(5, kDebugImages, "DirectorEngine::setPalettes(): setting palette %d, %d", id.member, id.castLib);
	setPalette(pal->palette, pal->length);
	return true;
}

void DirectorEngine::setPalette(const byte *palette, uint16 count) {

	memset(_currentPalette, 0, 768);
	memmove(_currentPalette, palette, count * 3);
	_currentPaletteLength = count;

	if (debugChannelSet(8, kDebugImages)) {
		Common::String palData;
		for (size_t i = 0; i < (size_t)_currentPaletteLength; i++) {
			palData += Common::String::format("%02X%02X%02X", _currentPalette[3 * i], _currentPalette[3 * i + 1], _currentPalette[3 * i + 2]);
		}
		debugC(8, kDebugImages, "DirectorEngine::setPalette(): Setting current palette: %s", palData.c_str());
	}

	syncPalette();
}

void DirectorEngine::shiftPalette(int startIndex, int endIndex, bool reverse) {
	if (startIndex == endIndex)
		return;

	if (startIndex > endIndex)
		return;

	byte temp[3] = { 0, 0, 0 };
	int span = endIndex - startIndex + 1;
	if (reverse) {
		memcpy(temp, _currentPalette + 3 * startIndex, 3);
		memmove(_currentPalette + 3 * startIndex,
			_currentPalette + 3 * startIndex + 3,
			(span - 1) * 3);
		memcpy(_currentPalette + 3 * endIndex, temp, 3);
	} else {
		memcpy(temp, _currentPalette + 3 * endIndex, 3);
		memmove(_currentPalette + 3 * startIndex + 3,
			_currentPalette + 3 * startIndex,
			(span - 1) * 3);
		memcpy(_currentPalette + 3 * startIndex, temp, 3);
	}

	if (debugChannelSet(8, kDebugImages)) {
		Common::String palData;
		for (size_t i = 0; i < (size_t)_currentPaletteLength; i++) {
			palData += Common::String::format("%02X%02X%02X", _currentPalette[3 * i], _currentPalette[3 * i + 1], _currentPalette[3 * i + 2]);
		}
		debugC(8, kDebugImages, "DirectorEngine::shiftPalette(): Rotating current palette (start: %d, end: %d, reverse: %d): %s", startIndex, endIndex, reverse, palData.c_str());
	}

	syncPalette();
}

void DirectorEngine::syncPalette() {
	byte paletteBuf[768];
	if (_gammaCorrection) {
		for (size_t i = 0; i < (size_t)_currentPaletteLength*3; i++) {
			paletteBuf[i] = Graphics::macGammaCorrectionLookUp[_currentPalette[i]];
		}
	} else {
		memcpy(paletteBuf, _currentPalette, _currentPaletteLength*3);
	}

	_wm->passPalette(paletteBuf, _currentPaletteLength);

	if (_grayscale) {
		// Only for the screen, the colors are still matched by the original palette
		for (int i = 0; i < _currentPaletteLength; i++) {
			byte *color = paletteBuf + i * 3;
			color[0] = color[1] = color[2] = (color[0] * 299 + color[1] * 587 + color[2] * 114) / 1000;
		}
	}

	if (_pixelformat.bytesPerPixel == 1) {
		// Pass the palette to OSystem only for 8bpp mode
		_system->getPaletteManager()->setPalette(paletteBuf, 0, _currentPaletteLength);
	}
}

void DirectorEngine::clearPalettes() {
	// FIXME: Ideally we would run this every time we switch movie; but that would need to take
	// into account e.g. shared casts that haven't changed, multiple windows...
	for (auto it = _loadedPalettes.begin(); it != _loadedPalettes.end(); ++it) {
		if (it->_value.id.castLib > 0) {
			debugC(5, kDebugImages, "DirectorEngine::clearPalettes(): erasing palette %d, %d", it->_value.id.member, it->_value.id.castLib);
			delete[] it->_value.palette;
			_loadedPalettes.erase(it);
		}
	}
	_lastPalette = CastMemberID();
}

void DirectorEngine::setCursor(DirectorCursor type) {
	switch (type) {
	case kCursorMouseDown:
		_wm->replaceCustomCursor(mouseDown, 16, 16, 0, 0, 3);
		break;
	case kCursorMouseUp:
		_wm->replaceCustomCursor(mouseUp, 16, 16, 0, 0, 3);
		break;
	}
}

void DirectorEngine::draw() {
	_wm->draw();
	g_system->updateScreen();
}

// QuickDraw has only 4 bits per component and takes the color with the fewest steps to it,
// first the black at the end of the palette and then in the order of the palette
void InverseTable::fillQuickDraw() {
	byte cells[1 << 12];
	for (int i = 0; i < ARRAYSIZE(cells); i++) {
		int best = INT_MAX;
		for (int j = -1; j < _size - 1 && best; j++) {
			const byte index = j < 0 ? _size - 1 : j;
			const byte *color = _palette + index * 3;
			const int steps = ABS((color[0] >> 4) - (i >> 8)) + ABS((color[1] >> 4) - (i >> 4 & 15)) + ABS((color[2] >> 4) - (i & 15));
			if (steps < best) {
				best = steps;
				cells[i] = index;
			}
		}
	}

	for (int i = 0; i < ARRAYSIZE(_table); i++)
		_table[i] = cells[(i >> 11 & 15) << 8 | (i >> 6 & 15) << 4 | (i >> 1 & 15)];
}

// Director for Windows rounds the colors to 5 bits before version 7
static inline int roundColor(int value, bool isRounded) {
	return isRounded ? MIN(value + 4, 255) : value;
}

const byte *InverseTable::update(const byte *palette, int size, bool isQuickDraw) {
	if (size == _size && !memcmp(palette, _palette, size * 3))
		return _table;
	memcpy(_palette, palette, size * 3);
	_size = size;

	if (isQuickDraw) {
		fillQuickDraw();
		return _table;
	}

	// The one which comes first has an advantage. Later versions for Windows have the
	// palette the other way around.
	const bool isReversed = g_director->getPlatform() == Common::kPlatformWindows && g_director->getVersion() >= 700;
	const bool isOldWindows = g_director->hasOldWindowsInks();

	struct Box {
		int low[3], high[3];
		bool isLowActive[3], isHighActive[3];
	};

	Common::Array<Box> boxes(size);
	Common::Array<bool> isUsed(ARRAYSIZE(_table), false);
	auto paint = [&](const int *low, const int *high, byte index) {
		bool isPainted = false;
		for (int r = low[0]; r <= high[0]; r++) {
			for (int g = low[1]; g <= high[1]; g++) {
				for (int b = low[2]; b <= high[2]; b++) {
					const int pos = r << 10 | g << 5 | b;
					if (!isUsed[pos]) {
						isUsed[pos] = isPainted = true;
						_table[pos] = index;
					}
				}
			}
		}

		return isPainted;
	};

	for (int i = isOldWindows ? -1 : 0; i < size; i++) {
		// Before Director 7 the last color comes first, but it doesn't grow first
		const byte index = i < 0 ? size - 1 : isReversed ? size - 1 - i : i;
		Box &box = boxes[i < 0 ? size - 1 : i];
		for (int axis = 0; axis < 3; axis++) {
			box.low[axis] = box.high[axis] = roundColor(_palette[index * 3 + axis], isOldWindows) >> 3;
			box.isLowActive[axis] = box.isHighActive[axis] = true;
		}

		paint(box.low, box.high, index);
	}

	for (bool isActive = true; isActive;) {
		isActive = false;

		for (int i = 0; i < size; i++) {
			const byte index = isReversed ? size - 1 - i : i;
			Box &box = boxes[i];
			for (int axis = 0; axis < 3; axis++) {
				box.isLowActive[axis] = box.isLowActive[axis] && box.low[axis] > 0;
				box.isHighActive[axis] = box.isHighActive[axis] && box.high[axis] < 31;
				box.low[axis] -= box.isLowActive[axis];
				box.high[axis] += box.isHighActive[axis];
			}

			for (int axis = 0; axis < 3; axis++) {
				// Only the sides are new
				int side[3] = { box.high[0], box.high[1], box.high[2] };
				side[axis] = box.low[axis];
				box.isLowActive[axis] = box.isLowActive[axis] && paint(box.low, side, index);
				memcpy(side, box.low, sizeof(side));

				side[axis] = box.high[axis];
				box.isHighActive[axis] = box.isHighActive[axis] && paint(side, box.high, index);
				isActive = isActive || box.isLowActive[axis] || box.isHighActive[axis];
			}
		}
	}

	_table[0] = size - 1;
	_table[ARRAYSIZE(_table) - 1] = 0;
	return _table;
}

ColorDither::ColorDither(int width, const byte *inverseTable, const byte *palette) :
		_inverseTable(inverseTable), _palette(palette), _errors((width + 1) * 3, 0) {
}

uint32 ColorDither::convert(int x, uint32 color) {
	int *left = &_errors[x * 3], *above = left + 3;
	int wanted[3], index = 0;
	for (int i = 0; i < 3; i++) {
		wanted[i] = (color >> (16 - i * 8) & 0xff) + left[i] + above[i];
		index = index << 5 | CLIP(wanted[i], 0, 255) >> 3;
	}

	if (_inverseTable)
		index = _inverseTable[index];

	uint32 result = 0;
	for (int i = 0; i < 3; i++) {
		int actual;
		if (_inverseTable) {
			actual = _palette[index * 3 + i];
		} else {
			actual = index >> (10 - i * 5) & 0x1f;
			actual = actual << 3 | actual >> 2;
		}
		above[i] = (wanted[i] - actual) >> 1;
		result = result << 8 | actual;
	}
	return _inverseTable ? index : result;
}

const byte *DirectorEngine::getInverseTable() {
	return _inverseTable.update(_currentPalette, _currentPaletteLength, hasQuickDrawInks());
}

Graphics::Surface *DirectorEngine::mapToPalette(const Graphics::Surface &source, const byte *sourcePalette, int sourceCount, const byte *palette, int count, bool isDithered) {
	static InverseTable inverseTable;
	const byte *table = inverseTable.update(palette, count, hasQuickDrawInks());
	const bool isRounded = hasOldWindowsInks();
	ColorDither dither(source.w, table, palette);

	Graphics::Surface *result = new Graphics::Surface();
	result->create(source.w, source.h, Graphics::PixelFormat::createFormatCLUT8());

	for (int y = 0; y < source.h; y++) {
		for (int x = 0; x < source.w; x++) {
			const uint32 pixel = source.getPixel(x, y);
			byte color[3] = {};
			if (source.format.bytesPerPixel > 1)
				source.format.colorToRGB(pixel, color[0], color[1], color[2]);
			else if ((int)pixel < sourceCount)
				memcpy(color, sourcePalette + pixel * 3, 3);

			if (isDithered)
				result->setPixel(x, y, dither.convert(x, color[0] << 16 | color[1] << 8 | color[2]));
			else
				result->setPixel(x, y, table[roundColor(color[0], isRounded) >> 3 << 10 | roundColor(color[1], isRounded) >> 3 << 5 | roundColor(color[2], isRounded) >> 3]);
		}
	}

	return result;
}

// Later versions draw all inks themselves
bool DirectorEngine::hasQuickDrawInks() const {
	return getVersion() < 700 && (getPlatform() == Common::kPlatformMacintosh || getPlatform() == Common::kPlatformPippin);
}

byte tintColor(InkType ink, int src, int foreColor, int backColor) {
	const int scale = backColor == 255 ? 256 : backColor;
	return MIN((src * scale >> 8) + foreColor + (ink == kInkTypeLighten ? 256 - scale : 0), 255);
}

uint32 DirectorPlotData::findColor(byte r, byte g, byte b) {
	if (dst->format.bytesPerPixel > 1)
		return d->_wm->findBestColor(r, g, b);
	if (!inverseTable)
		inverseTable = d->getInverseTable();
	const bool isRounded = d->hasOldWindowsInks();
	return inverseTable[roundColor(r, isRounded) >> 3 << 10 | roundColor(g, isRounded) >> 3 << 5 | roundColor(b, isRounded) >> 3];
}

template <typename T>
class InkPrimitives final : public Graphics::Primitives {
public:
	InkPrimitives() {}
	void drawPoint(int x, int y, uint32 src, void *data) override;
private:
	// At 8 bits QuickDraw calculates with 16 bits per component, so there is a carry
	const bool _hasCarry = sizeof(T) == 1 && g_director->hasQuickDrawInks();

	inline byte add(int a, int b) const { return a + b + (_hasCarry && a + b > 0xff); }
	inline byte subtract(int a, int b) const { return a - b - (_hasCarry && a < b); }

	inline void decomposeColor(Graphics::MacWindowManager *wm, uint32 color, byte &r, byte &g, byte &b) {
		if (sizeof(T) == sizeof(byte)) {
			// Not the palette of the window manager, which can have the gamma correction for the screen
			const byte *entry = g_director->getPalette() + color * 3;
			r = entry[0];
			g = entry[1];
			b = entry[2];
		} else {
			wm->_pixelformat.colorToRGB(color, r, g, b);
		}
	}

	// With 8 bits Director 4 and 5 for Windows only replace black and white
	bool isBlackAndWhiteOnly(DirectorPlotData *p) {
		return sizeof(T) == 1 && p->d->getPlatform() == Common::kPlatformWindows && p->d->getVersion() < 600;
	}

	// Black becomes foreColor, white backColor. Everything between them is a mix, channel by channel.
	uint32 colorize(DirectorPlotData *p, uint32 src, uint32 dst, bool isInverted = false) {
		if (src == p->colorBlack || src == p->colorWhite)
			return (src == p->colorBlack) != isInverted ? p->foreColor : p->backColor;
		if (isBlackAndWhiteOnly(p))
			return p->d->getVersion() < 500 && !isInverted ? dst : src;

		byte r, g, b, rFore, gFore, bFore, rBack, gBack, bBack;
		decomposeColor(p->d->_wm, src, r, g, b);
		decomposeColor(p->d->_wm, isInverted ? p->backColor : p->foreColor, rFore, gFore, bFore);
		decomposeColor(p->d->_wm, isInverted ? p->foreColor : p->backColor, rBack, gBack, bBack);
		// Like QuickDraw: the white bits become those of the background color, the black ones those of the foreground color
		return p->findColor((r & rBack) | (~r & rFore), (g & gBack) | (~g & gFore), (b & bBack) | (~b & bFore));
	}

	// The black bits of src become the ones of color, the white bits leave dst. For palette indexes black is 1.
	T combineBits(DirectorPlotData *p, T src, T dst, uint32 color, bool isInverted = false) {
		if (isBlackAndWhiteOnly(p))
			return src == (isInverted ? p->colorWhite : p->colorBlack) ? color : dst;
		const T mask = (sizeof(T) == 1) != isInverted ? src : (T)~src;
		return (mask & color) | ((T)~mask & dst);
	}
};

template <typename T>
void InkPrimitives<T>::drawPoint(int x, int y, uint32 src, void *data) {
	DirectorPlotData *p = (DirectorPlotData *)data;
	Graphics::MacWindowManager *wm = p->d->_wm;

	if (!p->destRect.contains(x, y))
		return;


	T *dst;
	uint32 tmpDst;

	dst = (T *)p->dst->getBasePtr(x, y);

	if (p->ms) {
		if (p->ms->pd->thickness.x > 1 || p->ms->pd->thickness.y > 1) {
			Common::Point prevThickness = p->ms->pd->thickness;
			int x1 = x;
			int x2 = x1 + prevThickness.x;
			int y1 = y;
			int y2 = y1 + prevThickness.y;

			p->ms->pd->thickness = Common::Point(1, 1);	// We do not want recursive loops

			for (y = y1; y < y2; y++)
				for (x = x1; x < x2; x++)
					if (x >= 0 && x < p->ms->pd->surface->w && y >= 0 && y < p->ms->pd->surface->h) {
						drawPoint(x, y, src, data);
					}

			p->ms->pd->thickness = prevThickness;
			return;
		}

		const int pos = (y - p->destRect.top) * p->destRect.width() + x - p->destRect.left;
		if (p->drawnPixels->get(pos))
			return;
		p->drawnPixels->set(pos);

		if (p->ms->tile) {
			const Common::Rect &tileRect = *p->ms->tileRect;
			const int x1 = tileRect.left + (x % tileRect.width() + tileRect.width()) % tileRect.width();
			const int y1 = tileRect.top + (y % tileRect.height() + tileRect.height()) % tileRect.height();

			const Graphics::Surface &surface = p->ms->tile->_surface;
			src = surface.getPixel(x1, y1);

			if (sizeof(T) > 1 && surface.format.bytesPerPixel == 1) {
				src = p->d->transformColor(src);
			} else if (sizeof(T) > 1 && surface.format != p->dst->format) {
				byte r, g, b;
				surface.format.colorToRGB(src, r, g, b);
				src = p->dst->format.RGBToColor(r, g, b);
			}
		} else {
			// Get the pixel that macDrawPixel will give us, but store it to apply the
			// ink later
			tmpDst = *dst;
			wm->getDrawPrimitives().drawPoint(x, y, src, p->ms->pd);
			src = *dst;

			*dst = tmpDst;
		}
	}

	if (p->alpha) {
		// Background transparent stays with a blend
		if (p->ink == kInkTypeBackgndTrans && !p->srfMask && !p->ms && src == (p->inkLimitations ? p->colorWhite : p->backColor))
			return;

		// Movies with the ink limitations don't have colors with a blend
		if (p->applyColor && !p->inkLimitations && p->sprite == kBitmapSprite)
			src = colorize(p, src, *dst);

		byte rSrc, gSrc, bSrc;
		byte rDst, gDst, bDst;

		decomposeColor(wm, src, rSrc, gSrc, bSrc);
		decomposeColor(wm, *dst, rDst, gDst, bDst);

		if (p->d->hasOldWindowsInks()) {
			// The blend has only 7 bits
			const int blend = (255 - p->alpha) * 128 / 255;
			rDst = (rSrc * blend + rDst * (128 - blend)) >> 7;
			gDst = (gSrc * blend + gDst * (128 - blend)) >> 7;
			bDst = (bSrc * blend + bDst * (128 - blend)) >> 7;
		} else {
			rDst = lerpByte(rSrc, rDst, p->alpha, 255);
			gDst = lerpByte(gSrc, gDst, p->alpha, 255);
			bDst = lerpByte(bSrc, bDst, p->alpha, 255);
		}

		*dst = p->findColor(rDst, gDst, bDst);
		return;
	}

 	switch (p->ink) {
	case kInkTypeBackgndTrans:
		if (p->srfMask) {
			// If there's a mask, we already dealing with transparency, so just copy the pixel.
			 *dst = src;
		} else {
			if (p->oneBitImage) {
				// One-bit images have a slightly different rendering algorithm for BackgndTrans.
				// Foreground colour is used, and background colour is ignored.
				*dst = (src == p->colorBlack) ? p->foreColor : *dst;
			} else {
				// The limitations leave the picture as it is
				if (src != p->backColor)
					*dst = p->applyColor && !p->inkLimitations && p->sprite == kBitmapSprite ? colorize(p, src, *dst) : src;
			}
		}
		break;
	case kInkTypeMask:
		if (sizeof(T) == 1 && p->isMaskColored) {
			*dst = src ^ p->backColor;
			break;
		}

		// fall through
	case kInkTypeMatte:
		// Only unmasked pixels make it here, so copy them straight
	case kInkTypeBlend:
		// If there's a blend factor set, it's dealt with in the alpha handling block.
		// Otherwise, treat it like a Matte image.
	case kInkTypeCopy: {
		if (p->applyColor) {
			*dst = colorize(p, src, *dst);
		} else {
			*dst = src;
		}
		break;
	}
	case kInkTypeNotCopy:
		if (p->applyColor) {
			*dst = colorize(p, src, *dst, true);
		} else {
			// Find the inverse of the colour and match it back to the palette if required
			byte rSrc, gSrc, bSrc;
			decomposeColor(wm, src, rSrc, gSrc, bSrc);

			*dst = wm->findBestColor(~rSrc, ~gSrc, ~bSrc);
		}
		break;
	case kInkTypeTransparent:
		if (p->ms && !p->ms->tile && p->ms->pd->fillType != 1 && src == p->backColor) {
			// Patterns leave out their background
			break;
		} else if (p->oneBitImage) {
			*dst = (src == p->colorBlack) ? p->foreColor : *dst;
		} else if (p->applyColor) {
			*dst = combineBits(p, src, *dst, p->foreColor);
		} else {
			if (sizeof(T) == 1) {
				// OR dst palette index with src.
				// Originally designed for 1-bit mode to make white pixels
				// transparent.
				*dst = *dst | src;
			} else {
				// In 32-bit mode, this is an AND.
				*dst = *dst & src;
			}
		}
		break;
	case kInkTypeNotTrans:
		if (p->oneBitImage) {
			*dst = (src == p->colorWhite) ? p->foreColor : *dst;
		} else if (p->applyColor) {
			*dst = combineBits(p, src, *dst, p->foreColor, true);
		} else {
			if (sizeof(T) == 1) {
				// OR dst palette index with the inverse of src.
				*dst = *dst | ~src;
			} else {
				// In high color, this is an AND. The alpha channel stays.
				*dst = *dst & ~(src & p->dst->format.ARGBToColor(0, 0xff, 0xff, 0xff));
			}
		}
		break;
	case kInkTypeReverse:
		if (sizeof(T) == 1) {
			// XOR dst palette index with src.
			// Originally designed for 1-bit mode so that
			// black pixels would appear white on a black
			// background.
			*dst ^= src;
		} else {
			// In 32-bit mode, this is the opposite??
			*dst ^= ~(src);
		}
		break;
	case kInkTypeNotReverse:
		if (sizeof(T) == 1) {
			// XOR dst palette index with the inverse of src.
			*dst ^= ~(src);
		} else {
			// In 32-bit mode, this is the opposite??
			*dst ^= src & p->dst->format.ARGBToColor(0, 0xff, 0xff, 0xff);
		}
		break;
	case kInkTypeGhost:
		if (p->oneBitImage) {
			*dst = (src == p->colorBlack) ? p->backColor : *dst;
		} else if (p->applyColor) {
			*dst = combineBits(p, src, *dst, p->backColor);
		} else {
			if (sizeof(T) == 1) {
				// AND dst palette index with the inverse of src.
				// Originally designed for 1-bit mode so that
				// black pixels would be invisible until they were
				// over a black background, showing as white.
				*dst = *dst & ~src;
			} else {
				// In 32-bit mode, OR dst RGBA with inverse src
				*dst = *dst | ~src;
			}
		}
		break;
	case kInkTypeNotGhost:
		if (p->oneBitImage) {
			*dst = (src == p->colorWhite) ? p->backColor : *dst;
		} else if (p->applyColor) {
			*dst = combineBits(p, src, *dst, p->backColor, true);
		} else {
			if (sizeof(T) == 1) {
				// AND dst palette index with src.
				*dst = *dst & src;
			} else {
				// In 32-bit mode, OR dst RGBA with src
				*dst = *dst | src;
			}
		}
		break;
	default: {
		// Arithmetic ink types, based on real color values
		byte rSrc, gSrc, bSrc;
		byte rDst, gDst, bDst;

		decomposeColor(wm, src, rSrc, gSrc, bSrc);
		decomposeColor(wm, *dst, rDst, gDst, bDst);

		switch (p->ink) {
		case kInkTypeAddPin:
			// Add src to dst, but pinning each channel so it can't go above 0xff.
			*dst = p->findColor(rDst + MIN(0xff - rDst, (int)rSrc), gDst + MIN(0xff - gDst, (int)gSrc), bDst + MIN(0xff - bDst, (int)bSrc));
			break;
		case kInkTypeAdd:
			// Add src to dst, allowing each channel to overflow and wrap around.
			*dst = p->findColor(add(rDst, rSrc), add(gDst, gSrc), add(bDst, bSrc));
			break;
		case kInkTypeSubPin:
			// Subtract src from dst, but pinning each channel so it can't go below 0x00.
			*dst = p->findColor(MAX(rDst - rSrc, 0), MAX(gDst - gSrc, 0), MAX(bDst - bSrc, 0));
			break;
		case kInkTypeLight:
			// Pick the higher of src and dst for each channel, lightening the image.
			*dst = p->findColor(MAX(rSrc, rDst), MAX(gSrc, gDst), MAX(bSrc, bDst));
			break;
		case kInkTypeSub:
			// Subtract src from dst, allowing each channel to underflow and wrap around.
			*dst = p->findColor(subtract(rDst, rSrc), subtract(gDst, gSrc), subtract(bDst, bSrc));
			break;
		case kInkTypeDark:
			// Pick the lower of src and dst for each channel, darkening the image.
			*dst = p->findColor(MIN(rSrc, rDst), MIN(gSrc, gDst), MIN(bSrc, bDst));
			break;

		case kInkTypeLighten:
		case kInkTypeDarken: {
			// The colors of the sprite change those of src, dst doesn't matter
			byte *fore = p->tintFore, *back = p->tintBack;
			if (!p->hasTint) {
				decomposeColor(wm, p->foreColor, fore[0], fore[1], fore[2]);
				decomposeColor(wm, p->backColor, back[0], back[1], back[2]);
				p->hasTint = true;
			}

			*dst = p->findColor(tintColor(p->ink, rSrc, fore[0], back[0]), tintColor(p->ink, gSrc, fore[1], back[1]), tintColor(p->ink, bSrc, fore[2], back[2]));
			break;
		}

		default:
			break;
		}
	}
	}
}

Graphics::Primitives *DirectorEngine::getInkPrimitives() {
	if (!_primitives) {
		if (_pixelformat.bytesPerPixel == 1)
			_primitives = new InkPrimitives<byte>();
		else if (_pixelformat.bytesPerPixel == 2)
			_primitives = new InkPrimitives<uint16>();
		else
			_primitives = new InkPrimitives<uint32>();
	}

	return _primitives;
}

uint32 DirectorEngine::getColorBlack() {
	if (_pixelformat.bytesPerPixel == 1)
		// needs to be the last entry in the palette.
		// we can't use findBestColor, as it might
		// pick a different entry that's also black.
		return 0xff;
	else
		// send RGB through findBestColor to avoid endian issues
		return _wm->findBestColor(0, 0, 0);
}

uint32 DirectorEngine::getColorWhite() {
	if (_pixelformat.bytesPerPixel == 1)
		// needs to be the first entry in the palette.
		// we can't use findBestColor, as it might
		// pick a different entry that's also white.
		return 0x00;
	else
		// send RGB through findBestColor to avoid endian issues
		return _wm->findBestColor(255, 255, 255);
}

void DirectorPlotData::setApplyColor() {
	// Director has two ways of rendering an ink setting.
	// The default is to incorporate the full range of colors in the image.
	// "applyColor" is used to denote the other option; reduce the image
	// to some combination of the currently set foreground and background color.
	applyColor = false;

	switch (ink) {
	case kInkTypeMatte:
	case kInkTypeCopy:
	case kInkTypeMask:
	case kInkTypeNotCopy:
		applyColor = (foreColor != colorBlack) || (backColor != colorWhite);
		break;
	case kInkTypeTransparent:
	case kInkTypeNotTrans:
	case kInkTypeGhost:
	case kInkTypeNotGhost:
		applyColor = !((foreColor == colorBlack) && (backColor == colorWhite));
		break;
	case kInkTypeBackgndTrans:
		// Without a blend, the background color alone is only the transparent one
		applyColor = foreColor != colorBlack || (alpha && backColor != colorWhite);
		break;
	case kInkTypeBlend:
		applyColor = !inkLimitations && sprite == kBitmapSprite && ((foreColor != colorBlack) || (backColor != colorWhite));
		break;
	default:
		break;
	}
}

uint32 DirectorPlotData::preprocessColor(uint32 src) {
	// HACK: Right now this method is just used for adjusting the colourization on text
	// sprites, as it would be costly to colourize the chunks on the fly each
	// time a section needs drawing. It's ugly but mostly works.
	if (sprite == kTextSprite || sprite == kButtonSprite || sprite == kCheckboxSprite || sprite == kRadioButtonSprite) {
		switch(ink) {
		case kInkTypeMask:
			src = (src == backColor ? foreColor : 0xff);
			break;
		case kInkTypeReverse:
			src = (src == foreColor ? colorBlack : colorWhite);
			break;
		case kInkTypeNotReverse:
			src = (src == backColor ? colorWhite : colorBlack);
			break;
			// looks like this part is wrong, maybe it's very same as reverse?
			// check warlock/DATA/WARLOCKSHIP/ENG/ABOUT to see more detail.
//		case kInkTypeGhost:
//			src = (src == foreColor ? backColor : colorWhite);
//			break;
		case kInkTypeNotGhost:
			src = (src == backColor ? colorWhite : backColor);
			break;
		case kInkTypeNotCopy:
			src = (src == foreColor ? backColor : foreColor);
			break;
		case kInkTypeNotTrans:
			src = (src == foreColor ? backColor : colorWhite);
			break;
		default:
			break;
		}
	}

	return src;
}

int getMacOvalStart(int width, int height, int y) {
	// The pixels with their center inside of the oval, or so close that QuickDraw takes them as well.
	// It has the proportions with 16 bits after the point
	if (width <= 0)
		return 0;

	const int64 ratio = ((int64)height << 16) / width;
	const int64 dy = 2 * y + 1 - height, limit = ((int64)height * height - dy * dy + 1) * 65536 * 65536;

	for (int x = 0; x <= width / 2; x++) {
		const int64 dx = (width - 1 - 2 * x) * ratio;
		if (dx * dx <= limit)
			return x;
	}

	return width;
}

// The pixels from left to right - 1 which a line of QuickDraw has in row y
bool getMacLineSpan(Common::Point from, Common::Point to, int penWidth, int penHeight, int y, int &left, int &right) {
	if (from.y > to.y)
		SWAP(from, to);
	if (penWidth <= 0 || penHeight <= 0 || y < from.y || y >= to.y + penHeight)
		return false;

	const int minX = MIN(from.x, to.x), maxX = MAX(from.x, to.x) + penWidth;
	left = minX;
	right = maxX;
	if (from.x == to.x || from.y == to.y)
		return true;

	// Both edges start in the middle of the pixel and move by the slope, with 16 bits after the point
	const int64 one = 65536;
	const int64 slope = (to.x - from.x) * one / (to.y - from.y);
	int64 start = from.x * one + one / 2 + (slope >> 1) + slope * (y - from.y);
	int64 end = start + penWidth * one;
	if (slope >= 0) {
		start -= slope * penHeight;
		if (slope < one)
			start += slope;
		else
			end -= one;
	} else {
		end -= slope * penHeight;
		if (slope >= -one)
			end += slope;
		else
			start += one;
	}

	left = MAX<int>(start >> 16, minX);
	right = MIN<int>(end >> 16, maxX);

	return left < right;
}

// Draws an oval or round rectangle, or its border
static void drawRound(Graphics::Primitives *primitives, ImageShapeType type, const Common::Rect &rect, int lineSize, bool hasPen, uint32 color, DirectorPlotData *data, int radius = 12) {
	data->ms->pd->thickness = Common::Point(1, 1);
	const ShapeMask outer(type, rect.width(), rect.height(), radius, hasPen);
	const ShapeMask inner(type, lineSize ? rect.width() - lineSize * 2 : 0, rect.height() - lineSize * 2, radius - lineSize);
	for (int y = 0; y < rect.height(); y++) {
		int start = -1;
		for (int x = 0; x <= rect.width(); x++) {
			const bool isSet = x < rect.width() && outer.contains(x, y) != inner.contains(x - lineSize, y - lineSize);
			if (isSet && start < 0) {
				start = x;
			} else if (!isSet && start >= 0) {
				primitives->drawHLine(rect.left + start, rect.left + x - 1, rect.top + y, color, data);
				start = -1;
			}
		}
	}
}

static void drawPieces(Graphics::Primitives *primitives, const Common::Array<Common::Rect> &pieces, uint32 color, DirectorPlotData *data) {
	data->ms->pd->thickness = Common::Point(1, 1);
	for (auto &it : pieces)
		primitives->drawHLine(it.left, it.right - 1, it.top, color, data);
}

void DirectorPlotData::inkBlitShape(Common::Rect &srcRect) {
	if (!ms)
		return;

	// Preprocess shape colours
	switch (ink) {
	case kInkTypeNotTrans:
	case kInkTypeNotReverse:
	case kInkTypeNotGhost:
		if (d->getVersion() >= 100)
			return;

		// VideoWorks uses the pen modes for all inks
		// fall through
	case kInkTypeReverse:
		ms->foreColor = colorBlack;
		ms->backColor = colorWhite;
		break;

	default:
		break;
	}

	// Patterns and tiles start at the origin of the stage
	Common::Rect fillAreaRect((int)srcRect.width(), (int)srcRect.height());
	fillAreaRect.moveTo(srcRect.left, srcRect.top);
	Graphics::MacPlotData plotFill(dst, nullptr, &d->getPatterns(), ms->pattern, 0, 0, {1, 1}, ms->backColor);

	uint strokePattern = 1;

	bool outline = (ms->spriteType == kOutlinedRectangleSprite || ms->spriteType == kOutlinedRoundedRectangleSprite
			|| ms->spriteType == kOutlinedOvalSprite);

	// Since Director 4 outlines have the foreground color, whatever the pattern is
	if (outline) {
		if (g_director->getVersion() < 400)
			strokePattern = ms->pattern;
		else
			ms->tile = nullptr;
	}

	Common::Rect strokeRect(MAX((int)srcRect.width() - ms->lineSize, 0), MAX((int)srcRect.height() - ms->lineSize, 0));
	strokeRect.moveTo(srcRect.left, srcRect.top);
	Graphics::MacPlotData plotStroke(dst, nullptr, &d->getPatterns(), strokePattern, 0, 0, {(int16)ms->lineSize, (int16)ms->lineSize}, ms->backColor);

	Graphics::Primitives *primitives = g_director->getInkPrimitives();

	// The border comes first and no pixel is drawn twice, as this would show with inks
	// like 'reverse'
	Common::BitArray drawn(destRect.width() * destRect.height());
	drawnPixels = &drawn;

	Picture *tile = ms->tile;
	if (!outline)
		ms->tile = nullptr;	// Only the interior has it

	// Director draws the simplest shapes directly with GDI. In 16 and 32 bits it does so without
	// a pen, and the color of its brush has only 5 bits.
	const bool isMac = g_director->getPlatform() == Common::kPlatformMacintosh;
	const bool isBrushOnly = !isMac && g_director->getVersion() >= 600 && g_director->getVersion() < 1100 && dst->format.bytesPerPixel > 1 && ink == kInkTypeCopy
			&& !alpha && ms->lineSize <= 0 && ms->pattern == 1 && !tile;
	uint32 fillColor = ms->foreColor;
	if (isBrushOnly) {
		byte r, g, b;
		dst->format.colorToRGB(fillColor, r, g, b);
		fillColor = dst->format.RGBToColor((r & 0xf8) | (r >> 5), (g & 0xf8) | (g >> 5), (b & 0xf8) | (b >> 5));
	}

	const bool isPolygon = !isMac && g_director->getVersion() >= 400 && g_director->getVersion() < 700;

	// if we have lineSize <= 0, there is no border
	ms->pd = &plotStroke;

	switch (ms->spriteType) {
	case kRectangleSprite:
	case kOutlinedRectangleSprite:
		if (ms->lineSize > 0)
			primitives->drawRect1(strokeRect, ms->foreColor, this);
		break;

	case kRoundedRectangleSprite:
	case kOutlinedRoundedRectangleSprite:
		if (ms->lineSize > 0 && isPolygon)
			drawPieces(primitives, getPolygonBorder(kImageShapeRoundRect, srcRect, ms->lineSize, outline), ms->foreColor, this);
		else if (ms->lineSize > 0)
			drawRound(primitives, kImageShapeRoundRect, srcRect, ms->lineSize, true, ms->foreColor, this);
		break;

	case kOvalSprite:
	case kOutlinedOvalSprite:
		if (ms->lineSize > 0 && isPolygon)
			drawPieces(primitives, getPolygonBorder(kImageShapeOval, srcRect, ms->lineSize, outline), ms->foreColor, this);
		else if (ms->lineSize > 0)
			drawRound(primitives, kImageShapeOval, srcRect, ms->lineSize, true, ms->foreColor, this);
		break;
	case kLineTopBottomSprite:
	case kLineBottomTopSprite: {
		Common::Point from(strokeRect.left, strokeRect.top), to(strokeRect.right, strokeRect.bottom);
		if (ms->spriteType == kLineBottomTopSprite)
			SWAP(from.y, to.y);

		if (isMac && ms->lineSize > 0) {
			plotStroke.thickness = Common::Point(1, 1);
			int left, right;
			for (int y = strokeRect.top; y < strokeRect.bottom + ms->lineSize; y++)
				if (getMacLineSpan(from, to, ms->lineSize, ms->lineSize, y, left, right))
					primitives->drawHLine(left, right - 1, y, ms->foreColor, this);
		} else {
			primitives->drawLine(from.x, from.y, to.x, to.y, ms->foreColor, this);
		}
		break;
	}

	default:
		warning("DirectorPlotData::inkBlitShape: Expected shape type but got type %d", ms->spriteType);
	}

	ms->tile = tile;
	ms->pd = &plotFill;

	switch (ms->spriteType) {
	case kRectangleSprite:
		primitives->drawFilledRect1(fillAreaRect, fillColor, this);
		break;

	case kRoundedRectangleSprite:
		if (isPolygon) {
			// The interior also covers the corners of the border here
			drawn.clear();
			drawPieces(primitives, getPolygonInterior(kImageShapeRoundRect, srcRect, MAX(ms->lineSize, 0)), fillColor, this);
		} else if (isMac) {
			// The interior has smaller corners than the border
			fillAreaRect.grow(-MAX(ms->lineSize, 0));

			// and covers it in the corners from Director 4 to 6
			if (g_director->getVersion() >= 400 && g_director->getVersion() < 700)
				drawn.clear();
			drawRound(primitives, kImageShapeRoundRect, fillAreaRect, 0, true, fillColor, this, 8);
		} else {
			drawRound(primitives, kImageShapeRoundRect, srcRect, 0, !isBrushOnly, fillColor, this);
		}
		break;

	case kOvalSprite:
		if (isPolygon) {
			drawn.clear();
			drawPieces(primitives, getPolygonInterior(kImageShapeOval, srcRect, MAX(ms->lineSize, 0)), fillColor, this);
		} else {
			drawRound(primitives, kImageShapeOval, srcRect, 0, !isBrushOnly, fillColor, this);
		}
		break;

	default:
		break;
	}

	drawnPixels = nullptr;
}

// Mixes the old color with the new one, with the level of the mask for each channel
uint32 DirectorPlotData::mixColors(uint32 old, uint32 color, const byte *levels) {
	byte oldRGB[3], rgb[3];
	if (dst->format.bytesPerPixel == 1) {
		d->_wm->getPaletteEntry(old, oldRGB[0], oldRGB[1], oldRGB[2]);
		d->_wm->getPaletteEntry(color, rgb[0], rgb[1], rgb[2]);
	} else {
		dst->format.colorToRGB(old, oldRGB[0], oldRGB[1], oldRGB[2]);
		dst->format.colorToRGB(color, rgb[0], rgb[1], rgb[2]);
	}

	for (int i = 0; i < 3; i++)
		rgb[i] = levels[i] ? (oldRGB[i] * (255 - levels[i]) + rgb[i] * levels[i]) >> 8 : oldRGB[i];

	return findColor(rgb[0], rgb[1], rgb[2]);
}

void DirectorPlotData::inkBlitSurface(Common::Rect &srcRect, const Graphics::Surface *mask) {
	if (!srf)
		return;

	if (mask && srfMask)
		error("DirectorPlotData::inkBlitSurface: Masking not supported on surfaces with separate mask");

	// TODO: Determine why colourization causes problems in Warlock
	if (sprite == kTextSprite || sprite == kButtonSprite || sprite == kCheckboxSprite || sprite == kRadioButtonSprite)
		applyColor = false;

	Common::Rect srfClip = srf->getBounds();
	bool failedBoundsCheck = false;

	// FAST PATH: if we're not doing any per-pixel ops,
	// use the stock blitter. Your CPU will thank you.
	if (!applyColor && !alpha && !ms) {
		Common::Rect offsetRect(
			Common::Point(abs(srcRect.left - destRect.left), abs(srcRect.top - destRect.top)),
			destRect.width(),
			destRect.height()
		);
		offsetRect.clip(srfClip);
		if (offsetRect.isEmpty())	// The blitter cannot stretch nothing
			return;

		switch (ink) {
		case kInkTypeCopy:
			if (!mask && !srfMask) {
				dst->blitFrom(*srf, offsetRect, destRect);
				return;
			}
			break;
		default:
			break;
		}
	}

	// For blit efficiency, surfaces passed here need to be the same
	// format as the window manager. Most of the time this is
	// the job of BitmapCastMember::createWidget.

	Graphics::Primitives *primitives = g_director->getInkPrimitives();
	// Director 4 and 5 for Windows combine the pixels under a mask with the background color
	isMaskColored = mask && ink == kInkTypeMask && d->getPlatform() == Common::kPlatformWindows && d->getVersion() < 600;

	const bool hasLevels = mask && (ink == kInkTypeMask || isMaskAlpha);

	srcPoint.y = abs(srcRect.top - destRect.top);
	for (int i = 0; i < destRect.height(); i++, srcPoint.y++) {
		srcPoint.x = abs(srcRect.left - destRect.left);
		const byte *msk = mask ? (const byte *)mask->getBasePtr(srcPoint.x, srcPoint.y) : nullptr;

		if (srfMask) {
			if (srcPoint.y >= srfMask->h)
				continue;

			msk = (const byte *)srfMask->getBasePtr(srcPoint.x, srcPoint.y);
		}

		for (int j = 0; j < destRect.width(); j++, srcPoint.x++) {
			if (!srfClip.contains(srcPoint)) {
				failedBoundsCheck = true;
				continue;
			}

			// Do not try render beyond the mask bounds
			if (srfMask && (srcPoint.x >= srfMask->w))
				continue;

			byte levels[3] = { 255, 255, 255 };
			if (hasLevels) {
				if (srcPoint.x >= mask->w || srcPoint.y >= mask->h)
					continue;

				const uint32 level = mask->getPixel(srcPoint.x, srcPoint.y);
				if (mask->format.bytesPerPixel == 1)
					levels[0] = levels[1] = levels[2] = level;
				else
					mask->format.colorToRGB(level, levels[0], levels[1], levels[2]);
				if (!levels[0] && !levels[1] && !levels[2])
					continue;
			}

			const bool isOpaque = levels[0] == 255 && levels[1] == 255 && levels[2] == 255;
			const Common::Point dstPoint(destRect.left + j, destRect.top + i);
			const uint32 old = isOpaque ? 0 : dst->getPixel(dstPoint.x, dstPoint.y);

			if (!(mask || srfMask) || hasLevels || (msk && (*msk++))) {
				primitives->drawPoint(dstPoint.x, dstPoint.y, preprocessColor(srf->getPixel(srcPoint.x, srcPoint.y)), this);

				if (!isOpaque)
					dst->setPixel(dstPoint.x, dstPoint.y, mixColors(old, dst->getPixel(dstPoint.x, dstPoint.y), levels));
			}
		}
	}

	if (failedBoundsCheck) {
		warning("DirectorPlotData::inkBlitSurface: Out of bounds - srfClip: %d,%d,%d,%d, srcRect: %d,%d,%d,%d, dstRect: %d,%d,%d,%d",
				srfClip.left, srfClip.top, srfClip.right, srfClip.bottom,
				srcRect.left, srcRect.top, srcRect.right, srcRect.bottom,
				destRect.left, destRect.top, destRect.right, destRect.bottom);
	}

}

} // End of namespace Director
