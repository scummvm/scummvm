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
#include "mm/mm2/views/play/play_services.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

static uint16 translatePlayKey(const Common::Event &event) {
	if (event.type != Common::EVENT_KEYDOWN || (event.kbd.flags & Common::KBD_ALT))
		return 0;
	const bool modified = (event.kbd.flags & (Common::KBD_SHIFT | Common::KBD_CTRL)) != 0;
	switch (event.kbd.keycode) {
	case Common::KEYCODE_LEFT: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xf0;
	case Common::KEYCODE_RIGHT: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xf1;
	case Common::KEYCODE_UP: return 0xf2;
	case Common::KEYCODE_DOWN: return 0xf3;
	case Common::KEYCODE_HOME: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xdc;
	case Common::KEYCODE_PAGEUP: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xde;
	case Common::KEYCODE_END: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xdd;
	case Common::KEYCODE_PAGEDOWN: return event.kbd.flags & Common::KBD_CTRL ? 0 : 0xdf;
	case Common::KEYCODE_INSERT: return 0xe0;
	case Common::KEYCODE_DELETE: return 0xe1;
	default: break;
	}
	if (event.kbd.keycode >= Common::KEYCODE_F1 && event.kbd.keycode <= Common::KEYCODE_F10)
		return modified ? 0 : 0xc9 + event.kbd.keycode - Common::KEYCODE_F1;
	if ((event.kbd.flags & Common::KBD_CTRL) && event.kbd.keycode >= Common::KEYCODE_a &&
			event.kbd.keycode <= Common::KEYCODE_z)
		return event.kbd.keycode - Common::KEYCODE_a + 1;
	return event.kbd.ascii > 0 && event.kbd.ascii <= 0xff ? event.kbd.ascii : 0;
}

bool MM2Engine::isPlayKeyPending() {
	for (const Common::Event &event : _playBufferedEvents) {
		if (translatePlayKey(event))
			return true;
	}
	Common::Event event;
	_peekingInput = true;
	while (g_engine->pollEngineEvent(event)) {
		_playBufferedEvents.push_back(event);
		if (event.type == Common::EVENT_QUIT || translatePlayKey(event)) {
			_peekingInput = false;
			return event.type != Common::EVENT_QUIT;
		}
	}
	_peekingInput = false;
	return false;
}

void MM2Engine::playPlaySoundEffect(int16 effect) {
	class Services : public Formats::SoundEffectServices {
		MM2Engine &_engine;
	public:
		explicit Services(MM2Engine &engine) : _engine(engine) {}
		void playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) override {
			if (!_engine._sound->playEffectToneAndWait(frequency, ticks, enabled))
				error("MM2: Could not play a sound effect");
		}
		bool isKeyPending() override { return _engine.isPlayKeyPending(); }
		byte getDisplayMode() override { return _engine._playResidentState[0x3ce]; }
		void consumeKey() override { _engine.pollPlayKeyboard(); }
	} services(*this);

	if (!Formats::playSoundEffect(effect, _playResidentState[0x3d0], _playResidentState[0x3d1], services))
		error("MM2: Invalid sound effect %d", effect);
}

uint16 MM2Engine::pollPlayKeyboard() {
	Common::Event event;
	for (;;) {
		if (!_playBufferedEvents.empty()) {
			event = _playBufferedEvents[0];
			_playBufferedEvents.remove_at(0);
			noteInputConsumed(event);
		} else if (!g_engine->pollEngineEvent(event)) {
			return 0;
		}
		if (event.type == Common::EVENT_QUIT)
			return 0;
		const uint16 key = translatePlayKey(event);
		if (key)
			return key;
	}
}

uint16 MM2Engine::getKeyInRangeOrEscape(byte first, byte last) {
	for (;;) {
		const uint16 key = pollPlayKeyboard();
		if (shouldQuit())
			return 0x1b;
		const byte value = byte(key);
		if (value == 0x1b || (value >= first && value <= last))
			return value;
		if (!key)
			g_engine->sleepMillis(1);
	}
}

