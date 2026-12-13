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

#include "common/str.h"
#include "common/translation.h"
#include "engines/engine.h"
#include "gui/message.h"

#include "ngi/ngi.h"
#include "ngi/guimanager.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/platformservices.h"

namespace NGI {

bool platformQuery(const char *name) {
	warnOnce(Common::String::format("%s: the platform services of the Android application are not ported", name).c_str());
	return false;
}

int platformScreenDpi() {
	warnOnce("PP_GetSystemMetrics(3): the screen DPI of the Android application is not available, 132 is used");
	return 132;
}

void showNotImplemented(const char *feature) {
	warning("STUB: %s is not implemented (platform service of the Android application)", feature);

	{
		PauseToken pause = g_ngi->pauseEngine();
		GUI::MessageDialog dialog(_("Not implemented"));
		dialog.runModal();
	}

	// the dialog loop took the button-up of the tap
	g_ngi->_touchDown = false;
	Scene *scene = g_ngi->getCurrentScene();
	if (scene && scene->_guiManager) {
		scene->_guiManager->unpressAll();
		scene->_guiManager->deselectAll();
	}
}

} // End of namespace NGI
