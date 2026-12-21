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


#include "common/stream.h"

#include "ngi/adv/anigames/palettes.h"

namespace NGI {

namespace AniGames {

// Palette_ctorFromName (1002C190): blue, green and red to the 565 word
uint32 Palette::convertEntry(const byte *bgrx) {
	return (bgrx[0] >> 3) | ((bgrx[1] & 0xFC) << 3) | ((bgrx[2] & 0xF8) << 8);
}

void Palette::convert() {
	for (int i = 0; i < 256; i++)
		_table[i] = convertEntry(_colors + 4 * i);
}

// file_makeAniPaletteName (10031B40): "%4d%4d.col" of the id and 0, the blanks are zeros
Common::String Palettes::fileName(int aniId) {
	return Common::String::format("%04d0000.col", aniId);
}

// AniObject_loadPalette (1002F500)
bool Palettes::load(Common::Archive *library, int aniId) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(library->createReadStreamForMember(Common::Path(fileName(aniId))));

	if (!stream)
		return false;

	Common::SharedPtr<Palette> palette(new Palette());

	memset(palette->_colors, 0, sizeof(palette->_colors));
	stream->read(palette->_colors, sizeof(palette->_colors));
	palette->convert();
	_byAni[aniId] = palette;

	return true;
}

const Palette *Palettes::find(int aniId) const {
	Common::HashMap<int, Common::SharedPtr<Palette> >::const_iterator it = _byAni.find(aniId);

	return it == _byAni.end() ? nullptr : it->_value.get();
}

} // End of namespace AniGames

} // End of namespace NGI
