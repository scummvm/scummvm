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


#ifndef NGI_ANIGAMES_PALETTES_H
#define NGI_ANIGAMES_PALETTES_H

#include "common/archive.h"
#include "common/hashmap.h"
#include "common/ptr.h"

namespace NGI {

namespace AniGames {

/** The palette of an animation: 256 BGRX entries of its .col file and the RGB565 table of them */
struct Palette {
	byte _colors[1024];
	uint32 _table[256];

	/** Palette_ctorFromName (1002C190), Palette_convert (1002C310) */
	void convert();
	static uint32 convertEntry(const byte *bgrx);
};

/** The palettes of the animations by the id of the animation (AniObject_loadPalette 1002F500) */
class Palettes {
public:
	/** The file name of the .col file of the animation (file_makeAniPaletteName 10031B40) */
	static Common::String fileName(int aniId);
	/** The palette is read from the library of the scene; false when the library has none */
	bool load(Common::Archive *library, int aniId);
	const Palette *find(int aniId) const;
	uint count() const { return _byAni.size(); }

private:
	Common::HashMap<int, Common::SharedPtr<Palette> > _byAni;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
