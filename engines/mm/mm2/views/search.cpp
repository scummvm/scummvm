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

#include "mm/mm2/gfx/text.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/data/items.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/search.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Search::run() {
	Focus focus(*this);
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	RuntimeServices &services = *engine._playServices;
	ScriptServices &scriptServices = *engine._scriptServices;
	MonsterAnimationServices &monsterAnimationServices = *engine._monsterAnimationServices;
	engine._activeDisplayPage = 0;
	scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(&residentState[0x4d9b]));
	scriptServices.setTrainingCursor(4, 0x11);
	scriptServices.writeTrainingString(0x4d9c);
	uint16 index = 0;
	while (index < 3 && !residentState[0x6950 + index]) ++index;
	if (index == 3 && (READ_LE_UINT16(&residentState[0x695c]) ||
			READ_LE_UINT16(&residentState[0x695e]))) index = 2;
	if (index == 3 && READ_LE_UINT16(&residentState[0x695a])) index = 2;
	if (index != 3) {
		if (residentState[0x434]) {
			residentState[0x39b] = 0;
			scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(&residentState[0x2a2b]));
			if (residentState[0x434] != 0xff) {
				residentState[0x6950] = residentState[0x434];
				residentState[0x6956] = 0;
				residentState[0x6953] = 0;
			}
			residentState[0x434] = 0;
			if (!Data::loadResidentItemRecords(residentState.data(), residentState.size()) ||
					!Game::givePendingRewards(residentState.data(), residentState.size(), scriptServices)) {
				services.missing = "pending reward distribution";
				return false;
			}
			scriptServices.setTrainingCursor(9, 23);
			scriptServices.writeTrainingString(READ_LE_UINT16(&residentState[0x4a2]));
			g_engine->updateScreen();
			while (!engine.shouldQuit() && engine.pollPlayKeyboard() != ' ')
				g_engine->sleepMillis(1);
			if (engine.shouldQuit()) return false;
			residentState[0x430] = 3;
			scriptServices.drawPlayStatusSeparator();
			return Views::handleDirtyRegions(residentState.data(), residentState.size(), scriptServices);
		}
		residentState[0x39b] = 0;
		byte quality = 0;
		for (uint16 address = 0x695c; address <= 0x695e; ++address)
			if (residentState[address]) ++quality;
		if (residentState[0x695a]) ++quality;
		if (residentState[0x695b]) ++quality;
		if (!quality) quality = 1;
		byte highestBonus = 0;
		for (uint16 i = 0; i < 3; ++i)
			highestBonus = MAX<byte>(highestBonus, residentState[0x6953 + i] & 0x3f);
		if (highestBonus > 1) ++quality;
		quality = MIN<byte>(byte(quality + (highestBonus >> 2)), 8);
		byte trap = quality;
		if (quality < 4) {
			ResidentRandom rng(READ_LE_UINT16(&residentState[0x4a14]));
			uint16 value;
			if (!rng.range(1, 100, value)) return false;
			WRITE_LE_UINT16(&residentState[0x4a14], rng.seed());
			trap = byte(value);
			if (trap < 30) trap = 0;
		}
		byte picture;
		switch (residentState[0x39c]) {
		case 0: picture = 0x46; break; case 1: picture = 0x48; break;
		case 2: case 5: picture = 0x47; break; case 3: picture = 0x49; break;
		case 4: case 6: picture = 0x4a; break;
		default: services.missing = "uninitialized chest image"; return false;
		}
		if (!engine.prepareMonsterAnimation(picture)) return false;
		engine.panels().drawPlayStatusBar();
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
		const byte background = residentState[0x342], color = residentState[0x345];
		engine.fillPixelRectInclusive(176, 24, 311, 127, background);
		engine.drawText(22, 3, Gfx::glyphString(0x10), color, background, false);
		engine.drawText(38, 3, Gfx::glyphString(0x11), color, background, false);
		engine.drawText(22, 15, Gfx::glyphString(0x12), color, background, false);
		engine.drawText(38, 15, Gfx::glyphString(0x13), color, background, false);
		for (uint col = 23; col < 38; ++col) {
			engine.drawText(col, 3, Gfx::glyphString(0x0e), color, background, false);
			engine.drawText(col, 15, Gfx::glyphString(0x0f), color, background, false);
		}
		for (uint row = 4; row < 15; ++row) {
			engine.drawText(22, row, Gfx::glyphString(0x14), color, background, false);
			engine.drawText(38, row, Gfx::glyphString(0x15), color, background, false);
		}
		if (!monsterAnimationServices.drawAnimationFrame(0, 64, 32)) return false;
		residentState[0x39b] = 1;
		auto chestText = [&](uint16 offset, byte col, byte row, byte alignment, bool highlight) {
			return engine.drawPlayWrappedText(reinterpret_cast<const char *>(&residentState[offset]), 22, 3, 38, 15,
				col, row, alignment, highlight ? background : color, highlight ? color : background);
		};
		if (!chestText(0x2a0a, 1, 1, 0, false) || !chestText(0x2a14, 1, 3, 0, false) ||
				!chestText(0x2a22, 1, 4, 0, false)) return false;
		const uint16 map = Game::getMapRewardIndex(residentState.data());
		const uint16 qualityText = READ_LE_UINT16(&residentState[0x28a2 + map * 16 + (quality - 1) * 2]);
		if (!chestText(qualityText, 0, 6, 2, true)) return false;
		for (uint16 i = 0; i < 4; ++i)
			if (!chestText(READ_LE_UINT16(&residentState[0x2a36 + i * 2]), 1, byte(i + 8), 0, false)) return false;
		engine.playGameSound(5); g_engine->updateScreen();
		if (!Data::loadResidentItemRecords(residentState.data(), residentState.size())) return false;
		uint16 completion = 0;
		for (;;) {
			byte key;
			do {
				if (engine.shouldQuit()) return false;
				key = byte(engine.pollPlayKeyboard());
				if (!key) g_engine->sleepMillis(1);
			}
			while (key != 0x1b && (key < '1' || key > '4'));
			if (key == '1') {
				if (!openPendingChest(residentState.data(), residentState.size(), trap, completion, scriptServices)) return false;
			} else if (key == '2') {
				if (!disarmPendingChest(residentState.data(), residentState.size(), trap, completion, scriptServices)) return false;
			} else if (key == '3') {
				if (!inspectPendingChest(residentState.data(), residentState.size(), trap, completion, scriptServices)) return false;
			} else if (key == '4' || key == 0x1b) {
				completion = 1;
			}
			if (completion) break;
		}
		g_engine->getScreen()->copyRectToSurface(savedPixels.data(), 136, 176, 24, 136, 104);
		g_engine->updateScreen();
		scriptServices.resetViewport(); residentState[0x430] = 7;
		return Views::handleDirtyRegions(residentState.data(), residentState.size(), scriptServices);
	}
	scriptServices.setTrainingCursor(0x10, 0x11);
	scriptServices.writeTrainingString(0x4da6);
	residentState[0x39a] = 1;
	g_engine->updateScreen();
	return true;
}

