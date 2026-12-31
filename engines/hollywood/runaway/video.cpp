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
#include "common/file.h"
#include "common/memstream.h"
#include "common/str.h"
#include "common/stream.h"
#include "common/textconsole.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/video.h"
#include "video/avi_decoder.h"
#include "video/bink_decoder.h"
#include "video/qt_decoder.h"

namespace Hollywood {

bool restoreRunawayBinkHeader(Common::SeekableReadStream &codebook, const char *name, byte *header, bool checkReplacement) {
	byte entry[2048];
	// Each named Bink header is XOR chained with the previous byte.
	const byte key = codebook.readUint32LE();
	const uint count = codebook.readUint32LE();
	if (count > 256 || codebook.size() != (int64)(8 + count * (15 + sizeof(entry))))
		return false;
	for (uint i = 0; i < count; ++i) {
		byte encodedName[15];
		codebook.seek(8 + i * sizeof(encodedName));
		if (codebook.read(encodedName, sizeof(encodedName)) != sizeof(encodedName))
			return false;
		char decodedName[16] = {};
		byte previous = key;
		for (uint j = 0; j < sizeof(encodedName); ++j) {
			decodedName[j] = encodedName[j] ^ previous;
			previous = encodedName[j];
		}
		if (!Common::String(decodedName).equalsIgnoreCase(name))
			continue;
		codebook.seek(8 + count * 15 + i * sizeof(entry));
		if (codebook.read(entry, sizeof(entry)) != sizeof(entry) || (checkReplacement && memcmp(entry + 1024, header, 1024)))
			return false;
		previous = key;
		for (uint j = 0; j < 1024; ++j) {
			header[j] = entry[j] ^ previous;
			previous = entry[j];
		}
		return true;
	}
	return false;
}

bool RunawayVideoClip::load(const char *name) {
	close();
	Common::File file;
	if (!file.open(Common::Path(name)))
		return false;
	const int64 fileSize = file.size();
	if (fileSize < 1024 || fileSize > 256 * 1024 * 1024)
		return false;
	_data.resize((uint)fileSize);
	if (file.read(_data.data(), _data.size()) != _data.size())
		return false;
	const uint32 tag = READ_BE_UINT32(_data.data());
	const bool isMP4 = READ_BE_UINT32(_data.data() + 4) == MKTAG('f', 't', 'y', 'p');
	if (!isMP4 && tag != MKTAG('R', 'I', 'F', 'F') && (tag >> 8) != MKTAG(0, 'B', 'I', 'K')) {
		Common::File codebook;
		bool found = false;
		if (codebook.open("DATAVC00.000")) {
			found = restoreRunawayBinkHeader(codebook, name, _data.data());
		} else if (codebook.open("DATAVC00.001")) {
			// CD releases store AVI headers as sums of the original and replacement.
			byte entry[2048], header[1024];
			const byte *replacement = entry + sizeof(header);
			int64 bestPadding = fileSize;
			while (codebook.read(entry, sizeof(entry)) == sizeof(entry)) {
				if (memcmp(replacement, _data.data(), sizeof(header)))
					continue;
				for (uint i = 0; i < sizeof(header); ++i)
					entry[i] -= replacement[i];

				// The Dutch CD reuses the same replacement for H01 and H02.
				// Prefer the RIFF size that leaves the least trailing padding.
				const int64 padding = fileSize - 8 - READ_LE_UINT32(entry + 4);
				if (padding < 0 || padding >= bestPadding)
					continue;
				memcpy(header, entry, sizeof(header));
				bestPadding = padding;
				found = true;
				if (!padding)
					break;
			}
			if (found)
				memcpy(_data.data(), header, sizeof(header));
		}
		if (!found)
			return false;
	}
	if (isMP4) {
		_decoder.reset(new Video::QuickTimeDecoder());
	} else if ((READ_BE_UINT32(_data.data()) >> 8) == MKTAG(0, 'B', 'I', 'K')) {
#ifdef USE_BINK
		_decoder.reset(new Video::BinkDecoder());
#else
		warning("Runaway: this release requires Bink video support");
		return false;
#endif
	} else if (READ_BE_UINT32(_data.data()) == MKTAG('R', 'I', 'F', 'F') &&
			READ_BE_UINT32(_data.data() + 8) == MKTAG('A', 'V', 'I', ' ')) {
		_decoder.reset(new Video::AVIDecoder());
	} else {
		return false;
	}
	if (!_decoder->loadStream(new Common::MemoryReadStream(_data.data(), _data.size())) ||
			_decoder->getAudioTrackCount() || !_decoder->getFrameCount()) {
		close();
		return false;
	}
	// The Czech DVD's MS Video 1 publisher logo only decodes to RGB555.
	// ManagedSurface::blitFrom converts it to RGB565 while scaling.
	const Graphics::PixelFormat rgb555(2, 5, 5, 5, 0, 10, 5, 0, 0);
	if ((!_decoder->setOutputPixelFormat(kRunawayRGB565) && _decoder->getPixelFormat() != rgb555) ||
			!decodeToFrame(0)) {
		close();
		return false;
	}
	return true;
}

void RunawayVideoClip::close() {
	_decoder.reset();
	_frame = _decodedFrame = nullptr;
	_data.clear();
	_cachedFrames.clear();
	_cacheBytes = 0;
	_heldFrame.free();
}

bool RunawayVideoClip::isBink() const {
	return _decoder && (READ_BE_UINT32(_data.data()) >> 8) == MKTAG(0, 'B', 'I', 'K');
}

void RunawayVideoClip::cacheFrames(uint first, uint last) {
	if (!_decoder || first > last || last >= frameCount()) {
		return;
	}
	_cachedFrames.resize(frameCount());
	uint count = 0;
	for (uint i = first; i <= last; ++i) {
		if (!_cachedFrames[i].enabled) {
			++count;
		}
	}
	// Retain short shots, including the demo's embedded AVI talking portraits.
	const uint64 bytes = (uint64)count * width() * height() * _frame->format.bytesPerPixel;
	if (_cacheBytes + bytes > 64 * 1024 * 1024) {
		return;
	}
	_cacheBytes += (uint32)bytes;
	for (uint i = first; i <= last; ++i) {
		_cachedFrames[i].enabled = true;
		if ((int)i == _decoder->getCurFrame() && _decodedFrame) {
			_cachedFrames[i].surface.copyFrom(*_decodedFrame);
		}
	}
}

bool RunawayVideoClip::useCachedFrame(uint frame) {
	if (frame >= _cachedFrames.size() || !_cachedFrames[frame].surface.w) {
		return false;
	}
	_frame = &_cachedFrames[frame].surface.rawSurface();
	return true;
}

uint RunawayVideoClip::frameAtTime(uint32 milliseconds) const {
	if (!_decoder)
		return 0;
	const Audio::Timestamp duration = _decoder->getDuration();
	const uint frames = duration.totalNumberOfFrames();
	return frames ? (uint64)milliseconds * frameCount() * duration.framerate() / (1000ULL * frames) : 0;
}

bool RunawayVideoClip::seekToFrame(uint frame) {
	if (!_decoder || frame >= _decoder->getFrameCount())
		return false;
	if (useCachedFrame(frame)) {
		return true;
	}
	// Keep Bink's decoded reference frames for forward seeks. The GOG movies
	// have only an initial keyframe, so seeking would decode them from scratch.
	if (_decoder->getCurFrame() != (int)frame &&
			(_decoder->getCurFrame() > (int)frame || !isBink())) {
		_frame = _decodedFrame = nullptr;
		if (!_decoder->seekToFrame(frame))
			return false;
	}
	return decodeToFrame(frame);
}

bool RunawayVideoClip::decodeToFrame(uint frame) {
	if (!_decoder || frame >= _decoder->getFrameCount())
		return false;
	if (useCachedFrame(frame)) {
		return true;
	}
	if (_decoder->getCurFrame() > (int)frame)
		return seekToFrame(frame);
	return decodeFrames(frame);
}

bool RunawayVideoClip::decodeFrames(uint frame) {
	while (_decoder->getCurFrame() < (int)frame && !_decoder->endOfVideo()) {
		const int previousFrame = _decoder->getCurFrame();
		const Graphics::Surface *decoded = _decoder->decodeNextFrame();
		if (decoded && _decoder->getCurFrame() > previousFrame) {
			_decodedFrame = decoded;
			const uint decodedNumber = _decoder->getCurFrame();
			if (decodedNumber < _cachedFrames.size() && _cachedFrames[decodedNumber].enabled) {
				_cachedFrames[decodedNumber].surface.copyFrom(*decoded);
			}
		} else {
			warning("Runaway: unable to decode video frame %d", _decoder->getCurFrame());
			return false;
		}
	}
	_frame = _decodedFrame;
	return _frame != nullptr && _decoder->getCurFrame() == (int)frame;
}

void RunawayVideoClip::draw(Graphics::ManagedSurface &surface, const Common::Rect &destination) const {
	if (_frame)
		surface.blitFrom(*_frame, Common::Rect(_frame->w, _frame->h), destination);
}

void RunawayVideoClip::drawRegion(Graphics::ManagedSurface &surface, const Common::Rect &source, const Common::Rect &destination) const {
	if (_frame && Common::Rect(_frame->w, _frame->h).contains(source))
		surface.blitFrom(*_frame, source, destination);
}

} // End of namespace Hollywood
