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

#ifndef HOLLYWOOD_RUNAWAY_VIDEO_H
#define HOLLYWOOD_RUNAWAY_VIDEO_H

#include "common/array.h"
#include "common/ptr.h"
#include "graphics/managed_surface.h"
#include "video/video_decoder.h"

namespace Common {
class SeekableReadStream;
}

namespace Hollywood {

bool restoreRunawayBinkHeader(Common::SeekableReadStream &codebook, const char *name, byte *header, bool checkReplacement = true);

// Silent movie clips are advanced by the engine clock so menu pauses also
// freeze frame callbacks and the separately stored room sound effects.
class RunawayVideoClip {
public:
	bool load(const char *name);
	void close();
	bool decodeToFrame(uint frame);
	bool seekToFrame(uint frame);
	bool isBink() const;
	void cacheFrames(uint first, uint last);
	uint width() const { return _frame ? _frame->w : 0; }
	uint height() const { return _frame ? _frame->h : 0; }
	uint frameCount() const { return _decoder ? _decoder->getFrameCount() : 0; }
	uint frameAtTime(uint32 milliseconds) const;
	void draw(Graphics::ManagedSurface &surface, const Common::Rect &destination) const;
	void drawRegion(Graphics::ManagedSurface &surface, const Common::Rect &source, const Common::Rect &destination) const;

protected:
	bool useCachedFrame(uint frame);
	bool decodeFrames(uint frame);

	Common::Array<byte> _data;
	Common::ScopedPtr<Video::VideoDecoder> _decoder;
	const Graphics::Surface *_frame = nullptr;
	const Graphics::Surface *_decodedFrame = nullptr;
	Graphics::ManagedSurface _heldFrame;

private:
	struct CachedFrame {
		bool enabled = false;
		Graphics::ManagedSurface surface;
	};
	Common::Array<CachedFrame> _cachedFrames;
	uint32 _cacheBytes = 0;
};

} // End of namespace Hollywood

#endif