bool Search::animateTrap(byte *resident, uint residentSize, uint16 triggeringMember, ScriptServices &services) {
	uint16 variant;
	if (!services.showRandomTrap(resident, residentSize, variant)) return false;
	const uint16 frame = byte(byte(variant) * 2 + 4);
	for (uint16 count = 3; count; --count) {
		if (!services.drawTrapFrame(frame, 64, 32) || !services.waitTrapTicks(100) ||
				!services.drawTrapFrame(frame + 1, 64, 32) || !services.waitTrapTicks(100) ||
				!services.drawTrapFrame(0, 64, 32) || !services.waitTrapTicks(300)) return false;
	}
	return Game::applyPartyTrap(resident, residentSize, byte(variant), triggeringMember, services);
}

bool Search::openPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion,
		ScriptServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	if (trap != 0xff) {
		uint16 selected;
		if (!services.selectTrapMember(selected)) return false;
		if (selected == 0x1b) { services.redrawTrapStatus(); completion = 0; return true; }
		uint16 record; int16 roster;
		if (!Data::getPartyRecordOffset(resident, selected, record, roster)) return false;
		const byte thievery = resident[record + 0x1e];
		uint16 roll;
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		if ((byte(roll) > 96 || thievery < byte(roll)) && trap &&
				!animateTrap(resident, residentSize, selected, services)) return false;
	}
	bool active;
	if (!Data::hasActivePartyMember(resident, residentSize, active)) return false;
	if (active) {
		services.drawTrapMessage(0x29aa);
		if (!Game::givePendingRewards(resident, residentSize, services)) return false;
		resident[0x50ff] = 0xfd;
		if (!services.advanceTrainingAnimation()) return false;
	}
	completion = 1;
	return true;
}

bool Search::disarmPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion,
		ScriptServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	uint16 selected;
	if (!services.selectTrapMember(selected)) return false;
	if (selected == 0x1b) { services.redrawTrapStatus(); completion = 0; return true; }
	uint16 record; int16 roster;
	if (!Data::getPartyRecordOffset(resident, selected, record, roster)) return false;
	const byte thievery = resident[record + 0x1e];
	uint16 roll;
	if (!residentRandomRange(resident, 1, 100, roll)) return false;
	if ((byte(roll) > 96 || thievery < byte(roll)) && trap &&
			!animateTrap(resident, residentSize, selected, services)) return false;
	uint16 ignored;
	if (!openPendingChest(resident, residentSize, 0xff, ignored, services)) return false;
	completion = 1;
	return true;
}

bool Search::inspectPendingChest(byte *resident, uint residentSize, byte trap, uint16 &completion,
		ScriptServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	uint16 magical = 0;
	for (uint16 i = 0; i < 3; ++i)
		if (resident[0x6953 + i] || resident[0x6956 + i]) ++magical;
	services.drawTrapMessage(0x29b4);
	services.setTrainingCursor(1, 17); services.writeTrainingString(0x29b5);
	services.writeTrainingString(READ_LE_UINT16(resident + (magical ? 0x2942 : 0x2944)));
	services.writeTrainingString(0x29c8);
	services.writeTrainingString(READ_LE_UINT16(resident + (trap ? 0x2942 : 0x2944)));
	services.writeTrainingCharacter(')'); completion = 0;
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
