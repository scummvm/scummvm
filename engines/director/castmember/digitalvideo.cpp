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

#include "audio/decoders/aiff.h"
#include "common/platform.h"
#include "common/stream.h"
#include "common/macresman.h"

#include "graphics/paletteman.h"
#include "graphics/surface.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwidget.h"

#include "video/video_decoder.h"
#include "video/avi_decoder.h"
#include "video/qt_decoder.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/images.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"

namespace Director {


class NoVideoAIFFDecoder : public Video::VideoDecoder {

protected:
	class AIFFAudioTrack : public Video::VideoDecoder::AudioTrack {
	private:
		Audio::RewindableAudioStream *_audioStream = nullptr;
	public:
		AIFFAudioTrack(Audio::Mixer::SoundType soundType, Audio::RewindableAudioStream *stream) : AudioTrack(soundType) {
			_audioStream = stream;
		}

		virtual Audio::AudioStream *getAudioStream() const {
			return _audioStream;
		}
	};

public:
	bool loadFile(const Common::Path &filename) override {
		Common::SeekableReadStream *file = Common::MacResManager::openFileOrDataFork(filename);
		if (!file) {
			delete file;
			return false;
		}

		return loadStream(file);
	}

	virtual bool loadStream(Common::SeekableReadStream *stream) override {
		addTrack(new AIFFAudioTrack(Audio::Mixer::SoundType::kSFXSoundType, Audio::makeAIFFStream(stream, DisposeAfterUse::Flag::NO)));
		return true;
	}

};

DigitalVideoCastMember::DigitalVideoCastMember(Cast *cast, uint16 castId)
		: CastMember(cast, castId) {
	_type = kCastDigitalVideo;
	_video = nullptr;
	_lastFrame = nullptr;
	_lastBackwardStep = 0;
	_channel = nullptr;

	_getFirstFrame = false;

	_vflags = 0;
	_frameRate = 0;

	_frameRateType = kFrameRateDefault;
	_videoType = kDVUnknown;
	_qtmovie = true;
	_avimovie = false;
	_preload = false;
	_enableVideo = true;
	_pausedAtStart = false;
	_showControls = false;
	_directToStage = false;
	_looping = false;
	_enableSound = true;
	_volume = 255;
	_crop = false;
	_center = false;
	_scaleX = _scaleY = 100;
	_dirty = false;
	_emptyFile = false;
	_useLinkedPath = false;

	memset(_ditheringPalette, 0, 256*3);
}



DigitalVideoCastMember::DigitalVideoCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {
	_type = kCastDigitalVideo;
	_video = nullptr;
	_lastFrame = nullptr;
	_lastBackwardStep = 0;
	_channel = nullptr;

	_getFirstFrame = false;

	_initialRect = Movie::readRect(stream);
	_vflags = stream.readUint32();
	_frameRate = (_vflags >> 24) & 0xff;

	_frameRateType = kFrameRateDefault;
	_videoType = kDVUnknown;
	if (_vflags & 0x0800) {
		_frameRateType = (FrameRateType)((_vflags & 0x3000) >> 12);
	}
	_qtmovie = _vflags & 0x8000;
	_avimovie = _vflags & 0x4000;
	_preload = _vflags & 0x0400;
	_enableVideo = !(_vflags & 0x0200);
	_pausedAtStart = _vflags & 0x0100;
	_showControls = _vflags & 0x40;
	_directToStage = _vflags & 0x20;
	_looping = _vflags & 0x10;
	_enableSound = _vflags & 0x08;
	_crop = !(_vflags & 0x02);
	_center = _vflags & 0x01;
	_scaleX = _scaleY = 100;
	_dirty = false;
	_emptyFile = false;
	_useLinkedPath = false;

	memset(_ditheringPalette, 0, 256*3);

	if (debugChannelSet(2, kDebugLoading))
		_initialRect.debugPrint(2, "DigitalVideoCastMember(): rect:");

	debugC(2, kDebugLoading, "DigitalVideoCastMember(): flags: (%d 0x%04x)", _vflags, _vflags);

	debugC(2, kDebugLoading, "_frameRate: %d", _frameRate);
	debugC(2, kDebugLoading, "_frameRateType: %d, _preload: %d, _enableVideo %d, _pausedAtStart %d",
			_frameRateType, _preload, _enableVideo, _pausedAtStart);
	debugC(2, kDebugLoading, "_showControls: %d, _looping: %d, _enableSound: %d, _crop %d, _center: %d, _directToStage: %d",
			_showControls, _looping, _enableSound, _crop, _center, _directToStage);
	debugC(2, kDebugLoading, "_avimovie: %d, _qtmovie: %d", _avimovie, _qtmovie);
}

DigitalVideoCastMember::DigitalVideoCastMember(Cast *cast, uint16 castId, DigitalVideoCastMember &source)
	: CastMember(cast, castId) {
	_type = kCastDigitalVideo;
	_loaded = source._loaded;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;

	_filename = source._filename;

	_vflags = source._vflags;
	_looping = source._looping;
	_pausedAtStart = source._pausedAtStart;
	_enableVideo = source._enableVideo;
	_enableSound = source._enableSound;
	_volume = 255;
	_crop = source._crop;
	_center = source._center;
	_scaleX = source._scaleX;
	_scaleY = source._scaleY;
	_preload = source._preload;
	_showControls = source._showControls;
	_directToStage = source._directToStage;
	_isXtra = source._isXtra;
	_rotation = source._rotation;
	_translation = source._translation;
	_maskId = source._maskId;
	_invertMask = source._invertMask;
	_storedFilename = source._storedFilename;
	_isStreamed = source._isStreamed;
	_avimovie = source._avimovie;
	_qtmovie = source._qtmovie;
	_dirty = source._dirty;
	_useLinkedPath = source._useLinkedPath;
	_frameRateType = source._frameRateType;
	_videoType = source._videoType;

	_frameRate = source._frameRate;
	_getFirstFrame = source._getFirstFrame;

	_video = nullptr;
	_lastFrame = nullptr;
	_lastBackwardStep = 0;

	_channel = nullptr;
}

DigitalVideoCastMember::~DigitalVideoCastMember() {
	if (_lastFrame) {
		_lastFrame->free();
		delete _lastFrame;
	}

	if (_video)
		delete _video;
}

// QuickTime Asset Xtra property flags, stored as a BE32 word after the
// 16-bit serialization version in the member's Xtra payload.
enum {
	kQTflag_Controller  = 0x1,
	kQTflag_Crop        = 0x2,
	kQTflag_Center      = 0x4,
	kQTflag_Video       = 0x8,
	kQTflag_DTS         = 0x10,
	kQTflag_InvertMask  = 0x20,
	kQTflag_Loop        = 0x40,
	kQTflag_Preload     = 0x80,
	kQTflag_PAS         = 0x100,
	kQTflag_Sound       = 0x200,
	kQTflag_Mask        = 0x400,
	kQTflag_Rotation    = 0x800,
	kQTflag_Translation = 0x1000,
	kQTflag_Scale       = 0x2000,
	kQTflag_FrameRate   = 0x4000,
	kQTflag_AlphaMask   = 0x8000,
	kQTflag_Stream      = 0x10000
};

static double readStoredFloat(const byte *data) {
	return (int32)READ_BE_UINT32(data) + (int32)READ_BE_UINT32(data + 4) / 10000.0;
}

static FrameRateType getFrameRateType(int rate) {
	return rate == 0 ? kFrameRateDefault : rate == -1 ? kFrameRateNormal : rate == -2 ? kFrameRateFastest : kFrameRateFixed;
}

// What was set for the sprite with Lingo
struct VideoSpriteState : XtraSpriteState {
	Common::String mouseLevel = "controller";
	int volumeLevel = 256;
	int stopTime = 0;	// From loopBounds
	bool hasScale = false;
	bool hasTranslation = false;
	bool hasRotation = false;
	double scaleX = 100, scaleY = 100;
	Common::Point translation;
	double rotation = 0;
};

static VideoSpriteState *getVideoState(Channel *channel) {
	VideoSpriteState *state = dynamic_cast<VideoSpriteState *>(channel->_xtraState.get());
	if (!state) {
		state = new VideoSpriteState();
		channel->_xtraState.reset(state);
	}
	return state;
}

// The sprite has the values of the member until it gets some of its own
VideoSpriteState DigitalVideoCastMember::getView(Channel *channel) const {
	VideoSpriteState result;
	if (const VideoSpriteState *state = channel ? dynamic_cast<const VideoSpriteState *>(channel->_xtraState.get()) : nullptr)
		result = *state;
	if (!result.hasScale) {
		result.scaleX = _scaleX;
		result.scaleY = _scaleY;
	}

	if (!result.hasTranslation)
		result.translation = _translation;
	if (!result.hasRotation)
		result.rotation = _rotation;

	return result;
}

// Members of the QuickTime Xtra (#quickTimeMedia, since D6.5) are digital videos with more properties. All of their names, also
// those which are not implemented, like everything in VR movies, are listed in lingo/xlibs/q/qtsupport.cpp.

// The data of Director 6.5 has other flags, the parts of a number behind the point on their own and a file name in the middle
void DigitalVideoCastMember::readOldXtraData(const Common::Array<byte> &data) {
	enum {
		kOldFlagController = 0x1,
		kOldFlagCrop = 0x2,
		kOldFlagCenter = 0x4,
		kOldFlagMask = 0x8,
		kOldFlagDirectToStage = 0x10,
		kOldFlagInvertMask = 0x20,
		kOldFlagLoop = 0x80,
		kOldFlagPausedAtStart = 0x100,
		kOldFlagSound = 0x200,
		kOldFlagVideo = 0x2000
	};

	Common::MemoryReadStreamEndian stream(data.data(), data.size(), true);
	stream.skip(4);
	const uint16 flags = stream.readUint16();
	stream.skip(6);
	_showControls = (flags & kOldFlagController) != 0;
	_crop = (flags & kOldFlagCrop) != 0;
	_center = (flags & kOldFlagCenter) != 0;
	_directToStage = (flags & kOldFlagDirectToStage) != 0;

	_invertMask = (flags & kOldFlagInvertMask) != 0;
	_looping = (flags & kOldFlagLoop) != 0;
	_pausedAtStart = (flags & kOldFlagPausedAtStart) != 0;
	_enableSound = (flags & kOldFlagSound) != 0;
	_enableVideo = (flags & kOldFlagVideo) != 0;
	_isStreamed = false;
	if (flags & kOldFlagMask)
		warning("STUB: DigitalVideoCastMember::readOldXtraData(): The mask of the cast member %d is not read", _castId);

	const uint32 frameRate = stream.readUint32();
	const uint32 length = stream.readUint32();
	if (length > data.size())
		return;

	const Common::String fileName = stream.readString(0, length);
	const bool isPreloaded = stream.readUint32() != 0;
	double scale[2];
	for (int i = 0; i < 2; i++) {
		scale[i] = stream.readSint32();
		scale[i] += stream.readSint32() / 100.0;
	}

	const int32 x = stream.readSint32(), y = stream.readSint32(), rotation = stream.readSint32();
	if (stream.eos() || stream.err()) {
		warning("DigitalVideoCastMember::readOldXtraData(): The data of the cast member %d is too short", _castId);
		return;
	}

	_storedFilename = Common::U32String(fileName, g_director->getPlatformEncoding()).encode(Common::kUtf8);
	_frameRate = frameRate;
	_frameRateType = getFrameRateType(frameRate);
	_preload = isPreloaded;
	_scaleX = scale[0] * 100;
	_scaleY = scale[1] * 100;
	_translation = Common::Point(x, y);
	_rotation = rotation;
}

CastMember *DigitalVideoCastMember::createFromXtra(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	DigitalVideoCastMember *dv = new DigitalVideoCastMember(cast, castId);
	dv->_qtmovie = true;
	dv->_isXtra = true;
	const Common::Array<byte> &data = xtra->getXtraData();
	if (data.empty()) {
		dv->_directToStage = true;
		dv->_isStreamed = true;
	}

	if (data.size() >= 8 && READ_BE_UINT16(&data[2]) <= 0x1007) {
		dv->readOldXtraData(data);
	} else if (data.size() >= 8) {
		uint32 flags = READ_BE_UINT32(&data[4]);
		dv->_showControls = (flags & kQTflag_Controller) != 0;
		dv->_crop = (flags & kQTflag_Crop) != 0;
		dv->_center = (flags & kQTflag_Center) != 0;
		dv->_enableVideo = (flags & kQTflag_Video) != 0;
		dv->_directToStage = (flags & kQTflag_DTS) != 0;
		dv->_looping = (flags & kQTflag_Loop) != 0;
		dv->_preload = (flags & kQTflag_Preload) != 0;
		dv->_pausedAtStart = (flags & kQTflag_PAS) != 0;
		dv->_enableSound = (flags & kQTflag_Sound) != 0;
		dv->_isStreamed = (flags & kQTflag_Stream) != 0;
		dv->_invertMask = (flags & kQTflag_InvertMask) != 0;

		if (data.size() >= 44) {
			dv->_frameRate = READ_BE_UINT32(&data[8]);
			dv->_frameRateType = getFrameRateType(READ_BE_UINT32(&data[8]));
			dv->_scaleX = readStoredFloat(&data[12]) * 100;
			dv->_scaleY = readStoredFloat(&data[20]) * 100;
			dv->_translation = Common::Point(READ_BE_UINT32(&data[28]), READ_BE_UINT32(&data[32]));
			dv->_rotation = READ_BE_UINT16(&data[2]) < 0x1102 ? (int32)READ_BE_UINT32(&data[36]) : readStoredFloat(&data[36]);
		}
	}
	return dv;
}

bool DigitalVideoCastMember::isDirectToStage() {
	// Windows cannot draw QuickTime videos below other sprites, only the QuickTime xtra can
	return _directToStage || (_videoType == kDVQuickTime && !_isXtra && g_director->getPlatform() == Common::kPlatformWindows);
}

// On Windows these videos play in a window of the system, so also while a script runs.
// The QuickTime xtra waits for events from Director.
bool DigitalVideoCastMember::hasOwnWindow() {
	return g_director->getPlatform() == Common::kPlatformWindows && !_isXtra && isDirectToStage();
}

bool DigitalVideoCastMember::loadVideoFromCast() {
	// Once Lingo has set the fileName, it takes precedence over any
	// alias stored in the embedded MooV resource
	Common::String path = _useLinkedPath ? getCast()->getLinkedPath(_castId) : getCast()->getVideoPath(_castId);
	if (path.empty() && !_useLinkedPath)
		path = _storedFilename;
	if (!path.empty())
		return loadVideo(path);
	return false;
}

bool DigitalVideoCastMember::loadVideo(Common::String path) {
	if (_filename == path) {
		// we've already loaded this video, or not. no point trying again.
		return _video ? true : false;
	}

	if (_video) {
		delete _video;
		_video = nullptr;
	}

	_filename = path;
	_cuePoints.clear();
	_cuePointsRead = false;

	Common::Path location = findPath(path);
	if (location.empty()) {
		warning("DigitalVideoCastMember::loadVideo(): unable to resolve path %s", path.c_str());
		return false;
	}

	Common::SeekableReadStream *copiedStream = Common::MacResManager::openFileOrDataFork(location);
	if (!copiedStream) {
		warning("DigitalVideoCastMember::loadVideo Failed to open %s", path.c_str());
		return false;
	}

	uint32 magic1 = copiedStream->readUint32BE();
	uint32 magic2 = copiedStream->readUint32BE();
	uint32 magic3 = copiedStream->readUint32BE();
	delete copiedStream;
	bool result = false;
	bool tryQuickTime = false;

	debugC(2, kDebugLoading, "Loading video %s -> %s", path.c_str(), location.toString(Common::Path::kNativeSeparator).c_str());
	if (magic1 == MKTAG('F', 'O', 'R', 'M') &&
				(magic3 == MKTAG('A', 'I', 'F', 'F') || magic3 == MKTAG('A', 'I', 'F', 'C'))) {
		_video = new NoVideoAIFFDecoder();
		result = _video->loadFile(location);
		if (!result) {
			delete _video;
			_video = nullptr;
			return false;
		} else {
			// Pretend that this is our friend QuickTime
			_videoType = kDVQuickTime;
		}

	} else if (magic2 == MKTAG('m', 'o', 'o', 'v') || magic2 == MKTAG('m', 'd', 'a', 't')) {
		tryQuickTime = true;
	} else if (magic1 == MKTAG('R', 'I', 'F', 'F') && (magic3 == MKTAG('A', 'V', 'I', ' '))) {
		_video = new Video::AVIDecoder();
		result = _video->loadFile(location);
		if (!result) {
		    warning("DigitalVideoCastMember::loadVideo(): format not supported, skipping video '%s'", path.c_str());
		    delete _video;
		    _video = nullptr;
			return false;
		} else {
			_videoType = kDVVideoForWindows;
		}
	} else {
		// early QuickTime videos are a nightmare for magic ID detection,
		// but let's be honest it's probably going to be QuickTime with Cinepak,
		// the little postage-stamp-sized video format that could
		debugC(8, kDebugLevelGVideo, "DigitalVideoCastMember::loadVideo(): couldn't find magic ID, trying QuickTime");
		tryQuickTime = true;
	}

	if (tryQuickTime) {
		_video = new Video::QuickTimeDecoder();
		result = _video->loadFile(location);
		if (!result) {
			delete _video;
			_video = nullptr;

			// Probe for empty file
			Common::MacResManager mgr;
			if (mgr.open(location)) {
				if (!mgr.hasDataFork()) {
					debugC(8, kDebugLevelGVideo, "DigitalVideoCastMember::loadVideo(): skipping empty stream");
					_emptyFile = true;
					_initialRect = Common::Rect();
				} else {
					warning("STUB: DigitalVideoCastMember::loadVideo(): No picture or sound we can play in '%s', maybe QuickTime Music", path.c_str());
				}

				return false;
			}
		} else {
			_videoType = kDVQuickTime;
		}
	}

	if (!result) {
		warning("DigitalVideoCastMember::loadVideo: Unknown file format for video '%s', skipping", path.c_str());
	}

	if (result && g_director->_pixelformat.bytesPerPixel == 1) {
		// Director supports playing back RGB and paletted video in 256 colour mode.
		// In both cases they are dithered to match the Director palette.
		memcpy(_ditheringPalette, g_director->getPalette(), 256*3);
		// In Windows, the first 8 and last 8 colors are reserved for the system palette.
		// Generally you don't want these as part of the video, and Video for Windows
		// seems to deliberately exclude them.
		// Keep colour 0 and 255 as they are pure white and pure black, respectively.
		if (g_director->_vfwPaletteHack && g_director->getPlatform() == Common::kPlatformWindows) {
			for (int i = 1; i < 8; i++) {
				_ditheringPalette[i*3+0] = _ditheringPalette[0];
				_ditheringPalette[i*3+1] = _ditheringPalette[1];
				_ditheringPalette[i*3+2] = _ditheringPalette[2];
			}
			for (int i = 248; i < 255; i++) {
				_ditheringPalette[i*3+0] = _ditheringPalette[0];
				_ditheringPalette[i*3+1] = _ditheringPalette[1];
				_ditheringPalette[i*3+2] = _ditheringPalette[2];
			}
		}
		_video->setDitheringPalette(_ditheringPalette);
	}

	updateMovieRect();
	if (!_movieRect.isEmpty() || (result && !_isXtra)) {
		// Setting the initial rect to the actual movie dimensions, which are empty for sound only
		_initialRect.setWidth(_movieRect.width());
		_initialRect.setHeight(_movieRect.height());
	}

	return result;
}

bool DigitalVideoCastMember::isModified() {
	if (!_video || !_video->isVideoLoaded())
		return true;

	if (_dirty) {
		// The channel asks more than once before it draws
		// shortcut: other videos show such changes only with their next picture, change it after a test of D3 to D6
		if (!_isXtra)
			_dirty = false;
		return true;
	}

	if (_channel && _channel->_movieRate < 0.0)
		return playBackwards();

	// Inelegant, but necessary. isModified will get called on
	// every screen update, so use it to keep the playback
	// status up to date.
	if (endOfVideo()) {
		if (_looping) {
			rewindVideo();
		} else {
			stopVideo();
		}
	}

	if (_getFirstFrame)
		return true;

	if (_channel && _channel->_movieRate == 0.0)
		return false;

	return _video->needsUpdate();
}

// The decoder can't reverse videos with sound. So it is stopped and gets moved here, without sound.
// shortcut: 15 pictures per second, each is decoded from its key frame on
bool DigitalVideoCastMember::playBackwards() {
	const uint32 elapsed = g_system->getMillis() - _lastBackwardStep;
	if (elapsed < 1000 / 15)
		return _video->needsUpdate();
	_lastBackwardStep += elapsed;

	int time = getMovieCurrentTimeMillis() + (int)(elapsed * _channel->_movieRate);
	if (time <= 0) {
		if (_looping) {
			time = MAX<int>(getMovieTotalTimeMillis() - 1, 0);
		} else {
			time = 0;
			_channel->_movieRate = 0.0;
			_getFirstFrame = true;
		}
	}

	_video->seek(Audio::Timestamp(time, 1000));

	return _video->needsUpdate();
}

void DigitalVideoCastMember::startVideo() {
	if (!_video || !_video->isVideoLoaded()) {
		warning("DigitalVideoCastMember::startVideo: No video %s", !_video ? "decoder" : "loaded");
		return;
	}

	if (hasControlBar() || _pausedAtStart) {
		// The user starts it with the control bar, or a script does it
		_getFirstFrame = true;
		if (_channel)
			_channel->_movieRate = 0.0;
	} else {
		// Still set when the video has been stopped before
		_getFirstFrame = false;

		if (_channel && _channel->_movieRate == 0.0)
			_channel->_movieRate = 1.0;
		if (_channel && _isXtra && getStartRate() != 1.0) {
			_channel->_movieRate = getStartRate();
			_video->setRate(Common::Rational((int)(_channel->_movieRate * 100.0), 100));
		}
	}

	if (_video->isPlaying())
		rewindVideo();
	else
		_video->start();
	syncCuePoints();
	_mostRecentCuePoint = 0;

	debugC(2, kDebugImages, "STARTING VIDEO %s %d/%d", _filename.c_str(), getMovieCurrentTime(), getMovieTotalTime());

	if (_channel && _channel->_stopTime == 0)
		_channel->_stopTime = getMovieTotalTime();
}

void DigitalVideoCastMember::stopVideo() {
	if (!_video || !_video->isVideoLoaded()) {
		if (!_emptyFile)
			warning("DigitalVideoCastMember::stopVideo: No video decoder");
		return;
	}

	_video->stop();

	if (_channel) {
		_channel->_movieRate = 0.0;

		// Other sprites with this member share the playback, and scripts may wait for any of them
		for (auto &it : _cast->getMovie()->getScore()->_channels) {
			if (it->_sprite && it->_sprite->_cast == this)
				it->_movieRate = 0.0;
		}
	}

	debugC(2, kDebugImages, "STOPPING VIDEO %s", _filename.c_str());
}

void DigitalVideoCastMember::setVolume(int volume) {
	_volume = CLIP(volume, 0, 255);
	if (_video)
		_video->setVolume(_enableSound ? _volume : 0);
}

void DigitalVideoCastMember::rewindVideo() {
	if (!_video || !_video->isVideoLoaded()) {
		if (!_emptyFile)
			warning("DigitalVideoCastMember::rewindVideo: No video decoder");
		return;
	}

	seekMovie(_channel->_startTime);

	debugC(2, kDebugImages, "REWINDING VIDEO %s", _filename.c_str());
}

bool DigitalVideoCastMember::endOfVideo() {
	// No decoder or channel means nothing is playing; avoid a null deref.
	if (!_video || !_channel)
		return false;
	// A stopTime of 0 means it was never initialised (e.g. the video was
	// started via Lingo's movieRate rather than via startVideo()), so only
	// honour the decoder's own end-of-stream in that case. The same goes for
	// the duration, which is rounded down and would skip the last frame.
	// The decoder has shown its last frame and played all sound a bit earlier than
	// the duration, but scripts wait until movieTime reaches it.
	return ((_video->endOfVideo() && (!_video->isPlaying() || getMovieCurrentTimeMillis() >= getMovieTotalTimeMillis())) ||
			(_channel->_stopTime > (_isXtra ? _channel->_startTime : 0) && _channel->_stopTime < (int)getMovieTotalTime() &&
			 getMovieCurrentTimeMillis() >= (uint)(_channel->_stopTime*1000/getTimeScale())));
}

Graphics::MacWidget *DigitalVideoCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (_emptyFile)
		return nullptr;

