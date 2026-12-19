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

#ifndef NGI_MCICD_H
#define NGI_MCICD_H

#include "common/scummsys.h"

namespace NGI {

// The games of Magic Dream played their disc through MCI (the device "cddream"). The audio
// is optional here: the tracks are the files track1.* of the audio CD manager, nothing plays
// without them.

/** mciSendString "play cddream from N": the disc starts with a data track, so the MCI track N
 *  is the audio track N - 1 of the files; the track plays once. False when nothing started. */
bool mciCdPlayTrack(int mciTrack);
/** mciSendString "stop cddream" */
void mciCdStop();
/** The status of the device is "playing" */
bool mciCdIsPlaying();
/** The audio CD manager gets its time */
void mciCdUpdate();
/** The volume of the line of the disc, 0 .. 255 (auxSetVolume) */
void mciCdSetVolume(int volume);

} // End of namespace NGI

#endif
