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
#include "mm/mm2/sound.h"
#include "mm/mm2/views/dialogs.h"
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
		g_engine->play()._playServices->missing = "play event block";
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
		g_engine->play()._playServices->missing = scripts().missing ? scripts().missing : "tile-event opcode or service";
		return false;
	}
	addView();
	startInput();
	tick();
	return true;
}

void TilePrompt::startInput() {
	_nextPollMillis = g_system->getMillis();
	_sceneKey.start(_nextPollMillis);
	_textLength = 0;
	_notePlaying = false;
	_noteReady = false;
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

bool TilePrompt::nextInputPoll(uint32 &deadline) const {
	if (_tile.prompt.kind != Maps::ScriptPrompt::kSound)
		return false;
	deadline = _noteReady ? _drainPoll : _nextPollMillis;
	return true;
}

bool TilePrompt::advanceSound() {
	const uint32 now = g_system->getMillis();
	if (int32(now - _nextPollMillis) < 0)
		return false;
	if (_notePlaying) {
		_notePlaying = false;
		if (g_engine->play().hasPendingKey()) {
			if (g_engine->playResidentState()[0x3ce] == 2)
				pollKey();
			return true;
		}
	}
	if (!_noteReady && !_tile.prompt.sound.next(_note))
		return true;
	_noteReady = true;
	if (g_engine->_sound->isEffectPlaying() && now - _nextPollMillis < 500) {
		_drainPoll = now + 1;
		return false;
	}
	_noteReady = false;
	g_engine->_sound->queueEffectTone(_note.frequency, _note.ticks);
	_nextPollMillis = now + timerTicksToMillis(_note.ticks);
	_notePlaying = true;
	return false;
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
	const bool ok = pollSceneKey(_sceneKey, monster, key, g_system->getMillis());
	if (monster && _tile.prompt.kind == Maps::ScriptPrompt::kMember && key == 0xff)
		key = 0;
	return ok;
}

bool TilePrompt::advance() {
	Common::Array<byte> &resident = g_engine->playResidentState();
	while (!g_engine->shouldQuit()) {
		Maps::ScriptStepResult result;
		if (_tile.prompt.kind == Maps::ScriptPrompt::kEncounter) {
			if (!_townOpened) {
				_townOpened = true;
				if (!scripts().startPlayEncounter()) return false;
				if (g_engine->focusedView() != this) return true;
			}
			_townOpened = false;
			result = Maps::finishTileEncounter(_tile, _character, resident.data(), resident.size(), scripts());
		} else if (_tile.prompt.kind == Maps::ScriptPrompt::kOverlay) {
			if (_tile.prompt.overlay == 1) {
				byte *state = resident.data();
				if (!_townOpened) {
					_townOpened = true;
					if (state[0x392] >= 5)
						return false;
					state[0x430] = 6;
					scripts().clearTrainingRegion(0);
					for (uint i = 0; i < 4; ++i) {
						const uint16 text = READ_LE_UINT16(state + 0x20ba + state[0x392] * 8 + i * 2);
						if (text) {
							scripts().setTrainingCursor(1, 19 + i);
							scripts().writeTrainingString(text);
						}
					}
					state[0x50ff] = 0xfd;
					state[0x42f] = 0;
					g_engine->updateScreen();
				}
				if (_innChoosing) {
					_innChoosing = false;
					if (!g_engine->finishInnSelection(g_engine->_views->_inn.selectedParty()))
						return false;
				} else {
					uint16 key;
					if (!pollSceneKey(_sceneKey, true, key, g_system->getMillis()))
						return false;
					if (!key)
						return true;
					if (state[uint16(0x482b + key)] & 2) key -= 0x20;
					if (key != 'Y' && key != 'N') {
						_sceneKey.start(g_system->getMillis());
						continue;
					}
					if (key == 'Y') {
						state[0x42f] = 1;
						const int16 count = int16(READ_LE_UINT16(state + 0x426));
						if (count > 8) return false;
						for (int i = 0; i < count; ++i) {
							const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
							if (slot >= 48) return false;
							state[0x7e2b + slot * 0x82] = state[0x392] + 1;
						}
						state[0x3d4] = state[0x392];
						_innChoosing = true;
						return g_engine->openInnSelection(0);
					}
					if (!scripts().redrawScriptRegions(state, resident.size()))
						return false;
				}
			} else if (!_townOpened) {
				_townOpened = true;
				const byte command = _tile.prompt.overlay;
				if (!(command == 3 ? g_engine->_views->_tavern.open(*this) : scripts().runScriptOverlay(command)))
					return false;
				if (g_engine->focusedView() != this)
					return true;
			}
			if (_tile.prompt.overlay == 0xfd) {
				if (_innChoosing) {
					_innChoosing = false;
					if (!g_engine->finishInnSelection(g_engine->_views->_inn.selectedParty())) return false;
				} else if (_resumingDeath) {
					_resumingDeath = false;
				} else if (resident[0x395] == 2) {
					resident[0x392] = resident[0x3d4];
					_innChoosing = true;
					return g_engine->openInnSelection(2);
				} else if (resident[0x395] == 3) {
					_resumingDeath = true;
					return scripts().resumeControlDeath();
				}
			}
			_townOpened = false;
			result = Maps::finishTownVisit(_tile, _character, resident.data(), resident.size(), scripts());
		} else if (_tile.prompt.kind == Maps::ScriptPrompt::kSound) {
			if (!advanceSound())
				return true;
			result = Maps::finishTileSound(_tile, _character, resident.data(), resident.size(), scripts());
		} else if (_tile.prompt.kind == Maps::ScriptPrompt::kDelay) {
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
