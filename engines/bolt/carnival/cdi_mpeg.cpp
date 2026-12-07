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
#include "common/memstream.h"
#include "common/system.h"
#include "common/textconsole.h"

#if defined(USE_MPEG2) && defined(USE_MAD)
#include "audio/decoders/mp3.h"
#include "video/mpegps_decoder.h"
#endif

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_display.h"
#include "bolt/carnival/cdi_mpeg.h"

namespace Bolt {

CdiMpegStore::CdiMpegStore() {
	_base = 0;
	_end = 0;
	_readPosition = 0;
	_starved = false;
	_complete = false;
}

void CdiMpegStore::clear() {
	_data.clear();
	_base = 0;
	_end = 0;
	_readPosition = 0;
	_starved = false;
	_complete = false;
}

void CdiMpegStore::append(const byte *data, uint32 size) {
	uint32 offset = _data.size();

	if (size == 0)
		return;

	_data.resize(offset + size);
	memcpy(&_data[offset], data, size);
	_end += size;
}

uint32 CdiMpegStore::available(uint32 position) const {
	if (position >= _end)
		return 0;

	return _end - position;
}

void CdiMpegStore::discardBefore(uint32 position) {
	uint32 keep;
	uint32 count;

	if (position < _base + kKeepBytes)
		return;

	keep = position - kKeepBytes;
	count = keep - _base;

	if (count < kCompactBytes)
		return;

	_data.erase(_data.begin(), _data.begin() + count);
	_base += count;
}

bool CdiMpegStore::copy(uint32 position, byte *buffer, uint32 size) const {
	if (size == 0)
		return true;

	if (position < _base || position > _end || size > _end - position)
		return false;

	memcpy(buffer, &_data[position - _base], size);
	return true;
}

CdiMpegStream::CdiMpegStream(CdiMpegStore *store) {
	_store = store;
	_eos = false;

	_store->setReadPosition(_store->base());
}

uint32 CdiMpegStream::read(void *buffer, uint32 size) {
	uint32 position = _store->readPosition();
	uint32 count = _store->available(position);

	if (count > size)
		count = size;

	if (count < size) {
		_eos = true;
		_store->setStarved();
	}

	if (count == 0)
		return 0;

	if (!_store->copy(position, (byte *)buffer, count)) {
		warning("CdiMpegStream::read(): The data at position %u is no longer stored", position);
		_eos = true;
		return 0;
	}

	_store->setReadPosition(position + count);
	return count;
}

int64 CdiMpegStream::pos() const {
	return _store->readPosition();
}

int64 CdiMpegStream::size() const {
	return _store->end();
}

bool CdiMpegStream::seek(int64 offset, int whence) {
	int64 target;

	if (whence == SEEK_CUR)
		target = pos() + offset;
	else if (whence == SEEK_END)
		target = size() + offset;
	else
		target = offset;

	if (target < _store->base() || target > _store->end()) {
		warning("CdiMpegStream::seek(): The position %d is outside the stored data", (int)target);
		return false;
	}

	_store->setReadPosition((uint32)target);
	_eos = false;
	return true;
}

bool CdiMpegPlayer::isAvailable() {
#if defined(USE_MPEG2) && defined(USE_MAD)
	return true;
#else
	return false;
#endif
}

CdiMpegPlayer::CdiMpegPlayer(CdiCompositor *compositor, const Graphics::PixelFormat &format, SignalHandler signal) {
	int32 i;

	_compositor = compositor;
	_format = format;
	_signal = signal;

	_decoder = nullptr;
	_audio = nullptr;
	_audioStarted = false;
	_videoHasPicture = false;
	_videoPackSent = false;
	_current = nullptr;

	_videoMap = 0;
	_audioMap = 0;
	_videoPcl = nullptr;
	_audioPcl = nullptr;
	_videoWaiting = false;

	_shown = false;
	_originX = 0;
	_originY = 0;
	_positionX = 0;
	_positionY = 0;
	_windowX = 0;
	_windowY = 0;
	_windowWidth = 0;
	_windowHeight = 0;
	_videoTrigger = 0;
	_volume = 255;

	_playing = false;
	_gotFirstSector = false;
	_loadFailed = false;
	_loaded = false;
	_started = false;
	_stalled = false;
	_endRaised = false;
	_starveWarned = false;
	_startMs = 0;

	for (i = 0; i < kMaxPending; i++)
		_pending[i] = 0;

	_pendingCount = 0;
}

CdiMpegPlayer::~CdiMpegPlayer() {
	_compositor->setExternalVideo(nullptr, 0, 0, 0, 0, 0, 0);

	destroyDecoder();
	destroyAudio();
	_current = nullptr;
	_lastPicture.free();
}

int32 CdiMpegPlayer::videoCreate(int32 type) {
	if (!(type & 1)) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	_videoMap = kMapDesc;
	_originX = 0;
	_originY = 0;
	_positionX = 0;
	_positionY = 0;
	_windowX = 0;
	_windowY = 0;
	_windowWidth = 0;
	_windowHeight = 0;
	_shown = false;
	_videoTrigger = 0;

	publish();

	return kMapDesc;
}

int32 CdiMpegPlayer::videoClose(int32 mapDesc) {
	if (_videoMap == 0 || mapDesc != _videoMap) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	endPlay();
	_videoMap = 0;

	return 0;
}

int32 CdiMpegPlayer::videoRelease() {
	endPlay();

	_shown = false;
	publish();

	return 0;
}

int32 CdiMpegPlayer::videoOff() {
	endPlay();

	_lastPicture.free();
	_shown = false;
	publish();

	return 0;
}

int32 CdiMpegPlayer::videoAbort() {
	if (!_playing && _videoPcl == nullptr) {
		_compositor->setErrno(kErrAbort);
		return -1;
	}

	endPlay();

	return 0;
}

int32 CdiMpegPlayer::videoHide() {
	_shown = false;
	publish();

	return 0;
}

int32 CdiMpegPlayer::videoShow() {
	_shown = true;
	publish();

	return 0;
}

int32 CdiMpegPlayer::videoBorder(int32 red, int32 green, int32 blue) {
	if (red < 0 || red > 255 || green < 0 || green > 255 || blue < 0 || blue > 255) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	return 0;
}

int32 CdiMpegPlayer::videoSelectStream(int32 stream) {
	if (stream < 0 || stream > 15) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	return 0;
}

int32 CdiMpegPlayer::videoOrigin(int32 x, int32 y) {
	_originX = x;
	_originY = y;

	publish();

	return 0;
}

int32 CdiMpegPlayer::videoPosition(int32 x, int32 y) {
	_positionX = x;
	_positionY = y;

	publish();

	return 0;
}

int32 CdiMpegPlayer::videoWindow(int32 x, int32 y, int32 width, int32 height) {
	_windowX = x;
	_windowY = y;
	_windowWidth = width;
	_windowHeight = height;

	publish();

	return (int32)(((uint32)_windowWidth << 16) | ((uint32)_windowHeight & 0xFFFF));
}

int32 CdiMpegPlayer::videoTrigger(int32 mask) {
	_videoTrigger = (uint32)mask & 0xFFFF;

	return 0;
}

int32 CdiMpegPlayer::videoStatus(byte *status) {
	if (_current == nullptr) {
		_compositor->setErrno(kErrNoPicture);
		return -1;
	}

	memset(status, 0, 0x20);
	WRITE_BE_UINT16(status + 0x0A, 2 * _current->w);
	WRITE_BE_UINT16(status + 0x0C, 2 * _current->h);

	return 1;
}

int32 CdiMpegPlayer::videoPlay(const DsPcl *pcl, int32 syncMode) {
	if (syncMode != -2 && syncMode != -1) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	_videoPcl = pcl;

	if (syncMode == -2)
		_videoWaiting = true;
	else
		beginPlay();

	return 0;
}

int32 CdiMpegPlayer::audioCreate(int32 type) {
	if (!(type & 1)) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	_audioMap = kMapDesc;
	_volume = 255;

	return kMapDesc;
}

int32 CdiMpegPlayer::audioClose(int32 mapDesc) {
	if (_audioMap == 0 || mapDesc != _audioMap) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	endPlay();
	_audioMap = 0;

	return 0;
}

int32 CdiMpegPlayer::audioRelease() {
	endPlay();

	return 0;
}

int32 CdiMpegPlayer::audioAbort() {
	if (!_playing && _audioPcl == nullptr) {
		_compositor->setErrno(kErrAbort);
		return -1;
	}

	endPlay();

	return 0;
}

int32 CdiMpegPlayer::audioControl(uint32 attenuation, int32 stream) {
	_volume = (byte)((attenuation == 0x80808080) ? 0 : 255);
	applyVolume();

	return 0;
}

int32 CdiMpegPlayer::audioTrigger(int32 mask) {
	return 0;
}

int32 CdiMpegPlayer::audioPlay(const DsPcl *pcl, bool withVideo) {
	if (!withVideo || !_videoWaiting) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	_audioPcl = pcl;
	beginPlay();

	return 0;
}

bool CdiMpegPlayer::ownsPcl(const DsPcl *pcl) const {
	return pcl != nullptr && (pcl == _videoPcl || pcl == _audioPcl);
}

bool CdiMpegPlayer::wantsSectors() const {
	return _playing;
}

void CdiMpegPlayer::playSector(const byte *payload, uint32 size) {
	if (!_playing)
		return;

	queueSector(payload, size);
}

void CdiMpegPlayer::driveSector() {
	if (!_playing || _gotFirstSector)
		return;

	_gotFirstSector = true;
	_startMs = g_system->getMillis();
}

void CdiMpegPlayer::endOfSectors() {
	flushVideo();
	_store.setComplete();
}

void CdiMpegPlayer::advance(uint32 now) {
	uint32 waited;

	if (_playing) {
		if (!_loaded && !_loadFailed && (_store.isComplete() || _store.available(_store.readPosition()) >= (uint32)(kLoadSectors * kSectorBytes)))
			loadDecoder();

		if (_loaded) {
			waited = now - _startMs;

			if (!_started && _gotFirstSector && waited >= (uint32)kStartDelayMs && (_store.isComplete() || waited >= (uint32)kStartLimitMs || _store.available(_store.readPosition()) >= (uint32)(kStartBufferSectors * kSectorBytes)))
				startDecoder();

			if (_started)
				decodePictures();

			_store.discardBefore(_store.readPosition());
		}
	}

	deliverPending();
}

bool CdiMpegPlayer::checkFirstVideoPacket() const {
	const uint32 size = 2 * kSectorBytes;
	byte data[2 * kSectorBytes];
	uint32 i;
	uint32 j;
	byte c;

	if (!_store.copy(_store.base(), data, size))
		return false;

	for (i = 0; i + 4 <= size; i++) {
		if (READ_BE_UINT32(data + i) != CDI_MPEG_VIDEO_STREAM_CODE)
			continue;

		j = i + 6;

		while (j < size && data[j] == 0xFF)
			j++;

		if (j >= size)
			return false;

		c = data[j];

		if ((c & 0xC0) == 0x40) {
			j += 2;

			if (j >= size)
				return false;

			c = data[j];
		}

		if ((c & 0xE0) == 0x20)
			j += (c & 0x10) ? 10 : 5;
		else if (c == CDI_MPEG_PES_NO_TIMESTAMP)
			j += 1;
		else
			return false;

		return j + 4 <= size && READ_BE_UINT32(data + j) == CDI_MPEG_SEQUENCE_HEADER_CODE;
	}

	return false;
}

void CdiMpegPlayer::beginPlay() {
	destroyDecoder();
	destroyAudio();

	_current = nullptr;
	_lastPicture.free();
	_store.clear();
	_videoPending.clear();
	_videoHasPicture = false;
	_videoPackSent = false;

	_playing = true;
	_gotFirstSector = false;
	_loadFailed = false;
	_loaded = false;
	_started = false;
	_stalled = false;
	_endRaised = false;
	_starveWarned = false;
	_startMs = 0;
	_pendingCount = 0;
	_videoWaiting = false;

	publish();
}

void CdiMpegPlayer::endPlay() {
	if (_decoder != nullptr && _current != nullptr) {
		_lastPicture.free();
		_lastPicture.copyFrom(*_current);
	}

	_current = nullptr;
	destroyDecoder();
	destroyAudio();
	_store.clear();
	_videoPending.clear();
	_videoHasPicture = false;
	_videoPackSent = false;

	_playing = false;
	_loaded = false;
	_started = false;
	_stalled = false;
	_pendingCount = 0;
	_videoPcl = nullptr;
	_audioPcl = nullptr;
	_videoWaiting = false;

	publish();
}

void CdiMpegPlayer::queueSignal(int32 code) {
	if (_pendingCount >= kMaxPending) {
		warning("CdiMpegPlayer::queueSignal(): The signal queue is full");
		return;
	}

	_pending[_pendingCount] = code;
	_pendingCount++;
}

void CdiMpegPlayer::deliverPending() {
	int32 code;
	int32 i;

	while (_pendingCount > 0) {
		code = _pending[0];

		for (i = 1; i < _pendingCount; i++)
			_pending[i - 1] = _pending[i];

		_pendingCount--;
		_signal(code);
	}
}

void CdiMpegPlayer::publish() {
	const Graphics::Surface *picture = nullptr;

	if (_shown) {
		if (_decoder != nullptr)
			picture = _current;
		else if (_lastPicture.getPixels() != nullptr)
			picture = &_lastPicture;
	}

	_compositor->setExternalVideo(picture, (_originX + _positionX) / 2, (_originY + _positionY) / 2, _windowX / 2, _windowY / 2, _windowWidth / 2, _windowHeight / 2);
}

#if defined(USE_MPEG2) && defined(USE_MAD)

void CdiMpegPlayer::loadDecoder() {
	Video::MPEGPSDecoder *decoder;

	if (!checkFirstVideoPacket()) {
		warning("CdiMpegPlayer::loadDecoder(): The stream does not start with a video sequence header");
		_loadFailed = true;
		return;
	}

	decoder = new Video::MPEGPSDecoder();
	decoder->setPrebufferedPackets(3);

	if (!decoder->loadStream(new CdiMpegStream(&_store))) {
		warning("CdiMpegPlayer::loadDecoder(): The MPEG stream could not be loaded");
		delete decoder;
		_loadFailed = true;
		return;
	}

	if (!decoder->setOutputPixelFormat(_format))
		warning("CdiMpegPlayer::loadDecoder(): The output pixel format is not accepted");

	_decoder = decoder;
	_loaded = true;
}

void CdiMpegPlayer::startDecoder() {
	_decoder->start();
	_started = true;
	startAudio();
}

void CdiMpegPlayer::queueSector(const byte *payload, uint32 size) {
	uint32 position = 0;
	uint32 end;
	uint32 length;
	uint32 start;
	uint32 code;
	byte c;

	while (position + 6 <= size) {
		code = READ_BE_UINT32(payload + position);

		if ((code & 0xFFFFFF00) != CDI_MPEG_START_CODE_PREFIX)
			break;

		if (code == CDI_MPEG_PACK_START_CODE) {
			position += 12;
			continue;
		}

		if (code < CDI_MPEG_SYSTEM_HEADER_CODE)
			break;

		length = READ_BE_UINT16(payload + position + 4);
		end = position + 6 + length;

		if (end > size) {
			warning("CdiMpegPlayer::queueSector(): The packet at %u runs past the end of the sector", position);
			break;
		}

		if (code >= CDI_MPEG_AUDIO_STREAM_CODE && code <= CDI_MPEG_LAST_VIDEO_STREAM_CODE) {
			start = position + 6;

			while (start < end && payload[start] == 0xFF)
				start++;

			if (start < end && (payload[start] & 0xC0) == 0x40)
				start += 2;

			c = start < end ? payload[start] : 0;

			if ((c & 0xF0) == 0x20)
				start += 5;
			else if ((c & 0xF0) == 0x30)
				start += 10;
			else if (c == CDI_MPEG_PES_NO_TIMESTAMP)
				start += 1;
			else
				start = end;

			if (start < end && code >= CDI_MPEG_VIDEO_STREAM_CODE)
				queueVideoData(payload + start, end - start);
			else if (start < end)
				queueAudioPacket(payload + start, end - start);
		}

		position = end;
	}
}

void CdiMpegPlayer::queueVideoData(const byte *data, uint32 size) {
	uint32 oldSize = _videoPending.size();
	uint32 total;
	uint32 segment = 0;
	uint32 i;
	uint32 code;

	_videoPending.resize(oldSize + size);
	memcpy(&_videoPending[oldSize], data, size);
	total = _videoPending.size();
	i = oldSize >= 3 ? oldSize - 3 : 0;

	while (i + 4 <= total) {
		code = READ_BE_UINT32(&_videoPending[i]);

		if ((code & 0xFFFFFF00) != CDI_MPEG_START_CODE_PREFIX) {
			i++;
			continue;
		}

		if (code == CDI_MPEG_PICTURE_START_CODE || code == CDI_MPEG_SEQUENCE_HEADER_CODE || code == CDI_MPEG_GROUP_START_CODE) {
			if (_videoHasPicture) {
				if (i > segment) {
					emitVideoPacket(&_videoPending[segment], i - segment);
					segment = i;
				}

				_videoHasPicture = false;
			}

			if (code == CDI_MPEG_PICTURE_START_CODE)
				_videoHasPicture = true;
		}

		i += 3;
	}

	if (total >= segment + 3 + 1) {
		emitVideoPacket(&_videoPending[segment], total - 3 - segment);
		segment = total - 3;
	}

	_videoPending.erase(_videoPending.begin(), _videoPending.begin() + segment);
}

void CdiMpegPlayer::emitVideoPacket(const byte *data, uint32 size) {
	static const byte packHeader[12] = { 0x00, 0x00, 0x01, 0xBA, 0x21, 0x00, 0x01, 0x00, 0x01, 0x80, 0x00, 0x01 };
	byte header[7];

	if (!_videoPackSent) {
		_store.append(packHeader, sizeof(packHeader));
		_videoPackSent = true;
	}

	WRITE_BE_UINT32(header, CDI_MPEG_VIDEO_STREAM_CODE);
	WRITE_BE_UINT16(header + 4, size + 1);
	header[6] = CDI_MPEG_PES_NO_TIMESTAMP;

	_store.append(header, sizeof(header));
	_store.append(data, size);
}

void CdiMpegPlayer::flushVideo() {
	if (!_videoPending.empty())
		emitVideoPacket(&_videoPending[0], _videoPending.size());

	_videoPending.clear();
}

void CdiMpegPlayer::queueAudioPacket(const byte *data, uint32 size) {
	byte *copy;

	if (_audio == nullptr) {
		Common::MemoryReadStream first(data, size);

		_audio = Audio::makePacketizedMP3Stream(first);

		if (_audio == nullptr)
			return;
	}

	copy = (byte *)malloc(size);

	if (copy == nullptr)
		return;

	memcpy(copy, data, size);
	_audio->queuePacket(new Common::MemoryReadStream(copy, size, DisposeAfterUse::YES));

	if (_started && !_audioStarted)
		startAudio();
}

void CdiMpegPlayer::startAudio() {
	if (_audio == nullptr || _audioStarted)
		return;

	g_system->getMixer()->playStream(Audio::Mixer::kSFXSoundType, &_audioHandle, _audio, -1, _volume, 0, DisposeAfterUse::NO);
	_audioStarted = true;
}

void CdiMpegPlayer::pauseAudio(bool paused) {
	if (_audioStarted)
		g_system->getMixer()->pauseHandle(_audioHandle, paused);
}

void CdiMpegPlayer::destroyAudio() {
	if (_audioStarted)
		g_system->getMixer()->stopHandle(_audioHandle);

	delete _audio;
	_audio = nullptr;
	_audioStarted = false;
}

void CdiMpegPlayer::decodePictures() {
	const Graphics::Surface *surface;
	uint32 startMs = g_system->getMillis();
	int32 frames;
	bool newPicture = false;

	for (frames = 0; frames < kMaxFramesPerPump; frames++) {
		if (!_store.isComplete() && _store.available(_store.readPosition()) < (uint32)(kStallSectors * kSectorBytes) && !_decoder->endOfVideo()) {
			if (!_stalled) {
				_decoder->pauseVideo(true);
				pauseAudio(true);
				_stalled = true;
			}

			break;
		}

		if (_stalled) {
			_decoder->pauseVideo(false);
			pauseAudio(false);
			_stalled = false;
		}

		if (!_decoder->needsUpdate())
			break;

		surface = _decoder->decodeNextFrame();

		if (surface != nullptr) {
			_current = surface;
			newPicture = true;

			if (_videoTrigger & 2)
				queueSignal((int32)((_videoTrigger & 0xF800) | 2));
		}

		if (g_system->getMillis() - startMs >= (uint32)kDecodeBudgetMs)
			break;
	}

	if (newPicture)
		publish();

	if (_store.isStarved() && !_store.isComplete() && !_starveWarned) {
		_starveWarned = true;
		warning("CdiMpegPlayer::decodePictures(): The MPEG data ran out before the end of the clip");
	}

	if (_decoder->endOfVideo() && !_endRaised) {
		_endRaised = true;

		if (_videoTrigger & 0x40)
			queueSignal((int32)((_videoTrigger & 0xF800) | 0x40));
	}
}

void CdiMpegPlayer::applyVolume() {
	if (_audioStarted)
		g_system->getMixer()->setChannelVolume(_audioHandle, _volume);
}

void CdiMpegPlayer::destroyDecoder() {
	delete _decoder;
	_decoder = nullptr;
}

#else

void CdiMpegPlayer::loadDecoder() {
	_loadFailed = true;
}

void CdiMpegPlayer::startDecoder() {
	_started = true;
}

void CdiMpegPlayer::queueSector(const byte *payload, uint32 size) {
}

void CdiMpegPlayer::queueAudioPacket(const byte *data, uint32 size) {
}

void CdiMpegPlayer::queueVideoData(const byte *data, uint32 size) {
}

void CdiMpegPlayer::emitVideoPacket(const byte *data, uint32 size) {
}

void CdiMpegPlayer::flushVideo() {
}

void CdiMpegPlayer::startAudio() {
}

void CdiMpegPlayer::pauseAudio(bool paused) {
}

void CdiMpegPlayer::destroyAudio() {
	_audio = nullptr;
	_audioStarted = false;
}

void CdiMpegPlayer::decodePictures() {
}

void CdiMpegPlayer::applyVolume() {
}

void CdiMpegPlayer::destroyDecoder() {
	_decoder = nullptr;
}

#endif

void BoltEngine::termMpeg() {
	if (_mpeg == nullptr)
		return;

	_stream->setMpegSink(nullptr);

	delete _mpeg;
	_mpeg = nullptr;
}

bool BoltEngine::checkMpegVideo(int32 path) {
	if (_mpeg == nullptr || path != kMpegVideoPath) {
		_compositor->setErrno(201);
		return false;
	}

	return true;
}

bool BoltEngine::checkMpegAudio(int32 path) {
	if (_mpeg == nullptr || path != kMpegAudioPath) {
		_compositor->setErrno(201);
		return false;
	}

	return true;
}

int32 BoltEngine::mvCreate(int32 path, int32 mode) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoCreate(mode);
}

