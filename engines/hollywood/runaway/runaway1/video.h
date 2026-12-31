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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_VIDEO_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_VIDEO_H

#include "common/array.h"
#include "hollywood/resource.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/video.h"

namespace Hollywood {

class RunawayVideo : public RunawayVideoClip {
public:
	enum FrameStatus { kFrameError, kFramePending, kFrameReady };
	static bool usesGogLayout();
	// A zero budget checks readiness without decoding; prefetch keeps the displayed frame.
	FrameStatus prepareFrame(uint frame, uint maxFrames);
	FrameStatus prefetchFrame(uint frame, uint maxFrames);
};

// The CD stores patch/mouth pairs; GOG stores the same poses as Bink frames.
class RunawayFilmPortrait {
public:
	bool load(char chapter, uint movie);
	void close();
	RunawayVideo::FrameStatus prepare(uint portrait, uint maxFrames);
	bool draw(Graphics::ManagedSurface &surface, const Common::Rect &destination, uint portrait, uint mouth);

private:
	RunawayVideo _video;
	ChunkArchive _archive;
	RunawayAnimation _mouth;
	Graphics::ManagedSurface _portrait, _talking;
	struct Portrait {
		uint firstFrame = 0;
		Common::Rect bounds;
		Common::Array<Graphics::ManagedSurface> faces;
	};
	Common::Array<Portrait> _portraits;
	bool _loaded = false;
	int _loadedPortrait = -1;
	uint _preparedFrames = 0;
	char _chapter = 'B';
	uint _movie = 0;
};

} // namespace Hollywood

#endif
