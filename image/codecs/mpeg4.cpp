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

/*
 * Based on FFmpeg n8.0, libavcodec/mpeg4videodec.c, h263.c, ituh263dec.c
 * and mpegvideo_motion.c. Copyright (c) 2000, 2001 Fabrice Bellard,
 * (c) 2001 Juan J. Sierralta P and (c) 2002-2010 Michael Niedermayer.
 * The original code is licensed under the GNU LGPL v2.1+.
 */

#include "image/codecs/mpeg4.h"
#include "image/codecs/mpeg4data.h"
#include "image/codecs/msmpeg4_vc1.h"
#include "image/codecs/simple_idct.h"
#include "common/array.h"
#include "common/bitstream.h"
#include "common/util.h"
#include "graphics/yuv_to_rgb.h"

namespace Image {

namespace {

using Common::BitStreamMemory8MSB;

template<int bits>
struct VLC {
	struct Entry {
		byte symbol, length;
	};
	Entry entries[1 << bits];

	template<class T, size_t N>
	VLC(const T (&codes)[N][2]) : entries() {
		for (uint i = 0; i < N; ++i) {
			const int length = codes[i][1];
			if (!length)
				continue;
			const uint first = codes[i][0] << (bits - length);
			const uint count = 1 << (bits - length);
			for (uint j = first; j < first + count; ++j) {
				entries[j].symbol = i;
				entries[j].length = length;
			}
		}
	}

	int read(BitStreamMemory8MSB &stream) const {
		const Entry &entry = entries[stream.peekBits(bits)];
		if (!entry.length)
			return -1;
		stream.skip(entry.length);
		return entry.symbol;
	}
};

const byte kIntraMCBPC[][2] = {
	{1, 1}, {1, 3}, {2, 3}, {3, 3}, {1, 4}, {1, 6}, {2, 6}, {3, 6}, {1, 9}
};
const byte kInterMCBPC[][2] = {
	{1, 1}, {3, 4}, {2, 4}, {5, 6}, {3, 5}, {4, 8}, {3, 8}, {3, 7},
	{3, 3}, {7, 7}, {6, 7}, {5, 9}, {4, 6}, {4, 9}, {3, 9}, {2, 9},
	{2, 3}, {5, 7}, {4, 7}, {5, 8}, {1, 9}, {0, 0}, {0, 0}, {0, 0},
	{2, 11}, {12, 13}, {14, 13}, {15, 13}
};
const byte kCBPY[][2] = {
	{3, 4}, {5, 5}, {4, 5}, {9, 4}, {3, 5}, {7, 4}, {2, 6}, {11, 4},
	{2, 5}, {3, 6}, {5, 4}, {10, 4}, {4, 4}, {8, 4}, {6, 4}, {3, 2}
};
const byte kMotionCode[][2] = {
	{1, 1}, {1, 2}, {1, 3}, {1, 4}, {3, 6}, {5, 7}, {4, 7}, {3, 7},
	{11, 9}, {10, 9}, {9, 9}, {17, 10}, {16, 10}, {15, 10}, {14, 10},
	{13, 10}, {12, 10}, {11, 10}, {10, 10}, {9, 10}, {8, 10}, {7, 10},
	{6, 10}, {5, 10}, {4, 10}, {7, 11}, {6, 11}, {5, 11}, {4, 11},
	{3, 11}, {2, 11}, {3, 12}, {2, 12}
};
const byte kDCLuma[][2] = {
	{3, 3}, {3, 2}, {2, 2}, {2, 3}, {1, 3}, {1, 4}, {1, 5}, {1, 6},
	{1, 7}, {1, 8}, {1, 9}, {1, 10}, {1, 11}
};
const byte kDCChroma[][2] = {
	{3, 2}, {2, 2}, {1, 2}, {1, 3}, {1, 4}, {1, 5}, {1, 6}, {1, 7},
	{1, 8}, {1, 9}, {1, 10}, {1, 11}, {1, 12}
};
const byte kDCScale[2][32] = {
	{0, 8, 8, 8, 8, 10, 12, 14, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 34, 36, 38, 40, 42, 44, 46},
	{0, 8, 8, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 20, 21, 22, 23, 24, 25}
};

struct RunLevelTable {
	VLC<12> codes;
	const int8 *run, *level;
	int firstLast;
	byte maxLevel[2][64] = {}, maxRun[2][32] = {};

