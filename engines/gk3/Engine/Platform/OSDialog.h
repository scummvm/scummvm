/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Helper for showing common types of OS dialogs.
//
#ifndef GK3_ENGINE_PLATFORM_OSDIALOG_H
#define GK3_ENGINE_PLATFORM_OSDIALOG_H

#include "common/str.h"

namespace GK3 {

enum OSDialogType {
	OSDIALOG_INFO,
	OSDIALOG_WARNING,
	OSDIALOG_ERROR
};

namespace OSDialog {
void Ok(OSDialogType type, const Common::String &message);
void Ok(OSDialogType type, const Common::String &title, const Common::String &message);

bool YesNo(OSDialogType type, const Common::String &message);
bool YesNo(OSDialogType type, const Common::String &title, const Common::String &message);
bool YesNo(OSDialogType type, const Common::String &title, const Common::String &message,
		   const Common::String &leftButtonText, const Common::String &rightButtonText);
} // namespace OSDialog

} // namespace GK3

#endif
