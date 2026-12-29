#include <cxxtest/TestSuite.h>

#include "common/memstream.h"
#include "graphics/surface.h"
#include "image/pict.h"

class PICTTestSuite : public CxxTest::TestSuite {
	// Decodes the opcodes of a version 1 picture of 16x16 pixels, which may be cut off
	static bool decode(Image::PICTDecoder &decoder, const byte *opcodes, uint size) {
		static const byte header[] = { 0, 1, 0, 0, 0, 0, 0, 16, 0, 16, 0x11, 1 };
		byte data[4096];
		TS_ASSERT_LESS_THAN(size, sizeof(data) - sizeof(header));
		memcpy(data, header, sizeof(header));
		memcpy(data + sizeof(header), opcodes, size);
		Common::MemoryReadStream stream(data, sizeof(header) + size);
		return decoder.loadStream(stream);
	}

	static int count(const Image::PICTDecoder &decoder, uint32 pixel) {
		int result = 0;
		for (int y = 0; y < decoder.getSurface()->h; y++)
			for (int x = 0; x < decoder.getSurface()->w; x++)
				result += decoder.getSurface()->getPixel(x, y) == pixel;
		return result;
	}

public:
	void test_shapes() {
		static const struct {
			byte size;
			byte opcodes[32];
			int black;
		} tests[] = {
			{ 10, { 0x30, 0, 2, 0, 2, 0, 12, 0, 12, 0xff }, 36 },	// Frame of a rectangle
			{ 10, { 0x31, 0, 2, 0, 2, 0, 12, 0, 12, 0xff }, 100 },
			{ 11, { 0x31, 0, 2, 0, 2, 0, 12, 0, 12, 0x3b, 0xff }, 0 },	// The same one inverted
			{ 14, { 0x61, 0, 0, 0, 0, 0, 2, 0, 2, 0, 0, 0, 90, 0xff }, 1 },	// A quarter of a circle
			{ 10, { 0x20, 0, 3, 0, 1, 0, 3, 0, 9, 0xff }, 9 },	// Line
			{ 24, { 0x71, 0, 22, 0, 0, 0, 0, 0, 8, 0, 8, 0, 0, 0, 0, 0, 8, 0, 0, 0, 8, 0, 8, 0xff }, 36 },	// Triangle
			{ 21, { 0x01, 0, 10, 0, 0, 0, 0, 0, 4, 0, 4, 0x31, 0, 2, 0, 2, 0, 12, 0, 12, 0xff }, 4 }	// Clipped
		};

		for (const auto &test : tests) {
			Image::PICTDecoder decoder;
			TS_ASSERT(decode(decoder, test.opcodes, test.size));
			TS_ASSERT_EQUALS(count(decoder, 1), test.black);
			TS_ASSERT_EQUALS(decoder.getPalette().size(), 2u);
		}
	}

	void test_true_color() {
		// A red bitmap of 2x1 pixels, then a rectangle beside it
		static const byte opcodes[] = { 0x9a, 0, 0, 0, 0xff, 0x80, 8, 0, 0, 0, 0, 0, 1, 0, 2, 0, 0, 0, 1, 0, 0, 0, 0, 0, 72, 0, 0, 0, 72, 0, 0,
			0, 16, 0, 32, 0, 3, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 2, 0, 0, 0, 0, 0, 1, 0, 2, 0, 0,
			0, 0xff, 0, 0, 0, 0xff, 0, 0, 0x31, 0, 4, 0, 4, 0, 6, 0, 6, 0xff };
		Image::PICTDecoder decoder;
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		const Graphics::Surface *surface = decoder.getSurface();
		TS_ASSERT_EQUALS(surface->w, 16);
		TS_ASSERT_EQUALS(surface->getPixel(1, 0), surface->format.RGBToColor(0xff, 0, 0));
		TS_ASSERT_EQUALS(surface->getPixel(2, 0), surface->format.RGBToColor(0xff, 0xff, 0xff));
		TS_ASSERT_EQUALS(surface->getPixel(5, 5), surface->format.RGBToColor(0, 0, 0));
	}

