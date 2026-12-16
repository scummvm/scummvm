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

#ifndef NGI_FULLPIPE_MOBILE_LANGUAGEFLAGS_H
#define NGI_FULLPIPE_MOBILE_LANGUAGEFLAGS_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"
#include "graphics/managed_surface.h"

namespace NGI {

/** A run of equal ARGB pixels of an embedded flag (languageflagsdata.cpp, made by scripts/ngi_gen_flags.py) */
struct FlagRun {
	uint16 count;
	uint32 argb;
};

const FlagRun *flagRuns(int index, uint &count);

/**
 * The language choice of the main menu (not in the original): the flags of the languages of the data (English, German,
 * Russian) below ACHIEVEMENTS, the white frame marks the language of the game (D6514, D6515).
 */
class LanguageFlags {
public:
	enum { kCount = 3, kWidth = 60, kHeight = 40 };

	LanguageFlags();

	/** The resource locale of a flag: "en", "de", "ru" */
	static const char *locale(int index);

	/** Draws the flags that the data has; the frame is round the one of the language of the game */
	void render(Graphics::ManagedSurface &target, Common::Point scroll) const;
	/** The flag under the point of the scene, -1 for none */
	int hit(float x, float y) const;
	/** The flag with the language of the game: a tap on it does nothing */
	int current() const;

private:
	Common::Rect bounds(int index) const;
	bool available(int index) const;
	const Graphics::ManagedSurface &surface(int index) const;

	mutable Common::Array<Common::SharedPtr<Graphics::ManagedSurface> > _surfaces;
};

} // End of namespace NGI

#endif
