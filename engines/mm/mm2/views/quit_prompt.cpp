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

#include "mm/mm2/data/resident.h"
#include "common/system.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/quit_prompt.h"

namespace MM {
namespace MM2 {
namespace Views {

bool QuitPrompt::msgFocus(const Graphics::Views::FocusMessage &msg) {
	g_engine->drawElements();
	_nextPoll = g_system->getMillis();
	return tick();
}

void QuitPrompt::draw() {
	ScriptServices &service = scripts();
	g_engine->getScreen()->selectPage(0);
	service.drawEscapePrompt();
	service.drawCenteredMessage("Quit to DOS without game save (y/n)?");
}

bool QuitPrompt::tick() {
	byte *resident = g_engine->playResidentState().data();
	ScriptServices &service = scripts();
	for (;;) {
		uint16 key;
		if (!pollCursorKey(_nextPoll, key))
			error("MM2: Could not update the quit prompt cursor");
		if (!key)
			return true;
		byte answer = byte(key);
		if (answer != 0x1b && (answer < 'N' || answer > 'y'))
			continue;
		if (resident[Data::kCharacterClassification + answer] & 2)
			answer -= 0x20;
		if (answer == 'Y') {
			g_engine->quitGame();
			return true;
		}
		if (answer == 'N' || answer == 0x1b) {
			service.drawPlayStatusSeparator();
			g_engine->panels().drawPlayStatusBar();
			resident[Data::kStatusMessageVisible] = 0;
			returnToPlay();
			return true;
		}
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
