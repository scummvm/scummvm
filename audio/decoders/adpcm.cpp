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

#include "common/stream.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "audio/decoders/adpcm.h"
#include "audio/decoders/adpcm_intern.h"


namespace Audio {

// Routines to convert 12 bit linear samples to the
// Dialogic or Oki ADPCM coding format aka VOX.
// See also
//   <https://web.archive.org/web/20050421220515/http://www.comptek.ru/telephony/tnotes/tt1-13.html>
//
// IMA ADPCM support is based on
//   <https://wiki.multimedia.cx/index.php?title=IMA_ADPCM>
//
// In addition, also MS IMA ADPCM is supported. See
//   <https://wiki.multimedia.cx/index.php?title=Microsoft_IMA_ADPCM>.
//
// XA ADPCM support is based on FFmpeg/libav

ADPCMStream::ADPCMStream(Common::SeekableReadStream *stream, DisposeAfterUse::Flag disposeAfterUse, uint32 size, int rate, int channels, uint32 blockAlign)
	: _stream(stream, disposeAfterUse),
		_startpos(stream->pos()),
		_endpos(stream->size() < 0 ? _startpos + (int32)size : (int32)MIN<int64>(_startpos + (int64)size, stream->size())),
		_channels(channels),
		_blockAlign(blockAlign),
		_rate(rate) {

	reset();
}

void ADPCMStream::reset() {
	memset(&_status, 0, sizeof(_status));
	_blockPos[0] = _blockPos[1] = _blockAlign; // To make sure first header is read
}

bool ADPCMStream::rewind() {
	// TODO: Error checking.
	reset();
	_stream->seek(_startpos);
	return true;
}

bool ADPCMStream::seek(const Timestamp &where) {
	const uint32 length = getNumFrames(_endpos - _startpos);
	if (length == 0)
		return false;

	const uint32 target = where.convertToFramerate(_rate).totalNumberOfFrames();
	uint32 frame = MIN(target, length);

	rewind();

	const uint32 blockSize = getBlockSize();
	if (blockSize) {
		const uint32 blockFrames = getNumFrames(blockSize);
		if (blockFrames && frame >= blockFrames) {
			setBlockPosition(_startpos + frame / blockFrames * blockSize);
			frame %= blockFrames;
		}
	}

	// The state of the decoder at any other place is only known after decoding what is before it
	int16 buffer[1024];
	for (uint32 samples = frame * _channels; samples > 0; ) {
		const int count = readBuffer(buffer, MIN<uint32>(samples, ARRAYSIZE(buffer)));
		if (count <= 0)
			break;

		samples -= count;
	}

	return target <= length;
}


#pragma mark -


int Oki_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	int samples;
	byte data;

	for (samples = 0; samples < numSamples && !endOfData(); samples++) {
		if (_decodedSampleCount == 0) {
			data = _stream->readByte();
			_decodedSamples[0] = decodeOKI((data >> 4) & 0x0f);
			_decodedSamples[1] = decodeOKI((data >> 0) & 0x0f);
			_decodedSampleCount = 2;
		}

		// (1 - (count - 1)) ensures that _decodedSamples acts as a FIFO of depth 2
		buffer[samples] = _decodedSamples[1 - (_decodedSampleCount - 1)];
		_decodedSampleCount--;
	}

	return samples;
}

static const int16 okiStepSize[49] = {
	   16,   17,   19,   21,   23,   25,   28,   31,
	   34,   37,   41,   45,   50,   55,   60,   66,
	   73,   80,   88,   97,  107,  118,  130,  143,
	  157,  173,  190,  209,  230,  253,  279,  307,
	  337,  371,  408,  449,  494,  544,  598,  658,
	  724,  796,  876,  963, 1060, 1166, 1282, 1411,
	 1552
};

// Decode Linear to ADPCM
int16 Oki_ADPCMStream::decodeOKI(byte code) {
	int16 diff, E, samp;

	E = (2 * (code & 0x7) + 1) * okiStepSize[_status.ima_ch[0].stepIndex] / 8;
	diff = (code & 0x08) ? -E : E;
	samp = _status.ima_ch[0].last + diff;
	// Clip the values to +/- 2^11 (supposed to be 12 bits)
	samp = CLIP<int16>(samp, -2048, 2047);

	_status.ima_ch[0].last = samp;
	_status.ima_ch[0].stepIndex += _stepAdjustTable[code];
	_status.ima_ch[0].stepIndex = CLIP<int32>(_status.ima_ch[0].stepIndex, 0, ARRAYSIZE(okiStepSize) - 1);

	// * 16 effectively converts 12-bit input to 16-bit output
	return samp * 16;
}