	RunLevelTable(const uint16 (&vlc)[103][2], const int8 *runs, const int8 *levels, int split)
		: codes(vlc), run(runs), level(levels), firstLast(split) {
		for (int i = 0; i < 102; ++i) {
			const int last = i >= firstLast;
			maxRun[last][level[i]] = MAX<int>(maxRun[last][level[i]], run[i]);
			maxLevel[last][run[i]] = MAX<int>(maxLevel[last][run[i]], level[i]);
		}
	}

	bool read(BitStreamMemory8MSB &bits, int &zeros, int &value, bool &last) const {
		int symbol = codes.read(bits);
		int escape = 0;
		if (symbol == 102) {
			if (!bits.getBit()) {
				escape = 1;
			} else if (!bits.getBit()) {
				escape = 2;
			} else {
				last = bits.getBit();
				zeros = bits.getBits(6);
				if (!bits.getBit())
					return false;
				value = bits.getBits(12);
				if (value & 0x800)
					value -= 4096;
				return bits.getBit() && value && value != -2048;
			}
			symbol = codes.read(bits);
		}
		if (symbol < 0 || symbol >= 102)
			return false;
		last = symbol >= firstLast;
		zeros = run[symbol];
		value = level[symbol];
		if (escape == 1)
			value += maxLevel[last][zeros];
		else if (escape == 2)
			zeros += maxRun[last][value] + 1;
		if (bits.getBit())
			value = -value;
		return true;
	}
};

struct Tables {
	VLC<9> intraMB{kIntraMCBPC};
	VLC<13> interMB{kInterMCBPC};
	VLC<6> cbpy{kCBPY};
	VLC<12> motion{kMotionCode};
	VLC<11> dcLuma{kDCLuma};
	VLC<12> dcChroma{kDCChroma};
	RunLevelTable intra{MPEG4Data::kIntraVLC, MPEG4Data::kIntraRun, MPEG4Data::kIntraLevel, 67};
	RunLevelTable inter{MPEG4Data::kInterVLC, MPEG4Data::kInterRun, MPEG4Data::kInterLevel, 58};
};

struct Motion {
	int x = 0, y = 0;
};

struct Predictor {
	int16 dc = 1024;
	int16 row[7] = {}, column[7] = {};
	int quant = 1;
};

template<class T>
struct BlockRows {
	Common::Array<T> blocks;
	int pitch = 0;

	void startFrame(int width) {
		pitch = width + 2;
		blocks.resize(4 * pitch);
		Common::fill(blocks.begin(), blocks.begin() + pitch, T());
	}

	T &at(int x, int y) {
		// The luma predictor needs the preceding row and both rows of this macroblock.
		return blocks[((y + 1) & 3) * pitch + x + 1];
	}
};

struct Plane {
	Common::Array<byte> pixels;
	int width = 0, height = 0, pitch = 0;
	enum { kBorder = 16 };

	void init(int w, int h) {
		width = w;
		height = h;
		pitch = w + kBorder * 2;
		pixels.resize(pitch * (h + kBorder * 2));
	}

	byte *at(int x, int y) {
		return pixels.data() + (y + kBorder) * pitch + x + kBorder;
	}

	void extendEdges() {
		for (int y = 0; y < height; ++y) {
			byte *row = at(0, y);
			memset(row - kBorder, row[0], kBorder);
			memset(row + width, row[width - 1], kBorder);
		}
		for (int y = 1; y <= kBorder; ++y) {
			memcpy(at(-kBorder, -y), at(-kBorder, 0), pitch);
			memcpy(at(-kBorder, height - 1 + y), at(-kBorder, height - 1), pitch);
		}
	}

