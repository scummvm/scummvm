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

#include "audio/audiostream.h"

#include "director/director.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/xtras-cast/swaxtra.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
Cast member #swa (since D6) and its sprites, which show nothing but start the sound. Values stand as default (allowed values).
Everything works except for addresses in the network, these are the error 2.

Member properties
- URL and streamName: the file, MP3 or Shockwave Audio, since D10 also WAV and AIFF
- volume 255 (0 to 255), preLoadTime 5 (2 to 100), in seconds, soundChannel 0 (0 to 8, 0 is any)
- Read only: state 0 stopped, 1 preloading, 2 preloaded, 3 playing, 4 paused, 5 done, 9 error, 10 and 11 are the header and
  the cue points on their way, which scripts see as 1. status (text), currentTime (ms), duration (seconds), percentPlayed,
  percentStreamed, currentChannel, bitRate, bitsPerSample, sampleRate, numChannels, copyrightInfo, cuePointNames,
  cuePointTimes, regPoint, mpegLayer (since D8), id3Tags (since D8.5)

Member methods
- play(), pause(), stop(), preLoadBuffer(), forcePreloadCuepoints() (since D8), which waits until the cue points are known
- getError(): 0 none, 1 memory, 2 network, 3 playback device, 99 other. getErrorString(): the same as text
- idle(): loads the next part, Director calls it itself

Sprite properties, read only: currentTime, mediaBusy, mostRecentCuePoint
Sprite method: isPastCuePoint(number or name)

Events: on cuePassed me, channel, number, name. A sprite gets its own number as the channel, a sound without a sprite is a
symbol like #sound3.
*/

namespace Director {

namespace AssetXtra {

AssetXtraCastMember *createSWA(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset) {
	return new SWACastMember(cast, castId, source, asset);
}

static SWACastMember *getMember() {
	return static_cast<SWACastMember *>(static_cast<AssetXtraCastMember *>(g_lingo->_state->me.u.obj));
}

void m_swaForcePreloadCuepoints(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->forcePreloadCuepoints();
	g_lingo->pushVoid();
}

void m_swaGetError(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(getMember()->getError()));
}

void m_swaGetErrorString(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(getMember()->getErrorString()));
}

void m_swaIdle(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->idle();
	g_lingo->pushVoid();
}

void m_swaIsPastCuePoint(int nargs) {
	const Datum cuePoint = g_lingo->pop();
	const Datum sprite = g_lingo->pop();
	const Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(sprite.u.i);

	if (cuePoint.type != INT && (cuePoint.type != STRING || cuePoint.u.s->empty())) {
		g_lingo->lingoError("isPastCuePoint: Value out of range");
		g_lingo->pushVoid();
		return;
	}

	g_lingo->push(Datum(static_cast<SWACastMember *>(channel->_sprite->_cast)->isPastCuePoint(cuePoint)));
}

void m_swaPause(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->pause();
	g_lingo->pushVoid();
}

void m_swaPlay(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->play();
	g_lingo->pushVoid();
}

void m_swaPreLoadBuffer(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->preLoadBuffer();
	g_lingo->pushVoid();
}

void m_swaStop(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->stop();
	g_lingo->pushVoid();
}

// The sound ends with its sprite
struct SWASpriteState : public AssetSpriteState {
	SWASpriteState(const Common::SharedPtr<SWACastMember *> &member) : _member(member) {}
	~SWASpriteState() override {
		if (*_member)
			(*_member)->stop();
	}

	Common::SharedPtr<SWACastMember *> _member;
};

} // End of namespace AssetXtra

using namespace AssetXtra;

static DirectorSound *getSoundManager() {
	Window *stage = g_director->getStage();
	return stage ? stage->getSoundManager() : nullptr;
}

SWACastMember::SWACastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset)
		: AssetXtraCastMember(cast, castId, source, asset), _self(new SWACastMember *(this)) {
}

SWACastMember::SWACastMember(Cast *cast, uint16 castId, SWACastMember &source)
		: AssetXtraCastMember(cast, castId, source), _self(new SWACastMember *(this)) {
}

