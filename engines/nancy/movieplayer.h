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

#ifndef NANCY_MOVIEPLAYER_H
#define NANCY_MOVIEPLAYER_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/path.h"
#include "common/rational.h"
#include "common/rect.h"

#include "audio/timestamp.h"

#include "graphics/managed_surface.h"

#include "engines/nancy/commontypes.h"

namespace Graphics {
struct Surface;
}

namespace Video {
class VideoDecoder;
}

namespace Nancy {

class DeferredLoader;

// The single low-level interface to the AVF/Bink video decoders. Every consumer
// (PlaySecondaryMovie, PlaySecondaryVideo, Conversation, Viewport, Map,
// BoardGamePuzzle, ...) owns one of these instead of a raw Video::VideoDecoder,
// so the AVF-vs-Bink specifics (decoder creation, .avf/.bik file selection, and
// the AVF-only behaviour of decodeFrame/addFrameTime/endOfVideo) live in one
// place. All other methods forward 1:1 to the underlying decoder, so playback
// behaviour is unchanged; higher-level playback/timing logic stays per consumer.
class MoviePlayer {
public:
	MoviePlayer();
	~MoviePlayer();

	// Load <name> + ".avf"/".bik" and create the matching decoder. videoPlaytype
	// picks the container, falling back to the other one if its file is missing.
	// bidirectionalCache enables fast bidirectional scrubbing; pass it only for
	// scrubbed panorama scenes. screenFormat decodes Bink frames in the screen
	// format instead of the input format; only for opaque videos, since the
	// transparent color is defined in the input format.
	bool loadFile(const Common::Path &name, byte videoPlaytype = kVideoPlaytypeAuto, bool bidirectionalCache = false, bool screenFormat = false);
	// Turns on that cache for a movie that is already loaded
	void enableFrameCache();
	bool isVideoLoaded() const;
	void close();
	Video::VideoDecoder *getDecoder() { return _decoder.get(); }

	// Playback control - forwarded to the decoder.
	void start();
	void stop();
	void pauseVideo(bool pause);
	bool isPlaying() const;
	bool needsUpdate() const;
	bool endOfVideo() const;	// AVF uses AVFDecoder::atEnd()

	void seekToFrame(uint frame);
	void seek(const Audio::Timestamp &time);
	void rewind();
	void setRate(const Common::Rational &rate);
	Common::Rational getRate() const;
	void setReverse(bool reverse);

	int getCurFrame() const;
	int getFrameCount() const;
	Audio::Timestamp getDuration() const;
	uint16 getWidth() const;
	uint16 getHeight() const;
	void addFrameTime(uint16 timeToAdd);	// AVF only, no-op otherwise

	// Nancy30: a .bk2 movie ends with the rect it is shown at when the script
	// gives none, after the Bink data
	bool hasEmbeddedDest() const { return _hasEmbeddedDest; }
	const Common::Rect &getEmbeddedDest() const { return _embeddedDest; }

	// Sets the volume of the movie's audio track, as a percentage (0 - 100).
	void setVolume(byte percent);

	// Loaded movies are registered under their filename, so SetMovieVolume
	// (Nancy14 AR 150) can address one that is already playing by name.
	static MoviePlayer *findLoadedMovie(const Common::Path &name);

	// Decode a frame: frameNr < 0 returns the next frame; otherwise that
	// specific frame via the format-appropriate cached path (AVF decodeFrame;
	// Bink decodes forward when possible and caches frames, see _frameCache).
	const Graphics::Surface *decodeNextFrame(int frameNr = -1);

	// --- Optional simple frame-range player, built on the above. Handy for
	// consumers (e.g. BoardGamePuzzle) that just want to show a still frame or
	// play [first, last] over time. Uses its own, no-skip timing so it starts
	// immediately and stays smooth, and decodes into an internal surface.
	void goToFrame(int frameNr);				// show a single still frame
	void playRange(int first, int last);		// begin timed playback (reverse if last < first)
	// A range that plays forward goes on from the frame. True if the shown
	// frame changed.
	bool seekInRange(int frameNr);
	bool update();								// advance; true if the shown frame changed
	// Advances by the time that went by in the game, which stops while the
	// movie isn't run. A movie that falls behind skips frames to catch up.
	bool advance(double elapsedMillis);
	// The frames per second the frame-range player plays at, instead of the
	// movie's own; 0 for the movie's own
	void setFrameRate(double framesPerSecond);
	bool isRangePlaying() const { return _rangePlaying; }
	int getCurrentFrame() const { return getCurFrame(); }
	double getFrameMillis() const;	// how long a frame of the range player lasts
	void drawFrame(Graphics::ManagedSurface &dst, const Common::Point &pos) const;
	void drawFrame(Graphics::ManagedSurface &dst, const Common::Rect &source, const Common::Point &pos) const;	// a part of it

private:
	friend class BinkCacheLoader;

	// How far ahead decodeNextFrame() decodes to a frame instead of seeking: a
	// second of a 15 frames per second movie
	static const int kMaxFramesDecodedAhead = 15;

	static byte resolvePlaytype(byte videoPlaytype);	// resolves kVideoPlaytypeAuto

	void storeCurrentFrame();
	void freeFrameCache();
	void unregisterMovie();
	bool fillNextCacheFrame();	// decode one uncached frame; true when the cache is full

	Common::ScopedPtr<Video::VideoDecoder> _decoder;
	byte _videoType = kVideoPlaytypeAVF;
	bool _hasEmbeddedDest = false;
	Common::Rect _embeddedDest;

	// Name this movie was loaded with; used by findLoadedMovie().
	Common::Path _loadedName;

	// Decoded-frame cache for the Bink path (AVF caches internally). Bink seeking
	// re-decodes from the previous keyframe, so caching keeps panorama scrubbing
	// fast. Enabled when loadFile() is asked for a bidirectional cache, or by
	// enableFrameCache(); the whole cache is then filled forward (the fast
	// direction) in spare time by a deferred loader, so even the first turn is
	// smooth.
	bool _useFrameCache = false;
	Common::Array<Graphics::Surface> _frameCache;
	Common::SharedPtr<DeferredLoader> _cacheLoader;
	uint _cacheFillNext = 0;

	bool showNextFrame();

	// Simple frame-range player state. _currentSurface points at the decoder's
	// last-decoded frame (owned by it, valid until the next decode).
	const Graphics::Surface *_currentSurface = nullptr;
	int _currentFrame = -1;	// the frame it shows
	int _rangeLast = 0;
	int _step = 1;
	bool _rangePlaying = false;
	double _nextFrameTime = 0.0;	// when the next frame is due, in milliseconds
	double _playedMillis = 0.0;		// how long advance() has played the range
	double _nextPlayedFrame = 0.0;	// when advance() shows the next frame
	double _frameMillis = 1000.0 / 15.0;
	double _frameRate = 0.0;
};

} // End of namespace Nancy

#endif // NANCY_MOVIEPLAYER_H
