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
 */


#ifndef DIRECTOR_ALERT_H
#define DIRECTOR_ALERT_H

#include "common/rect.h"
#include "common/str-array.h"
#include "common/ustr.h"

namespace Director {

// Shows an alert like the one of the original and waits until it is closed
void showAlert(const Common::U32String &text);

enum ListMode {
	kListSingle,
	kListDisjoint,		// Shift and Command select further items
	kListContiguous		// Shift selects all between two items
};

// Shows a list of items in a dialog with this place of its content, and returns the selected ones, none after Cancel
Common::Array<int> showListDialog(const Common::Point &pos, const Common::String &okTitle, const Common::String &cancelTitle, const Common::StringArray &items, ListMode mode);

} // End of namespace Director

#endif
