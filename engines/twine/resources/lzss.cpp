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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "twine/resources/lzss.h"
#include "common/textconsole.h"

namespace TwinE {

LzssReadStream::LzssReadStream(Common::ReadStream *indata, uint32 mode, uint32 realsize) {
	_outLzssBufData = new uint8[realsize]();
	decodeLZSS(indata, mode, realsize);
	_size = realsize;
	_pos = 0;
	delete indata;
}

LzssReadStream::~LzssReadStream() {
	delete[] _outLzssBufData;
}

void LzssReadStream::decodeLZSS(Common::ReadStream *in, uint32 mode, uint32 dataSize) {
	if (in->eos() || in->err() || dataSize == 0) {
		_err = dataSize > 0;
		return;
	}

	uint32 written = 0;
	while (written < dataSize) {
		const byte flags = in->readByte();
		for (uint32 bit = 0; bit < 8 && written < dataSize; ++bit) {
			if (flags & (1 << bit)) {
				byte literal;
				if (in->read(&literal, 1) != 1) {
					_err = true;
					return;
				}
				_outLzssBufData[written++] = literal;
			} else {
				const uint16 token = in->readUint16LE();
				const uint32 length = (token & 0x0F) + mode + 1;
				const uint32 distance = (token >> 4) + 1;
				if (in->eos() || in->err() || distance > written || length > dataSize - written) {
					_err = true;
					return;
				}
				for (uint32 i = 0; i < length; ++i, ++written) {
					_outLzssBufData[written] = _outLzssBufData[written - distance];
				}
			}
		}
	}
}

bool LzssReadStream::eos() const {
	return _pos >= _size;
}

uint32 LzssReadStream::read(void *buf, uint32 dataSize) {
	if (dataSize > _size - _pos) {
		_err = true;
		return 0;
	}

	memcpy(buf, &_outLzssBufData[_pos], dataSize);
	_pos += dataSize;

	return dataSize;
}

bool LzssReadStream::seek(int64 offset, int whence) {
	if (whence == SEEK_CUR) {
		offset += _pos;
	} else if (whence == SEEK_END) {
		offset += _size;
	} else if (whence != SEEK_SET) {
		return false;
	}
	if (offset < 0 || offset > _size) {
		return false;
	}
	_pos = offset;
	return true;
}

} // namespace TwinE
