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
#include "mm/mm2/play/play_services.h"

namespace MM {
namespace MM2 {

void MM2Engine::refreshStatus() {
	if (_playResidentState[0x39a]) {
		_activeDisplayPage = 0;
		drawPlayStatusBar();
		g_engine->updateScreen();
	}
	_playResidentState[0x39a] = 0;
}

bool MM2Engine::processPlaySearch() {
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	MonsterAnimationServices &monsterAnimationServices = *_monsterAnimationServices;
	_activeDisplayPage = 0;
	scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(&_playResidentState[0x4d9b]));
	scriptServices.setTrainingCursor(4, 0x11);
	scriptServices.writeTrainingString(0x4d9c);
	uint16 index = 0;
	while (index < 3 && !_playResidentState[0x6950 + index]) ++index;
	if (index == 3 && (READ_LE_UINT16(&_playResidentState[0x695c]) ||
			READ_LE_UINT16(&_playResidentState[0x695e]))) index = 2;
	if (index == 3 && READ_LE_UINT16(&_playResidentState[0x695a])) index = 2;
	if (index != 3) {
		if (_playResidentState[0x434]) {
			_playResidentState[0x39b] = 0;
			scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(&_playResidentState[0x2a2b]));
			if (_playResidentState[0x434] != 0xff) {
				_playResidentState[0x6950] = _playResidentState[0x434];
				_playResidentState[0x6956] = 0;
				_playResidentState[0x6953] = 0;
			}
			_playResidentState[0x434] = 0;
			if (!Formats::WorldData::loadResidentItemRecords(_playResidentState.data(), _playResidentState.size()) ||
					!Formats::WorldData::givePendingRewards(_playResidentState.data(), _playResidentState.size(), scriptServices)) {
				services.missing = "pending reward distribution";
				return false;
			}
			scriptServices.setTrainingCursor(9, 23);
			scriptServices.writeTrainingString(READ_LE_UINT16(&_playResidentState[0x4a2]));
			g_engine->updateScreen();
			while (!shouldQuit() && pollPlayKeyboard() != ' ') {}
			if (shouldQuit()) return false;
			_playResidentState[0x430] = 3;
			scriptServices.drawPlayStatusSeparator();
			return Formats::WorldData::handleDirtyRegions(_playResidentState.data(), _playResidentState.size(), scriptServices);
		}
		_playResidentState[0x39b] = 0;
		byte quality = 0;
		for (uint16 address = 0x695c; address <= 0x695e; ++address)
			if (_playResidentState[address]) ++quality;
		if (_playResidentState[0x695a]) ++quality;
		if (_playResidentState[0x695b]) ++quality;
		if (!quality) quality = 1;
		byte highestBonus = 0;
		for (uint16 i = 0; i < 3; ++i)
			highestBonus = MAX<byte>(highestBonus, _playResidentState[0x6953 + i] & 0x3f);
		if (highestBonus > 1) ++quality;
		quality = MIN<byte>(byte(quality + (highestBonus >> 2)), 8);
		byte trap = quality;
		if (quality < 4) {
			Formats::ResidentRandom rng(READ_LE_UINT16(&_playResidentState[0x4a14]));
			uint16 value;
			if (!rng.range(1, 100, value)) return false;
			WRITE_LE_UINT16(&_playResidentState[0x4a14], rng.seed());
			trap = byte(value);
			if (trap < 30) trap = 0;
		}
		byte picture;
		switch (_playResidentState[0x39c]) {
		case 0: picture = 0x46; break; case 1: picture = 0x48; break;
		case 2: case 5: picture = 0x47; break; case 3: picture = 0x49; break;
		case 4: case 6: picture = 0x4a; break;
		default: services.missing = "uninitialized chest image"; return false;
		}
		if (!prepareMonsterAnimation(picture)) return false;
		drawPlayStatusBar();
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w < 312 || screen->h < 128) {
			g_engine->getScreen()->markAllDirty(); return false;
		}
		Common::Array<byte> savedPixels; savedPixels.resize(136 * 104);
		for (uint row = 0; row < 104; ++row) {
			const byte *source = static_cast<const byte *>(screen->getBasePtr(176, 24 + row));
			Common::copy(source, source + 136, savedPixels.begin() + row * 136);
		}
		g_engine->getScreen()->markAllDirty();
		const byte background = _playResidentState[0x342], color = _playResidentState[0x345];
		fillPixelRectInclusive(176, 24, 311, 127, background);
		drawText(22, 3, glyphString(0x10), color, background, false);
		drawText(38, 3, glyphString(0x11), color, background, false);
		drawText(22, 15, glyphString(0x12), color, background, false);
		drawText(38, 15, glyphString(0x13), color, background, false);
		for (uint col = 23; col < 38; ++col) {
			drawText(col, 3, glyphString(0x0e), color, background, false);
			drawText(col, 15, glyphString(0x0f), color, background, false);
		}
		for (uint row = 4; row < 15; ++row) {
			drawText(22, row, glyphString(0x14), color, background, false);
			drawText(38, row, glyphString(0x15), color, background, false);
		}
		if (!monsterAnimationServices.drawAnimationFrame(0, 64, 32)) return false;
		_playResidentState[0x39b] = 1;
		auto chestText = [&](uint16 offset, byte col, byte row, byte alignment, bool highlight) {
			return drawPlayWrappedText(reinterpret_cast<const char *>(&_playResidentState[offset]), 22, 3, 38, 15,
				col, row, alignment, highlight ? 0 : color, highlight ? color : background);
		};
		if (!chestText(0x2a0a, 1, 1, 0, false) || !chestText(0x2a14, 1, 3, 0, false) ||
				!chestText(0x2a22, 1, 4, 0, false)) return false;
		const uint16 map = Formats::WorldData::getMapRewardIndex(_playResidentState.data());
		const uint16 qualityText = READ_LE_UINT16(&_playResidentState[0x28a2 + map * 16 + (quality - 1) * 2]);
		if (!chestText(qualityText, 0, 6, 2, true)) return false;
		for (uint16 i = 0; i < 4; ++i)
			if (!chestText(READ_LE_UINT16(&_playResidentState[0x2a36 + i * 2]), 1, byte(i + 8), 0, false)) return false;
		playPlaySoundEffect(5); g_engine->updateScreen();
		if (!Formats::WorldData::loadResidentItemRecords(_playResidentState.data(), _playResidentState.size())) return false;
		uint16 completion = 0; bool completionKnown = false;
		for (;;) {
			byte key;
			do { if (shouldQuit()) return false; key = byte(pollPlayKeyboard()); }
			while (key != 0x1b && (key < '1' || key > '4'));
			if (key == '1') {
				if (!Formats::WorldData::openPendingChest(_playResidentState.data(), _playResidentState.size(), trap, completion, scriptServices)) return false;
				completionKnown = true;
			} else if (key == '2') {
				if (!Formats::WorldData::disarmPendingChest(_playResidentState.data(), _playResidentState.size(), trap, completion, scriptServices)) return false;
				completionKnown = true;
			} else if (key == '3') {
				if (!Formats::WorldData::inspectPendingChest(_playResidentState.data(), _playResidentState.size(), trap, completion, scriptServices)) return false;
				completionKnown = true;
			} else if (key == '4') { completion = 1; completionKnown = true; }
			else if (!completionKnown) { services.missing = "uninitialized chest completion"; return false; }
			if (completion) break;
		}
		g_engine->getScreen()->copyRectToSurface(savedPixels.data(), 136, 176, 24, 136, 104);
		g_engine->updateScreen();
		scriptServices.resetViewport(); _playResidentState[0x430] = 7;
		return Formats::WorldData::handleDirtyRegions(_playResidentState.data(), _playResidentState.size(), scriptServices);
	}
	scriptServices.setTrainingCursor(0x10, 0x11);
	scriptServices.writeTrainingString(0x4da6);
	_playResidentState[0x39a] = 1;
	g_engine->updateScreen();
	return true;
}

} // namespace MM2
} // namespace MM
