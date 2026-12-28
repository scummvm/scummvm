#include <cxxtest/TestSuite.h>

#include "audio/audiostream.h"
#include "audio/decoders/adpcm.h"

#include "common/array.h"
#include "common/endian.h"
#include "common/memstream.h"

class ADPCMTestSuite : public CxxTest::TestSuite {
	enum { kRate = 22050, kSkipped = 128 };

	static Common::Array<byte> makeData(Audio::ADPCMType type, uint size, uint blockAlign) {
		Common::Array<byte> data(size);
		uint32 random = 12345;
		for (byte &value : data) {
			random = random * 1103515245 + 12345;
			value = random >> 16;
		}
		// Headers which the decoders accept
		if (type == Audio::kADPCM4XM)
			memset(data.data(), 0, 8);
		for (uint i = 0; type == Audio::kADPCMDK3 && i + 16 <= size; i += blockAlign) {
			WRITE_LE_UINT16(&data[i + 2], kRate);
			data[i + 14] = 20;
			data[i + 15] = 30;
		}
		return data;
	}

	static Common::Array<int16> readAll(Audio::SeekableAudioStream &stream, uint step) {
		Common::Array<int16> samples;
		Common::Array<int16> buffer(step);
		while (!stream.endOfData()) {
			const int count = stream.readBuffer(buffer.data(), step);
			if (count <= 0)
				break;
			for (int i = 0; i < count; i++)
				samples.push_back(buffer[i]);
		}
		return samples;
	}

	// The data start behind other ones and end before more of them
	void check(Audio::ADPCMType type, int channels, uint size, uint blockAlign, uint expectedFrames) {
		Common::Array<byte> file(kSkipped, 0x55);
		const Common::Array<byte> data = makeData(type, size, blockAlign);
		file.push_back(data);
		file.push_back(Common::Array<byte>(kSkipped, 0xaa));

		Common::MemoryReadStream *input = new Common::MemoryReadStream(file.data(), file.size());
		input->seek(kSkipped);
		Audio::SeekableAudioStream *stream = Audio::makeADPCMStream(input, DisposeAfterUse::YES, size, type, kRate, channels, blockAlign);
		TS_ASSERT_EQUALS(stream->getLength().totalNumberOfFrames(), (int)expectedFrames);
		TS_ASSERT_EQUALS(stream->getLength().framerate(), (int)kRate);

		const Common::Array<int16> all = readAll(*stream, 65536);
		TS_ASSERT_EQUALS(all.size(), expectedFrames * channels);

		// In small pieces, and again from the start after a part of it
		const uint step = type == Audio::kADPCMDK3 ? 4 : channels;
		TS_ASSERT(stream->rewind());
		TS_ASSERT(readAll(*stream, step * 3) == all);
		TS_ASSERT(stream->rewind());
		int16 buffer[4];
		stream->readBuffer(buffer, step);
		TS_ASSERT(stream->rewind());
		TS_ASSERT(readAll(*stream, step) == all);

		const uint frames[] = { 0, 1, 2, 63, 64, 65, 500, expectedFrames / 2, expectedFrames - 2, expectedFrames };
		for (uint frame : frames) {
			if (frame > expectedFrames)
				continue;
			TS_ASSERT(stream->seek(Audio::Timestamp(0, frame, kRate)));
			if (type == Audio::kADPCMDK3)
				frame &= ~1;
			const Common::Array<int16> rest = readAll(*stream, 65536);
			TS_ASSERT_EQUALS(rest.size(), all.size() - frame * channels);
			TS_ASSERT(rest.empty() || !memcmp(rest.data(), &all[frame * channels], rest.size() * sizeof(int16)));
		}

		TS_ASSERT(!stream->seek(Audio::Timestamp(0, expectedFrames + 2, kRate)));
		TS_ASSERT(stream->endOfData());
		delete stream;
	}

public:
	void test_oki_dvi() {
		check(Audio::kADPCMOki, 1, 1001, 0, 2002);
		check(Audio::kADPCMDVI, 1, 1001, 0, 2002);
		check(Audio::kADPCMDVI, 2, 1001, 0, 1001);
	}

	void test_xa() {
		check(Audio::kADPCMXA, 1, 128 * 9, 0, 224 * 9);
		check(Audio::kADPCMXA, 2, 128 * 9, 0, 112 * 9);
	}

	void test_apple() {
		check(Audio::kADPCMApple, 1, 34 * 20, 34, 64 * 20);
		check(Audio::kADPCMApple, 1, 34 * 20 + 12, 34, 64 * 20 + 20);
		check(Audio::kADPCMApple, 2, 68 * 20, 34, 64 * 20);
	}

	void test_ms_ima() {
		check(Audio::kADPCMMSIma, 1, 256 * 66, 256, 505 * 66);
		check(Audio::kADPCMMSIma, 2, 512 * 5, 512, 505 * 5);
		check(Audio::kADPCMMSIma, 1, 256 * 3 + 12, 256, 505 * 3 + 17);
		check(Audio::kADPCMMSIma, 1, 256 * 3 + 4, 256, 505 * 3 + 1);
	}

	void test_ms() {
		check(Audio::kADPCMMS, 1, 256 * 7, 256, 500 * 7);
		check(Audio::kADPCMMS, 2, 512 * 7, 512, 500 * 7);
		check(Audio::kADPCMMS, 1, 256 * 7 + 107, 256, 500 * 7 + 202);
	}

	void test_dk3() {
		for (uint size = 64; size < 70; size++) {
			const uint bytes = size - 16;
			check(Audio::kADPCMDK3, 2, size * 20, size, (bytes / 3 * 2 + (bytes % 3 == 2)) * 2 * 20);
		}
	}

	void test_4xm() {
		check(Audio::kADPCM4XM, 1, 4 + 800, 0, 1600);
		check(Audio::kADPCM4XM, 2, 8 + 800, 0, 800);
	}

	void test_ms_ima_header_sample() {
		// A block without changes: the predictor of the header comes first
		byte data[12] = { 0x34, 0x12 };
		Audio::SeekableAudioStream *stream = Audio::makeADPCMStream(new Common::MemoryReadStream(data, sizeof(data)), DisposeAfterUse::YES, 0, Audio::kADPCMMSIma, kRate, 1, 12);
		int16 samples[32];
		TS_ASSERT_EQUALS(stream->getLength().totalNumberOfFrames(), 17);
		TS_ASSERT_EQUALS(stream->readBuffer(samples, 32), 17);
		TS_ASSERT_EQUALS(samples[0], 0x1234);
		TS_ASSERT_EQUALS(samples[16], 0x1234);
		delete stream;
	}

	void test_loop() {
		const Common::Array<byte> data = makeData(Audio::kADPCMMSIma, 256 * 4, 256);
		Audio::SeekableAudioStream *stream = Audio::makeADPCMStream(new Common::MemoryReadStream(data.data(), data.size()), DisposeAfterUse::YES, 0, Audio::kADPCMMSIma, kRate, 1, 256);
		const Common::Array<int16> all = readAll(*stream, 65536);
		Audio::AudioStream *loop = Audio::makeLoopingAudioStream(stream, Audio::Timestamp(0, 700, kRate), Audio::Timestamp(0, 1500, kRate), 2);
		Common::Array<int16> looped(1600);
		TS_ASSERT_EQUALS(loop->readBuffer(looped.data(), 1600), 1600);
		TS_ASSERT(!memcmp(looped.data(), &all[700], 800 * sizeof(int16)));
		TS_ASSERT(!memcmp(&looped[800], &all[700], 800 * sizeof(int16)));
		delete loop;
	}
};