	if (!_video || !_video->isVideoLoaded()) {
		// try and load the video if not already
		if (!loadVideoFromCast()) {
			return nullptr;
		}
	}

	// Zero-sized bbox or the picture is switched off: nothing to render. Still pump
	// the decoder so an invisible video used only as a timing/audio clock keeps advancing.
	if (bbox.width() <= 0 || bbox.height() <= 0 || !_enableVideo) {
		if (_channel && _channel->_movieRate != 0.0 && _video->needsUpdate())
			_video->decodeNextFrame();
		return nullptr;
	}

	Graphics::MacWidget *widget;
	if (_isXtra) {
		_dirty = false;

		// The other videos take the mask of the sprite
		XtraWidget *xtraWidget = new XtraWidget(bbox);
		if (_maskId.member && isDirectToStage())
			createMask(xtraWidget);
		widget = xtraWidget;
	} else {
		widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false);
	}

	// A sprite which only shows the member does not take the playback from the one which runs it
	if (!_channel || _channel->_movieRate == 0.0 || !_channel->_sprite || _channel->_sprite->_cast != this)
		_channel = channel;

	// Do not render stopped videos
	if (channel->_movieRate == 0.0 && !_getFirstFrame && _lastFrame) {
		drawLastFrame(widget->getSurface(), bbox);

		return widget;
	}

	const Graphics::Surface *frame = _video->decodeNextFrame();

	// If the video gets stopped, for whatever reason, _video->getPalette() will not work.
	// Cache it when possible.
	if (g_director->_pixelformat.bytesPerPixel != 1) {
		const byte *videoPalette = _video->getPalette();
		if (videoPalette) {
			memcpy(_ditheringPalette, videoPalette, 256*3);
		}
	}

	debugC(1, kDebugImages, "Video time: %d  rate: %f frame: %p dims: %d x %d", _channel->_movieTime, _channel->_movieRate, (const void *)frame, bbox.width(), bbox.height());

	if (frame) {
		if (_lastFrame) {
			_lastFrame->free();
			delete _lastFrame;
			_lastFrame = nullptr;
		}

		if (frame->getPixels()) {
			// Video should have the dithering palette set, decode using whatever palette we have now
			_lastFrame = frame->convertTo(g_director->_pixelformat, _ditheringPalette);
		} else {
			warning("DigitalVideoCastMember::createWidget(): frame has no pixel data");
		}
	}
	if (_lastFrame)
		drawLastFrame(widget->getSurface(), bbox);

	if (_getFirstFrame) {
		_video->stop();
		_getFirstFrame = false;
	}

	return widget;
}