uint16 MM2Engine::waitPlayKeyboard(uint16 count) {
	uint16 remaining = count * 2;
	do {
		const uint16 key = pollPlayKeyboard();
		if (key || shouldQuit() || !_pendingSaveState.empty())
			return key;
		waitTimerTicks(5);
	} while (remaining-- != 0);
	return 0;
}

uint16 MM2Engine::readKeyWithAnimation() {
	Gfx::Windows &w = windows();
	const uint16 savedAdvance = w.cursorAdvance();
	w.setCursorAdvance(0);
	uint16 key;
	for (;;) {
		key = pollPlayKeyboard();
		if (key || shouldQuit())
			break;
		const uint16 frame = READ_LE_UINT16(&_playResidentState[0x512]);
		WRITE_LE_UINT16(&_playResidentState[0x512], uint16(frame + 1));
		w.writeCharacter(_playResidentState[uint16(0x50a + frame)]);
		if (READ_LE_UINT16(&_playResidentState[0x512]) == 8)
			WRITE_LE_UINT16(&_playResidentState[0x512], 0);
		g_engine->updateScreen();
		waitTimerTicks(0x32);
	}
	w.writeCharacter(' ');
	w.setCursorAdvance(savedAdvance);
	g_engine->updateScreen();
	if (key == 0x1b) {
		_residentSeed = READ_LE_UINT16(&_playResidentState[0x4a14]);
		mixResidentSeedWithClock();
		WRITE_LE_UINT16(&_playResidentState[0x4a14], _residentSeed);
	}
	return key;
}

byte MM2Engine::readKeyInRangeOrEscape(byte first, byte last) {
	for (;;) {
		const byte key = byte(readKeyWithAnimation());
		if (key == 0x1b || shouldQuit())
			return 0x1b;
		if (key >= first && key <= last)
			return key;
	}
}

void MM2Engine::handleTwoSlotPrompt(byte lastSlotKey, byte initialSlot, byte &firstSlot, byte &secondSlot) {
	byte *state = _playResidentState.data();
	const uint16 firstPrompt = READ_LE_UINT16(state + 0x2ad4), secondPrompt = READ_LE_UINT16(state + 0x2ad6);
	state[uint16(firstPrompt + 0x0e)] = lastSlotKey;
	state[uint16(secondPrompt + 10)] = lastSlotKey;
	setActiveDisplayPage(0);
	Gfx::Windows &w = windows();
	const uint16 window = w.createTextWindow(9, 8, 0x1e, 0x0d);
	w.textWindow(window).restoreMode = 1;
	w.textWindow(window).background = state[0x342];
	w.activateTextWindow(window);
	w.setTextWindowCachedFile(0);
	w.setTextColor(state[0x345]);
	w.drawStandardDialogBorder();
	w.setTextCursor(2, 1);
	w.writeWrappedString(reinterpret_cast<const char *>(state + firstPrompt));
	w.setTextCursor(6, 2);
	w.writeWrappedString(reinterpret_cast<const char *>(state + secondPrompt));
	w.setTextCursor(2, 4);
	w.writeWrappedString(reinterpret_cast<const char *>(state + READ_LE_UINT16(state + 0x4a0)));
	w.setTextCursor(0x13, 1);
	g_engine->updateScreen();
	byte second = 0x1b;
	byte first = initialSlot == 0xff ? readKeyInRangeOrEscape('1', lastSlotKey) : byte(initialSlot + '1');
	if (first != 0x1b) {
		w.writeCharacter(first);
		w.setTextCursor(0x13, 2);
		second = readKeyInRangeOrEscape('1', lastSlotKey);
		if (second != 0x1b) {
			w.writeCharacter(second);
			first -= '1';
			second -= '1';
		}
	}
	firstSlot = first;
	secondSlot = second;
	w.deactivateTextWindow(window);
	g_engine->updateScreen();
}



















} // namespace MM2
} // namespace MM
