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

#include "common/file.h"
#include "common/system.h"

#include "video/bink_decoder.h"
#include "video/bink2_decoder.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/resource/video.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/util.h"
#include "engines/nancy/commontypes.h"

#include "audio/mixer.h"

#include "engines/nancy/movieplayer.h"

namespace Nancy {

// Fills the Bink frame cache forward in spare time (see MoviePlayer::_frameCache).
class BinkCacheLoader : public DeferredLoader {
public:
	BinkCacheLoader(MoviePlayer &owner) : _owner(owner) {}

private:
	bool loadInner() override { return _owner.fillNextCacheFrame(); }

	MoviePlayer &_owner;
};

MoviePlayer::MoviePlayer() {}

MoviePlayer::~MoviePlayer() {
	unregisterMovie();
}

void MoviePlayer::unregisterMovie() {
	for (uint i = 0; i < g_nancy->_loadedMovies.size(); ++i) {
		if (g_nancy->_loadedMovies[i] == this) {
			g_nancy->_loadedMovies.remove_at(i);
			break;
		}
	}

	_loadedName.clear();
}

MoviePlayer *MoviePlayer::findLoadedMovie(const Common::Path &name) {
	for (MoviePlayer *movie : g_nancy->_loadedMovies) {
		if (movie->_loadedName.equalsIgnoreCase(name)) {
			return movie;
		}
	}

	return nullptr;
}

byte MoviePlayer::resolvePlaytype(byte videoPlaytype) {
	if (videoPlaytype != kVideoPlaytypeAuto) {
		return videoPlaytype;
	}

	// Scene backgrounds only look for .bik from Nancy10 on.
	return g_nancy->getGameType() >= kGameTypeNancy10 ? kVideoPlaytypeBink : kVideoPlaytypeAVF;
}

// The AVF decoder caches frames itself, so only the Bink path needs ours
void MoviePlayer::enableFrameCache() {
	if (_useFrameCache || !_decoder || _videoType != kVideoPlaytypeBink) {
		return;
	}

	_useFrameCache = true;
	_frameCache.resize(_decoder->getFrameCount());
	_cacheFillNext = 0;
	_cacheLoader.reset(new BinkCacheLoader(*this));
	g_nancy->addDeferredLoader(_cacheLoader);
}

bool MoviePlayer::loadFile(const Common::Path &name, byte videoPlaytype, bool bidirectionalCache, bool screenFormat) {
	freeFrameCache();
	unregisterMovie();

	const Common::Path avfPath = name.append(".avf");
	Common::Path bikPath = name.append(".bik");

	// Nancy30 names some of its Bink 2 movies .bk2
	if (!Common::File::exists(bikPath) && Common::File::exists(name.append(".bk2"))) {
		bikPath = name.append(".bk2");
	}

	// Use the requested container, the other one only if its file is missing.
	const byte preferred = resolvePlaytype(videoPlaytype);
	const byte fallback = preferred == kVideoPlaytypeBink ? kVideoPlaytypeAVF : kVideoPlaytypeBink;

	if (Common::File::exists(preferred == kVideoPlaytypeBink ? bikPath : avfPath)) {
		_videoType = preferred;
	} else if (Common::File::exists(fallback == kVideoPlaytypeBink ? bikPath : avfPath)) {
		_videoType = fallback;
	} else {
		_decoder.reset();
		return false;
	}

	_hasEmbeddedDest = false;
	if (_videoType == kVideoPlaytypeBink) {
		// Nancy29 has movies in both versions of Bink. Its Bink 2 decoder is
		// older than the one of the later games.
		Common::File file;
		if (file.open(bikPath) && Video::Bink2Decoder::isBink2(file))
			_decoder.reset(new Video::Bink2Decoder(g_nancy->getGameType() == kGameTypeNancy29));
		else
			_decoder.reset(new Video::BinkDecoder());

		if (file.isOpen() && bikPath.baseName().hasSuffixIgnoreCase(".bk2") && file.size() >= 16) {
			file.seek(-16, SEEK_END);
			readExclusiveRect(file, _embeddedDest);
			_hasEmbeddedDest = !file.err() && !_embeddedDest.isEmpty();
		}
	} else {
		_decoder.reset(new AVFDecoder(bidirectionalCache ? AVFDecoder::kLoadBidirectional : AVFDecoder::kLoadForward));
	}

	_currentSurface = nullptr;
	_currentFrame = -1;

	if (!_decoder->loadFile(_videoType == kVideoPlaytypeAVF ? avfPath : bikPath)) {
		_decoder.reset();
		return false;
	}

	// Bink decodes YUV into Codec::getDefaultYUVFormat(), i.e. the *screen* format, but
	// our surfaces - and the transparent colour derived from the BSUM chunk - use the
	// *input* format. Those differ before Nancy13 (screen RGB565, input RGB555), so a
	// chroma-keyed video such as Nancy11's Nigel_Fidget.bik ends up storing its key
	// colour as 0x07E0 while the engine keys on 0x03E0, and the green background is
	// never keyed out. From Nancy13 both formats are BGRA32 and this is a no-op.
	// Opaque videos may keep the screen format: RGB555 drops a bit of green, which
	// bands smooth gradients such as the Nancy11 LIB_AlanLogin_TEXT_PUZ background.
	// Has to come after loadFile(): setOutputPixelFormat() walks the decoder's tracks,
	// and those only exist once the file is loaded.
	if (_videoType == kVideoPlaytypeBink) {
		const Graphics::PixelFormat &outputFormat = screenFormat ?
			g_nancy->_graphics->getScreenPixelFormat() : g_nancy->_graphics->getInputPixelFormat();
		if (outputFormat.bytesPerPixel == 2 || outputFormat.bytesPerPixel == 4) {
			_decoder->setOutputPixelFormat(outputFormat);
		}
	}

	if (bidirectionalCache) {
		enableFrameCache();
	}

	_loadedName = name;
	g_nancy->_loadedMovies.push_back(this);

	return true;
}

bool MoviePlayer::isVideoLoaded() const {
	return _decoder && _decoder->isVideoLoaded();
}

void MoviePlayer::close() {
	_currentSurface = nullptr;
	_currentFrame = -1;
	freeFrameCache();
	unregisterMovie();
	if (_decoder) {
		_decoder->close();
	}
}

void MoviePlayer::freeFrameCache() {
	_cacheLoader.reset();
	_cacheFillNext = 0;
	for (Graphics::Surface &surf : _frameCache) {
		surf.free();
	}
	_frameCache.clear();
	_useFrameCache = false;
}

bool MoviePlayer::fillNextCacheFrame() {
	// Skip frames already decoded by interactive scrubbing.
	while (_cacheFillNext < _frameCache.size() && _frameCache[_cacheFillNext].getPixels()) {
		++_cacheFillNext;
	}

	if (_cacheFillNext >= _frameCache.size()) {
		return true;
	}

	// Decode forward; only seek to resync after interactive scrubbing moved us.
	if (_decoder->getCurFrame() + 1 != (int)_cacheFillNext) {
		_decoder->seekToFrame(_cacheFillNext);
	}

	const Graphics::Surface *frame = _decoder->decodeNextFrame();
	if (frame) {
		_frameCache[_cacheFillNext].copyFrom(*frame);
	}
	++_cacheFillNext;

	// The decoder's picture no longer shows the frame goToFrame() went to
	_currentFrame = -1;

	return _cacheFillNext >= _frameCache.size();
}

void MoviePlayer::start()					{ if (_decoder) _decoder->start(); }
void MoviePlayer::stop()					{ if (_decoder) _decoder->stop(); }
void MoviePlayer::pauseVideo(bool pause)	{ if (_decoder) _decoder->pauseVideo(pause); }
bool MoviePlayer::isPlaying() const			{ return _decoder && _decoder->isPlaying(); }
bool MoviePlayer::needsUpdate() const		{ return _decoder && _decoder->needsUpdate(); }

bool MoviePlayer::endOfVideo() const {
	if (!_decoder) {
		return true;
	}
	// AVF has its own stricter end check (accounts for playback time / reversal).
	if (_videoType == kVideoPlaytypeAVF) {
		return ((AVFDecoder *)_decoder.get())->atEnd();
	}
	return _decoder->endOfVideo();
}

void MoviePlayer::seekToFrame(uint frame)				{ if (_decoder) _decoder->seekToFrame(frame); }
void MoviePlayer::seek(const Audio::Timestamp &time)	{ if (_decoder) _decoder->seek(time); }
void MoviePlayer::rewind()								{ if (_decoder) _decoder->rewind(); }
void MoviePlayer::setRate(const Common::Rational &rate)	{ _decoder->setRate(rate); }
Common::Rational MoviePlayer::getRate() const			{ return _decoder->getRate(); }
void MoviePlayer::setReverse(bool reverse)				{ _decoder->setReverse(reverse); }

int MoviePlayer::getCurFrame() const		{ return _decoder ? _decoder->getCurFrame() : -1; }
int MoviePlayer::getFrameCount() const		{ return _decoder ? _decoder->getFrameCount() : 0; }
Audio::Timestamp MoviePlayer::getDuration() const	{ return _decoder->getDuration(); }
uint16 MoviePlayer::getWidth() const		{ return _decoder->getWidth(); }
uint16 MoviePlayer::getHeight() const		{ return _decoder->getHeight(); }

void MoviePlayer::setVolume(byte percent) {
	if (_decoder) {
		_decoder->setVolume(MIN<byte>(percent, 100) * Audio::Mixer::kMaxChannelVolume / 100);
	}
}

void MoviePlayer::addFrameTime(uint16 timeToAdd) {
	if (_decoder && _videoType == kVideoPlaytypeAVF) {
		((AVFDecoder *)_decoder.get())->addFrameTime(timeToAdd);
	}
}

const Graphics::Surface *MoviePlayer::decodeNextFrame(int frameNr) {
	if (frameNr < 0) {
		return _decoder->decodeNextFrame();
	}

	if (_videoType == kVideoPlaytypeAVF) {
		AVFDecoder *decoder = (AVFDecoder *)_decoder.get();
		const Graphics::Surface *frame = decoder->decodeFrame(frameNr);
		decoder->seek(frameNr);	// seek to take advantage of caching
		return frame;
	}

	// Bink path.
	if (_useFrameCache && (uint)frameNr < _frameCache.size() && _frameCache[frameNr].getPixels()) {
		return &_frameCache[frameNr];
	}

	// seekToFrame() decodes again from the keyframe before the frame, which can
	// be far back: the movies of the conversations have few of them. A frame a
	// little ahead is reached by decoding the ones in between instead, so a
	// frame rate that drops for a moment, e.g. during a fade, doesn't make every
	// later frame slower to get to.
	const int framesAhead = frameNr - _decoder->getCurFrame();
	if (framesAhead > 1 && framesAhead <= kMaxFramesDecodedAhead) {
		while (_decoder->getCurFrame() + 1 < frameNr) {
			_decoder->decodeNextFrame();
		}
	} else if (framesAhead != 1) {
		_decoder->seekToFrame(frameNr);
	}

	const Graphics::Surface *frame = _decoder->decodeNextFrame();

	// The decoder reuses one surface per frame, so cache a copy.
	if (_useFrameCache && frame && (uint)frameNr < _frameCache.size()) {
		_frameCache[frameNr].copyFrom(*frame);
		return &_frameCache[frameNr];
	}

	return frame;
}

// --- Simple frame-range player ------------------------------------------

void MoviePlayer::storeCurrentFrame() {
	_currentSurface = _decoder->decodeNextFrame();
	_currentFrame = _decoder->getCurFrame();
}

void MoviePlayer::goToFrame(int frameNr) {
	if (!_decoder) {
		return;
	}

	if (!_decoder->isPlaying()) {
		_decoder->start();
	}
	_rangePlaying = false;
	_decoder->setReverse(false);

	if (_videoType == kVideoPlaytypeAVF) {
		_decoder->seekToFrame(frameNr);
		storeCurrentFrame();
		return;
	}

	// Nancy32's fidgets set the frame of their movies one frame after the
	// other, and seeking decodes again from the keyframe before the frame.
	// The frame that already shows stays, and one a little ahead is decoded
	// forward to.
	if (frameNr == _currentFrame && _currentSurface) {
		return;
	}

	_currentSurface = decodeNextFrame(frameNr);
	_currentFrame = frameNr;
}

// How long a frame shows, from the length of the movie unless another frame
// rate was set
double MoviePlayer::getFrameMillis() const {
	if (_frameRate > 0.0) {
		return 1000.0 / _frameRate;
	}

	const int frameCount = _decoder->getFrameCount();
	const uint32 durationMs = _decoder->getDuration().msecs();
	return (frameCount > 0 && durationMs > 0) ? (double)durationMs / frameCount : 1000.0 / 15.0;
}

void MoviePlayer::setFrameRate(double framesPerSecond) {
	_frameRate = MAX(framesPerSecond, 0.0);
	if (_decoder) {
		_frameMillis = getFrameMillis();
	}
}

void MoviePlayer::playRange(int first, int last) {
	if (!_decoder) {
		return;
	}

	if (!_decoder->isPlaying()) {
		_decoder->start();
	}
	_step = (last >= first) ? 1 : -1;
	_rangeLast = last;
	_decoder->setReverse(_step < 0);
	_decoder->seekToFrame(first);
	storeCurrentFrame();
	_rangePlaying = (first != last);
	_frameMillis = getFrameMillis();
	_nextFrameTime = g_system->getMillis() + _frameMillis;
	_playedMillis = 0.0;
	_nextPlayedFrame = _frameMillis;
}

// The games only move a movie that is playing to the frame, and it plays on
// from there. Nancy25's fidgets set the frame of a movie that plays every
// frame, and stopping it would end the movie.
bool MoviePlayer::seekInRange(int frameNr) {
	const bool isPlayingForward = _rangePlaying && _step > 0 && frameNr <= _rangeLast;
	const Graphics::Surface *shownSurface = _currentSurface;
	const int shownFrame = _currentFrame;
	goToFrame(frameNr);
	const bool hasChanged = _currentSurface != shownSurface || _currentFrame != shownFrame;
	if (!isPlayingForward) {
		return hasChanged;
	}

	_rangePlaying = true;
	_nextFrameTime = g_system->getMillis() + _frameMillis;
	_playedMillis = 0.0;
	_nextPlayedFrame = _frameMillis;
	return hasChanged;
}

bool MoviePlayer::update() {
	if (!_rangePlaying || !_decoder) {
		return false;
	}

	// Own the frame timing (one frame at a time, never skipping), so playback
	// starts immediately and stays smooth even when the decoder's own timing
	// would stall after a seek. Every frame is due at its own time, so frames
	// that show a little late, as the game only draws 60 times a second, don't
	// hold back the ones after them and leave the movie behind its sound.
	const uint32 now = g_system->getMillis();
	if (now < _nextFrameTime) {
		return false;
	}

	_nextFrameTime += _frameMillis;

	// A movie that is more than a frame late times the frames after it from now
	if (_nextFrameTime < now) {
		_nextFrameTime = now + _frameMillis;
	}

	return showNextFrame();
}

// Every frame is due at its own time from the start. A movie that is late
// decodes a frame it missed without showing it, so it stays in time with its
// sound even when the game draws fewer frames than the movie has. It doesn't
// catch up on more than that at once: when decoding takes longer than the
// frames last, each update would have more of them to decode than the last.
bool MoviePlayer::advance(double elapsedMillis) {
	if (!_rangePlaying || !_decoder) {
		return false;
	}

	_playedMillis += elapsedMillis;

	static const int kMaxFramesPerAdvance = 2;
	int numShown = 0;
	while (numShown < kMaxFramesPerAdvance && _playedMillis >= _nextPlayedFrame && showNextFrame()) {
		_nextPlayedFrame += _frameMillis;
		++numShown;
	}

	return numShown > 0;
}

bool MoviePlayer::showNextFrame() {
	if (_decoder->endOfVideo() ||
			(_step > 0 && _decoder->getCurFrame() >= _rangeLast) ||
			(_step < 0 && _decoder->getCurFrame() <= _rangeLast)) {
		_rangePlaying = false;
		return false;
	}

	storeCurrentFrame();
	return true;
}

void MoviePlayer::drawFrame(Graphics::ManagedSurface &dst, const Common::Point &pos) const {
	if (_currentSurface) {
		dst.blitFrom(*_currentSurface, pos);
	}
}

void MoviePlayer::drawFrame(Graphics::ManagedSurface &dst, const Common::Rect &source, const Common::Point &pos) const {
	if (!_currentSurface) {
		return;
	}

	Common::Rect area = source;
	area.clip(Common::Rect(_currentSurface->w, _currentSurface->h));
	if (!area.isEmpty()) {
		dst.blitFrom(*_currentSurface, area, Common::Point(pos.x + area.left - source.left, pos.y + area.top - source.top));
	}
}

} // End of namespace Nancy
