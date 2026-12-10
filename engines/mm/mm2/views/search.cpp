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
#include "mm/mm2/views/play.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "graphics/managed_surface.h"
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
	beginDialog();
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	ScriptServices &scriptServices = *engine.play()._scriptServices;
	MonsterAnimationServices &monsterAnimationServices = *engine.play()._monsterAnimationServices;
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
			if (!g_engine->resources().loadItemRecords(residentState.data(), residentState.size()))
				return false;
			return startRewards(true);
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
		_trap = quality;
		if (quality < 4) {
			ResidentRandom rng(READ_LE_UINT16(&residentState[0x4a14]));
			uint16 value;
			if (!rng.range(1, 100, value)) return false;
			WRITE_LE_UINT16(&residentState[0x4a14], rng.seed());
			_trap = byte(value);
			if (_trap < 30) _trap = 0;
		}
		byte picture;
		switch (residentState[0x39c]) {
		case 0: picture = 0x46; break; case 1: picture = 0x48; break;
		case 2: case 5: picture = 0x47; break; case 3: picture = 0x49; break;
		case 4: case 6: picture = 0x4a; break;
		default: engine.play()._playServices->missing = "uninitialized chest image"; return false;
		}
		if (!engine.play().prepareMonsterAnimation(picture)) return false;
		engine.panels().drawPlayStatusBar();
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w < 312 || screen->h < 128) {
			g_engine->getScreen()->markAllDirty(); return false;
		}
		_savedPixels.resize(136 * 104);
		for (uint row = 0; row < 104; ++row) {
			const byte *source = static_cast<const byte *>(screen->getBasePtr(176, 24 + row));
			Common::copy(source, source + 136, _savedPixels.begin() + row * 136);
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
		return playSound(5, [this]() {
			g_engine->updateScreen();
			auto &state = g_engine->playResidentState();
			if (!g_engine->resources().loadItemRecords(state.data(), state.size())) return false;
			_phase = kChest;
			return waitKey();
		});
	}
	scriptServices.setTrainingCursor(0x10, 0x11);
	scriptServices.writeTrainingString(0x4da6);
	residentState[0x39a] = 1;
	g_engine->updateScreen();
	return endDialog();
}

bool Search::doorTrap() {
	beginDialog();
	return startDoorTrap();
}

bool Search::startDoorTrap() {
	auto &state = g_engine->playResidentState();
	if (!scripts().showRandomTrap(state.data(), state.size(), _variant)) return false;
	return trapSounds(6, [this]() { _phase = kDoorDamage; return waitKeyboard(100); });
}

bool Search::pickLock() {
	beginDialog();
	scripts().drawMemberPrompt();
	_phase = kLockpick;
	return waitCursor(scripts().centeredWindow.column, scripts().centeredWindow.row);
}

bool Search::tryLock(uint16 selected) {
	byte *resident = g_engine->playResidentState().data();
	uint16 message;
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + selected * 2);
	if (slot >= 48) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 random;
	if (!rng.range(1, 100, random)) return false;
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	const byte roll = byte(random);
	if (roll < 96 && roll <= resident[0x7e20 + slot * 0x82 + 0x1e]) {
		const uint16 tile = uint16(resident[0x394] * 16 + resident[0x393]);
		resident[0x59c8] = ((resident[0x59d6 + tile] & resident[0x59c6]) >> 1) ^ resident[0x59c8];
		resident[0x5ad6 + tile] = resident[0x59c8];
		message = 4;
	} else {
		if (!rng.range(1, 100, random)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (resident[0x5999] < byte(random)) {
			return startDoorTrap();
		}
		message = 2;
	}
	g_engine->play()._playServices->drawBlockedMessage(message);
	return playSound(1, [this]() { g_engine->setActiveDisplayPage(1); return endDialog(); });
}