SWACastMember::~SWACastMember() {
	stop();
	*_self = nullptr;
}

void SWACastMember::setError(Error error) {
	if (_state == kError)
		return;
	stop();
	_state = kError;
	_error = error;
	warning("SWACastMember: '%s' of cast member %d: %s", _props["URL"].asString().c_str(), _castId, getErrorString().c_str());
}

int SWACastMember::getError() const {
	enum {
		kNetworkError = 2,
		kDeviceError = 3,
		kUnknownError = 99
	};

	switch (_error) {
	case kNoError:
		return 0;
	case kInvalidMedia:
	case kNoChannel:
	case kChannelOutOfRange:
		return kDeviceError;
	case kUnknownFormat:
		return kUnknownError;
	default:
		return kNetworkError;
	}
}

Common::String SWACastMember::getErrorString() const {
	// With the code of the original, which movies can show
	switch (_error) {
	case kFileNotFound:
		return "The file could not be located. 80040006.";
	case kNoConnection:
		return "Error in network communication. 80041032.";
	case kInvalidMedia:
		return "Corrupt or missing file. 80040bbe.";
	case kNoChannel:
		return "Not enough sound channels are available. 8004000d.";
	case kChannelOutOfRange:
		return "Not enough sound channels are available. 80040bce.";
	case kReadError:
		return "Error in network communication. 80040053.";
	case kUnknownFormat:
		return "Unknown error. 800407d2.";
	default:
		return "";
	}
}

void SWACastMember::stop() {
	DirectorSound *sound = getSoundManager();
	if (sound) {
		sound->removeIdleSound(this);
		if (isPlaying())
			sound->stopSound(_soundChannel);
	}

	_soundChannel = 0;
	_spriteId = 0;
	_playsWhenLoaded = false;
	_error = kNoError;
	_state = kStopped;
}

void SWACastMember::startLoading() {
	if (_state != kDone && _state != kError && _state != kStopped)
		return;

	stop();
	const Common::String url = _props["URL"].asString();
	if (url.empty()) {
		setError(kFileNotFound);
		return;
	}

	_state = kLoadingHeader;
	getSoundManager()->addIdleSound(this);
}

void SWACastMember::preLoadBuffer() {
	startLoading();
}

void SWACastMember::play(int spriteId) {
	startLoading();
	if (spriteId)
		_spriteId = spriteId;

	switch (_state) {
	case kPreloaded:
		startPlaying();
		break;
	case kPaused:
		getSoundManager()->pauseStream(_soundChannel, false);
		_state = kPlaying;
		break;
	case kPlaying:
	case kError:
		break;
	default:
		_playsWhenLoaded = true;
		break;
	}
}

void SWACastMember::pause() {
	if (_state != kPlaying)
		return;
	getSoundManager()->pauseStream(_soundChannel, true);
	_state = kPaused;
}

void SWACastMember::forcePreloadCuepoints() {
	preLoadBuffer();
	while (_state == kLoadingHeader || _state == kLoadingCuePoints)
		idle();
}

void SWACastMember::idle() {
	switch (_state) {
	case kLoadingHeader:
		loadHeader();
		break;

	case kLoadingCuePoints:
		_state = kSkippingOtherHeader;
		break;

	case kSkippingOtherHeader:
		_state = kPreloading;
		break;

	case kPreloading:
		// The whole file is there
		_state = kPreloaded;
		if (_playsWhenLoaded)
			startPlaying();
		break;

	case kPlaying:
	case kPaused:
		// Another sound in the channel goes on as if it were this one
		if (!getSoundManager()->isChannelActive(_soundChannel)) {
			_state = kDone;
			_soundChannel = 0;
			getSoundManager()->removeIdleSound(this);
		}
		break;

	default:
		break;
	}
}

