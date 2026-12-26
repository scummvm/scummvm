#include <cxxtest/TestSuite.h>

#include "common/memstream.h"
#include "common/ptr.h"
#include "graphics/fonts/pfr.h"

// "A": a rectangle, also as a bitmap of 10 pixels, "B": twice an "A", the second one 3 units further to the right.
// 1000 units are the font size.
static const byte pfrTestFont[] = {
	0x50, 0x46, 0x52, 0x31, 0x00, 0x04, 0x0d, 0x0a, 0x00, 0x3a, 0x00, 0x07, 0x00, 0x3a, 0x00, 0x13,
	0x00, 0x00, 0x13, 0x00, 0x00, 0x41, 0x00, 0x41, 0x00, 0x00, 0x41, 0x00, 0x00, 0x54, 0x00, 0x0c,
	0x00, 0x00, 0x1c, 0x00, 0x00, 0x99, 0x00, 0x02, 0x02, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x13, 0x00, 0x00,
	0x41, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x41,
	0x00, 0x00, 0x54, 0x00, 0x00, 0x00, 0x03, 0xe8, 0x03, 0xe8, 0x00, 0x00, 0x00, 0x00, 0x01, 0xf4,
	0x02, 0xbc, 0x84, 0x01, 0x0d, 0x01, 0x00, 0x00, 0x04, 0x00, 0x01, 0x0a, 0x0a, 0x00, 0x00, 0x04,
	0x00, 0x00, 0x01, 0x00, 0x00, 0x0f, 0x00, 0x0f, 0x80, 0x01, 0x03, 0x07, 0x00, 0x41, 0x00, 0x00,
	0x01, 0x41, 0x42, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x0d, 0x41,
	0x01, 0xf4, 0x0c, 0x00, 0x0b, 0x41, 0x05, 0x00, 0x17, 0x41, 0x22, 0x64, 0x2c, 0x80, 0x02, 0xbc,
	0x20, 0x00, 0x00, 0x80, 0x70, 0x82, 0x00, 0x0c, 0xdd, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x03, 0x17,
	0x14, 0x10, 0x23, 0x06, 0xe8
};

class PFRTestSuite : public CxxTest::TestSuite {
public:
	void test_convert() {
		Common::MemoryReadStream stream(pfrTestFont, sizeof(pfrTestFont));
		Common::ScopedPtr<Common::SeekableReadStream> font(Graphics::convertPFRToTTF(stream));
		TS_ASSERT(font);
		if (!font)
			return;

		TS_ASSERT(seekTable(*font, MKTAG('h', 'm', 't', 'x')));
		font->skip(4);
		TS_ASSERT_EQUALS(font->readUint16BE(), 1024);
		TS_ASSERT_EQUALS(font->readSint16BE(), 205);

		TS_ASSERT(seekTable(*font, MKTAG('g', 'l', 'y', 'f')));
		static const int16 kBounds[2][4] = { { 205, 0, 614, 1434 }, { 205, 0, 621, 1434 } };
		for (int i = 0; i < 2; i++) {
			TS_ASSERT_EQUALS(font->readSint16BE(), i + 1);
			for (int j = 0; j < 4; j++)
				TS_ASSERT_EQUALS(font->readSint16BE(), kBounds[i][j]);
			TS_ASSERT_EQUALS(font->readUint16BE(), 3);
			// The last point, the instructions and the points with 5 bytes each
			font->skip(i ? 0 : 2 + 4 * 5 + 2);
		}

		TS_ASSERT(seekTable(*font, MKTAG('k', 'e', 'r', 'n')));
		font->skip(18);
		TS_ASSERT_EQUALS(font->readUint16BE(), 1);
		TS_ASSERT_EQUALS(font->readUint16BE(), 2);
		TS_ASSERT_EQUALS(font->readSint16BE(), -1024);

		TS_ASSERT(seekTable(*font, MKTAG('E', 'B', 'D', 'T')));
		static const byte kBitmap[] = { 3, 2, 1, 3, 6, 0, 0, 0, 0x80, 0x80, 0xC0 };
		font->skip(4);
		for (uint i = 0; i < sizeof(kBitmap); i++)
			TS_ASSERT_EQUALS(font->readByte(), kBitmap[i]);
	}

	void test_broken() {
		// Only the length of the data is known, whatever it says about itself
		for (uint size = 0; size < sizeof(pfrTestFont); size++) {
			byte data[sizeof(pfrTestFont)];
			memcpy(data, pfrTestFont, sizeof(data));
			Common::MemoryReadStream cut(data, size);
			delete Graphics::convertPFRToTTF(cut);
			data[size] ^= 0xFF;
			Common::MemoryReadStream changed(data, sizeof(data));
			delete Graphics::convertPFRToTTF(changed);
		}

		Common::MemoryReadStream other((const byte *)"OTTO", 4);
		TS_ASSERT(!Graphics::convertPFRToTTF(other));
	}

private:
	static bool seekTable(Common::SeekableReadStream &font, uint32 tag) {
		font.seek(4);
		const uint16 count = font.readUint16BE();
		font.seek(12);
		for (uint i = 0; i < count; i++) {
			const uint32 found = font.readUint32BE();
			font.skip(4);
			const uint32 offset = font.readUint32BE();
			font.skip(4);
			if (found == tag)
				return font.seek(offset);
		}
		return false;
	}
};
