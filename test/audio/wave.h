#include <cxxtest/TestSuite.h>

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "audio/decoders/wave.h"
#include "audio/decoders/wave_types.h"

#include "common/memstream.h"

class WaveDecoderTestSuite : public CxxTest::TestSuite {
private:
	static void writeChunkHeader(Common::WriteStream &out, const char *id, uint32 size) {
		out.write(id, 4);
		out.writeUint32LE(size);
	}

	static void writeFmtBase(Common::WriteStream &out, uint16 formatTag, uint16 channels,
	                         uint32 rate, uint32 avgBytesPerSec, uint16 blockAlign, uint16 bitsPerSample) {
		out.writeUint16LE(formatTag);
		out.writeUint16LE(channels);
		out.writeUint32LE(rate);
		out.writeUint32LE(avgBytesPerSec);
		out.writeUint16LE(blockAlign);
		out.writeUint16LE(bitsPerSample);
	}

	static void writeStandardMSADPCMCoefs(Common::WriteStream &out) {
		static const int16 coefs[7][2] = {
			{ 256,    0 },
			{ 512, -256 },
			{   0,    0 },
			{ 192,   64 },
			{ 240,    0 },
			{ 460, -208 },
			{ 392, -232 }
		};
		for (int i = 0; i < 7; ++i) {
			out.writeSint16LE(coefs[i][0]);
			out.writeSint16LE(coefs[i][1]);
		}
	}

public:
	void test_load_pcm_wav() {
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		const int16 pcmSamples[4] = { 1000, -2000, 3000, -4000 };
		const uint32 dataSize = sizeof(pcmSamples);
		const uint32 riffSize = 4 + (8 + 16) + (8 + dataSize);

		writeChunkHeader(out, "RIFF", riffSize);
		out.write("WAVE", 4);
		writeChunkHeader(out, "fmt ", 16);
		writeFmtBase(out, Audio::kWaveFormatPCM, 1, 22050, 44100, 2, 16);
		writeChunkHeader(out, "data", dataSize);
		for (int i = 0; i < 4; ++i)
			out.writeSint16LE(pcmSamples[i]);

		Common::MemoryReadStream in(out.getData(), out.size());
		int size = 0, rate = 0, blockAlign = 0, samplesPerBlock = 0;
		byte flags = 0;
		uint16 wavType = 0;

		TS_ASSERT(Audio::loadWAVFromStream(in, size, rate, flags, &wavType, &blockAlign, &samplesPerBlock));
		TS_ASSERT_EQUALS(size, (int)dataSize);
		TS_ASSERT_EQUALS(rate, 22050);
		TS_ASSERT_EQUALS(wavType, (uint16)Audio::kWaveFormatPCM);
		TS_ASSERT_EQUALS(blockAlign, 2);
		TS_ASSERT_EQUALS(samplesPerBlock, 1);
		TS_ASSERT_EQUALS(flags, (byte)(Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN));

		in.seek(0);
		Audio::SeekableAudioStream *stream = Audio::makeWAVStream(&in, DisposeAfterUse::NO);
		TS_ASSERT(stream != nullptr);
		int16 decoded[4] = { 0 };
		TS_ASSERT_EQUALS(stream->readBuffer(decoded, 4), 4);
		for (int i = 0; i < 4; ++i)
			TS_ASSERT_EQUALS(decoded[i], pcmSamples[i]);
		delete stream;
	}

	void test_load_ms_adpcm_wav() {
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		const uint16 blockAlign = 16;
		const uint16 samplesPerBlock = 20; // 2 header samples + (16 - 7) * 2 nibbles
		const uint32 fmtSize = 50; // 16 + 2 (cbSize) + 2 (samplesPerBlock) + 2 (numCoef) + 7 * 4 (coefs)
		const uint32 factSize = 4;
		const uint32 dataSize = blockAlign;
		const uint32 riffSize = 4 + (8 + fmtSize) + (8 + factSize) + (8 + dataSize);

		writeChunkHeader(out, "RIFF", riffSize);
		out.write("WAVE", 4);
		writeChunkHeader(out, "fmt ", fmtSize);
		writeFmtBase(out, Audio::kWaveFormatMSADPCM, 1, 11025, 8820, blockAlign, 4);
		out.writeUint16LE(32); // cbSize
		out.writeUint16LE(samplesPerBlock);
		out.writeUint16LE(7); // wNumCoef
		writeStandardMSADPCMCoefs(out);

		writeChunkHeader(out, "fact", factSize);
		out.writeUint32LE(samplesPerBlock);

		writeChunkHeader(out, "data", dataSize);
		// Mono MS-ADPCM block: predictor=0, delta=16, sample1=100, sample2=0, 9 zero/low nibbles
		out.writeByte(0);
		out.writeSint16LE(16);
		out.writeSint16LE(100);
		out.writeSint16LE(0);
		out.writeByte(0x10);
		for (int i = 1; i < 9; ++i)
			out.writeByte(0);

		Common::MemoryReadStream in(out.getData(), out.size());
		int size = 0, rate = 0, outBlockAlign = 0, outSamplesPerBlock = 0;
		byte flags = 0;
		uint16 wavType = 0;

		TS_ASSERT(Audio::loadWAVFromStream(in, size, rate, flags, &wavType, &outBlockAlign, &outSamplesPerBlock));
		TS_ASSERT_EQUALS(size, (int)dataSize);
		TS_ASSERT_EQUALS(rate, 11025);
		TS_ASSERT_EQUALS(wavType, (uint16)Audio::kWaveFormatMSADPCM);
		TS_ASSERT_EQUALS(outBlockAlign, (int)blockAlign);
		TS_ASSERT_EQUALS(outSamplesPerBlock, (int)samplesPerBlock);
		TS_ASSERT_EQUALS(flags, (byte)Audio::FLAG_16BITS);

		in.seek(0);
		Audio::SeekableAudioStream *stream = Audio::makeWAVStream(&in, DisposeAfterUse::NO);
		TS_ASSERT(stream != nullptr);
		int16 decoded[4] = { 0 };
		TS_ASSERT_EQUALS(stream->readBuffer(decoded, 4), 4);
		TS_ASSERT_EQUALS(decoded[0], 0);
		TS_ASSERT_EQUALS(decoded[1], 100);
		TS_ASSERT_EQUALS(decoded[2], 116);
		TS_ASSERT_EQUALS(decoded[3], 116);
		delete stream;
	}

