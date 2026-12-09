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
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/tile_prompt.h"

namespace MM {
namespace MM2 {
namespace Views {

bool TilePrompt::startTileEvent() {
	assert(!isWaiting());
	const byte *events;
	uint size;
	if (!scripts().eventBlocks().getPlayEventBlock(events, size)) {
		g_engine->_playServices->missing = "play event block";
		return false;
	}
	Common::Array<byte> &resident = g_engine->playResidentState();
	_character = {};
	_character.roster = resident.data() + 0x7e20;
	_character.rosterSize = 0x1860;
	for (uint i = 0; i < ARRAYSIZE(_partySlots); ++i)
		_partySlots[i] = READ_LE_UINT16(resident.data() + 0x416 + i * 2);
	_character.partySlots = _partySlots;
	_character.partySlotCount = ARRAYSIZE(_partySlots);
	_character.partyCount = READ_LE_UINT16(resident.data() + 0x426);
	scripts().missing = nullptr;
	const Maps::ScriptStepResult result = Maps::processTileEvent(_character, events, size, resident.data(),
		resident.size(), scripts(), &_tile);
	if (result == Maps::kScriptStepContinue)
		return true;
	if (result != Maps::kScriptStepWaiting) {
		g_engine->_playServices->missing = scripts().missing ? scripts().missing : "tile-event opcode or service";
		return false;
	}
	addView();
	startInput();
	tick();
	return true;
}

void TilePrompt::startInput() {
	_animation = Gfx::AnimationPlayback();
	_nextPollMillis = g_system->getMillis();
	_pollsLeft = 0;
	_textLength = 0;
	if (_tile.prompt.kind == Maps::ScriptPrompt::kDelay) {
		_delayStartTime = g_engine->getTotalPlayTime();
		_delayStartTick = uint32(millisToTimerTicks(_nextPollMillis - g_engine->_timerOrigin));
	}
}

uint32 TilePrompt::delayClock() const {
	const uint32 elapsed = g_engine->getTotalPlayTime() - _delayStartTime;
	const uint64 originMillis = uint32(_nextPollMillis - g_engine->_timerOrigin);
	return uint32(millisToTimerTicks(originMillis + elapsed)) - _delayStartTick;
}

bool TilePrompt::advanceDelay(uint32 elapsedTicks) {
	Maps::ScriptDelay &delay = _tile.prompt.delay;
	while (elapsedTicks >= delay.dueTick()) {
		if (delay.action() == Maps::ScriptDelay::kDone)
			return true;
		delay.advance(delay.action() == Maps::ScriptDelay::kPoll && pollKey() != 0);
	}
	return false;
}

void TilePrompt::queueInput(const Common::Event &event) {
	if (!_stepping && isWaiting() && _tile.prompt.kind == Maps::ScriptPrompt::kDelay) {
		const uint32 elapsed = delayClock();
		if (elapsed)
			advanceDelay(elapsed - 1);
	}
	PlayInput::queueInput(event);
}

bool TilePrompt::readAnswer(uint16 &key) {
	key = 0;
	if (_tile.prompt.kind == Maps::ScriptPrompt::kText)
		return pollCursorKey(_nextPollMillis, key);
	if (_tile.prompt.mode == Maps::kPromptOutdoorPoll) {
		key = pollKey();
		return true;
	}
	const bool monster = _tile.prompt.mode == Maps::kPromptAnimationStep;
	const uint32 pollTicks = 5, indoorPolls = 17, monsterPolls = 3;
	const uint polls = monster ? monsterPolls : indoorPolls;
	const uint32 now = g_system->getMillis();
	if (int32(now - _nextPollMillis) < 0)
		return true;
	if (now - _nextPollMillis >= timerTicksToMillis(indoorPolls * pollTicks))
		_nextPollMillis = now;
	while (int32(now - _nextPollMillis) >= 0) {
		if (!_pollsLeft) {
			if (monster) {
				Common::Array<byte> &resident = g_engine->playResidentState();
				const Gfx::AnimationResult result = _animation.advance(resident.data(), resident.size(),
					key, *g_engine->_monsterAnimationServices);
				if (result != Gfx::kAnimationWait) {
					if (_tile.prompt.kind == Maps::ScriptPrompt::kMember && key == 0xff)
						key = 0;
					return result == Gfx::kAnimationDone;
				}
			} else {
				g_engine->mapView().advanceSprites();
			}
			_pollsLeft = polls;
		}
		_nextPollMillis = g_engine->_timerOrigin + timerWaitEnd(_nextPollMillis - g_engine->_timerOrigin, pollTicks);
		--_pollsLeft;
		if (int32(now - _nextPollMillis) < 0) {
			key = pollKey();
			if (key && monster) {
				Common::Array<byte> &resident = g_engine->playResidentState();
				return _animation.advance(resident.data(), resident.size(), key,
					*g_engine->_monsterAnimationServices) == Gfx::kAnimationDone;
			}
		}
	}
	return true;
}

bool TilePrompt::advance() {
	Common::Array<byte> &resident = g_engine->playResidentState();
	while (!g_engine->shouldQuit()) {
		Maps::ScriptStepResult result;
		if (_tile.prompt.kind == Maps::ScriptPrompt::kDelay) {
			if (!advanceDelay(delayClock()))
				return true;
			result = Maps::finishTileDelay(_tile, _character, resident.data(), resident.size(), scripts());
		} else {
			uint16 key;
			if (!readAnswer(key))
				return false;
			if (!key)
				return true;
			if (_tile.prompt.kind != Maps::ScriptPrompt::kText) {
				result = Maps::resumeTilePrompt(_tile, key, _character, resident.data(), resident.size(), scripts());
			} else {
				bool ended;
				if (!scripts().editScriptText(key, resident.data() + 0x54c4, 10, _textLength, ended))
					return false;
				_nextPollMillis = g_system->getMillis();
				if (!ended)
					continue;
				result = Maps::submitTileText(_tile, _textLength, _character, resident.data(), resident.size(), scripts());
			}
		}
		if (result == Maps::kScriptStepContinue) {
			close();
			return true;
		}
		if (result != Maps::kScriptStepWaiting)
			return false;
		startInput();
	}
	return true;
}

bool TilePrompt::tick() {
	if (_stepping)
		return false;
	_stepping = true;
	const bool ok = advance();
	_stepping = false;
	if (!ok && !g_engine->shouldQuit())
		error("MM2: %s", scripts().missing ? scripts().missing : "failed to resume tile script");
	if (ok && !isWaiting() && !g_engine->shouldQuit())
		g_engine->_views->_play.tick();
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