#pragma mark -


int XA_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	int samples;
	byte *data = new byte[128];

	for (samples = 0; samples < numSamples && !endOfData(); samples++) {
		if (_decodedSampleCount == 0) {
			uint32 bytesLeft = _stream->size() - _stream->pos();
			if (bytesLeft < 128) {
				_stream->skip(bytesLeft);
				memset(&buffer[samples], 0, (numSamples - samples) * sizeof(uint16));
				samples = numSamples;
				break;
			}
			_stream->read(data, 128);
			decodeXA(data);
			_decodedSampleIndex = 0;
		}

		// _decodedSamples acts as a FIFO of depth 2 or 4;
		buffer[samples] = _decodedSamples[_decodedSampleIndex++];
		_decodedSampleCount--;
	}

	delete[] data;
	return samples;
}

static const int s_xaTable[5][2] = {
   {   0,   0 },
   {  60,   0 },
   { 115, -52 },
   {  98, -55 },
   { 122, -60 }
};

void XA_ADPCMStream::decodeXA(const byte *src) {
	int16 *leftChannel = _decodedSamples;
	int16 *rightChannel = _decodedSamples + 1;

	for (int i = 0; i < 4; i++) {
		int shift = 12 - (src[4 + i * 2] & 0xf);
		int filter = src[4 + i * 2] >> 4;
		int f0 = s_xaTable[filter][0];
		int f1 = s_xaTable[filter][1];
		int16 s_1 = _status.ima_ch[0].sample[0];
		int16 s_2 = _status.ima_ch[0].sample[1];

		for (int j = 0; j < 28; j++) {
			byte d = src[16 + i + j * 4];
			int t = (int8)(d << 4) >> 4;
			int s = (t << shift) + ((s_1 * f0 + s_2 * f1 + 32) >> 6);
			s_2 = s_1;
			s_1 = CLIP<int>(s, -32768, 32767);
			*leftChannel = s_1;
			leftChannel += _channels;
			_decodedSampleCount++;
		}

		if (_channels == 2) {
			_status.ima_ch[0].sample[0] = s_1;
			_status.ima_ch[0].sample[1] = s_2;
			s_1 = _status.ima_ch[1].sample[0];
			s_2 = _status.ima_ch[1].sample[1];
		}

		shift = 12 - (src[5 + i * 2] & 0xf);
		filter = src[5 + i * 2] >> 4;
		f0 = s_xaTable[filter][0];
		f1 = s_xaTable[filter][1];

		for (int j = 0; j < 28; j++) {
			byte d = src[16 + i + j * 4];
			int t = (int8)d >> 4;
			int s = (t << shift) + ((s_1 * f0 + s_2 * f1 + 32) >> 6);
			s_2 = s_1;
			s_1 = CLIP<int>(s, -32768, 32767);

			if (_channels == 2) {
				*rightChannel = s_1;
				rightChannel += 2;
			} else {
				*leftChannel++ = s_1;
			}
			_decodedSampleCount++;
		}

		if (_channels == 2) {
			_status.ima_ch[1].sample[0] = s_1;
			_status.ima_ch[1].sample[1] = s_2;
		} else {
			_status.ima_ch[0].sample[0] = s_1;
			_status.ima_ch[0].sample[1] = s_2;
		}
	}
}


#pragma mark -


int DVI_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	int samples;
	byte data;

	for (samples = 0; samples < numSamples && !endOfData(); samples++) {
		if (_decodedSampleCount == 0) {
			data = _stream->readByte();
			_decodedSamples[0] = decodeIMA((data >> 4) & 0x0f, 0);
			_decodedSamples[1] = decodeIMA((data >> 0) & 0x0f, _channels == 2 ? 1 : 0);
			_decodedSampleCount = 2;
		}

		// (1 - (count - 1)) ensures that _decodedSamples acts as a FIFO of depth 2
		buffer[samples] = _decodedSamples[1 - (_decodedSampleCount - 1)];
		_decodedSampleCount--;
	}

	return samples;
}

#pragma mark -