	void test_load_ms_adpcm_invalid_headers() {
		// Case 1: fmt header too short (18 bytes -> fmtRemaining = 2 < 6)
		{
			Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
			writeChunkHeader(out, "RIFF", 4 + (8 + 18) + (8 + 16));
			out.write("WAVE", 4);
			writeChunkHeader(out, "fmt ", 18);
			writeFmtBase(out, Audio::kWaveFormatMSADPCM, 1, 11025, 8820, 16, 4);
			out.writeUint16LE(0); // cbSize
			writeChunkHeader(out, "data", 16);
			for (int i = 0; i < 16; ++i)
				out.writeByte(0);

			Common::MemoryReadStream in(out.getData(), out.size());
			int size = 0, rate = 0;
			byte flags = 0;
			TS_ASSERT(!Audio::loadWAVFromStream(in, size, rate, flags));
		}

		// Case 2: cbSize smaller than required for numCoef
		{
			Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
			writeChunkHeader(out, "RIFF", 4 + (8 + 50) + (8 + 16));
			out.write("WAVE", 4);
			writeChunkHeader(out, "fmt ", 50);
			writeFmtBase(out, Audio::kWaveFormatMSADPCM, 1, 11025, 8820, 16, 4);
			out.writeUint16LE(10); // cbSize too small for 7 coefs (needs 32)
			out.writeUint16LE(20);
			out.writeUint16LE(7);
			writeStandardMSADPCMCoefs(out);
			writeChunkHeader(out, "data", 16);
			for (int i = 0; i < 16; ++i)
				out.writeByte(0);

			Common::MemoryReadStream in(out.getData(), out.size());
			int size = 0, rate = 0;
			byte flags = 0;
			TS_ASSERT(!Audio::loadWAVFromStream(in, size, rate, flags));
		}

		// Case 3: fmt chunk truncated before all numCoef entries fit
		{
			Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
			writeChunkHeader(out, "RIFF", 4 + (8 + 26) + (8 + 16));
			out.write("WAVE", 4);
			writeChunkHeader(out, "fmt ", 26);
			writeFmtBase(out, Audio::kWaveFormatMSADPCM, 1, 11025, 8820, 16, 4);
			out.writeUint16LE(32); // cbSize claims 32, but only 26-16-6 = 4 bytes remain
			out.writeUint16LE(20);
			out.writeUint16LE(7);
			out.writeUint32LE(0);
			writeChunkHeader(out, "data", 16);
			for (int i = 0; i < 16; ++i)
				out.writeByte(0);

			Common::MemoryReadStream in(out.getData(), out.size());
			int size = 0, rate = 0;
			byte flags = 0;
			TS_ASSERT(!Audio::loadWAVFromStream(in, size, rate, flags));
		}
	}

	void test_load_ima_adpcm_wav() {
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		const uint16 blockAlign = 512;
		const uint16 samplesPerBlock = 1017;

		writeChunkHeader(out, "RIFF", 4 + (8 + 20) + (8 + blockAlign));
		out.write("WAVE", 4);
		writeChunkHeader(out, "fmt ", 20);
		writeFmtBase(out, Audio::kWaveFormatMSIMAADPCM, 1, 22050, 11100, blockAlign, 4);
		out.writeUint16LE(2); // cbSize
		out.writeUint16LE(samplesPerBlock);
		writeChunkHeader(out, "data", blockAlign);
		for (int i = 0; i < blockAlign; ++i)
			out.writeByte(0);

		Common::MemoryReadStream in(out.getData(), out.size());
		int size = 0, rate = 0, outBlockAlign = 0, outSamplesPerBlock = 0;
		byte flags = 0;
		uint16 wavType = 0;

		TS_ASSERT(Audio::loadWAVFromStream(in, size, rate, flags, &wavType, &outBlockAlign, &outSamplesPerBlock));
		TS_ASSERT_EQUALS(wavType, (uint16)Audio::kWaveFormatMSIMAADPCM);
		TS_ASSERT_EQUALS(outBlockAlign, (int)blockAlign);
		TS_ASSERT_EQUALS(outSamplesPerBlock, (int)samplesPerBlock);
	}
};
