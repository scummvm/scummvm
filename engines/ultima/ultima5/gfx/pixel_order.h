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

#ifndef ULTIMA5_GFX_PIXEL_ORDER_H
#define ULTIMA5_GFX_PIXEL_ORDER_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Ultima {
namespace Ultima5 {
namespace Gfx {

/**
 * Gives the pixels of a picture in a shuffled order, which is how the game brings a picture in or takes it away
 * a scatter of pixels at a time. A shift register goes through all the numbers but nought, and those that are in the
 * picture are the pixels
 * @param order		What the order is put in
 * @param total		How many pixels there are
 */
extern void shuffledPixelOrder(Common::Array<uint32> &order, int total);

} // namespace Gfx
} // namespace Ultima5
} // namespace Ultima

#endif