uint32 Apple_ADPCMStream::getNumFrames(uint32 size) const {
	const uint32 blockSize = getBlockSize();
	if (blockSize == 0)
		return 0;

	// The last channel has the least in an incomplete block
	const uint32 header = blockSize - _blockAlign + 2, rest = size % blockSize;
	return size / blockSize * (_blockAlign - 2) * 2 + (rest > header ? (rest - header) * 2 : 0);
}

int Apple_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	// Need to write at least one samples per channel
	assert((numSamples % _channels) == 0);

	// Current sample positions
	int samples[2] = { 0, 0};

	// Number of samples per channel
	int chanSamples = numSamples / _channels;

	for (int i = 0; i < _channels; i++) {
		_stream->seek(_streamPos[i]);

		while ((samples[i] < chanSamples) &&
		       // Last byte read and a new one needed
		       !((_stream->eos() || (_stream->pos() >= _endpos)) && (_chunkPos[i] == 0))) {

			if (_blockPos[i] == _blockAlign) {
				// 2 byte header per block
				uint16 temp = _stream->readUint16BE();

				// First 9 bits are the upper bits of the predictor
				_status.ima_ch[i].last      = (int16) (temp & 0xFF80);
				// Lower 7 bits are the step index
				_status.ima_ch[i].stepIndex =          temp & 0x007F;

				// Clip the step index
				_status.ima_ch[i].stepIndex = CLIP<int32>(_status.ima_ch[i].stepIndex, 0, 88);

				_blockPos[i] = 2;
			}

			if (_chunkPos[i] == 0) {
				// Decode data
				byte data = _stream->readByte();
				_buffer[i][0] = decodeIMA(data &  0x0F, i);
				_buffer[i][1] = decodeIMA(data >>    4, i);
			}

			// The original is interleaved block-wise, we want it sample-wise
			buffer[_channels * samples[i] + i] = _buffer[i][_chunkPos[i]];

			if (++_chunkPos[i] > 1) {
				// We're about to decode the next byte, so advance the block position
				_chunkPos[i] = 0;
				_blockPos[i]++;
			}

			samples[i]++;

			if (_channels == 2)
				if (_blockPos[i] == _blockAlign)
					// We're at the end of the block.
					// Since the channels are interleaved, skip the next block
					_stream->skip(MIN<uint32>(_blockAlign, _endpos - _stream->pos()));

			_streamPos[i] = _stream->pos();
		}
	}

	return samples[0] + samples[1];
}


#pragma mark -


uint32 MSIma_ADPCMStream::getNumFrames(uint32 size) const {
	// The header of a block has the first sample, then come groups of 8 for each channel
	const uint32 groupSize = _channels * 4, rest = size % _blockAlign;
	uint32 frames = size / _blockAlign * (1 + (_blockAlign / groupSize - 1) * 8);
	if (rest)
		frames += 1 + (rest > groupSize ? (rest - 1) / groupSize * 8 : 0);
	return frames;
}

int MSIma_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	// Need to write at least one sample per channel
	assert((numSamples % _channels) == 0);

	int samples = 0;

	while (samples < numSamples && !endOfData()) {
		if (_samplesLeft == 0 && _blockPos[0] == _blockAlign) {
			for (int i = 0; i < _channels; i++) {
				// read block header, its predictor is the first sample
				_status.ima_ch[i].last = _stream->readSint16LE();
				_status.ima_ch[i].stepIndex = CLIP<int32>(_stream->readSint16LE(), 0, ARRAYSIZE(_imaTable) - 1);
				_buffer[i][7] = _status.ima_ch[i].last;
			}

			_blockPos[0] = _channels * 4;
			_samplesLeft = 1;
		} else if (_samplesLeft == 0) {
			// Decode a set of samples
			for (int i = 0; i < _channels; i++) {
				// The stream encodes four bytes per channel at a time
				for (int j = 0; j < 4; j++) {
					byte data = _stream->readByte();
					_blockPos[0]++;
					_buffer[i][j * 2] = decodeIMA(data & 0x0f, i);
					_buffer[i][j * 2 + 1] = decodeIMA((data >> 4) & 0x0f, i);
				}
			}

			_samplesLeft = 8;
		}

		while (samples < numSamples && _samplesLeft != 0) {
			for (int i = 0; i < _channels; i++)
				buffer[samples + i] = _buffer[i][8 - _samplesLeft];

			_samplesLeft--;
			samples += _channels;
		}
	}

	return samples;
}


