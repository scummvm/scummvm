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
#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/newbarmalei/cursor.h"

namespace NGI {

namespace Newbarmalei {

// the names of the cursor resources of bar99.exe
static const char *const kCursorNames[kCursorCount] = {
	"IDC_POINTER", "IDC_CURSOR_HAND", "IDC_CURSOR_EXCL", "IDC_CURSOR_QST", "IDC_CURSOR_LEFT",
	"IDC_CURSOR_RIGHT", "IDC_CURSOR_LEFT_UP", "IDC_CURSOR_RIGHT_UP", "IDC_CURSOR_LEFT_DOWN",
	"IDC_CURSOR_RIGHT_DOWN"
};

Cursors::Cursors() {
	for (int i = 0; i < kCursorCount; i++)
		_groups[i] = nullptr;
}

Cursors::~Cursors() {
	for (int i = 0; i < kCursorCount; i++)
		delete _groups[i];
}

void Cursors::load() {
	_resources.reset(Common::WinResources::createFromEXE(Common::Path("bar99.exe")));

	if (!_resources) {
		warning("Cursors::load: no resources in bar99.exe");

		return;
	}

	for (int i = 0; i < kCursorCount; i++) {
		_groups[i] = Graphics::WinCursorGroup::createCursorGroup(_resources.get(), Common::WinResourceID(kCursorNames[i]));

		if (!_groups[i] || _groups[i]->cursors.empty())
			warning("Cursors::load: no cursor %s", kCursorNames[i]);
	}

	set(kCursorPointer);
}

void Cursors::set(int kind) {
	if (kind < 0 || kind >= kCursorCount || !_groups[kind] || _groups[kind]->cursors.empty())
		return;

	_current = kind;
	CursorMan.replaceCursor(_groups[kind]->cursors[0].cursor);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
