#include "common/compression/deflate.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include <cxxtest/TestSuite.h>

/**
 * A test suite for the gzip stream in common/compression/zlib.cpp.
 */
class GZipTestSuite : public CxxTest::TestSuite {
public:
	void test_seek_past_end_of_member() {
#ifdef USE_ZLIB
		// "Hello, ScummVM!" in gzip format (15 bytes), followed by a stale tail
		// whose last 4 bytes claim 4096 bytes. GZipReadStream takes size() from
		// those bytes, as it would for a save file overwritten by a shorter one.
		static const byte data[] = {
			0x1f, 0x8b, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0xff, 0xf3, 0x48,
			0xcd, 0xc9, 0xc9, 0xd7, 0x51, 0x08, 0x4e, 0x2e, 0xcd, 0xcd, 0x0d, 0xf3,
			0x55, 0x04, 0x00, 0x6f, 0xc5, 0x0b, 0x84, 0x0f, 0x00, 0x00, 0x00,
			0x00, 0x10, 0x00, 0x00
		};

		Common::ScopedPtr<Common::SeekableReadStream> stream(Common::wrapCompressedReadStream(
			new Common::MemoryReadStream(data, sizeof(data))));
		TS_ASSERT(stream);
		TS_ASSERT_EQUALS(stream->size(), 4096);

		// Seeking inside the data works
		TS_ASSERT(stream->seek(7, SEEK_SET));
		TS_ASSERT_EQUALS(stream->readByte(), 'S');

		// Seeking past the data must fail instead of looping forever
		TS_ASSERT(!stream->seek(-4, SEEK_END));
#endif
	}
};
