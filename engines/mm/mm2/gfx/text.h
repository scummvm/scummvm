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

/**
 * Character codes used to draw the edges and corners of text windows.
 */
enum BorderGlyph {
	kBorderTop = 0x0e,         ///< Horizontal edge above the contents.
	kBorderBottom = 0x0f,      ///< Horizontal edge below the contents.
	kBorderTopLeft = 0x10,     ///< Join the top and left edges.
	kBorderTopRight = 0x11,    ///< Join the top and right edges.
	kBorderBottomLeft = 0x12,  ///< Join the bottom and left edges.
	kBorderBottomRight = 0x13, ///< Join the bottom and right edges.
	kBorderLeft = 0x14,        ///< Vertical edge before each text row.
	kBorderRight = 0x15        ///< Vertical edge after each text row.
};

constexpr uint kTextCellWidth = 8;  ///< Horizontal advance of a text cell in pixels.
constexpr uint kTextCellHeight = 8; ///< Height of a text row in pixels.

/**
 * Format an unsigned value with the game's decimal divisor table. Left-pad to the requested
 * minimum width, capped at 24.
 */
Common::String formatNativeDecimal(uint32 value, int minimumWidth = 1, char padding = ' ');

/**
 * Build a one-character string directly from a font glyph code.
 */
Common::String glyphString(byte glyph);

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