void SWACastMember::loadHeader() {
	const Common::String url = _props["URL"].asString();
	if (url.contains("://") && !url.hasPrefixIgnoreCase("file:")) {
		warning("STUB: SWACastMember::loadHeader(): Sounds are not loaded from the network, '%s'", url.c_str());
		setError(kNoConnection);
		return;
	}

	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::MacResManager::openFileOrDataFork(findAudioPath(url)));
	if (!stream) {
		setError(kFileNotFound);
		return;
	}

	SWAHeader header;
	if (stream->size() < 324) {
		setError(kInvalidMedia);
		return;
	}

	if (header.load(*stream)) {
		_header = header;
		_mpegLayer = 3;
	} else if (!loadMPEGHeader(*stream) && !loadSoundHeader()) {
		setError(kUnknownFormat);
		return;
	}

	// Windows does not play these rates
	const uint32 rate = _header.sampleRate;
	if (g_director->getPlatform() == Common::kPlatformWindows && (rate == 8000 || rate == 16000)) {
		_header.sampleRate = rate == 8000 ? 11025 : 22050;
		_header.sampleCount = (uint64)_header.sampleCount * _header.sampleRate / rate;
	}

	_hasHeader = true;
	_state = !_header.cuePoints.empty() ? kLoadingCuePoints : kPreloading;
}

// Text and comments of ID3 version 2.3. Returns their size
uint32 SWACastMember::loadID3Tags(Common::SeekableReadStream &stream) {
	enum {
		kHeaderSize = 10,
		kHasExtendedHeader = 0x40,
		kIsCompressed = 0x80,
		kIsEncrypted = 0x40,
		kHasGroup = 0x20
	};

	stream.seek(0);
	if (stream.readUint32BE() != MKTAG('I', 'D', '3', '\3'))
		return 0;

	stream.skip(1);
	const byte flags = stream.readByte();
	uint32 size = 0;
	for (int i = 0; i < 4; i++)
		size = (size << 7) + stream.readByte();
	if (flags & kHasExtendedHeader)
		stream.skip(10);

	_id3Tags = Datum();
	_id3Tags.type = PARRAY;
	_id3Tags.u.parr = new PArray;

	while (stream.pos() < size && stream.pos() < stream.size()) {
		const uint32 id = stream.readUint32BE();
		const uint32 frameSize = stream.readUint32BE();
		const uint16 frameFlags = stream.readUint16BE();
		const int64 start = stream.pos();
		if (!id || frameSize > stream.size() - start)
			break;

		const bool isComment = id == MKTAG('C', 'O', 'M', 'M');
		if (frameFlags & kIsCompressed) {
			warning("STUB: SWACastMember::loadID3Tags(): Tag '%s' is compressed", tag2str(id));
		} else if (isComment || id >> 24 == 'T') {
			stream.skip((frameFlags & kIsEncrypted ? 1 : 0) + (frameFlags & kHasGroup ? 1 : 0) + (isComment ? 4 : 1));

			const uint32 length = MAX<int64>(start + frameSize - stream.pos(), 0);
			const Common::String text = stream.readString(0, length);
			Common::String longText;
			if (isComment && text.size() + 1 < length) {
				stream.seek(start + frameSize - length + text.size() + 1);
				longText = stream.readString(0, length - text.size() - 1);
			}

			Datum key(Common::String(tag2str(id)));
			key.type = SYMBOL;
			_id3Tags.u.parr->arr.push_back(PCell(key, Datum(longText.empty() ? text : longText)));
		}

		stream.seek(start + frameSize);
	}

	return size + kHeaderSize;
}

