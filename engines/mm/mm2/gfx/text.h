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

#ifndef MM_MM2_GFX_TEXT_H
#define MM_MM2_GFX_TEXT_H

#include "common/str.h"

namespace MM {
namespace MM2 {
namespace Gfx {

enum BorderGlyph {
	kBorderTop = 0x0e,
	kBorderBottom = 0x0f,
	kBorderTopLeft = 0x10,
	kBorderTopRight = 0x11,
	kBorderBottomLeft = 0x12,
	kBorderBottomRight = 0x13,
	kBorderLeft = 0x14,
	kBorderRight = 0x15
};

constexpr uint kTextCellWidth = 8;
constexpr uint kTextCellHeight = 8;

Common::String formatNativeDecimal(uint32 value, int minimumWidth = 1, char padding = ' ');

Common::String glyphString(byte glyph);

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
