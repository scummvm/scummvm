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

#ifndef IMAGE_CODECS_MPEG4DATA_H
#define IMAGE_CODECS_MPEG4DATA_H

#include "common/scummsys.h"

namespace Image {
namespace MPEG4Data {

extern const uint16 kInterVLC[103][2];
extern const int8 kInterLevel[102];
extern const int8 kInterRun[102];
extern const uint16 kIntraVLC[103][2];
extern const int8 kIntraLevel[102];
extern const int8 kIntraRun[102];
extern const uint8 kZigZagDirect[64];
extern const uint8 kAlternateHorizontalScan[64];
extern const uint8 kAlternateVerticalScan[64];

} // End of namespace MPEG4Data
} // End of namespace Image

#endif