// Other files are MP3
bool SWACastMember::loadMPEGHeader(Common::SeekableReadStream &stream) {
	enum {
		kSearchedSize = 4096
	};

	// In kbit/s: MPEG 1 layer 1, 2, 3, MPEG 2 layer 1, 2 and 3
	static const uint16 bitRates[5][15] = {
		{ 0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448 },
		{ 0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384 },
		{ 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 },
		{ 0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256 },
		{ 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 }
	};

	static const uint16 sampleRates[3] = { 44100, 48000, 32000 };

	const uint32 start = loadID3Tags(stream);
	for (uint32 pos = start; pos < start + kSearchedSize && pos + 4 <= stream.size(); pos++) {
		stream.seek(pos);
		const uint32 frame = stream.readUint32BE();
		const uint version = (frame >> 19) & 3, layer = 4 - ((frame >> 17) & 3);
		const uint bitRate = (frame >> 12) & 15, sampleRate = (frame >> 10) & 3;
		if (frame >> 21 != 0x7ff || version == 1 || layer == 4 || !bitRate || bitRate == 15 || sampleRate == 3)
			continue;

		_header = SWAHeader();
		_header.dataStart = pos;
		_header.sampleRate = sampleRates[sampleRate] >> (version == 3 ? 0 : version == 2 ? 1 : 2);
		_header.bitRate = 1000 * bitRates[version == 3 ? layer - 1 : layer == 1 ? 3 : 4][bitRate];
		_header.bytesPerSample = 2;
		_header.numChannels = ((frame >> 6) & 3) == 3 ? 1 : 2;

		// An estimate, like in the original
		_header.sampleCount = 1.031 * (stream.size() - pos) / (_header.bitRate / 8) * _header.sampleRate;

		// Files with a changing rate say how many frames they have
		const bool isMono = _header.numChannels == 1;
		stream.seek(pos + 4 + (version == 3 ? (isMono ? 17 : 32) : (isMono ? 9 : 17)));
		if (g_director->getVersion() >= 1000 && stream.readUint32BE() == MKTAG('X', 'i', 'n', 'g') && (stream.readUint32BE() & 1))
			_header.sampleCount = stream.readUint32BE() * (layer == 1 ? 384 : layer == 3 && version != 3 ? 576 : 1152);
		_mpegLayer = layer;
		return true;
	}

	return false;
}

// Director 10 also plays WAV and AIFF
bool SWACastMember::loadSoundHeader() {
	if (g_director->getVersion() < 1000)
		return false;

	Common::String path = _props["URL"].asString();
	AudioFileDecoder decoder(path);
	Common::ScopedPtr<Audio::AudioStream> stream(decoder.getAudioStream());
	Audio::SeekableAudioStream *file = dynamic_cast<Audio::SeekableAudioStream *>(stream.get());
	if (!file)
		return false;

	_header = SWAHeader();
	_header.sampleRate = file->getRate();
	_header.numChannels = file->isStereo() ? 2 : 1;
	_header.bytesPerSample = decoder.getSampleSize() / 8;
	_header.bitRate = _header.sampleRate * _header.numChannels * _header.bytesPerSample * 8;
	_header.sampleCount = file->getLength().convertToFramerate(_header.sampleRate).totalNumberOfFrames();
	_mpegLayer = 3;

	return true;
}

void SWACastMember::startPlaying() {
	DirectorSound *sound = getSoundManager();
	const int channel = _props["soundChannel"].asInt() ? _props["soundChannel"].asInt() : sound->getFreeChannel();
	if (channel < 0 || channel > getNumSoundChannels() || !channel) {
		setError(channel ? kChannelOutOfRange : kNoChannel);
		return;
	}

	Common::String path = _props["URL"].asString();
	Audio::AudioStream *stream = AudioFileDecoder(path).getAudioStream();
	Audio::SeekableAudioStream *file = dynamic_cast<Audio::SeekableAudioStream *>(stream);
	if (!file) {
		delete stream;
		setError(kReadError);
		return;
	}

	// The coder puts silence in front
	if (_header.delay)
		file = new Audio::SubSeekableAudioStream(file, Audio::Timestamp(0, _header.delay, file->getRate()), file->getLength());
	sound->playStream(*file, channel, _header.cuePoints, _spriteId);
	sound->setChannelVolume(channel, _props["volume"].asInt());
	_soundChannel = channel;
	_state = kPlaying;
}

double SWACastMember::getDuration() const {
	return _hasHeader && _header.sampleRate ? (double)_header.sampleCount / _header.sampleRate : 0.0;
}

