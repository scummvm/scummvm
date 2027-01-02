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

#ifndef SCOOBY_PRESENTATION_FRAME_PRESENTER_H
#define SCOOBY_PRESENTATION_FRAME_PRESENTER_H

#include "common/func.h"
#include "graphics/framelimiter.h"

#include "scooby/common/span_utils.h"
#include "scooby/graphics/indexed_frame.h"
#include "scooby/types.h"
#include "scooby/graphics/tile_scene.h"

namespace Scooby {

class FramePresenter {
public:
	FramePresenter(TileScene &scene, IndexedFrame &frame,
				   Graphics::FrameLimiter &limiter);

	bool fadePaletteOut(const Common::Functor0<void> *beforeRetrace = nullptr);

	// waits frameCounter plus one retraces. Returns false when the host requests
	// shutdown during the wait.
	bool waitForFrames(int frameCounter, const Common::Functor0<void> *beforeRetrace = nullptr);

	// Returns false after the native window receives a close request.
	bool waitForVerticalBlank();

	// Returns false when the host requests
	// shutdown during the fade.
	bool fadePaletteIn(Span<const PaletteColor> targetPalette,
					   const Common::Functor0<void> *beforeRetrace = nullptr);

	void setPresentationSuspended(bool suspended) {
		_presentationSuspended = suspended;
	}

private:
	bool _presentationSuspended = false;
	Graphics::FrameLimiter &_limiter;
	IndexedFrame &_frame;
	TileScene &_scene;
};
} // namespace Scooby

#endif // SCOOBY_PRESENTATION_FRAME_PRESENTER_H
