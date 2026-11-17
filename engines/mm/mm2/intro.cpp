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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

void MM2Engine::drawMasterTitle(const Formats::ImageResource &master, bool animate) {
	static const byte drawOrder[] = {
		14, 0, 1, 0, 2, 5, 1, 3, 6, 0, 5, 1, 7, 0, 1, 0, 2, 8, 1, 7, 0,
		3, 1, 0, 9, 1, 7, 0, 2, 1, 0, 3, 10, 1, 11, 0, 7, 1, 0, 2, 12,
		1, 0, 3, 13, 1, 4
	};
	static const uint16 xByImage[] = {
		160, 160, 16, 16, 160, 256, 256, 232, 240, 240, 232, 232, 96, 96, 0
	};
	static const uint16 yByImage[] = {
		161, 161, 126, 126, 154, 74, 74, 62, 113, 61, 125, 125, 95, 95, 0
	};

	for (uint i = 0; i < ARRAYSIZE(drawOrder) && !shouldQuit(); ++i) {
		const uint imageIndex = drawOrder[i];
		const Formats::ImageFrame *frame = master.find(imageIndex);
		if (frame)
			drawSurface(frame->_surface, xByImage[imageIndex], yByImage[imageIndex],
				imageIndex == 14 ? nullptr : &frame->_mask, animate);

		if (!animate)
			continue;
		if (i == 0) {
			if (_sound)
				_sound->playTimerDriverMelody("timer.drv");
			g_engine->updateScreen();
		} else if (!delayTimerTicks((0x46 * 2 + 1) * 5)) {
			break;
		}
	}

	if (!animate)
		g_engine->updateScreen();
}

void MM2Engine::showIntro() {
	Formats::ImageResource nwcp;
	if (nwcp.loadFile(getImageResourceName("nwcp"))) {
		const Formats::ImageFrame *frame = nwcp.find(0);
		if (frame)
			drawSurface(frame->_surface, 0, 0x3c);
	}

	Formats::ImageResource master;
	const bool hasMaster = master.loadFile(getImageResourceName("master"));
	const uint32 endTime = g_system->getMillis() + timerTicksToMillis(500);
	while (!shouldQuit() && g_system->getMillis() < endTime)
		g_engine->sleepMillis(1);
	bool skipTitle = false;
	Common::Event event;
	while (g_engine->pollEngineEvent(event)) {
		if (event.type == Common::EVENT_QUIT)
			return;
		if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
			skipTitle = true;
			break;
		}
	}
	if (hasMaster && !skipTitle && !shouldQuit()) {
		drawMasterTitle(master, true);
		if (_sound)
			_sound->stop();
	}
}

} // namespace MM2
} // namespace MM
