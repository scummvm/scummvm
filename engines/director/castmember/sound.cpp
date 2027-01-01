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

#include "director/director.h"
#include "director/cast.h"
#include "director/sound.h"
#include "director/castmember/sound.h"
#include "director/lingo/lingo-the.h"

namespace Director {

SoundCastMember::SoundCastMember(Cast *cast, uint16 castId)
		: CastMember(cast, castId) {
	_type = kCastSound;
	_audio = nullptr;
	_looping = 0;
}

SoundCastMember::SoundCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {
	_type = kCastSound;
	_audio = nullptr;
	_looping = version >= kFileVer400;	// Members without info are looped
}

SoundCastMember::SoundCastMember(Cast *cast, uint16 castId, SoundCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastSound;
	_loaded = false;
	_audio = nullptr;
	_looping = source._looping;
	_goesOn = source._goesOn;
	_fileData = source._fileData;

	if (cast == source._cast)
		_children = source._children;
	warning("SoundCastMember(): Duplicating source %d to target %d! This is unlikely to work properly, as the resource loader is based on the cast ID", source._castId, castId);
}

SoundCastMember::~SoundCastMember() {
	if (_audio)
		delete _audio;
}

Common::String SoundCastMember::formatInfo() {
	return Common::String::format(
		"looping: %d", _looping
	);
}

void SoundCastMember::load() {
	if (_loaded && !_needsReload)
		return;

	_needsReload = false;
	delete _audio;
	_audio = nullptr;
	_playsOnce = false;
	_cuePoints.clear();

	uint32 tag = 0;
	uint32 sndId = 0;

	MoaSoundFormatDecoder *sndFormat = nullptr;

	if (_cast->_version < kFileVer400) {
		tag = MKTAG('S', 'N', 'D', ' ');
		sndId = (uint16)(_castId + _cast->_castIDoffset);
	} else if (_cast->_version >= kFileVer400 && _cast->_version < kFileVer600) {
		for (auto &it : _children) {
			if (it.tag == MKTAG('s', 'n', 'd', ' ') || it.tag == MKTAG('S', 'N', 'D', ' ')) {
				sndId = it.index;
				tag = it.tag;
				break;
			}
		}
		if (!sndId) {
			warning("SoundCastMember::load(): No snd resource found in %d children, falling back to D3", _children.size());
			tag = MKTAG('S', 'N', 'D', ' ');
			sndId = (uint16)(_castId + _cast->_castIDoffset);
		}
	} else if (_cast->_version >= kFileVer600) {
		for (auto &it : _children) {
			if (it.tag == MKTAG('s', 'n', 'd', ' ')) {
				sndId = it.index;
				tag = it.tag;
			} else if (it.tag == MKTAG('s', 'n', 'd', 'H')) {
				Common::SeekableReadStreamEndian *sndData = _cast->getResource(it.tag, it.index);
				if (!sndFormat)
					sndFormat = new MoaSoundFormatDecoder();
				sndFormat->loadHeaderStream(*sndData);
				delete sndData;
			} else if (it.tag == MKTAG('s', 'n', 'd', 'S')) {
				Common::SeekableReadStreamEndian *sndData = _cast->getResource(it.tag, it.index);
				if (!sndFormat)
					sndFormat = new MoaSoundFormatDecoder();
				sndFormat->loadSampleStream(*sndData);
				delete sndData;
			} else if (it.tag == MKTAG('e', 'd', 'i', 'M')) {
				Common::SeekableReadStreamEndian *sndData = _cast->getResource(it.tag, it.index);
				Common::String format =  _cast->getCastMemberInfo(_castId)->mediaFormatName.c_str();

				if (!_audio) {
					if (MoaStreamDecoder::isSupported(format)) {
						_audio = new MoaStreamDecoder(format, sndData);
						continue;
					} else {
						warning("SoundCastMember::load(): Unsupported ediM format '%s' in sound cast member %d", format.c_str(), _castId);
					}
				} else {
					warning("SoundCastMember::load(): Multiple ediM resources in sound cast member %d", _castId);
				}
				delete sndData;
			} else if (it.tag == MKTAG('c', 'u', 'p', 't')) {
				Common::SeekableReadStreamEndian *sndData = _cast->getResource(it.tag, it.index);

				const int32 numCuePoints = sndData->readSint32BE();
				for (int i = 0; i < numCuePoints && sndData->pos() + 36 <= sndData->size(); i++) {
					CuePoint cuePoint;
					cuePoint.time = sndData->readSint32BE();
					cuePoint.name = _cast->decodeString(sndData->readPascalString(false)).encode(Common::kUtf8);
					sndData->seek(8 + 36 * i + 32);
					_cuePoints.push_back(cuePoint);

					debugC(2, kDebugLoading, "    Cue point %d: %d (%s) in sound cast member %d", i, cuePoint.time, cuePoint.name.c_str(), _castId);
				}
				delete sndData;
			} else {
				debugC(2, kDebugLoading, "SoundCastMember::load(): Ignoring unknown tag '%s' in sound cast member %d", tag2str(it.tag), _castId);
			}
		}

	}


	if (_audio) {
		delete sndFormat;
		_loaded = true;
		return;
	}

	if (sndFormat) {
		_audio = sndFormat;
		cleanLoop();
		_loaded = true;
		return;
	}

	Common::SeekableReadStreamEndian *sndData = _cast->getResource(tag, sndId);
	if (!sndData) {
		tag = MKTAG('s', 'n', 'd', ' ');
		sndData = _cast->getResource(tag, sndId);
	}

	if (sndData == nullptr || sndData->size() == 0) {
		// audio file is linked, load from the filesystem
		Common::String res = _fileData.empty() ? _cast->getLinkedPath(_castId) : Common::String();
		if (!res.empty() || !_fileData.empty()) {

			debugC(2, kDebugLoading, "****** Loading file '%s', cast id: %d", res.c_str(), sndId);
			AudioFileDecoder *audio = _fileData.empty() ? new AudioFileDecoder(res) : new AudioFileDecoder(_fileData);
			_audio = audio;
			if (g_director->getVersion() >= 600 && !audio->readCuePoints(_cuePoints)) {
				delete _audio;
				_audio = nullptr;
			}

			// Linked sound files always have the loop flag disabled
			_looping = 0;
		} else {
			warning("Sound::load(): no resource or info found for cast member %d, skipping", _castId);
		}
	} else {
		debugC(2, kDebugLoading, "****** Loading '%s' id: %d, %d bytes", tag2str(tag), sndId, (int)sndData->size());
		SNDDecoder *audio = new SNDDecoder();
		audio->loadStream(*sndData);
		_audio = audio;
		_size = sndData->size();
		if (_cast->_version < kFileVer400) {
			// The looping flag wasn't added to sound cast members until D4.
			// In older versions, always loop sounds that contain a loop start and end.
			if (_cast->_version < kFileVer300)
				_goesOn = audio->checkEarlyLoop();
			_looping = audio->hasLoopBounds();
		} else {
			cleanLoop();
		}
	}
	if (sndData)
		delete sndData;

	_loaded = true;
}

void SoundCastMember::setFileData(const Common::Array<byte> &data) {
	_fileData = data;
	_needsReload = true;
}

void SoundCastMember::cleanLoop() {
	_playsOnce = !_audio->cleanLoopBounds();
	if (_playsOnce)
		debugC(2, kDebugLoading, "SoundCastMember::cleanLoop(): cast member %d plays once because of its loop bounds", _castId);
}

void SoundCastMember::unload() {
	if (!_loaded)
		return;

	delete _audio;
	_audio = nullptr;
	_cuePoints.clear();
	_size = 0;
	_looping = false;

	_loaded = false;
}

bool SoundCastMember::hasField(int field) {
	switch (field) {
	case kTheDuration:
		return g_director->getVersion() >= 800;
	case kTheChannelCount:
	case kTheCuePointNames:		// D6
	case kTheCuePointTimes:		// D6
	case kTheCurrentTime:		// D6
	case kTheLoop:
	case kTheSampleRate:
	case kTheSampleSize:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum SoundCastMember::getField(int field) {
	Datum d;
	load();
	switch (field) {
	case kTheChannelCount:
		d = _audio ? _audio->getChannelCount() : 0;
		break;
	case kTheCuePointNames:
		d = getCuePointNames(_cuePoints);
		break;
	case kTheCuePointTimes:
		d = getCuePointTimes(_cuePoints);
		break;
	case kTheDuration:
		d = _audio ? _audio->getDuration() : 0;
		break;
	case kTheLoop:
		d = _looping ? 1 : 0;
		break;
	case kTheSampleRate:
		d = _audio ? _audio->getSampleRate() : 0;
		break;
	case kTheSampleSize:
		d = _audio ? _audio->getSampleSize() : 0;
		break;
	default:
		d = CastMember::getField(field);
	}

	return d;
}

void SoundCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheChannelCount:
	case kTheDuration:
	case kTheSampleRate:
	case kTheSampleSize:
		warning("SoundCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->field2str(field), _castId);
		return;
	case kTheLoop:
		_looping = bool(d.asInt());
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

bool SoundCastMember::canWriteCastData() {
	if (!_fileData.empty()) {
		warning("STUB: SoundCastMember::canWriteCastData(): Sounds from byte arrays cannot be saved");
		return false;
	}
	return _cast->_version >= kFileVer100;
}

void SoundCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	// It is all in other chunks, and the loop is in the info
}

} // End of namespace Director