// QuickTime 2 for Windows leaves out the text tracks
// shortcut: the first version with a later QuickTime is a guess, check it when a movie of D6 for Windows needs text tracks
static bool isOldWindows() {
	return g_director->getPlatform() == Common::kPlatformWindows && g_director->getVersion() < 700;
}

void DigitalVideoCastMember::drawLastFrame(Graphics::ManagedSurface *surface, const Common::Rect &bbox) {
	const Graphics::Surface *frame = _lastFrame;
	Graphics::ManagedSurface movie;
	Video::QuickTimeDecoder *quickTime = getQuickTime();

	// The tracks of VR movies are only the source of the picture
	// and the last picture stays with QuickTime 2 for Windows
	bool hasPicture = !quickTime || quickTime->isVR() || isOldWindows();
	for (uint i = 0; quickTime && i < quickTime->getMediaTrackCount(); i++)
		hasPicture |= quickTime->getMediaTrack(i)->isEnabled && quickTime->getMediaTrack(i)->mediaType == MKTAG('v', 'i', 'd', 'e');

	if (_pictureRect != _movieRect || !hasPicture) {
		movie.create(_movieRect.width(), _movieRect.height(), g_director->_pixelformat);
		movie.clear(g_director->_wm->_colorWhite);
		if (hasPicture)
			movie.blitFrom(*_lastFrame, Common::Point(_pictureRect.left, _pictureRect.top));
		drawTextTracks(&movie);
		frame = movie.surfacePtr();
	}

	const int width = _movieRect.width(), height = _movieRect.height();
	const VideoSpriteState view = getView(_isXtra ? _channel : nullptr);
	if (_isXtra && (view.rotation || (_crop && (view.scaleX != 100 || view.scaleY != 100 || view.translation != Common::Point())))) {
		drawTurned(surface, *frame);
		return;
	}

	if (!_crop || (width == bbox.width() && height == bbox.height())) {
		copyStretchImg(frame, surface->surfacePtr(), Common::Rect(width, height), bbox);
		return;
	}

	Common::Point pos;
	if (_center)
		pos = Common::Point((bbox.width() - width) / 2, (bbox.height() - height) / 2);
	surface->clear(g_director->_wm->_colorWhite);
	surface->blitFrom(*frame, pos);
}

