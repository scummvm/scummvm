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

#include "common/macresman.h"
#include "common/memstream.h"
#include "common/ptr.h"

#include "common/formats/iff_container.h"

#include "director/director.h"
#include "director/accelerator.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/picture.h"

namespace Director {

enum {
	kAcceleratorHeaderSize = 42,
	kAcceleratorMaxScoreFrames = 4000,

	// Flags
	kAcceleratorLooped = 0x01,
	kAcceleratorFromBlack = 0x02,
	kAcceleratorPacked = 0x40,

	kAcceleratorTempoScript = 2
};

bool Accelerator::isAccelerator(const Common::Path &path) {
	Common::MacFinderInfo info;
	return Common::MacResManager::getFileFinderInfo(path, info) && info.type == MKTAG('V', 'W', 'C', '0');
}

// The high bit tells not to wait for the screen, the others are signed
static int getAcceleratorTempo(uint16 value) {
	return (int16)(value << 1) >> 1;
}

bool Accelerator::load(Archive *archive, Common::SeekableReadStream &stream) {
	const uint16 version = stream.readUint16BE();
	const uint16 flags = stream.readUint16BE();
	stream.skip(4);
	const int units = stream.readSint16BE();
	_height = stream.readSint16BE();
	_depth = ABS<int>(stream.readSint16BE());
	stream.skip(4);

	const uint16 count = stream.readUint16BE();
	stream.skip(6);
	const uint16 tempoMode = stream.readUint16BE();
	_tempo = getAcceleratorTempo(stream.readUint16BE());

	if (version < 11 || version > 17 || units <= 0 || units > 4096 || _height <= 0 || _height > 4096) {
		warning("Accelerator::load(): Invalid header, version %d", version);
		return false;
	}

	if (_depth != 1 && _depth != 8) {
		warning("STUB: Accelerator::load(): %d bits per pixel", _depth);
		return false;
	}

	_width = units * 16 / _depth;
	const int maxWidth = 4096;
	if (_width > maxWidth) {
		warning("Accelerator::load(): Invalid width %d", _width);
		return false;
	}

	_isLooped = flags & kAcceleratorLooped;
	_isBlack = flags & kAcceleratorFromBlack;
	_isPacked = version >= 15 ? (flags & kAcceleratorPacked) != 0 : version >= 13;

	stream.seek(0);
	_data.resize(stream.size());
	if (stream.read(_data.data(), _data.size()) != _data.size())
		return false;

	Common::MemoryReadStream data(_data.data(), _data.size());
	data.seek(kAcceleratorHeaderSize);

	for (uint i = 0; i < count; i++) {
		FrameInfo frame;
		frame.size = data.readUint32BE();
		data.skip(2);		// The time it was made for
		frame.sound[0] = data.readUint16BE();
		frame.sound[1] = data.readUint16BE();
		frame.unpackedSize = _isPacked ? data.readUint32BE() : frame.size;
		frame.offset = data.pos();

		// A packed byte pair gives at most 128 bytes
		if (data.eos() || frame.size > data.size() - data.pos() || frame.unpackedSize / 64 > frame.size) {
			warning("Accelerator::load(): The file ends in frame %d of %d", i + 1, count);
			break;
		}

		data.skip(frame.size);
		data.skip(4);		// The size again
		_frames.push_back(frame);
	}

	if (_frames.empty())
		return false;

	_isLooped = _isLooped && _frames.size() == count && count > 1;

	_surface.create(_width, _height, Graphics::PixelFormat::createFormatCLUT8());

	if (tempoMode == kAcceleratorTempoScript)
		loadScripts(archive);
	loadTransitions(archive);
	loadPalettes(archive);

	debugC(1, kDebugLoading, "Accelerator::load(): version: %d, flags: 0x%x, size: %dx%dx%d, frames: %d, tempo: %d, scripts: %d, transitions: %d",
			version, flags, _width, _height, _depth, _frames.size(), _tempo, _scripts.size(), _transitions.size());
	return true;
}

void Accelerator::setTempo(int tempo) {
	_tempo = tempo;
	_scripts.clear();
}

static Common::SeekableReadStreamEndian *getAcceleratorResource(Archive *archive, uint32 tag, uint16 id) {
	return archive->hasResource(tag, id) ? archive->getResource(tag, id) : nullptr;
}

void Accelerator::loadScripts(Archive *archive) {
	Common::ScopedPtr<Common::SeekableReadStreamEndian> list(getAcceleratorResource(archive, MKTAG('E', 'M', 'P', 'O'), 256));
	if (!list)
		return;

	const uint16 count = list->readUint16();
	list->skip(2);
	for (uint i = 0; i < count; i++) {
		Script script;
		script.repeats = list->readSint16();
		list->skip(4);
		if (list->eos())
			break;

		Common::ScopedPtr<Common::SeekableReadStreamEndian> entries(getAcceleratorResource(archive, MKTAG('E', 'M', 'P', 'O'), 257 + i));
		if (!entries)
			continue;

		const uint16 entryCount = entries->readUint16();
		entries->skip(2);

		for (uint j = 0; j < entryCount; j++) {
			const uint16 frame = entries->readUint16();
			const uint16 tempo = entries->readUint16();
			if (entries->eos())
				break;

			script.tempos[frame] = getAcceleratorTempo(tempo);
		}

		_scripts.push_back(script);
	}
}

void Accelerator::loadTransitions(Archive *archive) {
	const int kOldEntrySize = 8, kPaletteOffset = 16;
	Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(getAcceleratorResource(archive, MKTAG('T', 'R', 'N', 'S'), 128));
	if (!stream)
		return;

	const uint16 count = stream->readUint16();
	stream->skip(2);
	const int entrySize = MAX<int>(stream->readByte(), kOldEntrySize);
	stream->skip(3);

	for (uint i = 0; i < count; i++) {
		const int64 pos = stream->pos();
		Transition transition;
		const uint16 frame = stream->readUint16();
		transition.type = stream->readUint16();
		transition.time = stream->readUint16();
		transition.chunkSize = stream->readUint16();
		transition.palette = 0;

		if (entrySize >= kPaletteOffset + 2) {
			stream->skip(8);
			transition.palette = stream->readSint16();
		}

		if (stream->eos())
			break;

		_transitions[frame] = transition;
		stream->seek(pos + entrySize);
	}
}

void Accelerator::loadPalettes(Archive *archive) {
	const int kColors = 256;
	for (auto &id : archive->getResourceIDList(MKTAG('A', 'r', 'e', 'z'))) {
		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(archive->getResource(MKTAG('A', 'r', 'e', 'z'), id));
		if (id <= 256 || !stream || stream->size() != 8 + kColors * 8)		// The others are sounds
			continue;

		byte palette[kColors * 3];
		stream->skip(8);

		for (int i = 0; i < kColors; i++) {
			stream->skip(2);
			for (int j = 0; j < 3; j++)
				palette[i * 3 + j] = stream->readUint16() >> 8;
		}

		CastMemberID palId(id - 256, DEFAULT_CAST_LIB);
		g_director->addPalette(palId, palette, kColors);
	}
}

CastMemberID Accelerator::getPalette(uint frame) const {
	// The loop frame is the first one again
	int16 palette = 0;
	for (uint i = _isLooped && frame == _frames.size() ? 1 : frame; i > 0 && !palette; i--)
		if (_transitions.contains(i))
			palette = _transitions[i].palette;

	const CastMemberID id(palette, palette < 0 ? -1 : DEFAULT_CAST_LIB);
	return palette && g_director->hasPalette(id) ? id : CastMemberID(kClutSystemMac, -1);
}

const Graphics::Surface *Accelerator::getFrame(uint frame) {
	if (!_current || frame < _current) {
		_surface.fillRect(Common::Rect(_width, _height), _isBlack ? 255 : 0);
		_current = 0;
	}
	while (_current < frame && _current < _frames.size())
		decodeFrame(_frames[_current++]);
	return &_surface;
}

void Accelerator::decodeFrame(const FrameInfo &frame) {
	if (!frame.size || !frame.unpackedSize)		// Nothing changes
		return;

	Common::MemoryReadStream packed(_data.data() + frame.offset, frame.size);
	Common::ScopedPtr<Common::SeekableReadStream> unpacked;
	Common::SeekableReadStream *stream = &packed;
	if (_isPacked) {
		Common::PackBitsReadStream bits(packed);
		unpacked.reset(bits.readStream(frame.unpackedSize));
		stream = unpacked.get();
	}

	const int kUnitSize = 2;
	const int rowSize = _width * _depth / 8;
	int x = 0, y = 0;

	while (true) {
		const uint16 code = stream->readUint16BE();
		if (code == 0xffff || stream->eos())
			break;

		if (!(code & 1)) {
			x = code >> 1;
		} else if ((code & 3) == 1) {
			y++;
			x = code >> 2;
		} else {
			y = code >> 4;
			x = stream->readUint16BE();
		}

		const uint16 length = stream->readUint16BE();
		const bool isRepeated = !(length & 1);
		byte unit[kUnitSize] = { 0, 0 };
		if (isRepeated)
			stream->read(unit, sizeof(unit));

		for (int i = 0; i < length >> 1; i++) {
			if (!isRepeated)
				stream->read(unit, sizeof(unit));
			if (stream->eos())
				break;

			// It may go on in the next line
			for (int j = 0; j < kUnitSize; j++, x++) {
				const int row = y + x / rowSize, column = x % rowSize;
				if (row >= _height)
					break;

				if (_depth == 8) {
					*(byte *)_surface.getBasePtr(column, row) = unit[j];
				} else {
					byte *dst = (byte *)_surface.getBasePtr(column * 8, row);
					for (int bit = 0; bit < 8; bit++)
						dst[bit] = (unit[j] & (0x80 >> bit)) ? 255 : 0;
				}
			}
		}
	}
}

Common::SeekableReadStreamEndian *Accelerator::getScore() const {
	const uint kFrameSize = kMainChannelSizeD2 + kSprChannelSizeD2;
	const uint length = _frames.size() - (_isLooped ? 1 : 0);

	Common::Array<Script> scripts(_scripts);
	if (scripts.empty()) {
		scripts.push_back(Script());
		scripts[0].repeats = 1;
	}

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::NO);
	out.writeUint32BE(0);

