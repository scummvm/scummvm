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
#ifndef NGI_BARMALEI_CURSOR_H
#define NGI_BARMALEI_CURSOR_H

#include "common/ptr.h"
#include "common/formats/winexe.h"

#include "graphics/wincursor.h"

namespace NGI {

namespace Barmalei {

/** The cursors of the exe (LoadCursor of the names IDC_POINTER, IDC_CURSOR_HAND ...) */
enum CursorKind {
	kCursorPointer,
	kCursorHand,
	kCursorExcl,
	kCursorQst,
	kCursorLeft,
	kCursorRight,
	kCursorLeftUp,
	kCursorRightUp,
	kCursorLeftDown,
	kCursorRightDown,
	kCursorUp,
	kCursorDown,
	kCursorTime,
	kCursorCount,
	/** SetCursor (0): no image */
	kCursorNone = -1
};

/** The kinds that bar99.exe has (the bit of a kind in the mask of Cursors::load) */
enum {
	kNbCursors = (1 << kCursorRightDown) * 2 - 1
};

/** The cursor resources of the exe; SetCursor shows one of them */
class Cursors {
public:
	Cursors();
	~Cursors();

	/** The resources are read from the exe, the pointer is the cursor at the start; a kind of the
	    mask that the exe lacks is reported */
	void load(const char *exeName = "bar99.exe", uint32 wanted = kNbCursors);
	/** SetCursor */
	void set(int kind);
	int current() const { return _current; }
	/** GetCursor is null: SetCursor (0) was the last call */
	bool hidden() const { return _imageHidden; }

private:
	Common::ScopedPtr<Common::WinResources> _resources;
	Graphics::WinCursorGroup *_groups[kCursorCount];
	int _current = kCursorPointer;
	/** SetCursor (0) was the last call */
	bool _imageHidden = false;
};

} // End of namespace Barmalei

} // End of namespace NGI

#endif
