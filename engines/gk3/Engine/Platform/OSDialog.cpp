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

#include "gk3/Engine/Platform/OSDialog.h"

#include "common/translation.h"
#include "common/ustr.h"
#include "gui/message.h"

#include "gk3/Engine/Util/Log.h"

namespace GK3 {

// NOTE: under ScummVM, OS dialogs are ScummVM GUI message dialogs. They have no title, so the title is prepended to the message.

namespace {
Common::U32String ToDialogText(const Common::String &title, const Common::String &message) {
	Common::String text = title.empty() ? message : title + "\n\n" + message;
	return Common::U32String(text.c_str(), Common::kUtf8);
}

bool RunYesNo(const Common::String &title, const Common::String &message, const Common::U32String &leftButtonText, const Common::U32String &rightButtonText) {
	GUI::MessageDialog dialog(ToDialogText(title, message), leftButtonText, rightButtonText);
	return dialog.runModal() == GUI::kMessageOK;
}
} // namespace

void OSDialog::Ok(OSDialogType type, const Common::String &message) {
	Ok(type, "", message);
}

void OSDialog::Ok(OSDialogType type, const Common::String &title, const Common::String &message) {
	Logf("%s", message.c_str());
	GUI::MessageDialog dialog(ToDialogText(title, message));
	dialog.runModal();
}

bool OSDialog::YesNo(OSDialogType type, const Common::String &message) {
	return YesNo(type, "", message);
}

bool OSDialog::YesNo(OSDialogType type, const Common::String &title, const Common::String &message) {
	return RunYesNo(title, message, _("Yes"), _("No"));
}

bool OSDialog::YesNo(OSDialogType type, const Common::String &title, const Common::String &message,
					 const Common::String &leftButtonText, const Common::String &rightButtonText) {
	return RunYesNo(title, message, Common::U32String(leftButtonText.c_str(), Common::kUtf8), Common::U32String(rightButtonText.c_str(), Common::kUtf8));
}

} // namespace GK3