// The video is scaled and turned around its center and then moved.
// Without crop all of the result is stretched to the sprite.
void DigitalVideoCastMember::drawTurned(Graphics::ManagedSurface *surface, const Graphics::Surface &frame) {
	const VideoSpriteState view = getView(_channel);
	const bool isScaled = _crop && view.scaleX && view.scaleY;
	const double scaleX = isScaled ? view.scaleX / 100 : 1, scaleY = isScaled ? view.scaleY / 100 : 1;
	const double angle = view.rotation * M_PI / 180, cosine = cos(angle), sine = sin(angle);
	const double width = ABS(frame.w * scaleX * cosine) + ABS(frame.h * scaleY * sine);
	const double height = ABS(frame.w * scaleX * sine) + ABS(frame.h * scaleY * cosine);
	double centerX = surface->w / 2.0, centerY = surface->h / 2.0;
	if (_crop) {
		if (!_center) {
			centerX = frame.w / 2.0;
			centerY = frame.h / 2.0;
		}

		centerX += view.translation.x;
		centerY += view.translation.y;
	}

	const double stretchX = _crop ? 1 : width / surface->w, stretchY = _crop ? 1 : height / surface->h;

	surface->clear(g_director->_wm->_colorWhite);

	for (int y = 0; y < surface->h; y++) {
		for (int x = 0; x < surface->w; x++) {
			const double dx = (x + 0.5 - centerX) * stretchX, dy = (y + 0.5 - centerY) * stretchY;
			const int fromX = (int)floor((dx * cosine + dy * sine) / scaleX + frame.w / 2.0);
			const int fromY = (int)floor((dy * cosine - dx * sine) / scaleY + frame.h / 2.0);
			if (fromX >= 0 && fromX < frame.w && fromY >= 0 && fromY < frame.h)
				surface->setPixel(x, y, frame.getPixel(fromX, fromY));
		}
	}
}

// The registration point of the mask lies on the top left corner of the sprite
void DigitalVideoCastMember::createMask(XtraWidget *widget) {
	CastMember *member = g_director->getCurrentMovie()->getCastMember(_maskId);
	Graphics::Surface *mask = member && member->_type == kCastBitmap ? member->getRGBImage() : nullptr;
	if (!mask)
		return;

	const Common::Point offset = member->getRegistrationOffset();
	widget->createMask();

	for (int y = 0; y < widget->_mask->h; y++) {
		for (int x = 0; x < widget->_mask->w; x++) {
			const int fromX = x + offset.x, fromY = y + offset.y;
			byte r = 255, g = 255, b = 255;
			if (fromX >= 0 && fromX < mask->w && fromY >= 0 && fromY < mask->h)
				mask->format.colorToRGB(mask->getPixel(fromX, fromY), r, g, b);
			widget->_mask->setPixel(x, y, (r + g + b < 3 * 128) != _invertMask ? 255 : 0);
		}
	}

	mask->free();
	delete mask;
}

// Only videos direct to stage follow the frameRate of the member
double DigitalVideoCastMember::getStartRate() {
	if (!isDirectToStage() || !_frameRate || !_video)
		return 1.0;
	if (_frameRateType == kFrameRateFastest)
		warning("STUB: DigitalVideoCastMember::getStartRate(): Play all pictures as fast as possible");
	if (_frameRateType != kFrameRateFixed || !_video->getFrameCount())
		return 1.0;
	return (double)_frameRate * getMovieTotalTimeMillis() / 1000 / _video->getFrameCount();
}

Video::QuickTimeDecoder *DigitalVideoCastMember::getQuickTime() {
	if (!_video && !loadVideoFromCast())
		return nullptr;
	return dynamic_cast<Video::QuickTimeDecoder *>(_video);
}

void DigitalVideoCastMember::updateMovieRect() {
	_movieRect = _pictureRect = Common::Rect();
	if (!_video || !_video->getWidth() || !_video->getHeight())
		return;

	_pictureRect = Common::Rect(_video->getWidth(), _video->getHeight());
	Video::QuickTimeDecoder *quickTime = dynamic_cast<Video::QuickTimeDecoder *>(_video);
	Common::Rect texts;
	Common::Point place;
	for (uint i = 0; quickTime && i < quickTime->getMediaTrackCount(); i++) {
		const Common::QuickTimeParser::Track *track = quickTime->getMediaTrack(i);

		// Sounds and texts which are switched off in the file
		if (!track->isEnabled)
			quickTime->setMediaTrackEnabled(i, false);

		if (track->mediaType == MKTAG('v', 'i', 'd', 'e'))
			place = Common::Point(track->box.left, track->box.top);
		else if (isOldWindows() || !track->isEnabled || !quickTime->getTextTrackDesc(i) || track->box.isEmpty())
			continue;
		else if (texts.isEmpty())
			texts = track->box;
		else
			texts.extend(track->box);
	}

	_movieRect = _pictureRect;

	if (!texts.isEmpty()) {
		_pictureRect.moveTo(place);
		_movieRect = _pictureRect;
		_movieRect.extend(texts);
		_pictureRect.translate(-_movieRect.left, -_movieRect.top);
	}
}

void DigitalVideoCastMember::drawTextTracks(Graphics::ManagedSurface *surface) {
	Graphics::MacWindowManager *wm = g_director->_wm;
	Video::QuickTimeDecoder *quickTime = getQuickTime();
	for (uint i = 0; quickTime && i < quickTime->getMediaTrackCount(); i++) {
		const Video::QuickTimeDecoder::TextTrackDesc *desc = quickTime->getTextTrackDesc(i);
		if (!desc || !quickTime->getMediaTrack(i)->isEnabled)
			continue;

		Common::Rect box = quickTime->getMediaTrack(i)->box;
		box.translate(-_movieRect.left, -_movieRect.top);
		surface->fillRect(box, wm->findBestColor(desc->backColor[0], desc->backColor[1], desc->backColor[2]));

		Common::Rect textBox = desc->textBox.isEmpty() ? Common::Rect(box.width(), box.height()) : desc->textBox;
		textBox.translate(box.left, box.top);
		textBox.clip(box);
		if (textBox.isEmpty())
			continue;

		// shortcut: the letters are taken as they are, without a conversion from the encoding of the Macintosh
		Common::String text = getTrackText(i + 1);
		text.replace('\r', '\n');

		// 1 is the font of applications
		const Graphics::MacFont macFont(desc->fontId == 1 ? (int)Graphics::kMacFontGeneva : desc->fontId, desc->fontSize, desc->fontStyle);
		const Graphics::Font *font = wm->_fontMan->getFont(macFont);
		Common::Array<Common::String> lines;
		font->wordWrapText(text, textBox.width(), lines);

		const Graphics::TextAlign align = desc->justification == 1 ? Graphics::kTextAlignCenter :
			desc->justification == -1 ? Graphics::kTextAlignRight : Graphics::kTextAlignLeft;
		const uint32 color = wm->findBestColor(desc->foreColor[0], desc->foreColor[1], desc->foreColor[2]);
		for (uint j = 0; j < lines.size() && textBox.top + (int)(j + 1) * font->getFontHeight() <= box.bottom; j++)
			font->drawString(surface, lines[j], textBox.left, textBox.top + j * font->getFontHeight(), textBox.width(), color, align);
	}
}

// The parts of the control bar from the left: sound, play, slider, step back, step forward
static const int kControlBarHeight = 16;
static const int kControlBarButton = 15;
static const int kControlBarTrack = 2 * kControlBarButton + 5;
static const int kControlBarKnob = 7;

static int getControlBarRange(int width) {
	return MAX(width - 2 * kControlBarTrack - kControlBarKnob, 1);
}

Common::Rect DigitalVideoCastMember::getControlBarRect(const Common::Rect &spriteRect) const {
	Common::Rect rect(spriteRect);
	if (_video && _movieRect.isEmpty()) {
		// Only sound
		rect.bottom = rect.top;
	} else if (_crop && _video) {
		rect = Common::Rect(_movieRect.width(), _movieRect.height());
		if (_center)
			rect.moveTo((spriteRect.left + spriteRect.right) / 2 - rect.width() / 2, (spriteRect.top + spriteRect.bottom) / 2 - rect.height() / 2);
		else
			rect.moveTo(spriteRect.left, spriteRect.top);
	}

	return Common::Rect(rect.left, rect.bottom, rect.right, rect.bottom + kControlBarHeight);
}