	uint count = 0;
	CastMemberID lastPalette = getPalette(1);
	for (auto &script : scripts) {
		for (int round = 0; round < MAX(script.repeats, 1); round++) {
			// More rounds than this are left out, a counter in the score would be needed for them
			if (count + length > kAcceleratorMaxScoreFrames && count) {
				warning("Accelerator::getScore(): Only %d frames are played", count);
				WRITE_BE_UINT32(out.getData(), out.size());
				return new Common::MemoryReadStreamEndian(out.getData(), out.size(), true, DisposeAfterUse::YES);
			}

			for (uint i = 1; i <= length; i++, count++) {
				const uint picture = i == 1 && count && _isLooped ? _frames.size() : i;
				byte frame[kFrameSize] = { 0 };

				int tempo = _tempo;
				const bool hasTempo = script.tempos.contains(i);
				if (hasTempo)
					tempo = script.tempos[i];
				if (hasTempo || i == 1 || _scripts.empty())
					frame[4] = tempo > 0 ? MIN(tempo, 120) : tempo ? 256 - MIN(-tempo, 30) : 128;	// 128 waits for a click

				if (_transitions.contains(i)) {
					const Transition &transition = _transitions[i];

					// Director 1 ignores the time and is as fast as it can
					frame[2] = g_director->getVersion() < 200 ? transition.time & 0x80 : transition.time;
					frame[3] = transition.chunkSize ? transition.chunkSize : 16;
					frame[5] = transition.type;
				}

				// The first one is the default palette of the movie
				const CastMemberID palette = getPalette(picture);
				if (palette != lastPalette)
					WRITE_BE_INT16(frame + 16, palette.member);
				lastPalette = palette;

				frame[1] = _frames[picture - 1].sound[0];
				WRITE_BE_UINT16(frame + 6, _frames[picture - 1].sound[1]);

				byte *sprite = frame + kMainChannelSizeD2;
				sprite[1] = kBitmapSprite;
				sprite[2] = 0x7f;		// Black and white, the colors are signed numbers
				sprite[3] = 0x80;

				WRITE_BE_UINT16(sprite + 6, picture);
				WRITE_BE_INT16(sprite + 8, _position.y);
				WRITE_BE_INT16(sprite + 10, _position.x);
				WRITE_BE_INT16(sprite + 12, _height);
				WRITE_BE_INT16(sprite + 14, _width);

				// Complete frames, in pairs of bytes
				out.writeUint16BE(2 + 2 + kFrameSize);
				out.writeByte(kFrameSize / 2);
				out.writeByte(0);
				out.write(frame, kFrameSize);
			}
		}
	}