#pragma mark -


static const int MSADPCMAdaptCoeff1[] = {
	256, 512, 0, 192, 240, 460, 392
};

static const int MSADPCMAdaptCoeff2[] = {
	0, -256, 0, 64, 0, -208, -232
};

static const int MSADPCMAdaptationTable[] = {
	230, 230, 230, 230, 307, 409, 512, 614,
	768, 614, 512, 409, 307, 230, 230, 230
};

int16 MS_ADPCMStream::decodeMS(ADPCMChannelStatus *c, byte code) {
	int32 predictor;

	predictor = (((c->sample1) * (c->coeff1)) + ((c->sample2) * (c->coeff2))) / 256;
	predictor += (signed)((code & 0x08) ? (code - 0x10) : (code)) * c->delta;

	predictor = CLIP<int32>(predictor, -32768, 32767);

	c->sample2 = c->sample1;
	c->sample1 = predictor;
	c->delta = (MSADPCMAdaptationTable[(int)code] * c->delta) >> 8;

	if (c->delta < 16)
		c->delta = 16;

	return (int16)predictor;
}

uint32 MS_ADPCMStream::getNumFrames(uint32 size) const {
	// The header of a block has the first two samples
	const uint32 headerSize = _channels * 7, rest = size % _blockAlign;
	uint32 frames = size / _blockAlign * (2 + (MAX(_blockAlign, headerSize) - headerSize) * 2 / _channels);
	if (rest)
		frames += 2 + (MAX(rest, headerSize) - headerSize) * 2 / _channels;
	return frames;
}

int MS_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	int samples;
	byte data;
	int i;

	for (samples = 0; samples < numSamples && !endOfData(); samples++) {
		if (_decodedSampleCount == 0) {
			if (_blockPos[0] == _blockAlign) {
				// read block header
				for (i = 0; i < _channels; i++) {
					_status.ch[i].predictor = CLIP(_stream->readByte(), (byte)0, (byte)6);
					_status.ch[i].coeff1 = MSADPCMAdaptCoeff1[_status.ch[i].predictor];
					_status.ch[i].coeff2 = MSADPCMAdaptCoeff2[_status.ch[i].predictor];
				}

				for (i = 0; i < _channels; i++)
					_status.ch[i].delta = _stream->readSint16LE();

				for (i = 0; i < _channels; i++)
					_status.ch[i].sample1 = _stream->readSint16LE();

				for (i = 0; i < _channels; i++)
					_decodedSamples[_decodedSampleCount++] = _status.ch[i].sample2 = _stream->readSint16LE();

				for (i = 0; i < _channels; i++)
					_decodedSamples[_decodedSampleCount++] = _status.ch[i].sample1;

				_blockPos[0] = _channels * 7;
			} else {
				data = _stream->readByte();
				_blockPos[0]++;
				_decodedSamples[_decodedSampleCount++] = decodeMS(&_status.ch[0], (data >> 4) & 0x0f);
				_decodedSamples[_decodedSampleCount++] = decodeMS(&_status.ch[_channels - 1], data & 0x0f);
			}
			_decodedSampleIndex = 0;
		}

		// _decodedSamples acts as a FIFO of depth 2 or 4;
		buffer[samples] = _decodedSamples[_decodedSampleIndex++];
		_decodedSampleCount--;
	}

	return samples;
}


#pragma mark -

#define DK3_READ_NIBBLE(channelNo) \
do { \
	if (_topNibble) { \
		_nibble = _lastByte >> 4; \
		_topNibble = false; \
	} else { \
		_lastByte = _stream->readByte(); \
		_nibble = _lastByte & 0xf; \
		_topNibble = true; \
		--blockBytesLeft; \
		--audioBytesLeft; \
	} \
	decodeIMA(_nibble, channelNo); \
} while(0)

uint32 DK3_ADPCMStream::getNumFrames(uint32 size) const {
	if (_blockAlign == 0)
		return 0;

	// Three nibbles for two samples per channel after the header, nothing continues in the next block
	const auto getBlockFrames = [](uint32 blockSize) -> uint32 {
		if (blockSize < 16)
			return 0;

		const uint32 bytes = blockSize - 16;
		return (bytes / 3 * 2 + (bytes % 3 == 2 ? 1 : 0)) * 2;
	};

	return size / _blockAlign * getBlockFrames(_blockAlign) + getBlockFrames(size % _blockAlign);
}

