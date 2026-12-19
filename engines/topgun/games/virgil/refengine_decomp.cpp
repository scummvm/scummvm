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

#include "common/endian.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

void ReCache::allocate(uint16 elementSize, uint16 capacity) {
	_data.resize((uint32)elementSize * capacity);
	_used = 0;
	_shift = 0;
	_capacity = capacity;
	_elementSize = elementSize;
}

void ReCache::clear() {
	_used = 0;
	_shift = 0;
}

byte *ReCache::get(uint16 &key) {
	if (_used == 0)
		return nullptr;

	uint16 index = (uint16)(key >> (_shift & 31));

	if (index == 0)
		return nullptr;

	if (_used > index) {
		key = (uint16)(key - (uint16)((uint32)index << (_shift & 31)));
		return _data.data() + (uint32)(index - 1) * _elementSize;
	}

	key = (uint16)(key - (uint16)((uint32)_used << (_shift & 31)));
	return _data.data() + (uint32)(_used - 1) * _elementSize;
}

byte *ReCache::last() {
	if (_used == 0)
		return nullptr;

	return _data.data() + (uint32)(_used - 1) * _elementSize;
}

uint16 ReCache::add(const byte *source, uint16 key) {
	uint16 mask = (uint16)~(0xFFFFu << (_shift & 31));

	if (key == 0 || (key & mask) != 0)
		return (uint16)((1 << (_shift & 31)) - (key & mask));

	uint16 index = (uint16)(key >> (_shift & 31));

	if (index > _used)
		_used = index;

	while (_capacity < index) {
		uint32 destination = 0;

		for (uint32 sampleIndex = 1; sampleIndex < _capacity; sampleIndex += 2) {
			memcpy(_data.data() + destination, _data.data() + sampleIndex * _elementSize, _elementSize);
			destination += _elementSize;
		}

		_shift++;
		_used >>= 1;
		index >>= 1;
		index++;
	}

	memcpy(_data.data() + (uint32)(index - 1) * _elementSize, source, _elementSize);

	return (uint16)(1 << (_shift & 31));
}

void ReBitFile::allocate(Common::File *file, uint8 width, uint16 bufferSize, uint32 limit, uint32 base) {
	_buffer.resize(bufferSize);
	_bufferSize = bufferSize;

	init(file, width, bufferSize, limit, base);
}

void ReBitFile::init(Common::File *file, uint8 width, uint16 bufferSize, uint32 limit, uint32 base) {
	_width = width;
	_shift = 0;
	_codesLeft = 0;
	_temp = 0;
	_word = 0;
	_mask = (uint16)((1 << (width & 31)) - 1);
	_readPointer = bufferSize;
	_base = base;
	_limit = limit;
	_bufferSize = bufferSize;
	_file = file;
	_position = 0;
}

uint16 ReBitFile::bufferWord() {
	if ((uint32)_readPointer + 1 >= _buffer.size()) {
		warning("ReBitFile::bufferWord(): the read pointer %d is outside of the buffer", _readPointer);
		_readPointer += 2;
		return 0;
	}

	uint16 word = (uint16)((_buffer[_readPointer] << 8) | _buffer[_readPointer + 1]);
	_readPointer += 2;

	return word;
}

uint32 ReBitFile::codeIndex() const {
	return (_position * 8) / _width - _codesLeft;
}

uint16 ReBitFile::codesLeft() const {
	return _codesLeft;
}

int32 ReBitFile::seek(int32 target, int8 mode) {
	if (mode == 1)
		return -1;

	if (mode == 2)
		target += (int32)((_limit * 8) / _width);

	if (target != 0 && codeIndex() == (uint32)target)
		return target;

	uint32 bits = (uint32)target * (uint32)_width;
	_position = (uint32)((int32)bits >> 4) * 2;
	_shift = (int8)(16 - (bits & 0x0F));

	if (_position > _limit)
		return -1;

	_file->seek(_base + _position, SEEK_SET);

	uint32 count = _limit - _position;
	if (count > _bufferSize)
		count = _bufferSize;

	_readPointer = 0;

	uint32 received = _file->read(_buffer.data(), count);
	if (received != count)
		return 8;

	_position += count;
	_word = bufferWord();

	int32 total = (int32)((received - 2) * 8) + (int32)_shift;
	_codesLeft = (uint16)(total / (int32)_width);

	return target;
}

