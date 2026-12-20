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

#include "gui/message.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room kScene2990 = {kEnd, 1280, 720, 6, "RESOURCE.B99", 0, 1, 0};

void RunawayEngine::drawEnd() {
	for (int i = 1; i <= 3; ++i)
		drawAnimation(i + 2, _spot == i);
}

void RunawayEngine::endAction(byte spot) {
	if (spot == 3) {
		_done = true;
	} else if (spot == 1 || spot == 2) {
		const char *url = spot == 1 ? "https://www.runaway-thegame.com/" : "https://www.pendulostudios.com/";
		GUI::MessageDialogWithURL dialog(Common::String(url), url);
		dialog.runModal();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