bool DK3_ADPCMStream::seek(const Timestamp &where) {
	// It is always read by two samples per channel
	return Ima_ADPCMStream::seek(Timestamp(0, where.convertToFramerate(getRate()).totalNumberOfFrames() & ~1, getRate()));
}

int DK3_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	assert((numSamples % 4) == 0);

	const uint32 startOffset = (_stream->pos() - _startpos) % _blockAlign;
	uint32 audioBytesLeft = _endpos - _stream->pos();
	uint32 blockBytesLeft;
	if (startOffset != 0) {
		blockBytesLeft = _blockAlign - startOffset;
	} else {
		blockBytesLeft = 0;
	}

	int samples = 0;
	while (samples < numSamples && audioBytesLeft) {
		if (blockBytesLeft == 0) {
			blockBytesLeft = MIN(_blockAlign, audioBytesLeft);
			_topNibble = false;

			if (blockBytesLeft < 16) {
				warning("Truncated DK3 ADPCM block header");
				break;
			}

			_stream->skip(2);
			const uint16 rate = _stream->readUint16LE();
			assert(rate == getRate());
			(void)rate;
			_stream->skip(6);

			// Get predictor for both sum/diff channels
			_status.ima_ch[0].last = _stream->readSint16LE();
			_status.ima_ch[1].last = _stream->readSint16LE();

			// Get index for both sum/diff channels
			_status.ima_ch[0].stepIndex = _stream->readByte();
			_status.ima_ch[1].stepIndex = _stream->readByte();
			assert(_status.ima_ch[0].stepIndex < ARRAYSIZE(_imaTable));
			assert(_status.ima_ch[1].stepIndex < ARRAYSIZE(_imaTable));

			blockBytesLeft -= 16;
			audioBytesLeft -= 16;
		}

		DK3_READ_NIBBLE(0);
		DK3_READ_NIBBLE(1);

		*buffer++ = _status.ima_ch[0].last + _status.ima_ch[1].last;
		*buffer++ = _status.ima_ch[0].last - _status.ima_ch[1].last;

		DK3_READ_NIBBLE(0);

		*buffer++ = _status.ima_ch[0].last + _status.ima_ch[1].last;
		*buffer++ = _status.ima_ch[0].last - _status.ima_ch[1].last;

		samples += 4;

		// if the last sample of a block ends on an odd byte, the encoder adds
		// an extra alignment byte
		if (!_topNibble && blockBytesLeft == 1) {
			_stream->skip(1);
			--blockBytesLeft;
			--audioBytesLeft;
		}
	}

	return samples;
}

#undef DK3_READ_NIBBLE

#pragma mark -


// This table is used to adjust the step for use on the next sample.
// We could half the table, but since the lookup index used is always
// a 4-bit nibble, it's more efficient to just keep it as it is.
const int16 ADPCMStream::_stepAdjustTable[16] = {
	-1, -1, -1, -1, 2, 4, 6, 8,
	-1, -1, -1, -1, 2, 4, 6, 8
};

const int16 Ima_ADPCMStream::_imaTable[89] = {
		7,    8,    9,   10,   11,   12,   13,   14,
	   16,   17,   19,   21,   23,   25,   28,   31,
	   34,   37,   41,   45,   50,   55,   60,   66,
	   73,   80,   88,   97,  107,  118,  130,  143,
	  157,  173,  190,  209,  230,  253,  279,  307,
	  337,  371,  408,  449,  494,  544,  598,  658,
	  724,  796,  876,  963, 1060, 1166, 1282, 1411,
	 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
	 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
	 7132, 7845, 8630, 9493,10442,11487,12635,13899,
	15289,16818,18500,20350,22385,24623,27086,29794,
	32767
};

int16 Ima_ADPCMStream::decodeIMA(byte code, int channel, int shift) {
	int32 E = ((2 * (code & 0x7) + 1) * _imaTable[_status.ima_ch[channel].stepIndex]) >> shift;
	int32 diff = (code & 0x08) ? -E : E;
	int32 samp = CLIP<int32>(_status.ima_ch[channel].last + diff, -32768, 32767);

	_status.ima_ch[channel].last = samp;
	_status.ima_ch[channel].stepIndex += _stepAdjustTable[code];
	_status.ima_ch[channel].stepIndex = CLIP<int32>(_status.ima_ch[channel].stepIndex, 0, ARRAYSIZE(_imaTable) - 1);

	return samp;
}

