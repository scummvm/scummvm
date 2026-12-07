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

int MM2Engine::waitMenuKey(bool allowEnter) {
	Common::Event event;

	while (!shouldQuit()) {
		while (g_engine->pollEngineEvent(event)) {
			if (event.type == Common::EVENT_QUIT)
				return 27;
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
				const KeybindingAction action = (KeybindingAction)event.customType;
				const int key = MetaEngine::getActionNativeKey(action);
				if (key && (allowEnter || action != KEYBIND_ENTER))
					return key;
				continue;
			}
			if (event.type == Common::EVENT_KEYUP) {
				if (event.kbd.keycode == Common::KEYCODE_LCTRL ||
						event.kbd.keycode == Common::KEYCODE_RCTRL)
					_menuCtrlDown = false;
				continue;
			}
			if (event.type == Common::EVENT_KEYDOWN) {
				if (event.kbd.keycode == Common::KEYCODE_LCTRL ||
						event.kbd.keycode == Common::KEYCODE_RCTRL) {
					_menuCtrlDown = true;
					continue;
				}
				if ((event.kbd.flags & Common::KBD_CTRL) || _menuCtrlDown) {
					if (event.kbd.keycode >= Common::KEYCODE_a &&
							event.kbd.keycode <= Common::KEYCODE_z)
						return event.kbd.keycode - Common::KEYCODE_a + 1;
					if (event.kbd.ascii >= 1 && event.kbd.ascii <= 26)
						return event.kbd.ascii;
				}
				if (event.kbd.keycode == Common::KEYCODE_RETURN ||
						event.kbd.keycode == Common::KEYCODE_KP_ENTER)
					return allowEnter ? 13 : 0;
				if (event.kbd.keycode == Common::KEYCODE_ESCAPE)
					return 27;
				if (event.kbd.ascii >= 1 && event.kbd.ascii <= 26)
					return event.kbd.ascii;
				if (!event.kbd.ascii)
					continue;
				const int key = event.kbd.ascii;
				return key >= 'a' && key <= 'z' ? key - 0x20 : key;
			}
		}

		g_engine->sleepMillis(10);
	}

	return 27;
}

} // namespace MM2
} // namespace MM
