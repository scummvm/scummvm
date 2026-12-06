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

#ifndef NGI_FRAMETIMES_H
#define NGI_FRAMETIMES_H

#include "common/scummsys.h"

namespace NGI {

// --debugflags=frametimes: time of every pass of the main loop and its parts
enum FramePart {
	kFramePartEvents,
	kFramePartUpdate,
	kFramePartDraw,
	kFramePartPresent,
	kFramePartSleep,
	kFrameParts
};

extern bool g_frameTimesOn;

void frameTimesStart();
void frameTimesBeginImpl();
void frameTimesMarkImpl(FramePart part);
void frameTimesUpdatedImpl();
void frameTimesEndImpl();

inline void frameTimesBegin() {
	if (g_frameTimesOn)
		frameTimesBeginImpl();
}

inline void frameTimesMark(FramePart part) {
	if (g_frameTimesOn)
		frameTimesMarkImpl(part);
}

/** a game update ran in this pass of the loop */
inline void frameTimesUpdated() {
	if (g_frameTimesOn)
		frameTimesUpdatedImpl();
}

/** after the loop: writes the frame lines and the summary */
inline void frameTimesEnd() {
	if (g_frameTimesOn)
		frameTimesEndImpl();
}

} // End of namespace NGI

#endif
