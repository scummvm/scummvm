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

#ifndef IMAGE_PICT_H
#define IMAGE_PICT_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "graphics/palette.h"

#include "image/image_decoder.h"

namespace Common {
class SeekableReadStream;
}

namespace Graphics {
class MacFontManager;
struct Surface;
}

namespace Image {

/**
 * @defgroup image_pict PICT decoder
 * @ingroup image
 *
 * @brief Decoder for PICT images.
 *
 * Draws bitmaps, lines and shapes, and also text if there are fonts for it.
 *
 * Used in engines:
 * - Mohawk
 * - Pegasus
 * - SCI
 * @{
 */

#define DECLARE_OPCODE(x) void x(Common::SeekableReadStream &stream)

class PICTDecoder : public ImageDecoder {
public:
	PICTDecoder();
	~PICTDecoder();

	// ImageDecoder API
	bool loadStream(Common::SeekableReadStream &stream) override;
	void destroy() override;
	const Graphics::Surface *getSurface() const override { return _outputSurface; }
	const Graphics::Palette &getPalette() const override { return _palette; }
	/**
	 * The pixels which were drawn, the others show what is behind the picture.
	 * There is no mask if all of them are drawn by a single bitmap.
	 */
	const Graphics::Surface *getMask() const override { return _drawn; }

	/**
	 * Sets the source of the fonts for text. Without one, text is left out.
	 * It is not owned by the decoder.
	 */
	void setFontManager(Graphics::MacFontManager *fontManager) { _fontManager = fontManager; }

	/**
	 * Draws the next pictures for this place instead of in their own size. Lines
	 * and text are not stretched, they are drawn for this size. Patterns start at
	 * the origin of the window. A picture which only QuickTime can decode keeps
	 * its size.
	 */
	void setOutputRect(const Common::Rect &rect) { _outputRect = rect; }

	/** Leaves out the lines, shapes and text, like programs which only know bitmaps. */
	void setOnlyBitmaps(bool onlyBitmaps) { _onlyBitmaps = onlyBitmaps; }

	struct PixMap {
		uint32 baseAddr;
		uint16 rowBytes;
		Common::Rect bounds;
		uint16 pmVersion;
		uint16 packType;
		uint32 packSize;
		uint32 hRes;
		uint32 vRes;
		uint16 pixelType;
		uint16 pixelSize;
		uint16 cmpCount;
		uint16 cmpSize;
		uint32 planeBytes;
		uint32 pmTable;
		uint32 pmReserved;
	};

	static PixMap readRowBytes(Common::SeekableReadStream &stream, bool hasBaseAddr = true);
	static PixMap readPixMap(Common::SeekableReadStream &stream, bool hasBaseAddr = true, bool hasRowBytes = true);

private:
	Common::Rect _imageRect;
	Graphics::Palette _palette;
	Graphics::Surface *_outputSurface;
	uint16 _opcode;
	bool _continueParsing;
	bool _isQuickTime;
	int _version;

	// The state of QuickDraw
	struct Color {
		byte r, g, b;
	};

	struct Pattern {
		byte data[8];
	};

	// In the coordinates of the surface. The mask has the size of the picture, it is empty for rectangles
	struct Region {
		Common::Rect bounds;
		Common::Array<byte> mask;
		int width;

		Region() : bounds(-0x8000, -0x8000, 0x7fff, 0x7fff), width(0) {}
		bool isRect() const { return mask.empty(); }
		bool contains(int x, int y) const { return bounds.contains(x, y) && (isRect() || (x >= 0 && x < width && y >= 0 && y * width + x < (int)mask.size() && mask[y * width + x])); }
		void intersect(const Region &region);
	};

	Common::Rect _frame; // What the surface shows
	Region _clip;
	Color _foreColor, _backColor, _opColor;
	Pattern _backPattern, _penPattern, _fillPattern;
	Common::Point _penPosition, _penSize, _ovalSize;
	uint _penMode;
	Common::Rect _lastRect;
	int16 _startAngle, _arcAngle;
	Common::Array<Common::Point> _lastPolygon;
	Region _lastRegion;

	Graphics::MacFontManager *_fontManager;
	Common::HashMap<int, int> _fontIds;
	uint16 _textFont, _textFace, _textSize, _textMode;
	double _spaceExtra, _charExtra;
	Common::Point _textPosition, _textNumerator, _textDenominator;

	// As long as there is nothing else than a PixMap, it is the surface itself
	bool _isPixMapOnly;
	Common::Rect _pixMapRect;
	uint _pixMapMode;
	Region _pixMapClip;

