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
#include "ngi/adv/barmalei/cursor.h"

namespace NGI {

namespace Barmalei {

// the names of the cursor resources of the exes
static const char *const kCursorNames[kCursorCount] = {
	"IDC_POINTER", "IDC_CURSOR_HAND", "IDC_CURSOR_EXCL", "IDC_CURSOR_QST", "IDC_CURSOR_LEFT",
	"IDC_CURSOR_RIGHT", "IDC_CURSOR_LEFT_UP", "IDC_CURSOR_RIGHT_UP", "IDC_CURSOR_LEFT_DOWN",
	"IDC_CURSOR_RIGHT_DOWN", "IDC_CURSOR_UP", "IDC_CURSOR_DOWN", "IDC_CURSOR_TIME"
};

Cursors::Cursors() {
	for (int i = 0; i < kCursorCount; i++)
		_groups[i] = nullptr;
}

Cursors::~Cursors() {
	for (int i = 0; i < kCursorCount; i++)
		delete _groups[i];
}

void Cursors::load(const char *exeName, uint32 wanted) {
	_resources.reset(Common::WinResources::createFromEXE(Common::Path(exeName)));

	if (!_resources) {
		warning("Cursors::load: no resources in %s", exeName);

		return;
	}

	for (int i = 0; i < kCursorCount; i++) {
		_groups[i] = Graphics::WinCursorGroup::createCursorGroup(_resources.get(), Common::WinResourceID(kCursorNames[i]));

		if ((!_groups[i] || _groups[i]->cursors.empty()) && (wanted & (1 << i)))
			warning("Cursors::load: no cursor %s", kCursorNames[i]);
	}

	set(kCursorPointer);
}

void Cursors::set(int kind) {
	if (kind == kCursorNone) {
		_imageHidden = true;
		CursorMan.showMouse(false);

		return;
	}

	if (kind < 0 || kind >= kCursorCount || !_groups[kind] || _groups[kind]->cursors.empty())
		return;

	if (_imageHidden) {
		_imageHidden = false;
		CursorMan.showMouse(true);
	}

	_current = kind;
	CursorMan.replaceCursor(_groups[kind]->cursors[0].cursor);
}

} // End of namespace Barmalei

} // End of namespace NGI