	void predict(Plane &reference, int x, int y, const Motion &mv, bool noRounding, int limitX, int limitY) {
		const int sx = CLIP(x + (mv.x >> 1), -8, limitX);
		const int sy = CLIP(y + (mv.y >> 1), -8, limitY);
		const int mode = (sy < limitY ? (mv.y & 1) << 1 : 0) | (sx < limitX ? mv.x & 1 : 0);
		putHalfPixels<8>(at(x, y), reference.at(sx, sy), pitch, 8, mode, noRounding);
	}
};

uint findStartCode(const byte *data, uint size, uint pos) {
	for (; pos + 4 <= size; ++pos) {
		if (!data[pos] && !data[pos + 1] && data[pos + 2] == 1)
			return pos;
	}
	return size;
}

int median(int a, int b, int c) {
	return a + b + c - MIN(a, MIN(b, c)) - MAX(a, MAX(b, c));
}

int roundChroma(int sum) {
	static const byte round[16] = {0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1};
	return (sum >> 3) + round[sum & 15];
}

} // End of anonymous namespace

struct MPEG4Decoder::State {
	State(int w, int h) : width(w), height(h) {}
	const int width, height;
	int timeBits = 0;
	int reference = -1;
	Plane pictures[2][3];
	BlockRows<Predictor> predictors[3];
	BlockRows<Motion> motionVectors;
	Common::Array<byte> packet;
	bool intraPicture, noRounding;
	int quant, dcThreshold, fCode;