// Pointing to the right for positive sizes, to the left for negative ones
static void drawArrow(Graphics::ManagedSurface *surface, int x, int y, int size, uint32 color) {
	const int count = ABS(size);
	for (int i = 0; i < count; i++)
		surface->vLine(size > 0 ? x + i : x + count - 1 - i, y - (count - 1 - i), y + (count - 1 - i), color);
}

void DigitalVideoCastMember::drawControlBar(Graphics::ManagedSurface *surface, const Common::Rect &bar) {
	Graphics::MacWindowManager *wm = g_director->_wm;
	const uint32 black = wm->_colorBlack, white = wm->_colorWhite;
	const uint32 face = wm->findBestColor(204, 204, 204), shade = wm->findBestColor(119, 119, 119);
	const uint32 track = wm->findBestColor(170, 170, 170), icon = wm->findBestColor(51, 51, 102);
	const int width = bar.width(), top = bar.top, middle = top + kControlBarHeight / 2 - 1;

	surface->fillRect(bar, face);
	const int edges[] = { 0, kControlBarButton, 2 * kControlBarButton, width - 1 - 2 * kControlBarButton, width - 1 - kControlBarButton, width - 1 };
	for (int i = 0; i < 5; i++) {
		if (edges[i + 1] - edges[i] < 3)	// Also negative in a narrow bar
			continue;

		const Common::Rect part(bar.left + edges[i], top, bar.left + edges[i + 1] + 1, bar.bottom);
		surface->hLine(part.left + 1, top + 1, part.right - 2, white);
		surface->vLine(part.left + 1, top + 1, bar.bottom - 2, white);
		surface->hLine(part.left + 1, bar.bottom - 2, part.right - 2, shade);
		surface->vLine(part.right - 2, top + 1, bar.bottom - 2, shade);
		surface->frameRect(part, black);
	}

	// Sound
	int x = bar.left + 3;
	surface->fillRect(Common::Rect(x, middle - 1, x + 2, middle + 2), icon);
	drawArrow(surface, x + 1, middle, -4, icon);
	if (_enableSound) {
		surface->vLine(x + 7, middle - 1, middle + 1, icon);
		surface->vLine(x + 9, middle - 3, middle + 3, icon);
	}

	// Play or pause
	x = bar.left + kControlBarButton + 5;
	if (_channel && _channel->_movieRate != 0.0) {
		surface->fillRect(Common::Rect(x, middle - 3, x + 2, middle + 4), icon);
		surface->fillRect(Common::Rect(x + 4, middle - 3, x + 6, middle + 4), icon);
	} else {
		drawArrow(surface, x, middle, 5, icon);
	}

	// Steps
	x = bar.left + edges[3] + 3;
	drawArrow(surface, x, middle, -5, icon);
	surface->fillRect(Common::Rect(x + 6, middle - 4, x + 8, middle + 5), icon);
	x = bar.left + edges[4] + 4;
	surface->fillRect(Common::Rect(x, middle - 4, x + 2, middle + 5), icon);
	drawArrow(surface, x + 3, middle, 5, icon);

	// Slider
	if (width <= 2 * kControlBarTrack + kControlBarKnob)
		return;

	const Common::Rect slot(bar.left + kControlBarTrack, middle - 3, bar.right - kControlBarTrack, middle + 5);
	surface->fillRect(slot, track);
	surface->frameRect(slot, icon);
	const uint total = getMovieTotalTime();
	x = slot.left + (total ? (int)((uint64)getMovieCurrentTime() * getControlBarRange(width) / total) : 0);

	const Common::Rect knob(x, top + 1, x + kControlBarKnob, bar.bottom - 1);
	surface->fillRect(knob, face);
	surface->frameRect(knob, white);
	surface->frameRect(Common::Rect(knob.left + 1, knob.top + 1, knob.right - 1, knob.bottom - 1), icon);
}

bool DigitalVideoCastMember::clickControlBar(int x, int width) {
	if (!_channel || !_video)
		return false;

	if (x < kControlBarButton) {
		// shortcut: the button only switches the sound, there is no slider for the volume
		_enableSound = !_enableSound;
		setVolume(_volume);
	} else if (x < 2 * kControlBarButton) {
		setMovieRate(_channel->_movieRate == 0.0 ? 1.0 : 0.0);
	} else if (x >= width - 1 - 2 * kControlBarButton) {
		setMovieRate(0.0);
		const int total = getMovieTotalTime(), step = MAX<int>(total / MAX<int>(_video->getFrameCount(), 1), 1);
		setMovieTime(CLIP<int>((int)getMovieCurrentTime() + (x >= width - 1 - kControlBarButton ? step : -step), 0, total));
	} else {
		dragControlBar(x, width);
		return true;
	}

	return false;
}

void DigitalVideoCastMember::dragControlBar(int x, int width) {
	if (!_channel || !_video)
		return;

	const int range = getControlBarRange(width);
	setMovieTime((uint64)CLIP(x - kControlBarTrack - kControlBarKnob / 2, 0, range) * getMovieTotalTime() / range);
}

void DigitalVideoCastMember::updateControlBar(bool hadControlBar) {
	if (hadControlBar == hasControlBar() || !_channel)
		return;

	g_director->getCurrentWindow()->reset();
	if (g_director->getPlatform() == Common::kPlatformWindows || !_video || !_video->isVideoLoaded())
		return;

	// On Mac the video goes back to the start: with the control bar it waits there, otherwise it plays
	_channel->_movieTime = 0;
	_channel->_startTime = 0;
	rewindVideo();
	startVideo();
	_dirty = true;
}

uint DigitalVideoCastMember::getDuration() {
	if (!_video || !_video->isVideoLoaded()) {
		loadVideoFromCast();
	}
	return getMovieTotalTime();
}

uint DigitalVideoCastMember::getTimeScale() {
	uint result = MAX(0, g_director->getCurrentMovie()->getScore()->_currentDigitalVideoTimeScale);
	// If the digitalVideoTimeScale gets set to 0, use the quicktime timescale default of 600
	if (result == 0) {
		result = 600;
	}
	return result;
}

uint DigitalVideoCastMember::getMovieCurrentTime() {
	if (!_video)
		return 0;
	// Round up to ticks. getTime() is unsigned, so "1 + (ms * scale - 1) / 1000"
	// would underflow to the end of the movie when the time is 0.
	int ticks = (_video->getTime() * getTimeScale() + 999) / 1000;
	int stamp = MIN<int>(ticks, getMovieTotalTime());

	return stamp;
}

uint DigitalVideoCastMember::getMovieCurrentTimeMillis() {
	if (!_video)
		return 0;
	return MIN<uint>(_video->getTime(), getMovieTotalTimeMillis());
}


uint DigitalVideoCastMember::getMovieTotalTime() {
	if (!_video)
		return 0;

	// Milliseconds are not exact enough, and Director rounds down
	const Audio::Timestamp duration = _video->getDuration();
	return (uint64)duration.totalNumberOfFrames() * getTimeScale() / duration.framerate();
}

uint DigitalVideoCastMember::getMovieTotalTimeMillis() {
	if (!_video)
		return 0;

	int ticks = _video->getDuration().msecs();
	return ticks;
}

void DigitalVideoCastMember::seekMovie(int stamp) {
	if (!_channel)
		return;

	if (!_video || !_video->isVideoLoaded()) {
		if (!loadVideoFromCast())
			return;
	}

	_channel->_startTime = stamp;

	Audio::Timestamp dur = _video->getDuration();

	_video->seek(Audio::Timestamp(_channel->_startTime * 1000 / getTimeScale(), dur.framerate()));
	syncCuePoints();

	if (_channel->_movieRate == 0.0) {
		_getFirstFrame = true;
	}

	_dirty = true;
}

void DigitalVideoCastMember::setStartTime(int stamp) {
	if (!_video)
		return;

	_channel->_startTime = stamp;
	seekMovie(stamp);
}

void DigitalVideoCastMember::setStopTime(int stamp) {
	if (!_channel)
		return;

	if (!_video || !_video->isVideoLoaded()) {
		if (!loadVideoFromCast())
			return;
	}

	_channel->_stopTime = stamp;

	Audio::Timestamp dur = _video->getDuration();

	_video->setEndTime(Audio::Timestamp(_channel->_stopTime * 1000 / getTimeScale(), dur.framerate()));
}

void DigitalVideoCastMember::setMovieTime(int units) {
	if (!_video)
		return;

	// startTime and stopTime are always in ticks (1/60)
	// movieTime and duration are always in scaling units (1/digitalVideoTimeScale)

	Audio::Timestamp dur = _video->getDuration();
	_video->seek(Audio::Timestamp(units * 1000 / getTimeScale(), dur.framerate()));
	syncCuePoints();

	if (_channel->_movieRate == 0.0) {
		_getFirstFrame = true;
	}

	_dirty = true;
}

void DigitalVideoCastMember::setMovieRate(double rate) {
	if (!_channel)
		return;

	if (!_video || !_video->isVideoLoaded()) {
		if (!loadVideoFromCast())
			return;
	}

	_channel->_movieRate = rate;

	if (_channel->_stopTime == 0)
		_channel->_stopTime = getMovieTotalTime();

	if (rate < 0.0) {
		_getFirstFrame = false;
		_video->stop();
		_lastBackwardStep = g_system->getMillis();
		return;
	} else {
		if (_getFirstFrame && rate != 0.0) {
			// playback got started before we rendered the first
			// frame in pause mode, keep going
			_getFirstFrame = false;
		}
		_video->setRate(Common::Rational((int)(rate * 100.0), 100));
		if ((rate != 0.0) && !_video->isPlaying()) {
			_video->start();
		} else if ((rate == 0.0) && _video->isPlaying()) {
			_video->stop();
		}
	}

	_channel->_movieRate = rate;

	if (endOfVideo())
		rewindVideo();
}

