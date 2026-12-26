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

#ifndef GRAPHICS_FONTS_PFR_H
#define GRAPHICS_FONTS_PFR_H

namespace Common {
class SeekableReadStream;
}

namespace Graphics {

/**
 * Converts the first font of a TrueDoc Portable Font Resource, formats PFR0 and PFR1, to TrueType.
 * The result has the outlines and the bitmaps of the font, and its kerning pairs.
 *
 * @return The TrueType font, to be used with loadTTFFont, or nullptr if the data is broken.
 */
Common::SeekableReadStream *convertPFRToTTF(Common::SeekableReadStream &stream);

} // End of namespace Graphics

#endif