int32 BoltEngine::mvClose(int32 path, int32 mapDesc) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoClose(mapDesc);
}

int32 BoltEngine::mvRelease(int32 path) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoRelease();
}

int32 BoltEngine::mvOff(int32 path) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoOff();
}

int32 BoltEngine::mvAbort(int32 path) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoAbort();
}

int32 BoltEngine::mvHide(int32 path) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoHide();
}

int32 BoltEngine::mvShow(int32 path, int32 mode) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoShow();
}

int32 BoltEngine::mvBorcol(int32 path, int32 mapDesc, int32 red, int32 green, int32 blue) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoBorder(red, green, blue);
}

int32 BoltEngine::mvSelstrm(int32 path, int32 mapDesc, int32 stream, int32 arg0, int32 arg1, int32 arg2) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoSelectStream(stream);
}

int32 BoltEngine::mvOrg(int32 path, int32 mapDesc, int32 x, int32 y, int32 arg0) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoOrigin(x, y);
}

int32 BoltEngine::mvPos(int32 path, int32 mapDesc, int32 x, int32 y, int32 arg0) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoPosition(x, y);
}

int32 BoltEngine::mvImgsize(int32 path, int32 mapDesc, int32 width, int32 height, int32 rate) {
	if (!checkMpegVideo(path))
		return -1;

	return 0;
}