void DigitalVideoCastMember::setFrameRate(int rate) {
	// The Xtra uses it at the next start
	if (!_video || _isXtra)
		return;

	warning("STUB: DigitalVideoCastMember::setFrameRate(%d)", rate);
}

// Position in the file of a track which is counted from 1, or -1
int DigitalVideoCastMember::getTrackIndex(int track) {
	Video::QuickTimeDecoder *quickTime = getQuickTime();
	for (uint i = 0; quickTime && track > 0 && i < quickTime->getMediaTrackCount(); i++) {
		if (isOldWindows() && quickTime->getMediaTrack(i)->mediaType == MKTAG('t', 'e', 'x', 't'))
			continue;
		if (--track == 0)
			return i;
	}

	return -1;
}

int DigitalVideoCastMember::getTrackCount() {
	if (getQuickTime()) {
		int count = 0;
		while (getTrackIndex(count + 1) >= 0)
			count++;
		return count;
	}

	if (!_video)
		return 0;

	return 1 + (_video->getAudioTrackCount() ? 1 : 0);
}

const char *DigitalVideoCastMember::getTrackType(int track) {
	if (track < 1 || track > getTrackCount())
		return nullptr;
	Video::QuickTimeDecoder *quickTime = getQuickTime();
	if (!quickTime)
		return track == 1 ? "video" : "sound";

	switch (quickTime->getMediaTrack(getTrackIndex(track))->mediaType) {
	case MKTAG('v', 'i', 'd', 'e'):
		return "video";
	case MKTAG('s', 'o', 'u', 'n'):
		return "sound";
	case MKTAG('t', 'e', 'x', 't'):
		return "text";
	case MKTAG('m', 'u', 's', 'i'):
		return "music";
	default:
		return nullptr;
	}
}

static int convertTime(const Audio::Timestamp &time, uint scale) {
	return (uint64)time.totalNumberOfFrames() * scale / time.framerate();
}

int DigitalVideoCastMember::getTrackTime(int track, bool isEnd) {
	if (track < 1 || track > getTrackCount())
		return 0;
	Video::QuickTimeDecoder *quickTime = getQuickTime();
	// On Windows a track lasts from the start to the end of the movie
	if (quickTime && g_director->getPlatform() != Common::kPlatformWindows)
		return convertTime(quickTime->getMediaTrackTime(getTrackIndex(track), isEnd), getTimeScale());
	return isEnd ? getMovieTotalTime() : 0;
}

int DigitalVideoCastMember::findTrackSample(int track, bool isForward, bool onlyKeyFrames) {
	Video::QuickTimeDecoder *quickTime = getQuickTime();
	if (!quickTime || track < 1 || track > getTrackCount())
		return 0;

	Audio::Timestamp result;
	if (quickTime->findMediaSample(getTrackIndex(track), Audio::Timestamp(getMovieCurrentTimeMillis(), 600), isForward, onlyKeyFrames, result))
		return convertTime(result, getTimeScale());

	// Director converts the -1 of QuickTime like a time
	return (uint64)0xffffffff * getTimeScale() / quickTime->getMediaTrackTime(getTrackIndex(track), false).framerate();
}

Common::String DigitalVideoCastMember::getTrackText(int track) {
	Video::QuickTimeDecoder *quickTime = getQuickTime();
	// Director for Windows never has a text
	return quickTime && g_director->getPlatform() != Common::kPlatformWindows ? quickTime->getTrackText(track - 1, Audio::Timestamp(getMovieCurrentTimeMillis(), 600)) : Common::String();
}

// They are the samples of a text track, D6+
void DigitalVideoCastMember::readCuePoints() {
	Video::QuickTimeDecoder *quickTime = g_director->getVersion() >= 600 ? getQuickTime() : nullptr;
	_cuePointsRead = true;	// Loading the file has cleared it
	if (!quickTime)
		return;

	int cueTrack = -1;
	for (uint i = 0; cueTrack < 0 && i < quickTime->getMediaTrackCount(); i++) {
		if (quickTime->getMediaTrack(i)->title.contains("SoundEdit Cue Point Data"))
			cueTrack = i;
	}

	// The QuickTime xtra also takes chapters
	for (uint i = 0; cueTrack < 0 && _isXtra && i < quickTime->getMediaTrackCount(); i++) {
		for (uint32 id : quickTime->getMediaTrack(i)->chapterTracks) {
			for (uint j = 0; cueTrack < 0 && j < quickTime->getMediaTrackCount(); j++) {
				if (quickTime->getMediaTrack(j)->id == id && quickTime->getMediaTrack(j)->mediaType == MKTAG('t', 'e', 'x', 't'))
					cueTrack = j;
			}
		}
	}

	if (cueTrack < 0)
		return;

	if (_isXtra && _isStreamed && !quickTime->getMediaTrack(cueTrack)->isPreloaded) {
		debugC(2, kDebugLoading, "DigitalVideoCastMember::readCuePoints(): the cue points of %s are not preloaded, so Director does not use them", _filename.c_str());
		return;
	}
	if (!quickTime->getTextTrackDesc(cueTrack))
		warning("STUB: DigitalVideoCastMember::readCuePoints(): Unknown format of the cue points in %s", _filename.c_str());

	Audio::Timestamp start;
	Common::String name;
	for (uint i = 0; quickTime->getTextSample(cueTrack, i, start, name); i++) {
		CuePoint cuePoint;
		cuePoint.time = start.msecs();
		cuePoint.name = decodeCuePointName(name);
		_cuePoints.push_back(cuePoint);
	}
}

const Common::Array<CuePoint> &DigitalVideoCastMember::getCuePoints() {
	if (!_cuePointsRead)
		readCuePoints();
	return _cuePoints;
}

// After a jump the ones before the new time are not sent. The most recent one stays until the next is passed
void DigitalVideoCastMember::syncCuePoints() {
	_lastCueTime = getMovieCurrentTimeMillis();
	_nextCuePoint = 0;
	while (_nextCuePoint < getCuePoints().size() && _cuePoints[_nextCuePoint].time < (int)_lastCueTime)
		_nextCuePoint++;
}

Common::Array<int> DigitalVideoCastMember::processCuePoints() {
	Common::Array<int> passed;
	if (!_video || getCuePoints().empty())
		return passed;

	const uint time = getMovieCurrentTimeMillis();
	if (time < _lastCueTime)
		syncCuePoints();
	_lastCueTime = time;
	while (_nextCuePoint < _cuePoints.size() && _cuePoints[_nextCuePoint].time <= (int)time)
		passed.push_back(++_nextCuePoint);
	if (!passed.empty())
		_mostRecentCuePoint = passed.back();

	return passed;
}

bool DigitalVideoCastMember::getTrackEnabled(int track) {
	if (track < 1 || track > getTrackCount())
		return false;
	if (Video::QuickTimeDecoder *quickTime = getQuickTime())
		return quickTime->getMediaTrack(getTrackIndex(track))->isEnabled;
	return track == 1 ? _enableVideo : _enableSound;
}

void DigitalVideoCastMember::setTrackEnabled(int track, bool value) {
	if (track < 1 || track > getTrackCount())
		return;
	if (Video::QuickTimeDecoder *quickTime = getQuickTime())
		quickTime->setMediaTrackEnabled(getTrackIndex(track), value);
	else
		setField(track == 1 ? kTheVideo : kTheSound, value);
	_dirty = true;
}

Common::String DigitalVideoCastMember::formatInfo() {
	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, filename: \"%s\", duration: %d, enableVideo: %d, enableSound: %d, looping: %d, crop: %d, center: %d, showControls: %d",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		_filename.c_str(), getMovieTotalTime(),
		_enableVideo, _enableSound,
		_looping, _crop, _center, _showControls
	);
}

Common::Rect DigitalVideoCastMember::getInitialRect() {
	// Sprites are sized from this rect, and the widget stretches the
	// decoded frame to the sprite bbox, so scaling here scales rendering.
	Common::Rect rect = _initialRect;
	if (_isXtra)
		return rect;
	if (_scaleX > 0 && _scaleX != 100)
		rect.setWidth(_initialRect.width() * _scaleX / 100);
	if (_scaleY > 0 && _scaleY != 100)
		rect.setHeight(_initialRect.height() * _scaleY / 100);
	return rect;
}

void DigitalVideoCastMember::getSpriteSize(int16 &width, int16 &height) {
	Common::Rect rect = getInitialRect();
	if (rect.isEmpty()) {
		// Only sound: its control bar has the width of the sprite
		if (_isXtra || hasControlBar())
			return;

		rect = Common::Rect(160, 0);	// The default width, but it covers nothing
	}

	width = rect.width();
	height = rect.height();
}

Common::Point DigitalVideoCastMember::getRegistrationOffset() {
	Common::Rect rect = getInitialRect();
	return Common::Point(rect.width() / 2, rect.height() / 2);
}

Common::Point DigitalVideoCastMember::getRegistrationOffset(int16 width, int16 height) {
	return Common::Point(width / 2, height / 2);
}

