#include <cxxtest/TestSuite.h>

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "audio/rate.h"

/**
 * A stream of consecutive integers, so that every sample in the output can be
 * traced back to the position it was read from. Sample numbering starts at 1,
 * so input frame f of a stereo stream holds the pair (2f + 1, 2f + 2).
 */
class CountingAudioStream : public Audio::AudioStream {
public:
	CountingAudioStream(int rate, bool stereo) : _rate(rate), _stereo(stereo), _pos(0) {}

	int readBuffer(int16 *buffer, const int numSamples) override {
		for (int i = 0; i < numSamples; ++i)
			buffer[i] = (int16)(++_pos);
		return numSamples;
	}

	bool isStereo() const override { return _stereo; }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return false; }

private:
	int _rate;
	bool _stereo;
	int _pos;
};

/**
 * A stereo stream which ends in the middle of a frame. After its last sample it
 * keeps returning `result`, which is 0 at the end of the data or -1 on error.
 */
class TruncatedAudioStream : public CountingAudioStream {
public:
	TruncatedAudioStream(int rate, int samples, int result) : CountingAudioStream(rate, true), _samples(samples), _result(result) {}

	int readBuffer(int16 *buffer, const int numSamples) override {
		if (_samples == 0)
			return _result;

		const int count = CountingAudioStream::readBuffer(buffer, MIN(numSamples, _samples));
		_samples -= count;
		return count;
	}

	bool endOfData() const override { return _samples == 0; }

private:
	int _samples;
	int _result;
};

class RateTestSuite : public CxxTest::TestSuite {
public:
	/**
	 * When the output rate is an exact multiple of the input rate, every input
	 * frame is written out `factor` times in a row. A request whose frame count
	 * is not a multiple of `factor` leaves such a group half written, and the
	 * converter has to finish it on the next call rather than stall.
	 */
	void test_upsample_partial_group() {
		// 11025 Hz -> 44100 Hz, i.e. every input frame is repeated 4 times.
		Audio::RateConverter *converter = Audio::makeRateConverter(11025, 44100, true, true, false);
		CountingAudioStream input(11025, true);

		// 1882 = 4 * 470 + 2 and 1881 = 4 * 470 + 1, so both requests end in the
		// middle of a group. These are the frame counts SDL3 asks for on the
		// Emscripten backend, where the browser audio device runs at 48000 Hz.
		const int requests[3] = { 1882, 1881, 1882 };
		const int totalFrames = 1882 + 1881 + 1882;

		int16 *out = new int16[totalFrames * 2]();
		int16 *pos = out;

		for (int i = 0; i < 3; ++i) {
			const int written = converter->convert(input, (byte *)pos, sizeof(int16),
				requests[i], Audio::Mixer::kMaxMixerVolume, Audio::Mixer::kMaxMixerVolume,
				Audio::MIX_ADD);
			TS_ASSERT_EQUALS(written, requests[i]);
			pos += requests[i] * 2;
		}

		// Output frame k must be a copy of input frame k / 4, across call boundaries.
		for (int k = 0; k < totalFrames; ++k) {
			TS_ASSERT_EQUALS(out[k * 2 + 0], (int16)(2 * (k / 4) + 1));
			TS_ASSERT_EQUALS(out[k * 2 + 1], (int16)(2 * (k / 4) + 2));
		}

		// totalFrames % 4 != 0, so a group is still open.
		TS_ASSERT_EQUALS(converter->needsDraining(), true);

		delete[] out;
		delete converter;
	}

	/**
	 * The same, for a mono stream upsampled into a stereo buffer.
	 */
	void test_upsample_partial_group_mono() {
		Audio::RateConverter *converter = Audio::makeRateConverter(11025, 22050, false, true, false);
		CountingAudioStream input(11025, false);

		// 7 = 2 * 3 + 1, so the last group is cut in half.
		int16 out[7 * 2] = {};
		const int written = converter->convert(input, (byte *)out, sizeof(int16), 7,
			Audio::Mixer::kMaxMixerVolume, Audio::Mixer::kMaxMixerVolume, Audio::MIX_ADD);

		TS_ASSERT_EQUALS(written, 7);
		for (int k = 0; k < 7; ++k) {
			TS_ASSERT_EQUALS(out[k * 2 + 0], (int16)(k / 2 + 1));
			TS_ASSERT_EQUALS(out[k * 2 + 1], (int16)(k / 2 + 1));
		}

		delete converter;
	}