	WRITE_BE_UINT32(out.getData(), out.size());
	return new Common::MemoryReadStreamEndian(out.getData(), out.size(), true, DisposeAfterUse::YES);
}

AcceleratorCastMember::AcceleratorCastMember(Cast *cast, uint16 castId, Accelerator *accelerator)
		: BitmapCastMember(cast, castId), _accelerator(accelerator) {
	_initialRect = _boundingRect = Common::Rect(accelerator->_width, accelerator->_height);
	_bitsPerPixel = 8;
	_pitch = accelerator->_width;
	_clut = accelerator->getPalette(castId);
	_updateFlags = 0;
	_loaded = false;
}

void AcceleratorCastMember::load() {
	if (_loaded)
		return;

	// Only the visible one is kept
	for (auto &it : *_cast->_loadedCast)
		if (it._value != this && it._value->_type == kCastBitmap)
			it._value->unload();

	_picture->_surface.copyFrom(*_accelerator->getFrame(_castId));
	_loaded = true;
}

bool Cast::loadConfigAccelerator() {
	if (!Accelerator::isAccelerator(_castArchive->getPathName()))
		return false;

	Common::ScopedPtr<Common::SeekableReadStream> stream(_castArchive->getDataFork());
	_accelerator = new Accelerator();
	if (!stream || !_accelerator->load(_castArchive.get(), *stream)) {
		delete _accelerator;
		_accelerator = nullptr;
		return false;
	}

	if (_movie->_acceleratorTempo > 0)
		_accelerator->setTempo(_movie->_acceleratorTempo);
	const Common::Point screen = _movie->_acceleratorScreen;
	if (screen.x)
		_accelerator->_position = Common::Point((screen.x - _accelerator->_width) / 2, (screen.y - _accelerator->_height) / 2);

	_version = kFileVer100;
	_frameRate = 30;
	_movieRect = Common::Rect(_accelerator->_width, _accelerator->_height);
	_bitdepth = 8;
	_castArrayStart = 1;
	_castArrayEnd = _accelerator->getFrameCount();
	_stageColor = _accelerator->_isBlack ? 255 : 0;
	_defaultPalette = _accelerator->getPalette(1);

	return true;
}

void Cast::loadCastDataAccelerator() {
	if (!_loadedCast)
		_loadedCast = new Common::HashMap<int, CastMember *>();
	for (int id = _castArrayStart; id <= _castArrayEnd; id++)
		setCastMember(id, new AcceleratorCastMember(this, id, _accelerator))->_index = id;
}

} // End of namespace Director