	bool readStream(Common::SeekableReadStream &stream, bool configuration);
	bool readLayer(BitStreamMemory8MSB &bits);
	bool readPicture(BitStreamMemory8MSB &bits);
	bool readMacroblock(BitStreamMemory8MSB &bits, const Tables &tables, int target, int mx, int my);
	bool readMotion(BitStreamMemory8MSB &bits, const Tables &tables, int &component) const;
	bool predictMotion(BitStreamMemory8MSB &bits, const Tables &tables, int mx, int my,
	                   bool coded, bool fourVectors, Motion &chroma);
	bool readBlock(BitStreamMemory8MSB &bits, const Tables &tables, int plane, int x, int y,
	               byte *dst, int pitch, bool intra, bool coded, bool acPrediction, bool separateDC);
};

bool MPEG4Decoder::State::readLayer(BitStreamMemory8MSB &bits) {
	bits.skip(1); // random_accessible_vol
	if (bits.getBits(8) != 1) // Simple Object Type
		return false;
	if (bits.getBit()) {
		if (bits.getBits(4) != 1)
			return false;
		bits.skip(3); // priority
	}
	if (bits.getBits(4) == 15)
		bits.skip(16); // extended pixel aspect ratio
	if (bits.getBit()) {
		if (bits.getBits(2) != 1) // 4:2:0
			return false;
		bits.skip(1); // low_delay
		if (bits.getBit())
			bits.skip(79); // VBV parameters
	}
	if (bits.getBits(2) || !bits.getBit()) // rectangular shape and marker
		return false;
	const int resolution = bits.getBits(16);
	if (!resolution || !bits.getBit())
		return false;
	int incrementBits = 1;
	while ((1 << incrementBits) < resolution)
		++incrementBits;
	if (bits.getBit())
		bits.skip(incrementBits);
	if (!bits.getBit() || (int)bits.getBits(13) != width || !bits.getBit() ||
	        (int)bits.getBits(13) != height || !bits.getBit() || width <= 0 || height <= 0)
		return false;
	const bool interlaced = bits.getBit();
	const bool obmcDisabled = bits.getBit();
	const bool sprite = bits.getBit();
	const bool nonEightBit = bits.getBit();
	const bool matrixQuantization = bits.getBit();
	const bool complexityDisabled = bits.getBit();
	const bool resyncDisabled = bits.getBit();
	const bool partitioned = bits.getBit();
	const bool scalable = bits.getBit();
	if (interlaced || !obmcDisabled || sprite || nonEightBit || matrixQuantization ||
	        !complexityDisabled || !resyncDisabled || partitioned || scalable || bits.pos() > bits.size())
		return false;
	timeBits = incrementBits;
	return true;
}

bool MPEG4Decoder::State::readStream(Common::SeekableReadStream &stream, bool configuration) {
	const int64 size = stream.size() - stream.pos();
	if (size < 4 || size > (UINT32_MAX - 128) / 8)
		return false;
	packet.resize((uint)size);
	if (stream.read(packet.data(), packet.size()) != packet.size())
		return false;
	const byte *data = packet.data();
	const uint end = packet.size();
	bool foundLayer = false;
	uint pos = findStartCode(data, end, 0);
	while (pos < end) {
		const byte code = data[pos + 3];
		pos += 4;
		const uint next = code == 0xb6 ? end : findStartCode(data, end, pos);
		if ((code & 0xf0) == 0x20 || code == 0xb6) {
			Common::BitStreamMemoryStream source(data + pos, next - pos);
			BitStreamMemory8MSB bits(source);
			if (code == 0xb6)
				return !configuration && timeBits && readPicture(bits);
			timeBits = 0;
			if (!readLayer(bits))
				return false;
			foundLayer = true;
		}
		pos = next;
	}
	return configuration && foundLayer;
}

bool MPEG4Decoder::State::readPicture(BitStreamMemory8MSB &bits) {
	const int type = bits.getBits(2);
	if (type > 1)
		return false;
	intraPicture = type == 0;
	// Skip the unary modulo_time_base. The container supplies presentation timestamps.
	while (bits.getBit())
		;
	if (!bits.getBit())
		return false;
	bits.skip(timeBits);
	if (!bits.getBit())
		return false;
	if (!bits.getBit())
		return bits.pos() <= bits.size() && reference >= 0;
	if (!intraPicture && reference < 0)
		return false;
	noRounding = !intraPicture && bits.getBit();
	static const byte thresholds[8] = {32, 13, 15, 17, 19, 21, 23, 0};
	dcThreshold = thresholds[bits.getBits(3)];
	quant = bits.getBits(5);
	fCode = intraPicture ? 1 : bits.getBits(3);
	const int mbWidth = (width + 15) / 16;
	const int mbHeight = (height + 15) / 16;
	if (!quant || !fCode || bits.pos() > bits.size() ||
	        bits.size() - bits.pos() < (uint)(mbWidth * mbHeight))
		return false;

	const int target = reference == 0 ? 1 : 0;
	for (int p = 0; p < 3; ++p) {
		const int blockSize = p ? 8 : 16;
		if (pictures[target][p].pixels.empty())
			pictures[target][p].init(mbWidth * blockSize, mbHeight * blockSize);
		predictors[p].startFrame(mbWidth * blockSize / 8);
	}
	motionVectors.startFrame(mbWidth * 2);
	static const Tables tables;
	for (int my = 0; my < mbHeight; ++my)
		for (int mx = 0; mx < mbWidth; ++mx)
			if (!readMacroblock(bits, tables, target, mx, my))
				return false;
	for (int p = 0; p < 3; ++p)
		pictures[target][p].extendEdges();
	reference = target;
	return true;
}

bool MPEG4Decoder::State::readMotion(BitStreamMemory8MSB &bits, const Tables &tables, int &component) const {
	const int code = tables.motion.read(bits);
	if (code <= 0)
		return code == 0;
	const bool negative = bits.getBit();
	const int shift = fCode - 1;
	const int delta = ((code - 1) << shift) + bits.getBits(shift) + 1;
	const int limit = 1 << (4 + fCode);
	component += negative ? -delta : delta;
	component = ((component + limit) & (2 * limit - 1)) - limit;
	return true;
}

bool MPEG4Decoder::State::predictMotion(BitStreamMemory8MSB &bits, const Tables &tables, int mx, int my,
                                        bool coded, bool fourVectors, Motion &chroma) {
	static const int diagonalOffset[4] = {2, 1, 1, -1};
	Motion motion, sum;
	for (int n = 0; n < 4; ++n) {
		const int x = 2 * mx + (n & 1);
		const int y = 2 * my + (n >> 1);
		if (coded && (n == 0 || fourVectors)) {
			motion = motionVectors.at(x - 1, y);
			if (y != 0) {
				const Motion &above = motionVectors.at(x, y - 1);
				const Motion &diagonal = motionVectors.at(x + diagonalOffset[n], y - 1);
				motion.x = median(motion.x, above.x, diagonal.x);
				motion.y = median(motion.y, above.y, diagonal.y);
			}
			if (!readMotion(bits, tables, motion.x) || !readMotion(bits, tables, motion.y))
				return false;
		}
		motionVectors.at(x, y) = motion;
		sum.x += motion.x;
		sum.y += motion.y;
	}
	chroma.x = fourVectors ? roundChroma(sum.x) : ((motion.x >> 1) | (motion.x & 1));
	chroma.y = fourVectors ? roundChroma(sum.y) : ((motion.y >> 1) | (motion.y & 1));
	return true;
}

bool MPEG4Decoder::State::readMacroblock(BitStreamMemory8MSB &bits, const Tables &tables, int target, int mx, int my) {
	int cbpc;
	bool skipped = false;
	if (intraPicture) {
		do {
			cbpc = tables.intraMB.read(bits);
		} while (cbpc == 8);
	} else {
		do {
			skipped = bits.getBit();
			cbpc = skipped ? 0 : tables.interMB.read(bits);
		} while (cbpc == 20);
	}
	if (cbpc < 0)
		return false;
	const bool intra = intraPicture || (cbpc & 4);
	const bool fourVectors = (cbpc & 16) != 0;
	const bool acPrediction = intra && bits.getBit();
	const bool separateDC = quant < dcThreshold;
	int pattern = 0;
	if (!skipped) {
		int cbpy = tables.cbpy.read(bits);
		if (cbpy < 0)
			return false;
		pattern = ((intra ? cbpy : (cbpy ^ 15)) << 2) | (cbpc & 3);
		if (cbpc & (intraPicture ? 4 : 8)) {
			static const int8 delta[4] = {-1, -2, 1, 2};
			quant = CLIP(quant + delta[bits.getBits(2)], 1, 31);
		}
	}

	Motion chroma;
	if (!predictMotion(bits, tables, mx, my, !intra && !skipped, fourVectors, chroma))
		return false;

	for (int n = 0; n < 6; ++n) {
		const int p = n < 4 ? 0 : n - 3;
		const int x = p ? mx : 2 * mx + (n & 1);
		const int y = p ? my : 2 * my + (n >> 1);
		Plane &out = pictures[target][p];
		if (!intra) {
			predictors[p].at(x, y) = Predictor();
			// Four-vector motion clamps the source origin to the visible picture edge.
			const int limitX = fourVectors ? width >> (p != 0) : out.width;
			const int limitY = fourVectors ? height >> (p != 0) : out.height;
			out.predict(pictures[reference][p], 8 * x, 8 * y, p ? chroma : motionVectors.at(x, y),
			            noRounding, limitX, limitY);
		}
		const bool coded = (pattern & (32 >> n)) != 0;
		if ((intra || coded) && !readBlock(bits, tables, p, x, y, out.at(8 * x, 8 * y),
		                                  out.pitch, intra, coded, acPrediction, separateDC))
			return false;
	}
	return bits.pos() <= bits.size();
}

bool MPEG4Decoder::State::readBlock(BitStreamMemory8MSB &bits, const Tables &tables, int plane, int x, int y,
                                    byte *dst, int pitch, bool intra, bool coded, bool acPrediction, bool separateDC) {
	int16 block[64] = {};
	const byte *scan = MPEG4Data::kZigZagDirect;
	BlockRows<Predictor> &grid = predictors[plane];
	Predictor &current = grid.at(x, y);
	const Predictor *neighbor = nullptr;
	bool fromTop = false;
	const int dcScale = kDCScale[plane != 0][quant];
	int index = -1;

	if (intra) {
		const Predictor &left = grid.at(x - 1, y);
		const Predictor &top = grid.at(x, y - 1);
		const int corner = grid.at(x - 1, y - 1).dc;
		fromTop = ABS(left.dc - corner) < ABS(top.dc - corner);
		neighbor = fromTop ? &top : &left;
		if (acPrediction)
			scan = fromTop ? MPEG4Data::kAlternateHorizontalScan : MPEG4Data::kAlternateVerticalScan;
		if (separateDC) {
			const int length = plane ? tables.dcChroma.read(bits) : tables.dcLuma.read(bits);
			if (length < 0)
				return false;
			if (length) {
				int value = bits.getBits(length);
				if (!(value & (1 << (length - 1))))
					value -= (1 << length) - 1;
				block[0] = value;
				if (length > 8 && !bits.getBit())
					return false;
			}
			index = 0;
		}
	}
	if (coded) {
		const RunLevelTable &rl = intra ? tables.intra : tables.inter;
		bool last;
		do {
			int run, level;
			if (!rl.read(bits, run, level, last))
				return false;
			index += run + 1;
			if (index >= 64)
				return false;
			block[scan[index]] = level;
		} while (!last);
	}
	if (intra) {
		const int dc = (block[0] + (neighbor->dc + dcScale / 2) / dcScale) * dcScale;
		current.dc = CLIP(dc, 0, 2047);
		block[0] = dc;
		current.quant = quant;
		for (int i = 1; i < 8; ++i) {
			if (acPrediction) {
				int ac = fromTop ? neighbor->row[i - 1] : neighbor->column[i - 1];
				if (quant != neighbor->quant) {
					const int scaled = ac * neighbor->quant;
					ac = (scaled + (scaled < 0 ? -(quant / 2) : quant / 2)) / quant;
				}
				block[fromTop ? i : 8 * i] += ac;
			}
			current.row[i - 1] = block[i];
			current.column[i - 1] = block[8 * i];
		}
	}
	const int bias = (quant - 1) | 1;
	for (int i = intra ? 1 : 0; i < 64; ++i) {
		const int value = block[i];
		if (value)
			block[i] = CLIP(value * 2 * quant + (value < 0 ? -bias : bias), -2048, 2047);
	}
	SimpleIDCT::transform(block);
	for (int row = 0; row < 8; ++row) {
		for (int col = 0; col < 8; ++col)
			dst[col] = CLIP(block[row * 8 + col] + (intra ? 0 : dst[col]), 0, 255);
		dst += pitch;
	}
	return true;
}

MPEG4Decoder::MPEG4Decoder(int width, int height, Common::SeekableReadStream *extraData)
	: _state(new State(width, height)), _format(Graphics::PixelFormat::createFormatRGBA32()) {
	if (extraData && extraData->seek(0))
		_state->readStream(*extraData, true);
}

MPEG4Decoder::~MPEG4Decoder() {
	_pixels.free();
	delete _state;
}

bool MPEG4Decoder::setOutputPixelFormat(const Graphics::PixelFormat &format) {
	if (format.bytesPerPixel != 2 && format.bytesPerPixel != 4)
		return false;
	if (format != _format) {
		_pixels.free();
		_view = Graphics::Surface();
		_format = format;
	}
	return true;
}

const Graphics::Surface *MPEG4Decoder::decodeFrame(Common::SeekableReadStream &stream) {
	if (!_state->readStream(stream, false)) {
		_state->reference = -1;
		return nullptr;
	}
	if (!_pixels.getPixels()) {
		// The YUV converter processes pairs of rows and columns. Crop to the VOL dimensions.
		_pixels.create((_state->width + 1) & ~1, (_state->height + 1) & ~1, _format);
		_view = _pixels.getSubArea(Common::Rect(_state->width, _state->height));
	}
	Plane *planes = _state->pictures[_state->reference];
	YUVToRGBMan.convert420(&_pixels, Graphics::YUVToRGBManager::kScaleITU, planes[0].at(0, 0),
	                      planes[1].at(0, 0), planes[2].at(0, 0), _pixels.w, _pixels.h,
	                      planes[0].pitch, planes[1].pitch);
	return &_view;
}

} // End of namespace Image
