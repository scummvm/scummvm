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
#include "graphics/wincursor.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

// the names of the cursor resources of the exe of 1999 and 2004 (LoadCursor)
static const char *const kCursorNames[Runtime::kCursorCount] = {
	"IDC_POINTER", "IDC_HAND", "IDC_HIT", "IDC_LEFT", "IDC_RIGHT"
};

void Runtime::loadCursors() {
	if (!czechRules())
		return;

	// the re-release of 2004 has the exe under another name
	const char *exe = looseTree() ? "ddrun.exe" : "mdream.exe";

	_exeResources.reset(Common::WinResources::createFromEXE(Common::Path(exe)));

	if (!_exeResources) {
		warning("Runtime::loadCursors: no resources in %s", exe);
		return;
	}

	for (int i = 0; i < kCursorCount; i++) {
		_cursors[i] = Graphics::WinCursorGroup::createCursorGroup(_exeResources.get(), Common::WinResourceID(kCursorNames[i]));

		if (!_cursors[i] || _cursors[i]->cursors.empty())
			warning("Runtime::loadCursors: no cursor %s", kCursorNames[i]);
	}
}

void Runtime::setCursorKind(int kind) {
	if (kind < 0 || kind >= kCursorCount)
		return;

	if (_cursors[kind] && !_cursors[kind]->cursors.empty()) {
		CursorMan.replaceCursor(_cursors[kind]->cursors[0].cursor);
		return;
	}

	// the exe of 1997 uses the arrow of Windows (LoadCursor IDC_ARROW)
	Common::ScopedPtr<Graphics::Cursor> arrow(Graphics::makeDefaultWinCursor());
	CursorMan.replaceCursor(arrow.get());
}

void Runtime::showCursor(bool show) {
	// the exe of 1997 hides it for the intro only, before it is first shown
	if (czechRules() || show)
		CursorMan.showMouse(show);
}

} // End of namespace Mdream

} // End of namespace NGI
