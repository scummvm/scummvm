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

#include "common/endian.h"
#include "common/system.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/quit_prompt.h"

namespace MM {
namespace MM2 {
namespace Views {

void QuitPrompt::open() {
	addView();
	ScriptServices &service = scripts();
	service.selectDisplayPage(0);
	service.drawTrainingEscape();
	service.drawCenteredMessage(reinterpret_cast<const char *>(g_engine->playResidentState().data() + 0x14f1));
	_nextPoll = g_system->getMillis();
	tick();
}

bool QuitPrompt::tick() {
	const uint32 now = g_system->getMillis();
	if (int32(now - _nextPoll) < 0)
		return true;

	byte *resident = g_engine->playResidentState().data();
	ScriptServices &service = scripts();
	uint16 flags = 0; // Animated input overwrites the cursor cell without advancing it.
	ScriptServices::WindowInput input(service, flags, service.centeredWindow, service.textColor, 0);
	for (;;) {
		const uint16 key = pollKey();
		if (!key) {
			uint16 frame = READ_LE_UINT16(resident + 0x512);
			if (!drawInputCursorFrame(frame, input))
				error("MM2: Could not draw the quit prompt cursor");
			WRITE_LE_UINT16(resident + 0x512, frame);
			_nextPoll += timerTicksToMillis(50);
			// Do not replay missed cursor frames after a long pause.
			if (int32(now - _nextPoll) >= 0)
				_nextPoll = now + timerTicksToMillis(50);
			return true;
		}
		if (!input.writeCharacter(' '))
			error("MM2: Could not erase the quit prompt cursor");
		if (key == 0x1b)
			input.mixEscapeTime();
		byte answer = byte(key);
		if (answer != 0x1b && (answer < 'N' || answer > 'y'))
			continue;
		if (resident[0x482b + answer] & 2)
			answer -= 0x20;
		if (answer == 'Y') {
			g_engine->quitGame();
			return true;
		}
		if (answer == 'N' || answer == 0x1b) {
			service.drawPlayStatusSeparator();
			g_engine->panels().drawPlayStatusBar();
			resident[0x39a] = 0;
			returnToPlay();
			return true;
		}
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