bool DigitalVideoCastMember::hasField(int field) {
	switch (field) {
	case kTheCenter:
	case kTheController:
	case kTheCrop:
	case kTheCuePointNames:		// D6
	case kTheCuePointTimes:		// D6
	case kTheCurrentTime:		// D6
	case kTheDigitalVideoType:
	case kTheDirectToStage:
	case kTheDuration:
	case kTheFrameRate:
	case kTheLoop:
	case kThePausedAtStart:
	case kThePreLoad:
	case kTheScale:
	case kTheSound:
	case kTheTimeScale:
	case kTheVideo:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum DigitalVideoCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheCuePointNames:
		d = getCuePointNames(getCuePoints());
		break;

	case kTheCuePointTimes:
		d = getCuePointTimes(getCuePoints());
		break;

	case kTheCenter:
		d = _center;
		break;
	case kTheController:
		d = _showControls;
		break;
	case kTheCrop:
		d = _crop;
		break;

	case kTheLoaded:
		d = isWithoutFile() ? Datum(0) : CastMember::getField(field);
		break;

	case kTheDigitalVideoType:
		if (isWithoutFile()) {
			d = Datum(0);
			break;
		}

		if (_videoType == kDVVideoForWindows) {
			d = Datum("videoForWindows");
		} else {
			// for unknown, just pretend QuickTime
			d = Datum("quickTime");
		}
		d.type = SYMBOL;
		break;
	case kTheDirectToStage:
		d = isDirectToStage();
		break;
	case kTheDuration:
		// sometimes, we will get duration before we start video.
		// _duration is initialized in startVideo, thus we will not get the correct number.
		d = (int)getDuration();
		break;
	case kTheFrameRate:
		// 0 if frames may be dropped, -1 for all frames at the normal speed, -2 for as fast as possible
		d = _frameRateType == kFrameRateDefault ? 0 : _frameRateType == kFrameRateNormal ? -1 : _frameRateType == kFrameRateFastest ? -2 : _frameRate;
		break;
	case kTheLoop:
		d = _looping;
		break;
	case kThePausedAtStart:
		d = _pausedAtStart;
		break;
	case kThePreLoad:
		d = _preload;
		break;
	case kTheScale:
		d.type = ARRAY;
		d.u.farr = new FArray;
		d.u.farr->arr.push_back(_isXtra ? Datum((double)_scaleX) : Datum(_scaleX));
		d.u.farr->arr.push_back(_isXtra ? Datum((double)_scaleY) : Datum(_scaleY));
		break;
	case kTheSound:
		d = _enableSound;
		break;

	case kTheCastType:
	case kTheType:
		d = Datum(_isXtra ? "quickTimeMedia" : castType2str(_type));
		d.type = SYMBOL;
		break;

	case kTheTimeScale:
		// quicktime defaults to 600
		// happens irrespective of what the digitalVideoTimeScale is set to
		d = Datum(isWithoutFile() ? 0 : _isXtra && getQuickTime() ? (int)getQuickTime()->getTimeScale() : 600);
		break;
	case kTheVideo:
		d = _enableVideo;
		break;
	default:
		d = CastMember::getField(field);
	}

	return d;
}

void DigitalVideoCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheCenter:
		_center = (bool)d.asInt();
		_dirty = true;
		return;
	case kTheController:
		{
			const bool hadControlBar = hasControlBar();
			_showControls = (bool)d.asInt();
			updateControlBar(hadControlBar);
		}

		return;
	case kTheCrop:
		_crop = (bool)d.asInt();
		_dirty = true;
		return;
	case kTheDigitalVideoType:
		warning("DigitalVideoCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheDirectToStage:
		{
			const bool hadControlBar = hasControlBar();
			_directToStage = (bool)d.asInt();
			updateControlBar(hadControlBar);
		}

		return;
	case kTheDuration:
		warning("DigitalVideoCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheFileName:
		// Update the filename, then force the video to be replaced.
		// Channel dimensions are replaced by the video.
		CastMember::setField(field, d);
		if (_needsReload) {
			_needsReload = false;
			_useLinkedPath = true;
			reloadVideo();
			if (_channel) {
				int16 width = _channel->_sprite->_width, height = _channel->_sprite->_height;
				getSpriteSize(width, height);
				const bool stretch = _channel->_sprite->_stretch;
				_channel->setWidth(width);
				_channel->setHeight(height);
				_channel->_sprite->_stretch = stretch;
			}
		}

		return;
	case kTheFrameRate:
		switch (d.asInt()) {
		case 0:
			_frameRateType = kFrameRateDefault;
			break;

		case -1:
			_frameRateType = kFrameRateNormal;
			break;

		case -2:
			_frameRateType = kFrameRateFastest;
			break;

		default:
			_frameRateType = kFrameRateFixed;
			_frameRate = _isXtra ? d.asInt() : d.asInt() & 0xff;
		}

		setFrameRate(d.asInt());
		return;
	case kTheLoop:
		_looping = (bool)d.asInt();
		if (_looping && _channel && _channel->_movieRate == 0.0) {
			setMovieRate(1.0);
		}

		return;
	case kThePausedAtStart:
		_pausedAtStart = (bool)d.asInt();
		return;
	case kThePreLoad:
		_preload = (bool)d.asInt();
		return;
	case kTheScale:
		if ((d.type == ARRAY || d.type == POINT) && d.u.farr->arr.size() >= 2) {
			_scaleX = d.u.farr->arr[0].asInt();
			_scaleY = d.u.farr->arr[1].asInt();

			_dirty = true;
			if (_channel && _isXtra)
				getVideoState(_channel)->hasScale = false;

			if (_channel && !_isXtra) {
				Common::Rect rect = getInitialRect();
				const bool stretch = _channel->_sprite->_stretch;
				_channel->setWidth(rect.width());
				_channel->setHeight(rect.height());
				_channel->_sprite->_stretch = stretch;
			}
		} else {
			warning("DigitalVideoCastMember::setField(): scale expects an [x, y] percentage list, got %s", d.type2str());
		}

		return;
	case kTheSound:
		_enableSound = (bool)d.asInt();
		setVolume(_volume);
		if (_isXtra && _channel && !_enableSound)
			getVideoState(_channel)->volumeLevel = 0;
		return;
	case kTheTimeScale:
		warning("DigitalVideoCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheVideo:
		_enableVideo = (bool)d.asInt();
		_dirty = true;
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

// The value of a movie without a panorama for each property of a sprite, with or without the "VR"
static const struct {
	const char *name;
	DatumType type;
	const char *symbol;
} vrProps[] = {
	{ "fieldOfView",			FLOAT,	nullptr },
	{ "hotSpotEnterCallback",	INT,	nullptr },
	{ "hotSpotExitCallback",	INT,	nullptr },
	{ "motionQuality",			SYMBOL,	"normalQuality" },
	{ "movedCallback",			INT,	nullptr },
	{ "node",					INT,	nullptr },
	{ "nodeEnterCallback",		INT,	nullptr },
	{ "nodeExitCallback",		INT,	nullptr },
	{ "nodeType",				SYMBOL,	"panorama" },
	{ "pan",					FLOAT,	nullptr },
	{ "staticQuality",			SYMBOL,	"normalQuality" },
	{ "tilt",					FLOAT,	nullptr },
	{ "triggerCallback",		INT,	nullptr },
	{ "warpMode",				SYMBOL,	"Full" },
	{ nullptr, VOID, nullptr }
};

static int findVRProp(const Common::String &propName) {
	const Common::String name = propName.hasPrefixIgnoreCase("VR") ? propName.substr(2) : propName;
	for (int i = 0; vrProps[i].name; i++) {
		if (name.equalsIgnoreCase(vrProps[i].name))
			return i;
	}
	return -1;
}

static bool isInList(const char *const *list, const Common::String &name) {
	for (; *list; list++) {
		if (name.equalsIgnoreCase(*list))
			return true;
	}
	return false;
}

static Datum makePair(const Datum &first, const Datum &second) {
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(first);
	d.u.farr->arr.push_back(second);
	return d;
}

static bool isPair(const Datum &d) {
	if ((d.type == ARRAY || d.type == POINT) && d.u.farr->arr.size() >= 2)
		return true;
	g_lingo->lingoError("List expected");
	return false;
}

bool DigitalVideoCastMember::hasProp(const Common::String &propName) {
	static const char *const props[] = { "invertMask", "isVRMovie", "mask", "percentStreamed", "rotation", "streaming", "translation", nullptr };
	return (_isXtra && isInList(props, propName)) || CastMember::hasProp(propName);
}

Datum DigitalVideoCastMember::getProp(const Common::String &propName) {
	if (!_isXtra)
		return CastMember::getProp(propName);
	if (propName.equalsIgnoreCase("invertMask"))
		return _invertMask;
	if (propName.equalsIgnoreCase("isVRMovie"))
		return getQuickTime() && getQuickTime()->isVR();
	if (propName.equalsIgnoreCase("mask"))
		return _maskId.member ? Datum(_maskId) : Datum();
	if (propName.equalsIgnoreCase("percentStreamed"))
		return 0;	// Only sprites know it
	if (propName.equalsIgnoreCase("rotation"))
		return _rotation;
	if (propName.equalsIgnoreCase("streaming"))
		return _isStreamed;
	if (propName.equalsIgnoreCase("translation"))
		return makePair((double)_translation.x, (double)_translation.y);

	return CastMember::getProp(propName);
}

void DigitalVideoCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (_isXtra && propName.equalsIgnoreCase("invertMask")) {
		_invertMask = value.asInt() != 0;
	} else if (_isXtra && propName.equalsIgnoreCase("mask")) {
		_maskId = value.type == VOID || value.asInt() == 0 ? CastMemberID() : value.asMemberID();
	} else if (_isXtra && propName.equalsIgnoreCase("rotation")) {
		_rotation = value.asFloat();
		if (_channel)
			getVideoState(_channel)->hasRotation = false;
	} else if (_isXtra && propName.equalsIgnoreCase("streaming")) {
		_isStreamed = value.asInt() != 0;
		return;
	} else if (_isXtra && propName.equalsIgnoreCase("translation")) {
		if (!isPair(value))
			return;

		_translation = Common::Point(value.u.farr->arr[0].asInt(), value.u.farr->arr[1].asInt());
		if (_channel)
			getVideoState(_channel)->hasTranslation = false;
	} else {
		CastMember::setProp(propName, value, force);
		return;
	}

	_dirty = true;
}

bool DigitalVideoCastMember::ignoresControlBar(const Channel *channel) const {
	const VideoSpriteState *state = dynamic_cast<const VideoSpriteState *>(channel->_xtraState.get());
	return state && state->mouseLevel == "none";
}

bool DigitalVideoCastMember::hasSpriteProp(const Common::String &propName) {
	static const char *const props[] = { "currentTime", "duration", "isVRMovie", "loopBounds", "mediaBusy", "mouseLevel", "percentStreamed", "rotation", "scale", "timeScale", "translation", "volumeLevel", nullptr };
	return _isXtra && (isInList(props, propName) || findVRProp(propName) >= 0);
}

Datum DigitalVideoCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	if (propName.equalsIgnoreCase("currentTime"))
		return (int)getMovieCurrentTimeMillis();
	if (propName.equalsIgnoreCase("duration"))
		return (int)getDuration();
	if (propName.equalsIgnoreCase("loopBounds"))
		return makePair(channel->_startTime, channel->_stopTime == (int)getMovieTotalTime() ? getVideoState(channel)->stopTime : channel->_stopTime);
	if (propName.equalsIgnoreCase("rotation"))
		return getView(channel).rotation;
	if (propName.equalsIgnoreCase("mediaBusy"))
		return !endOfVideo() && getMovieCurrentTime() < getMovieTotalTime();

	if (propName.equalsIgnoreCase("mouseLevel")) {
		Datum level(getVideoState(channel)->mouseLevel);
		level.type = SYMBOL;
		return level;
	}

	if (propName.equalsIgnoreCase("percentStreamed"))
		return 100;
	if (propName.equalsIgnoreCase("scale"))
		return makePair(getView(channel).scaleX, getView(channel).scaleY);
	if (propName.equalsIgnoreCase("timeScale"))
		return getField(kTheTimeScale);
	if (propName.equalsIgnoreCase("translation"))
		return makePair(getView(channel).translation.x, getView(channel).translation.y);
	if (propName.equalsIgnoreCase("volumeLevel"))
		return _enableSound ? getVideoState(channel)->volumeLevel : 0;

	const int index = findVRProp(propName);
	if (index < 0)
		return getProp(propName);

	if (getQuickTime() && getQuickTime()->isVR())
		warning("STUB: DigitalVideoCastMember::getSpriteProp(): %s of a panorama", propName.c_str());
	Datum d(0);
	if (vrProps[index].type == FLOAT) {
		d = Datum(0.0);
	} else if (vrProps[index].type == SYMBOL) {
		d = Datum(vrProps[index].symbol);
		d.type = SYMBOL;
	}

	return d;
}

void DigitalVideoCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	if (propName.equalsIgnoreCase("loopBounds")) {
		if (isPair(value)) {
			channel->_startTime = value.u.farr->arr[0].asInt();
			channel->_stopTime = getVideoState(channel)->stopTime = value.u.farr->arr[1].asInt();
			if (channel->_stopTime == 0)
				channel->_stopTime = getMovieTotalTime();
		}
	} else if (propName.equalsIgnoreCase("currentTime")) {
		return;	// Only movieTime sets it
	} else if (propName.equalsIgnoreCase("mouseLevel")) {
		static const char *const levels[] = { "all", "controller", "none", "share", nullptr };
		if (value.type != SYMBOL || !isInList(levels, *value.u.s))
			return;

		Common::String &level = getVideoState(channel)->mouseLevel;
		level = *value.u.s;
		level.toLowercase();

		if (level == "all" || level == "share")
			warning("STUB: DigitalVideoCastMember::setSpriteProp(): mouseLevel #%s, clicks in the picture of a video", level.c_str());
	} else if (propName.equalsIgnoreCase("scale")) {
		if (isPair(value)) {
			VideoSpriteState *state = getVideoState(channel);
			state->hasScale = true;
			state->scaleX = value.u.farr->arr[0].asFloat();
			state->scaleY = value.u.farr->arr[1].asFloat();
			_dirty = true;
		}
	} else if (propName.equalsIgnoreCase("translation")) {
		if (isPair(value)) {
			VideoSpriteState *state = getVideoState(channel);
			state->hasTranslation = true;
			state->translation = Common::Point(value.u.farr->arr[0].asInt(), value.u.farr->arr[1].asInt());
			_dirty = true;
		}
	} else if (propName.equalsIgnoreCase("rotation")) {
		getVideoState(channel)->hasRotation = true;
		getVideoState(channel)->rotation = value.asFloat();
		_dirty = true;
	} else if (propName.equalsIgnoreCase("volumeLevel")) {
		getVideoState(channel)->volumeLevel = value.asInt();
		setVolume(value.asInt());
	} else if (findVRProp(propName) >= 0) {
		if (getQuickTime() && getQuickTime()->isVR())
			warning("STUB: DigitalVideoCastMember::setSpriteProp(): %s of a panorama", propName.c_str());
	} else {
		g_lingo->lingoError("Property not found: %s", propName.c_str());
	}
}