int32 BoltEngine::mvWindow(int32 path, int32 mapDesc, int32 x, int32 y, int32 width, int32 height, int32 arg0) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoWindow(x, y, width, height);
}

int32 BoltEngine::mvTrigger(int32 path, int32 mask) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoTrigger(mask);
}

int32 BoltEngine::mvStatus(int32 path, byte *status) {
	if (!checkMpegVideo(path))
		return -1;

	return _mpeg->videoStatus(status);
}

int32 BoltEngine::mvCdplay(int32 path, int32 mapDesc, int32 speed, int32 offset, DsPcl *pcl, DsStatBlock *block, int32 syncMode, int32 syncOffset) {
	if (!checkMpegVideo(path))
		return -1;

	if (speed != 0) {
		_compositor->setErrno(203);
		return -1;
	}

	return _mpeg->videoPlay(pcl, syncMode);
}

int32 BoltEngine::maCreate(int32 path, int32 mode) {
	if (!checkMpegAudio(path))
		return -1;

	return _mpeg->audioCreate(mode);
}

int32 BoltEngine::maClose(int32 path, int32 mapDesc) {
	if (!checkMpegAudio(path))
		return -1;

	return _mpeg->audioClose(mapDesc);
}

int32 BoltEngine::maRelease(int32 path) {
	if (!checkMpegAudio(path))
		return -1;

	return _mpeg->audioRelease();
}

int32 BoltEngine::maAbort(int32 path) {
	if (!checkMpegAudio(path))
		return -1;

	return _mpeg->audioAbort();
}

int32 BoltEngine::maCntrl(int32 path, int32 mapDesc, uint32 attenuation, int32 stream) {
	if (!checkMpegAudio(path))
		return -1;

	return _mpeg->audioControl(attenuation, stream);
}

int32 BoltEngine::maTrigger(int32 path, int32 mask) {
	if (!checkMpegAudio(path))
		return -1;

	return _mpeg->audioTrigger(mask);
}

int32 BoltEngine::maCdplay(int32 path, int32 mapDesc, int32 offset, DsPcl *pcl, DsStatBlock *block, int32 videoPath, int32 syncOffset) {
	if (!checkMpegAudio(path))
		return -1;

	return _mpeg->audioPlay(pcl, videoPath == kMpegVideoPath);
}

} // End of namespace Bolt