void FOURXM_ADPCMStream::decode() {
	assert(_channels == 1 || _channels == 2);
	for (int i = 0; i < _channels; i++)
		_status.ima_ch[i].last = _stream->readSint16LE();
	for (int i = 0; i < _channels; i++) {
		auto stepIndex = _stream->readSint16LE();
		_status.ima_ch[i].stepIndex = stepIndex;
		if (stepIndex > 88)
			error("invalid step index %d", stepIndex);
	}
	auto size = _endpos - _stream->pos();
	_planes.resize(_channels);
	auto encodedPerChannel = size / _channels;
	for (int i = 0; i < _channels; ++i) {
		auto &plane = _planes[i];
		plane.resize(encodedPerChannel * 2);
		auto sample = 0;
		for(auto s = encodedPerChannel; s--; ) {
			byte data = _stream->readByte();
			plane[sample++] = decodeIMA(data & 0x0f, i, 4);
			plane[sample++] = decodeIMA((data >> 4) & 0x0f, i, 4);
		}
	}
}


// format is planar, we expect numSamples of L channel + numSamples of R channel to follow.
int FOURXM_ADPCMStream::readBuffer(int16 *buffer, const int numSamples) {
	assert(numSamples % _channels == 0);
	int samples = 0;
	while(samples < numSamples) {
		for(int c = 0; c != _channels; ++c) {
			auto &plane = _planes[c];
			if (_samplePos >= plane.size())
				return samples;
			buffer[samples++] = plane[_samplePos];
		}
		++_samplePos;
	}
	return samples;
}


SeekableAudioStream *makeADPCMStream(Common::SeekableReadStream *stream, DisposeAfterUse::Flag disposeAfterUse, uint32 size, ADPCMType type, int rate, int channels, uint32 blockAlign) {
	// If size is 0, take the rest of the stream
	if (!size)
		size = stream->size() - stream->pos();

	switch (type) {
	case kADPCMOki:
		return new Oki_ADPCMStream(stream, disposeAfterUse, size, rate, channels, blockAlign);
	case kADPCMMSIma:
		return new MSIma_ADPCMStream(stream, disposeAfterUse, size, rate, channels, blockAlign);
	case kADPCMMS:
		return new MS_ADPCMStream(stream, disposeAfterUse, size, rate, channels, blockAlign);
	case kADPCMDVI:
		return new DVI_ADPCMStream(stream, disposeAfterUse, size, rate, channels, blockAlign);
	case kADPCMApple:
		return new Apple_ADPCMStream(stream, disposeAfterUse, size, rate, channels, blockAlign);
	case kADPCMDK3:
		return new DK3_ADPCMStream(stream, disposeAfterUse, size, rate, channels, blockAlign);
	case kADPCMXA:
		return new XA_ADPCMStream(stream, disposeAfterUse, size, rate, channels, blockAlign);
	case kADPCM4XM:
		return new FOURXM_ADPCMStream(stream, disposeAfterUse, size, rate, channels);
	default:
		error("Unsupported ADPCM encoding");
		break;
	}
}

class PacketizedADPCMStream : public StatelessPacketizedAudioStream {
public:
	PacketizedADPCMStream(ADPCMType type, int rate, int channels, uint32 blockAlign) :
		StatelessPacketizedAudioStream(rate, channels), _type(type), _blockAlign(blockAlign) {}

protected:
	AudioStream *makeStream(Common::SeekableReadStream *data) override;

private:
	ADPCMType _type;
	uint32 _blockAlign;
};

AudioStream *PacketizedADPCMStream::makeStream(Common::SeekableReadStream *data) {
	return makeADPCMStream(data, DisposeAfterUse::YES, data->size(), _type, getRate(), getChannels(), _blockAlign);
}

PacketizedAudioStream *makePacketizedADPCMStream(ADPCMType type, int rate, int channels, uint32 blockAlign) {
	// Filter out types we can't support (they're not fully stateless)
	switch (type) {
	case kADPCMOki:
	case kADPCMXA:
	case kADPCMDVI:
		return nullptr;
	default:
		break;
	}

	return new PacketizedADPCMStream(type, rate, channels, blockAlign);
}

} // End of namespace Audio