	void test_color() {
		static const byte opcodes[] = { 0x0e, 0, 0, 0, 205, 0x31, 0, 0, 0, 0, 0, 4, 0, 4, 0xff };
		Image::PICTDecoder decoder;
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(count(decoder, decoder.getPalette().find(0xdd, 0x08, 0x06)), 16);
	}

	void test_bitmap() {
		// Two rows of 9 pixels with padding, from the second column on
		static const byte opcodes[] = { 0x90, 0, 2, 0, 0, 0, 0, 0, 2, 0, 9, 0, 0, 0, 1, 0, 2, 0, 9, 0, 0, 0, 0, 0, 2, 0, 8, 0, 0, 0xc0, 0xff, 0x40, 0, 0xff };
		Image::PICTDecoder decoder;
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(count(decoder, 1), 3);
		TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(0, 1), 1u);
		TS_ASSERT(!decoder.hasPalette());
	}

	void test_full_palette() {
		// A bitmap with 256 grays, then a blue rectangle beside it
		static const byte pixMap[] = { 0x90, 0x80, 2, 0, 0, 0, 0, 0, 1, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 72, 0, 0,
			0, 0, 0, 8, 0, 1, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255 };
		static const byte rest[] = { 0, 0, 0, 0, 0, 1, 0, 2, 0, 0, 0, 0, 0, 1, 0, 2, 0, 0, 10, 20,
			0x0e, 0, 0, 1, 0x99, 0x31, 0, 4, 0, 4, 0, 6, 0, 6, 0xff };
		byte opcodes[sizeof(pixMap) + 256 * 8 + sizeof(rest)];
		memcpy(opcodes, pixMap, sizeof(pixMap));
		for (int i = 0; i < 256; i++) {
			byte *entry = opcodes + sizeof(pixMap) + i * 8;
			memset(entry, i, 8);
			entry[0] = 0;
		}
		memcpy(opcodes + sizeof(pixMap) + 256 * 8, rest, sizeof(rest));

		Image::PICTDecoder decoder;
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		const Graphics::Surface *surface = decoder.getSurface();
		TS_ASSERT(!surface->format.isCLUT8());
		byte r, g, b;
		surface->format.colorToRGB(surface->getPixel(5, 5), r, g, b);
		TS_ASSERT_EQUALS(r, 0);
		TS_ASSERT_EQUALS(b, 0xd4);
		surface->format.colorToRGB(surface->getPixel(1, 0), r, g, b);
		TS_ASSERT_EQUALS(r, 20);
		TS_ASSERT_EQUALS(b, 20);
	}

	void test_output_size() {
		// A rectangle in the middle, drawn twice as wide and three times as high
		static const byte opcodes[] = { 0x31, 0, 2, 0, 2, 0, 12, 0, 12, 0xff };
		Image::PICTDecoder own;
		TS_ASSERT(decode(own, opcodes, sizeof(opcodes)));
		const int width = own.getSurface()->w, height = own.getSurface()->h;

		Image::PICTDecoder decoder;
		decoder.setOutputRect(Common::Rect(width * 2, height * 3));
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(decoder.getSurface()->w, width * 2);
		TS_ASSERT_EQUALS(decoder.getSurface()->h, height * 3);
		TS_ASSERT_EQUALS(count(decoder, 1), 600);
		TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(4, 6), 1u);
		TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(3, 6), 0u);
	}

	void test_mask() {
		// Erasing draws, too. The rest is not drawn
		static const byte opcodes[] = { 0x32, 0, 2, 0, 2, 0, 12, 0, 12, 0xff };
		Image::PICTDecoder decoder;
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		const Graphics::Surface *mask = decoder.getMask();
		TS_ASSERT(mask);
		int drawn = 0;
		for (int y = 0; mask && y < mask->h; y++)
			for (int x = 0; x < mask->w; x++)
				drawn += mask->getPixel(x, y) == 0xff;
		TS_ASSERT_EQUALS(drawn, 100);
		TS_ASSERT_EQUALS(count(decoder, 1), 0);
	}

	void test_only_bitmaps() {
		static const byte opcodes[] = { 0x31, 0, 2, 0, 2, 0, 12, 0, 12, 0xff };
		Image::PICTDecoder decoder;
		decoder.setOnlyBitmaps(true);
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(count(decoder, 1), 0);
		const Graphics::Surface *mask = decoder.getMask();
		TS_ASSERT(mask);
		TS_ASSERT_EQUALS(mask ? mask->getPixel(5, 5) : 1, (uint32)0);
	}

	void test_line() {
		// From 0,0 to 10,4. The step belongs to the lower row. Then one with 45 degrees
		static const byte opcodes[] = { 0x20, 0, 0, 0, 0, 0, 4, 0, 10, 0xff };
		static const int ends[] = { 0, 3, 5, 8, 10 };
		Image::PICTDecoder decoder;
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(count(decoder, 1), 11);
		for (int y = 0; y < 5; y++) {
			TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(ends[y], y), 1u);
			TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(ends[y] + 1, y), 0u);
		}

		static const byte diagonal[] = { 0x20, 0, 0, 0, 4, 0, 4, 0, 0, 0xff };
		Image::PICTDecoder other;
		TS_ASSERT(decode(other, diagonal, sizeof(diagonal)));
		TS_ASSERT_EQUALS(count(other, 1), 5);
		for (int y = 0; y < 5; y++)
			TS_ASSERT_EQUALS(other.getSurface()->getPixel(4 - y, y), 1u);
	}

	void test_arc() {
		// The first quarter of a circle, then the one after it
		static const byte opcodes[] = { 0x61, 0, 0, 0, 0, 0, 10, 0, 10, 0, 0, 0, 90, 0xff };
		static const byte second[] = { 0x61, 0, 0, 0, 0, 0, 10, 0, 10, 0, 90, 0, 90, 0xff };
		Image::PICTDecoder decoder;
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(5, 4), 1u);
		TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(4, 4), 0u);
		TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(5, 5), 0u);
		const int quarter = count(decoder, 1);

		Image::PICTDecoder next;
		TS_ASSERT(decode(next, second, sizeof(second)));
		TS_ASSERT_EQUALS(next.getSurface()->getPixel(5, 5), 1u);
		TS_ASSERT_EQUALS(next.getSurface()->getPixel(5, 4), 0u);
		TS_ASSERT_EQUALS(count(next, 1), quarter);
	}

	void test_pattern_origin() {
		// Vertical lines, 3 pixels to the right in the window
		static const byte opcodes[] = { 0x09, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x31, 0, 0, 0, 0, 0, 1, 0, 8, 0xff };
		Image::PICTDecoder own;
		TS_ASSERT(decode(own, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(own.getSurface()->getPixel(0, 0), 1u);

		Image::PICTDecoder decoder;
		Common::Rect place(own.getSurface()->w, own.getSurface()->h);
		place.translate(3, 0);
		decoder.setOutputRect(place);
		TS_ASSERT(decode(decoder, opcodes, sizeof(opcodes)));
		TS_ASSERT_EQUALS(count(decoder, 1), 1);
		TS_ASSERT_EQUALS(decoder.getSurface()->getPixel(5, 0), 1u);
	}

	void test_broken() {
		static const byte opcodes[] = { 0x71, 0xff, 0xff, 0, 0, 0, 0, 0, 8, 0, 8, 0, 0, 0, 0, 0xa1, 0, 0, 0xff, 0xff };
		for (uint i = 0; i <= sizeof(opcodes); i++) {
			Image::PICTDecoder decoder;
			decode(decoder, opcodes, i);
		}
	}
};