uint16 ReBitFile::readCode() {
	uint16 left = _codesLeft;
	_codesLeft = (uint16)(_codesLeft - 1);

	if (left != 0) {
		_shift = (int8)(_shift - (int8)_width);

		uint16 code = 0;

		if (_shift >= 0) {
			code = (uint16)(_word >> (_shift & 31));
		} else {
			_temp = (uint16)((uint32)_word << ((uint8)(-_shift) & 31));
			_word = bufferWord();
			_shift = (int8)(_shift + 16);
			code = (uint16)((_word >> (_shift & 31)) | _temp);
		}

		return (uint16)(code & _mask);
	}

	if (_position >= _limit)
		return kReBitFileInvalidCode;

	_readPointer = 0;

	uint32 count = _limit - _position;
	if (count > _bufferSize)
		count = _bufferSize;

	_requested = count;
	_received = _file->read(_buffer.data(), count);

	if (_received != _requested)
		return kReBitFileInvalidCode;

	_position += _received;
	_shift = (int8)(_shift - (int8)_width);
	_temp = (uint16)((uint32)_word << ((uint8)(-_shift) & 31));
	_word = bufferWord();
	_codesLeft = (uint16)(((int16)_shift + (int16)(_received * 8)) / (int16)_width);
	_shift = (int8)(_shift + 16);
	_temp |= (uint16)(_word >> (_shift & 31));
	_temp &= _mask;

	return _temp;
}