	/**
	 * The field configuration of the SegaCD Monkey Island 1 hang on OpenBSD:
	 * an 11025 Hz mono sound effect upsampled into a 44100 Hz stereo mixer at
	 * non-maximum volume with clamped mixing, in sndio-sized blocks of 882
	 * frames. 882 = 4 * 220 + 2, so every request ends in the middle of a
	 * group.
	 */
	void test_upsample_partial_group_sndio_blocks() {
		Audio::RateConverter *converter = Audio::makeRateConverter(11025, 44100, false, true, false);
		CountingAudioStream input(11025, false);

		const int frames = 882;
		const int totalFrames = 3 * frames;
		const uint16 volume = 192;

		int16 *out = new int16[totalFrames * 2]();
		int16 *pos = out;

		for (int i = 0; i < 3; ++i) {
			const int written = converter->convert(input, (byte *)pos, sizeof(int16),
				frames, volume, volume, Audio::MIX_CLAMPED_ADD);
			TS_ASSERT_EQUALS(written, frames);
			pos += frames * 2;
		}

		// Output frame k must be a volume-scaled copy of input frame k / 4,
		// across call boundaries.
		for (int k = 0; k < totalFrames; ++k) {
			const int16 expected = (int16)(((k / 4 + 1) * volume) / Audio::Mixer::kMaxMixerVolume);
			TS_ASSERT_EQUALS(out[k * 2 + 0], expected);
			TS_ASSERT_EQUALS(out[k * 2 + 1], expected);
		}

		// totalFrames % 4 != 0, so a group is still open.
		TS_ASSERT_EQUALS(converter->needsDraining(), true);

		delete[] out;
		delete converter;
	}

	/**
	 * When the input rate is an exact multiple of the output rate, one input
	 * frame out of `factor` is written out. No other frame may be skipped, not
	 * even between two calls or when the converter refills its buffer.
	 */
	void downsampleTest(const int factor, const bool stereo) {
		Audio::RateConverter *converter = Audio::makeRateConverter(11025 * factor, 11025, stereo, true, false);
		CountingAudioStream input(11025 * factor, stereo);

		// The muted request must skip its frames like the others.
		const int requests[5] = { 64, 1, 1023, 300, 512 };
		const int totalFrames = 64 + 1 + 1023 + 300 + 512;
		const int mutedStart = 64 + 1 + 1023;
		const int mutedEnd = mutedStart + 300;

		int16 *out = new int16[totalFrames * 2]();
		int16 *pos = out;

		for (int i = 0; i < 5; ++i) {
			const uint16 volume = i == 3 ? 0 : Audio::Mixer::kMaxMixerVolume;
			const int written = converter->convert(input, (byte *)pos, sizeof(int16),
				requests[i], volume, volume, Audio::MIX_ADD);
			TS_ASSERT_EQUALS(written, requests[i]);
			pos += requests[i] * 2;
		}

		// Output frame k must be a copy of input frame k * factor.
		for (int k = 0; k < totalFrames; ++k) {
			const bool muted = k >= mutedStart && k < mutedEnd;
			TS_ASSERT_EQUALS(out[k * 2 + 0], (int16)(muted ? 0 : stereo ? 2 * k * factor + 1 : k * factor + 1));
			TS_ASSERT_EQUALS(out[k * 2 + 1], (int16)(muted ? 0 : stereo ? 2 * k * factor + 2 : k * factor + 1));
		}

		delete[] out;
		delete converter;
	}

	void test_downsample_stereo() {
		downsampleTest(2, true);
		downsampleTest(3, true);
		downsampleTest(4, true);
	}

	void test_downsample_mono() {
		downsampleTest(2, false);
		downsampleTest(3, false);
		downsampleTest(4, false);
	}

	/**
	 * When the stream ends in the middle of a frame or fails, the converter
	 * must write out the whole frames only, and must not hold anything back.
	 */
	void truncatedTest(const int inRate, const int outRate, const int expected) {
		for (int result = 0; result >= -1; --result) {
			Audio::RateConverter *converter = Audio::makeRateConverter(inRate, outRate, true, true, false);
			TruncatedAudioStream input(inRate, 7, result);

			// The second request finds nothing left.
			for (int i = 0; i < 2; ++i) {
				int16 out[16 * 2] = {};
				const int written = converter->convert(input, (byte *)out, sizeof(int16), 16,
					Audio::Mixer::kMaxMixerVolume, Audio::Mixer::kMaxMixerVolume, Audio::MIX_ADD);
				TS_ASSERT_EQUALS(written, i == 0 ? expected : 0);
				TS_ASSERT_EQUALS(converter->needsDraining(), false);
			}

			delete converter;
		}
	}

	void test_truncated_copy() {
		truncatedTest(22050, 22050, 3);
	}

	void test_truncated_upsample() {
		truncatedTest(11025, 22050, 6);
	}

	void test_truncated_downsample() {
		truncatedTest(22050, 11025, 2);
	}

	void test_truncated_interpolate() {
		truncatedTest(33075, 22050, 2);
	}

	/**
	 * A 1:1 conversion never groups, and must not hold anything back.
	 */
	void test_copy() {
		Audio::RateConverter *converter = Audio::makeRateConverter(22050, 22050, true, true, false);
		CountingAudioStream input(22050, true);

		int16 out[5 * 2] = {};
		const int written = converter->convert(input, (byte *)out, sizeof(int16), 5,
			Audio::Mixer::kMaxMixerVolume, Audio::Mixer::kMaxMixerVolume, Audio::MIX_ADD);

		TS_ASSERT_EQUALS(written, 5);
		for (int i = 0; i < 10; ++i)
			TS_ASSERT_EQUALS(out[i], (int16)(i + 1));

		delete converter;
	}
};