// Without a panorama these do nothing
static void m_panorama(int nargs, const char *name, const Datum &result) {
	CastMember *member = g_director->getCurrentMovie()->getScore()->getSpriteById(g_lingo->peek(nargs - 1).asInt())->_cast;
	if (member && member->_type == kCastDigitalVideo && ((DigitalVideoCastMember *)member)->getProp("isVRMovie").asInt())
		warning("STUB: DigitalVideoCastMember::%s(): of a panorama", name);
	g_lingo->dropStack(nargs);
	g_lingo->push(result);
}

static void m_enableHotSpot(int nargs) {
	m_panorama(nargs, "enableHotSpot", Datum());
}

static void m_getHotSpotRect(int nargs) {
	m_panorama(nargs, "getHotSpotRect", Common::Rect());
}

static void m_nudge(int nargs) {
	m_panorama(nargs, "nudge", Datum());
}

static void m_ptToHotSpotID(int nargs) {
	m_panorama(nargs, "ptToHotSpotID", 0);
}

static void m_swing(int nargs) {
	m_panorama(nargs, "swing", Datum());
}

Symbol DigitalVideoCastMember::getSpriteMethod(const Common::String &methodName) {
	static const BuiltinProto methods[] = {
		{ "enableHotSpot",	m_enableHotSpot,	3, 3, 700, HBLTIN },
		{ "getHotSpotRect",	m_getHotSpotRect,	2, 2, 700, FBLTIN },
		{ "nudge",			m_nudge,			2, 2, 700, HBLTIN },
		{ "ptToHotSpotID",	m_ptToHotSpotID,	2, 2, 700, FBLTIN },
		{ "swing",			m_swing,			4, 5, 700, HBLTIN },
		{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
	};

	const Common::String name = methodName.hasPrefixIgnoreCase("VR") ? methodName.substr(2) : methodName;
	for (const BuiltinProto *proto = methods; _isXtra && proto->name; proto++) {
		if (!name.equalsIgnoreCase(proto->name))
			continue;

		Symbol sym;
		sym.name = new Common::String(proto->name);
		sym.type = proto->type;
		sym.nargs = proto->minArgs;
		sym.maxArgs = proto->maxArgs;
		sym.u.bltin = proto->func;
		return sym;
	}

	return Symbol();
}

bool DigitalVideoCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer100;
}

void DigitalVideoCastMember::reloadVideo() {
	_emptyFile = false;

	if (!loadVideoFromCast())
		return;

	debugC(2, kDebugLoading, "DigitalVideoCastMember::reloadVideo(): cast %d now uses %s", _castId, _filename.c_str());

	if (_channel) {
		// Restart playback on the new file; scripts usually set
		// movieTime/movieRate right after changing the fileName
		_channel->_movieTime = 0;
		_channel->_startTime = 0;
		_channel->_stopTime = 0;
		startVideo();
	}

	_dirty = true;
}

void DigitalVideoCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	uint32 flags = _vflags & 0x00ff0080;
	flags |= (uint32)_frameRate << 24;
	flags |= _vflags & 0x0800 || _frameRateType != kFrameRateDefault ? 0x0800 | _frameRateType << 12 : 0;
	flags |= _qtmovie ? 0x8000 : 0;
	flags |= _avimovie ? 0x4000 : 0;
	flags |= _preload ? 0x0400 : 0;
	flags |= _enableVideo ? 0 : 0x0200;
	flags |= _pausedAtStart ? 0x0100 : 0;
	flags |= _showControls ? 0x40 : 0;
	flags |= _directToStage ? 0x20 : 0;
	flags |= _looping ? 0x10 : 0;
	flags |= _enableSound ? 0x08 : 0;
	flags |= _crop ? 0 : 0x02;
	flags |= _center ? 0x01 : 0;

	Movie::writeRect(writeStream, _initialRect);
	writeStream->writeUint32BE(flags);
}

} // End of namespace Director
