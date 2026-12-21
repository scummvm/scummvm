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

#ifndef BOLT_CARNIVAL_CDI_MPEG_H
#define BOLT_CARNIVAL_CDI_MPEG_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/stream.h"

#include "audio/audiostream.h"
#include "audio/mixer.h"

#include "graphics/pixelformat.h"
#include "graphics/surface.h"

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_stream.h"

namespace Video {

class MPEGPSDecoder;

} // End of namespace Video

namespace Bolt {

#define CDI_MPEG_START_CODE_PREFIX      0x00000100
#define CDI_MPEG_PICTURE_START_CODE     0x00000100
#define CDI_MPEG_SEQUENCE_HEADER_CODE   0x000001B3
#define CDI_MPEG_GROUP_START_CODE       0x000001B8
#define CDI_MPEG_PACK_START_CODE        0x000001BA
#define CDI_MPEG_SYSTEM_HEADER_CODE     0x000001BB
#define CDI_MPEG_AUDIO_STREAM_CODE      0x000001C0
#define CDI_MPEG_VIDEO_STREAM_CODE      0x000001E0
#define CDI_MPEG_LAST_VIDEO_STREAM_CODE 0x000001EF
#define CDI_MPEG_PES_NO_TIMESTAMP       0x0F

class CdiCompositor;

class CdiMpegStore {
public:
	CdiMpegStore();

	void clear();
	void append(const byte *data, uint32 size);

	uint32 base() const { return _base; }
	uint32 end() const { return _end; }
	uint32 readPosition() const { return _readPosition; }
	void setReadPosition(uint32 position) { _readPosition = position; }
	bool isStarved() const { return _starved; }
	void setStarved() { _starved = true; }
	bool isComplete() const { return _complete; }
	void setComplete() { _complete = true; }

	uint32 available(uint32 position) const;
	void discardBefore(uint32 position);
	bool copy(uint32 position, byte *buffer, uint32 size) const;

private:
	enum {
		kKeepBytes = 0x10000,
		kCompactBytes = 0x100000
	};

	Common::Array<byte> _data;
	uint32 _base;
	uint32 _end;
	uint32 _readPosition;
	bool _starved;
	bool _complete;
};

class CdiMpegStream : public Common::SeekableReadStream {
public:
	CdiMpegStream(CdiMpegStore *store);

	bool eos() const override { return _eos; }
	uint32 read(void *buffer, uint32 size) override;
	int64 pos() const override;
	int64 size() const override;
	bool seek(int64 offset, int whence = SEEK_SET) override;

private:
	CdiMpegStore *_store;
	bool _eos;
};

class CdiMpegPlayer : public DsMpegSink {
public:
	enum {
		kMapDesc = 1
	};

	static bool isAvailable();

	CdiMpegPlayer(CdiCompositor *compositor, const Graphics::PixelFormat &format, SignalHandler signal);
	~CdiMpegPlayer();

	int32 videoCreate(int32 type);
	int32 videoClose(int32 mapDesc);
	int32 videoRelease();
	int32 videoOff();
	int32 videoAbort();
	int32 videoHide();
	int32 videoShow();
	int32 videoBorder(int32 red, int32 green, int32 blue);
	int32 videoSelectStream(int32 stream);
	int32 videoOrigin(int32 x, int32 y);
	int32 videoPosition(int32 x, int32 y);
	int32 videoWindow(int32 x, int32 y, int32 width, int32 height);
	int32 videoTrigger(int32 mask);
	int32 videoStatus(byte *status);
	int32 videoPlay(const DsPcl *pcl, int32 syncMode);

	int32 audioCreate(int32 type);
	int32 audioClose(int32 mapDesc);
	int32 audioRelease();
	int32 audioAbort();
	int32 audioControl(uint32 attenuation, int32 stream);
	int32 audioTrigger(int32 mask);
	int32 audioPlay(const DsPcl *pcl, bool withVideo);

	bool ownsPcl(const DsPcl *pcl) const override;
	bool wantsSectors() const override;
	void playSector(const byte *payload, uint32 size) override;
	void driveSector() override;
	void endOfSectors() override;

	void advance(uint32 now);

private:
	enum {
		kMaxPending = 16,
		kStartDelayMs = 375,
		kStartBufferSectors = 24,
		kStartLimitMs = 1000,
		kLoadSectors = 8,
		kStallSectors = 24,
		kMaxFramesPerPump = 8,
		kDecodeBudgetMs = 12,
		kSectorBytes = 2324,
		kErrBadParam = 203,
		kErrNoPicture = 0x2C0,
		kErrAbort = 0x60A
	};

	bool checkFirstVideoPacket() const;
	void loadDecoder();
	void startDecoder();
	void decodePictures();
	void applyVolume();
	void destroyDecoder();
	void queueSector(const byte *payload, uint32 size);
	void queueAudioPacket(const byte *data, uint32 size);
	void queueVideoData(const byte *data, uint32 size);
	void emitVideoPacket(const byte *data, uint32 size);
	void flushVideo();
	void startAudio();
	void pauseAudio(bool paused);
	void destroyAudio();
	void beginPlay();
	void endPlay();
	void queueSignal(int32 code);
	void deliverPending();
	void publish();

	CdiCompositor *_compositor;
	Graphics::PixelFormat _format;
	SignalHandler _signal;

	CdiMpegStore _store;
	Video::MPEGPSDecoder *_decoder;
	Audio::PacketizedAudioStream *_audio;
	Audio::SoundHandle _audioHandle;
	bool _audioStarted;
	Common::Array<byte> _videoPending;
	bool _videoHasPicture;
	bool _videoPackSent;
	const Graphics::Surface *_current;
	Graphics::Surface _lastPicture;

	int32 _videoMap;
	int32 _audioMap;
	const DsPcl *_videoPcl;
	const DsPcl *_audioPcl;
	bool _videoWaiting;

	bool _shown;
	int32 _originX;
	int32 _originY;
	int32 _positionX;
	int32 _positionY;
	int32 _windowX;
	int32 _windowY;
	int32 _windowWidth;
	int32 _windowHeight;
	uint32 _videoTrigger;
	byte _volume;

	bool _playing;
	bool _gotFirstSector;
	bool _loadFailed;
	bool _loaded;
	bool _started;
	bool _stalled;
	bool _endRaised;
	bool _starveWarned;
	uint32 _startMs;

	int32 _pending[kMaxPending];
	int32 _pendingCount;
};

} // End of namespace Bolt

#endif // BOLT_CARNIVAL_CDI_MPEG_H
