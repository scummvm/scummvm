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

#include <cxxtest/TestSuite.h>

#include "common/endian.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "image/codecs/codec.h"

class MPEG4DecoderTestSuite : public CxxTest::TestSuite {
public:
	void test_container_headers_motion_and_recovery() {
#ifdef USE_MPEG4
		// One 16x15 macroblock with four gray quadrants, followed by a half-pixel
		// displacement in both directions. The display height crops the last row.
		const byte layer[] = {
			0, 0, 1, 0x20, 0x00, 0x84, 0x40, 0x06, 0x28, 0x04, 0x20, 0x0f, 0xa3, 0x1f
		};
		const byte intra[] = {
			0, 0, 1, 0xb6, 0x10, 0x60, 0x71, 0x82, 0xfc, 0x30, 0x03, 0x80, 0x30, 0x7b
		};
		const byte predicted[] = {
			0, 0, 1, 0xb6, 0x50, 0xe0, 0x32, 0xe9, 0x3f
		};
		byte aviPacket[sizeof(layer) + sizeof(intra)];
		memcpy(aviPacket, layer, sizeof(layer));
		memcpy(aviPacket + sizeof(layer), intra, sizeof(intra));

		for (int avi = 0; avi < 2; ++avi) {
			Common::MemoryReadStream configuration(layer, sizeof(layer));
			Common::ScopedPtr<Image::Codec> codec(avi
				? Image::createBitmapCodec(MKTAG('F', 'M', 'P', '4'), 0, 16, 15, 24)
				: Image::createQuickTimeCodec(MKTAG('m', 'p', '4', 'v'), 16, 15, 24, &configuration));
			TS_ASSERT(codec);
			if (!codec)
				return;
			const Graphics::PixelFormat format = avi ? Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0)
			                                        : Graphics::PixelFormat::createFormatRGBA32();
			TS_ASSERT(codec->setOutputPixelFormat(format));
			Common::MemoryReadStream key(avi ? aviPacket : intra, avi ? sizeof(aviPacket) : sizeof(intra));
			Common::MemoryReadStream next(predicted, sizeof(predicted));
			TS_ASSERT(!codec->decodeFrame(next));
			const Graphics::Surface *frame = codec->decodeFrame(key);
			TS_ASSERT(frame);
			if (!frame)
				return;
			TS_ASSERT_EQUALS(frame->w, 16);
			TS_ASSERT_EQUALS(frame->h, 15);
			checkGray(*frame, 7, 7, 64);
			checkGray(*frame, 15, 14, 192);
			next.seek(0);
			frame = codec->decodeFrame(next);
			TS_ASSERT(frame);
			if (!frame)
				return;
			checkGray(*frame, 7, 7, 128);
			checkGray(*frame, 8, 7, 144);
			checkGray(*frame, 7, 14, 176);

			Common::MemoryReadStream truncated(predicted, sizeof(predicted) - 2);
			TS_ASSERT(!codec->decodeFrame(truncated));
			next.seek(0);
			TS_ASSERT(!codec->decodeFrame(next));
			key.seek(0);
			TS_ASSERT(codec->decodeFrame(key));
		}
#endif
	}

private:
	static void checkGray(const Graphics::Surface &surface, int x, int y, byte luma) {
		const byte gray = (luma - 16) * 255 / 219;
		const void *pixel = surface.getBasePtr(x, y);
		const uint32 color = surface.format.bytesPerPixel == 2 ? READ_UINT16(pixel) : READ_UINT32(pixel);
		TS_ASSERT_EQUALS(color, surface.format.RGBToColor(gray, gray, gray));
	}
};