// In ms. After the end it is 0 again
int SWACastMember::getTime(bool &isAtEnd) {
	isAtEnd = _state == kDone;
	if (!isPlaying())
		return 0;
	isAtEnd = !getSoundManager()->isChannelActive(_soundChannel);
	return isAtEnd ? 0 : getSoundManager()->getCurrentTime(_soundChannel);
}

void SWACastMember::changed(const Common::String &propName) {
	AssetXtraCastMember::changed(propName);
	if (propName.equalsIgnoreCase("volume") && isPlaying())
		getSoundManager()->setChannelVolume(_soundChannel, _props["volume"].asInt());
}

Datum SWACastMember::getProp(const Common::String &propName) {
	bool isAtEnd;
	if (propName.equalsIgnoreCase("state"))
		return Datum(_state >= kLoadingHeader ? kPreloading : _state);
	if (propName.equalsIgnoreCase("currentTime"))
		return Datum(getTime(isAtEnd));

	if (propName.equalsIgnoreCase("percentPlayed")) {
		const double time = getTime(isAtEnd);
		return Datum(isAtEnd ? 100.0 : time && getDuration() ? time / 10 / getDuration() : 0.0);
	}

	if (propName.equalsIgnoreCase("percentStreamed"))
		return Datum(_state != kStopped && _state != kError && _state != kLoadingHeader ? 100.0 : 0.0);
	if (propName.equalsIgnoreCase("currentChannel"))
		return Datum(_soundChannel);
	if (propName.equalsIgnoreCase("cuePointNames"))
		return getCuePointNames(_header.cuePoints);
	if (propName.equalsIgnoreCase("cuePointTimes"))
		return getCuePointTimes(_header.cuePoints);
	if (propName.equalsIgnoreCase("duration"))
		return Datum(getDuration());

	if (_hasHeader) {
		if (propName.equalsIgnoreCase("bitRate"))
			return Datum((int)_header.bitRate);
		if (propName.equalsIgnoreCase("bitsPerSample"))
			return Datum(_header.bytesPerSample * 8);
		if (propName.equalsIgnoreCase("sampleRate"))
			return Datum((int)_header.sampleRate);
		if (propName.equalsIgnoreCase("numChannels"))
			return Datum(_header.numChannels);
		if (propName.equalsIgnoreCase("mpegLayer"))
			return Datum(_mpegLayer);
		if (propName.equalsIgnoreCase("copyrightInfo"))
			return Datum(_header.copyrightInfo);
		if (propName.equalsIgnoreCase("id3Tags"))
			return _id3Tags.clone();
	}

	return AssetXtraCastMember::getProp(propName);
}

void SWACastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	// These are no error, but nothing happens
	if (!propName.equalsIgnoreCase("currentTime") && !propName.equalsIgnoreCase("mostRecentCuePoint"))
		AssetXtraCastMember::setSpriteProp(spriteId, propName, value);
}

bool SWACastMember::hasSpriteProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("currentTime") || propName.equalsIgnoreCase("mediaBusy") || propName.equalsIgnoreCase("mostRecentCuePoint");
}

Datum SWACastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	if (propName.equalsIgnoreCase("mediaBusy"))
		return Datum(_state != kDone && _state != kStopped && _state != kError);
	if (propName.equalsIgnoreCase("mostRecentCuePoint"))
		return Datum(isPlaying() ? getSoundManager()->getMostRecentCuePoint(_soundChannel) : 0);
	return getProp(propName);
}

int SWACastMember::isPastCuePoint(const Datum &cuePoint) {
	return isPlaying() ? getSoundManager()->isPastCuePoint(_soundChannel, cuePoint) : 0;
}

// There is nothing to see, but the sound starts with the sprite
Graphics::MacWidget *SWACastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (channel && !channel->_xtraState) {
		channel->_xtraState.reset(new SWASpriteState(_self));
		const Common::Array<Channel *> &channels = g_director->getCurrentMovie()->getScore()->_channels;
		uint spriteId = 0;
		while (spriteId < channels.size() && channels[spriteId] != channel)
			spriteId++;
		play(spriteId < channels.size() ? spriteId : 0);
	}

	return nullptr;
}

} // End of namespace Director