uint16 ReferenceEngine::decompressEntry(ReDbContext *context, const ReDbFile *header, uint16 mode, uint16 maxLength, byte *out, ReEntryRecord *record) {
	ReBitFile &bitFile = context->bitFile;
	ReCache &cache = context->cache1;
	ReError *error = context->error;
	const byte *blob = header->phraseBlob.data.data();
	const byte *phraseP = header->phraseP.data.data();
	const byte *phraseQ = header->phraseQ.data.data();
	uint32 phraseCount = (uint32)MIN(header->phraseP.data.size(), header->phraseQ.data.size()) / 2;
	uint32 blobSize = header->phraseBlob.data.size();
	uint16 endCode = header->endCode;
	uint16 shift = header->blockShift;
	uint32 entry = record->entry;
	uint16 skip = 0;
	uint16 codesRead = 0;
	uint16 byteInCode = 0;
	uint16 lastCode = 0;
	uint32 target = 0;
	uint32 markers = 0;

	if (context->lastEntry == entry) {
		if (record->produced == 0) {
			target = context->basePosition;
		} else if (record->byteCount != 0) {
			uint16 key = record->byteCount;
			const byte *sample = cache.get(key);

			if (sample == nullptr) {
				warning("ReferenceEngine::decompressEntry(): the cache has no sample for the byte %d", record->byteCount);
				return 0;
			}

			skip = key;
			codesRead = (uint16)(READ_LE_UINT16(sample) - 1);
			target = context->basePosition + (uint32)(int32)(int16)codesRead;
		} else {
			target = context->lastPosition;

			if (context->lastSkip != 0) {
				target--;
				skip = context->lastSkip;
			}
		}

		bitFile.seek((int32)target, 0);

		warning("ReferenceEngine::decompressEntry(): the last code of the entry %u is not initialised", entry);
	} else {
		cache.clear();

		uint32 last = context->lastEntry;

		if (last != 0 && last < entry && (((entry ^ (last + 1)) >> shift) == 0)) {
			target = context->basePosition;
			markers = entry - last;
		} else {
			uint16 offset = 0;

			if (shift < 2)
				offset = (uint16)((entry >> shift) << 2);
			else
				offset = (uint16)((entry >> (shift - 2)) & 0xFFFC);

			if ((uint32)offset + 4 > header->blockTable.data.size()) {
				warning("ReferenceEngine::decompressEntry(): the entry %u is outside of the block table", entry);
				return 0;
			}

			target = READ_LE_UINT32(header->blockTable.data.data() + offset);
			markers = (entry & ((1u << shift) - 1)) + 1;

			if (offset == 0)
				markers--;
		}

		codesRead = 0;
		bitFile.seek((int32)target, 0);

		uint16 code = 0;

		do {
			code = bitFile.readCode();

			if (code == endCode)
				markers--;
		} while (markers != 0 && code != kReBitFileInvalidCode);

		context->basePosition = bitFile.codeIndex();
		codesRead = 0;
		lastCode = code;
	}

	if (lastCode == kReBitFileInvalidCode) {
		error->setInternal(4, 0xFEA0, kReOriginDecompress);
		return 0;
	}

	context->lastEntry = entry;

	uint16 written = 0;

	while (true) {
		if (bitFile.codesLeft() == 0 && mode != 2 && context->cookie != 0)
			warning("ReferenceEngine::decompressEntry(): the progress callback is not supported");

		uint16 code = bitFile.readCode();
		codesRead++;
		byteInCode = 0;

		if (code == kReBitFileInvalidCode) {
			error->setInternal(4, 0xFEA0, kReOriginDecompress);
			break;
		}

		if (code == endCode) {
			if (mode == 2)
				error->setInternal(8, 0xFF2D, kReOriginDecompress);
			else if (error->severity == 0)
				error->setInternal(4, 0xFEA0, kReOriginDecompress);

			context->lastSkip = 0;
			context->lastPosition = bitFile.codeIndex();

			return written;
		}

		uint16 stack[kReDecodeStackSize];
		uint16 stackTop = 0;
		uint16 current = code;

		while (true) {
			if (current >= phraseCount) {
				warning("ReferenceEngine::decompressEntry(): the code %d is outside of the phrase tables", current);
				context->lastPosition = bitFile.codeIndex();
				context->lastSkip = byteInCode;
				return written;
			}

			uint16 q = READ_LE_UINT16(phraseQ + current * 2);
			uint16 p = READ_LE_UINT16(phraseP + current * 2);

			if ((int16)(2 * header->phraseNodeStart) > (int16)(current * 2) || q == 0xFFFF) {
				const byte *source = nullptr;
				uint32 sourceIndex = 0;
				int16 remaining = 0;

				if (q == 0xFFFF) {
					source = phraseP + current * 2;
					remaining = (int16)0xFFFF;
				} else {
					uint32 needed = ((int16)q > 0) ? q : 1;

					if ((uint32)p + needed > blobSize) {
						warning("ReferenceEngine::decompressEntry(): the phrase %d is outside of the phrase data", current);
						context->lastPosition = bitFile.codeIndex();
						context->lastSkip = byteInCode;
						return written;
					}

					source = blob + p;
					remaining = (int16)q;
				}

				while (true) {
					byteInCode++;

					if (skip != 0) {
						skip--;
					} else {
						record->byteCount++;

						byte sample[kReCacheElementSize];
						WRITE_LE_UINT16(sample, codesRead);
						WRITE_LE_UINT16(sample + 2, byteInCode);
						cache.add(sample, record->byteCount);

						byte value = source[sourceIndex];
						if (value == 0xFF)
							value = 0x0A;

						out[written] = value;
						written++;

						if ((int16)(written - 1) >= (int16)(maxLength - 2) || (mode == 2 && value == 0x0A)) {
							context->lastPosition = bitFile.codeIndex();
							context->lastSkip = byteInCode;
							return written;
						}
					}

					sourceIndex++;
					remaining--;

					if (remaining <= 0)
						break;
				}

				if (stackTop == 0)
					break;

				stackTop--;
				current = stack[stackTop];
			} else {
				if (stackTop >= kReDecodeStackSize) {
					warning("ReferenceEngine::decompressEntry(): the phrase stack is full");
					context->lastPosition = bitFile.codeIndex();
					context->lastSkip = byteInCode;
					return written;
				}

				stack[stackTop] = q;
				stackTop++;
				current = p;
			}
		}
	}

	context->lastPosition = bitFile.codeIndex();
	context->lastSkip = byteInCode;

	return written;
}

} // End of namespace Topgun
