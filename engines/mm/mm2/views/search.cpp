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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "graphics/managed_surface.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/play.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/search.h"

namespace MM {
namespace MM2 {
namespace Views {

static const char *const kChestActions[] = { "1) Open It", "2) Find Trap", "3) Detect Magic", "4) Leave it" };

bool Search::run() {
	_action = kSearch;
	return beginDialog();
}

bool Search::startDialog() {
	_phase = kStarting;
	if (_action == kDoorTrap)
		return startDoorTrap();
	if (_action == kPickLock) {
		_phase = kLockpick;
		present();
		return waitCursor(scripts().centeredWindow.column, scripts().centeredWindow.row);
	}

	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = engine.playResidentState();
	ScriptServices &scriptServices = *engine.playView()._scriptServices;
	MonsterAnimationServices &monsterAnimationServices = engine.playView().monsterAnimation();
	engine.getScreen()->selectPage(0);
	scriptServices.drawCenteredMessage("");
	scriptServices.setTrainingCursor(4, 0x11);
	scriptServices.writeText(Data::kSearchPrompt);
	const Game::SearchReward reward = Game::searchReward(residentState.data());
	if (reward != Game::SearchReward::none) {
		if (reward == Game::SearchReward::treasure) {
			residentState[Data::kViewRefreshMode] = 0;
			scriptServices.drawCenteredMessage("Treasure!");
			Game::claimPendingItem(residentState.data());
			if (!g_engine->resources().loadItemRecords(residentState.data(), residentState.size()))
				return false;
			return startRewards(true);
		}
		residentState[Data::kViewRefreshMode] = 0;
		if (!Game::rollChestTrap(residentState.data(), _quality, _trap))
			return false;
		byte picture;
		switch (residentState[Data::kMapType]) {
		case 0:
			picture = 0x46;
			break;
		case 1:
			picture = 0x48;
			break;
		case 2:
		case 5:
			picture = 0x47;
			break;
		case 3:
			picture = 0x49;
			break;
		case 4:
		case 6:
			picture = 0x4a;
			break;
		default:
			engine.playView()._playServices->missing = "uninitialized chest image";
			return false;
		}
		if (!monsterAnimationServices.prepare(picture, scripts()))
			return false;
		engine.panelsView().redrawStatus();
		if (!engine.getScreen()->captureRegion(Common::Rect(176, 24, 312, 128), _savedPixels, true))
			return false;
		_phase = kChest;
		present();
		residentState[Data::kViewRefreshMode] = 1;
		return playSound(5, [this]() {
			g_engine->updateScreen();
			auto &state = g_engine->playResidentState();
			if (!g_engine->resources().loadItemRecords(state.data(), state.size()))
				return false;
			return waitKey();
		});
	}
	scriptServices.setTrainingCursor(0x10, 0x11);
	scriptServices.writeText("Nothing Here!");
	residentState[Data::kStatusMessageVisible] = 1;
	g_engine->updateScreen();
	return endDialog();
}

void Search::draw() {
	if (_phase == kLockpick || _phase == kMember)
		scripts().drawMemberPrompt();
	else if (_phase == kChest && !_savedPixels.empty() && !drawChest())
		error("MM2: Could not draw chest");
}

bool Search::drawChest() {
	MM2Engine &engine = *g_engine;
	auto &residentState = engine.playResidentState();
	MonsterAnimationServices &monsterAnimationServices = engine.playView().monsterAnimation();
	const byte background = residentState[Data::kBackgroundColor], color = residentState[Data::kMenuTextColor];
	engine.getScreen()->fillPixelRectInclusive(176, 24, 311, 127, background);
	engine.getScreen()->drawText(22, 3, Gfx::glyphString(Gfx::kBorderTopLeft), color, background, false);
	engine.getScreen()->drawText(38, 3, Gfx::glyphString(Gfx::kBorderTopRight), color, background, false);
	engine.getScreen()->drawText(22, 15, Gfx::glyphString(Gfx::kBorderBottomLeft), color, background, false);
	engine.getScreen()->drawText(38, 15, Gfx::glyphString(Gfx::kBorderBottomRight), color, background, false);
	for (uint col = 23; col < 38; ++col) {
		engine.getScreen()->drawText(col, 3, Gfx::glyphString(Gfx::kBorderTop), color, background, false);
		engine.getScreen()->drawText(col, 15, Gfx::glyphString(Gfx::kBorderBottom), color, background, false);
	}
	for (uint row = 4; row < 15; ++row) {
		engine.getScreen()->drawText(22, row, Gfx::glyphString(Gfx::kBorderLeft), color, background, false);
		engine.getScreen()->drawText(38, row, Gfx::glyphString(Gfx::kBorderRight), color, background, false);
	}
	if (!monsterAnimationServices.drawAnimationFrame(0, 64, 32))
		return false;
	auto chestText = [&](const char *text, byte col, byte row, byte alignment, bool highlight) {
		return engine.getScreen()->drawPlayWrappedText(text, 22, 3, 38, 15,
			col, row, alignment, highlight ? background : color, highlight ? color : background);
	};
	if (!chestText(Data::kSearchPrompt, 1, 1, 0, false) || !chestText("The Party Has", 1, 3, 0, false) ||
			!chestText("found a:", 1, 4, 0, false)) return false;
	const uint16 map = Game::getMapRewardIndex(residentState.data());
	if (!chestText(Data::kChestNames[map][_quality - 1], 0, 6, 2, true))
		return false;
	for (uint i = 0; i < ARRAYSIZE(kChestActions); ++i) {
		if (!chestText(kChestActions[i], 1, (byte)(i + 8), 0, false))
			return false;
	}
	return true;
}

bool Search::doorTrap() {
	_action = kDoorTrap;
	return beginDialog();
}

bool Search::showRandomTrap() {
	auto &state = g_engine->playResidentState();
	if (state.size() < 0x10000)
		return false;
	ScriptServices &service = scripts();
	service.drawCenteredMessage("Explosion!");
	service.clearTrainingRegion(0);
	if (!Game::rollTrapVariant(state.data(), _variant))
		return false;
	const auto &messages = Data::kTrapMessages[Game::getMapRewardIndex(state.data())];
	for (uint line = 0; line < ARRAYSIZE(messages[_variant]); ++line) {
		service.setTrainingCursor(1, (byte)(19 + line));
		service.writeText(messages[_variant][line]);
	}
	return true;
}

bool Search::startDoorTrap() {
	if (!showRandomTrap())
		return false;
	return trapSounds(6, kDoorDamage);
}

bool Search::pickLock() {
	_action = kPickLock;
	return beginDialog();
}

bool Search::closeChest() {
	Common::Array<byte> &state = g_engine->playResidentState();
	g_engine->getScreen()->copyRectToSurface(_savedPixels.data(), 136, 176, 24, 136, 104);
	_savedPixels.clear();
	g_engine->updateScreen();
	scripts().resetViewport();
	state[Data::kDirtyRegions] = (Data::kRedrawStatus | Data::kRedrawParty | Data::kRedrawMap);
	return scripts().redrawRegions(state.data(), state.size()) && endDialog();
}

bool Search::collectTreasure() {
	Common::Array<byte> &state = g_engine->playResidentState();
	bool active;
	if (!Data::hasActivePartyMember(state.data(), state.size(), active))
		return false;
	if (!active)
		return closeChest();
	scripts().drawCenteredMessage("It Opens!");
	return startRewards(false);
}

bool Search::drawTrapFrame() {
	const uint part = _frame++ % 3;
	const uint16 frame = part == 2 ? 0 : (byte)(_variant * 2 + 4) + part;
	return scripts().drawTrapFrame(frame, 64, 32) && waitTicks(part == 2 ? 300 : 100);
}

bool Search::handleInput(uint16 key) {
	ScriptServices &service = scripts();
	Common::Array<byte> &state = g_engine->playResidentState();
	switch (_phase) {
	case kStarting:
		return false;
	case kDoorDamage:
		if (!Game::applyPartyTrapDamage(state.data(), state.size(), (byte)_variant, 0))
			return false;
		state[Data::kDirtyRegions] = (Data::kRedrawStatus | Data::kRedrawParty);
		return service.redrawRegions(state.data(), state.size()) && endDialog();
	case kLockpick:
		if (key == 0x1b) {
			service.drawPlayStatusSeparator();
			g_engine->panelsView().redrawStatus();
			return endDialog();
		}
		if (key >= '1' && key <= '8' && key - '1' < READ_LE_UINT16(&state[Data::kPartyCount])) {
			const uint16 slot = Data::partyRosterSlot(&state[0], key - '1');
			if (slot >= 48)
				return false;
			if (Game::canHandleTrap(state.data() + Data::kRoster + slot * Data::kCharacterRecordSize)) {
				service.drawPlayStatusSeparator();
				return tryLock(key - '1');
			}
		}
		return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
	case kReward:
		if (key != ' ')
			return waitKey();
		state[Data::kDirtyRegions] = (Data::kRedrawStatus | Data::kRedrawParty);
		service.drawPlayStatusSeparator();
		return service.redrawRegions(state.data(), state.size()) && endDialog();
	case kChest:
		if (key == 0x1b || key == '4')
			return closeChest();
		if (key == '3')
			return inspectChest() && waitKey();
		if (key != '1' && key != '2')
			return waitKey();
		if (key == '1' && _trap == 0xff)
			return collectTreasure();
		_phase = kMember;
		present();
		return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
	case kMember: {
		if (key == 0x1b) {
			service.drawPlayStatusSeparator();
			service.redrawTrapStatus();
			_phase = kChest;
			return waitKey();
		}
		if (key < '1' || key > '8' || (int16)(key - '1') >= Data::partyMemberCount(state.data()))
			return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
		_member = key - '1';
		uint16 record;
		int16 roster;
		if (!Data::getPartyRecordOffset(state.data(), _member, record, roster))
			return false;
		if (!Game::canHandleTrap(state.data() + record))
			return waitCursor(service.centeredWindow.column, service.centeredWindow.row);
		service.drawPlayStatusSeparator();
		bool safe;
		if (!Game::tryChestTrap(state.data(), record, _trap, safe))
			return false;
		if (safe)
			return collectTreasure();
		if (!showRandomTrap())
			return false;
		_frame = 0;
		_phase = kTrapFrame;
		return trapSounds(3, kTrapFrame);
	}
	case kTrapFrame:
		if (_frame < 9)
			return drawTrapFrame();
		return trapSounds(3, kTrapDamage);
	case kTrapDamage:
		return Game::applyPartyTrapDamage(state.data(), state.size(), (byte)_variant, _member) && collectTreasure();
	case kTreasure:
		return closeChest();
	}
	return false;
}

bool Search::inspectChest() {
	byte *resident = g_engine->playResidentState().data();
	ScriptServices &services = scripts();
	uint16 magical = 0;
	for (uint16 i = 0; i < 3; ++i) {
		if (resident[Data::kPendingItemAttributes + i] || resident[Data::kPendingItemCharges + i])
			++magical;
	}
	services.drawCenteredMessage("");
	services.setTrainingCursor(1, 17);
	services.writeText("Contents magical (");
	services.writeText(magical ? "Yes" : "No");
	services.writeText("), has trap (");
	services.writeText(_trap ? "Yes" : "No");
	services.writeTrainingCharacter(')');
	return true;
}

bool Search::rewardItem(uint slot, bool loose) {
	auto &state = g_engine->playResidentState();
	if (slot < 3 && (!slot || !state[Data::kUngivenRewardItems])) {
		if (!Game::giveRewardItem(state.data(), slot, scripts()))
			return false;
		return playSound(9, [this, slot, loose]() {
			return rewardItem(slot + 1, loose);
		});
	}
	if (loose) {
		scripts().setTrainingCursor(9, 23);
		scripts().writeText(Data::kContinuePrompt);
		g_engine->updateScreen();
		_phase = kReward;
		return waitKey();
	}
	state[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	_phase = kTreasure;
	return waitMonster();
}

bool Search::startRewards(bool loose) {
	auto &state = g_engine->playResidentState();
	if (!Game::shareRewardMoney(state.data(), state.size(), scripts()))
		return false;
	return playSound(9, [this, loose]() {
		return rewardItem(0, loose);
	});
}

bool Search::trapSounds(uint remaining, Phase next) {
	if (!remaining) {
		_phase = next;
		return next == kTrapFrame ? drawTrapFrame() : waitKeyboard(100);
	}
	return playSound(remaining % 3 == 2 ? 1 : 0, [this, remaining, next]() {
		return trapSounds(remaining - 1, next);
	});
}

bool Search::tryLock(uint16 selected) {
	byte *resident = g_engine->playResidentState().data();
	Game::LockResult result;
	if (!Game::tryDoorLock(resident, selected, result))
		return false;
	if (result == Game::kTriggeredTrap)
		return startDoorTrap();
	const uint16 message = result == Game::kLockOpened ? 4 : 2;
	g_engine->playView()._playServices->drawBlockedMessage(message);
	return playSound(1, [this]() {
		g_engine->getScreen()->selectPage(1);
		return endDialog();
	});
}

} // namespace Views
} // namespace MM2
} // namespace MM