	Common::Array<byte> _mask;
	Common::Rect _maskRect;
	Graphics::Surface *_drawn;

	Common::Rect _outputRect;	// Empty for the size of the picture
	bool _onlyBitmaps;

	// Utility Functions
	static Common::Rect readRect(Common::SeekableReadStream &stream);
	static Common::Point readPoint(Common::SeekableReadStream &stream);
	static Color readColor(Common::SeekableReadStream &stream);
	void readRegion(Common::SeekableReadStream &stream, Region &region);
	static void readColorTable(Common::SeekableReadStream &stream, Graphics::Palette &palette);
	Graphics::Surface *readPixels(Common::SeekableReadStream &stream, const PixMap &pixMap, const Common::Rect &srcRect, bool packed);
	void skipOpcode(Common::SeekableReadStream &stream);
	void decodeCompressedQuickTime(Common::SeekableReadStream &stream);

	// Drawing
	int getOutputWidth() const { return !_outputRect.isEmpty() ? _outputRect.width() : _frame.right - _frame.left; }
	int getOutputHeight() const { return !_outputRect.isEmpty() ? _outputRect.height() : _frame.bottom - _frame.top; }
	double getScaleX() const;
	double getScaleY() const;
	int toSurfaceX(int x) const;
	int toSurfaceY(int y) const;
	Common::Rect toSurface(const Common::Rect &rect) const;
	Common::Point toSurface(const Common::Point &size, bool isPen) const;
	bool prepareSurface();
	void createPalette();
	void convertToTrueColor();
	static Color getColor(const Graphics::Surface &surface, const Graphics::Palette &palette, int x, int y);
	uint32 findColor(const Color &color);
	void setColor(int x, int y, const Color &color);
	void drawColor(int x, int y, const Color &src, uint mode);
	void drawBit(int x, int y, bool bit, uint mode);
	void drawBitMap(const Graphics::Surface &bitMap, const Common::Rect &dst, uint mode, const Region &clip);
	void drawPixMap(const Graphics::Surface &pixMap, const Graphics::Palette &palette, const Common::Rect &dst, uint mode, const Region &clip);
	void fillMask(int left, int top, int right, int bottom, byte value = 1);
	void paintMask(const Pattern &pattern, uint mode);
	void drawLine(const Common::Point &start, const Common::Point &end);
	void drawRoundRect(const Common::Point &ovalSize, bool isFrame);
	void cutArc();
	void drawPolygon(bool isFrame);
	void drawRegion(bool isFrame);
	void drawText(const Common::String &text);

	// Opcodes
	typedef void (PICTDecoder::*OpcodeProcPICT)(Common::SeekableReadStream &stream);
	struct PICTOpcode {
		PICTOpcode() { op = 0; proc = 0; desc = 0; }
		PICTOpcode(uint16 o, OpcodeProcPICT p, const char *d) { op = o; proc = p; desc = d; }
		uint16 op;
		OpcodeProcPICT proc;
		const char *desc;
	};
	Common::Array<PICTOpcode> _opcodes;

	void setupOpcodes();
	DECLARE_OPCODE(o_nop);
	DECLARE_OPCODE(o_clip);
	DECLARE_OPCODE(o_txFont);
	DECLARE_OPCODE(o_txFace);
	DECLARE_OPCODE(o_txMode);
	DECLARE_OPCODE(o_spExtra);
	DECLARE_OPCODE(o_chExtra);
	DECLARE_OPCODE(o_fontName);
	DECLARE_OPCODE(o_pnSize);
	DECLARE_OPCODE(o_pnMode);
	DECLARE_OPCODE(o_pattern);
	DECLARE_OPCODE(o_pixPat);
	DECLARE_OPCODE(o_ovSize);
	DECLARE_OPCODE(o_origin);
	DECLARE_OPCODE(o_oldColor);
	DECLARE_OPCODE(o_rgbColor);
	DECLARE_OPCODE(o_txSize);
	DECLARE_OPCODE(o_txRatio);
	DECLARE_OPCODE(o_line);
	DECLARE_OPCODE(o_shape);
	DECLARE_OPCODE(o_text);
	DECLARE_OPCODE(o_bits);
	DECLARE_OPCODE(o_shortComment);
	DECLARE_OPCODE(o_longComment);
	DECLARE_OPCODE(o_opEndPic);
	DECLARE_OPCODE(o_headerOp);
	DECLARE_OPCODE(o_compressedQuickTime);
};

#undef DECLARE_OPCODE
/** @} */
} // End of namespace Image

#endif