bool Search::handleInput(uint16 key) {
	ScriptServices &service = scripts();
	Common::Array<byte> &state = g_engine->playResidentState();
	switch (_phase) {
	case kDoorDamage:
		if (!Game::applyPartyTrapDamage(state.data(), state.size(), byte(_variant), 0)) return false;
		state[0x430] = 3;
		return handleDirtyRegions(state.data(), state.size(), service) && endDialog();
	case kLockpick:
		if (key == 0x1b) {
			service.drawPlayStatusSeparator();
			g_engine->panels().drawPlayStatusBar();
			return endDialog();
		}
		if (key >= '1' && key <= '8' && key - '1' < READ_LE_UINT16(&state[0x426])) {
			const uint16 slot = READ_LE_UINT16(&state[0x416 + (key - '1') * 2]);
			if (slot >= 48) return false;
			if (!(state[0x7e20 + slot * 0x82 + 0x26] & 0xf0)) {
				service.drawPlayStatusSeparator();
				return tryLock(key - '1');
			}
		}
		return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
	case kReward:
		if (key != ' ')
			return waitKey();
		state[0x430] = 3;
		service.drawPlayStatusSeparator();
		return handleDirtyRegions(state.data(), state.size(), service) && endDialog();
	case kChest:
		if (key == 0x1b || key == '4')
			return closeChest();
		if (key == '3')
			return inspectChest() && waitKey();
		if (key != '1' && key != '2')
			return waitKey();
		if (key == '1' && _trap == 0xff)
			return collectTreasure();
		service.drawMemberPrompt();
		_phase = kMember;
		return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
	case kMember: {
		if (key == 0x1b) {
			service.drawPlayStatusSeparator();
			service.redrawTrapStatus();
			_phase = kChest;
			return waitKey();
		}
		if (key < '1' || key > '8' || int16(key - '1') >= int16(READ_LE_UINT16(state.data() + 0x426)))
			return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
		_member = key - '1';
		uint16 record;
		int16 roster;
		if (!Data::getPartyRecordOffset(state.data(), _member, record, roster))
			return false;
		if (state[record + 0x26] & 0xf0)
			return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
		service.drawPlayStatusSeparator();
		uint16 roll;
		if (!residentRandomRange(state.data(), 1, 100, roll)) return false;
		if (!_trap || (byte(roll) <= 96 && state[record + 0x1e] >= byte(roll)))
			return collectTreasure();
		if (!service.showRandomTrap(state.data(), state.size(), _variant))
			return false;
		_frame = 0;
		_phase = kTrapFrame;
		return trapSounds(3, [this]() { return drawTrapFrame(); });
	}
	case kTrapFrame:
		if (_frame < 9)
			return drawTrapFrame();
		return trapSounds(3, [this]() { _phase = kTrapDamage; return waitKeyboard(100); });
	case kTrapDamage:
		return Game::applyPartyTrapDamage(state.data(), state.size(), byte(_variant), _member) && collectTreasure();
	case kTreasure:
		return closeChest();
	}
	return false;
}

bool Search::drawTrapFrame() {
	const uint part = _frame++ % 3;
	const uint16 frame = part == 2 ? 0 : byte(_variant * 2 + 4) + part;
	return scripts().drawTrapFrame(frame, 64, 32) && waitTicks(part == 2 ? 300 : 100);
}

bool Search::collectTreasure() {
	Common::Array<byte> &state = g_engine->playResidentState();
	bool active;
	if (!Data::hasActivePartyMember(state.data(), state.size(), active))
		return false;
	if (!active)
		return closeChest();
	scripts().drawTrapMessage(0x29aa);
	return startRewards(false);
}

bool Search::startRewards(bool loose) {
	auto &state = g_engine->playResidentState();
	if (!Game::shareRewardMoney(state.data(), state.size(), scripts()))
		return false;
	return playSound(9, [this, loose]() { return rewardItem(0, loose); });
}

bool Search::rewardItem(uint slot, bool loose) {
	auto &state = g_engine->playResidentState();
	if (slot < 3 && (!slot || !state[0x55c0])) {
		if (!Game::giveRewardItem(state.data(), slot, scripts())) return false;
		return playSound(9, [this, slot, loose]() { return rewardItem(slot + 1, loose); });
	}
	if (loose) {
		scripts().setTrainingCursor(9, 23);
		scripts().writeTrainingString(READ_LE_UINT16(&state[0x4a2]));
		g_engine->updateScreen();
		_phase = kReward;
		return waitKey();
	}
	state[0x50ff] = 0xfd;
	_phase = kTreasure;
	return waitMonster();
}

bool Search::trapSounds(uint remaining, std::function<bool()> resume) {
	if (!remaining) return resume();
	return playSound(remaining % 3 == 2 ? 1 : 0, [this, remaining, resume]() {
		return trapSounds(remaining - 1, resume);
	});
}

bool Search::closeChest() {
	Common::Array<byte> &state = g_engine->playResidentState();
	g_engine->getScreen()->copyRectToSurface(_savedPixels.data(), 136, 176, 24, 136, 104);
	_savedPixels.clear();
	g_engine->updateScreen();
	scripts().resetViewport();
	state[0x430] = 7;
	return handleDirtyRegions(state.data(), state.size(), scripts()) && endDialog();
}

bool Search::inspectChest() {
	byte *resident = g_engine->playResidentState().data();
	ScriptServices &services = scripts();
	uint16 magical = 0;
	for (uint16 i = 0; i < 3; ++i)
		if (resident[0x6953 + i] || resident[0x6956 + i]) ++magical;
	services.drawTrapMessage(0x29b4);
	services.setTrainingCursor(1, 17); services.writeTrainingString(0x29b5);
	services.writeTrainingString(READ_LE_UINT16(resident + (magical ? 0x2942 : 0x2944)));
	services.writeTrainingString(0x29c8);
	services.writeTrainingString(READ_LE_UINT16(resident + (_trap ? 0x2942 : 0x2944)));
	services.writeTrainingCharacter(')');
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
